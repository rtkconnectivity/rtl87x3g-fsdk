/**
*********************************************************************************************************
*               Copyright(c) 2022, Realtek Semiconductor Corporation. All rights reserved.
**********************************************************************************************************
* @file     usb_phy_utility.c
* @brief    This file provides demo code to control USB_PHY to output test mode signal
* @details
* @author
* @date     2022-12-07
* @version  v1.0
*********************************************************************************************************
*/
/*============================================================================*
 *                              Header Files
 *============================================================================*/

#include "usb_phy_io.h"
#include "usb_phy_reg_def.h"
#include "usb_phy_utility.h"
#include "usb_addon_reg.h"
#include "trace.h"
#include "usb_platform.h"
#include "utils.h"


/**
 * @brief do loopback one loop
 *
 * @param speed usb speed 1:  high speed 0: full speed
 * @param inner if inner loopback
 * @return unsigned char refer to \ref USB_LBK_RESULT
 */
unsigned char usb_mac_lbk_one_loop(unsigned char speed, unsigned char inner)
{
    // this loopback function, you can probe dp, dm at pad
    // data pass through dphy & aphy
    unsigned char status = 0;
    unsigned int loop = 0;
    REG_PHYCTRL_0 phyctrl_0;
    REG_PHYCTRL_1 phyctrl_1;
    REG_PHYCTRL_2 phyctrl_2;
    REG_PHYCTRL_3 phyctrl_3;
    REG_AOSCR_TYPE lbk_reg;
    uint8_t reg_status = 0;

    lbk_reg.d32 = HAL_OTG_READ32(REG_AOSCR);
    if (speed == 0)
    {
        lbk_reg.SLBBIST_FSHSB = 1;// FS
    }
    else
    {
        lbk_reg.SLBBIST_FSHSB = 0;// HS
    }

    lbk_reg.FORCE_LBK = 0;// fix
    lbk_reg.SLBBIST_EN = 0;
    lbk_reg.SLBBIST_PSL = 1;//rand(0, 3);// 1 = pattern 0xFF, 0 = 0x00,
    HAL_OTG_WRITE32(REG_AOSCR, lbk_reg.d32);

    phyctrl_3.d8 = 0xBB;
    write_usb_phy_reg(REG_PHYCTRL_3_OFFSET, phyctrl_3.d8, &reg_status);

    if (speed == 1)//hs
    {
        // do not need read modify flow,
        // 94 = 1 00 1,  0 1 00
        phyctrl_2.force_xcvrsel = 1;// [7]
        phyctrl_2.xcvrsel_mode = 0;
        phyctrl_2.force_termsel = 1;
        phyctrl_2.termsel_mode = 0;
        phyctrl_2.force_opmode = 1;
        phyctrl_2.opmode_mode = 0;//[1:0]
        write_usb_phy_reg(REG_PHYCTRL_2_OFFSET, phyctrl_2.d8, &reg_status);

    }
    else
    {
        // do not need read modify flow,
        // 0xBC = 1 01 1 , 1 1 00
        phyctrl_2.force_xcvrsel = 1; //[7]
        phyctrl_2.xcvrsel_mode = 1;
        phyctrl_2.force_termsel = 1;
        phyctrl_2.termsel_mode = 1;
        phyctrl_2.force_opmode = 1;
        phyctrl_2.opmode_mode = 0;
        write_usb_phy_reg(REG_PHYCTRL_2_OFFSET, phyctrl_2.d8, &reg_status);
    }

    phyctrl_0.d8 = read_usb_phy_reg(REG_PHYCTRL_0_OFFSET, &reg_status);
    phyctrl_0.slb_inner = inner;// PCS or PMA
    phyctrl_0.slb_en = 1; // mac loopback and phy loopback , always fix to 1
    write_usb_phy_reg(REG_PHYCTRL_0_OFFSET, phyctrl_0.d8, &reg_status);

    phyctrl_1.d8 = read_usb_phy_reg(REG_PHYCTRL_1_OFFSET, &reg_status);
    phyctrl_1.slb_rst = 1;// 0,  reset
    write_usb_phy_reg(REG_PHYCTRL_1_OFFSET, phyctrl_1.d8, &reg_status);
    platform_delay_ms(1);

    phyctrl_1.d8 = read_usb_phy_reg(REG_PHYCTRL_1_OFFSET, &reg_status);
    phyctrl_1.slb_rst = 0;// 0, release reset
    phyctrl_1.slb_sel = 0;//2
    phyctrl_1.slb_auto_sel = 1;//0
    write_usb_phy_reg(REG_PHYCTRL_1_OFFSET, phyctrl_1.d8, &reg_status);
    platform_delay_ms(2);

    lbk_reg.d32 = HAL_OTG_READ32(REG_AOSCR);
    lbk_reg.SLBBIST_EN = 1;
    HAL_OTG_WRITE32(REG_AOSCR, lbk_reg.d32);

    lbk_reg.d32 = HAL_OTG_READ32(REG_AOSCR);
//    USB_PRINT_INFO1("start test,  addon lbk reg = %x", lbk_reg.d32);

    while (1)
    {
        platform_delay_ms(1);
        lbk_reg.d32 = HAL_OTG_READ32(REG_AOSCR);
        if (lbk_reg.SLBBIST_DONE == 1)
        {

            if (lbk_reg.SLBBIST_FAIL == 1)
            {
//                USB_PRINT_ERROR2(" speed[%d], inner[%d]: usb slb fail", speed, inner);
                status = lbk_fail;
            }
            else
            {
//                USB_PRINT_INFO2(" speed[%d], inner[%d]: usb slb pass", speed, inner);
                status = lbk_pass;
            }
            break;

        }
        else
        {
//            USB_PRINT_WARN2(" speed[%d], inner[%d]: usb slb not ready ", speed, inner);
            loop++;
            if (loop == 3)
            {
                status = lbk_timeout_fail;
//                USB_PRINT_INFO2(" speed[%d], inner[%d]: usb slb timeout fail", speed, inner);
                break;
            }
        }
    }

    return status;

}
/**
 * @brief do loopback one loop
 *
 * @param speed usb speed 1:  high speed 0: full speed
 * @param inner if inner loopback
 * @return unsigned char refer to \ref USB_LBK_RESULT
 */
