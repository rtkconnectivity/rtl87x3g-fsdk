#include "usb_app_api.h"
#include "usb_driver.h"
#include "usb_reg.h"
#include "usb.h"
#include "usb_util.h"
#include "os_task.h"
#include "trace.h"
#include "os_msg.h"
#include "os_sync.h"
#include "os_sched.h"
#include "platform_utils.h"
#include "core_cm4.h"
#include "vector_table.h"
#include "rtl876x_nvic.h"
#include <string.h>
#include "usb_reg.h"
#include "os_timer.h"
#include "usb_rtk_power_seq.h"

#pragma diag_suppress  546


//// Configurable Macro ////
#define MAX_SUPPORTED_FNC_CNT  4
#define MAX_SUPPORTED_INTF_CNT  8
#define MAX_SUPPORTED_STR_CNT  16

#define MAX_SUPPORTED_USB_TIMER_CNT  4


//// Non-configurable Macro ////
#define OUT_EP_CNT  6
#define IN_EP_CNT  6

#define STR_DESC_IDX_LANGUAGE_ID  0
#define STR_DESC_IDX_MANUFACTURE  1
#define STR_DESC_IDX_PRODUCT  2
#define STR_DESC_IDX_SERIAL_NUMBER  3
#define STR_DESC_IDX_CONFIGURATION_HS  4
#define STR_DESC_IDX_CONFIGURATION_FS  5

#define DEFAULT_CONFIGURATION_VALUE  1


//// Type Definition ////
typedef enum
{
    XFERSTATE_XFERING = 1,
    XFERSTATE_DONE,

    XFERSTATE_INVALID,
} XferState_t;

typedef enum
{
    EP0STATE_INACTIVE = 0,

    EP0STATE_WAIT_SETUP, // 1
    EP0STATE_WAIT_SETUP_DONE, // 2

    EP0STATE_WAIT_DATA_IN_DONE, // 3
    EP0STATE_WAIT_STATUS_OUT_DONE, // 4

    EP0STATE_WAIT_DATA_OUT_DONE, // 5
    EP0STATE_WAIT_STATUS_IN_DONE, // 6

    EP0STATE_CNT, // 7
    EP0STATE_INVALID,
} Ep0State_t;

typedef enum
{
    EP0EVENT_RESET = 0,
    EP0EVENT_ENUM_DONE, // 1

    EP0EVENT_OEPINT_XFERCMPL, // 2
    EP0EVENT_OEPINT_SETUPDONE, // 3
    EP0EVENT_OEPINT_XFERCMPL_AND_SETUPDONE, // 4

    EP0EVENT_IEPINT_XFERCMPL, // 5

    EP0EVENT_CNT // 6
} Ep0Event_t;

typedef enum
{
    USB_INTR,
    STOP_USB,
    REMOTE_WAKEUP,
    TIMER_EXPIRE,
} UsbMsgType_t;

typedef struct
{
    UsbMsgType_t Type;
    void *pExtraInfo;
} UsbTaskMsg_t;


//// Global Variable ////
static struct
{
    // DmaDesc will be accessed DMA, and its addr must be 4 bytes aligned, so they are placed
    // at the beginning of the struct.
    volatile InDmaDesc_t aInDmaDesc[IN_EP_CNT];
    volatile OutDmaDesc_t aOutDmaDesc[OUT_EP_CNT];

    const UsbInitParm_t *pInitParm;

    // Speed-related fields.
    // pCs points to a[USBSPD_HS] or a[USBSPD_FS] depending on enumed speed.
    struct
    {
        const Fnc_t *apFnc[MAX_SUPPORTED_FNC_CNT];
        // The following 3 fields can be deduced by pFnc. Adding them here is for fast access.
        // Remember to keep them consistent with pFnc.
        uint8_t aFncIdxOfIntf[MAX_SUPPORTED_INTF_CNT];
        uint8_t IntfCnt;
        uint8_t FncCnt;

        const wchar_t *apStr[MAX_SUPPORTED_STR_CNT];

        uint8_t InEpUsageBitmap;
        uint8_t OutEpUsageBitmap;
    } a[USBSPD_CNT], *pCs; // CS = current speed.

    uint8_t CurrCfgValue;
    uint8_t aIntfCurrAltSetting[MAX_SUPPORTED_INTF_CNT];

    bool IsRemoteWakeupAllowedByHost;
    uint8_t TestModeSelector;

    EpHaltClearCb_t apfnInEpHaltClearCb[IN_EP_CNT];
    EpHaltClearCb_t apfnOutEpHaltClearCb[OUT_EP_CNT];

    SetupPkt_t *pSetupPktBuf;
    void *pEp0Buf;

    struct
    {
        void *pBuf;
        uint32_t BytesTotal;
        uint32_t BytesSent;
        uint32_t BytesSending;
        bool ToSendZlp;
        SendCmplCb_t pfnSendCmplCb;
    } aInXfer[IN_EP_CNT];

    struct
    {
        void *pBuf;
        uint32_t BytesTotal;
        uint32_t BytesRcving;
        uint32_t BytesRcved;
        RcvCmplCb_t pfnRcvCmplCb;
    } aOutXfer[OUT_EP_CNT];

    void *hTask;
    void *hMsgQueue;
    void *hSemWaitStop;
} *gpUsbDb = NULL;


//// Function Declaration ////
static void InitController(void);
static void InitDeviceMode(void);

static void ActivateInEp(uint8_t EpIdx, EpType_t EpType, uint16_t Mps);
static void DeactivateInEp(uint8_t EpIdx);
static void StopInXfer(uint8_t EpIdx);
static void DisableInEp(uint8_t EpIdx);
static void SetInEpNak(uint8_t EpIdx);

static void ActivateOutEp(uint8_t EpIdx, EpType_t EpType, uint16_t Mps);
static void DeactivateOutEp(uint8_t EpIdx);
static void StopOutXfer(uint8_t EpIdx);
static void DisableOutEp(uint8_t EpIdx);
static void SetGlobalOutNak(void);
static void ClearGlobalOutNak(void);

static XferState_t ContinueUncmplCtrlBulkInXfer(uint8_t EpIdx);
static XferState_t ContinueUncmplCtrlBulkOutXfer(uint8_t EpIdx);
static void HandleIsoIntrInXferCmpl(uint8_t EpIdx);
static void HandleIsoIntrOutXferCmpl(uint8_t EpIdx, doepint_data_t ActDoepint);

static void ResetInXferDbAndInvokeCb(UsbCbRes_t CbRes, uint8_t EpIdx);
static void ResetOutXferDbAndInvokeCb(UsbCbRes_t CbRes, uint8_t EpIdx);

static uint32_t GetInXferMaxBytes(uint8_t EpIdx);
static uint32_t GetOutXferMaxBytes(uint8_t EpIdx);

static void InitOnReset(void);
static void ResizeFifo(void);
static void FlushAllFifo(void);
static void FlushTxFifo(uint8_t FifoIdx);
static void FlushRxFifo(void);
static void WaitAhbIdle(void);
static void SoftResetController(void);
static void ResetUsbDb(void);

static void UnstallOutEp(uint8_t EpIdx);
static void UnstallInEp(uint8_t EpIdx);
static void SoftDisconnect(void);

static inline uint16_t GetInEpMps(uint8_t EpIdx);
static inline uint16_t GetOutEpMps(uint8_t EpIdx);
static inline EpType_t GetInEpType(uint8_t EpIdx);
static inline EpType_t GetOutEpType(uint8_t EpIdx);

static inline bool IsEpHalt(uint8_t EpAddr);
static inline UsbSpd_t GetEnumedSpeed(void);

static void EnableIntr(void);
static void DisableIntr(void);
static inline void GloballyMaskIntr(void);
static inline void GloballyUnmaskIntr(void);

static void USB_Handler(void);

static void HandleIntr(void);
static void HandleResetIntr(void);
static void HandleEnumDoneIntr(void);
static void HandleOEpIntr(void);
static void HandleIEpIntr(void);
static void HandleSofIntr(void);
static void HandleSuspendIntr(void);
static void HandleResumeIntr(void);

static void RcvSetupPkt(void);

static void Ep0CtrlXferSm(Ep0Event_t Event);
static Ep0State_t Ep0Reset(void);
static Ep0State_t Ep0WaitSetup(void);
static Ep0State_t Ep0WaitSetupOrEnterTestMode(void);
static Ep0State_t Ep0WaitSetupDone(void);
static Ep0State_t Ep0ParseSetupPkt(void);
static Ep0State_t Ep0HandleRemainingInData(void);
static Ep0State_t Ep0HandleRemainingOutData(void);
static Ep0State_t Ep0ParseAbnormalSetupPkt(void);
static Ep0State_t Ep0Illegal(void);

static Ep0State_t HandleUnsupportedReq(const SetupPkt_t *pSetupPkt);
static Ep0State_t HandleStdDevReq(const SetupPkt_t *pSetupPkt);
static Ep0State_t HandleStdIntfReq(const SetupPkt_t *pSetupPkt);
static Ep0State_t HandleStdEpReq(const SetupPkt_t *pSetupPkt);
static Ep0State_t HandleClassVendorReq(const SetupPkt_t *pSetupPkt);

static UsbRes_t HandleSetCfg(uint8_t CfgValue);
static UsbRes_t HandleSetIntf(uint8_t IntfNum, uint8_t AltSetting);
static void EnterTestMode(uint8_t TestSelector);

static uint32_t GetEp0MaxPossibleXferBytes(void);
static UsbRes_t MallocBuf(void);
static void FreeBuf(void);

static void HandleRemoteWakeupRequest(void);
static void HandleStopUsbRequest(void);

static void UsbTask(void *pArg);

static void OsTmrCb(void *hOsTmr);

static UsbRes_t GetRegisteredDesc(uint8_t DescType, uint8_t DescIdx, uint16_t LanguageId,
                                  void *pOutBuf, uint16_t *pOutBytes);
static void GenerateDevDesc(DevDesc_t *pOutBuf);
static void GenerateDevQualDesc(DevQualDesc_t *pOutBuf);
static void GenerateCfgDesc(CfgDesc_t *pOutBuf);
static void GenerateOtherSpeedDesc(OtherSpeedDesc_t *pOutBuf);
static void GenerateCfgAndSubDesc(void *pOutBuf, uint16_t *pOutBytes);
static UsbRes_t GenerateStrDesc(uint8_t Idx, void *pOutBuf);
static uint16_t GetDescSetTotolBytes(UsbSpd_t Speed);
static UsbRes_t SetIntfToGetEpDesc(uint8_t IntfNum, uint8_t AltSetting);
static UsbRes_t GetEpDescFromIntf(EpDesc_t *pOutBuf);



//// Function Definition ////
UsbRes_t Usb_Init(const UsbInitParm_t *pParm)
{
    ASSERT(gpUsbDb == NULL);
    gpUsbDb = os_mem_zalloc(OS_MEM_TYPE_SHARING, sizeof(*gpUsbDb));
    ASSERT(gpUsbDb != NULL);

    // 0xc1 = 8'b1100_0001. Only bit 1~5 is available to allocate (Set to 0).
    gpUsbDb->a[USBSPD_HS].OutEpUsageBitmap = 0xc1;
    gpUsbDb->a[USBSPD_HS].InEpUsageBitmap = 0xc1;
    gpUsbDb->a[USBSPD_FS].OutEpUsageBitmap = 0xc1;
    gpUsbDb->a[USBSPD_FS].InEpUsageBitmap = 0xc1;

    bool Res = os_sem_create(&gpUsbDb->hSemWaitStop, "UsbSem", 0, 1);
    ASSERT(Res);

    gpUsbDb->pInitParm = pParm;

    static const wchar_t LanguageId_UsEnglish[] = {LANGUAGE_ID_ENGLISH_US, 0x0000};

    gpUsbDb->a[USBSPD_HS].apStr[STR_DESC_IDX_LANGUAGE_ID] = LanguageId_UsEnglish;
    gpUsbDb->a[USBSPD_HS].apStr[STR_DESC_IDX_MANUFACTURE] = pParm->pManufacturerStr;
    gpUsbDb->a[USBSPD_HS].apStr[STR_DESC_IDX_PRODUCT] = pParm->pProductStr;
    gpUsbDb->a[USBSPD_HS].apStr[STR_DESC_IDX_SERIAL_NUMBER] = pParm->pSerialNumberStr;
    gpUsbDb->a[USBSPD_HS].apStr[STR_DESC_IDX_CONFIGURATION_HS] = pParm->pConfigurationStr_Hs;

    gpUsbDb->a[USBSPD_FS].apStr[STR_DESC_IDX_LANGUAGE_ID] = LanguageId_UsEnglish;
    gpUsbDb->a[USBSPD_FS].apStr[STR_DESC_IDX_MANUFACTURE] = pParm->pManufacturerStr;
    gpUsbDb->a[USBSPD_FS].apStr[STR_DESC_IDX_PRODUCT] = pParm->pProductStr;
    gpUsbDb->a[USBSPD_FS].apStr[STR_DESC_IDX_SERIAL_NUMBER] = pParm->pSerialNumberStr;
    gpUsbDb->a[USBSPD_FS].apStr[STR_DESC_IDX_CONFIGURATION_FS] = pParm->pConfigurationStr_Fs;

    return USBRES_OK;
}

UsbRes_t Usb_DeInit(void)
{
    ASSERT(gpUsbDb != NULL);

    os_sem_delete(gpUsbDb->hSemWaitStop);

    os_mem_free(gpUsbDb);
    gpUsbDb = NULL;

    return USBRES_OK;
}

UsbRes_t Usb_Start(void)
{
    UsbRes_t Res = USBRES_OK;

    if (gpUsbDb->hTask != NULL)
    {
        Res = USBRES_OPERATION_ALREADY_DONE;
        goto Fail1;
    }

    bool bRes = os_msg_queue_create(&gpUsbDb->hMsgQueue, "UsbQueue", 16, sizeof(UsbTaskMsg_t));
    if (!bRes)
    {
        USB_PRINT_INFO0("os_msg_queue_create in Usb_Start failed!!!");
        Res = USBRES_CREATE_MSG_QUEUE_FAIL;
        goto Fail1;
    }
    bRes = os_task_create(&gpUsbDb->hTask, "UsbTask", UsbTask, NULL,
                          gpUsbDb->pInitParm->TaskStackBytes, gpUsbDb->pInitParm->TaskPriority);
    if (!bRes)
    {
        Res = USBRES_CREATE_TASK_FAIL;
        goto Fail2;
    }

    return USBRES_OK;

Fail2:
    gpUsbDb->hTask = NULL;
    os_msg_queue_delete(gpUsbDb->hMsgQueue);
    gpUsbDb->hMsgQueue = NULL;
Fail1:
    return Res;
}

UsbRes_t Usb_Stop(void)
{
    if (gpUsbDb->hTask == NULL)
    {
        return USBRES_OPERATION_ALREADY_DONE;
    }

    UsbTaskMsg_t Msg = {.Type = STOP_USB};
    if (os_msg_send(gpUsbDb->hMsgQueue, &Msg, 0xffffffff) == false)
    {
        return USBRES_MSG_SEND_FAIL;
    }

    if (os_sem_take(gpUsbDb->hSemWaitStop, 0xffffffff))
    {
        os_task_delete(gpUsbDb->hTask);
        gpUsbDb->hTask = NULL;
        os_msg_queue_delete(gpUsbDb->hMsgQueue);
        gpUsbDb->hMsgQueue = NULL;
    }
    return USBRES_OK;
}

