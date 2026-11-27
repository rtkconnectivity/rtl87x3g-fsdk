/* ==========================================================================
 * $File: //dwh/usb_iip/dev/software/otg/linux/drivers/dwc_otg_cil.c $
 * $Revision: #203 $
 * $Date: 2013/05/16 $
 * $Change: 2231774 $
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
 * The CIL manages the memory map for the core so that the HCD and PCD
 * don't have to do this separately. It also handles basic tasks like
 * reading/writing the registers and data FIFOs in the controller.
 * Some of the data access functions provide encapsulation of several
 * operations required to perform a task, such as writing multiple
 * registers to start a transfer. Finally, the CIL performs basic
 * services that are not specific to either the host or device modes
 * of operation. These services include management of the OTG Host
 * Negotiation Protocol (HNP) and Session Request Protocol (SRP). A
 * Diagnostic API is also provided to allow testing of the controller
 * hardware.
 *
 * The Core Interface Layer has the following requirements:
 * - Provides basic controller operations.
 * - Minimal use of OS services.
 * - The OS services used will be abstracted by using inline functions
 *   or macros.
 *
 */
#include "usb_config.h"
#include "dwc_os.h"
#include "dwc_otg_regs.h"
#include "dwc_otg_cil.h"
#include "usb_platform.h"
#include "trace.h"
#include "usb_dbg.h"
#include "section.h"
#include "os_mem.h"
#include "core_capacity_int.h"

#ifdef OTG_IP_EN

extern uint16_t g_otg_debug_selection;

#define DWC_OTG_PARAM_TEST(_param_, _low_, _high_) 0

#define SNAK_EFFECT_CHECK_MAX_CNT    (100)

/**
 * This function is called to initialize the DWC_otg CSR data
 * structures. The register addresses in the device and host
 * structures are initialized from the base address supplied by the
 * caller. The calling function must make the OS calls to get the
 * base address of the DWC_otg controller registers. The core_params
 * argument holds the parameters that specify how the core should be
 * configured.
 *
 * @param reg_base_addr Base address of DWC_otg core registers
 *
 */
int dwc_otg_cil_init(dwc_otg_core_if_t *core_if, const uint32_t *reg_base_addr)
{
    dwc_otg_dev_if_t *dev_if = 0;

    uint8_t *reg_base = (uint8_t *) reg_base_addr;
    int i = 0;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_CIL_CORE_INIT);

    /*
     * Allocate the Core Interface structures.
     */
    if (core_if == NULL)
    {
        USB_PRINT_ERROR0("dwc_otg_cil_init:"" core_if is NULL");
        return 0;
    }
    core_if->core_global_regs = (dwc_otg_core_global_regs_t *) reg_base;

    /*
     * Allocate the Device Mode structures.
     */
    dev_if = core_if->dev_if;
    if (dev_if == NULL)
    {
        USB_PRINT_ERROR0("dwc_otg_cil_init:"" dev_if is NULL");
        return 0;
    }

    dev_if->dev_global_regs =
        (dwc_otg_device_global_regs_t *)(reg_base + DWC_DEV_GLOBAL_REG_OFFSET);

    for (i = 0; i < MAX_EPS_CHANNELS; i++)
    {
        dev_if->in_ep_regs[i] = (dwc_otg_dev_in_ep_regs_t *)
                                (reg_base + DWC_DEV_IN_EP_REG_OFFSET +
                                 (i * DWC_EP_REG_OFFSET));

        dev_if->out_ep_regs[i] = (dwc_otg_dev_out_ep_regs_t *)
                                 (reg_base + DWC_DEV_OUT_EP_REG_OFFSET +
                                  (i * DWC_EP_REG_OFFSET));

    }

    dev_if->speed = 0;  // unknown
    core_if->dev_if = dev_if;

    for (i = 0; i < MAX_EPS_CHANNELS; i++)
    {
        core_if->data_fifo[i] =
            (uint32_t *)(reg_base + DWC_OTG_DATA_FIFO_OFFSET +
                         (i * DWC_OTG_DATA_FIFO_SIZE));
        if (dbg)
        {
            USB_PRINT_TRACE2("dwc_otg_cil_init:"" data_fifo[%d]=%08x",
                             i, (unsigned long)core_if->data_fifo[i]);
        }
    }

    core_if->pcgcctl = (uint32_t *)(reg_base + DWC_OTG_PCGCCTL_OFFSET);

    /* Initiate lx_state to L3 disconnected state */
    core_if->lx_state = DWC_OTG_L3;
    /*
     * Store the contents of the hardware configuration registers here for
     * easy access later.
     */

    core_if->hwcfg1.d32 =
        DWC_READ_REG32(&core_if->core_global_regs->ghwcfg1);
    core_if->hwcfg2.d32 =
        DWC_READ_REG32(&core_if->core_global_regs->ghwcfg2);
    core_if->hwcfg3.d32 =
        DWC_READ_REG32(&core_if->core_global_regs->ghwcfg3);
    core_if->hwcfg4.d32 =
        DWC_READ_REG32(&core_if->core_global_regs->ghwcfg4);

    core_if->dcfg.d32 =
        DWC_READ_REG32(&core_if->dev_if->dev_global_regs->dcfg);

    /*
     * Create new workqueue and init works
     */

    core_if->snpsid = DWC_READ_REG32(&core_if->core_global_regs->gsnpsid);
#if 0
    if (dwc_otg_setup_params(core_if))
    {
        USB_PRINT_ERROR0("dwc_otg_cil_init:"" Error while setting core params");
    }
#endif
    core_if->hibernation_suspend = 0;
    if (core_if->otg_ver)
    {
        core_if->test_mode = 0;
    }

    return 1;
}

/**
 * This function frees the structures allocated by dwc_otg_cil_init().
 *
 * @param core_if The core interface pointer returned from
 *        dwc_otg_cil_init().
 *
 */
void dwc_otg_cil_remove(dwc_otg_core_if_t *core_if)
{
    if (core_if->dev_if)
    {
        os_mem_free(core_if->dev_if);
    }
    if (core_if->host_if)
    {
        os_mem_free(core_if->host_if);
    }

    USB_PRINT_WARN0("dwc_otg_cil_remove:"" END");

}

/**
 * This function enables the controller's Global Interrupt in the AHB Config
 * register.
 *
 * @param core_if Programming view of DWC_otg controller.
 */
void dwc_otg_enable_global_interrupts(dwc_otg_core_if_t *core_if)
{
    gahbcfg_data_t ahbcfg = {.d32 = 0 };

    ahbcfg.b.glblintrmsk = 1;   /* Enable interrupts */
    DWC_MODIFY_REG32(&core_if->core_global_regs->gahbcfg, 0, ahbcfg.d32);
}

/**
 * This function disables the controller's Global Interrupt in the AHB Config
 * register.
 *
 * @param core_if Programming view of DWC_otg controller.
 */
void dwc_otg_disable_global_interrupts(dwc_otg_core_if_t *core_if)
{
    gahbcfg_data_t ahbcfg = {.d32 = 0 };
    ahbcfg.b.glblintrmsk = 1;   /* Disable interrupts */
    DWC_MODIFY_REG32(&core_if->core_global_regs->gahbcfg, ahbcfg.d32, 0);
}

/**
 * This function initializes the commmon interrupts, used in both
 * device and host modes.
 *
 * @param core_if Programming view of the DWC_otg controller
 *
 */
void dwc_otg_enable_common_interrupts(dwc_otg_core_if_t *core_if)
{
    dwc_otg_core_global_regs_t *global_regs = core_if->core_global_regs;
    gintmsk_data_t intr_mask = {.d32 = 0 };

    /* Clear any pending OTG Interrupts */
    DWC_WRITE_REG32(&global_regs->gotgint, 0xFFFFFFFF);

    /* Clear any pending interrupts */
    DWC_WRITE_REG32(&global_regs->gintsts, 0xFFFFFFFF);

    intr_mask.b.otgintr = 1;

    if (!core_if->dma_enable)
    {
        intr_mask.b.rxstsqlvl = 1;
    }

    //intr_mask.b.rxstsqlvl = 1;

    intr_mask.b.conidstschng = 1;
    intr_mask.b.wkupintr = 1;
    intr_mask.b.disconnect = 0;
    intr_mask.b.usbsuspend = 1;
    intr_mask.b.sessreqintr = 1;
#ifdef CONFIG_USB_DWC_OTG_LPM
    if (core_capacity_lpm_enable())
    {
        intr_mask.b.lpmtranrcvd = 1;
    }
#endif
    DWC_WRITE_REG32(&global_regs->gintmsk, intr_mask.d32);
}

/*
 * The restore operation is modified to support Synopsys Emulated Powerdown and
 * Hibernation. This function is for exiting from Device mode hibernation by
 * Host Initiated Resume/Reset and Device Initiated Remote-Wakeup.
 * @param core_if Programming view of DWC_otg controller.
 * @param rem_wakeup - indicates whether resume is initiated by Device or Host.
 * @param reset - indicates whether resume is initiated by Reset.
 */
int dwc_otg_device_hibernation_restore(dwc_otg_core_if_t *core_if,
                                       int rem_wakeup, int reset)
{
    gpwrdn_data_t gpwrdn = {.d32 = 0 };
    pcgcctl_data_t pcgcctl = {.d32 = 0 };
    dctl_data_t dctl = {.d32 = 0 };

    int timeout = 2000;

    if (!core_if->hibernation_suspend)
    {
        USB_PRINT_WARN0("dwc_otg_device_hibernation_restore:"" Already exited from Hibernation");
        return 1;
    }

    //DWC_DEBUGPL(DBG_PCD, "%s called", __FUNCTION__);
    /* Switch-on voltage to the core */
    gpwrdn.b.pwrdnswtch = 1;
    DWC_MODIFY_REG32(&core_if->core_global_regs->gpwrdn, gpwrdn.d32, 0);
    DWC_UDELAY(10);

    /* Reset core */
    gpwrdn.d32 = 0;
    gpwrdn.b.pwrdnrstn = 1;
    DWC_MODIFY_REG32(&core_if->core_global_regs->gpwrdn, gpwrdn.d32, 0);
    DWC_UDELAY(10);

    /* Assert Restore signal */
    gpwrdn.d32 = 0;
    gpwrdn.b.restore = 1;
    DWC_MODIFY_REG32(&core_if->core_global_regs->gpwrdn, 0, gpwrdn.d32);
    DWC_UDELAY(10);

    /* Disable power clamps */
    gpwrdn.d32 = 0;
    gpwrdn.b.pwrdnclmp = 1;
    DWC_MODIFY_REG32(&core_if->core_global_regs->gpwrdn, gpwrdn.d32, 0);

    if (rem_wakeup)
    {
        DWC_UDELAY(70);
    }

    /* Deassert Reset core */
    gpwrdn.d32 = 0;
    gpwrdn.b.pwrdnrstn = 1;
    DWC_MODIFY_REG32(&core_if->core_global_regs->gpwrdn, 0, gpwrdn.d32);
    DWC_UDELAY(10);

    /* Disable PMU interrupt */
    gpwrdn.d32 = 0;
    gpwrdn.b.pmuintsel = 1;
    DWC_MODIFY_REG32(&core_if->core_global_regs->gpwrdn, gpwrdn.d32, 0);

    /* Mask interrupts from gpwrdn */
    gpwrdn.d32 = 0;
    gpwrdn.b.connect_det_msk = 1;
    gpwrdn.b.srp_det_msk = 1;
    gpwrdn.b.disconn_det_msk = 1;
    gpwrdn.b.rst_det_msk = 1;
    gpwrdn.b.lnstchng_msk = 1;
    DWC_MODIFY_REG32(&core_if->core_global_regs->gpwrdn, gpwrdn.d32, 0);

    /* Indicates that we are going out from hibernation */
    core_if->hibernation_suspend = 0;

    /*
     * Set Restore Essential Regs bit in PCGCCTL register, restore_mode = 1
     * indicates restore from remote_wakeup
     */
    restore_essential_regs(core_if, rem_wakeup, 0);

    /*
     * Wait a little for seeing new value of variable hibernation_suspend if
     * Restore done interrupt received before polling
     */
    DWC_UDELAY(10);

    if (core_if->hibernation_suspend == 0)
    {
        /*
         * Wait For Restore_done Interrupt. This mechanism of polling the
         * interrupt is introduced to avoid any possible race conditions
         */
        do
        {
            gintsts_data_t gintsts;
            gintsts.d32 =
                DWC_READ_REG32(&core_if->core_global_regs->gintsts);
            if (gintsts.b.restoredone)
            {
                gintsts.d32 = 0;
                gintsts.b.restoredone = 1;
                DWC_WRITE_REG32(&core_if->core_global_regs->
                                gintsts, gintsts.d32);
//                DWC_PRINTF("Restore Done Interrupt seen");
                break;
            }
            DWC_UDELAY(10);
        }
        while (--timeout);
        if (!timeout)
        {
//            DWC_PRINTF("Restore Done interrupt wasn't generated here");
        }
    }
    /* Clear all pending interupts */
    DWC_WRITE_REG32(&core_if->core_global_regs->gintsts, 0xFFFFFFFF);

    /* De-assert Restore */
    gpwrdn.d32 = 0;
    gpwrdn.b.restore = 1;
    DWC_MODIFY_REG32(&core_if->core_global_regs->gpwrdn, gpwrdn.d32, 0);
    DWC_UDELAY(10);

    if (!rem_wakeup)
    {
        pcgcctl.d32 = 0;
        pcgcctl.b.rstpdwnmodule = 1;
        DWC_MODIFY_REG32(core_if->pcgcctl, pcgcctl.d32, 0);
    }

    /* Restore GUSBCFG and DCFG */
    DWC_WRITE_REG32(&core_if->core_global_regs->gusbcfg,
                    core_if->gr_backup->gusbcfg_local);
    DWC_WRITE_REG32(&core_if->dev_if->dev_global_regs->dcfg,
                    core_if->dr_backup->dcfg);

    /* De-assert Wakeup Logic */
    gpwrdn.d32 = 0;
    gpwrdn.b.pmuactv = 1;
    DWC_MODIFY_REG32(&core_if->core_global_regs->gpwrdn, gpwrdn.d32, 0);
    DWC_UDELAY(10);

    if (!rem_wakeup)
    {
        /* Set Device programming done bit */
        dctl.b.pwronprgdone = 1;
        DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->dctl, 0, dctl.d32);
    }
    else
    {
        /* Start Remote Wakeup Signaling */
        dctl.d32 = core_if->dr_backup->dctl;
        dctl.b.rmtwkupsig = 1;
        DWC_WRITE_REG32(&core_if->dev_if->dev_global_regs->dctl, dctl.d32);
    }

    DWC_MDELAY(2);
    /* Clear all pending interupts */
    DWC_WRITE_REG32(&core_if->core_global_regs->gintsts, 0xFFFFFFFF);

    /* Restore global registers */
    dwc_otg_restore_global_regs(core_if);
    /* Restore device global registers */
    dwc_otg_restore_dev_regs(core_if, rem_wakeup);

    if (rem_wakeup)
    {
        DWC_MDELAY(7);
        dctl.d32 = 0;
        dctl.b.rmtwkupsig = 1;
        DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->dctl, dctl.d32, 0);
    }

    core_if->hibernation_suspend = 0;
    /* The core will be in ON STATE */
    core_if->lx_state = DWC_OTG_L0;
//    DWC_PRINTF("Hibernation recovery completes here");

    return 1;
}

#if !DMA_DESC_ENABLE
/** Saves some register values into system memory. */
int dwc_otg_save_global_regs(dwc_otg_core_if_t *core_if)
{
    struct dwc_otg_global_regs_backup *gr;
    int i;

    gr = core_if->gr_backup;
    if (!gr)
    {
        gr = common_ram_alloc(sizeof(*gr));
        if (!gr)
        {
            USB_PRINT_ERROR0("USB mem not enough");
            return -DWC_E_NO_MEMORY;
        }
        core_if->gr_backup = gr;
    }

    gr->gotgctl_local = DWC_READ_REG32(&core_if->core_global_regs->gotgctl);
    gr->gintmsk_local = DWC_READ_REG32(&core_if->core_global_regs->gintmsk);
    gr->gahbcfg_local = DWC_READ_REG32(&core_if->core_global_regs->gahbcfg);
    gr->gusbcfg_local = DWC_READ_REG32(&core_if->core_global_regs->gusbcfg);
    gr->grxfsiz_local = DWC_READ_REG32(&core_if->core_global_regs->grxfsiz);
    gr->gnptxfsiz_local = DWC_READ_REG32(&core_if->core_global_regs->gnptxfsiz);
    gr->hptxfsiz_local = DWC_READ_REG32(&core_if->core_global_regs->hptxfsiz);
#ifdef CONFIG_USB_DWC_OTG_LPM
    gr->glpmcfg_local = DWC_READ_REG32(&core_if->core_global_regs->glpmcfg);
#endif
    gr->gi2cctl_local = DWC_READ_REG32(&core_if->core_global_regs->gi2cctl);
    gr->pcgcctl_local = DWC_READ_REG32(core_if->pcgcctl);
    gr->gdfifocfg_local =
        DWC_READ_REG32(&core_if->core_global_regs->gdfifocfg);
    for (i = 0; i < MAX_EPS_CHANNELS; i++)
    {
        gr->dtxfsiz_local[i] =
            DWC_READ_REG32(&(core_if->core_global_regs->dtxfsiz[i]));
    }


    USB_PRINT_TRACE8("[CIL]""===========Backing Global registers==========""gotgctl   = %08x""gintmsk   = %08x"
                     "gahbcfg   = %08x""gusbcfg   = %08x""grxfsiz   = %08x""gnptxfsiz = %08x""hptxfsiz  = %08x""gi2cctl   = %08x"
                     "=========Backing Global registers End=========",
                     gr->gotgctl_local, gr->gintmsk_local, gr->gahbcfg_local, gr->gusbcfg_local, gr->grxfsiz_local,
                     gr->gnptxfsiz_local,
                     gr->hptxfsiz_local, gr->gi2cctl_local);

    return 0;
}