unsigned char usb_phy_lbk_one_loop(unsigned char speed, unsigned char inner)
{
    // this loopback function, you can probe dp, dm at pad
    // data pass through dphy & aphy
    unsigned char status = 0;
    unsigned int loop = 0;
    REG_PHYCTRL_0 phyctrl_0;
    REG_PHYCTRL_1 phyctrl_1;
    REG_PHYCTRL_2 phyctrl_2;
    REG_PHYCTRL_3 phyctrl_3;
    uint8_t reg_status = 0;

    // control dphy
    REG_AOSCR_TYPE lbk_reg;
    lbk_reg.d32 = HAL_OTG_READ32(REG_AOSCR);
    lbk_reg.FORCE_LBK = 0;// reset test
    lbk_reg.SLB_DONE = 0;// not done
    lbk_reg.SLB_FAIL = 0;// 1 fail
    HAL_OTG_WRITE32(REG_AOSCR, lbk_reg.d32);
    platform_delay_ms(2);

    phyctrl_3.d8 = 0xBB;
    write_usb_phy_reg(REG_PHYCTRL_3_OFFSET, phyctrl_3.d8, &reg_status);

    if (speed == 1)//hs
    {
        // do not need read modify flow,
        // 94 = 1 00 1,  0 1 00
        phyctrl_2.force_xcvrsel = 1;// [7]
        phyctrl_2.xcvrsel_mode = 0;
        phyctrl_2.force_termsel = 1;
        phyctrl_2.termsel_mode = 0;
        phyctrl_2.force_opmode = 1;
        phyctrl_2.opmode_mode = 0;//[1:0]
        //write_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F2, phy_f2_reg.d8);
        write_usb_phy_reg(REG_PHYCTRL_2_OFFSET, phyctrl_2.d8, &reg_status);

    }
    else
    {
        // do not need read modify flow,
        // 0xBC = 1 01 1 , 1 1 00
        phyctrl_2.force_xcvrsel = 1; //[7]
        phyctrl_2.xcvrsel_mode = 1;
        phyctrl_2.force_termsel = 1;
        phyctrl_2.termsel_mode = 1;
        phyctrl_2.force_opmode = 1;
        phyctrl_2.opmode_mode = 0;
        //write_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F2, phy_f2_reg.d8);
        write_usb_phy_reg(REG_PHYCTRL_2_OFFSET, phyctrl_2.d8, &reg_status);
    }

    phyctrl_0.d8 = read_usb_phy_reg(REG_PHYCTRL_0_OFFSET, &reg_status);
    phyctrl_0.slb_inner = inner;// PCS or PMA
    phyctrl_0.slb_en = 1; // fix to 1
    write_usb_phy_reg(REG_PHYCTRL_0_OFFSET, phyctrl_0.d8, &reg_status);

    phyctrl_1.d8 = read_usb_phy_reg(REG_PHYCTRL_1_OFFSET, &reg_status);
    phyctrl_1.slb_rst = 1;// 0,  reset
    write_usb_phy_reg(REG_PHYCTRL_1_OFFSET, phyctrl_1.d8, &reg_status);
    platform_delay_ms(1);

    phyctrl_1.slb_rst = 0;// 0, release reset
    phyctrl_1.slb_sel = 0;//2
    phyctrl_1.slb_auto_sel = 1;//0
    write_usb_phy_reg(REG_PHYCTRL_1_OFFSET, phyctrl_1.d8, &reg_status);
    platform_delay_ms(1);

    lbk_reg.d32 = HAL_OTG_READ32(REG_AOSCR);
    lbk_reg.SLB_HS = speed;// 0 fs, 1hs
    lbk_reg.FORCE_LBK = 1;// 0 mac, 1 from phy,
    HAL_OTG_WRITE32(REG_AOSCR, lbk_reg.d32);
//    USB_PRINT_INFO1("start test,  addon lbk reg = %x", lbk_reg.d32);


    while (1)
    {
        platform_delay_ms(1);
        lbk_reg.d32 = HAL_OTG_READ32(REG_AOSCR);
        if (lbk_reg.SLB_DONE == 1)
        {

            if (lbk_reg.SLB_FAIL == 1)
            {
//                USB_PRINT_ERROR2(" speed[%d], inner[%d]: usb slb fail", speed, inner);
                status = lbk_fail;
            }
            else
            {
//                USB_PRINT_INFO2(" speed[%d], inner[%d]: usb slb pass", speed, inner);
                status = lbk_pass;
            }
            break;

        }
        else
        {
//            USB_PRINT_WARN2(" speed[%d], inner[%d]: usb slb not ready ", speed, inner);
            loop++;
            if (loop == 3)
            {
                status = lbk_timeout_fail;
//                USB_PRINT_INFO2(" speed[%d], inner[%d]: usb slb timeout fail", speed, inner);
                break;
            }
        }
    }

    return status;
}

