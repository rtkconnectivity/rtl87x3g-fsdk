#include "usb_app_api.h"
#include "usb_driver.h"
#include "usb_chapter9.h"
#include "usb_hid.h"
#include <string.h>
#include "os_mem.h"


//// Configurable Macro ////
#define MAX_NO_REPORT_TIME_us  (10*1000*1000)


//// Global Const ////
static const uint8_t kaReportDesc[] =
{
    0x05, 0x01, // USAGE_PAGE (Generic Desktop)
    0x09, 0x02, // USAGE (Mouse)
    0xa1, 0x01, // COLLECTION (Application)

    0x09, 0x01, // USAGE (Pointer)
    0xa1, 0x00, // COLLECTION (Physical)

    0x05, 0x09, // USAGE_PAGE (Button)
    0x19, 0x01, // USAGE_MINIMUM (Button 1)
    0x29, 0x03, // USAGE_MAXIMUM (Button 3
    0x15, 0x00, // LOGICAL_MINIMUM (0)
    0x25, 0x01, // LOGICAL_MAXIMUM (1)
    0x95, 0x03, // REPORT_COUNT (3)
    0x75, 0x01, // REPORT_SIZE (1)
    0x81, 0x02, // INPUT (Data,Var,Abs)

    0x95, 0x01, // REPORT_COUNT (1)
    0x75, 0x05, // REPORT_SIZE (5)
    0x81, 0x01, // INPUT (Const,Var,Abs)

    0x05, 0x01, // USAGE_PAGE (Generic Desktop)
    0x09, 0x30, // USAGE (X)
    0x09, 0x31, // USAGE (Y)
    0x16, 0x01, 0x80, // LOGICAL_MINIMUM (-32767) *
    0x26, 0xff, 0x7f, // LOGICAL_MAXIMUM (32767) *
    0x75, 0x10, // REPORT_SIZE (16) *
    0x95, 0x02, // REPORT_COUNT (2) *
    0x81, 0x06, // INPUT (Data,Var,Rel)

    0x05, 0x01, // USAGE_PAGE (Generic Desktop)
    0x09, 0x38, // USAGE (Wheel)
    0x15, 0x81, // LOGICAL_MINIMUM (-127)
    0x25, 0x7f, // LOGICAL_MAXIMUM (127)
    0x75, 0x08, // REPORT_SIZE (8)
    0x95, 0x01, // REPORT_COUNT (1) *
    0x81, 0x06, // INPUT (Data,Var,Rel)

    0xc0, // END_COLLECTION
    0xc0, // END_COLLECTION
};

typedef struct
{
    IntfDesc_t IntfDesc;
    HidDesc_t HidDesc;
    EpDesc_t EpDesc;
} __attribute__((packed)) MouseDescSet_t;

static const MouseDescSet_t kMouseDescSetPrototype =
{
    .IntfDesc = {
        .bLength = sizeof(kMouseDescSetPrototype.IntfDesc),
        .bDescriptorType = USB_DT_INTERFACE,
        .bInterfaceNumber = TO_BE_SET,
        .bAlternateSetting = 0,
        .bNumEndpoints = 1,
        .bInterfaceClass = USB_CLASS_HID,
        .bInterfaceSubClass = 1, // Is boot interface supported?
        .bInterfaceProtocol = 2,
        .iInterface = TO_BE_SET,
    },
    .HidDesc = {
        .bLength = sizeof(kMouseDescSetPrototype.HidDesc),
        .bDescriptorType = USB_DT_HID,
        .bcdHID = 0x111,
        .bCountryCode = 0, // Or set to 33, which means US.
        .bNumDescriptors = 1,
        .bDescriptorType0 = USB_DT_REPORT,
        .wDescriptorLength0 = sizeof(kaReportDesc),
    },
    .EpDesc = {
        .bLength = sizeof(kMouseDescSetPrototype.EpDesc),
        .bDescriptorType = USB_DT_ENDPOINT,
        .bEndpointAddress_b = {
            .EpIdx = TO_BE_SET,
            .Reserved = 0,
            .Direction = EPDESC_DIR_IN,
        },
        .bmAttributes_b = {
            .XferType = EPDESC_XFERTYPE_INTR,
            .SynchronizationType = 0,
            .UsageType = 0,
            .Reserved = 0,
        },
        .wMaxPacketSize_b = {
            .Mps = 64, // Shall be multiple of 4, and big enough to send report.
            .AdditionalTransaction = 0,
            .Reserved = 0,
        },
        .bInterval = TO_BE_SET,
    },
};



