/**
*********************************************************************************************************
*               Copyright(c) 2022, Realtek Semiconductor Corporation. All rights reserved.
**********************************************************************************************************
* @file     usb_bc12.c
* @brief    This file provides demo code of bc1.2 detection flow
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
#include "trace.h"
#include "usb_bc12.h"
#include "usb_bc12_api.h"
#include "platform_utils.h"
#include "rtl876x.h"
#include "rtl876x_aon_reg.h"
#include "pcc_reg.h"
#include "indirect_access.h"
#include "rtl876x_aon_reg.h"

static uint8_t g_usb_bc12_type = BC12_TYPE_ADP_ERROR;

/**
  * @brief  power on USB BC1.2 hardware
    * @param
  * @return  void
  */
void usb_poweron_bc12(void)
{
    AON_FAST_REG0X_USB_TYPE reg0x_usb;
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    USB_PRINT_INFO1("usb_poweron_bc12_by_project: before bc12 power: reg0x_usb = %x ", reg0x_usb.d16);
    reg0x_usb.USB_PMUIB_SEL = 0;//[8]
    reg0x_usb.USB_POW_LDO = 1;//[11]
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);

    platform_delay_ms(1);
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    reg0x_usb.UA33PC_EN = 1;//[9]
    reg0x_usb.USB2_ANA_EN = 1;//[10]
    reg0x_usb.USB_POW_BG = 1;//[12]
    reg0x_usb.ISO_LV = 0;//[14]
    reg0x_usb.BY_PASS_ON = 0;//[15]
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);


    platform_delay_ms(1);
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    reg0x_usb.USB_POW_L = 1;//[13], bc12 power
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);


    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    USB_PRINT_INFO1("usb_poweron_bc12_by_project: after bc12 power: reg0x_usb = %x ", reg0x_usb.d16);
    platform_delay_us(200); // typical value is 20usec, maximum is 200usec

}

/**
  * @brief  power off USB BC1.2 hardware
    * @param
  * @return  void
  */
void usb_poweroff_bc12(void)
{
    AON_FAST_REG0X_USB_TYPE reg0x_usb;
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    reg0x_usb.UA33PC_EN = 0;//[9]
    reg0x_usb.USB2_ANA_EN = 0;//[10]
    reg0x_usb.USB_POW_BG = 0;//[12]
    reg0x_usb.USB_POW_L = 0;//[13]
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);
    platform_delay_ms(1);

    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG0X_USB);
    reg0x_usb.USB_POW_LDO = 0;//[11]
    btaon_fast_write(AON_FAST_REG0X_USB, reg0x_usb.d16);
}

/**
  * @brief  translate hardware detection result to mA
  * @param uint8_t type: detection result
    * @return uint16_t current
  */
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

/**
  * @brief  get bc1.2 detection result
  * @param void
  * @return uint8_t type : SDP_0P5A, CDP_1P5A, DCP_1P5A, OTHERS_0P5A
  */
uint8_t get_bc12_hw_result(void)
{
    if (SYSBLKCTRL->u_2E0.BITS_2E0.SDP_OP5A)
    {
        USB_PRINT_INFO0("get_bc12_hw_result:"" SDP_0P5A");
        return (uint8_t)BC12_TYPE_SDP_0P5A;
    }
    else if (SYSBLKCTRL->u_2E0.BITS_2E0.DCP_CDP_1P5A)
    {
        if (SYSBLKCTRL->u_2E0.BITS_2E0.CDP_DET)
        {
            USB_PRINT_INFO0("get_bc12_hw_result:"" CDP_1P5A");
            return (uint8_t)BC12_TYPE_CDP_1P5A;
        }
        if (SYSBLKCTRL->u_2E0.BITS_2E0.DCP_DET)
        {
            USB_PRINT_INFO0("get_bc12_hw_result:"" DCP_1P5A");
            return (uint8_t)BC12_TYPE_DCP_1P5A;
        }
    }
    else if (SYSBLKCTRL->u_2E0.BITS_2E0.OTHERS_OP5A)
    {
        USB_PRINT_INFO0("get_bc12_hw_result:"" OTHERS_0P5A");
        return (uint8_t)BC12_TYPE_OTHERS_USER_DEFINED_0P5A;
    }
    else
    {
        USB_PRINT_INFO0("get_bc12_hw_result:"" 0xFF");
        return 0xFF;// ERROR
    }

    return 0xFF;// ERROR
}