UsbRes_t Usb_RemoteWakeup(void)
{
    UsbTaskMsg_t Msg = {.Type = REMOTE_WAKEUP};
    bool Res = os_msg_send(gpUsbDb->hMsgQueue, &Msg, 0);
    ASSERT(Res);

    return USBRES_OK;
}

static const uint16_t kaTxFifoBytesTable[] = {32 * 4, 512 * 4, 256 * 4, 512 * 4, 96 * 4, 64 * 4};
STATIC_ASSERT(ARR_ELM_CNT(kaTxFifoBytesTable) == IN_EP_CNT);

UsbRes_t Usb_AllocInEp(UsbSpd_t Speed, EpType_t EpType, uint16_t Mps, uint8_t *pEpIdx)
{
    ASSERT(EpType == EPTYPE_BULK || EpType == EPTYPE_INTR || EpType == EPTYPE_ISO);

    uint16_t FifoBytesWanted = (EpType == EPTYPE_BULK) ? 2 * Mps : Mps;
    uint8_t FoundEp = 0xff;
    for (uint8_t EpIdx = 1; EpIdx < IN_EP_CNT; ++EpIdx)
    {
        if (!(gpUsbDb->a[Speed].InEpUsageBitmap & BIT(EpIdx)) &&
            kaTxFifoBytesTable[EpIdx] >= FifoBytesWanted &&
            (FoundEp == 0xff || kaTxFifoBytesTable[FoundEp] > kaTxFifoBytesTable[EpIdx]))
        {
            FoundEp = EpIdx;
        }
    }
    if (FoundEp == 0xff)
    {
        ASSERT(0);
        return USBRES_NO_ENOUGH_EP;
    }
    else
    {
        gpUsbDb->a[Speed].InEpUsageBitmap |= BIT(FoundEp);
        *pEpIdx = FoundEp;
        return USBRES_OK;
    }
}

UsbRes_t Usb_AllocOutEp(UsbSpd_t Speed, uint8_t *pEpIdx)
{
    for (uint8_t EpIdx = 1; EpIdx < OUT_EP_CNT; ++EpIdx)
    {
        if (!(gpUsbDb->a[Speed].OutEpUsageBitmap & BIT(EpIdx)))
        {
            gpUsbDb->a[Speed].OutEpUsageBitmap |= BIT(EpIdx);
            *pEpIdx = EpIdx;
            return USBRES_OK;
        }
    }
    ASSERT(0);
    return USBRES_NO_ENOUGH_EP;
}

UsbRes_t Usb_AllocIsoDataInEpWithFeedbackEp(UsbSpd_t Speed, uint16_t DataEpMps, uint8_t *pDataEpIdx,
                                            uint8_t *pFeedbackEpIdx)
{
    uint16_t FifoBytesWanted = DataEpMps;
    uint8_t FoundEp = 0xff;
    for (uint8_t EpIdx = 1; EpIdx < IN_EP_CNT; ++EpIdx)
    {
        if (!(gpUsbDb->a[Speed].InEpUsageBitmap & BIT(EpIdx)) &&
            !(gpUsbDb->a[Speed].OutEpUsageBitmap & BIT(EpIdx)) &&
            kaTxFifoBytesTable[EpIdx] >= FifoBytesWanted &&
            (FoundEp == 0xff || kaTxFifoBytesTable[FoundEp] > kaTxFifoBytesTable[EpIdx]))
        {
            FoundEp = EpIdx;
        }
    }
    if (FoundEp == 0xff)
    {
        ASSERT(0);
        return USBRES_NO_ENOUGH_EP;
    }
    else
    {
        gpUsbDb->a[Speed].InEpUsageBitmap |= BIT(FoundEp);
        *pDataEpIdx = FoundEp;
        gpUsbDb->a[Speed].OutEpUsageBitmap |= BIT(FoundEp);
        *pFeedbackEpIdx = FoundEp;
        return USBRES_OK;
    }
}

UsbRes_t Usb_AllocIsoDataOutEpWithFeedbackEp(UsbSpd_t Speed, uint8_t *pDataEpIdx,
                                             uint8_t *pFeedbackEpIdx)
{
    for (uint8_t EpIdx = 1; EpIdx < OUT_EP_CNT; ++EpIdx)
    {
        if (!(gpUsbDb->a[Speed].OutEpUsageBitmap & BIT(EpIdx)) &&
            !(gpUsbDb->a[Speed].InEpUsageBitmap & BIT(EpIdx)))
        {
            gpUsbDb->a[Speed].OutEpUsageBitmap |= BIT(EpIdx);
            *pDataEpIdx = EpIdx;
            gpUsbDb->a[Speed].InEpUsageBitmap |= BIT(EpIdx);
            *pFeedbackEpIdx = EpIdx;
            return USBRES_OK;
        }
    }
    ASSERT(0);
    return USBRES_NO_ENOUGH_EP;
}

uint8_t Usb_GetNextUnusedIntfNum(UsbSpd_t Speed)
{
    return gpUsbDb->a[Speed].IntfCnt;
}

uint8_t Usb_GetNextUnsedStrDescIdx(UsbSpd_t Speed)
{
    for (uint8_t i = 0; i < MAX_SUPPORTED_STR_CNT; ++i)
    {
        if (gpUsbDb->a[Speed].apStr[i] == NULL)
        {
            return i;
        }
    }
    ASSERT(0);
    return 0xf;
}

// pFnc is shallow copied.
void Usb_AddFnc(UsbSpd_t Speed, const Fnc_t *pFnc)
{
    const uint8_t *puDescSet = pFnc->pDescSet;
    uint16_t DescSetBytes = pFnc->DescSetBytes;

    // Check if DescSet is compliant.
    const uint8_t *puEnd = puDescSet + DescSetBytes;
    bool IsFirstIntfFound = false;
    uint8_t NextExpectedIntfNum = gpUsbDb->a[Speed].IntfCnt;
    for (const uint8_t *puDesc = puDescSet; puDesc < puEnd; puDesc += puDesc[DESC_LENGTH_OFS])
    {
        if (puDesc[DESC_TYPE_OFS] == USB_DT_INTERFACE)
        {
            if (!IsFirstIntfFound)
            {
                if (puDesc[INTF_NUM_OFS] != NextExpectedIntfNum)
                {
                    ASSERT(0);
                }
                ++NextExpectedIntfNum;
                IsFirstIntfFound = true;
            }
            else
            {
                if (puDesc[INTF_NUM_OFS] == NextExpectedIntfNum)
                {
                    ++NextExpectedIntfNum;
                }
                else if (puDesc[INTF_NUM_OFS] == NextExpectedIntfNum - 1)
                {
                    // Alternate setting.
                }
                else
                {
                    ASSERT(0);
                }
            }
        }
    }
    ASSERT(IsFirstIntfFound);

    // Add pFnc to gpUsbDb.
    uint8_t UnusedFncIdx = gpUsbDb->a[Speed].FncCnt;
    if (UnusedFncIdx >= MAX_SUPPORTED_FNC_CNT)
    {
        ASSERT(0);
        return;
    }

    gpUsbDb->a[Speed].apFnc[UnusedFncIdx] = pFnc;
    for (uint8_t i = gpUsbDb->a[Speed].IntfCnt; i < NextExpectedIntfNum; ++i)
    {
        gpUsbDb->a[Speed].aFncIdxOfIntf[i] = UnusedFncIdx;
    }
    gpUsbDb->a[Speed].IntfCnt = NextExpectedIntfNum;
    gpUsbDb->a[Speed].FncCnt++;
}

// pStr is shallow copied.
void Usb_AddStr(UsbSpd_t Speed, uint8_t Idx, const wchar_t *pStr)
{
    if (Idx >= MAX_SUPPORTED_STR_CNT)
    {
        ASSERT(0);
        return;
    }
    gpUsbDb->a[Speed].apStr[Idx] = pStr;
}

void Usb_CtrlBulkEpRcvDataEx(uint8_t EpIdx, void *pBuf, uint32_t BytesToRcv,
                             RcvCmplCb_t pfnRcvCmplCb)
{
    ASSERT(BytesToRcv == 0 || IS_ADDR_VALID(pBuf));

    depctl_data_t doepctli = {.d32 = USB->DOEP[EpIdx].DOEPCTL};
    ASSERT(doepctli.b.eptype == DEPCTL_EPTYPE_BULK || doepctli.b.eptype == DEPCTL_EPTYPE_CTRL);
    if (EpIdx != 0)
    {
        ASSERT(!doepctli.b.epena);
    }

    gpUsbDb->aOutXfer[EpIdx].pBuf = pBuf;
    gpUsbDb->aOutXfer[EpIdx].BytesTotal = BytesToRcv;
    gpUsbDb->aOutXfer[EpIdx].BytesRcving = 0;
    gpUsbDb->aOutXfer[EpIdx].BytesRcved = 0;
    gpUsbDb->aOutXfer[EpIdx].pfnRcvCmplCb = pfnRcvCmplCb;

    ContinueUncmplCtrlBulkOutXfer(EpIdx);
}

void Usb_CtrlBulkEpSendDataEx(uint8_t EpIdx, void *pBuf, uint32_t BytesToSend, bool ForceEndWithSp,
                              SendCmplCb_t pfnSendCmplCb)
{
    ASSERT(BytesToSend == 0 || IS_ADDR_VALID(pBuf));

    depctl_data_t diepctli = {.d32 = USB->DIEP[EpIdx].DIEPCTL};
    ASSERT(diepctli.b.eptype == DEPCTL_EPTYPE_BULK || diepctli.b.eptype == DEPCTL_EPTYPE_CTRL);
    ASSERT(!diepctli.b.epena);

    SCB_CleanDCache_by_Addr((uint32_t *)pBuf, BytesToSend);

    gpUsbDb->aInXfer[EpIdx].pBuf = pBuf;
    gpUsbDb->aInXfer[EpIdx].BytesTotal = BytesToSend;
    gpUsbDb->aInXfer[EpIdx].BytesSent = 0;
    gpUsbDb->aInXfer[EpIdx].BytesSending = 0;
    gpUsbDb->aInXfer[EpIdx].ToSendZlp =
        (BytesToSend == 0) || (BytesToSend % GetInEpMps(EpIdx) == 0 && ForceEndWithSp);
    gpUsbDb->aInXfer[EpIdx].pfnSendCmplCb = pfnSendCmplCb;

    ContinueUncmplCtrlBulkInXfer(EpIdx);
}

void Usb_IsoIntrEpRcvDataEx(uint8_t EpIdx, void *pBuf, uint32_t BytesToRcv,
                            RcvCmplCb_t pfnRcvCmplCb)
{
    dctl_data_t dctl = {.d32 = USB->DCTL};
    ASSERT(dctl.b.ifrmnum); // IgnoreFrmNum

    ASSERT(BytesToRcv == 0 || IS_ADDR_VALID(pBuf));

    const uint16_t Mps = GetOutEpMps(EpIdx);
    ASSERT(BytesToRcv <= Mps);

    depctl_data_t doepctli = {.d32 = USB->DOEP[EpIdx].DOEPCTL};
    ASSERT(doepctli.b.eptype == DEPCTL_EPTYPE_INTR || doepctli.b.eptype == DEPCTL_EPTYPE_ISO);
    // ISO OUT EP is not disable after transfer completed.
    if (doepctli.b.eptype != DEPCTL_EPTYPE_ISO)
    {
        ASSERT(!doepctli.b.epena);
    }

    gpUsbDb->aOutXfer[EpIdx].pBuf = pBuf;
    gpUsbDb->aOutXfer[EpIdx].BytesTotal = BytesToRcv;
    gpUsbDb->aOutXfer[EpIdx].BytesRcving = 0;
    gpUsbDb->aOutXfer[EpIdx].BytesRcved = 0;
    gpUsbDb->aOutXfer[EpIdx].pfnRcvCmplCb = pfnRcvCmplCb;

    volatile OutDmaDesc_t *pDmaDesc = &gpUsbDb->aOutDmaDesc[EpIdx];
    if (doepctli.b.eptype == DEPCTL_EPTYPE_INTR)
    {
        pDmaDesc->Quad.NonIso.RxBytes = Mps;
        pDmaDesc->Quad.NonIso.Reserved0 = 0;
        pDmaDesc->Quad.NonIso.MTRF = 0;
        pDmaDesc->Quad.NonIso.SR = 0;
        pDmaDesc->Quad.NonIso.InterruptOnComplete = 1;
        pDmaDesc->Quad.NonIso.ShortPacket = 0;
        pDmaDesc->Quad.NonIso.Last = 1;
        pDmaDesc->Quad.NonIso.ReceiveState = QUAD_RXSTS_SUCCESS;
        pDmaDesc->Quad.NonIso.BufferState = QUAD_BS_HOST_READY;
    }
    else
    {
        pDmaDesc->Quad.Iso.RxBytes = Mps;
        pDmaDesc->Quad.Iso.Reserved0 = 0;
        pDmaDesc->Quad.Iso.FrameNumber = 0;
        pDmaDesc->Quad.Iso.PID = 0;
        pDmaDesc->Quad.Iso.InterruptOnComplete = 1;
        pDmaDesc->Quad.Iso.ShortPacket = 0;
        pDmaDesc->Quad.Iso.Last = 1;
        pDmaDesc->Quad.Iso.ReceiveState = QUAD_RXSTS_SUCCESS;
        pDmaDesc->Quad.Iso.BufferState = QUAD_BS_HOST_READY;
    }
    pDmaDesc->BufAddr = (uint32_t)pBuf;

    USB->DOEP[EpIdx].DOEPDMA = (uint32_t)pDmaDesc;

    doepctli.b.cnak = 1;
    doepctli.b.epena = 1;
    doepctli.b.snak = 0;
    doepctli.b.epdis = 0;
    USB->DOEP[EpIdx].DOEPCTL = doepctli.d32;

    gpUsbDb->aOutXfer[EpIdx].BytesRcving = Mps;
}

