#include "usb_config.h"
#include "usb_platform.h"

#ifdef OTG_IP_EN



uint8_t read_usb_phy_reg(uint8_t offset)
{

    uint32_t temp;
    uint32_t offset_new;
    uint32_t read;
    uint8_t read_mask = 0xD0;// set bit5 = 0,

    if ((offset >= 0x80) && (offset < 0xB8))
    {
        // debug port offset
        read_mask = 0xF0;
    }

    temp = 0x0A300000;
    offset_new = (((uint32_t)(offset & 0x0F)) << 8); // get low nibble
    temp = temp | offset_new;
    DWC_WRITE_REG32(0x34, temp);

    platform_delay_us(1);
    temp = 0x0A300000;
    offset_new = (((uint32_t)(offset & read_mask)) << 4); // get High nibble
    temp = temp | offset_new;
    DWC_WRITE_REG32(0x34, temp);

    platform_delay_us(1);
    read = DWC_READ_REG32(0x34);

    return (uint8_t)read;
}

void write_usb_phy_reg(uint8_t offset, uint8_t data)
{

    uint32_t temp = 0;
    uint32_t offset_new;

    temp = HAL_OTG_READ32(REG_ADDON_VENDOR_STATUS_OUT);
    temp = (temp & 0xFFFFFF00) | (uint32_t)data;
    HAL_OTG_WRITE32(REG_ADDON_VENDOR_STATUS_OUT, temp);

    platform_delay_us(1);

    temp = 0x0A300000;
    offset_new = (((uint32_t)(offset & 0x0F)) << 8); // get low nibble
    temp = temp | offset_new;
    DWC_WRITE_REG32(0x34, temp);

    platform_delay_us(1);

    temp = 0x0A300000;
    offset_new = (((uint32_t)(offset & 0xF0)) << 4); // get low nibble
    temp = temp | offset_new;

    platform_delay_us(1);

    DWC_WRITE_REG32(0x34, temp);

}

uint8_t read_usb_phy_page(void)
{
    uint8_t bytedata;

    bytedata = read_usb_phy_reg(0xF4);// page : bit6:5
//    bytedata = bytedata & (0x9F);    ///bug  TO DO: merge to bee3pro, bb2, SIE
    bytedata = bytedata & (BIT5 | BIT6);
    bytedata = bytedata >> 5;

    return bytedata;
}


void write_usb_phy_page(uint8_t page)
{
    uint8_t bytedata;

    bytedata = read_usb_phy_reg(0xF4);// page : bit6:5
    bytedata = bytedata & (~(BIT5 | BIT6));
    bytedata = bytedata | (page << 5);
    write_usb_phy_reg(0xF4, bytedata);
}


uint8_t read_uphy_reg_with_page(uint8_t page, uint8_t offset)
{
    // 1. backup page
    // 2. set page
    // 3. read reg
    // 4. restore page

    uint8_t page_backup = 0;
    uint8_t return_data;
    page_backup = read_usb_phy_page();
    write_usb_phy_page(page);
    return_data = read_usb_phy_reg(offset);
    write_usb_phy_page(page_backup);
    return return_data;
}

void write_uphy_reg_with_page(uint8_t page, uint8_t offset, uint8_t data)
{
    // 1. backup page
    // 2. set page
    // 3. write reg
    // 4. restore page

    uint8_t page_backup = 0;

    page_backup = read_usb_phy_page();
    write_usb_phy_page(page);

    write_usb_phy_reg(offset, data);
    write_usb_phy_page(page_backup);

}

#endif
