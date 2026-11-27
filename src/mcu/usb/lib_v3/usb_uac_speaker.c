#include "usb_app_api.h"
#include "usb_uac_speaker.h"
#include "usb_driver.h"
#include "usb_chapter9.h"
#include "os_mem.h"



//// Configurable Macro ////
#define STREAM_CNT  1
#define LOGIC_CHANNEL_CNT  2  // Stereo.
#define SUPPORTED_SAMPLING_FREQUENCY_CNT  2
#define SAMPLING_FREQUENCY_0  44100
#define SAMPLING_FREQUENCY_1  48000

#define CHANNEL_CONFIG  0x3  // bit0: Left Front(L). bit1: Right Front(R).
#define BIT_RESOLUTION  16  // Can be 8, 16, 24, 32

#define INPUT_TERMINAL_ID  1
#define FEATURE_UNIT_ID  2
#define OUTPUT_TERMINAL_ID  3


//// Non-configurable Macro ////
// Assume that ISO EP interval is always 1ms, and SAMPLING_FREQUENCY_1 is the max sampling frequency.
#define MAX_POSSIBLE_AUDIO_PKT_BYTES  (RoundUpDiv(SAMPLING_FREQUENCY_1,1000) * (BIT_RESOLUTION/8) *  LOGIC_CHANNEL_CNT)

#define EP0_BUF_BYTES  64 // There may be some redundancy.
#define ISO_EP_BUF_BYTES  MAX_POSSIBLE_AUDIO_PKT_BYTES


//// Global Const ////
typedef struct
{
    //>> Audio Control Interface
    IntfDesc_t StdAcIntfDesc;
    CsAcIntfHdrDesc_t(STREAM_CNT) CsAcIntfHdrDesc;
    InputTerminalDesc_t InputTermianlDesc;
    FeatureUnitDesc_t(LOGIC_CHANNEL_CNT) FeatureUnitDesc;
    OutputTerminalDesc_t OutputTermianlDesc;

    //>> Audio Stream Interface
    IntfDesc_t StdAsIntfDesc0;
    IntfDesc_t StdAsIntfDesc1;
    CsAsIntfDesc_t CsAsIntfDesc;
    TypeIFormatTypeDesc_t(SUPPORTED_SAMPLING_FREQUENCY_CNT) TypeIFormatTypeDesc;
    UacEpDesc_t StdAsIsoAuDataEpDesc;
    CsAsIsoAuDataEpDesc_t CsAsIsoAuDataEpDesc;
} __attribute__((packed)) SpkDescSet_t;