void Usb_IsoIntrEpSendDataEx(uint8_t EpIdx, void *pBuf, uint32_t BytesToSend,
                             SendCmplCb_t pfnSendCmplCb)
{
    dctl_data_t dctl = {.d32 = USB->DCTL};
    ASSERT(dctl.b.ifrmnum); // IgnoreFrmNum

    ASSERT(BytesToSend == 0 || IS_ADDR_VALID(pBuf));

    const uint16_t Mps = GetInEpMps(EpIdx);
    ASSERT(BytesToSend <= Mps);

    depctl_data_t diepctli = {.d32 = USB->DIEP[EpIdx].DIEPCTL};
    ASSERT(diepctli.b.eptype == DEPCTL_EPTYPE_INTR || diepctli.b.eptype == DEPCTL_EPTYPE_ISO);
    ASSERT(!diepctli.b.epena);

    SCB_CleanDCache_by_Addr((uint32_t *)pBuf, BytesToSend);

    gpUsbDb->aInXfer[EpIdx].pBuf = pBuf;
    gpUsbDb->aInXfer[EpIdx].BytesTotal = BytesToSend;
    gpUsbDb->aInXfer[EpIdx].BytesSent = 0;
    gpUsbDb->aInXfer[EpIdx].BytesSending = 0;
    gpUsbDb->aInXfer[EpIdx].ToSendZlp = false;
    gpUsbDb->aInXfer[EpIdx].pfnSendCmplCb = pfnSendCmplCb;

    volatile InDmaDesc_t *pDmaDesc = &gpUsbDb->aInDmaDesc[EpIdx];
    if (diepctli.b.eptype == DEPCTL_EPTYPE_INTR)
    {
        pDmaDesc->Quad.NonIso.TxBytes = BytesToSend;
        pDmaDesc->Quad.NonIso.Reserved0 = 0;
        pDmaDesc->Quad.NonIso.InterruptOnComplete = 1;
        pDmaDesc->Quad.NonIso.ShortPacket = (BytesToSend < Mps);
        pDmaDesc->Quad.NonIso.Last = 1;
        pDmaDesc->Quad.NonIso.TransmitState = QUAD_TXSTS_SUCCESS;
        pDmaDesc->Quad.NonIso.BufferState = QUAD_BS_HOST_READY;
    }
    else
    {
        pDmaDesc->Quad.Iso.TxBytes = BytesToSend;
        pDmaDesc->Quad.Iso.FrameNumber = 0;
        pDmaDesc->Quad.Iso.PID = 0;
        pDmaDesc->Quad.Iso.InterruptOnComplete = 1;
        pDmaDesc->Quad.Iso.ShortPacket = (BytesToSend < Mps);
        pDmaDesc->Quad.Iso.Last = 1;
        pDmaDesc->Quad.Iso.TransmitState = QUAD_TXSTS_SUCCESS;
        pDmaDesc->Quad.Iso.BufferState = QUAD_BS_HOST_READY;
    }
    pDmaDesc->BufAddr = (uint32_t)pBuf;

    USB->DIEP[EpIdx].DIEPDMA = (uint32_t)pDmaDesc;

    diepctli.b.epena = 1;
    diepctli.b.cnak = 1;
    USB->DIEP[EpIdx].DIEPCTL = diepctli.d32;

    gpUsbDb->aInXfer[EpIdx].BytesSending = BytesToSend;
}

UsbRes_t Usb_StallOutEp(uint8_t EpIdx, EpHaltClearCb_t pfnEpHaltClearCb)
{
    gintsts_data_t gintsts = {.d32 = USB->GINTSTS};
    ASSERT(!gintsts.b.goutnakeff);

    SetGlobalOutNak();

    depctl_data_t doepctli = {.d32 = USB->DOEP[EpIdx].DOEPCTL};
    ASSERT(doepctli.b.eptype != DEPCTL_EPTYPE_ISO);
    doepctli.b.stall = 1;
    USB->DOEP[EpIdx].DOEPCTL = doepctli.d32;

    ClearGlobalOutNak();

    gpUsbDb->apfnOutEpHaltClearCb[EpIdx] = pfnEpHaltClearCb;

    return USBRES_OK;
}

UsbRes_t Usb_StallInEp(uint8_t EpIdx, EpHaltClearCb_t pfnEpHaltClearCb)
{
    depctl_data_t diepctl = {.d32 = USB->DIEP[EpIdx].DIEPCTL};
    // Only allowed to stall when a transfer is not start.
    ASSERT(!diepctl.b.epena);

    diepctl.b.stall = 1;
    USB->DIEP[EpIdx].DIEPCTL = diepctl.d32;

    gpUsbDb->apfnInEpHaltClearCb[EpIdx] = pfnEpHaltClearCb;

    return USBRES_OK;
}



// pfnTimeoutCb is executed in UsbTask.
UsbTmrHdl_t UsbTmr_Create(uint32_t Interval_ms, bool Reload, UsbTmrCb_t pfnTimeoutCb)
{
    // ATTENTION: Must initialized to NULL because of the implementation of the os if.
    UsbTmrHdl_t hTmr = NULL;

    // TimerId is used to pass the TimeoutCb addr.
    bool IsSuccess = os_timer_create(&hTmr, "123e", (uint32_t)pfnTimeoutCb, Interval_ms, Reload,
                                     OsTmrCb);
    if (!IsSuccess)
    {
        os_timer_dump();
        ASSERT(0);
        return NULL;
    }
    return hTmr;
}

// Remember to delete or stop timer when usb stop (pfnDisconnectCb), because UsbTask is deleted.
void UsbTmr_Delete(UsbTmrHdl_t hTmr)
{
    bool IsSuccess = os_timer_delete(&hTmr);
    ASSERT(IsSuccess);
}

void UsbTmr_Restart(UsbTmrHdl_t hTmr, uint32_t Interval_ms)
{
    bool IsSuccess = os_timer_restart(&hTmr, Interval_ms);
    ASSERT(IsSuccess);
}

void UsbTmr_Start(UsbTmrHdl_t hTmr)
{
    bool IsSuccess = os_timer_start(&hTmr);
    ASSERT(IsSuccess);
}

void UsbTmr_Stop(UsbTmrHdl_t hTmr)
{
    bool IsSuccess = os_timer_stop(&hTmr);
    ASSERT(IsSuccess);
}




static void InitController(void)
{
    // step 2
    gahbcfg_data_t gahbcgf = {.d32 = USB->GAHBCFG};
    gahbcgf.b.dmaenable = 1;
    gahbcgf.b.hburstlen = DWC_GAHBCFG_INT_DMA_BURST_INCR;
    gahbcgf.b.glblintrmsk = 1;
    USB->GAHBCFG = gahbcgf.d32;

    // step 3
    gintmsk_data_t gintmsk = {.d32 = USB->GINTMSK};
    gintmsk.b.rxstsqlvl = 0;
    USB->GINTMSK = gintmsk.d32;

    // step 5
    gusbcfg_data_t gusbcfg = {.d32 = USB->GUSBCFG};
    gusbcfg.b.ulpi_utmi_sel = GUSBCFG_UTMI_INTERFACE;
    gusbcfg.b.phyif = GUSBCFG_PHYIF_16BITS;
    // Interpacket interval timeout calibaration, refer to data book p345
    gusbcfg.b.toutcal = 0;
    // USB Turnaround Time, refer to data book p341
    gusbcfg.b.usbtrdtim = 0x5;
    USB->GUSBCFG = gusbcfg.d32;

    // step 6
    gintmsk.d32 = USB->GINTMSK;
    gintmsk.b.otgintr = 1;
    gintmsk.b.modemismatch = 1;
    USB->GINTMSK = gintmsk.d32;

    // step Note
    static const gintsts_data_t IntrToClear = {.b = {.sofintr = 1}};
    USB->GINTSTS = IntrToClear.d32;
}

static void InitDeviceMode(void)
{
    // prerequisites
    gintmsk_data_t gintmsk = {.d32 = USB->GINTMSK};
    gintmsk.b.nptxfempty = 0;
    gintmsk.b.rxstsqlvl = 0;
    USB->GINTMSK = gintmsk.d32;

    // step 1
    dcfg_data_t dcfg = {.d32 = USB->DCFG};
    // Used together with gahbcgf.b.dmaenable to select slave mode or buffer dma mode
    dcfg.b.descdma = 1;
    // High speed USB 2.0 PHY clock is 30 MHz or 60 MHz
    dcfg.b.devspd = DCFG_DEVSPD_HS20;
    // Non-Zero-Length Status OUT Handshake
    dcfg.b.nzstsouthshk = DCFG_NZSTSOUTHSHK_SENDSTALL;
    // Add periodic transfer support.
    dcfg.b.perfrint = DWC_DCFG_FRAME_INTERVAL_80; //DWC_DCFG_FRAME_INTERVAL_95;
    // dcfg.b.ipgisocSupt = 1; // This field is valid only valid after version 4.20
    USB->DCFG = dcfg.d32;

    // step 3
    dctl_data_t dctl = {.d32 = USB->DCTL};
    // Ignore frame number for Iso (and Bulk) xfer.
    // Enable Periodic Transfer Interrupt (PTI) in buffer DMA mode.
    dctl.b.ifrmnum = 1;
    dctl.b.sftdiscon = 0;
    USB->DCTL = dctl.d32;

    // step 5
    gintmsk.d32 = USB->GINTMSK;
    gintmsk.b.usbreset = 1;
    gintmsk.b.enumdone = 1;
    // To avoid intr before enum, the following 3 intr are unmask after enum.
    // gintmsk.b.erlysuspend = 1;
    // gintmsk.b.usbsuspend = 1;
    // gintmsk.b.wkupintr = 1;
    gintmsk.b.incomplisoout = 0;
    gintmsk.b.incomplisoin = 0;
    USB->GINTMSK = gintmsk.d32;
}

static void ActivateInEp(uint8_t EpIdx, EpType_t EpType, uint16_t Mps)
{
    ASSERT(EpIdx != 0);
    depctl_data_t diepctli = {.d32 = USB->DIEP[EpIdx].DIEPCTL};
    ASSERT(!diepctli.b.usbactep);

    diepctli.b.eptype = EpType;
    diepctli.b.mps = Mps;
    diepctli.b.setd0pid = 1;
    diepctli.b.setd1pid = 0;
    diepctli.b.usbactep = 1;
    USB->DIEP[EpIdx].DIEPCTL = diepctli.d32;

    USB->DAINTMSK |=  BIT(EpIdx);
    USB_PRINT_INFO3("After ActivateInEp, USB->DIEP[%d].DIEPCTL: 0x%x, USB->DAINTMSK: 0x%x",
                    EpIdx, USB->DIEP[EpIdx].DIEPCTL, USB->DAINTMSK);
}

static void DeactivateInEp(uint8_t EpIdx)
{
    depctl_data_t diepctli = {.d32 = USB->DIEP[EpIdx].DIEPCTL};
    if (!diepctli.b.usbactep || EpIdx == 0)
    {
        return;
    }

    StopInXfer(EpIdx);

    diepctli.d32 = USB->DIEP[EpIdx].DIEPCTL;
    diepctli.b.usbactep = 0;
    USB->DIEP[EpIdx].DIEPCTL = diepctli.d32;

    USB->DAINTMSK &= ~BIT(EpIdx);
}

static void StopInXfer(uint8_t EpIdx)
{
    DisableInEp(EpIdx);
    ResetInXferDbAndInvokeCb(USBCBRES_XFER_ABORT, EpIdx);
}

static void DisableInEp(uint8_t EpIdx)
{
    depctl_data_t diepctli = {.d32 = USB->DIEP[EpIdx].DIEPCTL};
    if (!diepctli.b.epena)
    {
        return;
    }

    // WaitAhbIdle(); // TODO: Is this step needed?
    SetInEpNak(EpIdx);

    // DIEPCTL may be updated by above function.
    diepctli.d32 = USB->DIEP[EpIdx].DIEPCTL;
    diepctli.b.epdis = 1;
    diepctli.b.snak = 1;
    USB->DIEP[EpIdx].DIEPCTL = diepctli.d32;

    diepint_data_t diepinti;
    do
    {
        diepinti.d32 = USB->DIEP[EpIdx].DIEPINT;
    }
    while (!diepinti.b.epdisabled);

    static const diepint_data_t IntrToClear = {.b = {.epdisabled = 1}};
    USB->DIEP[EpIdx].DIEPINT = IntrToClear.d32;

    FlushTxFifo(EpIdx);
}

static void SetInEpNak(uint8_t EpIdx)
{
    depctl_data_t diepctli = {.d32 = USB->DIEP[EpIdx].DIEPCTL};
    if (diepctli.b.naksts)
    {
        return;
    }

    diepctli.b.snak = 1;
    USB->DIEP[EpIdx].DIEPCTL = diepctli.d32;

    diepint_data_t diepinti;
    do
    {
        diepinti.d32 = USB->DIEP[EpIdx].DIEPINT;
    }
    while (!diepinti.b.inepnakeff);

    static const diepint_data_t IntrToClear = {.b = {.inepnakeff = 1}};
    USB->DIEP[EpIdx].DIEPINT = IntrToClear.d32;
}

static void ActivateOutEp(uint8_t EpIdx, EpType_t EpType, uint16_t Mps)
{
    ASSERT(EpIdx != 0);
    depctl_data_t doepctli = {.d32 = USB->DOEP[EpIdx].DOEPCTL};
    ASSERT(!doepctli.b.usbactep);

    doepctli.b.eptype = EpType;
    doepctli.b.mps = Mps;
    doepctli.b.setd0pid = 1;
    doepctli.b.setd1pid = 0;
    doepctli.b.usbactep = 1;
    USB->DOEP[EpIdx].DOEPCTL = doepctli.d32;

    USB->DAINTMSK |= BIT(16 + EpIdx);

    USB_PRINT_INFO3("After ActivateOutEp, USB->DOEP[%d].DOEPCTL: 0x%x, USB->DAINTMSK: 0x%x",
                    EpIdx, USB->DOEP[EpIdx].DOEPCTL, USB->DAINTMSK);
}

static void DeactivateOutEp(uint8_t EpIdx)
{
    depctl_data_t doepctli = {.d32 = USB->DOEP[EpIdx].DOEPCTL};
    if (!doepctli.b.usbactep || EpIdx == 0)
    {
        return;
    }

    StopOutXfer(EpIdx);

    doepctli.d32 = USB->DOEP[EpIdx].DOEPCTL;
    doepctli.b.usbactep = 0;
    USB->DOEP[EpIdx].DOEPCTL = doepctli.d32;

    USB->DAINTMSK &= ~BIT(16 + EpIdx);
}

static void StopOutXfer(uint8_t EpIdx)
{
    // These two step are not appeared in vendor sample code,
    // but appeared in programming guide.
    WaitAhbIdle();
    FlushRxFifo();

    DisableOutEp(EpIdx);
    ResetOutXferDbAndInvokeCb(USBCBRES_XFER_ABORT, EpIdx);
}

static void DisableOutEp(uint8_t EpIdx)
{
    // Ep0 out direction is not allowed to be disabled.
    ASSERT(EpIdx != 0);

    depctl_data_t doepctli = {.d32 = USB->DOEP[EpIdx].DOEPCTL};
    if (!doepctli.b.epena)
    {
        return;
    }

    SetGlobalOutNak();

    doepctli.d32 = USB->DOEP[EpIdx].DOEPCTL;
    doepctli.b.epdis = 1;
    doepctli.b.epena = 0;
    doepctli.b.snak = 1;
    USB->DOEP[EpIdx].DOEPCTL = doepctli.d32;

    doepint_data_t doepinti;
    do
    {
        doepinti.d32 = USB->DOEP[EpIdx].DOEPINT;
    }
    while (!doepinti.b.epdisabled);

    static const doepint_data_t IntrToClear = {.b = {.epdisabled = 1}};
    USB->DOEP[EpIdx].DOEPINT = IntrToClear.d32;

    ClearGlobalOutNak();
}

static void SetGlobalOutNak(void)
{
    gintsts_data_t gintsts = {.d32 = USB->GINTSTS};
    if (gintsts.b.goutnakeff)
    {
        return;
    }

    dctl_data_t dctl = {.d32 = USB->DCTL};
    dctl.b.sgoutnak = 1;
    dctl.b.cgoutnak = 0;
    USB->DCTL = dctl.d32;

    do
    {
        gintsts.d32 = USB->GINTSTS;
    }
    while (!gintsts.b.goutnakeff);
    // goutnakeff bit is read only. No need to clear.
}