/**
  * @brief bc1.2 hardware detection flow
  * @param void
  * @return detection result
  */
uint8_t do_bc12_hw_det(void)
{
    uint32_t cnt = 0;
    uint8_t result;
    uint16_t max_waittime = 16 + 500 +
                            111; /* DCD_A_MIN_TIME(default 16) + DCD_B_MIN_TIME(default 500) + 111 (ms) */

START_FLOW:
    SYSBLKCTRL->u_2E0.BITS_2E0.BYPASS_DCD_DBNC = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.FW_CTRL_MODE = 0;
    SYSBLKCTRL->u_2E0.BITS_2E0.VBUS_DET = 0;
    SYSBLKCTRL->u_2E0.BITS_2E0.DET_ENABLE = 0;
    platform_delay_us(100); // the maximun delay is 100usec. the minimunm delay is 2 usec after power on
    /* TODO: DCD_B_MIN_TIME is set by user scenario */
    SYSBLKCTRL->u_2E8.BITS_2E8.DCD_B_MIN_TIME = 0x1900;  // default 500ms : 0x3e80
    SYSBLKCTRL->u_2E0.BITS_2E0.VBUS_DET = 1;
    SYSBLKCTRL->u_2E0.BITS_2E0.DET_ENABLE = 1;

    while (!SYSBLKCTRL->u_2E0.BITS_2E0.DET_IS_DONE)
    {
        cnt++;
        platform_delay_ms(1);
        if (cnt >= max_waittime)
        {
            USB_PRINT_INFO0("do_bc12_hw_det:"" bc type detection 900ms timeout");
            break;
        }
    };

DETECT_DONE:
    result = get_bc12_hw_result();
    USB_PRINT_INFO1("bc12 hw resut = %x", result);

    if (result == BC12_TYPE_DCP_1P5A)
    {
        return result;
    }
// disable detection
    SYSBLKCTRL->u_2E0.BITS_2E0.VBUS_DET = 0;
    SYSBLKCTRL->u_2E0.BITS_2E0.DET_ENABLE = 0;
    return result; // detect done,

}

void bc12_close_vbus_det(void)
{
    SYSBLKCTRL->u_2E0.BITS_2E0.VBUS_DET = 0;
    SYSBLKCTRL->u_2E0.BITS_2E0.DET_ENABLE = 0;
}

/**
  * @brief bc1.2 software detection flow
  * @param void
  * @return detection result
  */