static const SpkDescSet_t kSpkDescSetPrototype =
{
    //>> Audio Control Interface
    .StdAcIntfDesc = {
        .bLength = sizeof(kSpkDescSetPrototype.StdAcIntfDesc),
        .bDescriptorType = USB_DT_INTERFACE,
        .bInterfaceNumber = TO_BE_SET,
        .bAlternateSetting = 0,
        .bNumEndpoints = 0,
        .bInterfaceClass = USB_CLASS_AUDIO,
        .bInterfaceSubClass = UAC_SUBCLASS_AUDIOCONTROL,
        .bInterfaceProtocol = 0,
        .iInterface = TO_BE_SET,
    },
    .CsAcIntfHdrDesc = {
        .bLength = sizeof(kSpkDescSetPrototype.CsAcIntfHdrDesc),
        .bDescriptorType = UAC_DT_CS_INTERFACE,
        .bDescriptorSubtype = UAC_HEADER,
        .bcdADC = 0x0100,
        .wTotalLength = sizeof(kSpkDescSetPrototype.CsAcIntfHdrDesc) +
        sizeof(kSpkDescSetPrototype.InputTermianlDesc) +
        sizeof(kSpkDescSetPrototype.FeatureUnitDesc) +
        sizeof(kSpkDescSetPrototype.OutputTermianlDesc),
        .bInCollection = STREAM_CNT,
        .baInterfaceNr = {TO_BE_SET},
    },
    .InputTermianlDesc = {
        .bLength = sizeof(kSpkDescSetPrototype.InputTermianlDesc),
        .bDescriptorType = UAC_DT_CS_INTERFACE,
        .bDescriptorSubtype = UAC_INPUT_TERMINAL,
        .bTerminalID = INPUT_TERMINAL_ID,
        .wTerminalType = UAC_USB_TERMINAL_STREAMING,
        .bAssocTerminal = 0,
        .bNrChannels = LOGIC_CHANNEL_CNT,
        .wChannelConfig = CHANNEL_CONFIG,
        .iChannelNames = 0,
        .iTerminal = 0,
    },
    .FeatureUnitDesc = {
        . bLength = sizeof(kSpkDescSetPrototype.FeatureUnitDesc),
        . bDescriptorType = UAC_DT_CS_INTERFACE,
        . bDescriptorSubtype = UAC_FEATURE_UNIT,
        . bUnitID = FEATURE_UNIT_ID,
        . bSourceID = INPUT_TERMINAL_ID,
        . bControlSize = 2,
        . bmaControls = {0x3, 0x0, 0x0}, // bit0: Mute; bit1: Volume.
        . iFeature = 0,
    },
    .OutputTermianlDesc = {
        . bLength = sizeof(kSpkDescSetPrototype.OutputTermianlDesc),
        . bDescriptorType = UAC_DT_CS_INTERFACE,
        . bDescriptorSubtype = UAC_OUTPUT_TERMINAL,
        . bTerminalID = OUTPUT_TERMINAL_ID,
        . wTerminalType = UAC_OUTPUT_TERMINAL_SPEAKER,
        . bAssocTerminal = 0,
        . bSourceID = FEATURE_UNIT_ID,
        . iTerminal = 0,
    },

    //>> Audio Stream Interface
    .StdAsIntfDesc0 = {
        .bLength = sizeof(kSpkDescSetPrototype.StdAsIntfDesc0),
        .bDescriptorType = USB_DT_INTERFACE,
        .bInterfaceNumber = TO_BE_SET,
        .bAlternateSetting = 0,
        .bNumEndpoints = 0,
        .bInterfaceClass = USB_CLASS_AUDIO,
        .bInterfaceSubClass = UAC_SUBCLASS_AUDIOSTREAMING,
        .bInterfaceProtocol = 0,
        .iInterface = TO_BE_SET,
    },
    .StdAsIntfDesc1 = {
        .bLength = sizeof(kSpkDescSetPrototype.StdAsIntfDesc1),
        .bDescriptorType = USB_DT_INTERFACE,
        .bInterfaceNumber = TO_BE_SET,
        .bAlternateSetting = 1,
        .bNumEndpoints = 1,
        .bInterfaceClass = USB_CLASS_AUDIO,
        .bInterfaceSubClass = UAC_SUBCLASS_AUDIOSTREAMING,
        .bInterfaceProtocol = 0,
        .iInterface = TO_BE_SET,
    },
    .CsAsIntfDesc = {
        .bLength = sizeof(kSpkDescSetPrototype.CsAsIntfDesc),
        .bDescriptorType = UAC_DT_CS_INTERFACE,
        .bDescriptorSubtype = UAC_AS_GENERAL,
        .bTerminalLink = INPUT_TERMINAL_ID,
        .bDelay = 0,
        .wFormatTag = UAC_FORMAT_TYPE_I_PCM,
    },
    .TypeIFormatTypeDesc = {
        .bLength = sizeof(kSpkDescSetPrototype.TypeIFormatTypeDesc),
        .bDescriptorType = UAC_DT_CS_INTERFACE,
        .bDescriptorSubtype = UAC_FORMAT_TYPE,
        .bFormatType = UAC_FORMAT_TYPE_I,
        .bNrChannels = LOGIC_CHANNEL_CNT,
        .bSubframeSize = BIT_RESOLUTION / 8,
        .bBitResolution = BIT_RESOLUTION,
        .bSamFreqType = SUPPORTED_SAMPLING_FREQUENCY_CNT,
        .tSamFreq = {
            {SAMPLING_FREQUENCY_0 & 0xff, (SAMPLING_FREQUENCY_0 >> 8) & 0xff, (SAMPLING_FREQUENCY_0 >> 16) & 0xff},
            {SAMPLING_FREQUENCY_1 & 0xff, (SAMPLING_FREQUENCY_1 >> 8) & 0xff, (SAMPLING_FREQUENCY_1 >> 16) & 0xff},
        },
    },
    .StdAsIsoAuDataEpDesc = {
        .bLength = sizeof(kSpkDescSetPrototype.StdAsIsoAuDataEpDesc),
        .bDescriptorType = USB_DT_ENDPOINT,
        .bEndpointAddress_b = {
            .EpIdx = TO_BE_SET,
            .Reserved = 0,
            .Direction = EPDESC_DIR_OUT,
        },
        .bmAttributes_b = {
            .XferType = EPDESC_XFERTYPE_ISO,
            .SynchronizationType = EPDESC_SYNCTYPE_ASYNC,
            .UsageType = EPDESC_USAGETYPE_DATA_EP,
            .Reserved = 0,
        },
        .wMaxPacketSize_b = {
            .Mps = 256, // Biggest audio stream bytes is 48 Sam/ms * 2 Byte/Sam * 2 Channel = 192 Byte/ms
            .AdditionalTransaction = 0,
            .Reserved = 0,
        },
        .bInterval = TO_BE_SET, // Set to 1ms. For Hs, bInterval = 4; For Fs, bInterval = 1;
        .bRefresh = 0,
        .bSynchAddress = 0,
    },
    .CsAsIsoAuDataEpDesc = {
        . bLength = sizeof(kSpkDescSetPrototype.CsAsIsoAuDataEpDesc),
        . bDescriptorType = UAC_DT_CS_ENDPOINT,
        . bDescriptorSubtype = UAC_EP_GENERAL,
        . bmAttributes = 0x1, // bit0: Sample Freq; bit1: Pitch.
        . bLockDelayUnits = 0,
        . wLockDelay = 0,
    },
};



