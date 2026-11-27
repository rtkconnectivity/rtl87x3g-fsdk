#ifndef _USB_IO_H
#define _USB_IO_H
#include "usb_platform.h"

// these function use to read write usb APHY & DPHY reg
// user may be used in dwc_otg_driver power on usb flow

#define DBG_REG_UPPER 0xB8
#define DBG_REG_LOWWER 0x80

uint8_t read_usb_phy_reg(uint8_t offset);
void write_usb_phy_reg(uint8_t offset, uint8_t data);
uint8_t read_usb_phy_page(void);
void write_usb_phy_page(uint8_t page);
uint8_t read_uphy_reg_with_page(uint8_t page, uint8_t offset);
void write_uphy_reg_with_page(uint8_t page, uint8_t offset, uint8_t data);

#endif


