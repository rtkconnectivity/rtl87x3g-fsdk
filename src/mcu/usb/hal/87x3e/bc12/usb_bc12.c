#include "usb_config.h"
#include "trace.h"
//#include "new_io.h"
#include "usb_platform.h"
#include "usb_bc12.h"
#include "platform_utils.h"
#include "rtl876x.h"
#include "rtl876x_aon_reg.h"
#include "usb_bc12_api.h"

#ifdef OTG_IP_EN
#ifdef USB_BC12

//extern USB_INFO usb_info;
static uint8_t s_usb_bc12_type = BC12_TYPE_ADP_ERROR;

void usb_poweron_bc12_by_project(void)
{
#if 0
    AON_FAST_REG0X_USB_TYPE regaon_1550;
    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    USB_PRINT_INFO1("usb_poweron_bc12_by_project: before detection: reg = %x ", regaon_1550.d16);
    regaon_1550.USB_PMUIB_SEL = 0;//[8] 0: IBX from PMU, 1 from USB , bc12 always pmu
    regaon_1550.UA33PC_EN = 1;//[9]
    regaon_1550.USB2_ANA_EN = 1;//[10]
    regaon_1550.USB_POW_BG = 1;//[12]
    regaon_1550.USB_POW_L = 1;//[13]
    regaon_1550.ISO_LV = 0;//[14]
    regaon_1550.BY_PASS_ON = 0;//[15]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
#endif
#if 1
    AON_FAST_REG0X_USB_TYPE regaon_1550;
    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    USB_PRINT_INFO1("usb_poweron_bc12_by_project: before bc12 power: reg1550 = %x ", regaon_1550.d16);
    //regaon_1550.USB_PMUIB_SEL = 1;//[8] 0: IBX from PMU, 1 from USB , bc12 always pmu <== reg BUG
    regaon_1550.USB_PMUIB_SEL = 0;//[8] 0: IBX from USB, 1 from PMU , bb2 bc12 always USB
    regaon_1550.USB_POW_LDO = 1;//[11]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);

    platform_delay_ms(1);
    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.UA33PC_EN = 1;//[9]
    regaon_1550.USB2_ANA_EN = 1;//[10]
    regaon_1550.USB_POW_BG = 1;//[12]
    regaon_1550.ISO_LV = 0;//[14]
    regaon_1550.BY_PASS_ON = 0;//[15]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);


    platform_delay_ms(1);
    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.USB_POW_L = 1;//[13], bc12 power
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);


    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    USB_PRINT_INFO1("usb_poweron_bc12_by_project: after bc12 power: reg1550 = %x ", regaon_1550.d16);
#endif
}

void for_rdc_asic_test(void)
{
    usb_poweron_bc12_by_project();

    SYSBLKCTRL->u_2A8.BITS_2A8.bypass_dcd_dbnc = 1;
    SYSBLKCTRL->u_2A8.BITS_2A8.bypass_non_std_det = 0;
    platform_delay_ms(1);
    SYSBLKCTRL->u_2E4.BITS_2E4.fw_ctrl_mode = 1;// fw mode
    SYSBLKCTRL->u_2E0.BITS_2E0.det_enable = 0;
    SYSBLKCTRL->u_2E0.BITS_2E0.vbus_det = 0;
    platform_delay_ms(1);
    SYSBLKCTRL->u_2E0.BITS_2E0.det_enable = 1;
    SYSBLKCTRL->u_2E0.BITS_2E0.vbus_det = 1;

}


void usb_poweroff_bc12_by_project(void)
{
    AON_FAST_REG0X_USB_TYPE regaon_1550;
    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    //regaon_1550.USB_PMUIB_SEL = 0;//[8] 0: IBX from PMU, 1 from USB
    regaon_1550.USB_PMUIB_SEL = 0;//[8] 0: IBX from USB, 1 from PMU , bb2 bc12 always USB
    regaon_1550.UA33PC_EN = 0;//[9]
    regaon_1550.USB2_ANA_EN = 0;//[10]
    regaon_1550.USB_POW_BG = 0;//[12]
    regaon_1550.USB_POW_L = 0;//[13]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);

    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.USB_POW_LDO = 0;//[11]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
}