//// Global Variable ////
static struct
{
    //>> Following fields is initialized in UsbUacSpk_Init().
    const SpkInitParm_t *pInitParm;
    Fnc_t aFnc[USBSPD_CNT];

    void *pEp0Buf;
    void *pIsoEpBuf;

    //>> Following fields is initialized in EnumDoneCb().
    UsbSpd_t EnumedSpeed;
    // Duduced by aFnc and EnumedSpeed. Duplicated at here for fast access.
    uint8_t AcIntfNum;
    uint8_t AsIntfNum;
    uint8_t IsoEpIdx;
} *gpSpkDb;



//// Function Declaration ////
static void EnumDoneCb(UsbSpd_t Speed);
static void EnumDoneCb_Hs(void);
static void EnumDoneCb_Fs(void);
static void SetCfgDoneCb(uint8_t CfgValue);
static void SetIntfDoneCb(uint8_t IntfNum, uint8_t AltSetting);
static bool ClassVendorReqCb(const SetupPkt_t *pSetupPkt);

static void SendVolumeOverCtrlEp(uint16_t BytesRequest);
static void RcvVolumeOverCtrlEp(uint16_t BytesRequest);
static void SendMuteOverCtrlEp(uint16_t BytesRequest);
static void RcvMuteOverCtrlEp(uint16_t BytesRequest);
static void SendMaxVolumeOverCtrlEp(uint16_t BytesRequest);
static void SendMinVolumeOverCtrlEp(uint16_t BytesRequest);
static void SendVolumeResolutionOverCtrlEp(uint16_t BytesRequest);
static void SendSampleFreqOverCtrlEp(uint16_t BytesRequest);
static void RcvSampleFreqOverCtrlEp(uint16_t BytesRequest);

static void RcvAudioOverIsoEp(void);

static void RcvMuteCmplCb(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesRcved);
static void RcvVolumeCmplCb(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesRcved);
static void RcvSampleFreqCmplCb(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesRcved);

static void RcvAudioCmplCb(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesRcved);



