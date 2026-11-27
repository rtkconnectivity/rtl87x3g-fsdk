/**
*********************************************************************************************************
*               Copyright(c) 2022, Realtek Semiconductor Corporation. All rights reserved.
**********************************************************************************************************
* @file     usb_rtk_power_seq.c
* @brief    usb power sequence demo about power on, power off, suspend, resume
* @details
* @author
* @date     2022-10-20
* @version  v1.0
*********************************************************************************************************
*/

/*============================================================================*
 *                              Header Files
 *============================================================================*/
#include "usb_config.h"
#include "rtl876x.h"
#include "trace.h"
#include "utils.h"
#include "usb_rtk_power_seq.h"
#include "usb_addon_reg.h"
#include "address_map.h"
#include "pcc_reg.h"
#include "dwc_otg_regs.h"
#include "rtl876x_aon_reg.h"
#include "usb_phy_io.h"
#include "rtl876x_aon_reg.h"
#include "indirect_access.h"
#include "platform_reg.h"
#include "efuse_table.h"
#include "usb_phy_reg_def.h"

#define PHY_REG_NUM 32
#define USB_PHY_XTAL_40M 1

extern void update_usb_phy_parameters_asic(void);
extern void update_usb_phy_parameters_fpga(void);

#ifdef USB_PHY_XTAL_27M
const uint32_t usb_phy_parameters_27M[PHY_REG_NUM][2] =
{
    {0xE0, 0xE1},  {0xE1, 0x2E},  {0xE2, 0xB5},  {0xE3, 0x8B},  {0xE4, 0x9B},  {0xE5, 0x5D},  {0xE6, 0xCA},  {0xE7, 0x91}, //page0 E0~E7
    {0xF0, 0xFC},  {0xF1, 0x8C},  {0xF2, 0x00},  {0xF3, 0x11},  {0xF4, 0x9B},  {0xF5, 0x00},  {0xF6, 0x00},  {0xF7, 0x0A}, //page0 F0~F7
    {0xE0, 0x25},  {0xE1, 0xEF},  {0xE2, 0x00},  {0xE3, 0x00},  {0xE4, 0x00},  {0xE5, 0x0F},  {0xE6, 0x18},  {0xE7, 0xE3}, //page1 E0~E7
    {0xF0, 0xFC},  {0xF1, 0x8C},  {0xF2, 0x00},  {0xF3, 0x11},  {0xF4, 0xBB},  {0xF5, 0x00},  {0xF6, 0x00},  {0xF7, 0x0A}, //page1 F0~F7
};
#endif

#ifdef USB_PHY_XTAL_40M
const uint32_t usb_phy_parameters_40M[PHY_REG_NUM][2] =
{
    {0xE0, 0xE1},  {0xE1, 0x5F},  {0xE2, 0xB5},  {0xE3, 0x8B},  {0xE4, 0x9B},  {0xE5, 0x5D},  {0xE6, 0xCA},  {0xE7, 0x91}, //page0 E0~E7 0xE1:reg_cmu_pi_bypass = 1, reg_cmu_prediv[1:0] = 2'b01
    {0xF0, 0xFC},  {0xF1, 0x8C},  {0xF2, 0x00},  {0xF3, 0x11},  {0xF4, 0x9B},  {0xF5, 0x00},  {0xF6, 0x00},  {0xF7, 0x0A}, //page0 F0~F7
    {0xE0, 0x25},  {0xE1, 0xEF},  {0xE2, 0x00},  {0xE3, 0x00},  {0xE4, 0x00},  {0xE5, 0x16},  {0xE6, 0x00},  {0xE7, 0x00}, //page1 E0~E7 0xE5:REG_N_SSC[7:0] d'22, 0xE6:REG_F_SSC[12:8], 0xE7:REG_F_SSC[7:0]
    {0xF0, 0xFC},  {0xF1, 0x8C},  {0xF2, 0x00},  {0xF3, 0x11},  {0xF4, 0xBB},  {0xF5, 0x00},  {0xF6, 0x00},  {0xF7, 0x0A}, //page1 F0~F7
};
#endif


