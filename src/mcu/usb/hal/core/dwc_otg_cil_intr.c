/* ==========================================================================
 * $File: //dwh/usb_iip/dev/software/otg/linux/drivers/dwc_otg_cil_intr.c $
 * $Revision: #37 $
 * $Date: 2013/04/16 $
 * $Change: 2207267 $
 *
 * Synopsys HS OTG Linux Software Driver and documentation (hereinafter,
 * "Software") is an Unsupported proprietary work of Synopsys, Inc. unless
 * otherwise expressly agreed to in writing between Synopsys and you.
 *
 * The Software IS NOT an item of Licensed Software or Licensed Product under
 * any End User Software License Agreement or Agreement for Licensed Product
 * with Synopsys or any supplement thereto. You are permitted to use and
 * redistribute this Software in source and binary forms, with or without
 * modification, provided that redistributions of source code must retain this
 * notice. You may not view, use, disclose, copy or distribute this file or
 * any information contained herein except pursuant to this license grant from
 * Synopsys. If you do not agree with this notice, including the disclaimer
 * below, then you are not authorized to use the Software.
 *
 * THIS SOFTWARE IS BEING DISTRIBUTED BY SYNOPSYS SOLELY ON AN "AS IS" BASIS
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE HEREBY DISCLAIMED. IN NO EVENT SHALL SYNOPSYS BE LIABLE FOR ANY DIRECT,
 * INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH
 * DAMAGE.
 * ========================================================================== */

/** @file
 *
 * The Core Interface Layer provides basic services for accessing and
 * managing the DWC_otg hardware. These services are used by both the
 * Host Controller Driver and the Peripheral Controller Driver.
 *
 * This file contains the Common Interrupt handlers.
 */
#include "usb_config.h"
#include "dwc_os.h"
#include "dwc_otg_regs.h"
#include "dwc_otg_cil.h"
#include "dwc_otg_driver.h"
#include "trace.h"

#ifdef OTG_IP_EN


/** This function will log a debug message
 *
 * @param core_if Programming view of DWC_otg controller.
 */
int32_t dwc_otg_handle_mode_mismatch_intr(dwc_otg_core_if_t *core_if)
{
    gintsts_data_t gintsts;
    USB_PRINT_WARN1("dwc_otg_handle_mode_mismatch_intr:"
                    " Mode Mismatch Interrupt: currently in mode = %d", dwc_otg_mode(core_if));

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.modemismatch = 1;
    DWC_WRITE_REG32(&core_if->core_global_regs->gintsts, gintsts.d32);
    return 1;
}

/**
 * This interrupt indicates that the DWC_otg controller has detected a
 * resume or remote wakeup sequence. If the DWC_otg controller is in
 * low power mode, the handler must brings the controller out of low
 * power mode. The controller automatically begins resume
 * signaling. The handler schedules a time to stop resume signaling.
 */
int32_t dwc_otg_handle_wakeup_detected_intr(dwc_otg_core_if_t *core_if)
{

    gintsts_data_t gintsts;

    USB_PRINT_INFO1("dwc_otg_handle_wakeup_detected_intr:"" lxstate = %d ",
                    core_if->lx_state);

    if (dwc_otg_is_device_mode(core_if))
    {
        dctl_data_t dctl = {.d32 = 0 };
        USB_PRINT_INFO1("dwc_otg_handle_wakeup_detected_intr:"" DSTS=0x%0x",
                        DWC_READ_REG32(&core_if->dev_if->dev_global_regs->dsts));

        if (core_if->lx_state == DWC_OTG_L2)
        {
#ifdef PARTIAL_POWER_DOWN
            if (core_if->hwcfg4.b.power_optimiz)
            {
                pcgcctl_data_t power = {.d32 = 0 };

                power.d32 = DWC_READ_REG32(core_if->pcgcctl);

                USB_PRINT_INFO1("dwc_otg_handle_wakeup_detected_intr:"" PCGCCTL=%0x",
                                power.d32);

                power.b.stoppclk = 0;
                DWC_WRITE_REG32(core_if->pcgcctl, power.d32);

                power.b.pwrclmp = 0;
                DWC_WRITE_REG32(core_if->pcgcctl, power.d32);

                power.b.rstpdwnmodule = 0;
                DWC_WRITE_REG32(core_if->pcgcctl, power.d32);
            }
#endif
            /* Clear the Remote Wakeup Signaling */
            dctl.b.rmtwkupsig = 1;
            DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->
                             dctl, dctl.d32, 0);

            DWC_SPINUNLOCK(core_if->lock);
            if (core_if->pcd_cb && core_if->pcd_cb->resume_wakeup)
            {
#ifdef _BBLITE_FIX_OTG_BUG_STOP_PCLK_

                pcgcctl_data_t power = {.d32 = 0 };
                {
                    power.d32 = 0;
                    power.b.stoppclk = 1;
                    DWC_MODIFY_REG32(core_if->pcgcctl, power.d32, 0);
                }

#endif
                core_if->pcd_cb->resume_wakeup(core_if->pcd_cb->p);
            }
            DWC_SPINLOCK(core_if->lock);
        }

        /** Change to L0 state*/
        core_if->lx_state = DWC_OTG_L0;
    }

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.wkupintr = 1;
    DWC_WRITE_REG32(&core_if->core_global_regs->gintsts, gintsts.d32);
    USB_PRINT_INFO0("dwc_otg_handle_wakeup_detected_intr:"" END");



    return 1;
}