uint16_t translate_bc12_type_to_ma(uint8_t type)
{
    switch (type)
    {
    case BC12_TYPE_SDP_0P5A:
        return 500;

    case BC12_TYPE_DCP_1P5A:
        return 1500;

    case BC12_TYPE_CDP_1P5A:
        return 1500;

    case BC12_TYPE_OTHERS_USER_DEFINED_0P5A:
        return 500;

    case BC12_TYPE_ADP_ERROR:
        return 100;


    }

    return 100;

}

uint8_t get_bc12_hw_result(void)
{
    USB_PRINT_TRACE1("get_bc12_hw_result:%x", SYSBLKCTRL->u_2E0.SOC_CHARGER_DET_A);


    if (SYSBLKCTRL->u_2E0.BITS_2E0.sdp_op5a) // 0p5a, not op5a
    {
        //USB_PRINT_TRACE0("get_bc12_hw_result:"" SDP_0P5A");
        return (uint8_t)BC12_TYPE_SDP_0P5A;
    }
    else if (SYSBLKCTRL->u_2E0.BITS_2E0.dcp_cdp_1p5a)
    {
        if (SYSBLKCTRL->u_2E0.BITS_2E0.cdp_det)
        {
            return (uint8_t)BC12_TYPE_CDP_1P5A;
        }
        if (SYSBLKCTRL->u_2E0.BITS_2E0.dcp_det)
        {
            //USB_PRINT_TRACE0("get_bc12_hw_result:"" DCP_1P5A");
            return (uint8_t)BC12_TYPE_DCP_1P5A;
        }

    }
    else if (SYSBLKCTRL->u_2E0.BITS_2E0.others_op5a)
    {
        //USB_PRINT_TRACE0("get_bc12_hw_result:"" OTHERS_0P5A");
        return (uint8_t)BC12_TYPE_OTHERS_USER_DEFINED_0P5A;
    }
    else
    {
        //USB_PRINT_TRACE0("get_bc12_hw_result:"" 0xFF");
        return BC12_TYPE_ADP_ERROR;// ERROR
    }

    return BC12_TYPE_ADP_ERROR;// ERROR
}


uint8_t do_bc12_hw_det(void)
{
    uint32_t cnt = 0;
    uint8_t result;
    //AON_FAST_REG0X_USB_TYPE regaon_1550;

#ifndef _USB_TODO_2_
    if (!(btaon_fast_read_safe_8b(0x44)&BIT0))
    {
        USB_PRINT_ERROR0("do_bc12_hw_det:"" usb adapter power miss");
        return 1;// fail
    }
#endif




    platform_delay_ms(1);
    SYSBLKCTRL->u_2A8.BITS_2A8.bypass_dcd_dbnc = 1;
    SYSBLKCTRL->u_2A8.BITS_2A8.bypass_non_std_det = 0;

    SYSBLKCTRL->u_2E4.BITS_2E4.fw_ctrl_mode = 0;
    SYSBLKCTRL->u_2E0.BITS_2E0.det_enable = 0;
    SYSBLKCTRL->u_2E0.BITS_2E0.vbus_det = 0;
    platform_delay_ms(1);
    SYSBLKCTRL->u_2E0.BITS_2E0.det_enable = 1;
    SYSBLKCTRL->u_2E0.BITS_2E0.vbus_det = 1;

    while (!(SYSBLKCTRL->u_2E0.BITS_2E0.det_is_done))
    {
        cnt++;
        platform_delay_ms(1);
        if (cnt >= 600)
        {
            USB_PRINT_INFO0("do_bc12_hw_det:"" bc type detection 600ms timeout");

            break;
        }
    };

//detect_done:
    result = get_bc12_hw_result();
    USB_PRINT_TRACE1("bc12 hw resut = %x", result);

    SYSBLKCTRL->u_2E0.BITS_2E0.det_enable = 0;
    SYSBLKCTRL->u_2E0.BITS_2E0.vbus_det = 0;




    return result; // detect done,

}

