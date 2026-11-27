#include "usb_config.h"
#include "trace.h"
#include "usb_bc12.h"
#include "usb_dbg.h"
#include "platform_utils.h"
#include "rtl876x.h"
#include "rtl876x_aon_reg.h"
#include "usb_bc12_api.h"

#ifdef OTG_IP_EN
#ifdef USB_BC12

static uint8_t s_usb_bc12_type = BC12_TYPE_ADP_ERROR;
#if 0
uint16_t translate_bc12_type_to_ma(uint8_t type)
{
    switch (type)
    {
    case SDP_0P5A:
        return 500;

    case DCP_1P5A:
        return 1500;

    case CDP_1P5A:
        return 1500;

    case OTHERS_0P5A:
        return 500;

    case ADP_ERROR:
        return 100;
    }

    return 100;
}
#endif
uint8_t get_bc12_hw_result(void)
{

    USB_PRINT_TRACE1("get_bc12_hw_result:%x", SYSBLKCTRL->u_2E0.REG_PERION_REG_SOC_CHARGER_DET_A);

    if (SYSBLKCTRL->u_2E0.BITS_2E0.sdp_op5a) // 0p5a, not op5a
    {
        USB_PRINT_TRACE0("get_bc12_hw_result:"" BC12_TYPE_SDP_0P5A");
        return (uint8_t)BC12_TYPE_SDP_0P5A;
    }
    else if (SYSBLKCTRL->u_2E0.BITS_2E0.dcp_cdp_1p5a)
    {
        if (SYSBLKCTRL->u_2E0.BITS_2E0.cdp_det)
        {
            USB_PRINT_TRACE0("get_bc12_hw_result:"" BC12_TYPE_CDP_1P5A");
            return (uint8_t)BC12_TYPE_CDP_1P5A;
        }
        if (SYSBLKCTRL->u_2E0.BITS_2E0.dcp_det)
        {
            USB_PRINT_TRACE0("get_bc12_hw_result:"" BC12_TYPE_DCP_1P5A");
            return (uint8_t)BC12_TYPE_DCP_1P5A;
        }
    }
    else if (SYSBLKCTRL->u_2E0.BITS_2E0.others_op5a)
    {
        USB_PRINT_TRACE0("get_bc12_hw_result:"" BC12_TYPE_OTHERS_USER_DEFINED_0P5A");
        return (uint8_t)BC12_TYPE_OTHERS_USER_DEFINED_0P5A;
    }
    else
    {
        //USB_PRINT_TRACE0("get_bc12_hw_result:"" BC12_TYPE_ADP_ERROR");
        return BC12_TYPE_ADP_ERROR;// ERROR
    }

    return BC12_TYPE_ADP_ERROR;// ERROR
}

uint8_t do_bc12_hw_det(void)
{
    uint32_t cnt = 0;
    uint8_t result;

#if 1
    // for hw detection policy
    AON_FAST_REG_TEST_MODE_TYPE reg_test_mode_4c8 = {.d16 = btaon_fast_read(AON_FAST_REG_TEST_MODE)};
    reg_test_mode_4c8.bypass_non_std_det = 0;// default 0
    btaon_fast_write(AON_FAST_REG_TEST_MODE, reg_test_mode_4c8.d16);

    AON_FAST_REG1X_TEST_MODE_TYPE reg_test_mode_4ca = {.d16 = btaon_fast_read(AON_FAST_REG1X_TEST_MODE)};
    reg_test_mode_4ca .bypass_dcd_dbnc = 0;// default 0
    btaon_fast_write(AON_FAST_REG1X_TEST_MODE, reg_test_mode_4ca.d16);
#endif

    //====================================
    platform_delay_ms(1);
    /* Turn on U11_POW_BC_L */
    //regaon_aa.d16 = btaon_fast_read_safe(AON_FAST_0xAA);
    //regaon_aa.U11_POW_BC_V33 = 1;
    //btaon_fast_write_safe(AON_FAST_0xAA, regaon_aa.d16);

    SYSBLKCTRL->u_2E4.BITS_2E4.fw_ctrl_mode = 0;
    platform_delay_ms(1);
    SYSBLKCTRL->u_2E0.BITS_2E0.det_enable = 1;
    platform_delay_ms(1);
    SYSBLKCTRL->u_2E0.BITS_2E0.vbus_det = 1;


    while (!(SYSBLKCTRL->u_2E0.BITS_2E0.det_is_done))
    {
        cnt++;
        platform_delay_ms(1);
        if (cnt >= 600)
        {
            //USB_PRINT_INFO0("do_bc12_hw_det:"" bc type detection 600ms timeout");

            break;
        }
    };

//detect_done:
    result = get_bc12_hw_result();
    //USB_PRINT_TRACE1("bc12 resut = %x", type);

    SYSBLKCTRL->u_2E0.BITS_2E0.det_enable = 0;
    SYSBLKCTRL->u_2E0.BITS_2E0.vbus_det = 0;

    return result; // detect done,

}