//// Global Variable ////
static struct MouseDb
{
    //>> Following fields is initialized in UsbHidMouse_Init().
    const MouseInitParm_t *pInitParm;

    Fnc_t aFnc[USBSPD_CNT];

    void *pEp0Buf;
    void *pIntrEpBuf;

    //>> Following fields is initialized in EnumDoneCb().
    UsbSpd_t EnumedSpeed;
    // Duduced by aFnc and EnumedSpeed. Duplicated at here for fast access.
    uint8_t IntfNum;
    uint8_t IntrEpIdx;

    bool IsSetCfgDone;
    uint8_t Protocol;

    uint8_t IdleRate;
    uint32_t MaxUnsentReportCnt; // Deduced by IdleRate
    uint32_t UnsentReportCnt;

    bool IsIntrEpSending;

    // Two report buffers used as ping-pong buffer.
    uint8_t CurrReportIdx; // 0 or 1. Olny use bit 0.
    union
    {
        MouseReport_t aReport[2];
        MouseReportAtBoot_t aReportAtBoot[2];
    };
} *gpMouseDb;



//// Function Declaration ////
static void EnumDoneCb(UsbSpd_t Speed);
static void EnumDoneCb_Hs(void);
static void EnumDoneCb_Fs(void);
static void SetCfgDoneCb(uint8_t CfgValue);
static bool GetDescCb(uint8_t IntfNum, uint8_t DescType, uint8_t DescIdx, uint16_t BytesToReturn);
static bool ClassVendorReqCb(const SetupPkt_t *pSetupPkt);
static void SofCb(UsbSpd_t Speed, uint16_t SofNum);
static void SofCb_Hs(uint16_t SofNum);
static void SofCb_Fs(uint16_t SofNum);

static bool UpdateReport(void);
static bool TrySendReportOverIntrEp(void);
static void SendReportOverCtrlEp(uint16_t BytesRequest);
static void IntrEpSendCmplCb(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesSent);

static inline bool IsMouseStateChanged(const MouseReport_t *pCurrReport,
                                       const MouseReport_t *pLastReport);
static inline bool IsMouseStateChangedAtBoot(const MouseReportAtBoot_t *pCurrReport,
                                             const MouseReportAtBoot_t *pLastReport);
static uint32_t ComputeMaxUnsentReportCnt(void);



//// Function Definition ////
void UsbHidMouse_Init(const MouseInitParm_t *pParm)
{
    gpMouseDb = os_mem_zalloc(OS_MEM_TYPE_SHARING, sizeof(*gpMouseDb));
    ASSERT(gpMouseDb != NULL);

    gpMouseDb->pInitParm = pParm;

    gpMouseDb->pEp0Buf = os_mem_zalloc(OS_MEM_TYPE_SHARING, sizeof(kaReportDesc));
    gpMouseDb->pIntrEpBuf = os_mem_zalloc(OS_MEM_TYPE_SHARING, Max2(MOUSE_REPORT_BYTES,
                                                                    MOUSE_REPORT_BYTES_AT_BOOT));
    ASSERT(gpMouseDb->pEp0Buf != NULL && gpMouseDb->pIntrEpBuf != NULL);

    for (UsbSpd_t Speed = USBSPD_HS; Speed < USBSPD_CNT; ++Speed)
    {
        // 1. Allocate ep needed. Get unused interface number and string descriptor index.
        uint16_t IntrEpMps = kMouseDescSetPrototype.EpDesc.wMaxPacketSize_b.Mps;
        uint8_t IntrEpIdx;
        Usb_AllocInEp(Speed, EPTYPE_INTR, IntrEpMps, &IntrEpIdx);

        uint8_t UnusedIntfNum = Usb_GetNextUnusedIntfNum(Speed);
        const uint8_t HidIntfNum = UnusedIntfNum;

        uint8_t UnusedStrIdx = Usb_GetNextUnsedStrDescIdx(Speed);
        const uint8_t HidIntfStrIdx = UnusedStrIdx;

        // 2. Generate decriptor set.
        MouseDescSet_t *pDescSet = os_mem_alloc(OS_MEM_TYPE_SHARING, sizeof(*pDescSet));
        if (pDescSet == NULL)
        {
            ASSERT(0);
            return;
        }
        *pDescSet = kMouseDescSetPrototype;

        pDescSet->IntfDesc.bInterfaceNumber = HidIntfNum;
        pDescSet->IntfDesc.iInterface = HidIntfStrIdx;

        pDescSet->EpDesc.bEndpointAddress_b.EpIdx = IntrEpIdx;
        pDescSet->EpDesc.bInterval = pParm->aInterval[Speed];

        // 3. Generate function, and add function.
        gpMouseDb->aFnc[Speed].pDescSet = pDescSet;
        gpMouseDb->aFnc[Speed].DescSetBytes = sizeof(*pDescSet);

        gpMouseDb->aFnc[Speed].pfnEnumDoneCb = (Speed == USBSPD_HS) ? EnumDoneCb_Hs : EnumDoneCb_Fs;
        gpMouseDb->aFnc[Speed].pfnDisconnectCb = NULL;
        gpMouseDb->aFnc[Speed].pfnSetCfgDoneCb = SetCfgDoneCb;
        gpMouseDb->aFnc[Speed].pfnSetIntfDoneCb = NULL;
        gpMouseDb->aFnc[Speed].pfnGetDescCb = GetDescCb;
        gpMouseDb->aFnc[Speed].pfnClassVendorReqCb = ClassVendorReqCb;
        gpMouseDb->aFnc[Speed].pfnSofCb = (Speed == USBSPD_HS) ? SofCb_Hs : SofCb_Fs;
        gpMouseDb->aFnc[Speed].pfnSuspendCb = NULL;
        gpMouseDb->aFnc[Speed].pfnResumeCb = NULL;

        Usb_AddFnc(Speed, &gpMouseDb->aFnc[Speed]);

        // 4. Add string (descriptor).
        Usb_AddStr(Speed, HidIntfStrIdx, L"Realtek HID Mouse");
    }
}