uint8_t do_bc12_fw_det(void)
{
    uint8_t result;
    uint32_t bc12_dcd_count = 0;

RESET_REG:
    SYSBLKCTRL->u_2E4.BITS_2E4.IDP_SRC_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.RDM_DOWN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.VDP_SRC_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.IDM_SINK_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.VDM_SRC_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.IDP_SINK_EN_L = 0;

START_FLOW:
    SYSBLKCTRL->u_2E0.BITS_2E0.BYPASS_DCD_DBNC = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.FW_CTRL_MODE  = 1;
    SYSBLKCTRL->u_2E0.BITS_2E0.VBUS_DET = 0;
    SYSBLKCTRL->u_2E0.BITS_2E0.DET_ENABLE = 0;
    platform_delay_us(100); // the maximun delay is 100usec. the minimunm delay is 2 usec after power on
    SYSBLKCTRL->u_2E0.BITS_2E0.VBUS_DET = 1;
    SYSBLKCTRL->u_2E0.BITS_2E0.DET_ENABLE = 1;

//IDLE:
//DCD_A:

    SYSBLKCTRL->u_2E4.BITS_2E4.IDP_SRC_EN_L = 1;
    SYSBLKCTRL->u_2E4.BITS_2E4.RDM_DOWN_L = 1;
    platform_delay_ms(BC12_DCD_DELAY);

    while (bc12_dcd_count != BC12_DCD_B_TIMEOUT)
    {
        if (1 == SYSBLKCTRL->u_2E4.BITS_2E4.VDP_LT_VLOW_L) // check D+<VLGC ??
        {
            //PRI_DET:
            // do PRI_DET  flow
            platform_delay_ms(BC12_DCD_DEBOUNCE_TIME);

            SYSBLKCTRL->u_2E4.BITS_2E4.IDP_SRC_EN_L = 0;
            SYSBLKCTRL->u_2E4.BITS_2E4.RDM_DOWN_L = 0;
            SYSBLKCTRL->u_2E4.BITS_2E4.VDP_SRC_EN_L = 1;
            SYSBLKCTRL->u_2E4.BITS_2E4.IDM_SINK_EN_L = 1;

            platform_delay_ms(BC12_PRI_DET_DELAY);

            if (1 == SYSBLKCTRL->u_2E4.BITS_2E4.VDM_LT_VLOW_L) // check D->VDAT_REF ?
            {
                // got SDP 0.5A type
                USB_PRINT_INFO0("do_bc12_fw_det:""SDP 0.5A");
                result = BC12_TYPE_SDP_0P5A;
            }
            else
            {
                SYSBLKCTRL->u_2E4.BITS_2E4.VDP_SRC_EN_L = 0;
                SYSBLKCTRL->u_2E4.BITS_2E4.IDM_SINK_EN_L = 0;
                platform_delay_ms(BC12_NON_STD_DELAY);

                //WAIT_A:
                // do DCP/CDP 1.5A flow
                platform_delay_ms(BC12_WAIT_DELAY);
                //SECOND_DET:
                USB_PRINT_INFO0("do_bc12_fw_det:""  SECONDARY DET");

                SYSBLKCTRL->u_2E4.BITS_2E4.VDM_SRC_EN_L = 1;
                SYSBLKCTRL->u_2E4.BITS_2E4.IDP_SINK_EN_L = 1;
                platform_delay_ms(BC12_SECOND_DET_DELAY);

                if (1 == SYSBLKCTRL->u_2E4.BITS_2E4.VDM_LT_VLOW_L)  // check D+>VDAT_REF ?
                {
                    // got CDP 1.5A
                    USB_PRINT_INFO0("do_bc12_fw_det:""CDP 1.5A");
                    result = BC12_TYPE_CDP_1P5A;
                }
                else
                {
                    // got DCP 1.5A
                    USB_PRINT_INFO0("do_bc12_fw_det:""DCP 1.5A");
                    result = BC12_TYPE_DCP_1P5A;
                }

            }
            break;
        }
        bc12_dcd_count += 1;
        platform_delay_ms(1);
    }
    if (bc12_dcd_count >= BC12_DCD_B_TIMEOUT)
    {
        USB_PRINT_INFO0("error: do_bc12_fw_det:""other 0.5A");
        result = BC12_TYPE_OTHERS_USER_DEFINED_0P5A;
    }

DETECT_DONE:
    SYSBLKCTRL->u_2E0.BITS_2E0.VBUS_DET = 0;
    SYSBLKCTRL->u_2E0.BITS_2E0.DET_ENABLE = 0;
    platform_delay_ms(2);// t4

    if (result != BC12_TYPE_DCP_1P5A)
    {
        SYSBLKCTRL->u_2E4.BITS_2E4.IDP_SRC_EN_L = 0;
        SYSBLKCTRL->u_2E4.BITS_2E4.RDM_DOWN_L = 0;
        SYSBLKCTRL->u_2E4.BITS_2E4.VDP_SRC_EN_L = 0;
        SYSBLKCTRL->u_2E4.BITS_2E4.IDM_SINK_EN_L = 0;
        SYSBLKCTRL->u_2E4.BITS_2E4.VDM_SRC_EN_L = 0;
        SYSBLKCTRL->u_2E4.BITS_2E4.IDP_SINK_EN_L = 0;
    }

    USB_PRINT_INFO1("do_bc12_fw_det: result:%x", result);

    return result;

}
/**
  * @brief bc1.2 detection main flow
  * @param uint8_t detection_policy, 0: do not detect, 1: using hardware detect flow
  * @param 2: using software detect flow, 3: user defined flow
  * @return detection result
  */
uint8_t usb_bc12_det(uint8_t detection_policy)
{
    uint8_t result = BC12_TYPE_ADP_ERROR;

    switch (detection_policy)
    {
    case DONOT_DETECT:
        result = 0xFF;
        break;

    case DO_HW_DETECT:
        usb_poweron_bc12();
        result = do_bc12_hw_det();

        if ((result == BC12_TYPE_SDP_0P5A) || (result == BC12_TYPE_CDP_1P5A))
        {
            // according to BC1.2 Spec.
            usb_poweroff_bc12();
        }
        if (result == BC12_TYPE_OTHERS_USER_DEFINED_0P5A)
        {
            // Not defined in BC1.2 Spec.
            usb_poweroff_bc12();
        }
        break;

    case DO_FW_DETECT:
        usb_poweron_bc12();
        result = do_bc12_fw_det();

        if ((result == BC12_TYPE_SDP_0P5A) || (result == BC12_TYPE_CDP_1P5A))
        {
            // according to BC1.2 Spec.
            usb_poweroff_bc12();
        }
        if (result == BC12_TYPE_OTHERS_USER_DEFINED_0P5A)
        {
            // Not defined in BC1.2 Spec.
            usb_poweroff_bc12();
        }
        break;

    case DO_USER_DEFINED:
        usb_poweron_bc12();
        // TODO: user defined flow
        usb_poweroff_bc12();
        break;

    default :
        result = BC12_TYPE_ADP_ERROR;

        break;

    }
    USB_PRINT_INFO2("usb_bc12_det: detection_policy = %d, result = %d", detection_policy, result);
    return result;

}