/** Saves GINTMSK register before setting the msk bits. */
int dwc_otg_save_gintmsk_reg(dwc_otg_core_if_t *core_if)
{
    struct dwc_otg_global_regs_backup *gr;

    gr = core_if->gr_backup;
    if (!gr)
    {
        gr = common_ram_alloc(sizeof(*gr));
        if (!gr)
        {
            USB_PRINT_ERROR0("USB mem not enough");
            return -DWC_E_NO_MEMORY;
        }
        core_if->gr_backup = gr;
    }

    gr->gintmsk_local = DWC_READ_REG32(&core_if->core_global_regs->gintmsk);

    USB_PRINT_TRACE1("dwc_otg_save_global_regs:""Backed up gintmsk   = %08x", gr->gintmsk_local);

    return 0;
}


int dwc_otg_save_dev_regs(dwc_otg_core_if_t *core_if)
{
    struct dwc_otg_dev_regs_backup *dr;
    int i;

    dr = core_if->dr_backup;
    if (!dr)
    {
        dr = common_ram_alloc(sizeof(*dr));
        if (!dr)
        {
            USB_PRINT_ERROR0("dwc_otg_save_dev_regs: mem not enough");
            return -DWC_E_NO_MEMORY;
        }
        core_if->dr_backup = dr;
    }

    dr->dcfg = DWC_READ_REG32(&core_if->dev_if->dev_global_regs->dcfg);
    dr->dctl = DWC_READ_REG32(&core_if->dev_if->dev_global_regs->dctl);
    dr->daintmsk =
        DWC_READ_REG32(&core_if->dev_if->dev_global_regs->daintmsk);
    dr->diepmsk =
        DWC_READ_REG32(&core_if->dev_if->dev_global_regs->diepmsk);
    dr->doepmsk =
        DWC_READ_REG32(&core_if->dev_if->dev_global_regs->doepmsk);

    for (i = 0; i < core_if->dev_if->num_in_eps; ++i)
    {
        dr->diepctl[i] =
            DWC_READ_REG32(&core_if->dev_if->in_ep_regs[i]->diepctl);
        dr->dieptsiz[i] =
            DWC_READ_REG32(&core_if->dev_if->in_ep_regs[i]->dieptsiz);
        dr->diepdma[i] =
            DWC_READ_REG32(&core_if->dev_if->in_ep_regs[i]->diepdma);
    }

    USB_PRINT_TRACE5("dwc_otg_save_dev_regs:""=== Backing Host registers ==="
                     "Backed up dcfg            = %08x"
                     "Backed up dctl            = %08x"
                     "Backed up daintmsk        = %08x"
                     "Backed up diepmsk         = %08x"
                     "Backed up doepmsk         = %08x",
                     dr->dcfg, dr->dctl, dr->daintmsk,  dr->diepmsk, dr->doepmsk);

    for (i = 0; i < core_if->dev_if->num_in_eps; ++i)
    {
        USB_PRINT_TRACE4("dwc_otg_save_dev_regs:"
                         "Backed up diepctl[%d]       = %08x"
                         "Backed up dieptsiz[%d]      = %08x"
                         "Backed up diepdma[%d]		  = %08x",
                         i, dr->diepctl[i], dr->dieptsiz[i], dr->diepdma[i]);
    }


    return 0;
}
#endif

int dwc_otg_restore_global_regs(dwc_otg_core_if_t *core_if)
{
    struct dwc_otg_global_regs_backup *gr;
    int i;

    gr = core_if->gr_backup;
    if (!gr)
    {
        return -DWC_E_INVALID;
    }

    DWC_WRITE_REG32(&core_if->core_global_regs->gotgctl, gr->gotgctl_local);
    DWC_WRITE_REG32(&core_if->core_global_regs->gintmsk, gr->gintmsk_local);
    DWC_WRITE_REG32(&core_if->core_global_regs->gusbcfg, gr->gusbcfg_local);
    DWC_WRITE_REG32(&core_if->core_global_regs->gahbcfg, gr->gahbcfg_local);
    DWC_WRITE_REG32(&core_if->core_global_regs->grxfsiz, gr->grxfsiz_local);
    DWC_WRITE_REG32(&core_if->core_global_regs->gnptxfsiz,
                    gr->gnptxfsiz_local);
    DWC_WRITE_REG32(&core_if->core_global_regs->hptxfsiz,
                    gr->hptxfsiz_local);
    DWC_WRITE_REG32(&core_if->core_global_regs->gdfifocfg,
                    gr->gdfifocfg_local);
    for (i = 0; i < MAX_EPS_CHANNELS; i++)
    {
        DWC_WRITE_REG32(&core_if->core_global_regs->dtxfsiz[i],
                        gr->dtxfsiz_local[i]);
    }

    DWC_WRITE_REG32(&core_if->core_global_regs->gintsts, 0xFFFFFFFF);
    DWC_WRITE_REG32(core_if->host_if->hprt0, 0x0000100A);
    DWC_WRITE_REG32(&core_if->core_global_regs->gahbcfg,
                    (gr->gahbcfg_local));
    return 0;
}

int dwc_otg_restore_dev_regs(dwc_otg_core_if_t *core_if, int rem_wakeup)
{
    struct dwc_otg_dev_regs_backup *dr;
    int i;

    dr = core_if->dr_backup;

    if (!dr)
    {
        return -DWC_E_INVALID;
    }

    if (!rem_wakeup)
    {
        DWC_WRITE_REG32(&core_if->dev_if->dev_global_regs->dctl,
                        dr->dctl);
    }

    DWC_WRITE_REG32(&core_if->dev_if->dev_global_regs->daintmsk, dr->daintmsk);
    DWC_WRITE_REG32(&core_if->dev_if->dev_global_regs->diepmsk, dr->diepmsk);
    DWC_WRITE_REG32(&core_if->dev_if->dev_global_regs->doepmsk, dr->doepmsk);

    for (i = 0; i < core_if->dev_if->num_in_eps; ++i)
    {
        DWC_WRITE_REG32(&core_if->dev_if->in_ep_regs[i]->dieptsiz, dr->dieptsiz[i]);
        DWC_WRITE_REG32(&core_if->dev_if->in_ep_regs[i]->diepdma, dr->diepdma[i]);
        DWC_WRITE_REG32(&core_if->dev_if->in_ep_regs[i]->diepctl, dr->diepctl[i]);
    }

    return 0;
}

int restore_lpm_i2c_regs(dwc_otg_core_if_t *core_if)
{
    struct dwc_otg_global_regs_backup *gr;

    gr = core_if->gr_backup;

    /* Restore values for LPM and I2C */
#ifdef CONFIG_USB_DWC_OTG_LPM
    DWC_WRITE_REG32(&core_if->core_global_regs->glpmcfg, gr->glpmcfg_local);
#endif
    DWC_WRITE_REG32(&core_if->core_global_regs->gi2cctl, gr->gi2cctl_local);

    return 0;
}

int restore_essential_regs(dwc_otg_core_if_t *core_if, int rmode, int is_host)
{
    struct dwc_otg_global_regs_backup *gr;
    pcgcctl_data_t pcgcctl = {.d32 = 0 };
    gahbcfg_data_t gahbcfg = {.d32 = 0 };
    gusbcfg_data_t gusbcfg = {.d32 = 0 };
    gintmsk_data_t gintmsk = {.d32 = 0 };

    /* Restore LPM and I2C registers */
    restore_lpm_i2c_regs(core_if);

    /* Set PCGCCTL to 0 */
    DWC_WRITE_REG32(core_if->pcgcctl, 0x00000000);

    gr = core_if->gr_backup;
    /* Load restore values for [31:14] bits */
    DWC_WRITE_REG32(core_if->pcgcctl,
                    ((gr->pcgcctl_local & 0xffffc000) | 0x00020000));

    /* Umnask global Interrupt in GAHBCFG and restore it */
    gahbcfg.d32 = gr->gahbcfg_local;
    gahbcfg.b.glblintrmsk = 1;
    DWC_WRITE_REG32(&core_if->core_global_regs->gahbcfg, gahbcfg.d32);

    /* Clear all pending interupts */
    DWC_WRITE_REG32(&core_if->core_global_regs->gintsts, 0xFFFFFFFF);

    /* Unmask restore done interrupt */
    gintmsk.b.restoredone = 1;
    DWC_WRITE_REG32(&core_if->core_global_regs->gintmsk, gintmsk.d32);

    /* Restore GUSBCFG and HCFG/DCFG */
    gusbcfg.d32 = core_if->gr_backup->gusbcfg_local;
    DWC_WRITE_REG32(&core_if->core_global_regs->gusbcfg, gusbcfg.d32);

    if (is_host)
    {
        hcfg_data_t hcfg = {.d32 = 0 };
        hcfg.d32 = core_if->hr_backup->hcfg_local;
        DWC_WRITE_REG32(&core_if->host_if->host_global_regs->hcfg,
                        hcfg.d32);

        /* Load restore values for [31:14] bits */
//        pcgcctl.d32 = gr->pcgcctl_local & 0xffffc000;
        pcgcctl.d32 = gr->pcgcctl_local | 0x00020000;

        if (rmode)
        {
            pcgcctl.b.restoremode = 1;
        }
        DWC_WRITE_REG32(core_if->pcgcctl, pcgcctl.d32);
        DWC_UDELAY(10);

        /* Load restore values for [31:14] bits and set EssRegRestored bit */
//        pcgcctl.d32 = gr->pcgcctl_local | 0xffffc000;
        pcgcctl.d32 = gr->pcgcctl_local & 0xffffc000;
        pcgcctl.b.ess_reg_restored = 1;
        if (rmode)
        {
            pcgcctl.b.restoremode = 1;
        }
        DWC_WRITE_REG32(core_if->pcgcctl, pcgcctl.d32);
    }
    else
    {
        dcfg_data_t dcfg = {.d32 = 0 };
        dcfg.d32 = core_if->dr_backup->dcfg;
        DWC_WRITE_REG32(&core_if->dev_if->dev_global_regs->dcfg, dcfg.d32);

        /* Load restore values for [31:14] bits */
        ///TODO:  different from origin code
//        pcgcctl.d32 = gr->pcgcctl_local & 0xffffc000;
        pcgcctl.d32 = gr->pcgcctl_local | 0x00020000;
        if (!rmode)
        {
            pcgcctl.d32 |= 0x208;
        }
        DWC_WRITE_REG32(core_if->pcgcctl, pcgcctl.d32);
        DWC_UDELAY(10);

        /* Load restore values for [31:14] bits */
        ///TODO:  different from origin code
//        pcgcctl.d32 = gr->pcgcctl_local & 0xffffc000;
        pcgcctl.d32 = gr->pcgcctl_local | 0x00020000;
        pcgcctl.b.ess_reg_restored = 1;
        if (!rmode)
        {
            pcgcctl.d32 |= 0x208;
        }
        DWC_WRITE_REG32(core_if->pcgcctl, pcgcctl.d32);
    }

    return 0;
}
#endif

/**
 * Initializes the DevSpd field of the DCFG register depending on the PHY type
 * and the enumeration speed of the device.
 */
void init_devspd(dwc_otg_core_if_t *core_if)
{
    uint32_t val;
    dcfg_data_t dcfg;

    if (core_capacity_phy_speed_get() == DWC_SPEED_PARAM_FULL)
    {
        /* High speed PHY running at full speed */
        val = 0x1;
    }
    else
    {
        /* High speed PHY running at high speed */
        val = 0x0;
    }

    USB_PRINT_INFO1("init_fslspclksel:"" Initializing DCFG.DevSpd to 0x%1x", val);

    dcfg.d32 = DWC_READ_REG32(&core_if->dev_if->dev_global_regs->dcfg);
    dcfg.b.devspd = val;
    DWC_WRITE_REG32(&core_if->dev_if->dev_global_regs->dcfg, dcfg.d32);
}

/**
 * This function calculates the number of IN EPS
 * using GHWCFG1 and GHWCFG2 registers values
 *
 * @param core_if Programming view of the DWC_otg controller
 */
uint32_t calc_num_in_eps(dwc_otg_core_if_t *core_if)
{
    uint32_t num_in_eps = 0;
    uint32_t num_eps = core_if->hwcfg2.b.num_dev_ep;
    uint32_t hwcfg1 = core_if->hwcfg1.d32 >> 3;
    uint32_t num_tx_fifos = core_if->hwcfg4.b.num_in_eps;
    int i;

    for (i = 0; i < num_eps; ++i)
    {
        if (!(hwcfg1 & 0x1))
        {
            num_in_eps++;
        }

        hwcfg1 >>= 2;
    }

    if (core_if->hwcfg4.b.ded_fifo_en)
    {
        num_in_eps =
            (num_in_eps > num_tx_fifos) ? num_tx_fifos : num_in_eps;
    }

    return num_in_eps;
}

/**
 * This function calculates the number of OUT EPS
 * using GHWCFG1 and GHWCFG2 registers values
 *
 * @param core_if Programming view of the DWC_otg controller
 */
uint32_t calc_num_out_eps(dwc_otg_core_if_t *core_if)
{
    uint32_t num_out_eps = 0;
    uint32_t num_eps = core_if->hwcfg2.b.num_dev_ep;
    uint32_t hwcfg1 = core_if->hwcfg1.d32 >> 2;
    int i;

    for (i = 0; i < num_eps; ++i)
    {
        if (!(hwcfg1 & 0x1))
        {
            num_out_eps++;
        }

        hwcfg1 >>= 2;
    }
    return num_out_eps;
}

/**
 * This function initializes the DWC_otg controller registers and
 * prepares the core for device mode or host mode operation.
 *
 * @param core_if Programming view of the DWC_otg controller
 *
 */
