#include "usb_app_api.h"
#include "usb_msc_disk.h"
#include "usb_driver.h"
#include "os_mem.h"
#include <string.h>


//// Configurable Macro ////
#define MAX_BLOCK_CNT_PER_XFER  8



//// Non-configurable Macro ////
#define EP0_BUF_BYTES  4
#define DATA_BUF_BYTES  (MAX_BLOCK_CNT_PER_XFER * 512)

#define BULK_EP_MPS_HS  512
#define BULK_EP_MPS_FS  64

#define REQUEST_SENSE_DATA_BYTES  18



//// Global Const ////
typedef struct
{
    IntfDesc_t IntfDesc;
    EpDesc_t InEpDesc;
    EpDesc_t OutEpDesc;
} __attribute__((packed)) DiskDescSet_t;

static const DiskDescSet_t kDiskDescSetPrototype =
{
    .IntfDesc = {
        .bLength = sizeof(kDiskDescSetPrototype.IntfDesc),
        .bDescriptorType = USB_DT_INTERFACE,
        .bInterfaceNumber = TO_BE_SET,
        .bAlternateSetting = 0,
        .bNumEndpoints = 2,
        .bInterfaceClass = USB_CLASS_MASS_STORAGE,
        .bInterfaceSubClass = 0x06, // SCSI command set.
        .bInterfaceProtocol = 0x50, // Bulk only transfer.
        .iInterface = TO_BE_SET,
    },
    .InEpDesc = {
        .bLength = sizeof(kDiskDescSetPrototype.InEpDesc),
        .bDescriptorType = USB_DT_ENDPOINT,
        .bEndpointAddress_b = {
            .EpIdx = TO_BE_SET,
            .Reserved = 0,
            .Direction = EPDESC_DIR_IN,
        },
        .bmAttributes_b = {
            .XferType = EPDESC_XFERTYPE_BULK,
            .SynchronizationType = 0,
            .UsageType = 0,
            .Reserved = 0,
        },
        .wMaxPacketSize_b = {
            .Mps = TO_BE_SET, // 512 for HS, and 64 for FS.
            .AdditionalTransaction = 0,
            .Reserved = 0,
        },
        .bInterval = 0,
    },
    .OutEpDesc = {
        .bLength = sizeof(kDiskDescSetPrototype.OutEpDesc),
        .bDescriptorType = USB_DT_ENDPOINT,
        .bEndpointAddress_b = {
            .EpIdx = TO_BE_SET,
            .Reserved = 0,
            .Direction = EPDESC_DIR_OUT,
        },
        .bmAttributes_b = {
            .XferType = EPDESC_XFERTYPE_BULK,
            .SynchronizationType = 0,
            .UsageType = 0,
            .Reserved = 0,
        },
        .wMaxPacketSize_b = {
            .Mps = TO_BE_SET, // 512 for HS, and 64 for FS.
            .AdditionalTransaction = 0,
            .Reserved = 0,
        },
        .bInterval = 0,
    },
};

static const InquiryData_t kInquiryData =
{
    .PeripheralDeviceType = 0, // Direct Access Device
    .Reserved0 = 0,
    .Reserved1 = 0,
    .RMB = 1, // Removable.
    .AnsiVersion = 0,
    .EcmaVersion = 0,
    .IsoVersion = 0,
    .ResponseDataFormat = 1,
    .Reserved2 = 0,

    .AdditionalLength = 31,
    .Reserved3 = {0},
    .VendorInformation = {'R', 'e', 'a', 'l', 't', 'e', 'k', ' '},
    .ProductInformation = {'R', 'T', 'L', '8', '7', '6', '3', 'E', 'W', ' ', 'D', 'i', 's', 'k', ' ', ' '},
    .ProductRevisionLevel = {'1', '.', '0', ' '},
};

static const CapList_t kCapList =
{
    .Reserved1 = {0},
    .CapacityListLength = 8,
    .NumberOfBlocks = {0x80, 0x00, 0x00, 0x00}, // Big endian 0x80000000.
    .DescriptorCode = 3,
    .BlockLength = {0x00, 0x02, 0x00}, // Big endian 0x200.
};

