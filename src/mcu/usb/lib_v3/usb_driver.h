#ifndef USB_DRIVER_H
#define USB_DRIVER_H

#include <stdint.h>
#include <stdbool.h>
#include <wchar.h>
#include "usb_app_api.h"
#include "rtl876x.h"
#include "usb_chapter9.h"
#include "..\..\..\board\evb\watch\mem_config.h"




typedef enum
{
    EPTYPE_CTRL = 0,
    EPTYPE_ISO = 1,
    EPTYPE_BULK = 2,
    EPTYPE_INTR = 3,
} EpType_t;

typedef enum
{
    EPDIR_OUT = 0,
    EPDIR_IN = 1,
} EpDir_t;

typedef struct
{
    // Descriptor set is returned during get configuration descriptor request,
    // and typically includes interface descriptor, ep descriptor, and other class-specific descriptor.
    // It is shallow copied. Keep it valid during the whole usb session.
    const void *pDescSet;
    uint16_t DescSetBytes;

    // Fisrt cb when usb is connected, which means reset is done and bus speed is determined.
    void (*pfnEnumDoneCb)(void);
    void (*pfnDisconnectCb)(void);
    void (*pfnSetCfgDoneCb)(uint8_t CfgValue);
    void (*pfnSetIntfDoneCb)(uint8_t IntfNum, uint8_t AltSetting);
    bool (*pfnGetDescCb)(uint8_t IntfNum, uint8_t DescType, uint8_t DescIdx, uint16_t BytesToReturn);
    bool (*pfnClassVendorReqCb)(const SetupPkt_t *pSetupPkt);
    // SofNum is Microframe number in HS and Frame number in FS.
    // Microframe number is (11 + 3) bits. Frame number is 11 bits;
    void (*pfnSofCb)(uint16_t SofNum);
    void (*pfnSuspendCb)(void);
    void (*pfnResumeCb)(void);
} Fnc_t;

typedef enum
{
    USBCBRES_OK = 0,
    USBCBRES_XFER_ABORT,
    USBCBRES_ISO_PKT_DROPPED,
} UsbCbRes_t;

typedef void (*RcvCmplCb_t)(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesRcved);
typedef void (*SendCmplCb_t)(UsbCbRes_t Res, uint8_t EpIdx, void *pBuf, uint32_t BytesSent);

typedef void (*EpHaltClearCb_t)(uint8_t EpAddr);

typedef void *UsbTmrHdl_t;
typedef void (*UsbTmrCb_t)(void);


// The following APIs are only used by class code (for example, usb_hid_mouse.c), not by APP code.
UsbRes_t Usb_AllocInEp(UsbSpd_t Speed, EpType_t EpType, uint16_t Mps, uint8_t *pEpIdx);
UsbRes_t Usb_AllocOutEp(UsbSpd_t Speed, uint8_t *pEpIdx);
UsbRes_t Usb_AllocIsoDataInEpWithFeedbackEp(UsbSpd_t Speed, uint16_t DataEpMps, uint8_t *pDataEpIdx,
                                            uint8_t *pFeedbackEpIdx);
UsbRes_t Usb_AllocIsoDataOutEpWithFeedbackEp(UsbSpd_t Speed, uint8_t *pDataEpIdx,
                                             uint8_t *pFeedbackEpIdx);

uint8_t Usb_GetNextUnusedIntfNum(UsbSpd_t Speed);
uint8_t Usb_GetNextUnsedStrDescIdx(UsbSpd_t Speed);

void Usb_AddFnc(UsbSpd_t Speed, const Fnc_t *pFnc);
void Usb_AddStr(UsbSpd_t Speed, uint8_t Idx, const wchar_t *pStr);


void Usb_CtrlBulkEpRcvDataEx(uint8_t EpIdx, void *pBuf, uint32_t BytesToRcv,
                             RcvCmplCb_t pfnRcvCmplCb);
void Usb_CtrlBulkEpSendDataEx(uint8_t EpIdx, void *pBuf, uint32_t BytesToSend, bool ForceEndWithSp,
                              SendCmplCb_t pfnSendCmplCb);
void Usb_IsoIntrEpRcvDataEx(uint8_t EpIdx, void *pBuf, uint32_t BytesToRcv,
                            RcvCmplCb_t pfnRcvCmplCb);
void Usb_IsoIntrEpSendDataEx(uint8_t EpIdx, void *pBuf, uint32_t BytesToSend,
                             SendCmplCb_t pfnSendCmplCb);

UsbRes_t Usb_StallOutEp(uint8_t EpIdx, EpHaltClearCb_t pfnEpHaltClearCb);
UsbRes_t Usb_StallInEp(uint8_t EpIdx, EpHaltClearCb_t pfnEpHaltClearCb);


UsbTmrHdl_t UsbTmr_Create(uint32_t Interval_ms, bool Reload, UsbTmrCb_t pfnTimeoutCb);
void UsbTmr_Delete(UsbTmrHdl_t hTmr);
void UsbTmr_Restart(UsbTmrHdl_t hTmr, uint32_t Interval_ms);
void UsbTmr_Start(UsbTmrHdl_t hTmr);
void UsbTmr_Stop(UsbTmrHdl_t hTmr);






#endif // USB_DRIVER_H