void dwc_otg_core_init(dwc_otg_core_if_t *core_if)
{
    int TempCount = 0;
    uint32_t temp = 0;
    dwc_otg_core_global_regs_t *global_regs = core_if->core_global_regs;
    dwc_otg_dev_if_t *dev_if = core_if->dev_if;
    gahbcfg_data_t ahbcfg = {.d32 = 0 };
    gusbcfg_data_t usbcfg = {.d32 = 0 };
    gintsts_data_t gintsts = {.d32 = 0};
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_CIL_CORE_INIT);

    //USB_PRINT_INFO0("dwc_otg_core_init:"" ENTER ++");
    /* Common Initialization: USB Configuration Register GUSBCFG*/
    usbcfg.d32 = DWC_READ_REG32(&global_regs->gusbcfg);

    /* Program the ULPI External VBUS bit if needed */
    usbcfg.b.ulpi_ext_vbus_drv = 0;

    /* Set external TS Dline pulsing */
    usbcfg.b.term_sel_dl_pulse = 0;
    DWC_WRITE_REG32(&global_regs->gusbcfg, usbcfg.d32);

    /* Reset the Controller */
    dwc_otg_core_reset(core_if);

    core_if->adp_enable = 0;
    core_if->power_down = 0;

    /* Initialize parameters from Hardware configuration registers. */
    dev_if->num_in_eps = calc_num_in_eps(core_if);
    dev_if->num_out_eps = calc_num_out_eps(core_if);
    if (dbg)
    {
        USB_PRINT_TRACE4("dwc_otg_core_init:"" num_in_eps=%d, num_out_eps=%d"" num_dev_perio_in_ep=%d"" gusbcfg:0x%08x",
                         dev_if->num_in_eps, dev_if->num_out_eps, core_if->hwcfg4.b.num_dev_perio_in_ep,
                         DWC_READ_REG32(&global_regs->gusbcfg));
    }
    //4 This part is for reading the correct global->dtxfsiz[ ] values  (>>>) //AddedByJD
    {
        gintsts.d32 = DWC_READ_REG32(&core_if->core_global_regs->gintsts);

        if (gintsts.b.curmode)
        {
            usbcfg.d32 = DWC_READ_REG32(&core_if->core_global_regs->gusbcfg);
            temp = usbcfg.d32;
            usbcfg.b.force_dev_mode = 1;
            DWC_WRITE_REG32(&core_if->core_global_regs->gusbcfg, usbcfg.d32);
            DWC_MDELAY(OTG_IP_DELAY);
        }
    }

    for (TempCount = 0; TempCount < core_if->hwcfg4.b.num_in_eps; TempCount++)
    {
        dev_if->tx_fifo_size[TempCount] =
            DWC_READ_REG32(&global_regs->dtxfsiz[TempCount]) >> 16;
        //TempCount, dev_if->tx_fifo_size[TempCount]);
        if (dbg)
        {
            USB_PRINT_TRACE2("dwc_otg_core_init:"" Tx FIFO SZ #%d=0x%08x",
                             TempCount, dev_if->tx_fifo_size[TempCount]);
        }
    }

    //4 This part is for reading the correct global->dtxfsiz[ ] values  (>>>)//AddedByJD
    {
        usbcfg.d32 = temp;
        DWC_WRITE_REG32(&core_if->core_global_regs->gusbcfg, usbcfg.d32);
        DWC_MDELAY(OTG_IP_DELAY);
    }
    //4  (<<<)

    core_if->total_fifo_size = core_if->hwcfg3.b.dfifo_depth;
    core_if->rx_fifo_size = DWC_READ_REG32(&global_regs->grxfsiz);
    core_if->nperio_tx_fifo_size =
        DWC_READ_REG32(&global_regs->gnptxfsiz) >> 16;
    if (dbg)
    {
        USB_PRINT_TRACE3("dwc_otg_core_init:"" Total FIFO SZ=%d"" Rx FIFO SZ=%d"" Non-Periodic Tx FIFO SZ=%d",
                         core_if->total_fifo_size, core_if->rx_fifo_size, core_if->nperio_tx_fifo_size);
    }

    /* This programming sequence needs to happen in FS mode before any other
     * programming occurs */
    if ((core_capacity_phy_speed_get() == DWC_SPEED_PARAM_FULL) &&
        (core_capacity_phy_type_get() == DWC_PHY_TYPE_PARAM_FS))
    {
        /* If FS mode with FS PHY */
        /* core_init() is now called on every switch so only call the
         * following for the first time through. */
        if (!core_if->phy_init_done)
        {
            core_if->phy_init_done = 1;
            USB_PRINT_INFO0("dwc_otg_core_init:"" FS_PHY detected");
            usbcfg.d32 = DWC_READ_REG32(&global_regs->gusbcfg);
            usbcfg.b.physel = 1;
            DWC_WRITE_REG32(&global_regs->gusbcfg, usbcfg.d32);

            /* Reset after a PHY select */
            dwc_otg_core_reset(core_if);
        }

        {
            init_devspd(core_if);
        }

    } /* endif speed == DWC_SPEED_PARAM_FULL */
    else
    {
        /* High speed PHY. */
        if (!core_if->phy_init_done)
        {
            core_if->phy_init_done = 1;
            /* HS PHY parameters.  These parameters are preserved
             * during soft reset so only program the first time.  Do
             * a soft reset immediately after setting phyif.  */

            if (core_capacity_phy_type_get() == 2)
            {
                // never come here

                /* ULPI interface */
                usbcfg.b.ulpi_utmi_sel = 1;
                usbcfg.b.phyif = 0;
                usbcfg.b.ddrsel = 0;
            }
            else if (core_capacity_phy_type_get() == 1)
            {
                /* UTMI+ interface */
                usbcfg.b.ulpi_utmi_sel = 0;
                if (core_capacity_phy_utmi_width_get() == 16)
                {
                    usbcfg.b.phyif = 1;

                }
                else
                {
                    usbcfg.b.phyif = 0;
                }
            }
            else
            {
//                DWC_ERROR("FS PHY TYPE");
            }
            DWC_WRITE_REG32(&global_regs->gusbcfg, usbcfg.d32);
            /* Reset after setting the PHY parameters */
            dwc_otg_core_reset(core_if);
        }
    }

    usbcfg.d32 = DWC_READ_REG32(&global_regs->gusbcfg);
    usbcfg.b.ulpi_fsls = 0;
    usbcfg.b.ulpi_clk_sus_m = 0;
    DWC_WRITE_REG32(&global_regs->gusbcfg, usbcfg.d32);

    /* Program the GAHBCFG Register. */
    switch (core_if->hwcfg2.b.architecture)
    {
    case DWC_INT_DMA_ARCH:
        if (dbg)
        {
            USB_PRINT_TRACE0("dwc_otg_core_init:"" Internal DMA Mode");
        }
        /* Old value was DWC_GAHBCFG_INT_DMA_BURST_INCR - done for
           Host mode ISOC in issue fix - vahrama */
        ahbcfg.b.hburstlen = DWC_GAHBCFG_INT_DMA_BURST_INCR4;
        core_if->dma_enable = (core_capacity_dma_mode_get() != 0);
        core_if->dma_desc_enable =
            (core_capacity_dma_mode_get() == DMA_MODE_SCATTER_GATHER);
        break;

    }
    if (core_if->dma_enable)
    {
#ifndef REMOVE_USB_LOG
        if (core_if->dma_desc_enable)
        {
            USB_PRINT_INFO0("dwc_otg_core_init:"" Using Descriptor DMA mode");
        }
        else
        {
            USB_PRINT_INFO0("dwc_otg_core_init:"" Using Buffer DMA mode");
        }
#endif
    }
    else
    {
        //USB_PRINT_INFO0("dwc_otg_core_init:"" Using Slave mode");
        core_if->dma_desc_enable = 0;
    }

    ahbcfg.b.dmaenable = core_if->dma_enable;
    DWC_WRITE_REG32(&global_regs->gahbcfg, ahbcfg.d32);


    //USB_PRINT_TRACE1("dwc_otg_core_init: core_if->hwcfg4.b.ded_fifo_en = %d", core_if->hwcfg4.b.ded_fifo_en);

    core_if->en_multiple_tx_fifo = core_if->hwcfg4.b.ded_fifo_en;

    core_if->pti_enh_enable = 0;
    core_if->multiproc_int_enable = 0;
    if (dbg)
    {
        USB_PRINT_TRACE2("dwc_otg_core_init:"" Periodic Transfer Interrupt Enhancement - %d"" Multiprocessor Interrupt Enhancement - %d",
                         core_if->pti_enh_enable, core_if->multiproc_int_enable);
    }


    /*
     * Program the GUSBCFG register.
     */
    usbcfg.d32 = DWC_READ_REG32(&global_regs->gusbcfg);
    // bbpro op_mode is DWC_MODE_NO_SRP_CAPABLE_DEVICE
    switch (core_if->hwcfg2.b.op_mode)
    {
    case DWC_MODE_NO_SRP_CAPABLE_DEVICE:
        usbcfg.b.hnpcap = 0;
        usbcfg.b.srpcap = 0;
        break;
    }

    DWC_WRITE_REG32(&global_regs->gusbcfg, usbcfg.d32);

    gotgctl_data_t gotgctl = {.d32 = 0 };
    gotgctl.b.otgver = 0;
    DWC_MODIFY_REG32(&core_if->core_global_regs->gotgctl, 0,
                     gotgctl.d32);


    usbcfg.d32 = DWC_READ_REG32(&core_if->core_global_regs->gusbcfg);

    usbcfg.b.force_dev_mode = 1;

    DWC_WRITE_REG32(&core_if->core_global_regs->gusbcfg, usbcfg.d32);
    DWC_MDELAY(OTG_IP_DELAY);
    //AddedByJD    (<<<)

    /* Enable common interrupts */
    dwc_otg_enable_common_interrupts(core_if);

    /* Do device or host intialization based on mode during PCD
     * and HCD initialization  */
    {
        //USB_PRINT_INFO0("dwc_otg_core_init:"" Device Mode");
        core_if->op_state = B_PERIPHERAL;

#ifdef DWC_DEVICE_ONLY
        dwc_otg_core_dev_init(core_if);
#endif
    }
    //USB_PRINT_INFO0("dwc_otg_core_init:"" END");
}

/**
 * This function enables the Device mode interrupts.
 *
 * @param core_if Programming view of DWC_otg controller
 */
void dwc_otg_enable_device_interrupts(dwc_otg_core_if_t *core_if)
{
    gintmsk_data_t intr_mask = {.d32 = 0 };
    dwc_otg_core_global_regs_t *global_regs = core_if->core_global_regs;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_CIL_CORE_INIT);

    //USB_PRINT_TRACE0("dwc_otg_enable_device_interrupts:"" ++");


    /* Disable all interrupts. */
    DWC_WRITE_REG32(&global_regs->gintmsk, 0);

    /* Clear any pending interrupts */
    DWC_WRITE_REG32(&global_regs->gintsts, 0xFFFFFFFF);

    /* Enable the common interrupts */
    dwc_otg_enable_common_interrupts(core_if);

    /* Enable interrupts */
    intr_mask.b.usbreset = 1;
    intr_mask.b.enumdone = 1;
    /* Disable Disconnect interrupt in Device mode */
    intr_mask.b.disconnect = 0;

    if (!core_if->multiproc_int_enable)
    {
        intr_mask.b.inepintr = 1;
        intr_mask.b.outepintr = 1;
    }

    intr_mask.b.erlysuspend = 1;

    if (core_if->en_multiple_tx_fifo == 0)
    {
        intr_mask.b.epmismatch = 1;
    }

    //intr_mask.b.incomplisoout = 1;
    if (!core_if->dma_desc_enable)
    {
        intr_mask.b.incomplisoin = 1;
    }

    /* Enable the ignore frame number for ISOC xfers - MAS */
    /* Disable to support high bandwith ISOC transfers - manukz */

#ifdef DWC_UTE_PER_IO
    if (core_if->dma_enable)
    {
        if (core_if->dma_desc_enable)
        {
            dctl_data_t dctl1 = {.d32 = 0 };
            dctl1.b.ifrmnum = 1;
            DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->
                             dctl, 0, dctl1.d32);
            DWC_DEBUG("----Enabled Ignore frame number (0x%08x)",
                      DWC_READ_REG32(&core_if->dev_if->
                                     dev_global_regs->dctl));
        }
    }
#endif

#ifdef DWC_EN_ISOC
    if (core_if->dma_enable)
    {
#if !DMA_DESC_ENABLE
        if (core_if->dma_desc_enable == 0)
        {
            if (core_if->pti_enh_enable)
            {
                dctl_data_t dctl = {.d32 = 0 };
                dctl.b.ifrmnum = 1;
                DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->dctl,
                                 0, dctl.d32);
            }
            else
            {
                intr_mask.b.incomplisoin = 1;
                intr_mask.b.incomplisoout = 1;
            }
        }
#endif
    }
    else
    {
        intr_mask.b.incomplisoin = 1;
        intr_mask.b.incomplisoout = 1;
    }
#endif /* DWC_EN_ISOC */

    /** @todo NGS: Should this be a module parameter? */
#ifdef USE_PERIODIC_EP
    intr_mask.b.isooutdrop = 1;
    intr_mask.b.eopframe = 1;
    intr_mask.b.incomplisoin = 1;
    intr_mask.b.incomplisoout = 1;
#endif

    DWC_MODIFY_REG32(&global_regs->gintmsk, intr_mask.d32, intr_mask.d32);

    if (dbg)
    {
        USB_PRINT_TRACE1("dwc_otg_enable_device_interrupts:"" END, gintmsk=%08x",
                         DWC_READ_REG32(&global_regs->gintmsk));
    }
}

/**
 * This function initializes the DWC_otg controller registers for
 * device mode.
 *
 * @param core_if Programming view of DWC_otg controller
 *
 */
