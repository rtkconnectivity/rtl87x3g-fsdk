
#include "usb_config.h"
#include "rtl876x.h"
#include "trace.h"
#include "rtl876x_aon_reg.h"
//#include "indirect_access.h"
#include "usb_platform.h"
#include "usb_io.h"
#include "section.h"

int usb_power_enable;

#define EFUSE_TOTAL_SIZE                        512

typedef union _EFUSE
{
    uint8_t d8[EFUSE_TOTAL_SIZE];
} EFUSE;

extern EFUSE efuse_on_ram;

// https://jira.realtek.com/browse/BTFWHW-4199
#define MAX_LV 11
// {[index, value]}
uint8_t usb_tx_swing_table[MAX_LV][2] = {{0, 0}, {1, 1}, {2, 2}, {3, 4}, {4, 5}, {5, 6}, {6, 7}, {7, 12},
    {8, 13}, {9, 14}, {10, 15}
};

typedef union _efuse_0x46
{
    uint8_t d8;
    struct
    {
        uint8_t USB_Calibration_Version: 7;
        uint8_t USB_Calibration_invalid: 1;// bit 7
    };
} efuse_0x46_s;

typedef union _efuse_0x47
{
    uint8_t d8;
    struct
    {
        uint8_t HS_TESTJK_OP_Calibration_invalid: 1;
        uint8_t revd: 7;// bit 7
    };
} efuse_0x47_s;

typedef union _efuse_0x48
{
    uint8_t d8;
    struct
    {
        uint8_t HS_TESTJK_OP_SWING: 8;
    };
} efuse_0x48_s;