/**
 * This interrupt indicates that the Wakeup Logic has detected a
 * remote wakeup sequence.
 */
int32_t dwc_otg_handle_pwrdn_wakeup_detected_intr(dwc_otg_core_if_t *core_if)
{
    gpwrdn_data_t gpwrdn = {.d32 = 0 };
    USB_PRINT_TRACE0("dwc_otg_handle_pwrdn_wakeup_detected_intr:"" ++");

    if (!core_if->hibernation_suspend)
    {
        USB_PRINT_INFO0("dwc_otg_handle_pwrdn_wakeup_detected_intr:"" Already exited from Hibernation");
        return 1;
    }

    gpwrdn.d32 = DWC_READ_REG32(&core_if->core_global_regs->gpwrdn);
    if (gpwrdn.b.idsts)     // Device Mode
    {
        if ((core_if->power_down == 2)
            && (core_if->hibernation_suspend == 1))
        {
            dwc_otg_device_hibernation_restore(core_if, 0, 0);
        }
    }
    else
    {
        if ((core_if->power_down == 2)
            && (core_if->hibernation_suspend == 1))
        {

        }
    }
    USB_PRINT_TRACE0("dwc_otg_handle_pwrdn_wakeup_detected_intr:"" END");
    return 1;
}

#if !DMA_DESC_ENABLE
int32_t dwc_otg_handle_pwrdn_session_change(dwc_otg_core_if_t *core_if)
{
    gpwrdn_data_t gpwrdn = {.d32 = 0 };
    int32_t otg_cap_param = core_if->core_params->otg_cap;

    USB_PRINT_TRACE0("dwc_otg_handle_pwrdn_session_change:"" ++");

    gpwrdn.d32 = DWC_READ_REG32(&core_if->core_global_regs->gpwrdn);
    if (core_if->power_down == 2)
    {
        if (!core_if->hibernation_suspend)
        {
            USB_PRINT_INFO0("dwc_otg_handle_pwrdn_session_change:"" Already exited from Hibernation");
            return 1;
        }

        if (!(otg_cap_param == DWC_OTG_CAP_PARAM_HNP_SRP_CAPABLE ||
              otg_cap_param == DWC_OTG_CAP_PARAM_SRP_ONLY_CAPABLE) &&
            gpwrdn.b.bsessvld == 0)
        {
            /* Save gpwrdn register for further usage if stschng interrupt */
            core_if->gr_backup->gpwrdn_local =
                DWC_READ_REG32(&core_if->core_global_regs->gpwrdn);
            /*Exit from ISR and wait for stschng interrupt with bsessvld = 1 */
            return 1;
        }

        /* Switch on the voltage to the core */
        gpwrdn.d32 = 0;
        gpwrdn.b.pwrdnswtch = 1;
        DWC_MODIFY_REG32(&core_if->core_global_regs->gpwrdn, gpwrdn.d32, 0);
        DWC_UDELAY(10);

        /* Reset the core */
        gpwrdn.d32 = 0;
        gpwrdn.b.pwrdnrstn = 1;
        DWC_MODIFY_REG32(&core_if->core_global_regs->gpwrdn, gpwrdn.d32, 0);
        DWC_UDELAY(10);

        /* Disable power clamps */
        gpwrdn.d32 = 0;
        gpwrdn.b.pwrdnclmp = 1;
        DWC_MODIFY_REG32(&core_if->core_global_regs->gpwrdn, gpwrdn.d32, 0);

        /* Remove reset the core signal */
        gpwrdn.d32 = 0;
        gpwrdn.b.pwrdnrstn = 1;
        DWC_MODIFY_REG32(&core_if->core_global_regs->gpwrdn, 0, gpwrdn.d32);
        DWC_UDELAY(10);

        /* Disable PMU interrupt */
        gpwrdn.d32 = 0;
        gpwrdn.b.pmuintsel = 1;
        DWC_MODIFY_REG32(&core_if->core_global_regs->gpwrdn, gpwrdn.d32, 0);
        DWC_UDELAY(10);

        /*Indicates that we are exiting from hibernation */
        core_if->hibernation_suspend = 0;

        /* Disable PMU */
        gpwrdn.d32 = 0;
        gpwrdn.b.pmuactv = 1;
        DWC_MODIFY_REG32(&core_if->core_global_regs->gpwrdn, gpwrdn.d32, 0);
        DWC_UDELAY(10);

        core_if->op_state = B_PERIPHERAL;
        dwc_otg_core_init(core_if);
        dwc_otg_enable_global_interrupts(core_if);
        cil_pcd_start(core_if);

        if (otg_cap_param == DWC_OTG_CAP_PARAM_HNP_SRP_CAPABLE ||
            otg_cap_param == DWC_OTG_CAP_PARAM_SRP_ONLY_CAPABLE)
        {
            /*
             * Initiate SRP after initial ADP probe.
             */
#if 0
            dwc_otg_initiate_srp(core_if);
#endif
        }
    }
    else if (core_if->adp_enable && core_if->op_state != A_HOST)
    {
#if 0
        dwc_otg_adp_probe_stop(core_if);
#endif
        //if (DWC_WORKQ_PENDING(core_if->wq_otg))
        //  core_if->stop_adpprb = 1;
        /* Disable Power Down Logic */
        gpwrdn.d32 = 0;
        gpwrdn.b.pmuintsel = 1;
        gpwrdn.b.pmuactv = 1;
        DWC_MODIFY_REG32(&core_if->core_global_regs->
                         gpwrdn, gpwrdn.d32, 0);

        /*
         * Initialize the Core for Device mode.
         */
        core_if->op_state = B_PERIPHERAL;
        cil_pcd_start(core_if);
        dwc_otg_enable_global_interrupts(core_if);
    }
    USB_PRINT_TRACE0("dwc_otg_handle_pwrdn_session_change:"" END");

    return 1;
}
#endif

