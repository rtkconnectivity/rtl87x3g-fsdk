
//#include "DataType.h"
#include "trace.h"
#include "usb_io.h"
#include "platform_utils.h"
#include "usb_phy_reg_def.h"
#include "usb_phy_utility.h"

extern int usb_power_enable; // only for olt, remove someday
extern uint16_t hstx_level;

unsigned char usb_lbk_one_loop(unsigned char speed, unsigned char inner)
{
    // this loopback function, you can probe dp, dm at pad
    // data pass through dphy & aphy
    unsigned char status = 0;
    unsigned int loop = 0;
    DPHY_PAGE0_F0 phy_f0_reg;
    DPHY_PAGE0_F1 phy_f1_reg;
    DPHY_PAGE0_F2 phy_f2_reg;
    DPHY_PAGE0_F3 phy_f3_reg;


    // control dphy
    ADDON_SLBBIST_CTRL lbk_reg;
    lbk_reg.d32 = HAL_OTG_READ32(REG_ADDON_SLBBIST_CTRL);
    lbk_reg.force_lbk = 0;// reset test
    lbk_reg.slb_done = 0;// not done
    lbk_reg.slb_fail = 0;// 1 fail
    HAL_OTG_WRITE32(REG_ADDON_SLBBIST_CTRL, lbk_reg.d32);
    platform_delay_ms(5);




    write_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F3, 0xBB);
    // 0xBB = 1011 1011
    phy_f3_reg.d8 = 0xBB;
    write_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F3, phy_f3_reg.d8);


#if 1
    if (speed == 1)//hs
    {
        //write_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F2, 0x94);// set opmode to normal, hs, test pass at ppor3

        // do not need read modify flow,
        // 94 = 1 00 1,  0 1 00
        phy_f2_reg.force_xcvrsel = 1;// [7]
        phy_f2_reg.xcvrsel_mode = 0;
        phy_f2_reg.force_termsel = 1;
        phy_f2_reg.termsel_mode = 0;
        phy_f2_reg.force_opmode = 1;
        phy_f2_reg.opmode_mode = 0;//[1:0]
        write_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F2, phy_f2_reg.d8);


    }
    else
    {
        //write_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F2, 0xBC);// set opmode to normal, fs, test pass at ppor3

        // do not need read modify flow,
        // 0xBC = 1 01 1 , 1 1 00
        phy_f2_reg.force_xcvrsel = 1; //[7]
        phy_f2_reg.xcvrsel_mode = 1;
        phy_f2_reg.force_termsel = 1;
        phy_f2_reg.termsel_mode = 1;
        phy_f2_reg.force_opmode = 1;
        phy_f2_reg.opmode_mode = 0;
        write_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F2, phy_f2_reg.d8);

    }
#else
    unsigned int dctl = HAL_READ32(0x400C0000, 0x804);
    dctl = dctl & 0xFFFFFFFD; // clear bit 1, SftDiscon = 0, no attach
    HAL_WRITE32(0x400C0000, 0x804, dctl);
