#ifndef USB_APP_API_H
#define USB_APP_API_H

#include <stdint.h>
#include <stdbool.h>
#include <wchar.h>


typedef enum
{
    USBRES_OK = 0,

    USBRES_MALLOC_FAILED,
    USBRES_INVALID_PARM,
    USBRES_OPERATION_ALREADY_DONE,
    USBRES_PREVIOUS_OPERATION_ONGOING,

    USBRES_POWER_ON_FAIL,
    USBRES_CREATE_TASK_FAIL,
    USBRES_CREATE_MSG_QUEUE_FAIL,

    USBRES_DESC_NOT_FOUND,
    USBRES_STR_NOT_FOUND,

    USBRES_INTF_NOT_FOUND,
    USBRES_CFG_NOT_FOUND,

    USBRES_NO_ENOUGH_EP,

    USBRES_MSG_SEND_FAIL,
} UsbRes_t;

typedef enum
{
    USBSPD_HS = 0,
    USBSPD_FS,
    USBSPD_CNT,

    // The IP does not support low speed mode.
    USBSPD_LS = 0xe,
    USBSPD_INVALID = 0xf
} UsbSpd_t;



////// The following APIs are defined in usb_driver.c. //////
typedef struct
{
    uint16_t TaskStackBytes;
    uint16_t TaskPriority;

    // The following items are defined in device descriptor.
    uint16_t idVendor;
    uint16_t idProduct;
    uint16_t bcdDevice;
    const wchar_t *pManufacturerStr;
    const wchar_t *pProductStr;
    const wchar_t *pSerialNumberStr;

    // The following items are defined in configuration descriptor.
    bool IsSelfPowered;
    bool IsRemoteWakeupSupported;
    uint8_t bMaxPower; // In 2 mA unit.
    const wchar_t *pConfigurationStr_Hs; // Hs = High speed.
    const wchar_t *pConfigurationStr_Fs;

    void (*pfnSuspendCb)(void);
    void (*pfnResumeCb)(void);
} UsbInitParm_t;

// pParm is shallow copied. It must keep valid during the whole usb session.
UsbRes_t Usb_Init(const UsbInitParm_t *pParm);
UsbRes_t Usb_DeInit(void);

UsbRes_t Usb_Start(void);
UsbRes_t Usb_Stop(void);

UsbRes_t Usb_RemoteWakeup(void);



////// The following APIs are defined in usb_msc_disk.c. //////
typedef struct
{
    bool IsReadOnly;

    // 1 block = 512 bytes.
    void (*pfnWriteDiskCb)(uint32_t StartBlock, uint32_t BlockCnt, void *pBuf);
    void (*pfnReadDiskCb)(uint32_t StartBlock, uint32_t BlockCnt, void *pBuf);
    uint32_t (*pfnGetDiskBlockCntCb)(void);
} DiskInitParm_t;

// pParm is shallow copied. It must keep valid during the whole usb session.
void UsbMscDisk_Init(const DiskInitParm_t *pParm);



////// The following APIs are defined in usb_hid_mouse.c. //////
typedef struct
{
    uint8_t Btn1: 1;
    uint8_t Btn2: 1;
    uint8_t Btn3: 1;
    uint8_t Reserved: 5;

    int16_t X; // -32767 ~ 32767. -32768 is illegal.
    int16_t Y; // -32767 ~ 32767
    int8_t Wheel; // -127 ~ 127
} __attribute__((packed)) MouseReport_t;

#define MOUSE_REPORT_BYTES  sizeof(MouseReport_t)

typedef struct
{
    uint8_t Btn1: 1;
    uint8_t Btn2: 1;
    uint8_t Btn3: 1;
    uint8_t Reserved: 5;

    int8_t X; // -127 ~ 127. -128 is illegal.
    int8_t Y; // -127 ~ 127
} __attribute__((packed)) MouseReportAtBoot_t;

#define MOUSE_REPORT_BYTES_AT_BOOT  sizeof(MouseReportAtBoot_t)

typedef struct
{
    // Most speed-related parm is indexed by enum UsbSpeed_t.
    // Poll interval. Hs: 125us * 2^(Interval -1); Fs: 1ms * 2^(Interval -1)
    uint8_t aInterval[USBSPD_CNT];

    void (*pfnGetReportCb)(MouseReport_t *pReport);
    void (*pfnGetReportAtBootCb)(MouseReportAtBoot_t *pReport);
} MouseInitParm_t;

// pParm is shallow copied. It must keep valid during the whole usb session.
void UsbHidMouse_Init(const MouseInitParm_t *pParm);



////// The following APIs are defined in usb_uac_speaker.c. //////
typedef struct
{
    int16_t MinVolume;
    int16_t MaxVolume;
    int16_t VolumeResolution;

    int16_t (*pfnGetVolumeCb)(void);
    void (*pfnSetVolumeCb)(int16_t Volume);
    bool (*pfnGetMuteCb)(void);
    void (*pfnSetMuteCb)(bool IsMute);
    uint32_t (*pfnGetSampleFreqCb)(void);
    void (*pfnSetSampleFreqCb)(uint32_t SampleFreq);

    void (*pfnAudioDataReceivedCb)(const void *pAudioData, uint32_t DataBytes);
} SpkInitParm_t;

// pParm is shallow copied. It must keep valid during the whole usb session.
void UsbUacSpk_Init(const SpkInitParm_t *pParm);



#endif // USB_APP_API_H