/**
 * @brief usb self loopback for OLT, this function sould be called after usb_start & usb_info.
 *
 * @param speed usb speed 1:  high speed 0: full speed
 * @param inner if inner loopback
 * @param times loopback times
 * @return int success cnt
 */
int usb_self_loopback_test(uint8_t lbk_src, unsigned char speed, unsigned char inner,
                           uint32_t times)
{
    uint32_t success_count = 0;
    unsigned char status;
    uint32_t loop = 0;

    if (times == 0)
    {
        times = 1;    //default
    }

    do
    {
        if (lbk_src == SRC_PHY)
        {
            status = usb_phy_lbk_one_loop(speed, inner);
        }
        else
        {
            status = usb_mac_lbk_one_loop(speed, inner);
        }

        if (status == 0)
        {
            success_count++;
        }
        loop++;

    }
    while (loop < times);

    DIRECT_LOG("usb_self_loopback: Test Result: total(%d), success(%d)", 2, times, success_count);
    return success_count;
}

/**
 * @brief this function is for FT- do dphy test
 *
 * @param speed usb speed: 0 = hs, 1 = fs
 * @param mode test mode, refer to \ref DPHY_TESTMODE
 * @param Voltage if test TestJK item & hs speed, Voltage: 0 = 0.4V, 1 = 0.8V
 */