#endif


    phy_f0_reg.d8 = read_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F0);
    phy_f1_reg.d8 = read_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F1);
    //USB_PRINT_INFO2("lbk default 0xF0 = %x, 0xF1 = %x, ", phy_f0_reg.d8, phy_f1_reg.d8);

    phy_f0_reg.d8 = read_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F0);
    phy_f0_reg.slb_inner = inner;// PCS or PMA
    //phy_f0_reg.slb_en = 0;// 0 phy, 1 from mac
    write_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F0, phy_f0_reg.d8);

    phy_f1_reg.slb_rst = 1;// 0,  reset
    write_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F1, phy_f1_reg.d8);
    platform_delay_ms(1);

    phy_f1_reg.slb_rst = 0;// 0, release reset
    phy_f1_reg.slb_sel = 0;//2
    phy_f1_reg.slb_auto_sel = 1;//0
    //phy_f1_reg.slb_fs = 0;//speed;//0 hs, 1 fs, // must 0, hs or fs control by addon reg
    write_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F1, phy_f1_reg.d8);
    platform_delay_ms(2);

    // debug log
    //phy_f0_reg.d8 = read_uphy_reg_with_page(0, 0xF0);
    //phy_f1_reg.d8 = read_uphy_reg_with_page(0, 0xF1);
    //USB_PRINT_INFO2("lbk set 0xF0 = %x, 0xF1 = %x, ", phy_f0_reg.d8, phy_f1_reg.d8);


    lbk_reg.d32 = HAL_OTG_READ32(REG_ADDON_SLBBIST_CTRL);
    lbk_reg.slb_hs = speed;// 0 fs, 1hs
    HAL_OTG_WRITE32(REG_ADDON_SLBBIST_CTRL, lbk_reg.d32);

    platform_delay_ms(2);
    // start test
    lbk_reg.d32 = HAL_OTG_READ32(REG_ADDON_SLBBIST_CTRL);
    lbk_reg.force_lbk = 1;
    HAL_OTG_WRITE32(REG_ADDON_SLBBIST_CTRL, lbk_reg.d32);

    lbk_reg.d32 = HAL_OTG_READ32(REG_ADDON_SLBBIST_CTRL);
    USB_PRINT_INFO1("start test,  addon lbk reg = %x", lbk_reg.d32);


    while (1)
    {
        platform_delay_ms(10);
        lbk_reg.d32 = HAL_OTG_READ32(REG_ADDON_SLBBIST_CTRL);
        if (lbk_reg.slb_done == 1)
        {

            if (lbk_reg.slb_fail == 1)
            {

                USB_PRINT_ERROR2(" speed[%d], inner[%d]: usb slb fail", speed, inner);
                status = lbk_fail;
            }
            else
            {
                USB_PRINT_INFO2(" speed[%d], inner[%d]: usb slb pass", speed, inner);
                status = lbk_pass;
            }
            break;

        }
        else
        {
            USB_PRINT_WARN2(" speed[%d], inner[%d]: usb slb not ready ", speed, inner);
            loop++;
            if (loop == 3)
            {
                status = lbk_timeout_fail;
                USB_PRINT_INFO2(" speed[%d], inner[%d]: usb slb timeout fail", speed, inner);
                break;
            }
        }
    }

    return status;
}
/**
 * usb self loopback for OLT
 */
// HCI CMD:  HCI_VENDOR_USB_LOOPBACK_TEST:
// this function sould be called after usb_start & usb_info.
// speed : 1 = hs, 1 = fs
int usb_self_loopback_test(unsigned char speed, unsigned char inner, uint32_t times)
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
        status = usb_lbk_one_loop(speed, inner);

        if (status == 0)
        {
            success_count++;
        }
        loop++;

    }
    while (usb_power_enable == 1 && loop < times);

    USB_PRINT_INFO2("usb_self_loopback: Test Result: total(%d), success(%d)", times, success_count);
    return success_count;
}

#ifdef _IS_ASIC_