static const uint8_t kaRequestSenseWhenNotEjected[] = {0xf0, 0x00, 0x05, 0x00, 0x00, 0x00, 0x00, 0x0a, 0x00, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00};
STATIC_ASSERT(sizeof(kaRequestSenseWhenNotEjected) == REQUEST_SENSE_DATA_BYTES);
static const uint8_t kaRequestSenseWhenEjected[] = {0xf0, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x0a, 0x00, 0x00, 0x00, 0x00, 0x3a, 0x00, 0x00, 0x00, 0x00, 0x00};
STATIC_ASSERT(sizeof(kaRequestSenseWhenEjected) == REQUEST_SENSE_DATA_BYTES);



//// Global Variable ////
static struct
{
    //>> Following fields is initialized in UsbMscDisk_Init().
    const DiskInitParm_t *pInitParm;
    Fnc_t aFnc[USBSPD_CNT];

    void *pEp0Buf;
    Cbw_t *pCbwBuf;
    void *pDataBuf;
    Csw_t *pCswBuf;

    //>> Following fields is initialized in EnumDoneCb().
    UsbSpd_t EnumedSpeed;
    // Duduced by aFnc and EnumedSpeed. Duplicated at here for fast access.
    uint8_t IntfNum;
    uint8_t InEpIdx;
    uint8_t OutEpIdx;

    //>> Following fields is initialized in SetCfgDoneCb().
    uint32_t StartBlock;
    uint32_t RemainBlockCnt;

    bool IsEjected;
} *gpDiskDb;



//// Function Declaration ////
static void EnumDoneCb(UsbSpd_t Speed);
static void EnumDoneCb_Hs(void);
static void EnumDoneCb_Fs(void);
static void SetCfgDoneCb(uint8_t CfgValue);
static bool ClassVendorReqCb(const SetupPkt_t *pSetupPkt);

static inline void RcvCbw(void);
static inline void SendCsw(void);

static void RcvCbwCmplCb(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesRcved);
static void SendReplyCmplCb(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesSent);
static void SendDataCmplCb(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesSent);
static void RcvDataCmplCb(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesRcved);
static void SendCswCmplCb(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesSent);

static void EpHaltClearCb(uint8_t EpAddr);



//// Function Definition ////
void UsbMscDisk_Init(const DiskInitParm_t *pParm)
{
    gpDiskDb = os_mem_zalloc(OS_MEM_TYPE_SHARING, sizeof(*gpDiskDb));
    ASSERT(gpDiskDb != NULL);

    gpDiskDb->pInitParm = pParm;

    gpDiskDb->pEp0Buf = os_mem_zalloc(OS_MEM_TYPE_SHARING, EP0_BUF_BYTES);
    gpDiskDb->pCbwBuf = os_mem_zalloc(OS_MEM_TYPE_SHARING, sizeof(*gpDiskDb->pCbwBuf));
    gpDiskDb->pDataBuf = os_mem_zalloc(OS_MEM_TYPE_SHARING, DATA_BUF_BYTES);
    gpDiskDb->pCswBuf = os_mem_zalloc(OS_MEM_TYPE_SHARING, sizeof(*gpDiskDb->pCswBuf));
    ASSERT(gpDiskDb->pEp0Buf != NULL && gpDiskDb->pCbwBuf != NULL &&
           gpDiskDb->pDataBuf != NULL && gpDiskDb->pCswBuf != NULL);

    for (UsbSpd_t Speed = USBSPD_HS; Speed < USBSPD_CNT; ++Speed)
    {
        // 1. Allocate ep needed. Get unused interface number and string descriptor index.
        uint16_t Mps = (Speed == USBSPD_HS) ? BULK_EP_MPS_HS : BULK_EP_MPS_FS;
        uint8_t BulkInEpIdx, BulkOutEpIdx;
        Usb_AllocInEp(Speed, EPTYPE_BULK, Mps, &BulkInEpIdx);
        Usb_AllocOutEp(Speed, &BulkOutEpIdx);

        uint8_t IntfNum = Usb_GetNextUnusedIntfNum(Speed);

        uint8_t StrIdx = Usb_GetNextUnsedStrDescIdx(Speed);

        // 2. Generate decriptor set.
        DiskDescSet_t *pDescSet = os_mem_alloc(OS_MEM_TYPE_SHARING, sizeof(*pDescSet));
        if (pDescSet == NULL)
        {
            ASSERT(0);
            return;
        }
        *pDescSet = kDiskDescSetPrototype;

        pDescSet->IntfDesc.bInterfaceNumber = IntfNum;
        pDescSet->IntfDesc.iInterface = StrIdx;

        pDescSet->InEpDesc.bEndpointAddress_b.EpIdx = BulkInEpIdx;
        pDescSet->InEpDesc.wMaxPacketSize_b.Mps = Mps;

        pDescSet->OutEpDesc.bEndpointAddress_b.EpIdx = BulkOutEpIdx;
        pDescSet->OutEpDesc.wMaxPacketSize_b.Mps = Mps;

        // 3. Generate function, and add function.
        gpDiskDb->aFnc[Speed].pDescSet = pDescSet;
        gpDiskDb->aFnc[Speed].DescSetBytes = sizeof(*pDescSet);

        gpDiskDb->aFnc[Speed].pfnEnumDoneCb = (Speed == USBSPD_HS) ? EnumDoneCb_Hs : EnumDoneCb_Fs;
        gpDiskDb->aFnc[Speed].pfnDisconnectCb = NULL;
        gpDiskDb->aFnc[Speed].pfnSetCfgDoneCb = SetCfgDoneCb;
        gpDiskDb->aFnc[Speed].pfnSetIntfDoneCb = NULL;
        gpDiskDb->aFnc[Speed].pfnGetDescCb = NULL;
        gpDiskDb->aFnc[Speed].pfnClassVendorReqCb = ClassVendorReqCb;
        gpDiskDb->aFnc[Speed].pfnSofCb = NULL;
        gpDiskDb->aFnc[Speed].pfnSuspendCb = NULL;
        gpDiskDb->aFnc[Speed].pfnResumeCb = NULL;

        Usb_AddFnc(Speed, &gpDiskDb->aFnc[Speed]);

        // 4. Add string (descriptor).
        Usb_AddStr(Speed, StrIdx, L"Realtek U-Disk");
    }
}