#ifdef _IS_USB_ASIC_

void update_usb_phy_parameters_asic(void);
void usb_rtk_disable_usb_power_seq_asic(void);
int usb_rtk_enable_usb_power_seq_asic(uint8_t mode);
void usb_rtk_suspend_sequence_asic(void);
int32_t usb_rtk_resume_sequence_asic(void);

void (*update_usb_phy_parameters)(void) = update_usb_phy_parameters_asic;
void (*usb_rtk_disable_power_seq)(void) = usb_rtk_disable_usb_power_seq_asic;
int (*usb_rtk_enable_power_seq)(uint8_t mode) = usb_rtk_enable_usb_power_seq_asic;
void (*usb_rtk_suspend_sequence)(void) = usb_rtk_suspend_sequence_asic;
int32_t (*usb_rtk_resume_sequence)(void) = usb_rtk_resume_sequence_asic;
#else
void update_usb_phy_parameters_fpga(void);
void (*update_usb_phy_parameters)(void) = update_usb_phy_parameters_fpga;
void usb_rtk_disable_usb_power_seq_fpga(void);
int usb_rtk_enable_usb_power_seq_fpga(uint8_t mode);
void usb_rtk_suspend_sequence_fpga(void);
int32_t usb_rtk_resume_sequence_fpga(void);

void (*usb_rtk_disable_power_seq)(void) = usb_rtk_disable_usb_power_seq_fpga;
int (*usb_rtk_enable_power_seq)(uint8_t mode) = usb_rtk_enable_usb_power_seq_fpga;
void (*usb_rtk_suspend_sequence)(void) = usb_rtk_suspend_sequence_fpga;
int32_t (*usb_rtk_resume_sequence)(void) = usb_rtk_resume_sequence_fpga;
#endif


#ifdef _IS_USB_ASIC_
/**
  * @brief  Update USB PHY parameters .
  * @param   void
  * @return  void
  */
