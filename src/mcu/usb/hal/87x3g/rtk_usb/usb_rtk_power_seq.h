
#ifndef __USB_RTK_POWER_SEQ_H
#define __USB_RTK_POWER_SEQ_H
#include <stdbool.h>
//#include "usb_config.h"
//#include "usb_platform.h"
typedef enum
{
    PHY_MODE_DEVICE,
    PHY_MODE_HOST,
} PHY_MODE;
extern void (*update_usb_phy_parameters)(void);
extern void (*usb_rtk_disable_power_seq)(void);
extern int (*usb_rtk_enable_power_seq)(uint8_t mode);
extern void (*usb_rtk_suspend_sequence)(void);
extern int32_t (*usb_rtk_resume_sequence)(void);
int usb_rtk_wakeup_status_clear(void);
int usb_rtk_wakeup_status_get(void);
#endif