uint8_t do_bc12_fw_det(void)
{
    STR_REG_SOC_CHARGER_DET_B charger_det_B;
    uint8_t result = BC12_TYPE_ADP_ERROR;
    uint32_t bc12_dcd_count = 0;

#ifndef _USB_TODO_2_
    if (!(btaon_fast_read_safe_8b(0x44)&BIT0))
    {
        USB_PRINT_ERROR0("do_bc12_fw_det:"" usb adapter power miss");
        return 0xFF;// fail
    }
#endif

    SYSBLKCTRL->u_2A8.BITS_2A8.bypass_dcd_dbnc = 1;
    SYSBLKCTRL->u_2A8.BITS_2A8.bypass_non_std_det = 0;

    platform_delay_ms(1);

    //SYSBLKCTRL->u_2A8.BITS_2A8.bypass_dcd_dbnc = 1;
    //SYSBLKCTRL->u_2A8.BITS_2A8.bypass_non_std_det = 0;

    SYSBLKCTRL->u_2E4.BITS_2E4.fw_ctrl_mode = 1;// fw mode
    SYSBLKCTRL->u_2E0.BITS_2E0.det_enable = 0;
    SYSBLKCTRL->u_2E0.BITS_2E0.vbus_det = 0;
    platform_delay_ms(1);
    SYSBLKCTRL->u_2E0.BITS_2E0.det_enable = 1;
    SYSBLKCTRL->u_2E0.BITS_2E0.vbus_det = 1;

//IDLE:
//DCD_A:

    charger_det_B = (STR_REG_SOC_CHARGER_DET_B)HAL_READ32(SYSTEM_REG_BASE,
                                                          REG_SOC_CHARGER_DET_B_OFFSET);
    charger_det_B.b.idp_src_en = 1;
    charger_det_B.b.rdm_dwn_en = 1;
    HAL_WRITE32(SYSTEM_REG_BASE, REG_SOC_CHARGER_DET_B_OFFSET, charger_det_B.d32);
    platform_delay_ms(16);
    charger_det_B = (STR_REG_SOC_CHARGER_DET_B)HAL_READ32(SYSTEM_REG_BASE,
                                                          REG_SOC_CHARGER_DET_B_OFFSET);

    while (bc12_dcd_count != BC12_DCD_B_TIMEOUT)
    {
        if (1 == charger_det_B.b.VDP_LT_VLOW_L) // check D+<0.8 ??
        {
            //PRI_DET:
            // do PRI_DET  flow
            charger_det_B = (STR_REG_SOC_CHARGER_DET_B)HAL_READ32(SYSTEM_REG_BASE,
                                                                  REG_SOC_CHARGER_DET_B_OFFSET);
            charger_det_B.b.idp_src_en = 0;
            charger_det_B.b.rdm_dwn_en = 0;
            charger_det_B.b.vdp_src_en = 1;
            charger_det_B.b.idm_snk_en = 1;
            HAL_WRITE32(SYSTEM_REG_BASE, REG_SOC_CHARGER_DET_B_OFFSET, charger_det_B.d32);
            platform_delay_ms(40);

            charger_det_B = (STR_REG_SOC_CHARGER_DET_B)HAL_READ32(SYSTEM_REG_BASE,
                                                                  REG_SOC_CHARGER_DET_B_OFFSET);


            if (1 == charger_det_B.b.VDM_LT_VLOW_L) // check D->0.4 ?
            {
                // got SDP 0.5A type
                //USB_PRINT_INFO1("4. do_bc12_fw_det: charger_det_B = 0x%08x", charger_det_B.d32);
                //            USB_PRINT_TRACE0("do_bc12_fw_det:""SDP 0.5A");

                //return SDP_0P5A;
                result = BC12_TYPE_SDP_0P5A;

            }
            else
            {
                charger_det_B = (STR_REG_SOC_CHARGER_DET_B)HAL_READ32(SYSTEM_REG_BASE,
                                                                      REG_SOC_CHARGER_DET_B_OFFSET);
                //USB_PRINT_INFO1("3. do_bc12_fw_det: charger_det_B = 0x%08x", charger_det_B.d32);
                charger_det_B.b.vdp_src_en = 0;
                charger_det_B.b.idm_snk_en = 0;
                HAL_WRITE32(SYSTEM_REG_BASE, REG_SOC_CHARGER_DET_B_OFFSET, charger_det_B.d32);
                platform_delay_ms(10);

                //WAIT_A:
                // do DCP/CDP 1.5A flow
                platform_delay_ms(20);
                //SECOND_DET:
                USB_PRINT_INFO0("do_bc12_fw_det:"" go SECONDARY DET");
                charger_det_B = (STR_REG_SOC_CHARGER_DET_B)HAL_READ32(SYSTEM_REG_BASE,
                                                                      REG_SOC_CHARGER_DET_B_OFFSET);
                charger_det_B.b.vdm_src_en = 1;
                charger_det_B.b.idp_snk_en = 1;
                HAL_WRITE32(SYSTEM_REG_BASE, REG_SOC_CHARGER_DET_B_OFFSET, charger_det_B.d32);
                platform_delay_ms(40);
                charger_det_B = (STR_REG_SOC_CHARGER_DET_B)HAL_READ32(SYSTEM_REG_BASE,
                                                                      REG_SOC_CHARGER_DET_B_OFFSET);

                //USB_PRINT_INFO1("3.2. do_bc12_fw_det: charger_det_B = 0x%08x", charger_det_B.d32);
                if (1 == charger_det_B.b.VDM_LT_VLOW_L)
                {

                    // got CDP 1.5A

                    //                    USB_PRINT_TRACE0("do_bc12_fw_det:""CDP 1.5A");// FW?

                    //return CDP_1P5A;
                    result = BC12_TYPE_CDP_1P5A;
                }
                else
                {
                    // got DCP 1.5A
                    //                    USB_PRINT_TRACE0("do_bc12_fw_det:""DCP 1.5A");// HW?
                    //eturn DCP_1P5A;
                    result = BC12_TYPE_DCP_1P5A;

                }


                USB_PRINT_TRACE1("do_bc12_fw_det 1:""type:0x%x", result);
            }
            break;
        }
        bc12_dcd_count += 1;
        platform_delay_ms(1);
    }
    if (bc12_dcd_count >= BC12_DCD_B_TIMEOUT)
    {
//DCD_B:
        charger_det_B = (STR_REG_SOC_CHARGER_DET_B)HAL_READ32(SYSTEM_REG_BASE,
                                                              REG_SOC_CHARGER_DET_B_OFFSET);
//                      USB_PRINT_TRACE1("do_bc12_fw_det:"" charger_det_B = 0x%08x",
//                                                       charger_det_B.d32);
        //if(charger_det_B.b.VDP_LT_VLOW_L)
        charger_det_B.b.idp_src_en = 0;
        charger_det_B.b.rdm_dwn_en = 0;
        HAL_WRITE32(SYSTEM_REG_BASE, REG_SOC_CHARGER_DET_B_OFFSET, charger_det_B.d32);

//        USB_PRINT_TRACE0("do_bc12_fw_det:""other 0.5A");

        //return OTHERS_0P5A;
        result = BC12_TYPE_OTHERS_USER_DEFINED_0P5A;

        USB_PRINT_TRACE1("do_bc12_fw_det 2:""type:0x%x", result);
    }

    SYSBLKCTRL->u_2E0.BITS_2E0.det_enable = 0;
    SYSBLKCTRL->u_2E0.BITS_2E0.vbus_det = 0;

#if 0
    regaon_1550.d16 = btaon_fast_read_safe(AON_FAST_REG0X_USB);
    regaon_1550.UA33PC_EN = 0;//[9]
    regaon_1550.USB2_ANA_EN = 0;//[10]
    regaon_1550.USB_POW_BG = 0;//[12]
    regaon_1550.USB_POW_L = 0;//[13]
    btaon_fast_write_safe(AON_FAST_REG0X_USB, regaon_1550.d16);
#endif
    platform_delay_ms(2);// t4

    USB_PRINT_TRACE1("do_bc12_fw_det: result:%x", result);


    return result;

}