void update_usb_phy_parameters(void)
{

    //USB_PRINT_TRACE0("update usb phy reg");

    uint8_t phyreg_0xe0, phyreg_0xe1, phyreg_0xe2;

    //uint8_t efuse_0x46 = efuse_on_ram.d8[0x46];
    //uint8_t efuse_0x47 = efuse_on_ram.d8[0x47];
    //uint8_t efuse_0x48 = efuse_on_ram.d8[0x48];

    efuse_0x46_s efuse_0x46;
    efuse_0x46.d8 = efuse_on_ram.d8[0x46];
    efuse_0x47_s efuse_0x47;
    efuse_0x47.d8 = efuse_on_ram.d8[0x47];
    efuse_0x48_s efuse_0x48;
    efuse_0x48.d8 = efuse_on_ram.d8[0x48];

    //x = read_uphy_reg_with_page(0, 0xE0);
    //y = read_uphy_reg_with_page(0, 0xE1);
    //z = read_uphy_reg_with_page(0, 0xE2);
    //USB_PRINT_ERROR3("before : %x, %x, %x", x, y, z);

#ifdef CONFIG_SOC_SERIES_RTL8763E
    USB_PRINT_INFO3("update_usb_phy_parameters:0x%x-0x%x-0x%x", efuse_0x46.d8, efuse_0x47.d8,
                    efuse_0x48.d8);
    USB_PRINT_INFO3("is USB FT K? = %u, USB FT ver = %u, usb_efuse_invalid = %u",
                    efuse_0x46.USB_Calibration_invalid,
                    efuse_0x46.USB_Calibration_Version, efuse_0x47.HS_TESTJK_OP_Calibration_invalid);
// c-cut
    write_uphy_reg_with_page(0, 0xE0, 0x24);// 20220505
    write_uphy_reg_with_page(0, 0xE1, 0x2F);// 20220505
    write_uphy_reg_with_page(0, 0xE2, 0x85);// 20220505

    // 20230628
    uint8_t page0_0xE5;
    page0_0xE5 = read_uphy_reg_with_page(0, 0xE5);
    page0_0xE5 = page0_0xE5 | 0x1C; // set bit [4:2] = 3'b111
    write_uphy_reg_with_page(0, 0xE5, page0_0xE5);


    if ((efuse_0x46.USB_Calibration_invalid) == 0)
    {
        if (efuse_0x46.USB_Calibration_Version == 0x00)
        {
            if ((efuse_0x47.HS_TESTJK_OP_Calibration_invalid) == 0)
            {
                phyreg_0xe2 = read_uphy_reg_with_page(0, 0xE2);
                for (int idx = 0; idx < MAX_LV; idx++)
                {
                    // search
                    if (phyreg_0xe2 == usb_tx_swing_table[idx][1])
                    {
                        // get
                        if (idx != (MAX_LV - 1))
                        {
                            // omcrease 1 step
                            phyreg_0xe2 = usb_tx_swing_table[idx + 1][1];
                            break;
                        }
                    }
                }
                phyreg_0xe2 = (efuse_0x48.d8 & 0x0F) | (phyreg_0xe2 & 0xF0);
                write_uphy_reg_with_page(0, 0xE2, phyreg_0xe2);// 20220505
            }
            else
            {
                USB_PRINT_INFO0("usb efuse invalid bit is false (fail)");
            }
        }
        else if (efuse_0x46.USB_Calibration_Version == 0x01)
        {
            // 20230628
            // use FT result
            if ((efuse_0x47.HS_TESTJK_OP_Calibration_invalid) == 0)
            {
                phyreg_0xe2 = read_uphy_reg_with_page(0, 0xE2);
                phyreg_0xe2 = (efuse_0x48.d8 & 0x0F) | (phyreg_0xe2 & 0xF0);
                write_uphy_reg_with_page(0, 0xE2, phyreg_0xe2);// 20220505
            }
            else
            {
                USB_PRINT_INFO0("usb efuse invalid bit is false (fail)");
            }

        }
        else
        {
            USB_PRINT_WARN0("update_usb_phy_parameters, version error ");
        }
    }
    else
    {
        USB_PRINT_WARN0("update_usb_phy_parameters, efuse no K");
    }
    // check reg
    phyreg_0xe0 = read_uphy_reg_with_page(0, 0xE0);
    phyreg_0xe1 = read_uphy_reg_with_page(0, 0xE1);
    phyreg_0xe2 = read_uphy_reg_with_page(0, 0xE2);
    USB_PRINT_TRACE3("usb c-cut phy updated: re-check: %x, %x, %x", phyreg_0xe0, phyreg_0xe1,
                     phyreg_0xe2);
#else
// b-cut
    // force update reg from rdc
    //write_uphy_reg_with_page(0, 0xE0, 0x04);
    write_uphy_reg_with_page(0, 0xE0, 0x34);// 20210630
    write_uphy_reg_with_page(0, 0xE1, 0xAF);// 20210630
    //write_uphy_reg_with_page(0, 0xE2, 0x74);// 20210630
    write_uphy_reg_with_page(0, 0xE2, 0x35);// 20210831
    // check reg
    x = read_uphy_reg_with_page(0, 0xE0);
    y = read_uphy_reg_with_page(0, 0xE1);
    z = read_uphy_reg_with_page(0, 0xE2);
    USB_PRINT_TRACE3("usb b-cut phy updated : %x, %x, %x", x, y, z);

#endif



}

/*
table format: [count, Page, offset, value, ...]
ex. 2 reg update
count = 2,
table = [2, page0, 0xe0, 0xaa, page1, 0xe2, 0xbb]
*/
void update_ft_usb_phy_parameters(uint8_t *table)
{

    USB_PRINT_TRACE0("update ft usb phy reg");

    int loop = 0;
    uint8_t count, page, offset, value;

    count = *table;
    for (loop = 0; loop < count; loop++)
    {
        page = *(table + 1 + (loop * 3) + 0);
        if (page > 2)
        {
            USB_PRINT_ERROR0("update ft usb phy reg, table error");
            break;
        }
        offset = *(table + 1 + (loop * 3) + 1);
        value = *(table + 1 + (loop * 3) + 2);

        write_uphy_reg_with_page(page, offset, value);
    }
}


#if 1
/**
 * power sequence for 8763 to disable usb
 */