void keep_DCP_state(void)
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

void usb_poweron_bc12(void)
{
    uint16_t fast_aon16;
    fast_aon16 = btaon_fast_read_safe(AON_FAST_REG14X_MBIAS);
    fast_aon16 |= BIT8;
    btaon_fast_write_safe(AON_FAST_REG14X_MBIAS, fast_aon16);

    AON_FAST_0xAA_TYPE regaon_aa;
    regaon_aa.d16 = btaon_fast_read_safe(AON_FAST_0xAA);
    regaon_aa.ISO_UA2USB = 0;
    btaon_fast_write_safe(AON_FAST_0xAA, regaon_aa.d16);

    regaon_aa.d16 = btaon_fast_read_safe(AON_FAST_0xAA);
    regaon_aa.U11_POW_BC_V33 = 1;// new
    regaon_aa.U11_POW_BC_L = 1; //new
    btaon_fast_write_safe(AON_FAST_0xAA, regaon_aa.d16);

    //====================================
    platform_delay_ms(1);

}
void usb_poweroff_bc12(void)
{
    AON_FAST_0xAA_TYPE regaon_aa;

    //AON_FAST_0xAA_TYPE regaon_aa;
    regaon_aa.d16 = btaon_fast_read_safe(AON_FAST_0xAA);
    regaon_aa.ISO_UA2USB = 1;
    btaon_fast_write_safe(AON_FAST_0xAA, regaon_aa.d16);
    /* Turn off U11_POW_BC_L */
    regaon_aa.d16 = btaon_fast_read_safe(AON_FAST_0xAA);
    regaon_aa.U11_POW_BC_L = 0;
    btaon_fast_write_safe(AON_FAST_0xAA, regaon_aa.d16);

    platform_delay_ms(1);

    /* Turn off U11_POW_BC_V33 */
    regaon_aa.d16 = btaon_fast_read_safe(AON_FAST_0xAA);
    regaon_aa.U11_POW_BC_V33 = 0;
    btaon_fast_write_safe(AON_FAST_0xAA, regaon_aa.d16);

    platform_delay_ms(2);// t4

}