static void ClearGlobalOutNak(void)
{
    gintsts_data_t gintsts = {.d32 = USB->GINTSTS};
    if (!gintsts.b.goutnakeff)
    {
        return;
    }

    dctl_data_t dctl = {.d32 = USB->DCTL};
    dctl.b.sgoutnak = 0;
    dctl.b.cgoutnak = 1;
    USB->DCTL = dctl.d32;
}

static XferState_t ContinueUncmplCtrlBulkInXfer(uint8_t EpIdx)
{
    XferState_t XferState = XFERSTATE_INVALID;

    depctl_data_t diepctli = {.d32 = USB->DIEP[EpIdx].DIEPCTL};
    ASSERT(!diepctli.b.epena);

    gpUsbDb->aInXfer[EpIdx].BytesSent += gpUsbDb->aInXfer[EpIdx].BytesSending;
    gpUsbDb->aInXfer[EpIdx].BytesSending = 0;
    ASSERT(gpUsbDb->aInXfer[EpIdx].BytesSent <= gpUsbDb->aInXfer[EpIdx].BytesTotal);

    if (gpUsbDb->aInXfer[EpIdx].BytesSent < gpUsbDb->aInXfer[EpIdx].BytesTotal)
    {
        // Some data has not been sent. Send as much data as possible.
        const uint16_t Mps = GetInEpMps(EpIdx);
        // ASSERT(gpUsbDb->aInXfer[EpIdx].BytesSent % Mps == 0);

        uint32_t BytesResidual = gpUsbDb->aInXfer[EpIdx].BytesTotal - gpUsbDb->aInXfer[EpIdx].BytesSent;
        uint32_t XferBytes = Min2(GetInXferMaxBytes(EpIdx), BytesResidual);

        volatile InDmaDesc_t *pDmaDesc = &gpUsbDb->aInDmaDesc[EpIdx];
        pDmaDesc->Quad.NonIso.TxBytes = XferBytes;
        pDmaDesc->Quad.NonIso.Reserved0 = 0;
        pDmaDesc->Quad.NonIso.InterruptOnComplete = 1;
        pDmaDesc->Quad.NonIso.ShortPacket = (XferBytes % Mps != 0);
        pDmaDesc->Quad.NonIso.Last = 1;
        pDmaDesc->Quad.NonIso.TransmitState = QUAD_TXSTS_SUCCESS;
        pDmaDesc->Quad.NonIso.BufferState = QUAD_BS_HOST_READY;

        pDmaDesc->BufAddr = (uint32_t)gpUsbDb->aInXfer[EpIdx].pBuf + gpUsbDb->aInXfer[EpIdx].BytesSent;

        USB->DIEP[EpIdx].DIEPDMA = (uint32_t)pDmaDesc;

        diepctli.b.epena = 1;
        diepctli.b.cnak = 1;
        USB->DIEP[EpIdx].DIEPCTL = diepctli.d32;

        gpUsbDb->aInXfer[EpIdx].BytesSending = XferBytes;

        XferState = XFERSTATE_XFERING;
    }
    else if (gpUsbDb->aInXfer[EpIdx].ToSendZlp)
    {
        // All data has been sent, and only zlp is waiting to send. Send zlp.
        volatile InDmaDesc_t *pDmaDesc = &gpUsbDb->aInDmaDesc[EpIdx];
        pDmaDesc->Quad.NonIso.TxBytes = 0;
        pDmaDesc->Quad.NonIso.Reserved0 = 0;
        pDmaDesc->Quad.NonIso.InterruptOnComplete = 1;
        pDmaDesc->Quad.NonIso.ShortPacket = 1;
        pDmaDesc->Quad.NonIso.Last = 1;
        pDmaDesc->Quad.NonIso.TransmitState = QUAD_TXSTS_SUCCESS;
        pDmaDesc->Quad.NonIso.BufferState = QUAD_BS_HOST_READY;

        pDmaDesc->BufAddr = (uint32_t)gpUsbDb->aInXfer[EpIdx].pBuf + gpUsbDb->aInXfer[EpIdx].BytesSent;

        USB->DIEP[EpIdx].DIEPDMA = (uint32_t)pDmaDesc;

        diepctli.b.epena = 1;
        diepctli.b.cnak = 1;
        USB->DIEP[EpIdx].DIEPCTL = diepctli.d32;

        gpUsbDb->aInXfer[EpIdx].ToSendZlp = false;

        XferState = XFERSTATE_XFERING;
    }
    else
    {
        // All data has been sent, inlcuding zlp. Invoke callback.
        ResetInXferDbAndInvokeCb(USBCBRES_OK, EpIdx);

        XferState = XFERSTATE_DONE;
    }

    ASSERT(XferState != XFERSTATE_INVALID);
    return XferState;
}

static XferState_t ContinueUncmplCtrlBulkOutXfer(uint8_t EpIdx)
{
    depctl_data_t doepctli = {.d32 = USB->DOEP[EpIdx].DOEPCTL};
    if (EpIdx != 0)
    {
        ASSERT(!doepctli.b.epena);
    }

    const uint16_t Mps = GetOutEpMps(EpIdx);
    volatile OutDmaDesc_t *pDmaDesc = &gpUsbDb->aOutDmaDesc[EpIdx];

    bool MoreDataToRcv;
    if (gpUsbDb->aOutXfer[EpIdx].BytesRcving == 0)
    {
        // Means this function is invoked in Usb_CtrlBulkEpRcvDataEx().
        MoreDataToRcv = true;
    }
    else
    {
        // Means this function is invoked in OutXferCmpl intr.
        uint32_t BytesRcvedThisCycle = gpUsbDb->aOutXfer[EpIdx].BytesRcving - pDmaDesc->Quad.NonIso.RxBytes;
        gpUsbDb->aOutXfer[EpIdx].BytesRcved += BytesRcvedThisCycle;
        gpUsbDb->aOutXfer[EpIdx].BytesRcving = 0;
        if (gpUsbDb->aOutXfer[EpIdx].BytesRcved > gpUsbDb->aOutXfer[EpIdx].BytesTotal)
        {
            USB_PRINT_INFO2("bytes received: %d, data: %s", gpUsbDb->aOutXfer[EpIdx].BytesRcved,
                            TRACE_BINARY(gpUsbDb->aOutXfer[EpIdx].BytesRcved, gpUsbDb->aOutXfer[EpIdx].pBuf));
        }
        ASSERT(gpUsbDb->aOutXfer[EpIdx].BytesRcved <= gpUsbDb->aOutXfer[EpIdx].BytesTotal);
        if (gpUsbDb->aOutXfer[EpIdx].BytesRcved == gpUsbDb->aOutXfer[EpIdx].BytesTotal ||
            pDmaDesc->Quad.NonIso.ShortPacket)
        {
            // All bytes were received, or short packet was received. Out xfer complete. Invoke Callback.
            MoreDataToRcv = false;
        }
        else
        {
            MoreDataToRcv = true;
        }
    }

    if (MoreDataToRcv)
    {
        uint32_t BytesResidual = gpUsbDb->aOutXfer[EpIdx].BytesTotal - gpUsbDb->aOutXfer[EpIdx].BytesRcved;
        uint32_t XferBytes = Min2(GetOutXferMaxBytes(EpIdx), BytesResidual);
        gpUsbDb->aOutXfer[EpIdx].BytesRcving = RoundUpDiv(XferBytes, Mps) * Mps;

        pDmaDesc->Quad.NonIso.RxBytes = gpUsbDb->aOutXfer[EpIdx].BytesRcving;
        pDmaDesc->Quad.NonIso.Reserved0 = 0;
        pDmaDesc->Quad.NonIso.MTRF = 0;
        pDmaDesc->Quad.NonIso.SR = 0;
        pDmaDesc->Quad.NonIso.InterruptOnComplete = 1;
        pDmaDesc->Quad.NonIso.ShortPacket = 0;
        pDmaDesc->Quad.NonIso.Last = 1;
        pDmaDesc->Quad.NonIso.ReceiveState = QUAD_RXSTS_SUCCESS;
        pDmaDesc->Quad.NonIso.BufferState = QUAD_BS_HOST_READY;

        pDmaDesc->BufAddr = (uint32_t)gpUsbDb->aOutXfer[EpIdx].pBuf + gpUsbDb->aOutXfer[EpIdx].BytesRcved;

        USB->DOEP[EpIdx].DOEPDMA = (uint32_t)pDmaDesc;

        doepctli.b.epena = 1;
        doepctli.b.cnak = 1;
        USB->DOEP[EpIdx].DOEPCTL = doepctli.d32;
    }
    else
    {
        ResetOutXferDbAndInvokeCb(USBCBRES_OK, EpIdx);
    }

    return MoreDataToRcv ? XFERSTATE_XFERING : XFERSTATE_DONE;
}

static void HandleIsoIntrInXferCmpl(uint8_t EpIdx)
{
    depctl_data_t diepctli = {.d32 = USB->DIEP[EpIdx].DIEPCTL};
    ASSERT(diepctli.b.eptype == DEPCTL_EPTYPE_INTR || diepctli.b.eptype == DEPCTL_EPTYPE_ISO);
    ASSERT(!diepctli.b.epena);

    gpUsbDb->aInXfer[EpIdx].BytesSent += gpUsbDb->aInXfer[EpIdx].BytesSending;
    gpUsbDb->aInXfer[EpIdx].BytesSending = 0;

    ResetInXferDbAndInvokeCb(USBCBRES_OK, EpIdx);
}

static void HandleIsoIntrOutXferCmpl(uint8_t EpIdx, doepint_data_t ActDoepint)
{
    depctl_data_t doepctli = {.d32 = USB->DOEP[EpIdx].DOEPCTL};
    ASSERT(doepctli.b.eptype == DEPCTL_EPTYPE_INTR || doepctli.b.eptype == DEPCTL_EPTYPE_ISO);
    // ISO OUT EP is not disable after transfer completed.
    if (doepctli.b.eptype != DEPCTL_EPTYPE_ISO)
    {
        ASSERT(!doepctli.b.epena);
    }

    volatile OutDmaDesc_t *pDmaDesc = &gpUsbDb->aOutDmaDesc[EpIdx];
    uint32_t UpdatedRxBytes = (doepctli.b.eptype == DEPCTL_EPTYPE_INTR) ?
                              pDmaDesc->Quad.NonIso.RxBytes : pDmaDesc->Quad.Iso.RxBytes;
    uint32_t BytesRcvedThisCycle = gpUsbDb->aOutXfer[EpIdx].BytesRcving - UpdatedRxBytes;

    gpUsbDb->aOutXfer[EpIdx].BytesRcved += BytesRcvedThisCycle;
    gpUsbDb->aOutXfer[EpIdx].BytesRcving = 0;

    ResetOutXferDbAndInvokeCb(USBCBRES_OK, EpIdx);
}

static void ResetInXferDbAndInvokeCb(UsbCbRes_t CbRes, uint8_t EpIdx)
{
    SendCmplCb_t pfnSendCmplCb = gpUsbDb->aInXfer[EpIdx].pfnSendCmplCb;
    void *pBuf = gpUsbDb->aInXfer[EpIdx].pBuf;
    uint32_t BytesSent = gpUsbDb->aInXfer[EpIdx].BytesSent;

    // ATTENTION: Cb may invoke send/revceive data function which modifies gpUsbDb->aInXfer[]/gpUsbDb->aOutXfer[],
    // so must reset gpUsbDb->aInXfer[]/gpUsbDb->aOutXfer[] before cb is invoked.
    memset(&gpUsbDb->aInXfer[EpIdx], 0, sizeof(gpUsbDb->aInXfer[EpIdx]));

    if (pfnSendCmplCb != NULL)
    {
        pfnSendCmplCb(CbRes, EpIdx, pBuf, BytesSent);
    }
}

static void ResetOutXferDbAndInvokeCb(UsbCbRes_t CbRes, uint8_t EpIdx)
{
    RcvCmplCb_t pfnRcvCmplCb = gpUsbDb->aOutXfer[EpIdx].pfnRcvCmplCb;
    void *pBuf = gpUsbDb->aOutXfer[EpIdx].pBuf;
    uint32_t BytesRcved = gpUsbDb->aOutXfer[EpIdx].BytesRcved;

    // ATTENTION: Cb may invoke send/revceive data function which modifies gpUsbDb->aInXfer[]/gpUsbDb->aOutXfer[],
    // so must reset gpUsbDb->aInXfer[]/gpUsbDb->aOutXfer[] before cb is invoked.
    memset(&gpUsbDb->aOutXfer[EpIdx], 0, sizeof(gpUsbDb->aOutXfer[EpIdx]));

    if (pfnRcvCmplCb != NULL)
    {
        SCB_InvalidateDCache_by_Addr(pBuf, BytesRcved);
        pfnRcvCmplCb(CbRes, EpIdx, pBuf, BytesRcved);
    }
}

static uint32_t GetInXferMaxBytes(uint8_t EpIdx)
{
    uint16_t Mps = GetInEpMps(EpIdx);
    return 0xffff / Mps * Mps;
}

static uint32_t GetOutXferMaxBytes(uint8_t EpIdx)
{
    uint16_t Mps = GetOutEpMps(EpIdx);
    return (EpIdx == 0) ? Mps : (0xffff / Mps * Mps);
}

static void InitOnReset(void)
{
    for (uint8_t i = 0; i < OUT_EP_CNT; ++i)
    {
        depctl_data_t doepctl = {.d32 = USB->DOEP[i].DOEPCTL};
        doepctl.b.snak = 1;
        USB->DOEP[i].DOEPCTL = doepctl.d32;
    }

    gintmsk_data_t gintmsk = {.d32 = USB->GINTMSK};
    gintmsk.b.inepintr = 1;
    gintmsk.b.outepintr = 1;
    USB->GINTMSK = gintmsk.d32;

    daint_data_t daintmsk = {.d32 = USB->DAINTMSK};
    daintmsk.b.inep0 = 1;
    daintmsk.b.outep0 = 1;
    USB->DAINTMSK = daintmsk.d32;

    // Refer to programming guide p298.
    diepmsk_data_t diepmsk = {.d32 = USB->DIEPMSK};
    diepmsk.b.xfercompl = 1;
//    diepmsk.b.intktxfemp = 1;
    diepmsk.b.ahberr = 1;
    diepmsk.b.bna = 1;
    USB->DIEPMSK = diepmsk.d32;

    doepmsk_data_t doepmsk = {.d32 = USB->DOEPMSK};
    doepmsk.b.setup = 1;  // setup phase done
    doepmsk.b.xfercompl = 1;
    doepmsk.b.stsphsercvd = 1;
    doepmsk.b.ahberr = 1;
    doepmsk.b.bna = 1;
//    doepmsk.b.outtknepdis = 1;
    USB->DOEPMSK = doepmsk.d32;

    ResizeFifo();

    dcfg_data_t dcfg = {.d32 = USB->DCFG};
    dcfg.b.devaddr = 0;
    USB->DCFG = dcfg.d32;
}

#define TX_FIFO_SIZE(EpIdx)  (kaTxFifoBytesTable[EpIdx] / 4)