// this function is for FT
/* speed: 0 = hs, 1 = fs */
/* mode: se0 = 2, j = 1, k = 0*/
/* Voltage: if test TestJK item & hs speed, Voltage: 0 = 0.4V, 1 = 0.8V */
//enum DPHY_TESTMODE {TESTK, TESTJ, SE0_NAK};
//enum USBSPEED {HS, FS};
//enum testitem {SE0, FS_TESTJ, FS_TESTK, HS_TESTJ, HS_TESTK, HS_CHIRPJ, HS_CHIRPK};
void usb_force_dphy_testmode(unsigned char speed, unsigned char mode, unsigned char Voltage)
{
    unsigned tmp = 0;

    USB_PRINT_INFO3("do test mode item : speed[%d], testmode[%d], Voltage[%d]", speed, mode, Voltage);

    // clear test_pattern_en
    tmp = read_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F6);
    tmp &= ~BIT7;
    write_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F6, tmp);// clear test

    //========
    if (speed == FORCE_PHY_HS)
    {
        // force_xcvrsel = 1,
        // xcvrsel_mode = 2bit 00
        // force_termsel = 1,
        // termsel_mode = 0,
        // force_opmode = 1,
        // opmode_mode =  2bit 01
        //write_uphy_reg_with_page(0, 0xF2, 0x96);// for hs, 400mV

        if (Voltage == 0)
        {
            write_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F2, 0x96);// for hs, 400mV
        }
        else
        {
            write_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F2, 0x9E);// for hs, 800mV
        }


    }
    else
    {
        write_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F2, 0xBE);// fos fs, 3.3V
    }
    write_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F3, 0xBB);

    if (mode == SE0_NAK)
    {
        return;
    }

    //===
    tmp = read_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F6);

    // test_pattern_sel = 1: all 1, 0 = all 0 pattern
    if (mode == TESTJ)
    {
        tmp |= BIT6;
    }
    else
    {
        tmp &= (~BIT6);
    }
    write_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F6, tmp);

    tmp |= BIT7;//[7], start test j, k, test_pattern_en = 1
    write_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_F6, tmp);// start task
}


void usb_phy_testmode(unsigned char testitem)
{
    USB_PRINT_INFO1("usb_phy_testmode [%d] ", testitem);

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

    case HS_CHIRPJ:
        usb_force_dphy_testmode(FORCE_PHY_HS, TESTJ, 1);
        break;
    case HS_CHIRPK:
        usb_force_dphy_testmode(FORCE_PHY_HS, TESTK, 1);
        break;

    }
}


void set_usb_phy_hstx_output_level(uint8_t level)
{
    //level = 4bit, at phy reg page 0, 0xE2[3:0]
    unsigned tmp = 0;
    unsigned reg = 0;

    reg = read_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_E2);
    tmp = reg | (level & 0x0F);
    write_uphy_reg_with_page(UPAGE_0, UPHY_REG_PAGE0_E2, tmp);
}