uint8_t do_bc12_fw_det(void)
{
    STR_REG_SOC_CHARGER_DET_B charger_det_B;
    uint8_t result = 0;
    uint32_t bc12_dcd_count = 0;

    //Reset reg
    charger_det_B = (STR_REG_SOC_CHARGER_DET_B)HAL_READ32(SYSTEM_REG_BASE,
                                                          REG_SOC_CHARGER_DET_B_OFFSET);
    charger_det_B.b.idm_snk_en = 0;
    charger_det_B.b.idp_snk_en = 0;
    charger_det_B.b.idp_src_en = 0;
    charger_det_B.b.rdm_dwn_en = 0;
    charger_det_B.b.vdm_src_en = 0;
    charger_det_B.b.vdp_src_en = 0;
    HAL_WRITE32(SYSTEM_REG_BASE, REG_SOC_CHARGER_DET_B_OFFSET, charger_det_B.d32);

    //Start flow
    AON_FAST_REG1X_TEST_MODE_TYPE reg_test_mode_4ca = {.d16 = btaon_fast_read(AON_FAST_REG1X_TEST_MODE)};
    reg_test_mode_4ca .bypass_dcd_dbnc = 0;
    btaon_fast_write(AON_FAST_REG1X_TEST_MODE, reg_test_mode_4ca.d16);
    SYSBLKCTRL->u_2E0.BITS_2E0.det_enable = 0;
    SYSBLKCTRL->u_2E0.BITS_2E0.vbus_det = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.fw_ctrl_mode = 1;
    platform_delay_us(100);
    SYSBLKCTRL->u_2E0.BITS_2E0.det_enable = 1;
    SYSBLKCTRL->u_2E0.BITS_2E0.vbus_det = 1;

    // DCD start
    charger_det_B = (STR_REG_SOC_CHARGER_DET_B)HAL_READ32(SYSTEM_REG_BASE,
                                                          REG_SOC_CHARGER_DET_B_OFFSET);
    charger_det_B.b.idp_src_en = 1;
    charger_det_B.b.rdm_dwn_en = 1;
    HAL_WRITE32(SYSTEM_REG_BASE, REG_SOC_CHARGER_DET_B_OFFSET, charger_det_B.d32);
    platform_delay_ms(BC12_DCD_DELAY);//DCD_A delay

    charger_det_B = (STR_REG_SOC_CHARGER_DET_B)HAL_READ32(SYSTEM_REG_BASE,
                                                          REG_SOC_CHARGER_DET_B_OFFSET);
    while (bc12_dcd_count != BC12_DCD_B_TIMEOUT)
    {
        if (1 == charger_det_B.b.VDP_LT_VLOW_L) // check D+<0.8 ??
        {
            charger_det_B = (STR_REG_SOC_CHARGER_DET_B)HAL_READ32(SYSTEM_REG_BASE,
                                                                  REG_SOC_CHARGER_DET_B_OFFSET);
            charger_det_B.b.idp_src_en = 0;
            charger_det_B.b.rdm_dwn_en = 0;
            charger_det_B.b.vdp_src_en = 1;
            charger_det_B.b.idm_snk_en = 1;
            HAL_WRITE32(SYSTEM_REG_BASE, REG_SOC_CHARGER_DET_B_OFFSET, charger_det_B.d32);
            platform_delay_ms(BC12_PRI_DET_DELAY);

            charger_det_B = (STR_REG_SOC_CHARGER_DET_B)HAL_READ32(SYSTEM_REG_BASE,
                                                                  REG_SOC_CHARGER_DET_B_OFFSET);
            if (1 == charger_det_B.b.VDM_LT_VLOW_L) // check D->0.4 ?
            {
                // got SDP 0.5A type
                USB_PRINT_TRACE0("do_bc12_fw_det:""SDP 0.5A");
                result = BC12_TYPE_SDP_0P5A;

            }
            else
            {
                charger_det_B = (STR_REG_SOC_CHARGER_DET_B)HAL_READ32(SYSTEM_REG_BASE,
                                                                      REG_SOC_CHARGER_DET_B_OFFSET);
                charger_det_B.b.vdp_src_en = 0;
                charger_det_B.b.idm_snk_en = 0;
                HAL_WRITE32(SYSTEM_REG_BASE, REG_SOC_CHARGER_DET_B_OFFSET, charger_det_B.d32);
                platform_delay_ms(BC12_NON_STD_DELAY);

                //WAIT_A:
                // do DCP/CDP 1.5A flow
                platform_delay_ms(BC12_WAIT_DELAY);

                //SECOND_DET:
                USB_PRINT_INFO0("do_bc12_fw_det:"" go SECONDARY DET");
                charger_det_B = (STR_REG_SOC_CHARGER_DET_B)HAL_READ32(SYSTEM_REG_BASE,
                                                                      REG_SOC_CHARGER_DET_B_OFFSET);
                charger_det_B.b.vdm_src_en = 1;
                charger_det_B.b.idp_snk_en = 1;
                HAL_WRITE32(SYSTEM_REG_BASE, REG_SOC_CHARGER_DET_B_OFFSET, charger_det_B.d32);
                platform_delay_ms(BC12_SECOND_DET_DELAY);

                charger_det_B = (STR_REG_SOC_CHARGER_DET_B)HAL_READ32(SYSTEM_REG_BASE,
                                                                      REG_SOC_CHARGER_DET_B_OFFSET);
                if (1 == charger_det_B.b.VDM_LT_VLOW_L)
                {
                    // got CDP 1.5A
                    USB_PRINT_TRACE0("do_bc12_fw_det:""CDP 1.5A");// FW?
                    //return CDP_1P5A;
                    result = BC12_TYPE_CDP_1P5A;
                }
                else
                {
                    // got DCP 1.5A
                    USB_PRINT_TRACE0("do_bc12_fw_det:""DCP 1.5A");// HW?
                    //eturn DCP_1P5A;
                    result = BC12_TYPE_DCP_1P5A;
                }

            }
            break;
        }   //if (1 == charger_det_B.b.VDP_LT_VLOW_L) // check D+<0.8 ??
        bc12_dcd_count += 1;
        platform_delay_ms(1);
    }
    if (bc12_dcd_count >= BC12_DCD_B_TIMEOUT)
    {
        // do DOD_B flow
        USB_PRINT_TRACE0("do_bc12_fw_det:""other 0.5A");
        //return OTHERS_0P5A;
        result = BC12_TYPE_OTHERS_USER_DEFINED_0P5A;
    }

    SYSBLKCTRL->u_2E0.BITS_2E0.det_enable = 0;
    SYSBLKCTRL->u_2E0.BITS_2E0.vbus_det = 0;

    //reset all the bc1.2 component after detection done
    charger_det_B = (STR_REG_SOC_CHARGER_DET_B)HAL_READ32(SYSTEM_REG_BASE,
                                                          REG_SOC_CHARGER_DET_B_OFFSET);
    charger_det_B.b.idm_snk_en = 0;
    charger_det_B.b.idp_snk_en = 0;
    charger_det_B.b.idp_src_en = 0;
    charger_det_B.b.rdm_dwn_en = 0;
    charger_det_B.b.vdm_src_en = 0;
    charger_det_B.b.vdp_src_en = 0;
    charger_det_B.b.fw_ctrl_mode = 0;
    HAL_WRITE32(SYSTEM_REG_BASE, REG_SOC_CHARGER_DET_B_OFFSET, charger_det_B.d32);

    USB_PRINT_TRACE1("do_bc12_fw_det: type:%x", result);

    return result;
}

