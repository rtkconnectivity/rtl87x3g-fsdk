#ifndef _USB_CONFIG_H_
#define _USB_CONFIG_H_

#ifndef OTG_IP_EN
#define OTG_IP_EN /* ON/OFF USB CODE*/
#endif

/* ==== OTG compile option ====  */
#define DWC_DEVICE_ONLY             /* for dwc otg usb*/
#define DWC_EN_ISOC
//#define DWC_HOST_ONLY             /* for dwc otg usb*/
//#define PARTIAL_POWER_DOWN        /* OTG flag */

//#define USE_PERIODIC_EP
//#define DWC_UTE_PER_IO
//--------------
//#define OTGDEBUG
//#undef OTGDEBUG
//#define VERBOSE
//------------
/* ====  OTG compile option : END ==== */

/* ====  MODIFY OTG CODE for BBPRO  ==== */
#define TASK_HANDLE_USB_INTERRUPT // for bbpro
#define REMOVE_BBPRO_OTG_REDUNDANCY // bbpro unused code
#define BBPRO_TEMP_DEFINE // check before tpo
#define DWC_USING_OS_SYNC
//#define DEBUG_EP0
//#define TEST_ISO_FORCE_DISABLE_INCOMPLETE_MASK
/* ====  MODIFY OTG CODE for BBPRO : END ==== */

/* ====  ability ==== */
#define USB_BC12
#define USB_AUDIO_CLASS
#define _SUPPORT_USB_WAKE_AON_
//#define USB_VENDOR_CLASS
//#define USB_MASS_STORAGE_CLASS
/* ====  ability : END==== */

//#define PLATFORM_FREERTOS

#define DWC_USE_SPINLOCK
#define TASK_SCHEDULER_DISABLED 0

/* ====  BBPRO REMOVE LATER  ==== */
#define DWC_DEBUGPL(lvl, x...) do{}while(0)
#define DWC_DEBUGP(x...)
#define CHK_DEBUG_LEVEL(level) (0)

/* project dependent */
#define _BBLITE_FIX_OTG_BUG_STOP_PCLK_

#define _BBLITE_SUPPORT_USBWITHLPS_

#define UNREFERENCE_CODE
#define supcnt_rollback3
//#define BBP2_SUSPEND_POW_SEQ

#define _IGNORE_FRM_NUM_
#define _ENABLE_BB3_DDMA_ISO_

/* fix BNA bug */
#define _FIX_USB_OTG_BNA_
/* fix hs bulk ep size bug */
#define _FIX_BULK_EP_SIZE_

/* receive abnormal usb reset from host will cause req left in queue */
#define _FIX_ABNORMAL_USB_RESET_FROM_HOST_MERGE_BB2_
/* should not send when suspend */
#define _FIX_SUSPEND_BUG_MERGE_BB2_

/** do not write test mode reg directly
* user should do it latter, by new task
*/
#define _FIX_USB20_TESTMODE_CMD_

/* USB ISO USE DDMA */
#define _USB_ISO_USE_N_INTERVAL_

/* enable iso transfer complete to a new IRQ, not from OTG IRQ*/
#define _ENABLE_EXTRA_ISOC_INTR_

/**
* BC12 do not support non stanard
*/
#define _USB_BC12_STANDARD_ONLY_

// usb init access the ip reg, but this time, ip is not power on
#define _MERGE_FROM_BBLITE_D_CUT_
#define _BBLITE_DCUT_ENABLE_ISO_IRQ_
#define _SUPPORT_SUSPEND_N_WAKE_INTERRUPT_

// note: bblite d-cut change to 25
#define OTG_IP_DELAY (100)
#define OTG_IP_DELAY_2 (10)

#define _REMOVE_SIE_

#define DMA_ENABLE                  1
#define DMA_DESC_ENABLE             1

/* auto gen iso in data */
//#define _USB_SELF_TEST_ISO_

#endif //_USB_CONFIG_H_