void update_usb_phy_parameters_asic(void)
{
    //USB_PRINT_TRACE0("update usb phy reg");

    USB_REG_PHY_PAGE0_E2_TYPE phyreg_0xe2;
    USB_REG_PHY_PAGE1_E2_TYPE phyreg1_0xe2;
    USB_PRINT_INFO5("update_usb_phy_parameters:0x%x-0x%x-0x%x-0x%x-0x%x",
                    efuse_on_ram->map.usb.calibration_info.d8, efuse_on_ram->map.usb.cal_invalid.d8,
                    efuse_on_ram->map.usb.hs_jk_swing,
                    efuse_on_ram->map.usb.squelch_level, efuse_on_ram->map.usb.vd11_usb);
    USB_PRINT_INFO5("is USB FT K? = %u, USB FT ver = %u, usb_efuse_JK_invalid = %u, usb_efuse_squelch_invalid = %u, usb_efuse_VD11_invalid = %u",
                    efuse_on_ram->map.usb.calibration_info.invalid, efuse_on_ram->map.usb.calibration_info.version,
                    efuse_on_ram->map.usb.cal_invalid.hs_jk_swing,
                    efuse_on_ram->map.usb.cal_invalid.squelch_level, efuse_on_ram->map.usb.cal_invalid.vd11_usb);


    /*20250811 version*/
    write_uphy_reg_with_page(UPAGE_0, USB_REG_PHY_PAGE0_E0, 0x17);
    write_uphy_reg_with_page(UPAGE_0, USB_REG_PHY_PAGE0_E1, 0x2c);
    write_uphy_reg_with_page(UPAGE_0, USB_REG_PHY_PAGE0_E3, 0x83);
    write_uphy_reg_with_page(UPAGE_0, USB_REG_PHY_PAGE0_E2, 0x29);
    write_uphy_reg_with_page(UPAGE_0, USB_REG_PHY_PAGE0_E6, 0xc6);

    if ((efuse_on_ram->map.usb.calibration_info.invalid) == 0)
    {
        if ((efuse_on_ram->map.usb.cal_invalid.hs_jk_swing) == 0)
        {
            phyreg_0xe2.d8 = read_uphy_reg_with_page(UPAGE_0, USB_REG_PHY_PAGE0_E2);
            phyreg_0xe2.REG_SH = efuse_on_ram->map.usb.hs_jk_swing;
            write_uphy_reg_with_page(UPAGE_0, USB_REG_PHY_PAGE0_E2, phyreg_0xe2.d8);
        }
        else
        {
            USB_PRINT_INFO0("usb efuse tx invalid bit is 1");
        }
        if ((efuse_on_ram->map.usb.cal_invalid.squelch_level) == 0)
        {
            phyreg_0xe2.d8 = read_uphy_reg_with_page(UPAGE_0, USB_REG_PHY_PAGE0_E2);
            phyreg_0xe2.REG_SEN_DEV = efuse_on_ram->map.usb.squelch_level;
            write_uphy_reg_with_page(UPAGE_0, USB_REG_PHY_PAGE0_E2, phyreg_0xe2.d8);
        }
        else
        {
            USB_PRINT_INFO0("usb efuse rx invalid bit is 1");
        }
        if ((efuse_on_ram->map.usb.cal_invalid.vd11_usb) == 0)
        {
            phyreg1_0xe2.d8 = read_uphy_reg_with_page(UPAGE_1, USB_REG_PHY_PAGE1_E2);
            phyreg1_0xe2.REG_VLDO = efuse_on_ram->map.usb.vd11_usb;
            write_uphy_reg_with_page(UPAGE_1, USB_REG_PHY_PAGE1_E2, phyreg1_0xe2.d8);
        }
        else
        {
            USB_PRINT_INFO0("usb efuse VD11 invalid bit is 1");
        }
    }
    else
    {
        USB_PRINT_WARN0("update_usb_phy_parameters, efuse invalid bit is 1");
    }
    // check reg
    phyreg_0xe2.d8 = read_uphy_reg_with_page(UPAGE_0, USB_REG_PHY_PAGE0_E2);
    phyreg1_0xe2.d8 = read_uphy_reg_with_page(UPAGE_1, USB_REG_PHY_PAGE1_E2);
    USB_PRINT_TRACE2("usb phy updated: re-check: %x, %x", phyreg_0xe2, phyreg1_0xe2);

}
#else
void update_usb_phy_parameters_fpga(void)
{
#ifdef USB_PHY_XTAL_40M
    for (int add = 0; add < PHY_REG_NUM; add++)
    {
        if (add < PHY_REG_NUM / 2)
        {
            write_uphy_reg_with_page(0, usb_phy_parameters_40M[add][0],
                                     usb_phy_parameters_40M[add][1]);    //PAGE0
        }
        else
        {
            write_uphy_reg_with_page(1, usb_phy_parameters_40M[add][0],
                                     usb_phy_parameters_40M[add][1]);    //PAGE1
        }
    }
#endif
#ifdef USB_PHY_XTAL_27M
    for (int add = 0; add < PHY_REG_NUM; add++)
    {
        if (add < PHY_REG_NUM / 2)
        {
            write_uphy_reg_with_page(0, usb_phy_parameters_27M[add][0],
                                     usb_phy_parameters_27M[add][1]);    //PAGE0
        }
        else
        {
            write_uphy_reg_with_page(1, usb_phy_parameters_27M[add][0],
                                     usb_phy_parameters_27M[add][1]);    //PAGE1
        }
    }
#endif
}
#endif


#ifdef _IS_USB_ASIC_
/**
  * @brief  Disable USB PHY and MAC. for ASIC
  * @param   void
  * @return  void
  */
