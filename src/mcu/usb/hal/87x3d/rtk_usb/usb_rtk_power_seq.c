
#include "usb_config.h"
#include "rtl876x.h"
#include "trace.h"
#include "rtl876x_aon_reg.h"
#include "usb_platform.h"// try to merge it
#include "usb_io.h"
#include "usb_rtk_power_seq.h"
#include "usb_phy_reg_def.h"
#ifdef _USB_CONTROL_CHARGER_
#include "adapter.h"
#include "charger.h"
#endif
#include "section.h"


#ifdef _USB_CONTROL_CHARGER_
extern CHARGER_CONFIG charger_cfg;
#endif

extern int usb_power_enable;

#define EFUSE_TOTAL_SIZE                        8192
#define OTP_FT_USB_DATA_SIZE                    10

#define EFUSE_OFFSET_USB_FT                     2048

typedef union _EFUSE
{
    uint8_t d8[EFUSE_TOTAL_SIZE];
} EFUSE;

extern EFUSE otp_ram;

typedef union _OTP_RAM_USB_CALIBRATION_INFO
{
    uint8_t d8[2];
    struct
    {
        uint8_t version;
        uint8_t usb_reg_ibx_trim_index_invalid: 1;
        uint8_t rsvd: 7;
    } __attribute__((packed));
} OTP_RAM_USB_CALIBRATION_INFO;

typedef union _OTP_RAM_FT_USB
{
    uint8_t d8[OTP_FT_USB_DATA_SIZE];
    struct
    {
        uint8_t usb_reg_ibx_trim_index;
        uint8_t rsvd[7];
        OTP_RAM_USB_CALIBRATION_INFO calibration_info;
    } __attribute__((packed));
} OTP_RAM_FT_USB;


#ifdef _USB_CONTROL_CHARGER_
void force_change_adapter_state_when_suspend(void)
{
    ADP_DET_status = ADP_DET_OUT;

    if (charger_cfg.charger_auto_enable)
    {
        charger_deinit();
    }

    if (charger_cfg.discharger_auto_enable)
    {
        discharger_init();
    }
}
void force_change_adapter_state_when_resume(void)
{
    ADP_DET_status = ADP_DET_IN;

    if (charger_cfg.discharger_auto_enable)
    {
        discharger_deinit();
    }
    if (charger_cfg.charger_auto_enable)
    {
        charger_init();
    }
}
#endif

static void write_usb_ibx_trim(uint8_t tune_val)
{
    uint8_t tmp = read_uphy_reg_with_page(UPAGE_1, UPHY_REG_PAGE0_E3) & (~0xF8);
    write_uphy_reg_with_page(UPAGE_1, UPHY_REG_PAGE0_E3, (tmp | ((tune_val << 3) & 0xF8)));
}

void update_usb_phy_parameters(void)
{

    // force update reg from rdc
    write_uphy_reg_with_page(0, UPHY_REG_PAGE0_E0, 0xA1);// manual mode
    write_uphy_reg_with_page(0, UPHY_REG_PAGE0_E2, 0x4F);//reg_cmu_lf_r = 010, reg_cmu_icp = 111
    write_uphy_reg_with_page(0, UPHY_REG_PAGE0_E5, 0xE9);// origin, 1110,1001
    write_uphy_reg_with_page(0, UPHY_REG_PAGE0_F6, 0x01);

    write_uphy_reg_with_page(1, 0xE1, 0xF2);
    write_uphy_reg_with_page(1, 0xE4, 0x42);

    write_uphy_reg_with_page(1, 0xE0, 0x05);
    write_uphy_reg_with_page(1, 0xE0, 0x01);// toggle trigger
    write_uphy_reg_with_page(1, 0xE0, 0x05);// toggle trigger

    OTP_RAM_FT_USB *otp_ft_usb = (OTP_RAM_FT_USB *)((uint8_t *)&otp_ram + EFUSE_OFFSET_USB_FT);
    USB_PRINT_INFO3("update_usb_phy_parameters, ibx_trim_index_invalid:0x%x, ibx_trim_index:0x%x, ver:0x%x",
                    otp_ft_usb->calibration_info.usb_reg_ibx_trim_index_invalid, otp_ft_usb->usb_reg_ibx_trim_index,
                    otp_ft_usb->calibration_info.version);
    if (!otp_ft_usb->calibration_info.usb_reg_ibx_trim_index_invalid)
    {
        write_usb_ibx_trim(otp_ft_usb->usb_reg_ibx_trim_index);
    }
}

#if 1
/**
 * power sequence for 8763 to disable usb
 */