//// Function Definition ////
void UsbUacSpk_Init(const SpkInitParm_t *pParm)
{
    gpSpkDb = os_mem_zalloc(OS_MEM_TYPE_SHARING, sizeof(*gpSpkDb));
    ASSERT(gpSpkDb != NULL);

    gpSpkDb->pInitParm = pParm;

    gpSpkDb->pEp0Buf = os_mem_zalloc(OS_MEM_TYPE_SHARING, EP0_BUF_BYTES);
    gpSpkDb->pIsoEpBuf = os_mem_zalloc(OS_MEM_TYPE_SHARING, ISO_EP_BUF_BYTES);
    ASSERT(gpSpkDb->pEp0Buf != NULL && gpSpkDb->pIsoEpBuf != NULL);

    for (UsbSpd_t Speed = USBSPD_HS; Speed < USBSPD_CNT; ++Speed)
    {
        // 1. Allocate ep needed. Get unused interface number and string descriptor index.
        uint8_t IsoEpIdx;
        Usb_AllocOutEp(Speed, &IsoEpIdx);

        uint8_t UnusedIntfNum = Usb_GetNextUnusedIntfNum(Speed);
        const uint8_t AcIntfNum = UnusedIntfNum++;
        const uint8_t AsIntfNum = UnusedIntfNum;

        uint8_t UnusedStrIdx = Usb_GetNextUnsedStrDescIdx(Speed);
        const uint8_t AcIntfStrIdx = UnusedStrIdx++;
        const uint8_t AsIntfStrIdx = UnusedStrIdx;

        // 2. Generate decriptor set.
        SpkDescSet_t *pDescSet = os_mem_alloc(OS_MEM_TYPE_SHARING, sizeof(*pDescSet));
        if (pDescSet == NULL)
        {
            ASSERT(0);
            return;
        }
        *pDescSet = kSpkDescSetPrototype;

        pDescSet->StdAcIntfDesc.bInterfaceNumber = AcIntfNum;
        pDescSet->StdAcIntfDesc.iInterface = AcIntfStrIdx;

        pDescSet->CsAcIntfHdrDesc.baInterfaceNr[0] = AsIntfNum;

        pDescSet->StdAsIntfDesc0.bInterfaceNumber = AsIntfNum;
        pDescSet->StdAsIntfDesc0.iInterface = AsIntfStrIdx;

        pDescSet->StdAsIntfDesc1.bInterfaceNumber = AsIntfNum;
        pDescSet->StdAsIntfDesc1.iInterface = AsIntfStrIdx;

        pDescSet->StdAsIsoAuDataEpDesc.bEndpointAddress_b.EpIdx = IsoEpIdx;
        pDescSet->StdAsIsoAuDataEpDesc.bInterval = (Speed == USBSPD_HS) ? 4 : 1; // 1ms

        // 3. Generate function, and add function.
        gpSpkDb->aFnc[Speed].pDescSet = pDescSet;
        gpSpkDb->aFnc[Speed].DescSetBytes = sizeof(*pDescSet);

        gpSpkDb->aFnc[Speed].pfnEnumDoneCb = (Speed == USBSPD_HS) ? EnumDoneCb_Hs : EnumDoneCb_Fs;
        gpSpkDb->aFnc[Speed].pfnDisconnectCb = NULL;
        gpSpkDb->aFnc[Speed].pfnSetCfgDoneCb = SetCfgDoneCb;
        gpSpkDb->aFnc[Speed].pfnSetIntfDoneCb = SetIntfDoneCb;
        gpSpkDb->aFnc[Speed].pfnGetDescCb = NULL;
        gpSpkDb->aFnc[Speed].pfnClassVendorReqCb = ClassVendorReqCb;
        gpSpkDb->aFnc[Speed].pfnSofCb = NULL;
        gpSpkDb->aFnc[Speed].pfnSuspendCb = NULL;
        gpSpkDb->aFnc[Speed].pfnResumeCb = NULL;

        Usb_AddFnc(Speed, &gpSpkDb->aFnc[Speed]);

        // 4. Add string (descriptor).
        Usb_AddStr(Speed, AcIntfStrIdx, L"Realtek UAC Audio Control");
        Usb_AddStr(Speed, AsIntfStrIdx, L"Realtek UAC Audio Stream");
    }
}


static void EnumDoneCb(UsbSpd_t Speed)
{
    gpSpkDb->EnumedSpeed = Speed;
    const SpkDescSet_t *pSpkDescSet = gpSpkDb->aFnc[Speed].pDescSet;

    gpSpkDb->AcIntfNum = pSpkDescSet->StdAcIntfDesc.bInterfaceNumber;
    gpSpkDb->AsIntfNum = pSpkDescSet->StdAsIntfDesc0.bInterfaceNumber;
    gpSpkDb->IsoEpIdx = pSpkDescSet->StdAsIsoAuDataEpDesc.bEndpointAddress_b.EpIdx;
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
    // Nothing to do...
}