void usb_rtk_disable_usb_power_seq_asic(void)
{
    USB_ADDON_REG_AOCR_TYPE reg_aocr;
    AON_FAST_REG0X_USB_TYPE reg0x_usb;
    AON_FAST_REG1X_CORE_SYS_TYPE reg1x_core_sys;
    AON_FAST_SET_WKEN_MISC_TYPE wk_en;
    AON_FAST_SET_WKPOL_MISC_TYPE wk_pol;

    wk_en.d16 = btaon_fast_read(AON_FAST_SET_WKEN_MISC);
    wk_en.USB_WKEN = 0;  // disable usb wakeup
    btaon_fast_write(AON_FAST_SET_WKEN_MISC, wk_en.d16);
    wk_pol.d16 = btaon_fast_read(AON_FAST_SET_WKPOL_MISC);
    wk_pol.USB_WKPOL = 1;  // set usb wakeup polarity
    btaon_fast_write(AON_FAST_SET_WKPOL_MISC, wk_pol.d16);

    reg_aocr.d32 = HAL_READ32(USB_OTG_CFG_BASE, USB_ADDON_REG_AOCR);
    reg_aocr.USB_MAC_DPHY_FEN = 0;
    reg_aocr.USB_APHY_RSTN = 0;
    reg_aocr.USB_PHY_FEN = 0;
    HAL_WRITE32(USB_OTG_CFG_BASE, USB_ADDON_REG_AOCR, reg_aocr.d32);

    reg1x_core_sys.d16 = btaon_fast_read(AON_FAST_REG1X_CORE_SYS);
    reg1x_core_sys.r_FEN_USBOTG_vcore2 = 0;
    btaon_fast_write(AON_FAST_REG1X_CORE_SYS, reg1x_core_sys.d16);

    SYSBLKCTRL->u_2D4.BITS_2D4.USB_CLK_EN = 0;
    SYSBLKCTRL->u_2D4.BITS_2D4.USB_CLK_SEL = 0;
    SYSBLKCTRL->u_2D4.BITS_2D4.USB_CLK_SRC_EN = 0;
    SYSBLKCTRL->u_2D4.BITS_2D4.USB_DIV_SEL1 = 0;

    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    reg0x_usb.USB2_ANA_EN = 0;  //[10]
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);
    DWC_UDELAY(5);
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    reg0x_usb.ISO_LV = 1;  //[14]
    reg0x_usb.BY_PASS_ON = 1;  //[15]
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);
    DWC_UDELAY(5);
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    reg0x_usb.USB_POW_LDO = 0;   //[11]
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);
    DWC_UDELAY(5);
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    reg0x_usb.USB_POW_BG = 0;  //[12]
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);
    DWC_UDELAY(5);
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    reg0x_usb.UA33PC_EN = 0;  //[9]
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);
    DWC_UDELAY(5);

    USB_PRINT_INFO0("disable_usb_power_seq:"" power down sequence to disable usb");
}
#else
/**
  * @brief  Disable USB PHY and MAC. for fpga
  * @param   void
  * @return  void
  */
void usb_rtk_disable_usb_power_seq_fpga(void)
{
    USB_ADDON_REG_AOCR_TYPE reg_aocr;
    AON_FAST_REG1X_CORE_SYS_TYPE reg1x_core_sys;

    reg_aocr.d32 = HAL_READ32(USB_OTG_CFG_BASE, USB_ADDON_REG_AOCR);
    reg_aocr.USB_PHY_FEN = 0;
    reg_aocr.USB_MAC_DPHY_FEN = 0;
    HAL_WRITE32(USB_OTG_CFG_BASE, USB_ADDON_REG_AOCR, reg_aocr.d32);

    reg1x_core_sys.d16 = btaon_fast_read(AON_FAST_REG1X_CORE_SYS);
    reg1x_core_sys.r_FEN_USBOTG_vcore2 = 0;
    btaon_fast_write(AON_FAST_REG1X_CORE_SYS, reg1x_core_sys.d16);

    SYSBLKCTRL->u_2D4.BITS_2D4.USB_CLK_EN = 0;
    SYSBLKCTRL->u_2D4.BITS_2D4.USB_CLK_SRC_EN = 0;

    DIRECT_LOG("disable_usb_power_seq:"" power down sequence to disable usb", 0);
}
#endif