RAM_TEXT_SECTION
void usb_rtk_disable_power_seq(void)
{
#if 1
    uint32_t UsbOtgTemp = 0;

    AON_FAST_SET_WKEN_MISC_TYPE set_wken = {.d16 = btaon_fast_read_safe(AON_FAST_SET_WKEN_MISC)};
    set_wken.USB_WKEN = 0;
    btaon_fast_write_safe(AON_FAST_SET_WKEN_MISC, set_wken.d16);
    AON_FAST_SET_WKPOL_MISC_TYPE set_wkpol = {.d16 = btaon_fast_read_safe(AON_FAST_SET_WKPOL_MISC)};
    set_wkpol.USB_WKPOL = 1;
    btaon_fast_write_safe(AON_FAST_SET_WKPOL_MISC, set_wkpol.d16);


    /* USBOTG_EN = 0 => enable USBOTG */ /* USB OTG Reset */
    UsbOtgTemp = HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF);
    UsbOtgTemp &= ~(BIT_USBOTG_EN(1));//[8]
    HAL_OTG_WRITE32(REG_OTG_PWCSEQ_IP_OFF, UsbOtgTemp);


    /* BIT_PORETB_TOP_EN = 0 */
    UsbOtgTemp = HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF);
    UsbOtgTemp &= ~(BIT_PORETB_TOP_EN(1));// UA33PC_EN, //[11]
    HAL_OTG_WRITE32(REG_OTG_PWCSEQ_IP_OFF, UsbOtgTemp);


    /* USBPHY_EN = 0 */
    UsbOtgTemp = HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF);
    UsbOtgTemp &= ~(BIT_USBPHY_EN(1));//[9]
    HAL_OTG_WRITE32(REG_OTG_PWCSEQ_IP_OFF, UsbOtgTemp);
#ifdef _IS_ASIC_
    AON_FAST_REG0X_USB_TYPE regaon_1550;


    // USB analog core power cut enable
    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.USB2_ANA_EN = 0;//[10]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);


    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.ISO_LV = 1;//[14]
    regaon_1550.BY_PASS_ON = 1;//[15]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(5);


    // usb aphy 3.3 to 1.1V ldo enable
    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.USB_POW_LDO = 0;//[11]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(5);



    // usb aphy bandgap
    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.USB_POW_BG = 0;//[12]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(5);



    // usb aphy 3.3V power cut enable
    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.UA33PC_EN = 0;//[9]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(5);


#endif
    /* disable usb function */
    //HAL_WRITE32(SYSBLKCTRL_REG_BASE, 0x10, HAL_READ32(SYSBLKCTRL_REG_BASE, 0x10) & (~BIT15));
    SYSBLKCTRL->u_210.BITS_210.BIT_SOC_USB_EN = 0;
    platform_delay_us(5);

    // disable ocp bus clock
    // 28: ocp bus clock enable when cpu sleep mode
    // 29: ocp bus clock enable when cpu sleep mode
//    HAL_WRITE32(SYSBLKCTRL_REG_BASE, 0x30, HAL_READ32(SYSBLKCTRL_REG_BASE, 0x30) & (~(BIT28 | BIT29)));
    SYSBLKCTRL->u_230.BITS_230.BIT_SOC_ACTCK_USB_EN = 0;
    SYSBLKCTRL->u_230.BITS_230.BIT_SOC_SLPCK_USB_EN = 0;

    usb_power_enable = 0;
    USB_PRINT_INFO0("disable_usb_power_seq:"" power down sequence to disable usb");

#endif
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

    /* enable xtal = 1  */
    // 28: ocp bus clock enable when cpu sleep mode
    // 29: ocp bus clock enable when cpu sleep mode
    SYSBLKCTRL->u_230.BITS_230.BIT_SOC_ACTCK_USB_EN = 1;
    SYSBLKCTRL->u_230.BITS_230.BIT_SOC_SLPCK_USB_EN = 1;

    // POW_EBIAS_AFE, 0x0[3] = 1 // do not turn off in disable usb flow
    //HAL_WRITE32(SYSTEM_REG_BASE, 0x0, HAL_READ32(SYSTEM_REG_BASE, 0x0) | BIT3);
    // remove it, because 5 to 3.3

    platform_delay_us(50);

    /* enable usb function */
    SYSBLKCTRL->u_210.BITS_210.BIT_SOC_USB_EN = 1;
    platform_delay_us(5);