/** This interrupt indicates that restore command after Hibernation
 * was completed by the core. */
int32_t dwc_otg_handle_restore_done_intr(dwc_otg_core_if_t *core_if)
{
    pcgcctl_data_t pcgcctl;
    USB_PRINT_TRACE0("dwc_otg_handle_restore_done_intr:"" ++");
    //TODO De-assert restore signal. 8.a
    pcgcctl.d32 = DWC_READ_REG32(core_if->pcgcctl);
    if (pcgcctl.b.restoremode == 1)
    {
        gintmsk_data_t gintmsk = {.d32 = 0 };
        /*
         * If restore mode is Remote Wakeup,
         * unmask Remote Wakeup interrupt.
         */
        gintmsk.b.wkupintr = 1;
        DWC_MODIFY_REG32(&core_if->core_global_regs->gintmsk,
                         0, gintmsk.d32);
    }
    USB_PRINT_TRACE0("dwc_otg_handle_restore_done_intr:"" END");

    return 1;
}

/**
 * This interrupt indicates that SUSPEND state has been detected on
 * the USB.
 *
 * For HNP the USB Suspend interrupt signals the change from
 * "a_peripheral" to "a_host".
 *
 * When power management is enabled the core will be put in low power
 * mode.
 */
int32_t dwc_otg_handle_usb_suspend_intr(dwc_otg_core_if_t *core_if)
{
    dsts_data_t dsts;
    gintsts_data_t gintsts;
//    dcfg_data_t dcfg;

    USB_PRINT_TRACE0("dwc_otg_handle_usb_suspend_intr:"" USB SUSPEND");

    if ((core_if->otg_ver == 1) && (core_if->op_state == A_PERIPHERAL))
    {
        core_if->lx_state = DWC_OTG_L2;

        /* Clear interrupt */
        gintsts.d32 = 0;
        gintsts.b.usbsuspend = 1;
        DWC_WRITE_REG32(&core_if->core_global_regs->gintsts, gintsts.d32);
        USB_PRINT_TRACE0("dwc_otg_handle_usb_suspend_intr:"" Clear interrupt");

        return 1;
    }

    if (dwc_otg_is_device_mode(core_if))
    {
        /* Check the Device status register to determine if the Suspend
         * state is active. */
        dsts.d32 = DWC_READ_REG32(&core_if->dev_if->dev_global_regs->dsts);
        USB_PRINT_INFO3("dwc_otg_handle_usb_suspend_intr:"
                        "DSTS=0x%0x, DSTS.Suspend Status=%d, HWCFG4.power Optimize=%d",
                        dsts.d32, dsts.b.suspsts, core_if->hwcfg4.b.power_optimiz);
#ifdef PARTIAL_POWER_DOWN
        /** @todo Add a module parameter for power management. */

        if (dsts.b.suspsts && core_if->hwcfg4.b.power_optimiz)
        {
            pcgcctl_data_t power = {.d32 = 0 };
            USB_PRINT_INFO0("dwc_otg_handle_usb_suspend_intr:"" suspend");
            power.b.pwrclmp = 1;
            DWC_WRITE_REG32(core_if->pcgcctl, power.d32);

            power.b.rstpdwnmodule = 1;
            DWC_MODIFY_REG32(core_if->pcgcctl, 0, power.d32);

            power.b.stoppclk = 1;
            DWC_MODIFY_REG32(core_if->pcgcctl, 0, power.d32);

        }
        else
        {
            USB_PRINT_INFO0("dwc_otg_handle_usb_suspend_intr:"" disconnect?");
        }
#endif
#ifdef _BBLITE_FIX_OTG_BUG_STOP_PCLK_
        // stop pclk = 1
        pcgcctl_data_t power = {.d32 = 0 };
        {
            //DWC_UDELAY(10);
            power.d32 = 0;
            power.b.stoppclk = 1;
            DWC_MODIFY_REG32(core_if->pcgcctl,  0, power.d32);
        }

#endif
        /* PCD callback for suspend. Release the lock inside of callback function */
        cil_pcd_suspend(core_if);

//        if ((core_if->otg_ver == 1) &&
//            (core_if->core_params->otg_cap == DWC_OTG_CAP_PARAM_HNP_SRP_CAPABLE))
//        {
//            gotgctl_data_t gotgctl = {.d32 = 0 };
//            gotgctl.d32 = DWC_READ_REG32(&core_if->core_global_regs->gotgctl);
//            if (gotgctl.b.devhnpen && core_if->otg_ver == 1)
//            {
//                gotgctl_data_t gotgctl = {.d32 = 0 };
//                DWC_MDELAY(5);
//                /**@todo Is the gotgctl.devhnpen cleared
//                 * by a USB Reset? */
//                gotgctl.b.devhnpen = 1;
//                gotgctl.b.hnpreq = 1;
//                DWC_WRITE_REG32(&core_if->core_global_regs->gotgctl, gotgctl.d32);
//            }
//        }
    }

    /* Change to L2(suspend) state */
    core_if->lx_state = DWC_OTG_L2;

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.usbsuspend = 1;
    DWC_WRITE_REG32(&core_if->core_global_regs->gintsts, gintsts.d32);


    USB_PRINT_TRACE0("dwc_otg_handle_usb_suspend_intr:"" END");

    return 1;
}