// Only invoked in InitOnReset().
static void ResizeFifo(void)
{
    USB_PRINT_INFO1("GSNPSID: 0x%x", USB->GSNPSID);
    USB_PRINT_INFO2("GRXFSIZ: 0x%x, GNPTXFSIZ: 0x%x", USB->GRXFSIZ, USB->GNPTXFSIZ);
    USB_PRINT_INFO5("DIEPTXF1~5: 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, ", USB->DIEPTXF[0], USB->DIEPTXF[1],
                    USB->DIEPTXF[2], USB->DIEPTXF[3], USB->DIEPTXF[4]);

    // 1. Get Tx FIFO size, and caculate Rx FIFO size.
    uint32_t TotalFifoSize = USB->GHWCFG3 >> 16;

    uint32_t TotalTxFifoSize = 0;
    for (uint8_t EpIdx = 0; EpIdx < IN_EP_CNT; ++EpIdx)
    {
        TotalTxFifoSize += TX_FIFO_SIZE(EpIdx);
    }

    ASSERT(TotalFifoSize > TotalTxFifoSize);
    uint32_t RxFifoSize = TotalFifoSize - TotalTxFifoSize;
    ASSERT(RxFifoSize > 512); // Maybe less than 512 is also OK?

    // 2. Write back.
    USB->GRXFSIZ = RxFifoSize;

    fifosize_data_t CurrFifo, LastFifo;

    CurrFifo.d32 = USB->GNPTXFSIZ;
    ASSERT(TX_FIFO_SIZE(0) <= CurrFifo.b.depth);
    CurrFifo.b.startaddr = RxFifoSize;
    CurrFifo.b.depth = TX_FIFO_SIZE(0);
    USB->GNPTXFSIZ = CurrFifo.d32;

    LastFifo = CurrFifo;

    for (uint8_t EpIdx = 1; EpIdx < IN_EP_CNT; ++EpIdx)
    {
        CurrFifo.d32 = USB->DIEPTXF[EpIdx - 1];
        ASSERT(TX_FIFO_SIZE(EpIdx) <= CurrFifo.b.depth);
        CurrFifo.b.startaddr = LastFifo.b.startaddr + LastFifo.b.depth;
        CurrFifo.b.depth = TX_FIFO_SIZE(EpIdx);
        USB->DIEPTXF[EpIdx - 1] = CurrFifo.d32;

        LastFifo = CurrFifo;
    }

    // 2.5 Is setting USB->GDFIFOCFG necessary?

    // 3.
    FlushAllFifo();

    // 4. Link FIFO to IN ep.
    for (uint8_t EpIdx = 0; EpIdx < IN_EP_CNT; ++EpIdx)
    {
        depctl_data_t diepctl = {.d32 = USB->DIEP[EpIdx].DIEPCTL};
        diepctl.b.txfnum = EpIdx;
        USB->DIEP[EpIdx].DIEPCTL = diepctl.d32;
    }

    USB_PRINT_INFO2("GRXFSIZ: 0x%x, GNPTXFSIZ: 0x%x", USB->GRXFSIZ, USB->GNPTXFSIZ);
    USB_PRINT_INFO5("DIEPTXF1~5: 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, ", USB->DIEPTXF[0], USB->DIEPTXF[1],
                    USB->DIEPTXF[2], USB->DIEPTXF[3], USB->DIEPTXF[4]);
}

static void FlushAllFifo(void)
{
    grstctl_t grstctl = {.b = {.txfnum = 0x10, .txfflsh = 1, .rxfflsh = 1}};
    USB->GRSTCTL = grstctl.d32;
    do
    {
        grstctl.d32 = USB->GRSTCTL;
    }
    while (grstctl.b.txfflsh || grstctl.b.rxfflsh);
}

static void FlushTxFifo(uint8_t FifoIdx)
{
    grstctl_t grstctl = {.b = {.txfnum = FifoIdx, .txfflsh = 1}};
    USB->GRSTCTL = grstctl.d32;
    do
    {
        grstctl.d32 = USB->GRSTCTL;
    }
    while (grstctl.b.txfflsh);
}

static void FlushRxFifo(void)
{
    grstctl_t grstctl = {.b = {.rxfflsh = 1}};
    USB->GRSTCTL = grstctl.d32;
    do
    {
        grstctl.d32 = USB->GRSTCTL;
    }
    while (grstctl.b.rxfflsh);
}

static void WaitAhbIdle(void)
{
    grstctl_t grstctl;
    do
    {
        grstctl.d32 = USB->GRSTCTL;
    }
    while (!grstctl.b.ahbidle);
}

static void SoftResetController(void)
{
    USB_PRINT_INFO0("SoftResetController start");

    WaitAhbIdle();

    // CSftRst is W/R. other bit is R or R/W1S
    static const grstctl_t BitToSet = {.b = {.csftrst = 1}};
    USB->GRSTCTL = BitToSet.d32;

    // check whether reset is done
    // USB_GRSTCTL_CSFTRSTDONE is not support by this IP version?
    grstctl_t grstctl;
    do
    {
        grstctl.d32 = USB->GRSTCTL;
    }
    while (grstctl.b.csftrst);

    platform_delay_ms(3);

    USB_PRINT_INFO0("SoftResetController end");
}

static void ResetUsbDb(void)
{
    gpUsbDb->CurrCfgValue = 0;
    memset(gpUsbDb->aIntfCurrAltSetting, 0, sizeof(gpUsbDb->aIntfCurrAltSetting));
    gpUsbDb->IsRemoteWakeupAllowedByHost = false;
    gpUsbDb->TestModeSelector = 0;
    memset(gpUsbDb->aInXfer, 0, sizeof(gpUsbDb->aInXfer));
    memset(gpUsbDb->aOutXfer, 0, sizeof(gpUsbDb->aOutXfer));
}

static void UnstallOutEp(uint8_t EpIdx)
{
    depctl_data_t doepctl = {.d32 = USB->DOEP[EpIdx].DOEPCTL};
    doepctl.b.stall = 0; // Core automatically clears this bit whe a setup pkt is received.
    if (doepctl.b.eptype == DEPCTL_EPTYPE_BULK || doepctl.b.eptype == DEPCTL_EPTYPE_INTR)
    {
        doepctl.b.setd0pid = 1;
    }
    USB->DOEP[EpIdx].DOEPCTL = doepctl.d32;

    if (gpUsbDb->apfnOutEpHaltClearCb[EpIdx] != NULL)
    {
        gpUsbDb->apfnOutEpHaltClearCb[EpIdx](EpIdx);
        gpUsbDb->apfnOutEpHaltClearCb[EpIdx] = NULL;
    }
}

static void UnstallInEp(uint8_t EpIdx)
{
    depctl_data_t diepctl = {.d32 = USB->DIEP[EpIdx].DIEPCTL};
    diepctl.b.stall = 0; // Core automatically clears this bit whe a setup pkt is received.
    if (diepctl.b.eptype == DEPCTL_EPTYPE_BULK || diepctl.b.eptype == DEPCTL_EPTYPE_INTR)
    {
        diepctl.b.setd0pid = 1;
    }
    USB->DIEP[EpIdx].DIEPCTL = diepctl.d32;

    if (gpUsbDb->apfnInEpHaltClearCb[EpIdx] != NULL)
    {
        gpUsbDb->apfnInEpHaltClearCb[EpIdx](EpIdx | 0x80);
        gpUsbDb->apfnInEpHaltClearCb[EpIdx] = NULL;
    }
}

static void SoftDisconnect(void)
{
    dctl_data_t dctl = {.d32 = USB->DCTL};
    dctl.b.sftdiscon = 1;
    USB->DCTL = dctl.d32;
}

static const uint16_t kaEp0MpsTable[4] = {64, 32, 16, 8};

static inline uint16_t GetInEpMps(uint8_t EpIdx)
{
    depctl_data_t diepctl = {.d32 = USB->DIEP[EpIdx].DIEPCTL};
    uint32_t Mps = (EpIdx == 0) ? kaEp0MpsTable[diepctl.b.mps] : diepctl.b.mps;
    // For the convenience of DMA fetching DWORD-aligned data;
    // ASSERT(Mps % 4 == 0);
    return Mps;
}

static inline uint16_t GetOutEpMps(uint8_t EpIdx)
{
    depctl_data_t doepctl = {.d32 = USB->DOEP[EpIdx].DOEPCTL};
    uint32_t Mps = (EpIdx == 0) ? kaEp0MpsTable[doepctl.b.mps] : doepctl.b.mps;
    // For the convenience of DMA fetching DWORD-aligned data;
    // ASSERT(Mps % 4 == 0);
    return Mps;
}

static inline EpType_t GetInEpType(uint8_t EpIdx)
{
    depctl_data_t diepctl = {.d32 = USB->DIEP[EpIdx].DIEPCTL};
    return (EpType_t)diepctl.b.eptype;
}

static inline EpType_t GetOutEpType(uint8_t EpIdx)
{
    depctl_data_t doepctl = {.d32 = USB->DOEP[EpIdx].DOEPCTL};
    return (EpType_t)doepctl.b.eptype;
}

static inline bool IsEpHalt(uint8_t EpAddr)
{
    depctl_data_t depctli = {.d32 = IsInEp(EpAddr) ?
                                    USB->DIEP[GetEpIdx(EpAddr)].DIEPCTL : USB->DOEP[GetEpIdx(EpAddr)].DOEPCTL
                            };
    return depctli.b.stall ? true : false;
}

static inline UsbSpd_t GetEnumedSpeed(void)
{
    static const UsbSpd_t SpeedTable[4] = {USBSPD_HS, USBSPD_FS,
                                           USBSPD_LS, USBSPD_FS
                                          };
    dsts_data_t dsts = {.d32 = USB->DSTS};
    return SpeedTable[dsts.b.enumspd];
}

static void EnableIntr(void)
{
    RamVectorTableUpdate(USB_VECTORn, USB_Handler);

    NVIC_InitTypeDef nvic_init_struct;
    nvic_init_struct.NVIC_IRQChannel = USB_IRQn;
    nvic_init_struct.NVIC_IRQChannelCmd = ENABLE;
    nvic_init_struct.NVIC_IRQChannelPriority = 4;
    NVIC_Init(&nvic_init_struct);
}

static void DisableIntr(void)
{
    NVIC_DisableIRQ(USB_IRQn);
}

static inline void GloballyMaskIntr(void)
{
    gahbcfg_data_t gahbcfg = {.d32 = USB->GAHBCFG};
    gahbcfg.b.glblintrmsk = 0;
    USB->GAHBCFG = gahbcfg.d32;
}

static inline void GloballyUnmaskIntr(void)
{
    gahbcfg_data_t gahbcfg = {.d32 = USB->GAHBCFG};
    gahbcfg.b.glblintrmsk = 1;
    USB->GAHBCFG = gahbcfg.d32;
}

static void USB_Handler(void)
{
    GloballyMaskIntr();

    UsbTaskMsg_t Msg = {.Type = USB_INTR};
    bool Res = os_msg_send(gpUsbDb->hMsgQueue, &Msg, 0);
    ASSERT(Res);
}

static void HandleIntr(void)
{
    gintsts_data_t ActGint = {.d32 = USB->GINTSTS & USB->GINTMSK};

    if (ActGint.b.outepintr)
    {
        HandleOEpIntr();
    }
    if (ActGint.b.inepint)
    {
        HandleIEpIntr();
    }
    if (ActGint.b.sofintr)
    {
        HandleSofIntr();
    }
    if (ActGint.b.usbsuspend)
    {
        HandleSuspendIntr();
    }
    if (ActGint.b.wkupintr)
    {
        HandleResumeIntr();
    }
    if (ActGint.b.enumdone)
    {
        HandleEnumDoneIntr();
    }
    if (ActGint.b.usbreset)
    {
        HandleResetIntr();
    }

    USB->GINTSTS = ActGint.d32;
    GloballyUnmaskIntr();
}

static void HandleResetIntr(void)
{
    SoftResetController();
    ResetUsbDb();
    InitController();
    InitDeviceMode();
    InitOnReset();

    Ep0CtrlXferSm(EP0EVENT_RESET);
}

static void HandleEnumDoneIntr(void)
{
    UsbSpd_t Speed = GetEnumedSpeed();
    USB_PRINT_INFO1("Enum done. Speed: %d", Speed);
    if ((Speed != USBSPD_HS) && (Speed != USBSPD_FS))
    {
        USB_PRINT_ERROR1("HandleEnumDoneIntr, unsupported speed %d", Speed);
        return;
    }

    depctl_data_t diepctl0 = {.d32 = USB->DIEP[0].DIEPCTL};
    diepctl0.b.mps = 0; // Mps = 64.
    USB->DIEP[0].DIEPCTL = diepctl0.d32;

    depctl_data_t doepctl0 = {.d32 = USB->DOEP[0].DOEPCTL};
    doepctl0.b.mps = 0; // Mps = 64.
    USB->DOEP[0].DOEPCTL = doepctl0.d32;

    Ep0CtrlXferSm(EP0EVENT_ENUM_DONE);

    gpUsbDb->pCs = &gpUsbDb->a[Speed];

    uint8_t FncCnt = gpUsbDb->pCs->FncCnt;
    const Fnc_t **ppFnc = gpUsbDb->pCs->apFnc;
    for (uint8_t i = 0; i < FncCnt; ++i)
    {
        if (ppFnc[i]->pfnEnumDoneCb != NULL)
        {
            ppFnc[i]->pfnEnumDoneCb();
        }
    }

    gintmsk_data_t gintmsk = {.d32 = USB->GINTMSK};
    gintmsk.b.erlysuspend = 1;
    gintmsk.b.usbsuspend = 1;
    gintmsk.b.wkupintr = 1;
    // Unmask sof intr if needed.
    for (uint8_t i = 0; i < FncCnt; ++i)
    {
        if (ppFnc[i]->pfnSofCb != NULL)
        {
            gintmsk.b.sofintr = 1;
            break;
        }
    }
    USB->GINTMSK = gintmsk.d32;
}