static void EnumDoneCb(UsbSpd_t Speed)
{
    gpDiskDb->EnumedSpeed = Speed;
    const DiskDescSet_t *pDiskDescSet = gpDiskDb->aFnc[Speed].pDescSet;

    gpDiskDb->IntfNum = pDiskDescSet->IntfDesc.bInterfaceNumber;
    gpDiskDb->InEpIdx = pDiskDescSet->InEpDesc.bEndpointAddress_b.EpIdx;
    gpDiskDb->OutEpIdx = pDiskDescSet->OutEpDesc.bEndpointAddress_b.EpIdx;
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
    if (CfgValue == 0)
    {
        return;
    }

    gpDiskDb->StartBlock = 0;
    gpDiskDb->RemainBlockCnt = 0;
    gpDiskDb->IsEjected = false;

    RcvCbw();
}

static bool ClassVendorReqCb(const SetupPkt_t *pSetupPkt)
{
    if (pSetupPkt->wIndex == gpDiskDb->IntfNum)
    {
        if (pSetupPkt->bRequest == USB_REQ_GET_MAX_LUN)
        {
            uint8_t *pMaxLun = gpDiskDb->pEp0Buf;
            *pMaxLun = 0;
            Usb_CtrlBulkEpSendDataEx(0, pMaxLun, 1, false, NULL);
            return true;
        }
        else if (pSetupPkt->bRequest == USB_REQ_BULK_ONLY_MASS_STORAGE_RESET)
        {
            return true;
        }
    }
    return false;
}

static inline void RcvCbw(void)
{
    Usb_CtrlBulkEpRcvDataEx(gpDiskDb->OutEpIdx, gpDiskDb->pCbwBuf, CBW_BYTES, RcvCbwCmplCb);
}

static inline void SendCsw(void)
{
    Usb_CtrlBulkEpSendDataEx(gpDiskDb->InEpIdx, gpDiskDb->pCswBuf, CSW_BYTES, false, SendCswCmplCb);
}