void force_DCP_state(void)
{
    STR_REG_SOC_CHARGER_DET_B charger_det_B;

    charger_det_B = (STR_REG_SOC_CHARGER_DET_B)HAL_READ32(SYSTEM_REG_BASE,
                                                          REG_SOC_CHARGER_DET_B_OFFSET);

    charger_det_B.b.fw_ctrl_mode = 1;
    charger_det_B.b.idp_src_en = 0;
    charger_det_B.b.rdm_dwn_en = 0;
    charger_det_B.b.vdp_src_en = 1;
    charger_det_B.b.idm_snk_en = 0;
    charger_det_B.b.vdm_src_en = 0;
    charger_det_B.b.idp_snk_en = 0;
    charger_det_B.b.non_std_det_en = 0;
    HAL_WRITE32(SYSTEM_REG_BASE, REG_SOC_CHARGER_DET_B_OFFSET, charger_det_B.d32);

}

uint8_t usb_bc12_det(uint8_t detection_policy)
{
    uint8_t result;
    //uint8_t result_hw, result_fw;

    switch (detection_policy)
    {
    case DONOT_DETECT:
        result = 0xFF;
        break;

    case DO_HW_DETECT:
        usb_poweron_bc12_by_project();
        result = do_bc12_hw_det();
        usb_poweroff_bc12_by_project();
        break;

    case DO_FW_DETECT:
        usb_poweron_bc12_by_project();
        result = do_bc12_fw_det();
        usb_poweroff_bc12_by_project();
        break;

    case DO_HW_FW_COMPARE_DETECT:
        //USB_PRINT_TRACE0(" HW & FW mixed mode ");
        usb_poweron_bc12_by_project();
        result = do_bc12_fw_det();
        if (/*(result == CDP_1P5A)||*/(result == BC12_TYPE_DCP_1P5A))
        {
            // do not turn off bc12 ckt for usb bc12 logo test (ex. MQP)
            USB_PRINT_TRACE0(" no turn off bc12 hw");
            if (result == BC12_TYPE_DCP_1P5A)
            {
                USB_PRINT_TRACE0("bc12: DCP: force_DCP_state");
                force_DCP_state();
            }
        }
        else
        {
            usb_poweroff_bc12_by_project();
        }
        break;
    default :
        result = 0xFF;
        //usb_poweron_bc12_by_project();
        //result = do_bc12_hw_det();
        //usb_poweroff_bc12_by_project();
        break;

    }
    USB_PRINT_WARN2("usb_bc12_det: detection_policy = %d, result = %d", detection_policy, result);
    return result;

}