static void HandleOEpIntr(void)
{
    uint32_t ActDaint = USB->DAINT & USB->DAINTMSK;

    // handle intr from ep0.
    if (ActDaint & BIT(16))
    {
        doepint_data_t ActDoepint = {.d32 = USB->DOEP[0].DOEPINT & USB->DOEPMSK};
        USB_PRINT_INFO1("Ep0 ActDoepint: 0x%x", ActDoepint.d32);
        // ATTENTION: Must clear doepint/diepint before handling them, or control out transfer may fail.
        USB->DOEP[0].DOEPINT = ActDoepint.d32;

        if (!ActDoepint.b.setup && ActDoepint.b.xfercompl)
        {
            Ep0CtrlXferSm(EP0EVENT_OEPINT_XFERCMPL);
        }
        else if (ActDoepint.b.setup && !ActDoepint.b.xfercompl)
        {
            Ep0CtrlXferSm(EP0EVENT_OEPINT_SETUPDONE);
        }
        else if (ActDoepint.b.setup && ActDoepint.b.xfercompl)
        {
            Ep0CtrlXferSm(EP0EVENT_OEPINT_XFERCMPL_AND_SETUPDONE);
        }
        if (ActDoepint.b.ahberr || ActDoepint.b.bna)
        {
            ASSERT(0);
        }
        if (ActDoepint.b.outtknepdis)
        {
        }
    }

    // handle intr from other ep.
    for (uint8_t EpIdx = 1; EpIdx < OUT_EP_CNT; ++EpIdx)
    {
        // Intr of EpIdx is set.
        if (ActDaint & BIT(16 + EpIdx))
        {
            doepint_data_t ActDoepint = {.d32 = USB->DOEP[EpIdx].DOEPINT & USB->DOEPMSK};
            USB_PRINT_INFO2("Ep%x ActDoepint: 0x%x", EpIdx, ActDoepint.d32);
            USB->DOEP[EpIdx].DOEPINT = ActDoepint.d32;
            if (ActDoepint.b.xfercompl)
            {
                if (GetOutEpType(EpIdx) == EPTYPE_BULK || GetOutEpType(EpIdx) == EPTYPE_CTRL)
                {
                    ContinueUncmplCtrlBulkOutXfer(EpIdx);
                }
                else
                {
                    HandleIsoIntrOutXferCmpl(EpIdx, ActDoepint);
                }
            }
            if (ActDoepint.b.ahberr || ActDoepint.b.bna)
            {
                ASSERT(0);
            }
            if (ActDoepint.b.outtknepdis)
            {
            }
        }
    }
}

static void HandleIEpIntr(void)
{
    uint32_t ActDaint = USB->DAINT & USB->DAINTMSK;

    // handle intr from ep0.
    if (ActDaint & BIT(0))
    {
        diepint_data_t ActDiepint = {.d32 = USB->DIEP[0].DIEPINT & USB->DIEPMSK};
        USB_PRINT_INFO1("Ep0 ActDiepint: 0x%x", ActDiepint.d32);
        USB->DIEP[0].DIEPINT = ActDiepint.d32;

        if (ActDiepint.b.xfercompl)
        {
            Ep0CtrlXferSm(EP0EVENT_IEPINT_XFERCMPL);
        }
        if (ActDiepint.b.ahberr || ActDiepint.b.bna)
        {
            ASSERT(0);
        }
    }

    // handle intr from other ep.
    for (uint8_t EpIdx = 1; EpIdx < IN_EP_CNT; ++EpIdx)
    {
        // Intr of EpIdx is set.
        if (ActDaint & BIT(EpIdx))
        {
            diepint_data_t ActDiepint = {.d32 = USB->DIEP[EpIdx].DIEPINT & USB->DIEPMSK};
            USB_PRINT_INFO2("Ep%x ActDiepint: 0x%x", EpIdx, ActDiepint.d32);
            USB->DIEP[EpIdx].DIEPINT = ActDiepint.d32;

            if (ActDiepint.b.xfercompl)
            {
                if (GetInEpType(EpIdx) == EPTYPE_BULK || GetInEpType(EpIdx) == EPTYPE_CTRL)
                {
                    ContinueUncmplCtrlBulkInXfer(EpIdx);
                }
                else
                {
                    HandleIsoIntrInXferCmpl(EpIdx);
                }
            }
            if (ActDiepint.b.ahberr || ActDiepint.b.bna)
            {
                ASSERT(0);
            }
        }
    }
}

static void HandleSofIntr(void)
{
    uint8_t FncCnt = gpUsbDb->pCs->FncCnt;
    const Fnc_t **ppFnc = gpUsbDb->pCs->apFnc;

    dsts_data_t dsts = {.d32 = USB->DSTS};
    for (uint8_t i = 0; i < FncCnt; ++i)
    {
        if (ppFnc[i]->pfnSofCb != NULL)
        {
            ppFnc[i]->pfnSofCb(dsts.b.soffn);
        }
    }
}

static void HandleSuspendIntr(void)
{
    if (gpUsbDb->pInitParm->pfnSuspendCb != NULL)
    {
        gpUsbDb->pInitParm->pfnSuspendCb();
    }

    // suspend and resume intr is enabled after enumed.
    uint8_t FncCnt = gpUsbDb->pCs->FncCnt;
    const Fnc_t **ppFnc = gpUsbDb->pCs->apFnc;
    for (uint8_t i = 0; i < FncCnt; ++i)
    {
        if (ppFnc[i]->pfnSuspendCb != NULL)
        {
            ppFnc[i]->pfnSuspendCb();
        }
    }
}

static void HandleResumeIntr(void)
{
    if (gpUsbDb->pInitParm->pfnResumeCb != NULL)
    {
        gpUsbDb->pInitParm->pfnResumeCb();
    }

    uint8_t FncCnt = gpUsbDb->pCs->FncCnt;
    const Fnc_t **ppFnc = gpUsbDb->pCs->apFnc;
    for (uint8_t i = 0; i < FncCnt; ++i)
    {
        if (ppFnc[i]->pfnResumeCb != NULL)
        {
            ppFnc[i]->pfnResumeCb();
        }
    }
}

static void RcvSetupPkt(void)
{
    Usb_CtrlBulkEpRcvDataEx(0, gpUsbDb->pSetupPktBuf, SETUP_PKT_BTYES, NULL);
}

static void Ep0CtrlXferSm(Ep0Event_t Event)
{
    static Ep0State_t State = EP0STATE_INACTIVE;
    static Ep0State_t (*const aapfnEp0ActionTable[EP0STATE_CNT][EP0EVENT_CNT])(void) =
    {
        //0.Reset  1.EnumDone    2.OXferCmpl                3.SetupDone               4.OXferCmpl&SetupDone     5.IXferCmpl
        {Ep0Reset, Ep0WaitSetup, Ep0Illegal,                Ep0Illegal,               Ep0Illegal,                Ep0Illegal}, // 0.Inactive
        {Ep0Reset, Ep0Illegal,   Ep0WaitSetupDone,          Ep0Illegal,               Ep0ParseSetupPkt,          Ep0Illegal}, // 1.WaitSetup
        {Ep0Reset, Ep0Illegal,   Ep0WaitSetupDone,          Ep0ParseSetupPkt,         Ep0ParseSetupPkt,          Ep0Illegal}, // 2.WaitSetupDone
        {Ep0Reset, Ep0Illegal,   Ep0Illegal,                Ep0Illegal,               Ep0Illegal,                Ep0HandleRemainingInData}, // 3.WaitDataInDone
        {Ep0Reset, Ep0Illegal,   Ep0WaitSetup,              Ep0ParseAbnormalSetupPkt, Ep0ParseAbnormalSetupPkt,  Ep0Illegal}, // 4.WaitStatusOutDone
        {Ep0Reset, Ep0Illegal,   Ep0HandleRemainingOutData, Ep0Illegal,               Ep0HandleRemainingOutData, Ep0Illegal}, // 5.WaitDataOutDone
        {Ep0Reset, Ep0Illegal,   Ep0Illegal,                Ep0Illegal,               Ep0Illegal,                Ep0WaitSetupOrEnterTestMode}, // 6.WaitSatusInDone
    };

    USB_PRINT_INFO2("Ep0CtrlXferSm. State: %d, Event: %d", State, Event);
    State = aapfnEp0ActionTable[State][Event]();

    // All status stages are handled here.
    if (State == EP0STATE_WAIT_STATUS_IN_DONE)
    {
        Usb_CtrlBulkEpSendDataEx(0, gpUsbDb->pEp0Buf, 0, false, NULL);
    }
    else if (State == EP0STATE_WAIT_STATUS_OUT_DONE)
    {
        Usb_CtrlBulkEpRcvDataEx(0, gpUsbDb->pEp0Buf, 0, NULL);
    }

    USB_PRINT_INFO1("Ep0CtrlXferSm. NextState: %d", State);
}

static Ep0State_t Ep0Reset(void)
{
    return EP0STATE_INACTIVE;
}

static Ep0State_t Ep0WaitSetup(void)
{
    RcvSetupPkt();
    return EP0STATE_WAIT_SETUP;
}

static Ep0State_t Ep0WaitSetupOrEnterTestMode(void)
{
    if (gpUsbDb->TestModeSelector == 0)
    {
        RcvSetupPkt();
        return EP0STATE_WAIT_SETUP;
    }
    else
    {
        DisableIntr();
        dctl_data_t dctl = {.d32 = USB->DCTL};
        dctl.b.tstctl = gpUsbDb->TestModeSelector;
        USB->DCTL = dctl.d32;
        return EP0STATE_INVALID;
    }
}

static Ep0State_t Ep0WaitSetupDone(void)
{
    RcvSetupPkt();
    return EP0STATE_WAIT_SETUP_DONE;
}

static Ep0State_t Ep0ParseSetupPkt(void)
{
    SCB_InvalidateDCache_by_Addr((uint32_t *)gpUsbDb->pSetupPktBuf, SETUP_PKT_BTYES);
    USB_PRINT_INFO1("Ep0ParseSetupPkt: %s", TRACE_BINARY(SETUP_PKT_BTYES, gpUsbDb->pSetupPktBuf));

    static Ep0State_t (*const aapfnSetupPktHandler[REQ_TYPE_COUNT][REQ_RCPT_COUNT])(
        const SetupPkt_t *pSetupPkt) =
    {
        // 0.Device            1.Interface           2.Endpoint            3.Ohter
        {HandleStdDevReq,      HandleStdIntfReq,     HandleStdEpReq,       HandleUnsupportedReq}, // 0.Standard
        {HandleClassVendorReq, HandleClassVendorReq, HandleClassVendorReq, HandleClassVendorReq}, // 1.Class
        {HandleClassVendorReq, HandleClassVendorReq, HandleClassVendorReq, HandleClassVendorReq}, // 2.Vendor
    };
    uint8_t Type = gpUsbDb->pSetupPktBuf->bmRequestType_b.Type;
    uint8_t Recipient = gpUsbDb->pSetupPktBuf->bmRequestType_b.Recipient;
    if (!IS_VALID_REQ_TYPE(Type) || !IS_VALID_REQ_RCPT(Recipient))
    {
        ASSERT(0);
        return EP0STATE_INVALID;
    }

    // Only complete data stage in the handlers.
    return aapfnSetupPktHandler[Type][Recipient](gpUsbDb->pSetupPktBuf);
}

static Ep0State_t Ep0HandleRemainingInData(void)
{
    XferState_t XferState = ContinueUncmplCtrlBulkInXfer(0);
    if (XferState == XFERSTATE_DONE)
    {
        return EP0STATE_WAIT_STATUS_OUT_DONE;
    }
    else if (XferState == XFERSTATE_XFERING)
    {
        return EP0STATE_WAIT_DATA_IN_DONE;
    }
    else
    {
        ASSERT(0);
        return EP0STATE_INACTIVE;
    }
}

static Ep0State_t Ep0HandleRemainingOutData(void)
{
    XferState_t XferState = ContinueUncmplCtrlBulkOutXfer(0);
    if (XferState == XFERSTATE_DONE)
    {
        return EP0STATE_WAIT_STATUS_IN_DONE;
    }
    else if (XferState == XFERSTATE_XFERING)
    {
        return EP0STATE_WAIT_DATA_OUT_DONE;
    }
    else
    {
        ASSERT(0);
        return EP0STATE_INACTIVE;
    }
}

static Ep0State_t Ep0ParseAbnormalSetupPkt(void)
{
    StopInXfer(0);
    StopOutXfer(0);
    return Ep0ParseSetupPkt();
}

static Ep0State_t Ep0Illegal(void)
{
    ASSERT(0);
    return EP0STATE_INACTIVE;
}

static Ep0State_t HandleUnsupportedReq(const SetupPkt_t *pSetupPkt)
{
    Usb_StallInEp(0, NULL);
    Usb_StallOutEp(0, NULL);
    RcvSetupPkt();
    return EP0STATE_WAIT_SETUP;
}

static Ep0State_t HandleStdDevReq(const SetupPkt_t *pSetupPkt)
{
    Ep0State_t NextState = EP0STATE_INVALID;

    switch (pSetupPkt->bRequest)
    {
    case USB_REQ_GET_STATUS:
        {
            if (pSetupPkt->wLength != 2 || pSetupPkt->bmRequestType_b.Direction != REQ_DIR_IN)
            {
                return HandleUnsupportedReq(pSetupPkt);
            }
            DeviceStatus_t *pDeviceStatus = gpUsbDb->pEp0Buf;
            pDeviceStatus->d16 = 0;
            pDeviceStatus->b.RemoteWakeUp = gpUsbDb->IsRemoteWakeupAllowedByHost ? 1 : 0;
            pDeviceStatus->b.SelfPowered = gpUsbDb->pInitParm->IsSelfPowered ? 1 : 0;
            Usb_CtrlBulkEpSendDataEx(0, pDeviceStatus, sizeof(*pDeviceStatus), false, NULL);
            NextState = EP0STATE_WAIT_DATA_IN_DONE;
            break;
        }
    case USB_REQ_CLEAR_FEATURE:
        {
            if (pSetupPkt->wLength != 0 || pSetupPkt->wIndex != 0 ||
                pSetupPkt->wValue != FEATURESELECTOR_DEVICE_REMOTE_WAKEUP)
            {
                return HandleUnsupportedReq(pSetupPkt);
            }
            gpUsbDb->IsRemoteWakeupAllowedByHost = false;
            NextState = EP0STATE_WAIT_STATUS_IN_DONE;
            break;
        }
    case USB_REQ_SET_FEATURE:
        {
            if (pSetupPkt->wLength != 0)
            {
                return HandleUnsupportedReq(pSetupPkt);
            }
            switch (pSetupPkt->wValue)
            {
            case FEATURESELECTOR_DEVICE_REMOTE_WAKEUP:
                {
                    gpUsbDb->IsRemoteWakeupAllowedByHost = true;
                    break;
                }
            case FEATURESELECTOR_TEST_MODE:
                {
                    uint8_t TestSelector = HighByte_u16(pSetupPkt->wIndex);
                    EnterTestMode(TestSelector);
                    break;
                }
            default:
                {
                    return HandleUnsupportedReq(pSetupPkt);
                }
            }
            NextState = EP0STATE_WAIT_STATUS_IN_DONE;
            break;
        }
    case USB_REQ_SET_ADDRESS:
        {
            if (pSetupPkt->wLength != 0 || pSetupPkt->wIndex != 0 || pSetupPkt->wValue > 127)
            {
                return HandleUnsupportedReq(pSetupPkt);
            }
            dcfg_data_t dcfg = {.d32 = USB->DCFG};
            dcfg.b.devaddr = pSetupPkt->wValue;
            USB->DCFG = dcfg.d32;
            NextState = EP0STATE_WAIT_STATUS_IN_DONE;
            break;
        }
    case USB_REQ_GET_DESCRIPTOR:
        {
            uint8_t DescType = HighByte_u16(pSetupPkt->wValue);
            uint8_t DescIdx = LowByte_u16(pSetupPkt->wValue);
            uint16_t LanguageId = pSetupPkt->wIndex;
            uint16_t BytesGot;
            UsbRes_t Res = GetRegisteredDesc(DescType, DescIdx, LanguageId, gpUsbDb->pEp0Buf, &BytesGot);
            if (Res != USBRES_OK)
            {
                return HandleUnsupportedReq(pSetupPkt);
            }
            uint16_t BytesReturned = Min2(BytesGot, pSetupPkt->wLength);
            Usb_CtrlBulkEpSendDataEx(0, gpUsbDb->pEp0Buf, BytesReturned,
                                     (BytesReturned < pSetupPkt->wLength), NULL);
            NextState = EP0STATE_WAIT_DATA_IN_DONE;
            break;
        }
    case USB_REQ_GET_CONFIGURATION:
        {
            if (pSetupPkt->wLength != 1 || pSetupPkt->wIndex != 0 || pSetupPkt->wValue != 0)
            {
                return HandleUnsupportedReq(pSetupPkt);
            }
            uint8_t *pCfgValue = gpUsbDb->pEp0Buf;
            *pCfgValue = gpUsbDb->CurrCfgValue;
            Usb_CtrlBulkEpSendDataEx(0, pCfgValue, sizeof(*pCfgValue), false, NULL);
            NextState = EP0STATE_WAIT_DATA_IN_DONE;
            break;
        }
    case USB_REQ_SET_CONFIGURATION:
        {
            if (pSetupPkt->wLength != 0 || pSetupPkt->wIndex != 0)
            {
                return HandleUnsupportedReq(pSetupPkt);
            }
            uint8_t CfgValue = LowByte_u16(pSetupPkt->wValue);
            UsbRes_t Res = HandleSetCfg(CfgValue);
            if (Res != USBRES_OK)
            {
                return HandleUnsupportedReq(pSetupPkt);
            }
            NextState = EP0STATE_WAIT_STATUS_IN_DONE;
            break;
        }
    case USB_REQ_SET_DESCRIPTOR:
    default:
        {
            return HandleUnsupportedReq(pSetupPkt);
        }
    }
    ASSERT(NextState != EP0STATE_INVALID);
    return NextState;
}