#ifdef _IS_USB_ASIC_
/**
  * @brief  Enable USB PHY and MAC. for ASIC
  * @param   void
  * @return  int 1: success, other: fail
  */
int usb_rtk_enable_usb_power_seq_asic(uint8_t mode)
{
    USB_ADDON_REG_AOCR_TYPE reg_aocr;
    AON_FAST_REG0X_USB_TYPE reg0x_usb;
    AON_FAST_REG1X_CORE_SYS_TYPE reg1x_core_sys;
    unsigned int loop_cnt = 0;
    int status = 1;

    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    reg0x_usb.USB_PMUIB_SEL = 0; //[8]
    reg0x_usb.UA33PC_EN = 1;  //[9]
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);
    DWC_UDELAY(5);
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    reg0x_usb.USB_POW_BG = 1;  //[12]
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);
    DWC_UDELAY(5);
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    reg0x_usb.USB_POW_LDO = 1;   //[11]
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);
    DWC_UDELAY(5);
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    reg0x_usb.ISO_LV = 0;  //[14]
    reg0x_usb.BY_PASS_ON = 0;  //[15]
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);
    DWC_UDELAY(5);
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    reg0x_usb.USB2_ANA_EN = 1;  //[10]
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);
    DWC_UDELAY(5);

    SYSBLKCTRL->u_2D4.BITS_2D4.USB_CLK_EN = 1;
    SYSBLKCTRL->u_2D4.BITS_2D4.USB_CLK_SRC_EN = 1;

    reg1x_core_sys.d16 = btaon_fast_read(AON_FAST_REG1X_CORE_SYS);
    reg1x_core_sys.r_FEN_USBOTG_vcore2 = 1;
    btaon_fast_write(AON_FAST_REG1X_CORE_SYS, reg1x_core_sys.d16);
    reg_aocr.d32 = HAL_READ32(USB_OTG_CFG_BASE, USB_ADDON_REG_AOCR);
    reg_aocr.USB_PHY_FEN = 1;
    if (mode == PHY_MODE_HOST)
    {
        reg_aocr.DPPULLDOWN = 1;
        reg_aocr.DMPULLDOWN = 1;
    }
    reg_aocr.USB_APHY_RSTN = 1;
    HAL_WRITE32(USB_OTG_CFG_BASE, USB_ADDON_REG_AOCR, reg_aocr.d32);
    DWC_UDELAY(5);

    do
    {
        reg_aocr.d32 = HAL_READ32(USB_OTG_CFG_BASE, USB_ADDON_REG_AOCR);
        DWC_MDELAY(1);

        loop_cnt++;
        if (loop_cnt >= 1000)
        {
            DIRECT_LOG("usb enable power sequence timeout", 0);
            status = 0;
            break;
        }

    }
    while (reg_aocr.UPLL_CKRDY != 1);

    reg_aocr.d32 = HAL_READ32(USB_OTG_CFG_BASE, USB_ADDON_REG_AOCR);
    reg_aocr.USB_MAC_DPHY_FEN = 1;
    HAL_WRITE32(USB_OTG_CFG_BASE, USB_ADDON_REG_AOCR, reg_aocr.d32);

    DIRECT_LOG("enable_usb_power_seq (ASIC): done", 0);
    return status;
}
#else
/**
  * @brief  Enable USB PHY and MAC for fpga.
  * @param   void
  * @return  int 1: success, other: fail
  */