static void EnumDoneCb(UsbSpd_t Speed)
{
    gpMouseDb->EnumedSpeed = Speed;
    const MouseDescSet_t *pMouseDescSet = gpMouseDb->aFnc[Speed].pDescSet;
    gpMouseDb->IntfNum = pMouseDescSet->IntfDesc.bInterfaceNumber;
    gpMouseDb->IntrEpIdx = pMouseDescSet->EpDesc.bEndpointAddress_b.EpIdx;

    gpMouseDb->IsSetCfgDone = false;
    gpMouseDb->Protocol = HID_REPORT_PROTOCOL;

    gpMouseDb->IdleRate = 0;
    gpMouseDb->MaxUnsentReportCnt = ComputeMaxUnsentReportCnt();
    gpMouseDb->UnsentReportCnt = 0;

    gpMouseDb->IsIntrEpSending = false;

    gpMouseDb->CurrReportIdx = 0;
    memset(gpMouseDb->aReport, 0, sizeof(gpMouseDb->aReport));
    memset(gpMouseDb->aReportAtBoot, 0, sizeof(gpMouseDb->aReportAtBoot));
}

static void EnumDoneCb_Hs(void)
{
    EnumDoneCb(USBSPD_HS);
}

static void EnumDoneCb_Fs(void)
{
    EnumDoneCb(USBSPD_FS);
}

static void SetCfgDoneCb(uint8_t CfgValue)
{
    gpMouseDb->IsSetCfgDone = (CfgValue != 0);
    if (!gpMouseDb->IsSetCfgDone)
    {
        return;
    }

    UpdateReport();
    TrySendReportOverIntrEp();
}

static bool GetDescCb(uint8_t IntfNum, uint8_t DescType, uint8_t DescIdx, uint16_t BytesToReturn)
{
    if (IntfNum != gpMouseDb->IntfNum || DescType != USB_DT_REPORT || DescIdx != 0)
    {
        return false;
    }

    uint16_t BytesReturned = Min2(sizeof(kaReportDesc), BytesToReturn);
    memcpy(gpMouseDb->pEp0Buf, kaReportDesc, BytesReturned);
    Usb_CtrlBulkEpSendDataEx(0, gpMouseDb->pEp0Buf, BytesReturned,
                             (BytesReturned < BytesToReturn), NULL);

    return true;
}