void api_usb_output_vdm_src(void)
{
    SYSBLKCTRL->u_2E4.BITS_2E4.FW_CTRL_MODE = 1;
    SYSBLKCTRL->u_2E4.BITS_2E4.IDP_SRC_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.RDM_DOWN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.VDP_SRC_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.IDM_SINK_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.VDM_SRC_EN_L = 1;
    SYSBLKCTRL->u_2E4.BITS_2E4.IDP_SINK_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.NON_STD_DET_EN_L = 0;
}

void api_usb_output_vdp_src(void)
{
    SYSBLKCTRL->u_2E4.BITS_2E4.FW_CTRL_MODE = 1;
    SYSBLKCTRL->u_2E4.BITS_2E4.IDP_SRC_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.RDM_DOWN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.VDP_SRC_EN_L = 1;
    SYSBLKCTRL->u_2E4.BITS_2E4.IDM_SINK_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.VDM_SRC_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.IDP_SINK_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.NON_STD_DET_EN_L = 0;
}

void api_usb_output_rdm_dwn(void)
{
    SYSBLKCTRL->u_2E4.BITS_2E4.FW_CTRL_MODE = 1;
    SYSBLKCTRL->u_2E4.BITS_2E4.IDP_SRC_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.RDM_DOWN_L = 1;
    SYSBLKCTRL->u_2E4.BITS_2E4.VDP_SRC_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.IDM_SINK_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.VDM_SRC_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.IDP_SINK_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.NON_STD_DET_EN_L = 0;
}

void api_usb_output_idm_snk(void)
{
    SYSBLKCTRL->u_2E4.BITS_2E4.FW_CTRL_MODE = 1;
    SYSBLKCTRL->u_2E4.BITS_2E4.IDP_SRC_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.RDM_DOWN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.VDP_SRC_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.IDM_SINK_EN_L = 1;
    SYSBLKCTRL->u_2E4.BITS_2E4.VDM_SRC_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.IDP_SINK_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.NON_STD_DET_EN_L = 0;
}

void api_usb_output_idp_src(void)
{
    SYSBLKCTRL->u_2E4.BITS_2E4.FW_CTRL_MODE = 1;
    SYSBLKCTRL->u_2E4.BITS_2E4.IDP_SRC_EN_L = 1;
    SYSBLKCTRL->u_2E4.BITS_2E4.RDM_DOWN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.VDP_SRC_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.IDM_SINK_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.VDM_SRC_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.IDP_SINK_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.NON_STD_DET_EN_L = 0;
}

void api_usb_output_idp_snk(void)
{
    SYSBLKCTRL->u_2E4.BITS_2E4.FW_CTRL_MODE = 1;
    SYSBLKCTRL->u_2E4.BITS_2E4.IDP_SRC_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.RDM_DOWN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.VDP_SRC_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.IDM_SINK_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.VDM_SRC_EN_L = 0;
    SYSBLKCTRL->u_2E4.BITS_2E4.IDP_SINK_EN_L = 1;
    SYSBLKCTRL->u_2E4.BITS_2E4.NON_STD_DET_EN_L = 0;
}

uint8_t usb_bc12_type_get(void)
{
    g_usb_bc12_type = usb_bc12_det(DO_FW_DETECT);
    return g_usb_bc12_type;
}

void usb_bc12_power_down(void)
{
    if (g_usb_bc12_type == BC12_TYPE_DCP_1P5A)
    {
        usb_poweroff_bc12();
        g_usb_bc12_type = BC12_TYPE_ADP_ERROR;
    }
    else
    {
        USB_PRINT_WARN1("usb_bc12_power_down, bc12_type %d, it is not DCP", g_usb_bc12_type);
    }
}

