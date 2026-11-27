//#ifdef OTG_IP_EN
#include <stdint.h>
#if 1

// debug trace level
#define OTG_DBG_OUT_INT             (1U << 0)
#define OTG_DBG_IN_INT              (1U << 1)
#define OTG_DBG_OUT_STS             (1U << 2)    //do_setup_out_status_phase
#define OTG_DBG_EO0                 (1U << 3)    //
#define OTG_DBG_CIL_CORE_INIT       (1U << 4)    //
#define OTG_DBG_LINUX_INIT          (1U << 5)    //
#define OTG_DBG_PCD                 (1U << 6)    //
#define DBG_USB_AUDOCONFIG          (1U << 7)    //
#define DBG_USB_STAND_CMD           (1U << 8)    //
#define DBG_USB_EP_QUEUE            (1U << 8)    //
#define OTG_DBG_CIL                 (1U << 9)    //
#define DBG_USB_VENDOR              (1U << 10)
#define DBG_USB_COMPOSITE           (1U << 10)
#define OTG_DBG_PCD_INTR            (1U << 11)   //
#define DBG_USB_VENDOR_BULK         (1U << 12)
#define OTG_DBG_IMCOMP_ISOOUT_INT   (1U << 13)   //dwc_otg_pcd_handle_incomplete_isoc_out_intr
#define OTG_DBG_IMCOMP_ISOIN_INT    (1U << 14)   //dwc_otg_pcd_handle_incomplete_isoc_out_intr
#define OTG_DBG_ISO                 (1U << 15)   //dwc_otg_pcd_handle_incomplete_isoc_out_intr

#endif
/* BIT0 ~BIT 15 */

//#endif