static void RcvCbwCmplCb(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesRcved)
{
    if (Res != USBCBRES_OK)
    {
        return;
    }
    ASSERT(EpIdx == gpDiskDb->OutEpIdx && pBuf == gpDiskDb->pCbwBuf && BytesRcved == CBW_BYTES);

    Cbw_t *pCbw = pBuf;

    // Generate CSW according to CBW.
    gpDiskDb->pCswBuf->dCSWSignature = CSW_SIGNATURE;
    gpDiskDb->pCswBuf->dCSWTag = pCbw->dCBWTag;
    gpDiskDb->pCswBuf->dCSWDataResidue = 0; // May set to 1 when receiving unknown command.
    gpDiskDb->pCswBuf->bCSWStatus = 0; // Command passed.

    USB_PRINT_INFO1("Receive CBW. UFI OP: 0x%x", pCbw->CBWCB[0]);

    switch (pCbw->CBWCB[0])
    {
    case UFI_OP_READ10:
    case UFI_OP_READ12:
        {
            gpDiskDb->StartBlock = GetBigEndianU32From(&pCbw->CBWCB[2]);
            gpDiskDb->RemainBlockCnt = (pCbw->CBWCB[0] == UFI_OP_READ10) ?
                                       GetBigEndianU16From(&pCbw->CBWCB[7]) : GetBigEndianU32From(&pCbw->CBWCB[6]);

            uint32_t BlockCntToSend = Min2(gpDiskDb->RemainBlockCnt, MAX_BLOCK_CNT_PER_XFER);
            gpDiskDb->pInitParm->pfnReadDiskCb(gpDiskDb->StartBlock, BlockCntToSend, gpDiskDb->pDataBuf);
            Usb_CtrlBulkEpSendDataEx(gpDiskDb->InEpIdx, gpDiskDb->pDataBuf, BlockCntToSend * BLOCK_BYTES, false,
                                     SendDataCmplCb);

            gpDiskDb->StartBlock += BlockCntToSend;
            gpDiskDb->RemainBlockCnt -= BlockCntToSend;
            break;
        }

    case UFI_OP_WRITE10:
    case UFI_OP_WRITE12:
        {
            gpDiskDb->StartBlock = GetBigEndianU32From(&pCbw->CBWCB[2]);
            gpDiskDb->RemainBlockCnt = (pCbw->CBWCB[0] == UFI_OP_WRITE10) ?
                                       GetBigEndianU16From(&pCbw->CBWCB[7]) : GetBigEndianU32From(&pCbw->CBWCB[6]);

            uint32_t BlockCntToRcv = Min2(gpDiskDb->RemainBlockCnt, MAX_BLOCK_CNT_PER_XFER);
            Usb_CtrlBulkEpRcvDataEx(gpDiskDb->OutEpIdx, gpDiskDb->pDataBuf, BlockCntToRcv * BLOCK_BYTES,
                                    RcvDataCmplCb);
            break;
        }

    case UFI_OP_INQUIRY:
        {
            memcpy(gpDiskDb->pDataBuf, &kInquiryData, sizeof(kInquiryData));
            Usb_CtrlBulkEpSendDataEx(gpDiskDb->InEpIdx, gpDiskDb->pDataBuf, sizeof(kInquiryData), false,
                                     SendReplyCmplCb);
            break;
        }

    case UFI_OP_READ_FORMAT_CAPACITIES:
        {
            memcpy(gpDiskDb->pDataBuf, &kCapList, sizeof(kCapList));
            Usb_CtrlBulkEpSendDataEx(gpDiskDb->InEpIdx, gpDiskDb->pDataBuf, sizeof(kCapList), false,
                                     SendReplyCmplCb);
            break;
        }

    case UFI_OP_READ_CAPACITIY:
        {
            uint32_t LastBlockAddr = gpDiskDb->pInitParm->pfnGetDiskBlockCntCb() - 1;

            ReadCapData_t *pReadCapData = gpDiskDb->pDataBuf;
            pReadCapData->LastLogicalBlockAddress[0] = (LastBlockAddr >> 24) & 0xff;
            pReadCapData->LastLogicalBlockAddress[1] = (LastBlockAddr >> 16) & 0xff;
            pReadCapData->LastLogicalBlockAddress[2] = (LastBlockAddr >> 8) & 0xff;
            pReadCapData->LastLogicalBlockAddress[3] = LastBlockAddr & 0xff;
            pReadCapData->BlockLengthInBytes[0] = 0x00;  // big endian 0x200
            pReadCapData->BlockLengthInBytes[1] = 0x00;
            pReadCapData->BlockLengthInBytes[2] = 0x02;
            pReadCapData->BlockLengthInBytes[3] = 0x00;

            Usb_CtrlBulkEpSendDataEx(gpDiskDb->InEpIdx, gpDiskDb->pDataBuf, sizeof(*pReadCapData), false,
                                     SendReplyCmplCb);
            break;
        }

    case UFI_OP_REQUEST_SENSE:
        {
            const void *pRequstSenseData = gpDiskDb->IsEjected ? kaRequestSenseWhenEjected :
                                           kaRequestSenseWhenNotEjected;
            memcpy(gpDiskDb->pDataBuf, pRequstSenseData, REQUEST_SENSE_DATA_BYTES);
            Usb_CtrlBulkEpSendDataEx(gpDiskDb->InEpIdx, gpDiskDb->pDataBuf, REQUEST_SENSE_DATA_BYTES, false,
                                     SendReplyCmplCb);
            break;
        }

    case UFI_OP_TEST_UNIT_READY:
        {
            gpDiskDb->pCswBuf->bCSWStatus = gpDiskDb->IsEjected ? 1 : 0;
            SendCsw();
            break;
        }

    case UFI_OP_PREVENT_ALLOW_MEDIUM_REMOVAL:
        {
            SendCsw();
            break;
        }

    case UFI_OP_MODE_SENSE6:
        {
            ModeParmHdr_t *pData = (ModeParmHdr_t *)gpDiskDb->pDataBuf;
            memset(pData, 0, sizeof(*pData));
            pData->ModeDataLength = 0x03;
            pData->MdeiumType = 0x00;
            pData->DeviceSpecificParameter = gpDiskDb->pInitParm->IsReadOnly ? 0x80 : 0x00;
            pData->BlockDescriptorLength = 0x00;
            Usb_CtrlBulkEpSendDataEx(gpDiskDb->InEpIdx, gpDiskDb->pDataBuf, sizeof(*pData), false,
                                     SendReplyCmplCb);
            break;
        }

    case UFI_OP_START_STOP_UNIT:
        {
            gpDiskDb->IsEjected = (pCbw->CBWCB[4] & BIT1) ? true : false;
            SendCsw();
            break;
        }

    default:
        {
            USB_PRINT_INFO0("USB exception! Undefined UFI command!");
            if (pCbw->bmCBWFlags & 0x80)   // IN
            {
                Usb_StallInEp(gpDiskDb->InEpIdx, EpHaltClearCb);
            }
            else     // Out
            {
                Usb_StallOutEp(gpDiskDb->OutEpIdx, EpHaltClearCb);
            }
            break;
        }
    }
}