static bool ClassVendorReqCb(const SetupPkt_t *pSetupPkt)
{
    if (pSetupPkt->bmRequestType_b.Type != REQ_TYPE_CLASS ||
        pSetupPkt->bmRequestType_b.Recipient !=  REQ_RCPT_INTERFACE)
    {
        return false;
    }

    switch (pSetupPkt->bRequest)
    {
    case CLASS_REQ_GET_REPORT:
        {
            uint8_t IntfNum = LowByte_u16(pSetupPkt->wIndex);
            uint8_t ReportType = HighByte_u16(pSetupPkt->wValue);
            uint8_t ReportId = LowByte_u16(pSetupPkt->wValue);
            if (IntfNum != gpMouseDb->IntfNum ||
                ReportType != REPROT_TYPE_INPUT || ReportId != 0)
            {
                return false;
            }
            UpdateReport();
            SendReportOverCtrlEp(pSetupPkt->wLength);
            return true;
        }

    case CLASS_REQ_GET_IDLE:
        {
            uint8_t IntfNum = LowByte_u16(pSetupPkt->wIndex);
            uint8_t ReportId = LowByte_u16(pSetupPkt->wValue);
            if (IntfNum != gpMouseDb->IntfNum || ReportId != 0 || pSetupPkt->wLength != 1)
            {
                return false;
            }

            *(uint8_t *)gpMouseDb->pEp0Buf = gpMouseDb->IdleRate;
            Usb_CtrlBulkEpSendDataEx(0, gpMouseDb->pEp0Buf, 1, false, NULL);
            return true;
        }
    case CLASS_REQ_SET_IDLE:
        {
            uint8_t IntfNum = LowByte_u16(pSetupPkt->wIndex);
            uint8_t ReportId = LowByte_u16(pSetupPkt->wValue);
            if (IntfNum != gpMouseDb->IntfNum || ReportId != 0 || pSetupPkt->wLength != 0)
            {
                return false;
            }

            gpMouseDb->IdleRate = HighByte_u16(pSetupPkt->wValue);
            gpMouseDb->MaxUnsentReportCnt = ComputeMaxUnsentReportCnt();
            gpMouseDb->UnsentReportCnt = 0;
            return true;
        }

    case CLASS_REQ_GET_PROTOCOL:
        {
            uint8_t IntfNum = LowByte_u16(pSetupPkt->wIndex);
            if (IntfNum != gpMouseDb->IntfNum || pSetupPkt->wValue != 0 || pSetupPkt->wLength != 1)
            {
                return false;
            }

            *(uint8_t *)gpMouseDb->pEp0Buf = gpMouseDb->Protocol;
            Usb_CtrlBulkEpSendDataEx(0, gpMouseDb->pEp0Buf, 1, false, NULL);
            return true;
        }
    case CLASS_REQ_SET_PROTOCOL:
        {
            uint8_t IntfNum = LowByte_u16(pSetupPkt->wIndex);
            if (IntfNum != gpMouseDb->IntfNum || pSetupPkt->wLength != 0)
            {
                return false;
            }

            uint8_t Protocol = pSetupPkt->wValue;
            if (Protocol != HID_BOOT_PROTOCOL && Protocol != HID_REPORT_PROTOCOL)
            {
                return false;
            }

            gpMouseDb->Protocol = Protocol;
            return true;
        }

    case CLASS_REQ_SET_REPORT:
    default:
        {
            return false;
        }
    }
}

static void SofCb(UsbSpd_t Speed, uint16_t SofNum)
{
    if (!gpMouseDb->IsSetCfgDone)
    {
        return;
    }

    uint16_t PollInterval_Sof = 1 << (gpMouseDb->pInitParm->aInterval[Speed] - 1);

    if (SofNum % PollInterval_Sof == 0)
    {
        bool IsReportUpdated = UpdateReport();
        if (IsReportUpdated || gpMouseDb->UnsentReportCnt >= gpMouseDb->MaxUnsentReportCnt)
        {
            TrySendReportOverIntrEp();
            gpMouseDb->UnsentReportCnt = 0;
        }
        else
        {
            ++gpMouseDb->UnsentReportCnt;
        }
    }
}

static void SofCb_Hs(uint16_t SofNum)
{
    SofCb(USBSPD_HS, SofNum);
}

static void SofCb_Fs(uint16_t SofNum)
{
    SofCb(USBSPD_FS, SofNum);
}

static bool UpdateReport(void)
{
    if (gpMouseDb->Protocol == HID_REPORT_PROTOCOL)
    {
        gpMouseDb->CurrReportIdx = !gpMouseDb->CurrReportIdx;
        MouseReport_t *pCurrReport = &gpMouseDb->aReport[gpMouseDb->CurrReportIdx];
        MouseReport_t *pLastReport = &gpMouseDb->aReport[!gpMouseDb->CurrReportIdx];

        gpMouseDb->pInitParm->pfnGetReportCb(pCurrReport);
        return IsMouseStateChanged(pCurrReport, pLastReport);
    }
    else
    {
        gpMouseDb->CurrReportIdx = !gpMouseDb->CurrReportIdx;
        MouseReportAtBoot_t *pCurrReport = &gpMouseDb->aReportAtBoot[gpMouseDb->CurrReportIdx];
        MouseReportAtBoot_t *pLastReport = &gpMouseDb->aReportAtBoot[!gpMouseDb->CurrReportIdx];

        gpMouseDb->pInitParm->pfnGetReportAtBootCb(pCurrReport);
        return IsMouseStateChangedAtBoot(pCurrReport, pLastReport);
    }
}