int usb_rtk_enable_usb_power_seq_fpga(uint8_t mode)
{
//    DBG_DIRECT("debug pcc = %x",SYSBLKCTRL->u_2D4.REG_0x2D4);

    SYSBLKCTRL->u_2D4.BITS_2D4.USB_CLK_EN = 1;
    SYSBLKCTRL->u_2D4.BITS_2D4.USB_CLK_SRC_EN = 1;

    AON_FAST_REG1X_CORE_SYS_TYPE reg1x_core_sys;
    reg1x_core_sys.d16 = btaon_fast_read(AON_FAST_REG1X_CORE_SYS);
    reg1x_core_sys.r_FEN_USBOTG_vcore2 = 1;
    btaon_fast_write(AON_FAST_REG1X_CORE_SYS, reg1x_core_sys.d16);

    USB_ADDON_REG_AOCR_TYPE reg_aocr;
    reg_aocr.d32 = HAL_READ32(USB_OTG_CFG_BASE, USB_ADDON_REG_AOCR);
    reg_aocr.USB_PHY_FEN = 1;
    reg_aocr.USB_MAC_DPHY_FEN = 1;
    reg_aocr.USB_APHY_RSTN = 1;
    HAL_WRITE32(USB_OTG_CFG_BASE, USB_ADDON_REG_AOCR, reg_aocr.d32);

    DIRECT_LOG("enable_usb_power_seq (FPGA): done", 0);
    return 1;
}
#endif

#ifdef _IS_USB_ASIC_
/**
  * @brief  Suspend sequence for ASIC
  * @param   void
  * @return  void
  */
void usb_rtk_suspend_sequence_asic(void)
{
    USB_ADDON_REG_AOCR_TYPE reg_aocr;
    AON_FAST_REG0X_USB_TYPE reg0x_usb;
    AON_FAST_SET_WKEN_MISC_TYPE wk_en;
    AON_FAST_SET_WKPOL_MISC_TYPE wk_pol;

#ifdef _USE_STOP_PCLK_
    pcgcctl_data_t power = {.d32 = 0 };
    {
        power.d32 = 0;
        power.b.stoppclk = 1;
        DWC_MODIFY_REG32(REG_PCGCCTL,  0, power.d32);
    }
#endif


    wk_pol.d16 = btaon_fast_read(AON_FAST_SET_WKPOL_MISC);
    wk_pol.USB_WKPOL = 0;
    btaon_fast_write(AON_FAST_SET_WKPOL_MISC, wk_pol.d16);
    wk_en.d16 = btaon_fast_read(AON_FAST_SET_WKEN_MISC);
    wk_en.USB_WKEN = 1;
    wk_en.ADP_WKEN = 0;
    btaon_fast_write(AON_FAST_SET_WKEN_MISC, wk_en.d16);


    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    reg0x_usb.ISO_LV = 1;  //[14]
    reg0x_usb.BY_PASS_ON = 1;  //[15]
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);
    DWC_UDELAY(5);
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    reg0x_usb.USB_POW_BG = 0;  //[12]
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);
    DWC_UDELAY(5);
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    reg0x_usb.USB_POW_LDO = 0;   //[11]
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);
    DWC_UDELAY(5);

    reg_aocr.d32 = HAL_READ32(USB_OTG_CFG_BASE, USB_ADDON_REG_AOCR);
    reg_aocr.USB_APHY_RSTN = 0;
    HAL_WRITE32(USB_OTG_CFG_BASE, USB_ADDON_REG_AOCR, reg_aocr.d32);

}
#else
/**
  * @brief  Suspend sequence for FPGA
  * @param   void
  * @return  void
  */
void usb_rtk_suspend_sequence_fpga(void)
{
#ifdef _USE_STOP_PCLK_
    pcgcctl_data_t power = {.d32 = 0 };
    {
        power.d32 = 0;
        power.b.stoppclk = 1;
        DWC_MODIFY_REG32(REG_PCGCCTL,  0, power.d32);
    }
#endif
    DIRECT_LOG("suspend_sequence (FPGA): done %x", 1, DWC_READ_REG32(DWC_OTG_PCGCCTL_OFFSET));
}
#endif

#ifdef _IS_USB_ASIC_
/**
  * @brief  Resume sequecne for ASIC
  * @param   void
  * @return  int 1: success, other: fail
  */