// in order reduce rom code
#if 0
void usb_phy_reg_dump()
{

// page0 e2
// page1 e1

//[USB]DPHY REG Page0: E0 = e3, 19, 48, 1d, 68, d9, 11, 81
//[USB]DPHY REG Page1: E0 = 25, fa, 24, 83, 48, a, 40, 0
//[USB]DPHY REG Page2: E0 = 0, ff, 0, 0, 15, 81, 53, 48

//[USB]DPHY REG Page0: F0 = fc, 8c, 0, 11, 9b, 15, 0, a
//[USB]DPHY REG Page1: F0 = fc, 8c, 0, 11, bb, 0, 0, 0

    uint8_t DPHY_REG_E0, DPHY_REG_E1, DPHY_REG_E2, DPHY_REG_E3;
    uint8_t DPHY_REG_E4, DPHY_REG_E5, DPHY_REG_E6, DPHY_REG_E7;

    //usb_phy_set_page(0);
    write_usb_phy_page(UPAGE_0);
    DPHY_REG_E0 = read_usb_phy_reg(0xE0);
    DPHY_REG_E1 = read_usb_phy_reg(0xE1);
    DPHY_REG_E2 = read_usb_phy_reg(0xE2);
    DPHY_REG_E3 = read_usb_phy_reg(0xE3);
    DPHY_REG_E4 = read_usb_phy_reg(0xE4);
    DPHY_REG_E5 = read_usb_phy_reg(0xE5);
    DPHY_REG_E6 = read_usb_phy_reg(0xE6);
    DPHY_REG_E7 = read_usb_phy_reg(0xE7);
    USB_PRINT_TRACE8("DPHY REG Page0: E0 = %x, %x, %x, %x, %x, %x, %x, %x", DPHY_REG_E0, DPHY_REG_E1,
                     DPHY_REG_E2, DPHY_REG_E3, DPHY_REG_E4, DPHY_REG_E5, DPHY_REG_E6, DPHY_REG_E7);


    DPHY_REG_E0 = read_usb_phy_reg(0xF0);
    DPHY_REG_E1 = read_usb_phy_reg(0xF1);
    DPHY_REG_E2 = read_usb_phy_reg(0xF2);
    DPHY_REG_E3 = read_usb_phy_reg(0xF3);
    DPHY_REG_E4 = read_usb_phy_reg(0xF4);
    DPHY_REG_E5 = read_usb_phy_reg(0xF5);
    DPHY_REG_E6 = read_usb_phy_reg(0xF6);
    DPHY_REG_E7 = read_usb_phy_reg(0xF7);
    USB_PRINT_TRACE8("DPHY REG Page0: F0 = %x, %x, %x, %x, %x, %x, %x, %x", DPHY_REG_E0, DPHY_REG_E1,
                     DPHY_REG_E2, DPHY_REG_E3, DPHY_REG_E4, DPHY_REG_E5, DPHY_REG_E6, DPHY_REG_E7);


    write_usb_phy_page(UPAGE_1);
    DPHY_REG_E0 = read_usb_phy_reg(0xE0);
    DPHY_REG_E1 = read_usb_phy_reg(0xE1);
    DPHY_REG_E2 = read_usb_phy_reg(0xE2);
    DPHY_REG_E3 = read_usb_phy_reg(0xE3);
    DPHY_REG_E4 = read_usb_phy_reg(0xE4);
    DPHY_REG_E5 = read_usb_phy_reg(0xE5);
    DPHY_REG_E6 = read_usb_phy_reg(0xE6);
    DPHY_REG_E7 = read_usb_phy_reg(0xE7);
    USB_PRINT_TRACE8("DPHY REG Page1: E0 = %x, %x, %x, %x, %x, %x, %x, %x", DPHY_REG_E0, DPHY_REG_E1,
                     DPHY_REG_E2, DPHY_REG_E3, DPHY_REG_E4, DPHY_REG_E5, DPHY_REG_E6, DPHY_REG_E7);

    DPHY_REG_E0 = read_usb_phy_reg(0xF0);
    DPHY_REG_E1 = read_usb_phy_reg(0xF1);
    DPHY_REG_E2 = read_usb_phy_reg(0xF2);
    DPHY_REG_E3 = read_usb_phy_reg(0xF3);
    DPHY_REG_E4 = read_usb_phy_reg(0xF4);
    DPHY_REG_E5 = read_usb_phy_reg(0xF5);
    DPHY_REG_E6 = read_usb_phy_reg(0xF6);
    DPHY_REG_E7 = read_usb_phy_reg(0xF7);
    USB_PRINT_TRACE8("DPHY REG Page1: F0 = %x, %x, %x, %x, %x, %x, %x, %x", DPHY_REG_E0, DPHY_REG_E1,
                     DPHY_REG_E2, DPHY_REG_E3, DPHY_REG_E4, DPHY_REG_E5, DPHY_REG_E6, DPHY_REG_E7);


    write_usb_phy_page(UPAGE_2);
    DPHY_REG_E0 = read_usb_phy_reg(0xE0);
    DPHY_REG_E1 = read_usb_phy_reg(0xE1);
    DPHY_REG_E2 = read_usb_phy_reg(0xE2);
    DPHY_REG_E3 = read_usb_phy_reg(0xE3);
    DPHY_REG_E4 = read_usb_phy_reg(0xE4);
    DPHY_REG_E5 = read_usb_phy_reg(0xE5);
    DPHY_REG_E6 = read_usb_phy_reg(0xE6);
    DPHY_REG_E7 = read_usb_phy_reg(0xE7);
    USB_PRINT_TRACE8("DPHY REG Page2: E0 = %x, %x, %x, %x, %x, %x, %x, %x", DPHY_REG_E0, DPHY_REG_E1,
                     DPHY_REG_E2, DPHY_REG_E3, DPHY_REG_E4, DPHY_REG_E5, DPHY_REG_E6, DPHY_REG_E7);

    write_usb_phy_page(UPAGE_0);
}
#endif
#endif