void dwc_otg_core_dev_init(dwc_otg_core_if_t *core_if)
{
    int TempCount;
    dwc_otg_core_global_regs_t *global_regs = core_if->core_global_regs;
    dwc_otg_dev_if_t *dev_if = core_if->dev_if;
    dcfg_data_t dcfg = {.d32 = 0 };
    grstctl_t resetctl = {.d32 = 0 };
    uint32_t rx_fifo_size;
    fifosize_data_t nptxfifosize = { 0 };
    fifosize_data_t txfifosize = { 0 };
    dthrctl_data_t dthrctl;
    gdfifocfg_data_t gdfifocfg = {.d32 = 0 };
    hwcfg3_data_t hwcfg3 = {.d32 = 0 };
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_CIL_CORE_INIT);

    //USB_PRINT_INFO0("dwc_otg_core_dev_init:"" ++");
    TempCount = hwcfg3.d32;//AddedByJD
    /* Restart the Phy Clock */
    pcgcctl_data_t pcgcctl = {.d32 = 0 };
    /* Restart the Phy Clock */
    pcgcctl.b.stoppclk = 1;
    DWC_MODIFY_REG32(core_if->pcgcctl, pcgcctl.d32, 0);
    DWC_UDELAY(10);

    /* Device configuration register */
    init_devspd(core_if);
    dcfg.d32 = DWC_READ_REG32(&dev_if->dev_global_regs->dcfg);
    dcfg.b.descdma = (core_if->dma_desc_enable) ? 1 : 0;
    dcfg.b.perfrint = DWC_DCFG_FRAME_INTERVAL_80;

    DWC_WRITE_REG32(&dev_if->dev_global_regs->dcfg, dcfg.d32);

    /* Configure data FIFO sizes */
    if (core_if->hwcfg2.b.dynamic_fifo && core_capacity_dynamic_fifo_enable())
    {

#ifdef DWC_UTE_CFI
        core_if->pwron_rxfsiz = DWC_READ_REG32(&global_regs->grxfsiz);
        core_if->init_rxfsiz = core_capacity_ep_rx_fifo_size_get();
#endif
        rx_fifo_size = core_capacity_ep_rx_fifo_size_get();
        DWC_WRITE_REG32(&global_regs->grxfsiz, rx_fifo_size);
        if (dbg)
        {
            USB_PRINT_TRACE1("dwc_otg_core_dev_init:"" new grxfsiz=%08x",
                             DWC_READ_REG32(&global_regs->grxfsiz));
        }

        /** Set Periodic Tx FIFO Mask all bits 0 */
        core_if->p_tx_msk = 0;

        /** Set Tx FIFO Mask all bits 0 */
        core_if->tx_msk = 0;

        /*
         * Tx FIFOs These FIFOs are numbered from 1 to 15.
         * Indexes of the FIFO size module parameters in the
         * dev_tx_fifo_size array and the FIFO size registers in
         * the dtxfsiz array run from 0 to 14.
         */

        /* Non-periodic Tx FIFO */
        if (dbg)
        {
            USB_PRINT_TRACE1("dwc_otg_core_dev_init:"" initial gnptxfsiz=%08x",
                             DWC_READ_REG32(&global_regs->gnptxfsiz));
        }

#ifdef DWC_UTE_CFI
        core_if->pwron_gnptxfsiz =
            (DWC_READ_REG32(&global_regs->gnptxfsiz) >> 16);
        core_if->init_gnptxfsiz =
            params->dev_nperio_tx_fifo_size;
#endif
        nptxfifosize.b.depth = core_capacity_epn_tx_fifo_size_get(0);
        nptxfifosize.b.startaddr = core_capacity_ep_rx_fifo_size_get();

        DWC_WRITE_REG32(&global_regs->gnptxfsiz, nptxfifosize.d32);
        if (dbg)
        {

            USB_PRINT_TRACE1("dwc_otg_core_dev_init:"" new gnptxfsiz=%08x",
                             DWC_READ_REG32(&global_regs->gnptxfsiz));
        }
        txfifosize.b.startaddr =
            nptxfifosize.b.startaddr + nptxfifosize.b.depth;

        for (TempCount = 0; TempCount < core_if->hwcfg4.b.num_in_eps; TempCount++)
        {

            txfifosize.b.depth =
                core_capacity_epn_tx_fifo_size_get(TempCount + 1);
            if (dbg)
            {

                USB_PRINT_TRACE2("dwc_otg_core_dev_init:"" initial dtxfsiz[%d]=%08x",
                                 TempCount, DWC_READ_REG32(&global_regs->dtxfsiz[TempCount]));
            }
#ifdef DWC_UTE_CFI
            core_if->pwron_txfsiz[i] =
                (DWC_READ_REG32
                 (&global_regs->dtxfsiz[i]) >> 16);
            core_if->init_txfsiz[i] =
                params->dev_tx_fifo_size[i];
#endif
            DWC_WRITE_REG32(&global_regs->dtxfsiz[TempCount],
                            txfifosize.d32);
            if (dbg)
            {

                USB_PRINT_TRACE2("dwc_otg_core_dev_init:"" new dtxfsiz[%d]=%08x",
                                 TempCount, DWC_READ_REG32(&global_regs->dtxfsiz[TempCount]));
            }

            txfifosize.b.startaddr += txfifosize.b.depth;
        }

        /* Calculating DFIFOCFG for Device mode to include RxFIFO and NPTXFIFO
         * Before 3.00a EpInfoBase was being configured in ep enable/disable
         * routine as well. Starting from 3.00a it will be set to the end of
         * allocated FIFO space here due to ep 0 OUT always keeping enabled
         */
        gdfifocfg.d32 = DWC_READ_REG32(&global_regs->gdfifocfg);
        hwcfg3.d32 = DWC_READ_REG32(&global_regs->ghwcfg3);
        gdfifocfg.b.gdfifocfg = (DWC_READ_REG32(&global_regs->ghwcfg3) >> 16);
        DWC_WRITE_REG32(&global_regs->gdfifocfg, gdfifocfg.d32);

        gdfifocfg.b.epinfobase = txfifosize.b.startaddr;
        DWC_WRITE_REG32(&global_regs->gdfifocfg, gdfifocfg.d32);
    }

    /* Flush the FIFOs */
    dwc_otg_flush_tx_fifo(core_if, 0x10);   /* all Tx FIFOs */
    dwc_otg_flush_rx_fifo(core_if);

    /* Flush the Learning Queue. */
    resetctl.b.intknqflsh = 1;
    DWC_WRITE_REG32(&core_if->core_global_regs->grstctl, resetctl.d32);

    /* Clear all pending Device Interrupts */
    /** @todo - if the condition needed to be checked
     *  or in any case all pending interrutps should be cleared?
     */
    if (core_if->multiproc_int_enable)
    {
        for (TempCount = 0; TempCount < core_if->dev_if->num_in_eps; ++TempCount)
        {
            DWC_WRITE_REG32(&dev_if->dev_global_regs->diepeachintmsk[TempCount], 0);
        }

        for (TempCount = 0; TempCount < core_if->dev_if->num_out_eps; ++TempCount)
        {
            DWC_WRITE_REG32(&dev_if->dev_global_regs->doepeachintmsk[TempCount], 0);
        }

        DWC_WRITE_REG32(&dev_if->dev_global_regs->deachint, 0xFFFFFFFF);
        DWC_WRITE_REG32(&dev_if->dev_global_regs->deachintmsk, 0);
    }
    else
    {
        DWC_WRITE_REG32(&dev_if->dev_global_regs->diepmsk, 0);
        DWC_WRITE_REG32(&dev_if->dev_global_regs->doepmsk, 0);
        DWC_WRITE_REG32(&dev_if->dev_global_regs->daint, 0xFFFFFFFF);
        DWC_WRITE_REG32(&dev_if->dev_global_regs->daintmsk, 0);
    }

    for (TempCount = 0; TempCount <= dev_if->num_in_eps; TempCount++)
    {
        depctl_data_t depctl;
        depctl.d32 = DWC_READ_REG32(&dev_if->in_ep_regs[TempCount]->diepctl);
        if (depctl.b.epena)
        {
            depctl.d32 = 0;
            depctl.b.epdis = 1;
            depctl.b.snak = 1;
        }
        else
        {
            depctl.d32 = 0;
        }

        DWC_WRITE_REG32(&dev_if->in_ep_regs[TempCount]->diepctl, depctl.d32);
        DWC_WRITE_REG32(&dev_if->in_ep_regs[TempCount]->dieptsiz, 0);
        DWC_WRITE_REG32(&dev_if->in_ep_regs[TempCount]->diepdma, 0);
        DWC_WRITE_REG32(&dev_if->in_ep_regs[TempCount]->diepint, 0xFF);
    }

    for (TempCount = 1; TempCount <= dev_if->num_out_eps; TempCount++)
    {
        depctl_data_t depctl;
        depctl.d32 = DWC_READ_REG32(&dev_if->out_ep_regs[TempCount]->doepctl);
        if (depctl.b.epena)
        {
            int j = 0;
            dctl_data_t dctl = {.d32 = 0 };
            gintmsk_data_t gintsts = {.d32 = 0 };
            doepint_data_t doepint = {.d32 = 0 };
            dctl.b.sgoutnak = 1;
            DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->dctl, 0, dctl.d32);
#if !DMA_ENABLE
            device_grxsts_data_t status;
            if (!core_if->dma_enable)
            {
                do
                {
                    j++;
                    DWC_UDELAY(10);
                    gintsts.d32 = DWC_READ_REG32(&core_if->core_global_regs->gintsts);
                    if (j == 100000)
                    {
                        break;
                    }
                }
                while (!gintsts.b.rxstsqlvl);
                status.d32 = DWC_READ_REG32(&global_regs->grxstsp);
                if (status.b.pktsts == DWC_DSTS_GOUT_NAK)
                {
                    USB_PRINT_WARN0("dwc_otg_core_dev_init:"" Global OUT NAK");
                }
                gintsts.d32 = 0;
                gintsts.b.rxstsqlvl = 1;
                DWC_WRITE_REG32(&global_regs->gintsts, gintsts.d32);
            }
#endif
            j = 0;
            do
            {
                j++;
                DWC_UDELAY(10);
                gintsts.d32 = DWC_READ_REG32(&core_if->core_global_regs->gintsts);
                if (j == 100000)
                {
                    break;
                }
            }
            while (!gintsts.b.goutnakeff);
            gintsts.d32 = 0;
            gintsts.b.goutnakeff = 1;
            DWC_WRITE_REG32(&core_if->core_global_regs->gintsts, gintsts.d32);

            depctl.d32 = 0;
            depctl.b.epdis = 1;
            depctl.b.snak = 1;
            j = 0;
            DWC_WRITE_REG32(&core_if->dev_if->out_ep_regs[TempCount]->doepctl, depctl.d32);
            do
            {
                j++;
                DWC_UDELAY(10);
                doepint.d32 =
                    DWC_READ_REG32(&core_if->dev_if->out_ep_regs[TempCount]->doepint);
                if (j == 100000)
                {
                    break;
                }
            }
            while (!doepint.b.epdisabled);

            doepint.b.epdisabled = 1;
            DWC_WRITE_REG32(&core_if->dev_if->out_ep_regs[TempCount]->doepint, doepint.d32);

            dctl.d32 = 0;
            dctl.b.cgoutnak = 1;
            DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->dctl, 0, dctl.d32);
        }
        else
        {
            depctl.d32 = 0;
        }

        DWC_WRITE_REG32(&dev_if->out_ep_regs[TempCount]->doepctl, depctl.d32);
        DWC_WRITE_REG32(&dev_if->out_ep_regs[TempCount]->doeptsiz, 0);
        DWC_WRITE_REG32(&dev_if->out_ep_regs[TempCount]->doepdma, 0);
        DWC_WRITE_REG32(&dev_if->out_ep_regs[TempCount]->doepint, 0xFF);
    }

    if (core_if->en_multiple_tx_fifo && core_if->dma_enable)
    {
        dev_if->non_iso_tx_thr_en = 0;
        dev_if->iso_tx_thr_en = 0;
        dev_if->rx_thr_en = 0;

        dev_if->rx_thr_length = 0;
        dev_if->tx_thr_length = 0;

        dev_if->setup_desc_index = 0;

        dthrctl.d32 = 0;
        dthrctl.b.non_iso_thr_en = dev_if->non_iso_tx_thr_en;
        dthrctl.b.iso_thr_en = dev_if->iso_tx_thr_en;
        dthrctl.b.tx_thr_len = dev_if->tx_thr_length;
        dthrctl.b.rx_thr_en = dev_if->rx_thr_en;
        dthrctl.b.rx_thr_len = dev_if->rx_thr_length;
        dthrctl.b.ahb_thr_ratio = 0;

        DWC_WRITE_REG32(&dev_if->dev_global_regs->dtknqr3_dthrctl,
                        dthrctl.d32);
        if (dbg)
        {
            USB_PRINT_TRACE5("dwc_otg_core_dev_init:"" Non ISO Tx Thr - %d, ISO Tx Thr - %dRx Thr - %d, Tx Thr Len - %d, Rx Thr Len - %d",
                             dthrctl.b.non_iso_thr_en, dthrctl.b.iso_thr_en,
                             dthrctl.b.rx_thr_en, dthrctl.b.tx_thr_len,
                             dthrctl.b.rx_thr_len);
        }

    }

    dwc_otg_enable_device_interrupts(core_if);

    {
        diepmsk_data_t msk = {.d32 = 0 };
        msk.b.txfifoundrn = 1;
        if (core_if->multiproc_int_enable)
        {
            DWC_MODIFY_REG32(&dev_if->dev_global_regs->diepeachintmsk[0],
                             msk.d32, msk.d32);
        }
        else
        {
            DWC_MODIFY_REG32(&dev_if->dev_global_regs->diepmsk,
                             msk.d32, msk.d32);
        }
    }

    if (core_if->multiproc_int_enable)
    {
        /* Set NAK on Babble */
        dctl_data_t dctl = {.d32 = 0 };
        dctl.b.nakonbble = 1;
        DWC_MODIFY_REG32(&dev_if->dev_global_regs->dctl, 0, dctl.d32);
    }

    // if (core_if->snpsid >= OTG_CORE_REV_2_94a)
    // {
    //     dctl_data_t dctl = {.d32 = 0 };
    //     dctl.d32 = DWC_READ_REG32(&dev_if->dev_global_regs->dctl);
    //     dctl.b.sftdiscon = 0;
    //     DWC_WRITE_REG32(&dev_if->dev_global_regs->dctl, dctl.d32);
    //     DWC_MDELAY(OTG_IP_DELAY_2);
    //     if (dbg)
    //     {

    //         USB_PRINT_TRACE1("dwc_otg_core_dev_init:"" gintsts(0x14):%08x",
    //                          DWC_READ_REG32(0x14));
    //     }
    // }

}

#if !DMA_DESC_ENABLE
void ep_xfer_timeout(void *ptr)
{
    ep_xfer_info_t *xfer_info = (ep_xfer_info_t *) ptr;
    int ep_num = 0;
    dctl_data_t dctl = {.d32 = 0 };
    gintsts_data_t gintsts = {.d32 = 0 };
    gintmsk_data_t gintmsk = {.d32 = 0 };

    if (!xfer_info || !xfer_info->ep)
    {
        USB_PRINT_ERROR2("ep_xfer_timeout:"" xfer_info = %p, xfer_info->ep = %p", xfer_info,
                         (xfer_info ? xfer_info->ep : NULL));
        return;
    }

    ep_num = xfer_info->ep->num;
    USB_PRINT_WARN1("ep_xfer_timeout:"" timeout on endpoit %d", ep_num);
    /* Put the sate to 2 as it was time outed */
    xfer_info->state = 2;

    dctl.d32 =
        DWC_READ_REG32(&xfer_info->core_if->dev_if->dev_global_regs->dctl);
    gintsts.d32 =
        DWC_READ_REG32(&xfer_info->core_if->core_global_regs->gintsts);
    gintmsk.d32 =
        DWC_READ_REG32(&xfer_info->core_if->core_global_regs->gintmsk);

    if (!gintmsk.b.goutnakeff)
    {
        /* Unmask it */
        gintmsk.b.goutnakeff = 1;
        DWC_WRITE_REG32(&xfer_info->core_if->core_global_regs->gintmsk,
                        gintmsk.d32);

    }

    if (!gintsts.b.goutnakeff)
    {
        dctl.b.sgoutnak = 1;
    }
    DWC_WRITE_REG32(&xfer_info->core_if->dev_if->dev_global_regs->dctl,
                    dctl.d32);

}
#endif

/**
 * Gets the current USB frame number. This is the frame number from the last
 * SOF packet.
 */
uint32_t dwc_otg_get_frame_number(dwc_otg_core_if_t *core_if)
{
    dsts_data_t dsts;
    dsts.d32 = DWC_READ_REG32(&core_if->dev_if->dev_global_regs->dsts);

    /* read current frame/microframe number from DSTS register */
    return dsts.b.soffn;
}

/**
 * Calculates and gets the frame Interval value of HFIR register according PHY
 * type and speed.The application can modify a value of HFIR register only after
 * the Port Enable bit of the Host Port Control and Status register
 * (HPRT.PrtEnaPort) has been set.
*/

uint32_t calc_frame_interval(dwc_otg_core_if_t *core_if)
{
    gusbcfg_data_t usbcfg;
    hwcfg2_data_t hwcfg2;
    hprt0_data_t hprt0;
    int clock = 60;     // default value
    usbcfg.d32 = DWC_READ_REG32(&core_if->core_global_regs->gusbcfg);
    hwcfg2.d32 = DWC_READ_REG32(&core_if->core_global_regs->ghwcfg2);
    hprt0.d32 = DWC_READ_REG32(core_if->host_if->hprt0);
    if (!usbcfg.b.physel && usbcfg.b.ulpi_utmi_sel && !usbcfg.b.phyif)
    {
        clock = 60;
    }
    if (usbcfg.b.physel && hwcfg2.b.fs_phy_type == 3)
    {
        clock = 48;
    }
    if (!usbcfg.b.phylpwrclksel && !usbcfg.b.physel &&
        !usbcfg.b.ulpi_utmi_sel && usbcfg.b.phyif)
    {
        clock = 30;
    }
    if (!usbcfg.b.phylpwrclksel && !usbcfg.b.physel &&
        !usbcfg.b.ulpi_utmi_sel && !usbcfg.b.phyif)
    {
        clock = 60;
    }
    if (usbcfg.b.phylpwrclksel && !usbcfg.b.physel &&
        !usbcfg.b.ulpi_utmi_sel && usbcfg.b.phyif)
    {
        clock = 48;
    }
    if (usbcfg.b.physel && !usbcfg.b.phyif && hwcfg2.b.fs_phy_type == 2)
    {
        clock = 48;
    }
    if (usbcfg.b.physel && hwcfg2.b.fs_phy_type == 1)
    {
        clock = 48;
    }
    if (hprt0.b.prtspd == 0)
        /* High speed case */
    {
        return 125 * clock;
    }
    else
        /* FS/LS case */
    {
        return 1000 * clock;
    }
}

/**
 * This function reads a setup packet from the Rx FIFO into the destination
 * buffer. This function is called from the Rx Status Queue Level (RxStsQLvl)
 * Interrupt routine when a SETUP packet has been received in Slave mode.
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param dest Destination buffer for packet data.
 */
void dwc_otg_read_setup_packet(dwc_otg_core_if_t *core_if, uint32_t *dest)
{
    device_grxsts_data_t status;
    /* Get the 8 bytes of a setup transaction data */

    USB_PRINT_INFO0("dwc_otg_read_setup_packet:"" ++");

    /* Pop 2 DWORDS off the receive data FIFO into memory */
    dest[0] = DWC_READ_REG32(core_if->data_fifo[0]);
    dest[1] = DWC_READ_REG32(core_if->data_fifo[0]);
    if (core_if->snpsid >= OTG_CORE_REV_3_00a)
    {
        status.d32 =
            DWC_READ_REG32(&core_if->core_global_regs->grxstsp);
        USB_PRINT_INFO5("dwc_otg_read_setup_packet:"" EP:%d BCnt:%d "
                        "pktsts:%x Frame:%d(0x%0x)",
                        status.b.epnum, status.b.bcnt, status.b.pktsts,
                        status.b.fn, status.b.fn);

    }
}

/**
 * This function enables EP0 OUT to receive SETUP packets and configures EP0
 * IN for transmitting packets. It is normally called when the
 * "Enumeration Done" interrupt occurs.
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param ep The EP0 data.
 */
void dwc_otg_ep0_activate(dwc_otg_core_if_t *core_if, dwc_ep_t *ep)
{
    dwc_otg_dev_if_t *dev_if = core_if->dev_if;
    dsts_data_t dsts;
    depctl_data_t diepctl;
    depctl_data_t doepctl;
    dctl_data_t dctl = {.d32 = 0 };
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_EO0);

    //USB_PRINT_TRACE1("dwc_otg_ep0_activate:"" ++ dctl=%x",
    //                 DWC_READ_REG32(&dev_if->dev_global_regs->dctl));

    ep->stp_rollover = 0;
    /* Read the Device Status and Endpoint 0 Control registers */
    dsts.d32 = DWC_READ_REG32(&dev_if->dev_global_regs->dsts);
    diepctl.d32 = DWC_READ_REG32(&dev_if->in_ep_regs[0]->diepctl);
    doepctl.d32 = DWC_READ_REG32(&dev_if->out_ep_regs[0]->doepctl);

    /* Set the MPS of the IN EP based on the enumeration speed */
    switch (dsts.b.enumspd)
    {
    case DWC_DSTS_ENUMSPD_HS_PHY_30MHZ_OR_60MHZ:
    case DWC_DSTS_ENUMSPD_FS_PHY_30MHZ_OR_60MHZ:
    case DWC_DSTS_ENUMSPD_FS_PHY_48MHZ:
        diepctl.b.mps = DWC_DEP0CTL_MPS_64;
        break;
    case DWC_DSTS_ENUMSPD_LS_PHY_6MHZ:
        diepctl.b.mps = DWC_DEP0CTL_MPS_8;
        break;
    }

    USB_PRINT_TRACE2("dwc_otg_ep0_activate: dsts.enumspd = %d, dsts.mps = 0x%x",
                     dsts.b.enumspd, diepctl.b.mps);
    DWC_WRITE_REG32(&dev_if->in_ep_regs[0]->diepctl, diepctl.d32);

    /* Enable OUT EP for receive */
    if (core_if->snpsid <= OTG_CORE_REV_2_94a)
    {
        doepctl.b.epena = 1;
        DWC_WRITE_REG32(&dev_if->out_ep_regs[0]->doepctl, doepctl.d32);
    }

    dctl.b.cgnpinnak = 1;
    DWC_MODIFY_REG32(&dev_if->dev_global_regs->dctl, dctl.d32, dctl.d32);

    if (dbg)
    {
        USB_PRINT_TRACE3("dwc_otg_ep0_activate: doepctl0=%0x, diepctl0=%0x, dctl=%x",
                         DWC_READ_REG32(&dev_if->out_ep_regs[0]->doepctl),
                         DWC_READ_REG32(&dev_if->in_ep_regs[0]->diepctl), DWC_READ_REG32(&dev_if->dev_global_regs->dctl));
    }

}

/**
 * This function activates an EP.  The Device EP control register for
 * the EP is configured as defined in the ep structure. Note: This
 * function is not used for EP0.
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param ep The EP to activate.
 */
void dwc_otg_ep_activate(dwc_otg_core_if_t *core_if, dwc_ep_t *ep)
{
    dwc_otg_dev_if_t *dev_if = core_if->dev_if;
    depctl_data_t depctl;
    volatile uint32_t *addr;
    daint_data_t daintmsk = {.d32 = 0 };
    dcfg_data_t dcfg;
    uint8_t i;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_CIL);
    //USB_PRINT_INFO2("dwc_otg_ep_activate:"" EP%d-%d", ep->num, ep->is_in);

#ifdef DWC_UTE_PER_IO
    ep->xiso_frame_num = 0xFFFFFFFF;
    ep->xiso_active_xfers = 0;
    ep->xiso_queued_xfers = 0;