RAM_TEXT_SECTION
void usb_rtk_disable_power_seq(void)
{
    uint32_t UsbOtgTemp = 0;

#ifdef _SUPPORT_USB_WAKE_AON_
    AON_FAST_0x15E_TYPE regaon_15e;
    regaon_15e.d16 = btaon_fast_read_safe(AON_FAST_0x15E);
    regaon_15e.USB_WKEN = 0;
    regaon_15e.USB_WKPOL = 1;
    btaon_fast_write_safe(AON_FAST_0x15E, regaon_15e.d16);
#endif

    /* USBOTG_EN = 1 => enable USBOTG */ /* USB OTG Reset */
    UsbOtgTemp = HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF);
    UsbOtgTemp &= ~(BIT_USBOTG_EN(1));
    HAL_OTG_WRITE32(REG_OTG_PWCSEQ_IP_OFF, UsbOtgTemp);

    /* BIT_PORETB_TOP_EN = 1 */
    UsbOtgTemp = HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF);
    UsbOtgTemp &= ~(BIT_PORETB_TOP_EN(1));
    HAL_OTG_WRITE32(REG_OTG_PWCSEQ_IP_OFF, UsbOtgTemp);


    /* USBPHY_EN = 0 */
    UsbOtgTemp = HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF);
    UsbOtgTemp &= ~(BIT_USBPHY_EN(1));
    HAL_OTG_WRITE32(REG_OTG_PWCSEQ_IP_OFF, UsbOtgTemp);

#ifdef _IS_ASIC_

    /* Isolation APHY to DPHY signal. set 1 to iso*/
    AON_FAST_0xAA_TYPE fast_aa_reg;
    fast_aa_reg.d16 = btaon_fast_read(AON_FAST_0xAA);
    fast_aa_reg.ISO_UA2USB = 1;
    btaon_fast_write_safe(AON_FAST_0xAA, fast_aa_reg.d16);

    pf_delay_us(200);
    fast_aa_reg.d16 = btaon_fast_read(AON_FAST_0xAA);
    fast_aa_reg.U11_POW_USB_V33 = 0;//bit[10]
    btaon_fast_write_safe(AON_FAST_0xAA, fast_aa_reg.d16);
    pf_delay_us(400);

#endif
    /* disable usb function */
    HAL_WRITE32(SYSBLKCTRL_REG_BASE, 0x10, HAL_READ32(SYSBLKCTRL_REG_BASE, 0x10) & (~BIT15));

    // disable ocp bus clock
    // 28: ocp bus clock enable when cpu sleep mode
    // 29: ocp bus clock enable when cpu sleep mode
    //HAL_WRITE32(SYSBLKCTRL_REG_BASE, 0x30, HAL_READ32(SYSBLKCTRL_REG_BASE, 0x30) | (~(BIT28 | BIT29)));
    SYSBLKCTRL->u_230.BITS_230.BIT_SOC_ACTCK_USB_EN = 0;
    SYSBLKCTRL->u_230.BITS_230.BIT_SOC_SLPCK_USB_EN = 0;



#ifdef _IS_ASIC_
    // r_pdn33, bbpro3 new
    uint16_t fast_aon16;
    fast_aon16 = btaon_fast_read_safe(AON_FAST_REG14X_MBIAS);
    fast_aon16 &= (~BIT8);
    btaon_fast_write_safe(AON_FAST_REG14X_MBIAS, fast_aon16);
#endif

    //usb_power_enable = 0;
    //USB_PRINT_INFO0("disable_usb_power_seq:"" power down sequence to disable usb");
    return;

}

#endif



#if 1
/**
 * power sequence for 8763 to enable usb ip
 * if usb phy clock ready, enable usb phy and return TRUE
 * if usb phy clock NOT ready return FALSE
 */
