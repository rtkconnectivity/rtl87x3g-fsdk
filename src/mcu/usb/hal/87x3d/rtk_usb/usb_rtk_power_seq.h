
#ifndef __USB_RTK_POWER_SEQ_H
#define __USB_RTK_POWER_SEQ_H

#include "usb_config.h"
#include "usb_platform.h"

void update_usb_phy_parameters(void);
void usb_rtk_disable_power_seq(void);
int usb_rtk_enable_power_seq(unsigned char speed);
void usb_rtk_suspend_sequence(void);
int32_t usb_rtk_resume_sequence(void);
int usb_rtk_wakeup_status_clear(void);
int usb_rtk_wakeup_status_get(void);

#endif