int32_t usb_rtk_resume_sequence_asic(void)
{
    USB_ADDON_REG_AOCR_TYPE reg_aocr;
    AON_FAST_REG0X_USB_TYPE reg0x_usb;
    AON_FAST_SET_WKEN_MISC_TYPE wk_en;
    AON_FAST_SET_WKPOL_MISC_TYPE wk_pol;

    unsigned int loop_cnt = 0;
    int status = 0;
    // extern int32_t pm_usb_freq_set(uint32_t required_mhz, uint32_t *actual_mhz);
    // pm_usb_freq_set(240, 0);
#ifdef _USE_STOP_PCLK_
    pcgcctl_data_t power = {.d32 = DWC_READ_REG32(DWC_OTG_PCGCCTL_OFFSET) };
    {
        if (power.b.stoppclk == 0)
        {
            DIRECT_LOG("usb_rtk_resume_sequence_asic, pclk already start, directly return", 0);
            return 0;
        }
        power.d32 = 0;
        power.b.stoppclk = 1;
        DWC_MODIFY_REG32(DWC_OTG_PCGCCTL_OFFSET, power.d32, 0);
    }
#endif

    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    reg0x_usb.USB_POW_BG = 1;  //[12]
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);
    DWC_UDELAY(5);
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    reg0x_usb.USB_POW_LDO = 1;   //[11]
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);
    DWC_UDELAY(5);
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    reg0x_usb.ISO_LV = 0;  //[14]
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);
    DWC_UDELAY(5);
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    reg0x_usb.BY_PASS_ON = 0;  //[15]
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);
    DWC_UDELAY(5);

    reg_aocr.d32 = HAL_READ32(USB_OTG_CFG_BASE, USB_ADDON_REG_AOCR);
    reg_aocr.USB_APHY_RSTN = 1;
    HAL_WRITE32(USB_OTG_CFG_BASE, USB_ADDON_REG_AOCR, reg_aocr.d32);

    do
    {
        reg_aocr.d32 = HAL_READ32(USB_OTG_CFG_BASE, USB_ADDON_REG_AOCR);
        DWC_MDELAY(1);

        loop_cnt++;
        if (loop_cnt >= 1000)
        {
            DIRECT_LOG("usb resume sequence timeout", 0);
            status = 1;
            break;
        }

    }
    while (reg_aocr.UPLL_CKRDY != 1);

    wk_en.d16 = btaon_fast_read(AON_FAST_SET_WKEN_MISC);
    wk_en.USB_WKEN = 0;
    btaon_fast_write(AON_FAST_SET_WKEN_MISC, wk_en.d16);
    wk_pol.d16 = btaon_fast_read(AON_FAST_SET_WKPOL_MISC);
    wk_pol.USB_WKPOL = 1;
    btaon_fast_write(AON_FAST_SET_WKPOL_MISC, wk_pol.d16);

    return status; // success
}

#define USB_RESUME_WAKEUP_BIT       (1 << 4)

int usb_rtk_wakeup_status_clear(void)
{

    return 0;
}

int usb_rtk_wakeup_status_get(void)
{
    USB_PRINT_INFO1("usb_rtk_wakeup_status_get:0x%x",
                    SoC_VENDOR->u_314.BITS_314.RO_AON_WK_REASON_VCORE_RO);
    return (SoC_VENDOR->u_314.BITS_314.RO_AON_WK_REASON_VCORE_RO & USB_RESUME_WAKEUP_BIT);
}

#else
/**
  * @brief  Resume sequecne for FPGA.
  * @param   void
  * @return  int 1: success, other: fail
  */
int usb_rtk_resume_sequence_fpga(void)
{
#ifdef _USE_STOP_PCLK_
    pcgcctl_data_t power = {.d32 = DWC_READ_REG32(DWC_OTG_PCGCCTL_OFFSET) };
    {
        if (power.b.stoppclk == 0)
        {
            DIRECT_LOG("usb_rtk_resume_sequence_fpga, pclk already start, directly return", 0);
            return 1;
        }
        power.d32 = 0;
        power.b.stoppclk = 1;
        DWC_MODIFY_REG32(DWC_OTG_PCGCCTL_OFFSET, power.d32, 0);
    }
#endif
    DIRECT_LOG("resume_sequence (FPGA): done %x", 1, DWC_READ_REG32(DWC_OTG_PCGCCTL_OFFSET));
    return 0; // success
}

#endif