#endif
    /* Read DEPCTLn register */
    if (ep->is_in == 1)
    {
        addr = &dev_if->in_ep_regs[ep->num]->diepctl;
        daintmsk.ep.in = 1 << ep->num;
    }
    else
    {
        addr = &dev_if->out_ep_regs[ep->num]->doepctl;
        daintmsk.ep.out = 1 << ep->num;
    }

    /* If the EP is already active don't change the EP Control
     * register. */
    depctl.d32 = DWC_READ_REG32(addr);
    if (!depctl.b.usbactep)
    {
        depctl.b.mps = ep->maxpacket;
        depctl.b.eptype = ep->type;
        depctl.b.txfnum = ep->tx_fifo_num;

//        if (ep->type == DWC_OTG_EP_TYPE_ISOC)
//        {
//            depctl.b.setd0pid = 1;
//        }
//        else
        {
            depctl.b.setd0pid = 1;
        }
        depctl.b.usbactep = 1;

        /* Update nextep_seq array and EPMSCNT in DCFG */
        if (!(depctl.b.eptype & 1) && (ep->is_in == 1))     // NP IN EP
        {
            /* control & bulk EP*/
            for (i = 0; i <= core_if->dev_if->num_in_eps; i++)
            {
                if (core_if->nextep_seq[i] == core_if->first_in_nextep_seq)
                {
                    break;
                }
            }
            core_if->nextep_seq[i] = ep->num;
            core_if->nextep_seq[ep->num] = core_if->first_in_nextep_seq;
            depctl.b.nextep = core_if->nextep_seq[ep->num];
            dcfg.d32 = DWC_READ_REG32(&dev_if->dev_global_regs->dcfg);
            dcfg.b.epmscnt++;
            DWC_WRITE_REG32(&dev_if->dev_global_regs->dcfg, dcfg.d32);
            if (dbg)
            {
                USB_PRINT_INFO2("dwc_otg_ep_activate:"" first_in_nextep_seq= %2d; nextep_seq[]:""num_in_eps = %d:",
                                core_if->first_in_nextep_seq, core_if->dev_if->num_in_eps);

                for (i = 0; i <= core_if->dev_if->num_in_eps; i++)
                {
                    USB_PRINT_INFO1("dwc_otg_ep_activate:"" ep%2d", core_if->nextep_seq[i]);
                }
            }

        }
        DWC_WRITE_REG32(addr, depctl.d32);
    }

    /* Enable the Interrupt for this EP */
    if (core_if->multiproc_int_enable)
    {
        if (ep->is_in == 1)
        {
            diepmsk_data_t diepmsk = {.d32 = 0 };
            diepmsk.b.xfercompl = 1;
            diepmsk.b.timeout = 1;
            diepmsk.b.epdisabled = 1;
            diepmsk.b.ahberr = 1;
            diepmsk.b.intknepmis = 1;
            if (!core_if->en_multiple_tx_fifo && core_if->dma_enable)
            {
                diepmsk.b.intknepmis = 0;
            }
            diepmsk.b.txfifoundrn = 1;  //?????
            if (ep->type == DWC_OTG_EP_TYPE_ISOC)
            {
//                diepmsk.b.nak = 1;
            }

            DWC_WRITE_REG32(&dev_if->dev_global_regs->diepeachintmsk[ep->num], diepmsk.d32);

        }
        else
        {
            doepmsk_data_t doepmsk = {.d32 = 0 };
            doepmsk.b.xfercompl = 1;
            doepmsk.b.ahberr = 1;
            doepmsk.b.epdisabled = 1;
            doepmsk.b.outpkterr = 1;
            if (ep->type == DWC_OTG_EP_TYPE_ISOC)
            {
                doepmsk.b.outtknepdis = 1;
            }

            DWC_WRITE_REG32(&dev_if->dev_global_regs->doepeachintmsk[ep->num], doepmsk.d32);
        }
        DWC_MODIFY_REG32(&dev_if->dev_global_regs->deachintmsk,
                         0, daintmsk.d32);
    }
    else
    {
        if (ep->type == DWC_OTG_EP_TYPE_ISOC)
        {
            if (ep->is_in)
            {
//                diepmsk_data_t diepmsk = {.d32 = 0 };
//                diepmsk.b.nak = 1;
//                DWC_MODIFY_REG32(&dev_if->dev_global_regs->diepmsk, 0, diepmsk.d32);
            }
            else
            {
                /* data book show this information !!! */
                /* Applies to control OUT endpoints only. */
                doepmsk_data_t doepmsk = {.d32 = 0 };
                doepmsk.b.outtknepdis = 1;
                DWC_MODIFY_REG32(&dev_if->dev_global_regs->doepmsk, 0, doepmsk.d32);
            }
        }
        DWC_MODIFY_REG32(&dev_if->dev_global_regs->daintmsk,
                         0, daintmsk.d32);
    }

    ep->stall_clear_flag = 0;
    if (dbg)
    {

        USB_PRINT_INFO4("dwc_otg_ep_activate:"" EP%d-%d,active = %d,DAINTMSK = %08x",
                        ep->num,
                        ep->is_in,
                        ep->active,
                        DWC_READ_REG32(&dev_if->dev_global_regs->daintmsk));
    }



    dctl_data_t dctl = {.d32 = 0 };
    dctl.d32 = DWC_READ_REG32(&core_if->dev_if->dev_global_regs->dctl);
    USB_PRINT_INFO1("dwc_otg_ep_activate: dctl = %x", dctl.d32);

#ifdef _IGNORE_FRM_NUM_
    dctl.b.ifrmnum = 1;
    DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->dctl, 0, dctl.d32);
    USB_PRINT_INFO1("dwc_otg_ep_activate: dctl = %x", dctl.d32);
#endif
    return;
}

/**
 * This function deactivates an EP. This is done by clearing the USB Active
 * EP bit in the Device EP control register. Note: This function is not used
 * for EP0. EP0 cannot be deactivated.
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param ep The EP to deactivate.
 */
int dwc_otg_ep_deactivate(dwc_otg_core_if_t *core_if, dwc_ep_t *ep)
{
    depctl_data_t depctl = {.d32 = 0 };
    volatile uint32_t *addr;
    daint_data_t daintmsk = {.d32 = 0 };
    dcfg_data_t dcfg;
    uint8_t i = 0;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_CIL);
    uint8_t loop = 0;
    int status = 0;

#ifdef DWC_UTE_PER_IO
    ep->xiso_frame_num = 0xFFFFFFFF;
    ep->xiso_active_xfers = 0;
    ep->xiso_queued_xfers = 0;
#endif

    /* Read DEPCTLn register */
    if (ep->is_in == 1)
    {
        addr = &core_if->dev_if->in_ep_regs[ep->num]->diepctl;
        daintmsk.ep.in = 1 << ep->num;
    }
    else
    {
        addr = &core_if->dev_if->out_ep_regs[ep->num]->doepctl;
        daintmsk.ep.out = 1 << ep->num;
    }

    depctl.d32 = DWC_READ_REG32(addr);

    depctl.b.usbactep = 0;

    /* Update nextep_seq array and EPMSCNT in DCFG */
    if (!(depctl.b.eptype & 1) && ep->is_in == 1)   // NP EP IN
    {
        for (i = 0; i <= core_if->dev_if->num_in_eps; i++)
        {
            if (core_if->nextep_seq[i] == ep->num)
            {
                break;
            }
        }
        core_if->nextep_seq[i] = core_if->nextep_seq[ep->num];
        if (core_if->first_in_nextep_seq == ep->num)
        {
            core_if->first_in_nextep_seq = i;
        }
        core_if->nextep_seq[ep->num] = 0xff;
        depctl.b.nextep = 0;
        dcfg.d32 =
            DWC_READ_REG32(&core_if->dev_if->dev_global_regs->dcfg);
        dcfg.b.epmscnt--;
        DWC_WRITE_REG32(&core_if->dev_if->dev_global_regs->dcfg,
                        dcfg.d32);

        USB_PRINT_INFO1("dwc_otg_ep_deactivate:"" first_in_nextep_seq= %2d; nextep_seq[]:",
                        core_if->first_in_nextep_seq);
        for (i = 0; i <= core_if->dev_if->num_in_eps; i++)
        {
            USB_PRINT_INFO1("dwc_otg_ep_deactivate:"" %2d", core_if->nextep_seq[i]);
        }
    }

    if (ep->is_in == 1)
    {
        depctl.b.txfnum = 0;
    }

    if (core_if->dma_desc_enable)
    {
        depctl.b.epdis = 1;
    }

    DWC_WRITE_REG32(addr, depctl.d32);
    depctl.d32 = DWC_READ_REG32(addr);
    if (core_if->dma_enable && depctl.b.epena)
    {
        depctl_data_t depctl = {.d32 = 0 };
        if (ep->is_in)
        {
            diepint_data_t diepint = {.d32 = 0 };

            depctl.b.snak = 1;
            DWC_WRITE_REG32(&core_if->dev_if->in_ep_regs[ep->num]->diepctl, depctl.d32);
            do
            {
                DWC_UDELAY(10);
                diepint.d32 =
                    DWC_READ_REG32(&core_if->dev_if->in_ep_regs[ep->num]->diepint);
                loop++;
                if (loop >= SNAK_EFFECT_CHECK_MAX_CNT)
                {
                    USB_PRINT_ERROR0("wait inepnakeff timeout");
                    status = -DWC_E_IO;
                    break;
                }
            }
            while (!diepint.b.inepnakeff);
            diepint.b.inepnakeff = 1;
            DWC_WRITE_REG32(&core_if->dev_if->in_ep_regs[ep->num]->diepint, diepint.d32);
            depctl.d32 = 0;
            depctl.b.epdis = 1;
            depctl.b.txfnum = 0;
            depctl.b.usbactep = 0;
            DWC_WRITE_REG32(&core_if->dev_if->in_ep_regs[ep->num]->diepctl, depctl.d32);
            loop = 0;
            do
            {
                DWC_UDELAY(10);
                diepint.d32 =
                    DWC_READ_REG32(&core_if->dev_if->in_ep_regs[ep->num]->diepint);
                loop++;
                if (loop >= SNAK_EFFECT_CHECK_MAX_CNT)
                {
                    USB_PRINT_ERROR0("wait epdisabled timeout");
                    status = -DWC_E_IO;
                    break;
                }
            }
            while (!diepint.b.epdisabled);
            diepint.b.epdisabled = 1;
            DWC_WRITE_REG32(&core_if->dev_if->in_ep_regs[ep->num]->diepint, diepint.d32);
        }
        else
        {
            dctl_data_t dctl = {.d32 = 0};
            gintmsk_data_t gintsts = {.d32 = 0};
            doepint_data_t doepint = {.d32 = 0};
            dctl.b.sgoutnak = 1;
            DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->dctl, 0, dctl.d32);
            do
            {
                DWC_UDELAY(10);
                gintsts.d32 = DWC_READ_REG32(&core_if->core_global_regs->gintsts);
            }
            while (!gintsts.b.goutnakeff);
            gintsts.d32 = 0;
            gintsts.b.goutnakeff = 1;
            DWC_WRITE_REG32(&core_if->core_global_regs->gintsts, gintsts.d32);

            depctl.d32 = 0;
            depctl.b.epdis = 1;
            depctl.b.snak = 1;
            DWC_WRITE_REG32(&core_if->dev_if->out_ep_regs[ep->num]->doepctl, depctl.d32);
            do
            {
                DWC_UDELAY(10);
                doepint.d32 = DWC_READ_REG32(&core_if->dev_if->out_ep_regs[ep->num]->doepint);
            }
            while (!doepint.b.epdisabled);

            doepint.b.epdisabled = 1;
            DWC_WRITE_REG32(&core_if->dev_if->out_ep_regs[ep->num]->doepint, doepint.d32);

            dctl.d32 = 0;
            dctl.b.cgoutnak = 1;
            DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->dctl, 0, dctl.d32);

            depctl.b.usbactep = 0;
            DWC_WRITE_REG32(&core_if->dev_if->out_ep_regs[ep->num]->doepctl, depctl.d32);
        }
    }

    /* Disable the Interrupt for this EP */
    if (core_if->multiproc_int_enable)
    {
        DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->deachintmsk,
                         daintmsk.d32, 0);

        if (ep->is_in == 1)
        {
            DWC_WRITE_REG32(&core_if->dev_if->dev_global_regs->diepeachintmsk[ep->num], 0);
        }
        else
        {
            DWC_WRITE_REG32(&core_if->dev_if->dev_global_regs->doepeachintmsk[ep->num], 0);
        }
    }
    else
    {
        DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->daintmsk,
                         daintmsk.d32, 0);

        if (ep->is_in == 1)
        {
            uint32_t epint = DWC_READ_REG32(&core_if->dev_if->in_ep_regs[ep->num]->diepint);
            DWC_WRITE_REG32(&core_if->dev_if->in_ep_regs[ep->num]->diepint, epint);
        }
        else
        {
            uint32_t epint = DWC_READ_REG32(&core_if->dev_if->out_ep_regs[ep->num]->doepint);
            DWC_WRITE_REG32(&core_if->dev_if->out_ep_regs[ep->num]->doepint, epint);
        }
    }

    if (dbg)
    {
        if (ep->is_in == 1)
        {
            USB_PRINT_TRACE3("dwc_otg_ep_deactivate: in ep%d, dctl %x, diepint %x",
                             ep->num, DWC_READ_REG32(addr),
                             DWC_READ_REG32(&core_if->dev_if->in_ep_regs[ep->num]->diepint));
        }
        else
        {
            USB_PRINT_TRACE3("dwc_otg_ep_deactivate: out ep%d, dctl %x, doepint %x",
                             ep->num, DWC_READ_REG32(addr),
                             DWC_READ_REG32(&core_if->dev_if->out_ep_regs[ep->num]->doepint));
        }

    }

    return status;
}

/**
 * This function initializes dma descriptor chain.
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param ep The EP to start the transfer on.
 */
USB_USER_SPEC_SECTION
void init_dma_desc_chain(dwc_otg_core_if_t *core_if, dwc_ep_t *ep)
{
    dwc_otg_dev_dma_desc_t *dma_desc;
    uint32_t offset;
    uint32_t xfer_est;
    int i;
    unsigned maxxfer_local, total_len;

    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_CIL);
    if (dbg)
    {
        USB_PRINT_TRACE5("init_dma_desc_chain: 0, ep->num  = 0x%x, ep->is_in = 0x%x,ep->maxpacket = 0x%x,ep->xfer_len = 0x%x, ep->maxxfer = 0x%x",
                         ep->num, ep->is_in, ep->maxpacket, ep->xfer_len, ep->maxxfer);
    }
    //  [USB]init_dma_desc_chain: 0, ep->num  = 1, ep->is_in = 1,ep->maxpacket = 3,ep->xfer_len = 3
    if (!ep->is_in && ep->type == DWC_OTG_EP_TYPE_INTR &&
        (ep->maxpacket % 4))
    {
        maxxfer_local = ep->maxpacket;
        total_len = ep->xfer_len;
    }
    else
    {
        maxxfer_local = ep->maxxfer;//0xffff
        total_len = ep->total_len;//128
    }
#ifdef VERBOSE
    if (dbg)
    {
        USB_PRINT_TRACE2("init_dma_desc_chain: 1, ep->maxxfer = 0x%x,ep->total_len = 0x%x",
                         ep->maxxfer, ep->total_len);
    }
#endif
    ep->desc_cnt = (total_len / maxxfer_local) +
                   ((total_len % maxxfer_local) ? 1 : 0);

    if (!ep->desc_cnt)
    {
        ep->desc_cnt = 1;
    }

    if (ep->desc_cnt > MAX_DMA_DESC_CNT)
    {
        ep->desc_cnt = MAX_DMA_DESC_CNT;
    }

    dma_desc = ep->desc_addr;

    if (dbg)
    {
        USB_PRINT_TRACE4("init_dma_desc_chain: 1, desc_cnt = 0x%d, ep->desc_addr = 0x%x, maxxfer_local = 0x%x, ep->maxpacket = %x",
                         ep->desc_cnt, ep->desc_addr, maxxfer_local, ep->maxpacket);
    }

    if (maxxfer_local == ep->maxpacket)
    {
        if ((total_len % maxxfer_local) &&
            (total_len / maxxfer_local < MAX_DMA_DESC_CNT))
        {
            xfer_est = (ep->desc_cnt - 1) * maxxfer_local +
                       (total_len % maxxfer_local);
        }
        else
        {
            xfer_est = ep->desc_cnt * maxxfer_local;
        }
    }
    else
    {
        xfer_est = total_len;
    }
    offset = 0;
    for (i = 0; i < ep->desc_cnt; ++i)
    {
        dev_dma_desc_sts_t status = {.d32 = 0};
        /** DMA Descriptor Setup */
        if (xfer_est > maxxfer_local)
        {
//            USB_PRINT_TRACE2("init_dma_desc_chain: 2.1, xfer_est = %x,  maxxfer_local = %x", xfer_est,
//                             maxxfer_local);

            status.b.bytes = maxxfer_local;
            dma_desc->buf = ep->dma_addr + offset;
            status.b.bs = BS_HOST_READY;

            xfer_est -= maxxfer_local;
            offset += maxxfer_local;
        }
        else
        {
            //USB_PRINT_TRACE2("init_dma_desc_chain: 2.2, xfer_est = %x,  maxxfer_local = %x", xfer_est,
            //                 maxxfer_local);
            status.b.l = 1;
            status.b.ioc = 1;
            if (ep->is_in)
            {
                status.b.sp =
                    (xfer_est %
                     ep->maxpacket) ? 1 : ((ep->sent_zlp) ? 1 : 0);
                status.b.bytes = xfer_est;
            }
            else
            {
                if (maxxfer_local == ep->maxpacket)
                {
                    status.b.bytes = xfer_est;
                }
                else
                    status.b.bytes =
                        xfer_est + ((4 - (xfer_est & 0x3)) & 0x3);
            }

            dma_desc->buf = ep->dma_addr + offset;
            status.b.bs = BS_HOST_READY;
        }
        dma_desc->status.d32 = status.d32;
        //USB_PRINT_TRACE2("init_dma_desc_chain: 3, loop = %d,dma_desc->buf = %x ", i, dma_desc->buf);
        dma_desc++;
    }
}