#ifdef _IS_ASIC_
    AON_FAST_REG0X_USB_TYPE regaon_1550;
    // usb aphy 3.3V power cut enable
    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    //regaon_1550.USB_PMUIB_SEL = !speed;//[8] 0: IBX from PMU (fs only), 1 from USB (for hs, fs)
    regaon_1550.USB_PMUIB_SEL =
        0;//[8] 0: IBX from USB, 1 from PMU , bb2 bc12 always USB   , c cut policy
    regaon_1550.UA33PC_EN = 1;//[9]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(5);

    // usb aphy bandgap
    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.USB_POW_BG = 1;//[12]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(5);

    // usb aphy 3.3 to 1.1V ldo enable
    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.USB_POW_LDO = 1;//[11]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(5);

    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.ISO_LV = 0;//[14]
    regaon_1550.BY_PASS_ON = 0;//[15]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(5);

    // USB analog core power cut enable
    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.USB2_ANA_EN = 1;//[10]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(5);


#endif

    /* Wait 1us */
    platform_delay_us(10);

    /* USBPHY_EN = 1 */
    UsbOtgTemp = HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF);
    UsbOtgTemp |= BIT_USBPHY_EN(1);
    HAL_OTG_WRITE32(REG_OTG_PWCSEQ_IP_OFF, UsbOtgTemp);


    /* BIT_PORETB_TOP_EN = 1 */
    UsbOtgTemp = HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF);
    UsbOtgTemp |= BIT_PORETB_TOP_EN(1);
    HAL_OTG_WRITE32(REG_OTG_PWCSEQ_IP_OFF, UsbOtgTemp);


#ifdef _IS_ASIC_
    /* Wait UPLL_CKRDY */ /* BB3: USB PHY clock ready */
    uint16_t cnt = 0;
    while (!(HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF) & BIT_UPLL_CKRDY(1)))
    {
        cnt++;
        platform_delay_ms(1);
        if (cnt >= 1000)
        {
            USB_PRINT_INFO0("usb powwr on seq fail");
            usb_rtk_disable_power_seq();
            return -1;
        }
    };
#endif


    /* USBOTG_EN = 1 => enable USBOTG */ /* USB OTG Reset */
    UsbOtgTemp = HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF);
    UsbOtgTemp |= BIT_USBOTG_EN(1);
    HAL_OTG_WRITE32(REG_OTG_PWCSEQ_IP_OFF, UsbOtgTemp);

    usb_power_enable = 1;
    USB_PRINT_INFO0("enable_usb_power_seq: power on sequence finished");

    return 0; // success

}
#endif

#if 1
RAM_TEXT_SECTION
void usb_rtk_suspend_sequence(void)
{
    // usb suepend sequence binding with suspendn,
    // usb suepend sequence binding with suspendn,
    // usb suepend sequence binding with suspendn,
    // usb suepend sequence binding with suspendn,
    // usb suepend sequence binding with suspendn,


    USB_PRINT_INFO1("usb power seq info: before pow seq = %x", HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF));

    uint32_t UsbOtgTemp = 0;
    uint32_t sie_reg;

    //stop pclk
    sie_reg = HAL_OTG_READ32(0x00e00);
    sie_reg = sie_reg | (BIT0);
    HAL_OTG_WRITE32(0x00e00, sie_reg);

    AON_FAST_SET_WKPOL_MISC_TYPE set_wkpol = {.d16 = btaon_fast_read_safe(AON_FAST_SET_WKPOL_MISC)};
    set_wkpol.USB_WKPOL = 0;
    btaon_fast_write_safe(AON_FAST_SET_WKPOL_MISC, set_wkpol.d16);

    AON_FAST_SET_WKEN_MISC_TYPE set_wken = {.d16 = btaon_fast_read_safe(AON_FAST_SET_WKEN_MISC)};
    set_wken.USB_WKEN = 1;
    btaon_fast_write_safe(AON_FAST_SET_WKEN_MISC, set_wken.d16);

    /* BIT_PORETB_TOP_EN = 0 *//* reset APHY only */
    UsbOtgTemp = HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF);
    UsbOtgTemp &= BIT_INVC_PORETB_TOP_EN;
    HAL_OTG_WRITE32(REG_OTG_PWCSEQ_IP_OFF, UsbOtgTemp);