int usb_rtk_enable_power_seq(unsigned char speed)
{
    uint32_t UsbOtgTemp = 0;

    // after bbpro3, usb DPHY core power 0.9V, enabled by system
    // usb APHY 1V power, enabled by system
    // usb driver just enable USB 3.3V LDO
//#ifdef _IS_ASIC_



#if 1
    // remove to kellan' PMC modue
    // enable APHY 3.3V
    //HAL_WRITE32(SYSTEM_REG_BASE, AON_RG3X, HAL_READ32(SYSTEM_REG_BASE,
    //                                                  AON_RG3X) | (BIT6));//AON_LDOUSB_POW_LDO
    //HAL_WRITE32(SYSTEM_REG_BASE, AON_RG2X, HAL_READ32(SYSTEM_REG_BASE,
    //                                                  AON_RG2X) | (BIT18));//AON_LDOUSB_POW_BIAS
    pf_delay(2);//  check


    // r_pdn33, bbpro3 new
    uint16_t fast_aon16;
    fast_aon16 = btaon_fast_read_safe(AON_FAST_REG14X_MBIAS);
    fast_aon16 |= BIT8;
    btaon_fast_write_safe(AON_FAST_REG14X_MBIAS, fast_aon16);
    pf_delay(10);//  check
#endif
//#endif
    /* ocp clock */
    // 28: ocp bus clock enable when cpu active mode
    // 29: ocp bus clock enable when cpu sleep mode
    SYSBLKCTRL->u_230.BITS_230.BIT_SOC_ACTCK_USB_EN = 1;
    SYSBLKCTRL->u_230.BITS_230.BIT_SOC_SLPCK_USB_EN = 1;

    // kevin
    /* disable usb function */
    AON_FAST_REG3X_CORE_SYS_TYPE regaon_702;
    regaon_702.d16 = btaon_fast_read_safe(AON_FAST_REG3X_CORE_SYS);
    regaon_702.r_FEN_USB = 0;
    btaon_fast_write_safe(AON_FAST_REG3X_CORE_SYS, regaon_702.d16);

    // bbpro3 test chip reg check ok
    /* enable usb function */

    regaon_702.d16 = btaon_fast_read_safe(AON_FAST_REG3X_CORE_SYS);
    regaon_702.r_FEN_USB = 1;
    btaon_fast_write_safe(AON_FAST_REG3X_CORE_SYS, regaon_702.d16);


    pf_delay_us(5);
//#ifdef _IS_ASIC_

    AON_FAST_0xAA_TYPE regaon_aa;
    regaon_aa.d16 = btaon_fast_read_safe(AON_FAST_0xAA);
    regaon_aa.U11_POW_USB_V33 = 1;// bit10,, usb11, UA33PC_EN.
    btaon_fast_write_safe(AON_FAST_0xAA, regaon_aa.d16);

    pf_delay(1);

    /* USBPHY_EN = 1 */
    UsbOtgTemp = HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF);
    UsbOtgTemp |= BIT_USBPHY_EN(1);//por_n
    HAL_OTG_WRITE32(REG_OTG_PWCSEQ_IP_OFF, UsbOtgTemp);

    /* BIT_PORETB_TOP_EN = 1 */ /* dessert APHY & DPHY reset*/
    UsbOtgTemp = HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF);
    UsbOtgTemp |= BIT_PORETB_TOP_EN(1);
    HAL_OTG_WRITE32(REG_OTG_PWCSEQ_IP_OFF, UsbOtgTemp);

    /* ISO_UA2USB */
    pf_delay_us(40);// spec 4u, must
    regaon_aa.d16 = btaon_fast_read_safe(AON_FAST_0xAA);
    regaon_aa.ISO_UA2USB = 0;//[14]
    btaon_fast_write_safe(AON_FAST_0xAA, regaon_aa.d16);
//#endif

#ifdef _IS_ASIC_
    /* Wait UPLL_CKRDY */ /* BB3: USB PHY clock ready */
    uint16_t cnt = 0;
    while (!(HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF) & BIT_UPLL_CKRDY(1)))
    {
        //USB_PRINT_TRACE1("(HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF) = 0x%x",
        //               (HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF) ));
        cnt++;
        pf_delay(1);
        if (cnt >= 1000)
        {
            //disable_usb_power_seq();
            //extern void (*func_ptr_usb_powerdown_seq)(void);
            usb_rtk_disable_power_seq();
            USB_PRINT_TRACE0("usb_rtk_enable_power_seq:  power seq fail");

            return 1;

        }
    };
#endif



    /* USBOTG_EN = 1 => enable USBOTG */ /* USB OTG Reset */
    // reset DPHY only !!!!!!!!!! not reset OTG REG
    // DPHY  port name: RESET,
    // will not reset DPHY reg
    UsbOtgTemp = HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF);
    UsbOtgTemp |= BIT_USBOTG_EN(1);
    HAL_OTG_WRITE32(REG_OTG_PWCSEQ_IP_OFF, UsbOtgTemp);


    USB_PRINT_TRACE1("usb_rtk_enable_power_seq: power on sequence to enable end: speed (%x)", speed);

    return 0;
}

#endif