static bool TrySendReportOverIntrEp(void)
{
    if (gpMouseDb->IsIntrEpSending)
    {
        return false;
    }

    if (gpMouseDb->Protocol == HID_REPORT_PROTOCOL)
    {
        memcpy(gpMouseDb->pIntrEpBuf, &gpMouseDb->aReport[gpMouseDb->CurrReportIdx], MOUSE_REPORT_BYTES);
        Usb_IsoIntrEpSendDataEx(gpMouseDb->IntrEpIdx, gpMouseDb->pIntrEpBuf, MOUSE_REPORT_BYTES,
                                IntrEpSendCmplCb);
    }
    else
    {
        memcpy(gpMouseDb->pIntrEpBuf, &gpMouseDb->aReportAtBoot[gpMouseDb->CurrReportIdx],
               MOUSE_REPORT_BYTES_AT_BOOT);
        Usb_IsoIntrEpSendDataEx(gpMouseDb->IntrEpIdx, gpMouseDb->pIntrEpBuf, MOUSE_REPORT_BYTES_AT_BOOT,
                                IntrEpSendCmplCb);
    }

    gpMouseDb->IsIntrEpSending = true;

    return true;
}

static void SendReportOverCtrlEp(uint16_t BytesRequest)
{
    uint32_t BytesReturn;
    if (gpMouseDb->Protocol == HID_REPORT_PROTOCOL)
    {
        BytesReturn = Min2(BytesRequest, MOUSE_REPORT_BYTES);
        memcpy(gpMouseDb->pIntrEpBuf, &gpMouseDb->aReport[gpMouseDb->CurrReportIdx], BytesReturn);

    }
    else
    {
        BytesReturn = Min2(BytesRequest, MOUSE_REPORT_BYTES_AT_BOOT);
        memcpy(gpMouseDb->pIntrEpBuf, &gpMouseDb->aReportAtBoot[gpMouseDb->CurrReportIdx], BytesReturn);
    }
    Usb_CtrlBulkEpSendDataEx(0, gpMouseDb->pIntrEpBuf, BytesReturn, (BytesReturn < BytesRequest), NULL);
}

static void IntrEpSendCmplCb(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesSent)
{
    gpMouseDb->IsIntrEpSending = false;
}

static inline bool IsMouseStateChanged(const MouseReport_t *pCurrReport,
                                       const MouseReport_t *pLastReport)
{
    return pCurrReport->X != 0 || pCurrReport->Y != 0 || pCurrReport->Wheel != 0 ||
           pCurrReport->Btn1 != pLastReport->Btn1 ||
           pCurrReport->Btn2 != pLastReport->Btn2 ||
           pCurrReport->Btn3 != pLastReport->Btn3;
}

static inline bool IsMouseStateChangedAtBoot(const MouseReportAtBoot_t *pCurrReport,
                                             const MouseReportAtBoot_t *pLastReport)
{
    return pCurrReport->X != 0 || pCurrReport->Y != 0 ||
           pCurrReport->Btn1 != pLastReport->Btn1 ||
           pCurrReport->Btn2 != pLastReport->Btn2 ||
           pCurrReport->Btn3 != pLastReport->Btn3;
}

// Update gpMouseDb->IdleRate before invoking the function.
static uint32_t ComputeMaxUnsentReportCnt(void)
{
    uint32_t MaxUnsentTime_us = (gpMouseDb->IdleRate == 0) ? MAX_NO_REPORT_TIME_us :
                                (gpMouseDb->IdleRate * 4000);


    uint32_t SofPeriod_us = (gpMouseDb->EnumedSpeed == USBSPD_HS) ? MICROFRAME_PEROID_us :
                            FRAME_PERIOD_us;
    uint32_t PollPeriod_Sof = 1 << (gpMouseDb->pInitParm->aInterval[gpMouseDb->EnumedSpeed] - 1);

    uint32_t PollPeriod_us = PollPeriod_Sof * SofPeriod_us;

    return MaxUnsentTime_us / PollPeriod_us;
}