#ifdef _IS_ASIC_

    AON_FAST_REG0X_USB_TYPE regaon_1550;

    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.ISO_LV = 1;//[14]
    regaon_1550.BY_PASS_ON = 1;//[15]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(5);


    // usb aphy bandgap
    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.USB_POW_BG = 0;//[12]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(5);


    // usb aphy 3.3 to 1.1V ldo enable
    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.USB_POW_LDO = 0;//[11]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(5);





#endif

    /* USBPHY_EN = 1 */ /* POR_N reset A & D PHY*/
    UsbOtgTemp = HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF);
    UsbOtgTemp |= BIT_USBPHY_EN(1);
    HAL_OTG_WRITE32(REG_OTG_PWCSEQ_IP_OFF, UsbOtgTemp);


    /* BIT_PORETB_TOP_EN = 0 *//* reset APHY only */
    UsbOtgTemp = HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF);
    UsbOtgTemp &= BIT_INVC_PORETB_TOP_EN;
    HAL_OTG_WRITE32(REG_OTG_PWCSEQ_IP_OFF, UsbOtgTemp);


    USB_PRINT_INFO1("usb power seq info: after pow seq = %x", HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF));
}


RAM_TEXT_SECTION
int32_t usb_resume_sequence(void)
{

    uint32_t UsbOtgTemp = 0;
    //uint32_t sie_reg;
    //sie_reg = HAL_OTG_READ32(0x00e00);
    //sie_reg = sie_reg & (~BIT0);
    //HAL_OTG_WRITE32(0x00e00, sie_reg);


#ifdef _IS_ASIC_
#ifdef _IS_ASIC_
    AON_FAST_REG0X_USB_TYPE regaon_1550;


    // usb aphy bandgap
    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.USB_POW_BG = 1;//[12]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(10);

    // usb aphy 3.3 to 1.1V ldo enable
    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.USB_POW_LDO = 1;//[11]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(10);

    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.ISO_LV = 0;//[14]
    //regaon_1550.BY_PASS_ON = 0;//[15]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(5);


    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    //regaon_1550.ISO_LV = 0;//[14]
    regaon_1550.BY_PASS_ON = 0;//[15]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(10);





    // USB analog core power cut enable
    //regaon_1550.d16= btaon_fast_read_safe(AON_FAST_REG0X_USB);
    //regaon_1550.USB2_ANA_EN = 1;//[10]
    //btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(5);


    //regaon_1550.d16= btaon_fast_read_safe(AON_FAST_REG0X_USB);
    //regaon_1550.USB_POW_LDO = 1;//[11]
    //btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);


#endif



#endif


    platform_delay_us(10);

    /* USBPHY_EN = 1 */
    UsbOtgTemp = HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF);
    UsbOtgTemp |= BIT_USBPHY_EN(1);
    HAL_OTG_WRITE32(REG_OTG_PWCSEQ_IP_OFF, UsbOtgTemp);


    /* BIT_PORETB_TOP_EN = 1 */
    UsbOtgTemp = HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF);
    UsbOtgTemp |= BIT_PORETB_TOP_EN(1);
    HAL_OTG_WRITE32(REG_OTG_PWCSEQ_IP_OFF, UsbOtgTemp);


    AON_FAST_SET_WKEN_MISC_TYPE set_wken = {.d16 = btaon_fast_read_safe(AON_FAST_SET_WKEN_MISC)};
    set_wken.USB_WKEN = 0;
    btaon_fast_write_safe(AON_FAST_SET_WKEN_MISC, set_wken.d16);
    AON_FAST_SET_WKPOL_MISC_TYPE set_wkpol = {.d16 = btaon_fast_read_safe(AON_FAST_SET_WKPOL_MISC)};
    set_wkpol.USB_WKPOL = 1;
    btaon_fast_write_safe(AON_FAST_SET_WKPOL_MISC, set_wkpol.d16);



    /* Wait 1us */
    platform_delay_us(1);