/**
 * This function is called when to write ISOC data into appropriate dedicated
 * periodic FIFO.
 */
int32_t write_isoc_tx_fifo(dwc_otg_core_if_t *core_if, dwc_ep_t *dwc_ep)
{
    dwc_otg_dev_if_t *dev_if = core_if->dev_if;
    dtxfsts_data_t txstatus = {.d32 = 0 };
    uint32_t len = 0;
    int epnum = dwc_ep->num;
    int dwords;

    USB_PRINT_INFO1("write_isoc_tx_fifo:"" Dedicated TxFifo Empty: %d ", epnum);

    len = dwc_ep->xfer_len - dwc_ep->xfer_count;

    if (len > dwc_ep->maxpacket)
    {
        len = dwc_ep->maxpacket;
    }

    dwords = (len + 3) / 4;

    /* While there is space in the queue and space in the FIFO and
     * More data to tranfer, Write packets to the Tx FIFO */
    txstatus.d32 = DWC_READ_REG32(&dev_if->in_ep_regs[epnum]->dtxfsts);
    USB_PRINT_INFO2("write_isoc_tx_fifo:"" b4 dtxfsts[%d]=0x%08x", epnum, txstatus.d32);

    while (txstatus.b.txfspcavail >= dwords &&
           dwc_ep->xfer_count < dwc_ep->xfer_len && dwc_ep->xfer_len != 0)
    {
        /* Write the FIFO */
        dwc_otg_ep_write_packet(core_if, dwc_ep, 0);

        len = dwc_ep->xfer_len - dwc_ep->xfer_count;
        if (len > dwc_ep->maxpacket)
        {
            len = dwc_ep->maxpacket;
        }

        dwords = (len + 3) / 4;
        txstatus.d32 =
            DWC_READ_REG32(&dev_if->in_ep_regs[epnum]->dtxfsts);
        USB_PRINT_INFO2("write_isoc_tx_fifo:"" dtxfsts[%d]=0x%08x", epnum,
                        txstatus.d32);
    }

    USB_PRINT_INFO2("write_isoc_tx_fifo:"" b4 dtxfsts[%d]=0x%08x", epnum,
                    DWC_READ_REG32(&dev_if->in_ep_regs[epnum]->dtxfsts));

    return 1;
}

/**
 * This function does the setup for a data transfer for an EP and
 * starts the transfer. For an IN transfer, the packets will be
 * loaded into the appropriate Tx FIFO in the ISR. For OUT transfers,
 * the packets are unloaded from the Rx FIFO in the ISR.  the ISR.
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param ep The EP to start the transfer on.
 */
USB_USER_SPEC_SECTION
void dwc_otg_ep_start_transfer(dwc_otg_core_if_t *core_if, dwc_ep_t *ep)
{
    deptsiz_data_t deptsiz;
    depctl_data_t depctl;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_CIL);
    if (dbg)
    {
        USB_PRINT_TRACE7("dwc_otg_ep_start_transfer:"
                         "ep%d-%d xfer_len=%d xfer_cnt=%d "
                         "xfer_buff=%p start_xfer_buff=%p, total_len=%d",
                         ep->num, (ep->is_in), ep->xfer_len,
                         ep->xfer_count, ep->xfer_buff, ep->start_xfer_buff, ep->total_len);
    }

    /* IN endpoint */
    if (ep->is_in == 1)
    {
        dwc_otg_dev_in_ep_regs_t *in_regs =
            core_if->dev_if->in_ep_regs[ep->num];
#if !DMA_ENABLE
        gnptxsts_data_t gtxstatus;

        gtxstatus.d32 =
            DWC_READ_REG32(&core_if->core_global_regs->gnptxsts);

        if (core_if->en_multiple_tx_fifo == 0
            && gtxstatus.b.nptxqspcavail == 0 && !core_if->dma_enable)
        {
#ifdef OTGDEBUG
            DWC_PRINTF("TX Queue Full (0x%0x)", gtxstatus.d32);
#endif
            return;
        }
#endif
        depctl.d32 = DWC_READ_REG32(&(in_regs->diepctl));

        /* Write the DMA register */
        if (core_if->dma_enable)
        {
#if !DMA_DESC_ENABLE
            if (core_if->dma_desc_enable == 0)
            {
                if (ep->type != DWC_OTG_EP_TYPE_ISOC)
                {
                    deptsiz.b.mc = 1;
                }
                DWC_WRITE_REG32(&in_regs->dieptsiz, deptsiz.d32);
                DWC_WRITE_REG32(&(in_regs->diepdma), (uint32_t) ep->dma_addr);
            }
            else
#endif
            {
#ifdef DWC_UTE_CFI
                /* The descriptor chain should be already initialized by now */
                if (ep->buff_mode != BM_STANDARD)
                {
                    DWC_WRITE_REG32(&in_regs->diepdma,
                                    ep->descs_dma_addr);
                }
                else
                {
#endif
                    if (dbg)
                    {
                        USB_PRINT_TRACE7("dwc_otg_ep_start_transfer  2:"
                                         "ep%d-%d xfer_len=%d xfer_cnt=%d "
                                         "xfer_buff=%p start_xfer_buff=%p, total_len=%d",
                                         ep->num, (ep->is_in), ep->xfer_len,
                                         ep->xfer_count, ep->xfer_buff, ep->start_xfer_buff, ep->total_len);
                    }


                    init_dma_desc_chain(core_if, ep);
                    /** DIEPDMAn Register write */
                    DWC_WRITE_REG32(&in_regs->diepdma, ep->dma_desc_addr);
#ifdef DWC_UTE_CFI
                }
#endif
            }
        }

        /* EP enable, IN data in FIFO */
        depctl.b.cnak = 1;
        depctl.b.epena = 1;
        DWC_WRITE_REG32(&in_regs->diepctl, depctl.d32);
#if !DMA_ENABLE
        if (!core_if->dma_enable && ep->type == DWC_OTG_EP_TYPE_ISOC)
        {
            write_isoc_tx_fifo(core_if, ep);
        }
#endif
    }
    else
    {
        /* OUT endpoint */
        dwc_otg_dev_out_ep_regs_t *out_regs =
            core_if->dev_if->out_ep_regs[ep->num];

        depctl.d32 = DWC_READ_REG32(&(out_regs->doepctl));
        deptsiz.d32 = DWC_READ_REG32(&(out_regs->doeptsiz));

        if (!core_if->dma_desc_enable)
        {

            if (ep->maxpacket > ep->maxxfer / MAX_PKT_CNT)
                ep->xfer_len += (ep->maxxfer < (ep->total_len - ep->xfer_len)) ?
                                ep->maxxfer : (ep->total_len - ep->xfer_len);
            else
                ep->xfer_len += (MAX_PKT_CNT * ep->maxpacket < (ep->total_len
                                                                - ep->xfer_len)) ? MAX_PKT_CNT * ep->maxpacket : (ep->total_len - ep->xfer_len);

        }

        /* Program the transfer size and packet count as follows:
         *
         *      pktcnt = N
         *      xfersize = N * maxpacket
         */
        if ((ep->xfer_len - ep->xfer_count) == 0)
        {
            /* Zero Length Packet */
            deptsiz.b.xfersize = ep->maxpacket;
            deptsiz.b.pktcnt = 1;
        }
        else
        {
            deptsiz.b.pktcnt =
                (ep->xfer_len - ep->xfer_count +
                 (ep->maxpacket - 1)) / ep->maxpacket;

            if (!core_if->dma_desc_enable)
            {
                ep->xfer_len =
                    deptsiz.b.pktcnt * ep->maxpacket + ep->xfer_count;
            }
            deptsiz.b.xfersize = ep->xfer_len - ep->xfer_count;
        }
        if (dbg)
        {

            USB_PRINT_TRACE3("dwc_otg_ep_start_transfer:"" ep%d xfersize=%d pktcnt=%d",
                             ep->num, deptsiz.b.xfersize, deptsiz.b.pktcnt);
        }
        if (core_if->dma_enable)
        {
#if !DMA_DESC_ENABLE
            if (!core_if->dma_desc_enable)
            {
                DWC_WRITE_REG32(&out_regs->doeptsiz, deptsiz.d32);
                DWC_WRITE_REG32(&(out_regs->doepdma), (uint32_t) ep->dma_addr);
            }

            else
#endif
            {
#ifdef DWC_UTE_CFI
                /* The descriptor chain should be already initialized by now */
                if (ep->buff_mode != BM_STANDARD)
                {
                    DWC_WRITE_REG32(&out_regs->doepdma, ep->descs_dma_addr);
                }
                else
                {
#endif
                    /** This is used for interrupt out transfers*/
                    if (!ep->xfer_len)
                    {
                        ep->xfer_len = ep->total_len;
                    }
                    init_dma_desc_chain(core_if, ep);

                    /** DOEPDMAn Register write */
                    DWC_WRITE_REG32(&out_regs->doepdma, ep->dma_desc_addr);
#ifdef DWC_UTE_CFI
                }
#endif
            }

        }
        else
        {
            DWC_WRITE_REG32(&out_regs->doeptsiz, deptsiz.d32);
        }

        if (ep->type == DWC_OTG_EP_TYPE_ISOC)
        {
            dsts_data_t dsts = {.d32 = 0 };
            if (ep->bInterval == 1)
            {
                dsts.d32 = DWC_READ_REG32(&core_if->dev_if->dev_global_regs->dsts);
                ep->frame_num = dsts.b.soffn + ep->bInterval;
                if (ep->frame_num > 0x3FFF)
                {
                    ep->frm_overrun = 1;
                    ep->frame_num &= 0x3FFF;
                }
                else
                {
                    ep->frm_overrun = 0;
                }

                if (ep->frame_num & 0x1)
                {
                    depctl.b.setd1pid = 1;
                }
                else
                {
                    depctl.b.setd0pid = 1;
                }
            }
        }

        /* EP enable */
        depctl.b.cnak = 1;
        depctl.b.epena = 1;

        DWC_WRITE_REG32(&out_regs->doepctl, depctl.d32);

        if (dbg)
        {
            USB_PRINT_TRACE4("dwc_otg_ep_start_transfer:"" DOEPCTL=%08x DOEPTSIZ=%08x"" DAINTMSK=%08x GINTMSK=%08x",
                             DWC_READ_REG32(&out_regs->doepctl),
                             DWC_READ_REG32(&out_regs->doeptsiz), DWC_READ_REG32(&core_if->dev_if->dev_global_regs->daintmsk),
                             DWC_READ_REG32(&core_if->core_global_regs->gintmsk));
        }
    }

    //USB_PRINT_INFO0("dwc_otg_ep_start_transfer:"" END");

}

/**
 * This function setup a zero length transfer in Buffer DMA and
 * Slave modes for usb requests with zero field set
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param ep The EP to start the transfer on.
 *
 */
void dwc_otg_ep_start_zl_transfer(dwc_otg_core_if_t *core_if, dwc_ep_t *ep)
{

    depctl_data_t depctl;
#if !DMA_DESC_ENABLE
    deptsiz_data_t deptsiz;
#endif
//    gintmsk_data_t intr_mask = {.d32 = 0 };
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_CIL);
    if (dbg)
    {
        USB_PRINT_INFO0("dwc_otg_ep_start_zl_transfer:"" zero length transfer is called");
    }


    /* IN endpoint */
    if (ep->is_in == 1)
    {
        dwc_otg_dev_in_ep_regs_t *in_regs =
            core_if->dev_if->in_ep_regs[ep->num];

        depctl.d32 = DWC_READ_REG32(&(in_regs->diepctl));
#if !DMA_DESC_ENABLE
        deptsiz.d32 = DWC_READ_REG32(&(in_regs->dieptsiz));

        deptsiz.b.xfersize = 0;
        deptsiz.b.pktcnt = 1;

        /* Write the DMA register */
        if (core_if->dma_enable)
        {
            if (core_if->dma_desc_enable == 0)
            {
                deptsiz.b.mc = 1;
                DWC_WRITE_REG32(&in_regs->dieptsiz,
                                deptsiz.d32);
                DWC_WRITE_REG32(&(in_regs->diepdma),
                                (uint32_t) ep->dma_addr);
            }
        }
#endif
        /* EP enable, IN data in FIFO */
        depctl.b.cnak = 1;
        depctl.b.epena = 1;
        DWC_WRITE_REG32(&in_regs->diepctl, depctl.d32);

    }
    else
    {
        /* OUT endpoint */
        dwc_otg_dev_out_ep_regs_t *out_regs =
            core_if->dev_if->out_ep_regs[ep->num];

        depctl.d32 = DWC_READ_REG32(&(out_regs->doepctl));
#if !DMA_DESC_ENABLE
        deptsiz.d32 = DWC_READ_REG32(&(out_regs->doeptsiz));

        /* Zero Length Packet */
        deptsiz.b.xfersize = ep->maxpacket;
        deptsiz.b.pktcnt = 1;


        if (core_if->dma_enable)
        {
            if (!core_if->dma_desc_enable)
            {
                DWC_WRITE_REG32(&out_regs->doeptsiz,
                                deptsiz.d32);

                DWC_WRITE_REG32(&(out_regs->doepdma),
                                (uint32_t) ep->dma_addr);
            }
        }
#endif
        /* EP enable */
        depctl.b.cnak = 1;
        depctl.b.epena = 1;

        DWC_WRITE_REG32(&out_regs->doepctl, depctl.d32);

    }
}

/**
 * This function does the setup for a data transfer for EP0 and starts
 * the transfer.  For an IN transfer, the packets will be loaded into
 * the appropriate Tx FIFO in the ISR. For OUT transfers, the packets are
 * unloaded from the Rx FIFO in the ISR.
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param ep The EP0 data.
 */
void dwc_otg_ep0_start_transfer(dwc_otg_core_if_t *core_if, dwc_ep_t *ep)
{
    depctl_data_t depctl;
    deptsiz0_data_t deptsiz;
    //gintmsk_data_t intr_mask = {.d32 = 0 };
    dwc_otg_dev_dma_desc_t *dma_desc;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_EO0);

    if (dbg)
    {
        USB_PRINT_TRACE7("dwc_otg_ep0_start_transfer: ep%d - %d, xfer_len=%d, xfer_cnt=%d,xfer_buff=0x%x, start_xfer_buff=0x%x, maxpacket:0x%x",
                         ep->num, (ep->is_in), ep->xfer_len,
                         ep->xfer_count, ep->xfer_buff, ep->start_xfer_buff, ep->maxpacket);
    }

    ep->total_len = ep->xfer_len;

    /* IN endpoint */
    if (ep->is_in == 1)
    {
        dwc_otg_dev_in_ep_regs_t *in_regs = core_if->dev_if->in_ep_regs[0];
        //gnptxsts_data_t gtxstatus;
        if (core_if->snpsid >= OTG_CORE_REV_3_00a)
        {
            depctl.d32 = DWC_READ_REG32(&in_regs->diepctl);
            if (depctl.b.epena)
            {
                USB_PRINT_INFO0("dwc_otg_ep0_start_transfer:"" ep already enable, exit");
                return;
            }
        }

        //gtxstatus.d32 =
        //    DWC_READ_REG32(&core_if->core_global_regs->gnptxsts);

        /* If dedicated FIFO every time flush fifo before enable ep*/
        if (core_if->en_multiple_tx_fifo && core_if->snpsid >= OTG_CORE_REV_3_00a)
        {
            dwc_otg_flush_tx_fifo(core_if, ep->tx_fifo_num);
        }

        depctl.d32 = DWC_READ_REG32(&in_regs->diepctl);
        deptsiz.d32 = DWC_READ_REG32(&in_regs->dieptsiz);
        /* Zero Length Packet? */
        if (ep->xfer_len == 0)
        {
            deptsiz.b.xfersize = 0;
            deptsiz.b.pktcnt = 1;
        }
        else
        {
            /* Program the transfer size and packet count
             *      as follows: xfersize = N * maxpacket +
             *      short_packet pktcnt = N + (short_packet
             *      exist ? 1 : 0)
             */
            if (ep->xfer_len > ep->maxpacket)
            {
                ep->xfer_len = ep->maxpacket;
                deptsiz.b.xfersize = ep->maxpacket;
            }
            else
            {
                deptsiz.b.xfersize = ep->xfer_len;
            }
            deptsiz.b.pktcnt = 1;

        }
        if (dbg)
        {
            USB_PRINT_TRACE4("dwc_otg_ep0_start_transfer: IN len=%d,  xfersize=%d, pktcnt=%d [%08x]",
                             ep->xfer_len, deptsiz.b.xfersize, deptsiz.b.pktcnt,
                             deptsiz.d32);
        }

        /* Write the DMA register */
        if (core_if->dma_enable)
        {
#if !DMA_DESC_ENABLE
            if (core_if->dma_desc_enable == 0)
            {
                DWC_WRITE_REG32(&in_regs->dieptsiz, deptsiz.d32);
                DWC_WRITE_REG32(&(in_regs->diepdma), (uint32_t)ep->dma_addr);
            }
            else
#endif
            {

                dma_desc = core_if->dev_if->in_desc_addr;

                /** DMA Descriptor Setup */
                dma_desc->status.b.bs = BS_HOST_BUSY;
                dma_desc->status.b.l = 1;
                dma_desc->status.b.ioc = 1;
                dma_desc->status.b.sp =
                    (ep->xfer_len == ep->maxpacket) ? 0 : 1;
                dma_desc->status.b.bytes = ep->xfer_len;
                dma_desc->buf = ep->dma_addr;
                dma_desc->status.b.sts = 0;
                dma_desc->status.b.bs = BS_HOST_READY;

                /** DIEPDMA0 Register write */
                DWC_WRITE_REG32(&in_regs->diepdma,
                                core_if->
                                dev_if->dma_in_desc_addr);

            }
        }
        else
        {
            DWC_WRITE_REG32(&in_regs->dieptsiz, deptsiz.d32);
        }

        /* EP enable, IN data in FIFO */
        depctl.b.cnak = 1;
        depctl.b.epena = 1;
        DWC_WRITE_REG32(&in_regs->diepctl, depctl.d32);

    }
    else
    {
        /* OUT endpoint */
        dwc_otg_dev_out_ep_regs_t *out_regs =
            core_if->dev_if->out_ep_regs[0];

        depctl.d32 = DWC_READ_REG32(&out_regs->doepctl);
        deptsiz.d32 = DWC_READ_REG32(&out_regs->doeptsiz);

        /* Program the transfer size and packet count as follows:
         *      xfersize = N * (maxpacket + 4 - (maxpacket % 4))
         *      pktcnt = N                                                                                      */
        /* Zero Length Packet */
        deptsiz.b.xfersize = ep->maxpacket;
        deptsiz.b.pktcnt = 1;
        if (core_if->snpsid >= OTG_CORE_REV_3_00a)
        {
#ifdef supcnt_rollback3
            deptsiz.b.supcnt = 1;
#else
            deptsiz.b.supcnt = 1;

#endif
        }
        if (dbg)
        {
            USB_PRINT_TRACE3("dwc_otg_ep0_start_transfer:"" OUT: len=%d, xfersize=%d, pktcnt=%d",
                             ep->xfer_len, deptsiz.b.xfersize, deptsiz.b.pktcnt);
        }

        if (core_if->dma_enable)
        {
#if !DMA_DESC_ENABLE
            if (!core_if->dma_desc_enable)
            {
                DWC_WRITE_REG32(&out_regs->doeptsiz, deptsiz.d32);
                DWC_WRITE_REG32(&(out_regs->doepdma), (uint32_t)ep->dma_addr);
            }
            else
#endif
            {

                dma_desc = core_if->dev_if->out_desc_addr;

                /** DMA Descriptor Setup */
                dma_desc->status.b.bs = BS_HOST_BUSY;
                dma_desc->status.b.mtrf = 0;
                dma_desc->status.b.sr = 0;
                dma_desc->status.b.l = 1;
                dma_desc->status.b.ioc = 1;
                dma_desc->status.b.bytes = ep->maxpacket;
                dma_desc->buf = ep->dma_addr;
                dma_desc->status.b.sts = 0;
                dma_desc->status.b.bs = BS_HOST_READY;

                /** DOEPDMA0 Register write */
                DWC_WRITE_REG32(&out_regs->doepdma,
                                core_if->dev_if->dma_out_desc_addr);

            }
        }
        else
        {
            DWC_WRITE_REG32(&out_regs->doeptsiz, deptsiz.d32);
        }

        /* EP enable */
        depctl.b.cnak = 1;
        depctl.b.epena = 1;
        DWC_WRITE_REG32(&(out_regs->doepctl), depctl.d32);
    }
}