static void SetIntfDoneCb(uint8_t IntfNum, uint8_t AltSetting)
{
    if (IntfNum == gpSpkDb->AsIntfNum && AltSetting == 1)
    {
        RcvAudioOverIsoEp();
    }
}

static bool ClassVendorReqCb(const SetupPkt_t *pSetupPkt)
{
    if (pSetupPkt->bmRequestType_b.Recipient == REQ_RCPT_INTERFACE)
    {
        uint8_t IntfNum = LowByte_u16(pSetupPkt->wIndex);
        if (IntfNum == gpSpkDb->AcIntfNum)
        {
            uint8_t ChannelNum = LowByte_u16(pSetupPkt->wValue);
            uint8_t UnitId = HighByte_u16(pSetupPkt->wIndex);
            if (UnitId == FEATURE_UNIT_ID && (ChannelNum == 0 || ChannelNum == 0xff))
            {
                uint8_t ControlSelector = HighByte_u16(pSetupPkt->wValue);
                if (ControlSelector == UAC_FU_CS_MUTE)
                {
                    if (pSetupPkt->bRequest == UAC_SET_CUR)
                    {
                        RcvMuteOverCtrlEp(pSetupPkt->wLength);
                        return true;
                    }
                    else if (pSetupPkt->bRequest == UAC_GET_CUR)
                    {
                        SendMuteOverCtrlEp(pSetupPkt->wLength);
                        return true;
                    }
                }
                else if (ControlSelector == UAC_FU_CS_VOLUME)
                {
                    if (pSetupPkt->bRequest == UAC_SET_CUR)
                    {
                        RcvVolumeOverCtrlEp(pSetupPkt->wLength);
                        return true;
                    }
                    else if (pSetupPkt->bRequest == UAC_GET_CUR)
                    {
                        SendVolumeOverCtrlEp(pSetupPkt->wLength);
                        return true;
                    }
                    else if (pSetupPkt->bRequest == UAC_GET_MIN)
                    {
                        SendMinVolumeOverCtrlEp(pSetupPkt->wLength);
                        return true;
                    }
                    else if (pSetupPkt->bRequest == UAC_GET_MAX)
                    {
                        SendMaxVolumeOverCtrlEp(pSetupPkt->wLength);
                        return true;
                    }
                    else if (pSetupPkt->bRequest == UAC_GET_RES)
                    {
                        SendVolumeResolutionOverCtrlEp(pSetupPkt->wLength);
                        return true;
                    }
                }
            }
        }
    }
    else if (pSetupPkt->bmRequestType_b.Recipient == REQ_RCPT_ENDPOINT)
    {
        uint8_t ControlSelector = HighByte_u16(pSetupPkt->wValue);
        uint8_t EpAddr = LowByte_u16(pSetupPkt->wIndex) & 0xf;
        if (EpAddr == gpSpkDb->IsoEpIdx && ControlSelector == UAC_EP_CS_SAMPLING_FREQ)
        {
            if (pSetupPkt->bRequest == UAC_SET_CUR)
            {
                RcvSampleFreqOverCtrlEp(pSetupPkt->wLength);
                return true;
            }
            else if (pSetupPkt->bRequest == UAC_GET_CUR)
            {
                SendSampleFreqOverCtrlEp(pSetupPkt->wLength);
                return true;
            }
        }
    }
    return false;
}

static void SendVolumeOverCtrlEp(uint16_t BytesRequest)
{
    uint16_t *pBuf = gpSpkDb->pEp0Buf;
    *pBuf = gpSpkDb->pInitParm->pfnGetVolumeCb();

    uint32_t BytesReturn = Min2(BytesRequest, sizeof(*pBuf));
    Usb_CtrlBulkEpSendDataEx(0, pBuf, BytesReturn, (BytesReturn < BytesRequest), NULL);
}

static void RcvVolumeOverCtrlEp(uint16_t BytesRequest)
{
    Usb_CtrlBulkEpRcvDataEx(0, gpSpkDb->pEp0Buf, BytesRequest, RcvVolumeCmplCb);
}

