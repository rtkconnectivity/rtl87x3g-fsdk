/**
*********************************************************************************************************
*               Copyright(c) 2022, Realtek Semiconductor Corporation. All rights reserved.
**********************************************************************************************************
* @file     usb_phy_io.c
* @brief    This file provides demo code of usb phy register read/write
* @details
* @author
* @date     2022-12-07
* @version  v1.0
*********************************************************************************************************
*/
/*============================================================================*
 *                              Header Files
 *============================================================================*/

#include "usb_config.h"
//#include "utils.h"
#include "usb_addon_reg.h"
#include "usb_phy_io.h"
#include "dwc_otg_regs.h"
//#include "dwc_otg_regs_offset.h"
#include "usb_phy_reg_def.h"
#include "trace.h"

#define REG_GPVNDCTL_OFFSET (0x034)
/**
 * @brief read USB PHY register
 *
 * @param uint8_t phy_offset: PHY register offset,
 * only for PHY offset address 0x000~0x0FF,
 * @return uint8_t : register data
 */
uint8_t read_usb_phy_reg(uint8_t phy_offset, uint8_t *pstatus)
{
    uint32_t read;
    uint16_t count = 0;
    uint8_t rw_ctrl = PHY_READ_MASK;// set bit5 = 0, bit7, 6 fix to 2'b11, bit5 as read
    if ((phy_offset >= 0x80) && (phy_offset < 0xB8))
    {
        // debug port offset
        rw_ctrl = 0xF0;
    }
    gpvndctl_data_t gvndctl;

    do
    {
        gvndctl.d32 = DWC_READ_REG32(REG_GPVNDCTL_OFFSET);
        if (gvndctl.b.vstsbsy == 0)
        {
            gvndctl.d32 = 0;
            //gvndctl.b.VCtrl = (gvndctl.b.VCtrl & 0xF0) | (phy_offset & 0x0F);// Coverity
            gvndctl.b.vctrl = phy_offset & 0x0F;
            gvndctl.b.newregreq = 1;
            DWC_WRITE_REG32(REG_GPVNDCTL_OFFSET, gvndctl.d32);
            *pstatus = VCTL_BUSY;
            break;
        }
        count++;
        platform_delay_us(1);
        if (count == 20)
        {
//            USB_PRINT_ERROR0("error: read phy reg timeout");
            *pstatus = VCTL_FAIL;
            return 0;
        }
    }
    while ((gvndctl.b.vstsbsy == 1) || (gvndctl.b.vstsdone == 0));


    count = 0;
    do
    {
        gvndctl.d32 = DWC_READ_REG32(REG_GPVNDCTL_OFFSET);
        if ((gvndctl.b.vstsbsy == 0) && (gvndctl.b.vstsdone == 1))
        {
            gvndctl.d32 = 0;
            //gvndctl.b.VCtrl = ((gvndctl.b.VCtrl & 0xF0) | ((phy_offset & rw_ctrl) >> 4));// Coverity
            gvndctl.b.vctrl = (phy_offset & rw_ctrl) >> 4;
            gvndctl.b.newregreq = 1;
            DWC_WRITE_REG32(REG_GPVNDCTL_OFFSET, gvndctl.d32);
            *pstatus = VCTL_BUSY;
            break;
        }
        count++;
        platform_delay_us(1);
        if (count == 20)
        {
//            USB_PRINT_ERROR0("error: read phy reg timeout");
            *pstatus = VCTL_FAIL;
            return 0;
        }
    }
    while ((gvndctl.b.vstsbsy == 1) || (gvndctl.b.vstsdone == 0));


    count = 0;
    do
    {
        gvndctl.d32 = DWC_READ_REG32(REG_GPVNDCTL_OFFSET);
        if ((gvndctl.b.vstsbsy == 0) && (gvndctl.b.vstsdone == 1))
        {
            gvndctl.d32 = DWC_READ_REG32(REG_GPVNDCTL_OFFSET);
            *pstatus = VCTL_DONE;
            return gvndctl.d32; //success
        }
        count++;
        platform_delay_us(1);
        if (count == 20)
        {
//            USB_PRINT_ERROR0("error: read phy reg timeout");
            *pstatus = VCTL_FAIL;
            return 0;
        }
    }
    while ((gvndctl.b.vstsbsy == 1) || (gvndctl.b.vstsdone == 0));


    return gvndctl.d32 ;
}

/**
 * @brief write USB PHY register with page
 *
 * @param uint8_t address,
 * only for PHY offset address 0x000~0x0FF,
 * @param uint8_t write data,
 *
 * @return void
 */