/**
 * This function continues control IN transfers started by
 * dwc_otg_ep0_start_transfer, when the transfer does not fit in a
 * single packet.  NOTE: The DIEPCTL0/DOEPCTL0 registers only have one
 * bit for the packet count.
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param ep The EP0 data.
 */
void dwc_otg_ep0_continue_transfer(dwc_otg_core_if_t *core_if, dwc_ep_t *ep)
{
    depctl_data_t depctl;
    deptsiz0_data_t deptsiz;
    gintmsk_data_t intr_mask = {.d32 = 0 };
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_EO0);
    dwc_otg_dev_dma_desc_t *dma_desc;
    //USB_PRINT_TRACE0("dwc_otg_ep0_continue_transfer:"" continues control IN transfers ");

    if (ep->is_in == 1)
    {
        dwc_otg_dev_in_ep_regs_t *in_regs =
            core_if->dev_if->in_ep_regs[0];
        //gnptxsts_data_t tx_status = {.d32 = 0 };

        //tx_status.d32 =
        //    DWC_READ_REG32(&core_if->core_global_regs->gnptxsts);
        /** @todo Should there be check for room in the Tx
         * Status Queue.  If not remove the code above this comment. */

        depctl.d32 = DWC_READ_REG32(&in_regs->diepctl);
        deptsiz.d32 = DWC_READ_REG32(&in_regs->dieptsiz);

        /* Program the transfer size and packet count
         *      as follows: xfersize = N * maxpacket +
         *      short_packet pktcnt = N + (short_packet
         *      exist ? 1 : 0)
         */
#if !DMA_DESC_ENABLE
        if (core_if->dma_desc_enable == 0)
        {
            deptsiz.b.xfersize =
                (ep->total_len - ep->xfer_count) >
                ep->maxpacket ? ep->maxpacket : (ep->total_len -
                                                 ep->xfer_count);
            deptsiz.b.pktcnt = 1;
            if (core_if->dma_enable == 0)
            {
                ep->xfer_len += deptsiz.b.xfersize;
            }
            else
            {
                ep->xfer_len = deptsiz.b.xfersize;
            }
            DWC_WRITE_REG32(&in_regs->dieptsiz, deptsiz.d32);
        }
        else
#endif
        {
            ep->xfer_len =
                (ep->total_len - ep->xfer_count) >
                ep->maxpacket ? ep->maxpacket : (ep->total_len -
                                                 ep->xfer_count);

            dma_desc = core_if->dev_if->in_desc_addr;

            /** DMA Descriptor Setup */
            dma_desc->status.b.bs = BS_HOST_BUSY;
            dma_desc->status.b.l = 1;
            dma_desc->status.b.ioc = 1;
            dma_desc->status.b.sp =
                (ep->xfer_len == ep->maxpacket) ? 0 : 1;
            dma_desc->status.b.bytes = ep->xfer_len;
            dma_desc->buf = ep->dma_addr;
            dma_desc->status.b.sts = 0;
            dma_desc->status.b.bs = BS_HOST_READY;

            /** DIEPDMA0 Register write */
            DWC_WRITE_REG32(&in_regs->diepdma,
                            core_if->dev_if->dma_in_desc_addr);
        }
        if (dbg)
        {
            USB_PRINT_TRACE4("dwc_otg_ep0_continue_transfer:"" IN len=%d  xfersize=%d pktcnt=%d [%08x]",
                             ep->xfer_len, deptsiz.b.xfersize, deptsiz.b.pktcnt,
                             deptsiz.d32);
        }

        /* Write the DMA register */
        if (core_if->hwcfg2.b.architecture == DWC_INT_DMA_ARCH)
        {
            if (core_if->dma_desc_enable == 0)
                DWC_WRITE_REG32(&(in_regs->diepdma),
                                (uint32_t) ep->dma_addr);
        }

        /* EP enable, IN data in FIFO */
        depctl.b.cnak = 1;
        depctl.b.epena = 1;
        DWC_WRITE_REG32(&in_regs->diepctl, depctl.d32);

        /**
         * Enable the Non-Periodic Tx FIFO empty interrupt, the
         * data will be written into the fifo by the ISR.
         */
        if (!core_if->dma_enable)
        {
            if (core_if->en_multiple_tx_fifo == 0)
            {
                /* First clear it from GINTSTS */
                intr_mask.b.nptxfempty = 1;
                DWC_MODIFY_REG32(&core_if->core_global_regs->gintmsk,
                                 intr_mask.d32, intr_mask.d32);

            }
            else
            {
                /* Enable the Tx FIFO Empty Interrupt for this EP */
                if (ep->xfer_len > 0)
                {
                    uint32_t fifoemptymsk = 0;
                    fifoemptymsk |= 1 << ep->num;
                    DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->InEpTxfEmpMsk,
                                     0, fifoemptymsk);
                }
            }
        }
    }
    else
    {
        dwc_otg_dev_out_ep_regs_t *out_regs =
            core_if->dev_if->out_ep_regs[0];

        depctl.d32 = DWC_READ_REG32(&out_regs->doepctl);
        deptsiz.d32 = DWC_READ_REG32(&out_regs->doeptsiz);

        /* Program the transfer size and packet count
         *      as follows: xfersize = N * maxpacket +
         *      short_packet pktcnt = N + (short_packet
         *      exist ? 1 : 0)
         */
        deptsiz.b.xfersize = ep->maxpacket;
        deptsiz.b.pktcnt = 1;

        if (core_if->dma_desc_enable == 0)
        {
            DWC_WRITE_REG32(&out_regs->doeptsiz, deptsiz.d32);
        }
        else
        {
            dma_desc = core_if->dev_if->out_desc_addr;

            /** DMA Descriptor Setup */
            dma_desc->status.b.bs = BS_HOST_BUSY;
            dma_desc->status.b.l = 1;
            dma_desc->status.b.ioc = 1;
            dma_desc->status.b.bytes = ep->maxpacket;
            dma_desc->buf = ep->dma_addr;
            dma_desc->status.b.sts = 0;
            dma_desc->status.b.bs = BS_HOST_READY;

            /** DOEPDMA0 Register write */
            DWC_WRITE_REG32(&out_regs->doepdma,
                            core_if->dev_if->dma_out_desc_addr);
        }
        if (dbg)
        {
            USB_PRINT_TRACE4("dwc_otg_ep0_continue_transfer:"" IN len=%d  xfersize=%d pktcnt=%d [%08x]",
                             ep->xfer_len, deptsiz.b.xfersize, deptsiz.b.pktcnt,
                             deptsiz.d32);
        }


        /* Write the DMA register */
        if (core_if->hwcfg2.b.architecture == DWC_INT_DMA_ARCH)
        {
            if (core_if->dma_desc_enable == 0)
                DWC_WRITE_REG32(&(out_regs->doepdma),
                                (uint32_t) ep->dma_addr);

        }

        /* EP enable, IN data in FIFO */
        depctl.b.cnak = 1;
        depctl.b.epena = 1;
        DWC_WRITE_REG32(&out_regs->doepctl, depctl.d32);

    }
}

#ifdef OTGDEBUG
void dump_msg(const uint8_t *buf, unsigned int length)
{
    unsigned int start, num, i;
    char line[52], *p;

    if (length >= 512)
    {
        return;
    }
    start = 0;
    while (length > 0)
    {
        num = length < 16u ? length : 16u;
        p = line;
        for (i = 0; i < num; ++i)
        {
            if (i == 8)
            {
                *p++ = ' ';
            }
            DWC_SPRINTF(p, " %02x", buf[i]);
            p += 3;
        }
        *p = 0;
//        DWC_PRINTF("%6x: %s", start, line);
        buf += num;
        start += num;
        length -= num;
    }
}

#endif

/**
 * This function writes a packet into the Tx FIFO associated with the
 * EP. For non-periodic EPs the non-periodic Tx FIFO is written.  For
 * periodic EPs the periodic Tx FIFO associated with the EP is written
 * with all packets for the next micro-frame.
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param ep The EP to write packet for.
 * @param dma Indicates if DMA is being used.
 */
void dwc_otg_ep_write_packet(dwc_otg_core_if_t *core_if, dwc_ep_t *ep,
                             int dma)
{
    /**
     * The buffer is padded to DWORD on a per packet basis in
     * slave/dma mode if the MPS is not DWORD aligned. The last
     * packet, if short, is also padded to a multiple of DWORD.
     *
     * ep->xfer_buff always starts DWORD aligned in memory and is a
     * multiple of DWORD in length
     *
     * ep->xfer_len can be any number of bytes
     *
     * ep->xfer_count is a multiple of ep->maxpacket until the last
     *  packet
     *
     * FIFO access is DWORD */

    uint32_t i;
    uint32_t byte_count;
    uint32_t dword_count;
    uint32_t *fifo;
    uint32_t *data_buff = (uint32_t *) ep->xfer_buff;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_CIL);

    if (ep->xfer_count >= ep->xfer_len)
    {
        if (dbg)
        {
            USB_PRINT_WARN1("dwc_otg_ep_write_packet:"" No data for EP%d!!!", ep->num);
        }
        return;
    }

    /* Find the byte length of the packet either short packet or MPS */
    if ((ep->xfer_len - ep->xfer_count) < ep->maxpacket)
    {
        byte_count = ep->xfer_len - ep->xfer_count;
    }
    else
    {
        byte_count = ep->maxpacket;
    }

    /* Find the DWORD length, padded by extra bytes as neccessary if MPS
     * is not a multiple of DWORD */
    dword_count = (byte_count + 3) / 4;

#ifdef VERBOSE
#ifdef OTGDEBUG
    dump_msg(ep->xfer_buff, byte_count);
#endif
#endif

    /**@todo NGS Where are the Periodic Tx FIFO addresses
     * intialized?  What should this be? */

    fifo = core_if->data_fifo[ep->num];

    if (dbg)
    {
        USB_PRINT_TRACE4("dwc_otg_ep_write_packet:"" fifo=%p buff=%p *p=%08x bc=%d",
                         fifo, data_buff, *data_buff, byte_count);
    }


    if (!dma)
    {
        for (i = 0; i < dword_count; i++, data_buff++)
        {
            DWC_WRITE_REG32(fifo, *data_buff);
        }
    }

    ep->xfer_count += byte_count;
    ep->xfer_buff += byte_count;
    ep->dma_addr += byte_count;
}

/**
 * Set the EP STALL.
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param ep The EP to set the stall on.
 */
void dwc_otg_ep_set_stall(dwc_otg_core_if_t *core_if, dwc_ep_t *ep)
{
    depctl_data_t depctl;
    volatile uint32_t *depctl_addr;

    USB_PRINT_INFO2("dwc_otg_ep_set_stall:"" ep%d-%d", ep->num,
                    (ep->is_in));

    if (ep->is_in == 1)
    {
        depctl_addr = &(core_if->dev_if->in_ep_regs[ep->num]->diepctl);
        depctl.d32 = DWC_READ_REG32(depctl_addr);

        /* set the disable and stall bits */
        if (depctl.b.epena)
        {
            depctl.b.epdis = 1;
        }
        depctl.b.stall = 1;
        DWC_WRITE_REG32(depctl_addr, depctl.d32);
    }
    else
    {
        depctl_addr = &(core_if->dev_if->out_ep_regs[ep->num]->doepctl);
        depctl.d32 = DWC_READ_REG32(depctl_addr);

        /* set the stall bit */
        depctl.b.stall = 1;
        DWC_WRITE_REG32(depctl_addr, depctl.d32);
    }

    //USB_PRINT_TRACE1("dwc_otg_ep_set_stall:"" DEPCTL=%0x", DWC_READ_REG32(depctl_addr));

    return;
}

/**
 * Clear the EP STALL.
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param ep The EP to clear stall from.
 */
void dwc_otg_ep_clear_stall(dwc_otg_core_if_t *core_if, dwc_ep_t *ep)
{
    depctl_data_t depctl;
    volatile uint32_t *depctl_addr;

    USB_PRINT_INFO2("dwc_otg_ep_clear_stall:"" ep%d-%d", ep->num, (ep->is_in));

    if (ep->is_in == 1)
    {
        depctl_addr = &(core_if->dev_if->in_ep_regs[ep->num]->diepctl);
    }
    else
    {
        depctl_addr = &(core_if->dev_if->out_ep_regs[ep->num]->doepctl);
    }

    depctl.d32 = DWC_READ_REG32(depctl_addr);

    /* clear the stall bits */
    depctl.b.stall = 0;

    /*
     * USB Spec 9.4.5: For endpoints using data toggle, regardless
     * of whether an endpoint has the Halt feature set, a
     * ClearFeature(ENDPOINT_HALT) request always results in the
     * data toggle being reinitialized to DATA0.
     */
    if (ep->type == DWC_OTG_EP_TYPE_INTR ||
        ep->type == DWC_OTG_EP_TYPE_BULK)
    {
        depctl.b.setd0pid = 1;  /* DATA0 */
    }

    DWC_WRITE_REG32(depctl_addr, depctl.d32);

    USB_PRINT_INFO1("dwc_otg_ep_clear_stall:"" DEPCTL=%0x", DWC_READ_REG32(depctl_addr));
    return;
}

/**
 * This function reads a packet from the Rx FIFO into the destination
 * buffer. To read SETUP data use dwc_otg_read_setup_packet.
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param dest    Destination buffer for the packet.
 * @param bytes  Number of bytes to copy to the destination.
 */
void dwc_otg_read_packet(dwc_otg_core_if_t *core_if,
                         uint8_t *dest, uint16_t bytes)
{
    int i;
    int word_count = (bytes + 3) / 4;

    volatile uint32_t *fifo = core_if->data_fifo[0];
    uint32_t *data_buff = (uint32_t *) dest;

    /**
     * @todo Account for the case where _dest is not dword aligned. This
     * requires reading data from the FIFO into a uint32_t temp buffer,
     * then moving it into the data buffer.
     */

    USB_PRINT_INFO3("dwc_otg_read_packet:"" (%p,%p,%d)", core_if, dest, bytes);

    for (i = 0; i < word_count; i++, data_buff++)
    {
        *data_buff = DWC_READ_REG32(fifo);
    }

    return;
}

#if !DMA_DESC_ENABLE
/**
 * This functions reads the device registers and prints them
 *
 * @param core_if Programming view of DWC_otg controller.
 */

