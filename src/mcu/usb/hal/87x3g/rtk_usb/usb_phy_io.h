#ifndef _USB_IO_H
#define _USB_IO_H

#include "stdint.h"
#include "usb_phy_reg_def.h"
// these function use to read write usb APHY & DPHY reg
// user may be used in dwc_otg_driver power on usb flow

/* These API valid only for SOC */

uint8_t read_usb_phy_reg(uint8_t offset, uint8_t *pstatus);

void write_usb_phy_reg(uint8_t offset, uint8_t data, uint8_t *pstatus);

DPHY_ADDRESS decode_usb_phy_address(uint16_t address);

uint8_t read_usb_phy_page(void);

void write_usb_phy_page(uint8_t page);

uint8_t read_uphy_reg_with_page(uint8_t page, uint8_t offset);

void write_uphy_reg_with_page(uint8_t page, uint8_t offset, uint8_t data);

enum _PHYVCTL_FW_STATUS {VCTL_FAIL = 0, VCTL_BUSY = 1, VCTL_DONE = 2};

#define PHY_READ_MASK (0xD0)
#define PHY_WRITE_MASK (0xF0)


#endif