static Ep0State_t HandleStdIntfReq(const SetupPkt_t *pSetupPkt)
{
    Ep0State_t NextState = EP0STATE_INVALID;

    switch (pSetupPkt->bRequest)
    {
    case USB_REQ_GET_STATUS:
        {
            if (pSetupPkt->wLength != 2 || pSetupPkt->bmRequestType_b.Direction != REQ_DIR_IN)
            {
                return HandleUnsupportedReq(pSetupPkt);
            }
            uint16_t *pIntfStatus = gpUsbDb->pEp0Buf;
            *pIntfStatus = 0;
            Usb_CtrlBulkEpSendDataEx(0, pIntfStatus, sizeof(*pIntfStatus), false, NULL);
            NextState = EP0STATE_WAIT_DATA_IN_DONE;
            break;
        }
    case USB_REQ_GET_INTERFACE:
        {
            if (pSetupPkt->wValue != 0 || pSetupPkt->wLength != 1)
            {
                return HandleUnsupportedReq(pSetupPkt);
            }
            uint8_t IntfNum = LowByte_u16(pSetupPkt->wIndex);
            if (IntfNum >= gpUsbDb->pCs->IntfCnt)
            {
                return HandleUnsupportedReq(pSetupPkt);
            }
            uint8_t *pAltSetting = gpUsbDb->pEp0Buf;
            *pAltSetting = gpUsbDb->aIntfCurrAltSetting[IntfNum];
            Usb_CtrlBulkEpSendDataEx(0, pAltSetting, sizeof(*pAltSetting), false, NULL);
            NextState = EP0STATE_WAIT_DATA_IN_DONE;
            break;
        }
    case USB_REQ_SET_INTERFACE:
        {
            if (pSetupPkt->wLength != 0)
            {
                return HandleUnsupportedReq(pSetupPkt);
            }
            uint8_t IntfNum = LowByte_u16(pSetupPkt->wIndex);
            uint8_t AltSetting = LowByte_u16(pSetupPkt->wValue);
            UsbRes_t Res = HandleSetIntf(IntfNum, AltSetting);
            if (Res != USBRES_OK)
            {
                return HandleUnsupportedReq(pSetupPkt);
            }
            NextState = EP0STATE_WAIT_STATUS_IN_DONE;
            break;
        }
    case USB_REQ_GET_DESCRIPTOR:
        {
            uint8_t IntfNum = LowByte_u16(pSetupPkt->wIndex);
            uint8_t DescType = HighByte_u16(pSetupPkt->wValue);
            uint8_t DescIdx = LowByte_u16(pSetupPkt->wValue);
            uint8_t FncIdx = gpUsbDb->pCs->aFncIdxOfIntf[IntfNum];
            if (gpUsbDb->pCs->apFnc[FncIdx]->pfnGetDescCb == NULL ||
                !gpUsbDb->pCs->apFnc[FncIdx]->pfnGetDescCb(IntfNum, DescType, DescIdx, pSetupPkt->wLength))
            {
                return HandleUnsupportedReq(pSetupPkt);
            }
            // Data xfer should be completed in the above callback.
            NextState = EP0STATE_WAIT_DATA_IN_DONE;
            break;
        }
    case USB_REQ_CLEAR_FEATURE:
    case USB_REQ_SET_FEATURE:
    default:
        {
            return HandleUnsupportedReq(pSetupPkt);
        }
    }
    ASSERT(NextState != EP0STATE_INVALID);
    return NextState;
}

static Ep0State_t HandleStdEpReq(const SetupPkt_t *pSetupPkt)
{
    Ep0State_t NextState = EP0STATE_INVALID;

    switch (pSetupPkt->bRequest)
    {
    case USB_REQ_GET_STATUS:
        {
            if (pSetupPkt->wLength != 2 || pSetupPkt->bmRequestType_b.Direction != REQ_DIR_IN)
            {
                return HandleUnsupportedReq(pSetupPkt);
            }
            EpStatus_t *pEpStatus = gpUsbDb->pEp0Buf;
            uint8_t EpAddr = LowByte_u16(pSetupPkt->wIndex);
            pEpStatus->d16 = 0;
            pEpStatus->b.Halt = IsEpHalt(EpAddr);
            Usb_CtrlBulkEpSendDataEx(0, pEpStatus, sizeof(*pEpStatus), false, NULL);
            NextState = EP0STATE_WAIT_DATA_IN_DONE;
            break;
        }
    case USB_REQ_CLEAR_FEATURE:
        {
            if (pSetupPkt->wLength != 0 || pSetupPkt->wValue != FEATURESELECTOR_ENDPOINT_HALT)
            {
                return HandleUnsupportedReq(pSetupPkt);
            }
            uint8_t EpAddr = pSetupPkt->wIndex & 0xff;
            if (IsInEp(EpAddr))
            {
                UnstallInEp(GetEpIdx(EpAddr));
            }
            else
            {
                UnstallOutEp(GetEpIdx(EpAddr));
            }
            NextState = EP0STATE_WAIT_STATUS_IN_DONE;
            break;
        }
    case USB_REQ_SET_FEATURE:
        {
            if (pSetupPkt->wLength != 0 || pSetupPkt->wValue != FEATURESELECTOR_ENDPOINT_HALT)
            {
                return HandleUnsupportedReq(pSetupPkt);
            }
            uint8_t EpAddr = pSetupPkt->wIndex & 0xff;
            if (IsInEp(EpAddr))
            {
                Usb_StallInEp(GetEpIdx(EpAddr), NULL);
            }
            else
            {
                Usb_StallOutEp(GetEpIdx(EpAddr), NULL);
            }
            NextState = EP0STATE_WAIT_STATUS_IN_DONE;
            break;
        }
    case USB_REQ_SYNCH_FRAME:
    default:
        {
            return HandleUnsupportedReq(pSetupPkt);
        }
    }
    ASSERT(NextState != EP0STATE_INVALID);
    return NextState;
}

static Ep0State_t HandleClassVendorReq(const SetupPkt_t *pSetupPkt)
{
    Ep0State_t NextState = EP0STATE_INVALID;

    uint8_t FncCnt = gpUsbDb->pCs->FncCnt;
    const Fnc_t **ppFnc = gpUsbDb->pCs->apFnc;

    bool IsReqProcessed = false;
    for (uint8_t i = 0; i < FncCnt; ++i)
    {
        if (ppFnc[i]->pfnClassVendorReqCb != NULL &&
            ppFnc[i]->pfnClassVendorReqCb(pSetupPkt))
        {
            IsReqProcessed = true;
            break;
        }
    }
    if (!IsReqProcessed)
    {
        return HandleUnsupportedReq(pSetupPkt);
    }
    if (pSetupPkt->wLength == 0)
    {
        NextState = EP0STATE_WAIT_STATUS_IN_DONE;
    }
    else if (pSetupPkt->bmRequestType_b.Direction == EPDIR_IN)
    {
        NextState = EP0STATE_WAIT_DATA_IN_DONE;
    }
    else
    {
        NextState = EP0STATE_WAIT_DATA_OUT_DONE;
    }
    ASSERT(NextState != EP0STATE_INVALID);
    return NextState;
}

static UsbRes_t HandleSetCfg(uint8_t CfgValue)
{
    switch (CfgValue)
    {
    case 0:
        for (uint8_t EpIdx = 1; EpIdx < IN_EP_CNT; ++EpIdx)
        {
            DeactivateInEp(EpIdx);
        }
        for (uint8_t EpIdx = 1; EpIdx < OUT_EP_CNT; ++EpIdx)
        {
            DeactivateOutEp(EpIdx);
        }
        break;
    case DEFAULT_CONFIGURATION_VALUE:
        for (uint8_t IntfNum = 0; IntfNum < gpUsbDb->pCs->IntfCnt; ++IntfNum)
        {
            UsbRes_t Res = SetIntfToGetEpDesc(IntfNum, 0);
            ASSERT(Res == USBRES_OK);
            EpDesc_t EpDesc;
            while (GetEpDescFromIntf(&EpDesc) == USBRES_OK)
            {
                if (EpDesc.bEndpointAddress_b.Direction == EPDESC_DIR_IN)
                {
                    ActivateInEp(EpDesc.bEndpointAddress_b.EpIdx,
                                 (EpType_t)EpDesc.bmAttributes_b.XferType, EpDesc.wMaxPacketSize_b.Mps);
                }
                else
                {
                    ActivateOutEp(EpDesc.bEndpointAddress_b.EpIdx,
                                  (EpType_t)EpDesc.bmAttributes_b.XferType, EpDesc.wMaxPacketSize_b.Mps);
                }
            }
            gpUsbDb->aIntfCurrAltSetting[IntfNum] = 0;
        }
        break;
    default:
        return USBRES_CFG_NOT_FOUND;
    }

    gpUsbDb->CurrCfgValue = CfgValue;

    uint8_t FncCnt = gpUsbDb->pCs->FncCnt;
    const Fnc_t **ppFnc = gpUsbDb->pCs->apFnc;
    for (uint8_t i = 0; i < FncCnt; ++i)
    {
        if (ppFnc[i]->pfnSetCfgDoneCb != NULL)
        {
            ppFnc[i]->pfnSetCfgDoneCb(CfgValue);
        }
    }

    return USBRES_OK;
}

static UsbRes_t HandleSetIntf(uint8_t IntfNum, uint8_t AltSetting)
{
    if (IntfNum >= gpUsbDb->pCs->IntfCnt)
    {
        return USBRES_INTF_NOT_FOUND;
    }
    UsbRes_t Res = SetIntfToGetEpDesc(IntfNum, AltSetting);
    if (Res != USBRES_OK)
    {
        return USBRES_INTF_NOT_FOUND;
    }

    Res = SetIntfToGetEpDesc(IntfNum, gpUsbDb->aIntfCurrAltSetting[IntfNum]);
    ASSERT(Res == USBRES_OK);
    EpDesc_t EpDesc;
    while (GetEpDescFromIntf(&EpDesc) == USBRES_OK)
    {
        if (EpDesc.bEndpointAddress_b.Direction == EPDESC_DIR_IN)
        {
            DeactivateInEp(EpDesc.bEndpointAddress_b.EpIdx);
        }
        else
        {
            DeactivateOutEp(EpDesc.bEndpointAddress_b.EpIdx);
        }
    }

    Res = SetIntfToGetEpDesc(IntfNum, AltSetting);
    ASSERT(Res == USBRES_OK);
    while (GetEpDescFromIntf(&EpDesc) == USBRES_OK)
    {
        if (EpDesc.bEndpointAddress_b.Direction == EPDESC_DIR_IN)
        {
            ActivateInEp(EpDesc.bEndpointAddress_b.EpIdx,
                         (EpType_t)EpDesc.bmAttributes_b.XferType, EpDesc.wMaxPacketSize_b.Mps);
        }
        else
        {
            ActivateOutEp(EpDesc.bEndpointAddress_b.EpIdx,
                          (EpType_t)EpDesc.bmAttributes_b.XferType, EpDesc.wMaxPacketSize_b.Mps);
        }
    }

    gpUsbDb->aIntfCurrAltSetting[IntfNum] = AltSetting;

    const Fnc_t **ppFnc = gpUsbDb->pCs->apFnc;
    uint8_t FncIdx = gpUsbDb->pCs->aFncIdxOfIntf[IntfNum];
    if (ppFnc[FncIdx]->pfnSetIntfDoneCb != NULL)
    {
        ppFnc[FncIdx]->pfnSetIntfDoneCb(IntfNum, AltSetting);
    }

    return USBRES_OK;
}

static void EnterTestMode(uint8_t TestSelector)
{
    ASSERT(1 <= TestSelector && TestSelector <= 5);
    gpUsbDb->TestModeSelector = TestSelector;
}

static uint32_t GetEp0MaxPossibleXferBytes(void)
{
    uint32_t MaxPossibleBytes = Max2(GetDescSetTotolBytes(USBSPD_HS),
                                     GetDescSetTotolBytes(USBSPD_FS)) + USB_DT_CONFIG_SIZE;
    if (MaxPossibleBytes < USB_DT_DEVICE_SIZE)
    {
        MaxPossibleBytes = USB_DT_DEVICE_SIZE;
    }
    for (uint8_t i = 0; i < MAX_SUPPORTED_STR_CNT; ++i)
    {
        uint32_t StrDesBytes;
        if (gpUsbDb->a[USBSPD_HS].apStr[i] != NULL &&
            MaxPossibleBytes < (StrDesBytes = sizeof(wchar_t) * wcslen(gpUsbDb->a[USBSPD_HS].apStr[i]) +
                                              STR_DESC_HEADER_BYTES))
        {
            MaxPossibleBytes = StrDesBytes;
        }
        if (gpUsbDb->a[USBSPD_FS].apStr[i] != NULL &&
            MaxPossibleBytes < (StrDesBytes = sizeof(wchar_t) * wcslen(gpUsbDb->a[USBSPD_FS].apStr[i]) +
                                              STR_DESC_HEADER_BYTES))
        {
            MaxPossibleBytes = StrDesBytes;
        }
    }
    USB_PRINT_INFO1("Ep0MaxPossibleBufBytes: %d", MaxPossibleBytes);
    return MaxPossibleBytes;
}