int32_t dwc_otg_handle_xhib_exit_intr(dwc_otg_core_if_t *core_if)
{
    gpwrdn_data_t gpwrdn = {.d32 = 0 };
    pcgcctl_data_t pcgcctl = {.d32 = 0 };
    gahbcfg_data_t gahbcfg = {.d32 = 0 };
    USB_PRINT_TRACE0("dwc_otg_handle_xhib_exit_intr:"" ++");

    DWC_UDELAY(10);

    /* Program GPIO register while entering to xHib */
    DWC_WRITE_REG32(&core_if->core_global_regs->ggpio, 0x0);

    pcgcctl.d32 = core_if->gr_backup->xhib_pcgcctl;
    pcgcctl.b.extnd_hiber_pwrclmp = 0;
    DWC_WRITE_REG32(core_if->pcgcctl, pcgcctl.d32);
    DWC_UDELAY(10);

    gpwrdn.d32 = core_if->gr_backup->xhib_gpwrdn;
    gpwrdn.b.restore = 1;
    DWC_WRITE_REG32(&core_if->core_global_regs->gpwrdn, gpwrdn.d32);
    DWC_UDELAY(10);

    restore_lpm_i2c_regs(core_if);

    pcgcctl.d32 = core_if->gr_backup->pcgcctl_local & ((uint32_t)0x3FFFF << 14);
    pcgcctl.b.max_xcvrselect = 1;
    pcgcctl.b.ess_reg_restored = 0;
    pcgcctl.b.extnd_hiber_switch = 0;
    pcgcctl.b.extnd_hiber_pwrclmp = 0;
    pcgcctl.b.enbl_extnd_hiber = 1;
    DWC_WRITE_REG32(core_if->pcgcctl, pcgcctl.d32);

    gahbcfg.d32 = core_if->gr_backup->gahbcfg_local;
    gahbcfg.b.glblintrmsk = 1;
    DWC_WRITE_REG32(&core_if->core_global_regs->gahbcfg, gahbcfg.d32);

    DWC_WRITE_REG32(&core_if->core_global_regs->gintsts, 0xFFFFFFFF);
    DWC_WRITE_REG32(&core_if->core_global_regs->gintmsk, 0x1 << 16);

    DWC_WRITE_REG32(&core_if->core_global_regs->gusbcfg,
                    core_if->gr_backup->gusbcfg_local);
    DWC_WRITE_REG32(&core_if->dev_if->dev_global_regs->dcfg,
                    core_if->dr_backup->dcfg);

    pcgcctl.d32 = 0;
    pcgcctl.d32 = core_if->gr_backup->pcgcctl_local & ((uint32_t)0x3FFFF << 14);
    pcgcctl.b.max_xcvrselect = 1;
    pcgcctl.d32 |= 0x608;
    DWC_WRITE_REG32(core_if->pcgcctl, pcgcctl.d32);
    DWC_UDELAY(10);

    pcgcctl.d32 = 0;
    pcgcctl.d32 = core_if->gr_backup->pcgcctl_local & ((uint32_t)0x3FFFF << 14);
    pcgcctl.b.max_xcvrselect = 1;
    pcgcctl.b.ess_reg_restored = 1;
    pcgcctl.b.enbl_extnd_hiber = 1;
    pcgcctl.b.rstpdwnmodule = 1;
    pcgcctl.b.restoremode = 1;
    DWC_WRITE_REG32(core_if->pcgcctl, pcgcctl.d32);

    USB_PRINT_TRACE0("dwc_otg_handle_xhib_exit_intr:"" END");

    return 1;
}