void usb_force_dphy_testmode(unsigned char speed, unsigned char mode, unsigned char Voltage)
{
    REG_PHYCTRL_3 phyctrl_3;
    REG_PHYCTRL_6 phyctrl_6;
    uint8_t reg_status = 0;
    DBG_DIRECT("do test mode item : speed[%d], testmode[%d], Voltage[%d]", speed, mode, Voltage);

    // clear test_pattern_en
    phyctrl_6.d8 = read_usb_phy_reg(REG_PHYCTRL_6_OFFSET, &reg_status);
    phyctrl_6.test_pattern_en = 0;
    write_usb_phy_reg(REG_PHYCTRL_6_OFFSET, phyctrl_6.d8, &reg_status);// clear test
    //========
    if (speed == FORCE_PHY_HS)
    {
        // force_xcvrsel = 1,
        // xcvrsel_mode = 2bit 00
        // force_termsel = 1,
        // termsel_mode = 0,
        // force_opmode = 1,
        // opmode_mode =  2bit 01

        if (Voltage == 0)
        {
            write_usb_phy_reg(REG_PHYCTRL_2_OFFSET, 0x96, &reg_status);// for hs, 400mV
        }
        else
        {
            write_usb_phy_reg(REG_PHYCTRL_2_OFFSET, 0x9E, &reg_status);// for hs, 800mV
        }
    }
    else
    {
        write_usb_phy_reg(REG_PHYCTRL_2_OFFSET, 0xBE, &reg_status);// fos fs, 3.3V
    }
    phyctrl_3.d8 = 0xBB;
    write_usb_phy_reg(REG_PHYCTRL_3_OFFSET, phyctrl_3.d8, &reg_status);

    if (mode == SE0_NAK)
    {
        return;
    }

    //===
    phyctrl_6.d8 = read_usb_phy_reg(REG_PHYCTRL_6_OFFSET, &reg_status);

    // test_pattern_sel = 1: all 1, 0 = all 0 pattern
    if (mode == TESTJ)
    {
        phyctrl_6.test_pattern_sel = 1;
    }
    else
    {
        phyctrl_6.test_pattern_sel = 0;
    }
    write_usb_phy_reg(REG_PHYCTRL_6_OFFSET, phyctrl_6.d8, &reg_status);

    phyctrl_6.test_pattern_en = 1;
    write_usb_phy_reg(REG_PHYCTRL_6_OFFSET, phyctrl_6.d8, &reg_status);
}

/**
 * @brief do dphy test according to the given test item
 *
 * @param testitem refter to \ref PHY_TESTITEM
 */
void usb_phy_testmode(unsigned char testitem)
{
    DBG_DIRECT("usb_phy_testmode [%d] ", testitem);

    switch (testitem)
    {
    case SE0:
        usb_force_dphy_testmode(0, SE0_NAK, 0); //(dont care, se0, dont care)
        break;
    case FS_TESTJ:
        usb_force_dphy_testmode(FORCE_PHY_FS, TESTJ, 0);
        break;
    case FS_TESTK:
        usb_force_dphy_testmode(FORCE_PHY_FS, TESTK, 0);
        break;
    case HS_TESTJ:
        usb_force_dphy_testmode(FORCE_PHY_HS, TESTJ, 0);
        break;
    case HS_TESTK:
        usb_force_dphy_testmode(FORCE_PHY_HS, TESTK, 0);
        break;
    case HS_CHIRPK:
        usb_force_dphy_testmode(FORCE_PHY_HS, TESTK, 1);
        break;
    case PHY_FS_LBK:
        usb_self_loopback_test(SRC_PHY, 0/*FS*/, 0, 2/*loop*/);
        break;
    case PHY_HS_LBK:
        usb_self_loopback_test(SRC_PHY, 1/*HS*/, 0, 2/*loop*/);
        break;
    case MAC_FS_LBK:
        usb_self_loopback_test(SRC_MAC, 0/*FS*/, 0, 2/*loop*/);
        break;
    case MAC_HS_LBK:
        usb_self_loopback_test(SRC_MAC, 1/*HS*/, 0, 2/*loop*/);
        break;
    }
}

#define USB_squelch_level_NSQ_times     50
unsigned char rx_squelch_level_test(void)
{
    DPHY_PAGE0_B6 phyctrl_B6;
    unsigned char status = 0;
    int squelch_count = 0;
    uint8_t reg_status = 0;

    usb_force_dphy_testmode(0, SE0_NAK, 0);
    for (int i = 0; i < USB_squelch_level_NSQ_times; i++)
    {
        phyctrl_B6.d8 = read_usb_phy_reg(0xB6, &reg_status);
        if (phyctrl_B6.NSQ == 1)
        {
            squelch_count++;
        }
    }
    if (squelch_count == USB_squelch_level_NSQ_times)
    {
        DBG_DIRECT("Squelch level test pass !!!  squelch_count=%d", squelch_count);
    }
    else
    {
        DBG_DIRECT("Squelch level test fail !!!  squelch_count=%d", squelch_count);
    }
    return status;
}