void dwc_otg_dump_dev_registers(dwc_otg_core_if_t *core_if)
{
    int i;
    volatile uint32_t *addr1, *addr2, *addr3, *addr4, *addr5, *addr6;

//=====
    for (i = 0; i <= core_if->dev_if->num_in_eps; i++)
    {
        addr1 = &core_if->dev_if->in_ep_regs[i]->diepctl;
        addr2 = &core_if->dev_if->in_ep_regs[i]->diepint;
        addr3 = &core_if->dev_if->in_ep_regs[i]->dieptsiz;
        addr4 = &core_if->dev_if->in_ep_regs[i]->diepdma;
        addr5 = &core_if->dev_if->in_ep_regs[i]->dtxfsts;
        addr6 = &core_if->dev_if->in_ep_regs[i]->diepdmab;
        USB_PRINT_TRACE8("dwc_otg_dump_dev_registers:"" Device IN EP %d Registers"
                         "dwc_otg_dump_dev_registers:"" DIEPCTL  @0x%08lX : 0x%08X""dwc_otg_dump_dev_registers:"" DIEPINT  @0x%08lX : 0x%08X"
                         "dwc_otg_dump_dev_registers:"" DIETSIZ  @0x%08lX : 0x%08X""dwc_otg_dump_dev_registers:"" DIEPDMA  @0x%08lX : 0x%08X",
                         (unsigned long)addr1, DWC_READ_REG32(addr1), (unsigned long)addr2, DWC_READ_REG32(addr2),
                         (unsigned long)addr3, DWC_READ_REG32(addr3), (unsigned long)addr4, DWC_READ_REG32(addr4)
                        );
        USB_PRINT_TRACE4("dwc_otg_dump_dev_registers:"" DTXFSTS  @0x%08lX : 0x%08X""dwc_otg_dump_dev_registers:"" DIEPDMAB	 @0x%08lX : 0x%08X",
                         (unsigned long)addr5, DWC_READ_REG32(addr5), (unsigned long)addr6, DWC_READ_REG32(addr6)
                        );

    }

    for (i = 0; i <= core_if->dev_if->num_out_eps; i++)
    {
        addr1 = &core_if->dev_if->out_ep_regs[i]->doepctl;

        addr2 = &core_if->dev_if->out_ep_regs[i]->doepint;
        addr3 = &core_if->dev_if->out_ep_regs[i]->doeptsiz;
        USB_PRINT_TRACE7("dwc_otg_dump_dev_registers:"" Device OUT EP %d Registers""dwc_otg_dump_dev_registers:"" DOEPCTL  @0x%08lX : 0x%08X"
                         "dwc_otg_dump_dev_registers:"" DOEPINT  @0x%08lX : 0x%08X""dwc_otg_dump_dev_registers:"" DOETSIZ  @0x%08lX : 0x%08X"
                         , i, (unsigned long)addr1, DWC_READ_REG32(addr1), (unsigned long)addr2, DWC_READ_REG32(addr2),
                         (unsigned long)addr3, DWC_READ_REG32(addr3));
        addr4 = &core_if->dev_if->out_ep_regs[i]->doepdma;
        USB_PRINT_TRACE2("dwc_otg_dump_dev_registers:"" DOEPDMA  @0x%08lX : 0x%08X",
                         (unsigned long)addr4,
                         DWC_READ_REG32(addr4));
        if (core_if->dma_enable)    /* Don't access this register in SLAVE mode */
        {
            addr5 = &core_if->dev_if->out_ep_regs[i]->doepdmab;
            USB_PRINT_TRACE2("dwc_otg_dump_dev_registers:"" DOEPDMAB  @0x%08lX : 0x%08X",
                             (unsigned long)addr5,
                             DWC_READ_REG32(addr5));
        }

    }

}

/**
 * This functions reads the SPRAM and prints its content
 *
 * @param core_if Programming view of DWC_otg controller.
 */
void dwc_otg_dump_spram(dwc_otg_core_if_t *core_if)
{
    volatile uint8_t *addr, *start_addr, *end_addr;

    start_addr = (void *)core_if->core_global_regs;
    start_addr += 0x00028000;
    end_addr = (void *)core_if->core_global_regs;
    end_addr += 0x000280e0;

    for (addr = start_addr; addr < end_addr; addr += 16)
    {
        USB_PRINT_TRACE2("dwc_otg_dump_spram:"" 0x%8lx, Detail: %b",
                         (unsigned long)addr, TRACE_BINARY(16, addr));
    }

    return;
}
#endif

/**
 * Flush a Tx FIFO.
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param num Tx FIFO to flush.
 */
void dwc_otg_flush_tx_fifo(dwc_otg_core_if_t *core_if, const int num)
{
    dwc_otg_core_global_regs_t *global_regs = core_if->core_global_regs;
    volatile grstctl_t greset = {.d32 = 0 };
    int count = 0;

    //USB_PRINT_TRACE1("dwc_otg_flush_tx_fifo:"" Flush Tx FIFO %d", num);

    greset.b.txfflsh = 1;
    greset.b.txfnum = num;
    DWC_WRITE_REG32(&global_regs->grstctl, greset.d32);

    do
    {
        greset.d32 = DWC_READ_REG32(&global_regs->grstctl);
        if (++count > 10000)
        {
            USB_PRINT_WARN2("dwc_otg_flush_tx_fifo:"" HANG! GRSTCTL=%0x GNPTXSTS=0x%08x",
                            greset.d32,  DWC_READ_REG32(&global_regs->gnptxsts));
            break;
        }
        DWC_UDELAY(1);
    }
    while (greset.b.txfflsh == 1);

    /* Wait for 3 PHY Clocks */
    DWC_UDELAY(1);
}

/**
 * Flush Rx FIFO.
 *
 * @param core_if Programming view of DWC_otg controller.
 */
void dwc_otg_flush_rx_fifo(dwc_otg_core_if_t *core_if)
{
    dwc_otg_core_global_regs_t *global_regs = core_if->core_global_regs;
    volatile grstctl_t greset = {.d32 = 0 };
    int count = 0;

#ifdef DEBUG_USB_CIL
    USB_PRINT_TRACE0("dwc_otg_flush_rx_fifo:"" ++");
#endif
    /*
     *
     */
    greset.b.rxfflsh = 1;
    DWC_WRITE_REG32(&global_regs->grstctl, greset.d32);

    do
    {
        greset.d32 = DWC_READ_REG32(&global_regs->grstctl);
        if (++count > 10000)
        {
            USB_PRINT_WARN1("dwc_otg_flush_rx_fifo:"" HANG! GRSTCTL=%0x", greset.d32);
            break;
        }
        DWC_UDELAY(1);
    }
    while (greset.b.rxfflsh == 1);

    /* Wait for 3 PHY Clocks */
    DWC_UDELAY(1);
}

/**
 * Do core a soft reset of the core.  Be careful with this because it
 * resets all the internal state machines of the core.
 */
void dwc_otg_core_reset(dwc_otg_core_if_t *core_if)
{
    dwc_otg_core_global_regs_t *global_regs = core_if->core_global_regs;
    volatile grstctl_t greset = {.d32 = 0 };
    int count = 0;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_CIL_CORE_INIT);
    if (dbg)
    {
        USB_PRINT_TRACE0("dwc_otg_core_reset: ++");
    }
    /* Wait for AHB master IDLE state. */
    do
    {
        DWC_UDELAY(10);
        greset.d32 = DWC_READ_REG32(&global_regs->grstctl);
        if (++count > 100000)
        {
            USB_PRINT_WARN1("dwc_otg_core_reset:"" HANG! AHB Idle GRSTCTL=%0x", greset.d32);
            return;
        }
    }
    while (greset.b.ahbidle == 0);

    /* Core Soft Reset */
    count = 0;
    greset.b.csftrst = 1;
    DWC_WRITE_REG32(&global_regs->grstctl, greset.d32);
    do
    {
        greset.d32 = DWC_READ_REG32(&global_regs->grstctl);
        if (++count > 10000)
        {
            USB_PRINT_WARN1("dwc_otg_core_reset:"" HANG! Soft Reset GRSTCTL=%0x", greset.d32);
            break;
        }
        DWC_UDELAY(1);
    }
    while (greset.b.csftrst == 1);

    /* Wait for 3 PHY Clocks */
    DWC_MDELAY(100);
    //USB_PRINT_TRACE0("dwc_otg_core_reset:"" END");

}

USB_USER_SPEC_SECTION
uint8_t dwc_otg_is_device_mode(dwc_otg_core_if_t *_core_if)
{
    return (dwc_otg_mode(_core_if) != DWC_HOST_MODE);
}


/**
 * Register PCD callbacks. The callbacks are used to start and stop
 * the PCD for interrupt processing.
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param cb the PCD callback structure.
 * @param p pointer to be passed to callback function (pcd*).
 */
void dwc_otg_cil_register_pcd_callbacks(dwc_otg_core_if_t *core_if,
                                        dwc_otg_cil_callbacks_t *cb, void *p)
{
    core_if->pcd_cb = cb;
    cb->p = p;
}

#ifdef DWC_EN_ISOC

/**
 * This function writes isoc data per 1 (micro)frame into tx fifo
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param ep The EP to start the transfer on.
 *
 */
void write_isoc_frame_data(dwc_otg_core_if_t *core_if, dwc_ep_t *ep)
{
    dtxfsts_data_t txstatus = {.d32 = 0 };
    uint32_t len = 0;
    uint32_t dwords;

    ep->xfer_len = ep->data_per_frame;
    ep->xfer_count = 0;

    len = ep->xfer_len - ep->xfer_count;

    if (len > ep->maxpacket)
    {
        len = ep->maxpacket;
    }

    dwords = (len + 3) / 4;

    /* While there is space in the queue and space in the FIFO and
     * More data to tranfer, Write packets to the Tx FIFO */
    txstatus.d32 =
        DWC_READ_REG32(&core_if->dev_if->in_ep_regs[ep->num]->dtxfsts);
    DWC_DEBUGPL(DBG_PCDV, "b4 dtxfsts[%d]=0x%08x", ep->num, txstatus.d32);

    while (txstatus.b.txfspcavail > dwords &&
           ep->xfer_count < ep->xfer_len && ep->xfer_len != 0)
    {
        /* Write the FIFO */
        dwc_otg_ep_write_packet(core_if, ep, 0);

        len = ep->xfer_len - ep->xfer_count;
        if (len > ep->maxpacket)
        {
            len = ep->maxpacket;
        }

        dwords = (len + 3) / 4;
        txstatus.d32 =
            DWC_READ_REG32(&core_if->dev_if->in_ep_regs[ep->num]->dtxfsts);
        DWC_DEBUGPL(DBG_PCDV, "dtxfsts[%d]=0x%08x", ep->num,
                    txstatus.d32);
    }
}

#if !DMA_DESC_ENABLE
/**
 * This function initializes a descriptor chain for Isochronous transfer
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param ep The EP to start the transfer on.
 *
 */
RAM_TEXT_SECTION
void dwc_otg_iso_ep_start_frm_transfer(dwc_otg_core_if_t *core_if,
                                       dwc_ep_t *ep)
{
    deptsiz_data_t deptsiz = {.d32 = 0 };
    depctl_data_t depctl = {.d32 = 0 };
    dsts_data_t dsts = {.d32 = 0 };
    volatile uint32_t *addr;

    if (ep->is_in)
    {
        addr = &core_if->dev_if->in_ep_regs[ep->num]->diepctl;
    }
    else
    {
        addr = &core_if->dev_if->out_ep_regs[ep->num]->doepctl;
    }

    ep->xfer_len = ep->data_per_frame;
    ep->xfer_count = 0;
    ep->xfer_buff = ep->cur_pkt_addr;
    ep->dma_addr = ep->cur_pkt_dma_addr;

    if (ep->is_in)
    {
        /* Program the transfer size and packet count
         *      as follows: xfersize = N * maxpacket +
         *      short_packet pktcnt = N + (short_packet
         *      exist ? 1 : 0)
         */
        deptsiz.b.xfersize = ep->xfer_len;
        deptsiz.b.pktcnt =
            (ep->xfer_len - 1 + ep->maxpacket) / ep->maxpacket;
        deptsiz.b.mc = deptsiz.b.pktcnt;
        DWC_WRITE_REG32(&core_if->dev_if->in_ep_regs[ep->num]->dieptsiz,
                        deptsiz.d32);

        /* Write the DMA register */
        if (core_if->dma_enable)
        {
            DWC_WRITE_REG32(&(core_if->dev_if->in_ep_regs[ep->num]->diepdma),
                            (uint32_t) ep->dma_addr);
        }
    }
    else
    {
        deptsiz.b.pktcnt =
            (ep->xfer_len + (ep->maxpacket - 1)) / ep->maxpacket;
        deptsiz.b.xfersize = deptsiz.b.pktcnt * ep->maxpacket;

        DWC_WRITE_REG32(&core_if->dev_if->out_ep_regs[ep->num]->doeptsiz, deptsiz.d32);

        if (core_if->dma_enable)
        {
            DWC_WRITE_REG32(&(core_if->dev_if->out_ep_regs[ep->num]->doepdma),
                            (uint32_t) ep->dma_addr);
        }
    }

    /** Enable endpoint, clear nak  */

    //USB_PRINT_TRACE1("dwc_otg_iso_ep_start_frm_transfer: ep->bInterval = %d",
    //                 ep->bInterval);
    depctl.d32 = 0;
    if (ep->bInterval == 1)
    {

        dsts.d32 =
            DWC_READ_REG32(&core_if->dev_if->dev_global_regs->dsts);
        ep->next_frame = dsts.b.soffn + ep->bInterval;

        if (ep->next_frame & 0x1)
        {
            depctl.b.setd1pid = 1;
        }
        else
        {
            depctl.b.setd0pid = 1;
        }
    }
    else
    {
        ep->next_frame += ep->bInterval;

        if (ep->next_frame & 0x1)
        {
            depctl.b.setd1pid = 1;
        }
        else
        {
            depctl.b.setd0pid = 1;
        }
    }
    depctl.b.epena = 1;
    depctl.b.cnak = 1;

    //USB_PRINT_TRACE0("dwc_otg_iso_ep_start_frm_transfer:"" enable ISO EP & clear nak");

    DWC_MODIFY_REG32(addr, 0, depctl.d32);
    depctl.d32 = DWC_READ_REG32(addr);

    //USB_PRINT_TRACE0("dwc_otg_iso_ep_start_frm_transfer:"" END");
}
#endif
#endif /* DWC_EN_ISOC */

#if !DMA_DESC_ENABLE
uint32_t dwc_otg_get_gsnpsid(dwc_otg_core_if_t *core_if)
{
    return core_if->snpsid;
}

uint32_t dwc_otg_get_enumspeed(dwc_otg_core_if_t *core_if)
{
    dsts_data_t dsts;
    dsts.d32 = DWC_READ_REG32(&core_if->dev_if->dev_global_regs->dsts);
    return dsts.b.enumspd;
}

uint16_t dwc_otg_get_otg_version(dwc_otg_core_if_t *core_if)
{
    return ((core_if->otg_ver == 1) ? (uint16_t)0x0200 : (uint16_t)0x0103);
}
#endif
/**
 * Start the SRP timer to detect when the SRP does not complete within
 * 6 seconds.
 *
 * @param core_if the pointer to core_if strucure.
 */
void dwc_otg_pcd_start_srp_timer(dwc_otg_core_if_t *core_if)
{
    core_if->srp_timer_started = 1;
    DWC_TIMER_SCHEDULE(core_if->srp_timer, 6000 /* 6 secs */);
}

void dwc_otg_initiate_srp(void *p)
{
    dwc_otg_core_if_t *core_if = p;
    uint32_t *addr = (uint32_t *) & (core_if->core_global_regs->gotgctl);
    gotgctl_data_t mem;
    gotgctl_data_t val;

    val.d32 = DWC_READ_REG32(addr);
    if (val.b.sesreq)
    {
        USB_PRINT_WARN0("dwc_otg_initiate_srp:"" Session Request Already active");
        return;
    }

    //USB_PRINT_WARN0("dwc_otg_initiate_srp:"" Session Request Initated");
    mem.d32 = DWC_READ_REG32(addr);
    mem.b.sesreq = 1;
    DWC_WRITE_REG32(addr, mem.d32);

    /* Start the SRP timer */
    dwc_otg_pcd_start_srp_timer(core_if);
    return;
}

int dwc_otg_check_haps_status(dwc_otg_core_if_t *core_if)
{
    int retval = 0;

    if (DWC_READ_REG32(&core_if->core_global_regs->gsnpsid) == 0xffffffff)
    {
        return -1;
    }
    else
    {
        return retval;
    }

}

uint32_t dwc_otg_read_dev_out_ep_intr(dwc_otg_core_if_t *
                                      _core_if, dwc_ep_t *_ep)
{
    dwc_otg_dev_if_t *dev_if = _core_if->dev_if;
    uint32_t v = 0;
    doepmsk_data_t msk = {.d32 = 0 };

    if (_core_if->multiproc_int_enable)
    {

    }
    else
    {
        msk.d32 = DWC_READ_REG32(&dev_if->dev_global_regs->doepmsk);
        if (_core_if->pti_enh_enable)
        {
            msk.b.pktdrpsts = 1;
        }
        v = DWC_READ_REG32(&dev_if->out_ep_regs[_ep->num]->doepint) & msk.d32;
    }
    return v;
}

RAM_TEXT_SECTION
uint32_t dwc_otg_read_core_intr(dwc_otg_core_if_t *core_if)
{
    return (DWC_READ_REG32(&core_if->core_global_regs->gintsts) &
            DWC_READ_REG32(&core_if->core_global_regs->gintmsk));
}