#ifdef CONFIG_USB_DWC_OTG_LPM
/**
 * This function hadles LPM transaction received interrupt.
 */
int32_t dwc_otg_handle_lpm_intr(dwc_otg_core_if_t *core_if)
{
    glpmcfg_data_t lpmcfg;
    gintsts_data_t gintsts;

//    USB_PRINT_TRACE0("dwc_otg_handle_lpm_intr:"" ++");

//    if (!core_if->core_params->lpm_enable)
//    {
//        USB_PRINT_WARN1("dwc_otg_handle_lpm_intr:"" Unexpected LPM interrupt");
//    }

    lpmcfg.d32 = DWC_READ_REG32(&core_if->core_global_regs->glpmcfg);
    USB_PRINT_TRACE1("dwc_otg_handle_lpm_intr:"" LPM config register = 0x%08x",
                     lpmcfg.d32);

    if (dwc_otg_is_host_mode(core_if))
    {
        cil_hcd_sleep(core_if);
    }
    else
    {
        pcgcctl_data_t pcgcctl = {.d32 = 0 };
        lpmcfg.b.hird_thres |= (1 << 4);
        lpmcfg.b.en_utmi_sleep = 1;

        pcgcctl.b.enbl_sleep_gating = 1;
        DWC_MODIFY_REG32(core_if->pcgcctl, 0, pcgcctl.d32);

        if (dwc_otg_get_param_besl_enable(core_if))
        {
            lpmcfg.b.en_besl = 1;
        }

        DWC_WRITE_REG32(&core_if->core_global_regs->glpmcfg,
                        lpmcfg.d32);
    }

    /* Examine prt_sleep_sts after TL1TokenTetry period max (10 us) */
    DWC_UDELAY(10);
    lpmcfg.d32 = DWC_READ_REG32(&core_if->core_global_regs->glpmcfg);
    if (lpmcfg.b.prt_sleep_sts)
    {
        /* Save the current state */
        core_if->lx_state = DWC_OTG_L1;
    }

    /* Clear interrupt  */
    gintsts.d32 = 0;
    gintsts.b.lpmtranrcvd = 1;
    DWC_WRITE_REG32(&core_if->core_global_regs->gintsts, gintsts.d32);
    USB_PRINT_TRACE0("dwc_otg_handle_lpm_intr:"" END");
    return 1;
}
#endif /* CONFIG_USB_DWC_OTG_LPM */