static UsbRes_t MallocBuf(void)
{
    gpUsbDb->pSetupPktBuf = os_mem_alloc(OS_MEM_TYPE_SHARING, SETUP_PKT_BTYES);
    ASSERT(gpUsbDb->pSetupPktBuf != NULL);
    // All EP0 xfer handled by driver uses a common buffer, since EP0 xfer never overlapping.
    gpUsbDb->pEp0Buf = os_mem_alloc(OS_MEM_TYPE_SHARING, GetEp0MaxPossibleXferBytes());
    ASSERT(gpUsbDb->pEp0Buf != NULL);

    if (gpUsbDb->pSetupPktBuf == NULL || gpUsbDb->pEp0Buf == NULL)
    {
        return USBRES_MALLOC_FAILED;
    }

    return USBRES_OK;
}

static void FreeBuf(void)
{
    os_mem_free(gpUsbDb->pEp0Buf);
    gpUsbDb->pEp0Buf = NULL;

    os_mem_free(gpUsbDb->pSetupPktBuf);
    gpUsbDb->pSetupPktBuf = NULL;
}

static void HandleRemoteWakeupRequest(void)
{
    dsts_data_t dsts = {.d32 = USB->DSTS};
    if (!dsts.b.suspsts || !gpUsbDb->IsRemoteWakeupAllowedByHost)
    {
        USB_PRINT_INFO0("Remote wakeup while is not in suspend state, or while is not allowed by host.");
        return;
    }

    dctl_data_t dctl = {.d32 = USB->DCTL};
    dctl.b.rmtwkupsig = 1;
    USB->DCTL = dctl.d32;

    platform_delay_ms(2);

    dctl.d32 = USB->DCTL;
    dctl.b.rmtwkupsig = 0;
    USB->DCTL = dctl.d32;

    USB_PRINT_INFO0("Remote wakeup from suspend.");
}

static void HandleStopUsbRequest(void)
{
    SoftDisconnect();

    if (gpUsbDb->pCs == NULL)
    {
        return;
    }

    uint8_t FncCnt = gpUsbDb->pCs->FncCnt;
    const Fnc_t **ppFnc = gpUsbDb->pCs->apFnc;
    for (uint8_t i = 0; i < FncCnt; ++i)
    {
        if (ppFnc[i]->pfnDisconnectCb != NULL)
        {
            ppFnc[i]->pfnDisconnectCb();
        }
    }
    gpUsbDb->pCs = NULL;
}

static void UsbTask(void *pArg)
{
    int iRes = usb_rtk_enable_power_seq(0);
    if (iRes != 0)
    {
        USB_PRINT_INFO0("enable_usb_power_seq failed!!!");
        goto Exit1;
    }
    // defined in "usb_rtk_power_seq.c"
    extern void update_usb_phy_parameters(void);
    update_usb_phy_parameters();
    UsbRes_t uRes = MallocBuf();
    if (uRes != USBRES_OK)
    {
        goto Exit2;
    }
    EnableIntr();
    InitController();
    InitDeviceMode();

    for (;;)
    {
        UsbTaskMsg_t Msg;
        bool bRes = os_msg_recv(gpUsbDb->hMsgQueue, &Msg, 0xFFFFFFFF);
        ASSERT(bRes);

        switch (Msg.Type)
        {
        case USB_INTR:
            {
                HandleIntr();
                break;
            }
        case STOP_USB:
            {
                HandleStopUsbRequest();
                goto Exit;
            }
        case REMOTE_WAKEUP:
            {
                HandleRemoteWakeupRequest();
                break;
            }
        case TIMER_EXPIRE:
            {
                UsbTmrCb_t pfnTimeoutCb = (UsbTmrCb_t)Msg.pExtraInfo;
                if (pfnTimeoutCb != NULL)
                {
                    pfnTimeoutCb();
                }
                break;
            }
        default:
            {
                ASSERT(0);
                break;
            }
        }
    }

Exit:
    DisableIntr();
    FreeBuf();
Exit2:
    usb_rtk_disable_power_seq();
Exit1:
    os_sem_give(gpUsbDb->hSemWaitStop);
    for (;;)
    {
        // Wait for task to be deleted.
        os_delay(10000000);
    }
}

static void OsTmrCb(void *hOsTmr)
{
    uint32_t TimeoutCbAddr;
    os_timer_id_get(&hOsTmr, &TimeoutCbAddr);

    UsbTaskMsg_t Msg =
    {
        .Type = TIMER_EXPIRE,
        .pExtraInfo = (void *)TimeoutCbAddr,
    };

    bool IsSuccess = os_msg_send(gpUsbDb->hMsgQueue, &Msg, 0);
    ASSERT(IsSuccess);
}



//////////////////////// Descriptor Operation /////////////////////////////
static UsbRes_t GetRegisteredDesc(uint8_t DescType, uint8_t DescIdx, uint16_t LanguageId,
                                  void *pOutBuf, uint16_t *pOutBytes)
{
    ASSERT(LanguageId == 0 || LanguageId == LANGUAGE_ID_ENGLISH_US);

    switch (DescType)
    case USB_DT_DEVICE:
    {
        GenerateDevDesc(pOutBuf);
        *pOutBytes = ((DevDesc_t *)pOutBuf)->bLength;
        break;
    case USB_DT_CONFIG:
        GenerateCfgAndSubDesc(pOutBuf, pOutBytes);
        break;
    case USB_DT_DEVICE_QUALIFIER:
        GenerateDevQualDesc(pOutBuf);
        *pOutBytes = ((DevQualDesc_t *)pOutBuf)->bLength;
        break;
    case USB_DT_OTHER_SPEED_CONFIG:
        GenerateOtherSpeedDesc(pOutBuf);
        *pOutBytes = ((OtherSpeedDesc_t *)pOutBuf)->bLength;
        break;
    case USB_DT_STRING:
        if (GenerateStrDesc(DescIdx, pOutBuf) != USBRES_OK)
        {
            return USBRES_DESC_NOT_FOUND;
        }
        *pOutBytes = ((StrDesc_t *)pOutBuf)->bLength;
        break;
    default:
        return USBRES_DESC_NOT_FOUND;
    }
    return USBRES_OK;
}

static void GenerateDevDesc(DevDesc_t *pOutBuf)
{
    ASSERT(pOutBuf != NULL && IS_ADDR_ALIGNED(pOutBuf));
    const UsbInitParm_t *pInitParm = gpUsbDb->pInitParm;
    ASSERT(pInitParm != NULL);

    pOutBuf->bLength = USB_DT_DEVICE_SIZE;
    pOutBuf->bDescriptorType = USB_DT_DEVICE;
    pOutBuf->bcdUSB = 0x0200;
    pOutBuf->bDeviceClass = 0;
    pOutBuf->bDeviceSubClass = 0;
    pOutBuf->bDeviceProtocol = 0;
    // Only HS or FS is used. Notice that MPS is set in HandleEnumDoneIntr(). Keep consistent.
    ASSERT(GetEnumedSpeed() == USBSPD_HS || GetEnumedSpeed() == USBSPD_FS);
    pOutBuf->bMaxPacketSize0 = 64; // Use 64 in both HS and FS.
    pOutBuf->idVendor = pInitParm->idVendor;
    pOutBuf->idProduct = pInitParm->idProduct;
    pOutBuf->bcdDevice = pInitParm->bcdDevice;
    pOutBuf->iManufacturer = STR_DESC_IDX_MANUFACTURE;
    pOutBuf->iProduct = STR_DESC_IDX_PRODUCT;
    pOutBuf->iSerialNumber = STR_DESC_IDX_SERIAL_NUMBER;
    pOutBuf->bNumConfigurations = 1;
}

static void GenerateDevQualDesc(DevQualDesc_t *pOutBuf)
{
    ASSERT(pOutBuf != NULL && IS_ADDR_ALIGNED(pOutBuf));
    ASSERT(gpUsbDb->pInitParm != NULL);

    pOutBuf->bLength = USB_DT_DEVICE_QUALIFIER_SIZE;
    pOutBuf->bDescriptorType = USB_DT_DEVICE_QUALIFIER;
    pOutBuf->bcdUSB = 0x0200;
    pOutBuf->bDeviceClass = 0;
    pOutBuf->bDeviceSubClass = 0;
    pOutBuf->bDeviceProtocol = 0;
    ASSERT(GetEnumedSpeed() == USBSPD_HS || GetEnumedSpeed() == USBSPD_FS);
    pOutBuf->bMaxPacketSize0 = 64;
    pOutBuf->bNumConfigurations = 1;
    pOutBuf->bRESERVED = 0;
}

static void GenerateCfgDesc(CfgDesc_t *pOutBuf)
{
    ASSERT(pOutBuf != NULL && IS_ADDR_ALIGNED(pOutBuf));
    const UsbInitParm_t *pInitParm = gpUsbDb->pInitParm;
    ASSERT(pInitParm != NULL);

    UsbSpd_t Speed = GetEnumedSpeed();

    pOutBuf->bLength = USB_DT_CONFIG_SIZE;
    pOutBuf->bDescriptorType = USB_DT_CONFIG;
    pOutBuf->wTotalLength = USB_DT_CONFIG_SIZE + GetDescSetTotolBytes(Speed);
    pOutBuf->bNumInterfaces = gpUsbDb->pCs->IntfCnt;
    pOutBuf->bConfigurationValue = DEFAULT_CONFIGURATION_VALUE;
    pOutBuf->iConfiguration = (Speed == USBSPD_HS) ? STR_DESC_IDX_CONFIGURATION_HS :
                              STR_DESC_IDX_CONFIGURATION_FS;
    pOutBuf->bmAttributes_b.ReservedTo0 = 0;
    pOutBuf->bmAttributes_b.RemoteWakeup = pInitParm->IsRemoteWakeupSupported;
    pOutBuf->bmAttributes_b.SelfPowered = pInitParm->IsSelfPowered;
    pOutBuf->bmAttributes_b.ReservedTo1 = 1;
    pOutBuf->bMaxPower = pInitParm->bMaxPower;
}

static void GenerateOtherSpeedDesc(OtherSpeedDesc_t *pOutBuf)
{
    ASSERT(pOutBuf != NULL && IS_ADDR_ALIGNED(pOutBuf));
    const UsbInitParm_t *pInitParm = gpUsbDb->pInitParm;
    ASSERT(pInitParm != NULL);

    bool IsFsNow = (GetEnumedSpeed() == USBSPD_FS);

    pOutBuf->bLength = USB_DT_OHER_SPEED_SIZE;
    pOutBuf->bDescriptorType = USB_DT_OTHER_SPEED_CONFIG;
    pOutBuf->wTotalLength = USB_DT_CONFIG_SIZE +
                            (IsFsNow ? GetDescSetTotolBytes(USBSPD_HS) : GetDescSetTotolBytes(USBSPD_FS));
    pOutBuf->bNumInterfaces = IsFsNow ? gpUsbDb->a[USBSPD_HS].IntfCnt : gpUsbDb->a[USBSPD_FS].IntfCnt;
    pOutBuf->bConfigurationValue = DEFAULT_CONFIGURATION_VALUE;
    pOutBuf->iConfiguration = IsFsNow ? STR_DESC_IDX_CONFIGURATION_HS : STR_DESC_IDX_CONFIGURATION_FS;
    pOutBuf->bmAttributes_b.ReservedTo0 = 0;
    pOutBuf->bmAttributes_b.RemoteWakeup = pInitParm->IsRemoteWakeupSupported;
    pOutBuf->bmAttributes_b.SelfPowered = pInitParm->IsSelfPowered;
    pOutBuf->bmAttributes_b.ReservedTo1 = 1;
    pOutBuf->bMaxPower = pInitParm->bMaxPower;
}

static void GenerateCfgAndSubDesc(void *pOutBuf, uint16_t *pOutBytes)
{
    uint8_t *pWr = pOutBuf;
    GenerateCfgDesc((CfgDesc_t *)pWr);

    uint16_t wTotalLength = ((CfgDesc_t *)pWr)->wTotalLength;
    pWr += ((CfgDesc_t *)pWr)->bLength;

    uint8_t FncCnt = gpUsbDb->pCs->FncCnt;
    const Fnc_t **ppFnc = gpUsbDb->pCs->apFnc;
    for (uint8_t i = 0; i < FncCnt; ++i)
    {
        memcpy(pWr, ppFnc[i]->pDescSet, ppFnc[i]->DescSetBytes);
        pWr += ppFnc[i]->DescSetBytes;
    }

    *pOutBytes = pWr - (uint8_t *)pOutBuf;
    ASSERT(*pOutBytes == wTotalLength);
}

static UsbRes_t GenerateStrDesc(uint8_t Idx, void *pOutBuf)
{
    if (Idx >= MAX_SUPPORTED_STR_CNT || gpUsbDb->pCs->apStr[Idx] == NULL)
    {
        return USBRES_STR_NOT_FOUND;
    }

    StrDesc_t *pStrDesc = pOutBuf;
    uint8_t StrBytes = sizeof(wchar_t) * wcslen(gpUsbDb->pCs->apStr[Idx]);
    pStrDesc->bLength = StrBytes + 2;
    pStrDesc->bDescriptorType = USB_DT_STRING;
    memcpy(pStrDesc->wData, gpUsbDb->pCs->apStr[Idx], StrBytes);

    return USBRES_OK;
}

static uint16_t GetDescSetTotolBytes(UsbSpd_t Speed)
{
    uint16_t TotalBytes = 0;
    for (uint8_t FncIdx = 0; FncIdx < gpUsbDb->a[Speed].FncCnt; ++FncIdx)
    {
        TotalBytes += gpUsbDb->a[Speed].apFnc[FncIdx]->DescSetBytes;
    }
    return TotalBytes;
}

static const uint8_t *gpCurPos, *gpEndPos;

static UsbRes_t SetIntfToGetEpDesc(uint8_t IntfNum, uint8_t AltSetting)
{
    ASSERT(IntfNum < gpUsbDb->pCs->IntfCnt);

    uint8_t FncIdx = gpUsbDb->pCs->aFncIdxOfIntf[IntfNum];

    const uint8_t *puDescSet = gpUsbDb->pCs->apFnc[FncIdx]->pDescSet;
    uint16_t DescSetBytes = gpUsbDb->pCs->apFnc[FncIdx]->DescSetBytes;

    gpEndPos = puDescSet + DescSetBytes;
    for (gpCurPos = puDescSet; gpCurPos < gpEndPos; gpCurPos += gpCurPos[DESC_LENGTH_OFS])
    {
        if (gpCurPos[DESC_TYPE_OFS] == USB_DT_INTERFACE && gpCurPos[INTF_NUM_OFS] == IntfNum &&
            gpCurPos[ALT_SETTING_OFS] == AltSetting)
        {
            gpCurPos += gpCurPos[DESC_LENGTH_OFS];
            return USBRES_OK;
        }
    }
    return USBRES_INTF_NOT_FOUND;
}

static UsbRes_t GetEpDescFromIntf(EpDesc_t *pOutBuf)
{
    for (; gpCurPos < gpEndPos; gpCurPos += gpCurPos[DESC_LENGTH_OFS])
    {
        if (gpCurPos[DESC_TYPE_OFS] == USB_DT_ENDPOINT)
        {
            memcpy(pOutBuf, gpCurPos, sizeof(*pOutBuf));
            gpCurPos += gpCurPos[DESC_LENGTH_OFS];
            return USBRES_OK;
        }
        else if (gpCurPos[DESC_TYPE_OFS] == USB_DT_INTERFACE)
        {
            return USBRES_DESC_NOT_FOUND;
        }
    }
    return USBRES_DESC_NOT_FOUND;
}