void api_usb_output_vdp_src(void)
{
    force_DCP_state();
}

void api_usb_output_vdm_src(void)
{
    STR_REG_SOC_CHARGER_DET_B charger_det_B;

    charger_det_B = (STR_REG_SOC_CHARGER_DET_B)HAL_READ32(SYSTEM_REG_BASE,
                                                          REG_SOC_CHARGER_DET_B_OFFSET);

    charger_det_B.b.fw_ctrl_mode = 1;
    charger_det_B.b.idp_src_en = 0;
    charger_det_B.b.rdm_dwn_en = 0;
    charger_det_B.b.vdp_src_en = 0;
    charger_det_B.b.idm_snk_en = 0;
    charger_det_B.b.vdm_src_en = 1;
    charger_det_B.b.idp_snk_en = 0;
    charger_det_B.b.non_std_det_en = 0;
    HAL_WRITE32(SYSTEM_REG_BASE, REG_SOC_CHARGER_DET_B_OFFSET, charger_det_B.d32);
}

uint8_t usb_bc12_type_get(void)
{
    s_usb_bc12_type = usb_bc12_det(DO_HW_FW_COMPARE_DETECT);
    return s_usb_bc12_type;
}

void usb_bc12_power_down(void)
{
    if (s_usb_bc12_type == BC12_TYPE_DCP_1P5A)
    {
        usb_poweroff_bc12_by_project();
        s_usb_bc12_type = BC12_TYPE_ADP_ERROR;
    }
    else
    {
        USB_PRINT_WARN1("usb_bc12_power_down, bc12_type %d, it is not DCP", s_usb_bc12_type);
    }
}
#endif
#endif