void write_usb_phy_reg(uint8_t phy_offset, uint8_t data, uint8_t *pstatus)
{

    USB_ADDON_REG_AOUSR_TYPE addon_aousr;
    uint16_t count = 0;
    uint8_t rw_ctrl = PHY_WRITE_MASK;
    gpvndctl_data_t gvndctl;

    addon_aousr.d32 = DWC_READ_REG32(USB_ADDON_REG_AOUSR);
    addon_aousr.UTMI_STATUS_OUT = data;
    DWC_WRITE_REG32(USB_ADDON_REG_AOUSR, addon_aousr.d32);

    do
    {
        gvndctl.d32 = DWC_READ_REG32(REG_GPVNDCTL_OFFSET);
        if (gvndctl.b.vstsbsy == 0)
        {
            gvndctl.d32 = 0;
            //gvndctl.b.VCtrl = ((gvndctl.b.VCtrl & 0xF0) | (phy_offset & 0x0F));// Coverity
            gvndctl.b.vctrl = phy_offset & 0x0F;
            gvndctl.b.newregreq = 1;
            DWC_WRITE_REG32(REG_GPVNDCTL_OFFSET, gvndctl.d32);
            *pstatus = VCTL_BUSY;
            break;
        }
        count++;
        platform_delay_us(1);
        if (count == 20)
        {
//            USB_PRINT_ERROR0("error: write phy reg timeout");
            *pstatus = VCTL_FAIL;
        }
    }
    while ((gvndctl.b.vstsbsy == 1) || (gvndctl.b.vstsdone == 0));

    count = 0;
    do
    {
        gvndctl.d32 = DWC_READ_REG32(REG_GPVNDCTL_OFFSET);
        if ((gvndctl.b.vstsbsy == 0) && (gvndctl.b.vstsdone == 1))
        {
            gvndctl.d32 = 0;
            //gvndctl.b.VCtrl = ((gvndctl.b.VCtrl & 0xF0) | ((phy_offset & rw_ctrl) >> 4));// Coverity
            gvndctl.b.vctrl = (phy_offset & rw_ctrl) >> 4;
            gvndctl.b.newregreq = 1;
            DWC_WRITE_REG32(REG_GPVNDCTL_OFFSET, gvndctl.d32);
            *pstatus = VCTL_BUSY;
            break;
        }
        count++;
        platform_delay_us(1);
        if (count == 20)
        {
//            USB_PRINT_ERROR0("error: write phy reg timeout");
            *pstatus = VCTL_FAIL;
        }
    }
    while ((gvndctl.b.vstsbsy == 1) || (gvndctl.b.vstsdone == 0));


    count = 0;
    do
    {
        gvndctl.d32 = DWC_READ_REG32(REG_GPVNDCTL_OFFSET);
        if ((gvndctl.b.vstsbsy == 0) && (gvndctl.b.vstsdone == 1))
        {
            *pstatus = VCTL_DONE;
        }
        count++;
        platform_delay_us(1);
        if (count == 20)
        {
//            USB_PRINT_ERROR0("error: write phy reg timeout");
            *pstatus = VCTL_FAIL;
        }
    }
    while ((gvndctl.b.vstsbsy == 1) || (gvndctl.b.vstsdone == 0));

}


/**
 * @brief write USB PHY register with page
 *
 * @param uint16_t address,
 *
 * @param uint8_t write data,
 *
 * @return DPHY_ADDRESS separate USB_PHY page and offset
 */
DPHY_ADDRESS decode_usb_phy_address(uint16_t address)
{
    // ex, 0x1E0, extract page as 1, offset as 0xE0
    DPHY_ADDRESS phy_reg;

    phy_reg.phy_page = (uint8_t)(address & 0x0300) >> 8;
    phy_reg.phy_offset = (uint8_t)(address & 0x00FF);

    return phy_reg;
}


/**
 * @brief read USB PHY register "page"
 *
 * @return uint8_t : register data
 */
uint8_t read_usb_phy_page(void)
{
    uint8_t reg_status = 0;
    USB_REG_PHY_PAGE0_F4_TYPE phyctrl4;

    phyctrl4.d8 = read_usb_phy_reg(USB_REG_PHY_PAGE0_F4, &reg_status);

    return phyctrl4.page_sel;
}

/**
 * @brief write USB PHY register "page"
 *
 * @param uint8_t page,
 *
 * @return void
 */
void write_usb_phy_page(uint8_t page)
{
    USB_REG_PHY_PAGE0_F4_TYPE phyctrl4;
    uint8_t reg_status = 0;

    phyctrl4.d8 = read_usb_phy_reg(USB_REG_PHY_PAGE0_F4, &reg_status);
    phyctrl4.page_sel = page;
    write_usb_phy_reg(USB_REG_PHY_PAGE0_F4, phyctrl4.d8, &reg_status);
}

/**
 * @brief read USB PHY register with page and offset
 *
 * @param uint8_t page: PHY register page,
 * @param uint8_t offset: PHY register offset,
 *
 * @return uint8_t : register data
 */
uint8_t read_uphy_reg_with_page(uint8_t page, uint8_t offset)
{
    // 1. backup page
    // 2. set page
    // 3. read reg
    // 4. restore page

    uint8_t page_backup = 0;
    uint8_t return_data;
    uint8_t reg_status = 0;

    page_backup = read_usb_phy_page();
    write_usb_phy_page(page);
    return_data = read_usb_phy_reg(offset, &reg_status);
    write_usb_phy_page(page_backup);

    return return_data;
}


/**
 * @brief write USB PHY register with page and offset
 *
 * @param uint8_t page: PHY register page,
 * @param uint8_t offset: PHY register offset,
 * @param uint8_t data: data write to register
 *
* @return: void
 */
void write_uphy_reg_with_page(uint8_t page, uint8_t offset, uint8_t data)
{
    // 1. backup page
    // 2. set page
    // 3. write reg
    // 4. restore page

    uint8_t page_backup = 0;
    uint8_t reg_status = 0;

    page_backup = read_usb_phy_page();

    write_usb_phy_page(page);
    write_usb_phy_reg(offset, data, &reg_status);
    write_usb_phy_page(page_backup);

}

#if 0
void write_uphy_reg_with_page_new(DPHY_ADDRESS addr, uint8_t data)
{
    uint8_t page_backup = 0;
    uint8_t reg_status = 0;

    page_backup = read_usb_phy_page();

    write_usb_phy_page(addr.phy_page);

    write_usb_phy_reg(addr.phy_offset, data, &reg_status);

    write_usb_phy_page(page_backup);
}
#endif