/**
 * This function returns the Core Interrupt register.
 */
uint32_t dwc_otg_read_common_intr(dwc_otg_core_if_t *core_if)
{
    gahbcfg_data_t gahbcfg = {.d32 = 0 };
    gintsts_data_t gintsts;
    gintmsk_data_t gintmsk;
    gintmsk_data_t gintmsk_common = {.d32 = 0 };
    //USB_PRINT_TRACE0("hc_xfer_timeout:"" ++");
    gintmsk_common.b.wkupintr = 1;
    gintmsk_common.b.sessreqintr = 1;
    gintmsk_common.b.conidstschng = 1;
    gintmsk_common.b.otgintr = 1;
    gintmsk_common.b.modemismatch = 1;
    gintmsk_common.b.disconnect = 1;
    gintmsk_common.b.usbsuspend = 1;
#ifdef CONFIG_USB_DWC_OTG_LPM
    gintmsk_common.b.lpmtranrcvd = 1;
#endif
    gintmsk_common.b.restoredone = 1;
    /** @todo: The port interrupt occurs while in device
         * mode. Added code to CIL to clear the interrupt for now!
         */
    gintmsk_common.b.portintr = 1;

    gintsts.d32 = DWC_READ_REG32(&core_if->core_global_regs->gintsts);
    gintmsk.d32 = DWC_READ_REG32(&core_if->core_global_regs->gintmsk);
    gahbcfg.d32 = DWC_READ_REG32(&core_if->core_global_regs->gahbcfg);

#ifdef OTGDEBUG
    /* if any common interrupts set */
    if (gintsts.d32 & gintmsk_common.d32)
    {
        DWC_DEBUGPL(DBG_ANY, "dwc_otg_read_common_intr:"" gintsts=%08x  gintmsk=%08x",
                    gintsts.d32, gintmsk.d32);
    }
#else
    USB_PRINT_TRACE3("dwc_otg_read_common_intr:"" gahbcfg.d32 = %x, gintsts=%08x gintmsk=%08x",
                     gahbcfg.d32, gintsts.d32, gintmsk.d32);

#endif
    //USB_PRINT_TRACE0("dwc_otg_read_common_intr:"" END");


#ifdef TASK_HANDLE_USB_INTERRUPT
    return ((gintsts.d32 & gintmsk.d32) & gintmsk_common.d32);
#else

    if (gahbcfg.b.glblintrmsk)
    {
        return ((gintsts.d32 & gintmsk.d32) & gintmsk_common.d32);
    }
    else
    {
        return 0;
    }
#endif
}