#ifdef _IS_ASIC_
    /* Wait UPLL_CKRDY */ /* BB3: USB PHY clock ready */
    uint16_t cnt = 0;
    while (!(HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF) & BIT_UPLL_CKRDY(1)))
    {
        cnt++;
        platform_delay_ms(1);
        if (cnt >= 1000)
        {
            USB_PRINT_INFO0("usb resume fail: USB PLL clock NOT Ready");
            usb_rtk_disable_power_seq();
            return -1;
        }
    };
#endif


    USB_PRINT_INFO1("usb power seq: after resume seq = %x", HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF));

    return 0; // success

}



RAM_TEXT_SECTION
int32_t usb_rtk_resume_sequence(void)
{
    uint32_t UsbOtgTemp = 0;
    uint32_t sie_reg;
    sie_reg = HAL_OTG_READ32(0x00e00);
    sie_reg = sie_reg & (~BIT0);
    HAL_OTG_WRITE32(0x00e00, sie_reg);


#ifdef _IS_ASIC_
#ifdef _IS_ASIC_
    platform_delay_us(5);

    /* Turn on POW_LDO_USB  = 1  */
    //btaon_fast_update_safe_8b(0x98, BIT0, BIT0);

    platform_delay_us(5);
    // usb aphy ldo enable
    AON_FAST_REG0X_USB_TYPE regaon_1550;

    // usb aphy 3.3V power cut enable
    //regaon_1550.d16= btaon_fast_read_safe(AON_FAST_REG0X_USB);
    //regaon_1550.UA33PC_EN = 1;//[9]
    //btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(5);


    // usb aphy bandgap
    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.USB_POW_BG = 1;//[12]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(10);

    // usb aphy 3.3 to 1.1V ldo enable
    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.USB_POW_LDO = 1;//[11]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(10);

    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.ISO_LV = 0;//[14]
    //regaon_1550.BY_PASS_ON = 0;//[15]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(5);


    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    //regaon_1550.ISO_LV = 0;//[14]
    regaon_1550.BY_PASS_ON = 0;//[15]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(10);





    // USB analog core power cut enable
    //regaon_1550.d16= btaon_fast_read_safe(AON_FAST_REG0X_USB);
    //regaon_1550.USB2_ANA_EN = 1;//[10]
    //btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
    platform_delay_us(5);


    //regaon_1550.d16= btaon_fast_read_safe(AON_FAST_REG0X_USB);
    //regaon_1550.USB_POW_LDO = 1;//[11]
    //btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);


#endif



#endif


    //platform_delay_us(10);

    /* BIT_PORETB_TOP_EN = 1 */
    UsbOtgTemp = HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF);
    UsbOtgTemp |= BIT_PORETB_TOP_EN(1);
    HAL_OTG_WRITE32(REG_OTG_PWCSEQ_IP_OFF, UsbOtgTemp);

    AON_FAST_SET_WKEN_MISC_TYPE set_wken = {.d16 = btaon_fast_read_safe(AON_FAST_SET_WKEN_MISC)};
    set_wken.USB_WKEN = 0;
    btaon_fast_write_safe(AON_FAST_SET_WKEN_MISC, set_wken.d16);
    AON_FAST_SET_WKPOL_MISC_TYPE set_wkpol = {.d16 = btaon_fast_read_safe(AON_FAST_SET_WKPOL_MISC)};
    set_wkpol.USB_WKPOL = 1;
    btaon_fast_write_safe(AON_FAST_SET_WKPOL_MISC, set_wkpol.d16);

    /* Wait 1us */
    platform_delay_us(1);

#ifdef _IS_ASIC_
    /* Wait UPLL_CKRDY */ /* BB3: USB PHY clock ready */
    uint16_t cnt = 0;
    while (!(HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF) & BIT_UPLL_CKRDY(1)))
    {
        cnt++;
        platform_delay_ms(1);
        if (cnt >= 1000)
        {
            USB_PRINT_INFO0("usb resume fail: USB PLL clock NOT Ready");
            usb_rtk_disable_power_seq();
            return -1;
        }
    };
#endif


    USB_PRINT_INFO1("usb power seq: after resume seq = %x", HAL_OTG_READ32(REG_OTG_PWCSEQ_IP_OFF));

    return 0; // success

}
#endif