RAM_TEXT_SECTION
void usb_rtk_suspend_sequence(void)
{

#if 1
    USB_PRINT_INFO0("usb_rtk_suspend_sequence: ");

    uint32_t sie_reg;
    //stop pclk
    sie_reg = HAL_OTG_READ32(0x00e00);
    sie_reg = sie_reg | (BIT0);
    HAL_OTG_WRITE32(0x00e00, sie_reg);


#ifdef _SUPPORT_USB_WAKE_AON_
    // allow usb wakeup aon,
    // TODO:
    USB_PRINT_WARN0("usb_rtk_suspend_sequence: suspend sequence set aon usb wakeup enable");
    AON_FAST_0x15E_TYPE regaon_15e;
    regaon_15e.d16 = btaon_fast_read_safe(AON_FAST_0x15E);
    regaon_15e.USB_WKEN = 1;
    regaon_15e.USB_WKPOL = 0;
    btaon_fast_write_safe(AON_FAST_0x15E, regaon_15e.d16);
#endif

    USB_PRINT_WARN0("usb_rtk_suspend_sequence: suspend sequence set reset phy");

    /* Isolation APHY to DPHY signal. set 1 to iso*/
    AON_FAST_0xAA_TYPE fast_aa_reg;
    fast_aa_reg.d16 = btaon_fast_read(AON_FAST_0xAA);
    fast_aa_reg.ISO_UA2USB = 1;
    btaon_fast_write_safe(AON_FAST_0xAA, fast_aa_reg.d16);
    pf_delay_us(200);

    uint32_t UsbOtgTemp = 0;

    /* BIT_PORETB_TOP_EN = 0,  to reset APHY */
    UsbOtgTemp = HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF);
    UsbOtgTemp &= BIT_INVC_PORETB_TOP_EN;//[11]=0,
    HAL_OTG_WRITE32(REG_OTG_PWCSEQ_IP_OFF, UsbOtgTemp);
    platform_delay_us(2);

    //SYSBLKCTRL->u_230.BITS_230.BIT_SOC_ACTCK_USB_EN = 0;  <<<< bug bug bug ??
    // force_change_adapter_state_when_suspend();
}

RAM_TEXT_SECTION
int32_t usb_rtk_resume_sequence(void)
{

    USB_PRINT_INFO0("usb_rtk_resume_sequence: resume sequence in");
    SYSBLKCTRL->u_230.BITS_230.BIT_SOC_ACTCK_USB_EN = 1;
    SYSBLKCTRL->u_230.BITS_230.BIT_SOC_SLPCK_USB_EN = 1;

    uint32_t UsbOtgTemp = 0;
    uint32_t sie_reg;

    // clear stop pclk
    sie_reg = HAL_OTG_READ32(0x00e00);
    sie_reg = sie_reg & (~BIT0);
    HAL_OTG_WRITE32(0x00e00, sie_reg);

    /* BIT_PORETB_TOP_EN = 1 */
    UsbOtgTemp = HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF);
    UsbOtgTemp |= BIT_PORETB_TOP_EN(1);
    HAL_OTG_WRITE32(REG_OTG_PWCSEQ_IP_OFF, UsbOtgTemp);

    platform_delay_us(6);


    /* Isolation APHY to DPHY signal. set 1 to iso*/
    AON_FAST_0xAA_TYPE fast_aa_reg;
    fast_aa_reg.d16 = btaon_fast_read(AON_FAST_0xAA);
    fast_aa_reg.ISO_UA2USB = 0;
    btaon_fast_write_safe(AON_FAST_0xAA, fast_aa_reg.d16);
    pf_delay_us(6);

#ifdef _SUPPORT_USB_WAKE_AON_
    AON_FAST_0x15E_TYPE regaon_15e;
    regaon_15e.d16 = btaon_fast_read_safe(AON_FAST_0x15E);
    regaon_15e.USB_WKEN = 0;
    regaon_15e.USB_WKPOL = 1;
    btaon_fast_write_safe(AON_FAST_0x15E, regaon_15e.d16);
#endif

    /* Wait UPLL_CKRDY */ /* BB3: USB PHY clock ready */
    uint16_t cnt = 0;
    while (!(HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF) & BIT_UPLL_CKRDY(1)))
    {
        cnt++;
        platform_delay_ms(1);
        if (cnt >= 1000)
        {
            USB_PRINT_ERROR0("usb_rtk_resume_sequence, power seq fail");
//            extern void (*func_ptr_usb_powerdown_seq)(void);
            usb_rtk_disable_power_seq();
            return -1;
        }
    };
    USB_PRINT_INFO0("usb_rtk_resume_sequence: resume sequence finish");

    platform_delay_us(10);

    return 0; // success
}

void register_usb_hw_sequence(void)
{

}

int usb_rtk_wakeup_status_clear(void)
{
    /*clear USB_STS*/
    AON_FAST_0x126_TYPE aon_fast_value_0x126 = {.d16 = btaon_fast_read_safe(AON_FAST_0x126)};
    aon_fast_value_0x126.d16 = (aon_fast_value_0x126.d16 & BIT(6));
    btaon_fast_write_safe(AON_FAST_0x126, aon_fast_value_0x126.d16);

    return 0;
}

int usb_rtk_wakeup_status_get(void)
{
    // debug log, do not remove
    //PATCH_PRINT_INFO0(USB_LOG_3);

    AON_FAST_0x126_TYPE fast_126_reg;
    fast_126_reg.d16 = btaon_fast_read(AON_FAST_0x126); // hope 1

    return fast_126_reg.USB_STS;
}

#endif