/* MACRO for clearing interupt bits in GPWRDN register */
#define CLEAR_GPWRDN_INTR(__core_if,__intr) \
    do { \
        gpwrdn_data_t gpwrdn = {.d32=0}; \
        gpwrdn.b.__intr = 1; \
        DWC_MODIFY_REG32(&__core_if->core_global_regs->gpwrdn, \
                         0, gpwrdn.d32); \
    } while (0)

/**
 * Common interrupt handler.
 *
 * The common interrupts are those that occur in both Host and Device mode.
 * This handler handles the following interrupts:
 * - Mode Mismatch Interrupt
 * - Disconnect Interrupt
 * - OTG Interrupt
 * - Connector ID Status Change Interrupt
 * - Session Request Interrupt.
 * - Resume / Remote Wakeup Detected Interrupt.
 * - LPM Transaction Received Interrupt
 * - ADP Transaction Received Interrupt
 *
 */
int32_t dwc_otg_handle_common_intr(void *dev)
{
    int retval = 0;
    gintsts_data_t gintsts;
    gpwrdn_data_t gpwrdn = {.d32 = 0 };
    dwc_otg_device_t *otg_dev = dev;
    dwc_otg_core_if_t *core_if = otg_dev->core_if;
    gpwrdn.d32 = DWC_READ_REG32(&core_if->core_global_regs->gpwrdn);
    uint8_t unexpected_interrupt = 0;

    //USB_PRINT_TRACE0("dwc_otg_handle_common_intr: ++"); // if retval = 0, do nothing
    if (dwc_otg_check_haps_status(core_if) == -1)
    {
        USB_PRINT_WARN0("dwc_otg_handle_common_intr:"" HAPS is disconnected");
        return retval;
    }

    if (dwc_otg_is_device_mode(core_if))
    {
        core_if->frame_num = dwc_otg_get_frame_number(core_if);
    }

    if (core_if->lock)
    {
        DWC_SPINLOCK(core_if->lock);
    }

    if (core_if->power_down == 3 && core_if->xhib == 1)
    {
        USB_PRINT_INFO0("dwc_otg_handle_common_intr:"" Exiting from xHIB state");
        retval |= dwc_otg_handle_xhib_exit_intr(core_if);
        core_if->xhib = 2;
        if (core_if->lock)
        {
            DWC_SPINUNLOCK(core_if->lock);
        }

        return retval;
    }

    if (core_if->hibernation_suspend <= 0)
    {

        gintsts.d32 = dwc_otg_read_common_intr(core_if);
        USB_PRINT_INFO3("dwc_otg_read_common_intr: gintsts.d32 = %x, sts.d32 = %x,mask.d32 = %x",
                        gintsts.d32, DWC_READ_REG32(&core_if->core_global_regs->gintsts),
                        DWC_READ_REG32(&core_if->core_global_regs->gintmsk));


        if (gintsts.b.modemismatch)
        {
            //USB_PRINT_INFO0("dwc_otg_handle_mode_mismatch_intr\n");
            retval |= dwc_otg_handle_mode_mismatch_intr(core_if);
        }
        if (gintsts.b.otgintr)
        {
            //USB_PRINT_INFO0("dwc_otg_handle_common_intr:"" otgintr");
            unexpected_interrupt = unexpected_interrupt | BIT0;
        }
        if (gintsts.b.conidstschng)
        {
            //USB_PRINT_INFO0("dwc_otg_handle_common_intr:"" conidstschng");
            unexpected_interrupt = unexpected_interrupt | BIT1;
        }
        if (gintsts.b.disconnect)
        {
            //USB_PRINT_INFO0("dwc_otg_handle_disconnect_intr\n");
            unexpected_interrupt = unexpected_interrupt | BIT3;
        }
        if (gintsts.b.sessreqintr)
        {
            //USB_PRINT_INFO0("dwc_otg_handle_common_intr:"" sessreqintr");
            unexpected_interrupt = unexpected_interrupt | BIT2;
        }

        if (gintsts.b.wkupintr)
        {
            //USB_PRINT_INFO0("dwc_otg_handle_wakeup_detected_intr\n");
            retval |= dwc_otg_handle_wakeup_detected_intr(core_if);
        }
        if (gintsts.b.usbsuspend)
        {
            //USB_PRINT_INFO0("dwc_otg_handle_usb_suspend_intr\n");
            retval |= dwc_otg_handle_usb_suspend_intr(core_if);
        }
#ifdef CONFIG_USB_DWC_OTG_LPM
        if (gintsts.b.lpmtranrcvd)
        {
            retval |= dwc_otg_handle_lpm_intr(core_if);
        }
#endif
        if (gintsts.b.restoredone)
        {
            unexpected_interrupt = unexpected_interrupt | BIT4;

            gintsts.b.restoredone = 1;
            DWC_WRITE_REG32(&core_if->core_global_regs->gintsts, gintsts.d32);
            USB_PRINT_INFO0("dwc_otg_handle_common_intr:"" --Restore done interrupt received--");
            retval |= 1;
        }

        if (gintsts.b.portintr && dwc_otg_is_device_mode(core_if))
        {
            /* The port interrupt occurs while in device mode with HPRT0
             * Port Enable/Disable.
             */
            gintsts.d32 = 0;
            gintsts.b.portintr = 1;
            DWC_WRITE_REG32(&core_if->core_global_regs->gintsts, gintsts.d32);
            retval |= 1;

        }
    }
    else
    {
        USB_PRINT_INFO1("dwc_otg_handle_common_intr:"" gpwrdn=%08x", gpwrdn.d32);

        if (gpwrdn.b.disconn_det && gpwrdn.b.disconn_det_msk)
        {
            CLEAR_GPWRDN_INTR(core_if, disconn_det);
            if (gpwrdn.b.linestate == 0)
            {
                unexpected_interrupt = unexpected_interrupt | BIT5;
            }
            else
            {
                USB_PRINT_INFO0("dwc_otg_handle_common_intr:"
                                " Disconnect detected while linestate is not 0");
            }

            retval |= 1;
        }
        if (gpwrdn.b.lnstschng && gpwrdn.b.lnstchng_msk)
        {
            CLEAR_GPWRDN_INTR(core_if, lnstschng);
            /* remote wakeup from hibernation */
            if (gpwrdn.b.linestate == 2 || gpwrdn.b.linestate == 1)
            {
                dwc_otg_handle_pwrdn_wakeup_detected_intr(core_if);
            }
            else
            {
                USB_PRINT_INFO1("dwc_otg_handle_common_intr:"" gpwrdn.linestate = %d",
                                gpwrdn.b.linestate);

            }
            retval |= 1;
        }
        if (gpwrdn.b.rst_det && gpwrdn.b.rst_det_msk)
        {
            CLEAR_GPWRDN_INTR(core_if, rst_det);
            if (gpwrdn.b.linestate == 0)
            {
                USB_PRINT_INFO0("dwc_otg_handle_common_intr:"" Reset detected");
                retval |= dwc_otg_device_hibernation_restore(core_if, 0, 1);
            }
        }
        if (gpwrdn.b.srp_det && gpwrdn.b.srp_det_msk)
        {
            CLEAR_GPWRDN_INTR(core_if, srp_det);
            unexpected_interrupt = unexpected_interrupt | BIT6;
            retval |= 1;
        }
    }
    /* Handle ADP interrupt here */
    if (gpwrdn.b.adp_int)
    {
        unexpected_interrupt = unexpected_interrupt | BIT7;
        CLEAR_GPWRDN_INTR(core_if, adp_int);
        retval |= 1;
    }
    if (gpwrdn.b.sts_chngint && gpwrdn.b.sts_chngint_msk)
    {
        unexpected_interrupt = unexpected_interrupt | BIT8;
        CLEAR_GPWRDN_INTR(core_if, sts_chngint);
        retval |= 1;
    }
    if (gpwrdn.b.srp_det && gpwrdn.b.srp_det_msk)
    {
        unexpected_interrupt = unexpected_interrupt | BIT9;
        CLEAR_GPWRDN_INTR(core_if, srp_det);
        retval |= 1;
    }
    if (core_if->lock)
    {
        DWC_SPINUNLOCK(core_if->lock);
    }

    if ((unexpected_interrupt != 0))
    {
        USB_PRINT_TRACE2("dwc_otg_handle_common_intr:"" END, unexpected_interrupt = %x, retval= %x",
                         unexpected_interrupt, retval); // if retval = 0, do nothing
    }
    return retval;
}
#endif /* #ifdef OTG_IP_EN */