uint8_t usb_bc12_det(uint8_t detection_policy)
{
    uint8_t result;

    switch (detection_policy)
    {
    case DONOT_DETECT:
        result = 0xFF;
        break;

    case DO_HW_DETECT:
        usb_poweron_bc12();
        result = do_bc12_hw_det();
        //usb_poweroff_bc12();
        break;

    case DO_FW_DETECT:
        usb_poweron_bc12();

        result = do_bc12_fw_det();
        break;

    case DO_HW_FW_COMPARE_DETECT:
        usb_poweron_bc12();
        result = do_bc12_hw_det();
        break;

    default :
        result = do_bc12_hw_det();
        break;

    }

    if (result == (uint8_t)BC12_TYPE_DCP_1P5A)
    {
        // do not turn off bc12 ckt for usb bc12 logo test (ex. MQP)
        USB_PRINT_TRACE0(" no turn off bc12 hw");
        if (result == BC12_TYPE_DCP_1P5A)
        {
            keep_DCP_state();
        }
    }
    else
    {
        usb_poweroff_bc12();
    }

    USB_PRINT_WARN2("usb_bc12_det: detection_policy = %d, result = %d", detection_policy, result);
    return result;
}

uint8_t usb_bc12_type_get(void)
{
    s_usb_bc12_type = usb_bc12_det(DO_FW_DETECT);
    return s_usb_bc12_type;
}

void usb_bc12_power_down(void)
{
    if (s_usb_bc12_type == BC12_TYPE_DCP_1P5A)
    {
        usb_poweroff_bc12();
        s_usb_bc12_type = BC12_TYPE_ADP_ERROR;
    }
    else
    {
        USB_PRINT_WARN1("usb_bc12_power_down, bc12_type %d, it is not DCP", s_usb_bc12_type);
    }
}

#endif
#endif