static void SendReplyCmplCb(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesSent)
{
    if (Res != USBCBRES_OK)
    {
        return;
    }
    SendCsw();
}

static void SendDataCmplCb(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesSent)
{
    if (Res != USBCBRES_OK)
    {
        return;
    }

    if (gpDiskDb->RemainBlockCnt == 0)
    {
        SendCsw();
    }
    else
    {
        uint32_t BlockCntToSend = Min2(gpDiskDb->RemainBlockCnt, MAX_BLOCK_CNT_PER_XFER);
        gpDiskDb->pInitParm->pfnReadDiskCb(gpDiskDb->StartBlock, BlockCntToSend, gpDiskDb->pDataBuf);
        Usb_CtrlBulkEpSendDataEx(gpDiskDb->InEpIdx, gpDiskDb->pDataBuf, BlockCntToSend * BLOCK_BYTES, false,
                                 SendDataCmplCb);

        gpDiskDb->StartBlock += BlockCntToSend;
        gpDiskDb->RemainBlockCnt -= BlockCntToSend;
    }
}

static void RcvDataCmplCb(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesRcved)
{
    if (Res != USBCBRES_OK)
    {
        return;
    }
    // ASSERT(BytesRcved % BLOCK_BYTES == 0);
    uint32_t BlockRcvd = BytesRcved / BLOCK_BYTES;
    ASSERT(BlockRcvd <= gpDiskDb->RemainBlockCnt);

    gpDiskDb->pInitParm->pfnWriteDiskCb(gpDiskDb->StartBlock, BlockRcvd, pBuf);

    gpDiskDb->StartBlock += BlockRcvd;
    gpDiskDb->RemainBlockCnt -= BlockRcvd;

    if (gpDiskDb->RemainBlockCnt == 0)
    {
        SendCsw();
    }
    else
    {
        uint32_t BlockCntToRcv = Min2(gpDiskDb->RemainBlockCnt, MAX_BLOCK_CNT_PER_XFER);
        Usb_CtrlBulkEpRcvDataEx(gpDiskDb->OutEpIdx, gpDiskDb->pDataBuf, BlockCntToRcv * BLOCK_BYTES,
                                RcvDataCmplCb);
    }
}

static void SendCswCmplCb(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesSent)
{
    if (Res != USBCBRES_OK)
    {
        return;
    }
    RcvCbw();
}

static void EpHaltClearCb(uint8_t EpAddr)
{
    SendCsw();
}