static void SendMuteOverCtrlEp(uint16_t BytesRequest)
{
    uint8_t *pBuf = gpSpkDb->pEp0Buf;
    *pBuf = gpSpkDb->pInitParm->pfnGetMuteCb();

    uint32_t BytesReturn = Min2(BytesRequest, sizeof(*pBuf));
    Usb_CtrlBulkEpSendDataEx(0, pBuf, BytesReturn, (BytesReturn < BytesRequest), NULL);
}

static void RcvMuteOverCtrlEp(uint16_t BytesRequest)
{
    Usb_CtrlBulkEpRcvDataEx(0, gpSpkDb->pEp0Buf, BytesRequest, RcvMuteCmplCb);
}

static void SendMaxVolumeOverCtrlEp(uint16_t BytesRequest)
{
    uint16_t *pBuf = gpSpkDb->pEp0Buf;
    *pBuf = gpSpkDb->pInitParm->MaxVolume;

    uint32_t BytesReturn = Min2(BytesRequest, sizeof(*pBuf));
    Usb_CtrlBulkEpSendDataEx(0, pBuf, BytesReturn, (BytesReturn < BytesRequest), NULL);
}

static void SendMinVolumeOverCtrlEp(uint16_t BytesRequest)
{
    uint16_t *pBuf = gpSpkDb->pEp0Buf;
    *pBuf = gpSpkDb->pInitParm->MinVolume;

    uint32_t BytesReturn = Min2(BytesRequest, sizeof(*pBuf));
    Usb_CtrlBulkEpSendDataEx(0, pBuf, BytesReturn, (BytesReturn < BytesRequest), NULL);
}

static void SendVolumeResolutionOverCtrlEp(uint16_t BytesRequest)
{
    uint16_t *pBuf = gpSpkDb->pEp0Buf;
    *pBuf = gpSpkDb->pInitParm->VolumeResolution;

    uint32_t BytesReturn = Min2(BytesRequest, sizeof(*pBuf));
    Usb_CtrlBulkEpSendDataEx(0, pBuf, BytesReturn, (BytesReturn < BytesRequest), NULL);
}

static void SendSampleFreqOverCtrlEp(uint16_t BytesRequest)
{
    uint32_t *pBuf = gpSpkDb->pEp0Buf;
    *pBuf = gpSpkDb->pInitParm->pfnGetSampleFreqCb();

    uint32_t BytesReturn = Min2(BytesRequest, sizeof(*pBuf));
    Usb_CtrlBulkEpSendDataEx(0, pBuf, BytesReturn, (BytesReturn < BytesRequest), NULL);
}

static void RcvSampleFreqOverCtrlEp(uint16_t BytesRequest)
{
    Usb_CtrlBulkEpRcvDataEx(0, gpSpkDb->pEp0Buf, BytesRequest, RcvSampleFreqCmplCb);
}

static void RcvAudioCmplCb(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesRcved)
{
    if (Res == USBCBRES_XFER_ABORT)
    {
        return;
    }

    gpSpkDb->pInitParm->pfnAudioDataReceivedCb(pBuf, BytesRcved);
    RcvAudioOverIsoEp();
}

static void RcvMuteCmplCb(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesRcved)
{
    ASSERT(Res == USBCBRES_OK && EpIdx == 0 && BytesRcved == 1);
    gpSpkDb->pInitParm->pfnSetMuteCb(*(bool *)pBuf);
}

static void RcvVolumeCmplCb(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesRcved)
{
    ASSERT(Res == USBCBRES_OK && EpIdx == 0 && BytesRcved == 2);
    gpSpkDb->pInitParm->pfnSetVolumeCb(*(int16_t *)pBuf);
}

static void RcvSampleFreqCmplCb(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesRcved)
{
    ASSERT(Res == USBCBRES_OK && EpIdx == 0 && BytesRcved == 3);

    uint8_t *puBuf = pBuf;
    uint32_t SampleFreq = puBuf[0] | (puBuf[1] << 8) | (puBuf[2] << 16);
    gpSpkDb->pInitParm->pfnSetSampleFreqCb(SampleFreq);
}

static void RcvAudioOverIsoEp(void)
{
    Usb_IsoIntrEpRcvDataEx(gpSpkDb->IsoEpIdx, gpSpkDb->pIsoEpBuf, ISO_EP_BUF_BYTES, RcvAudioCmplCb);
}



