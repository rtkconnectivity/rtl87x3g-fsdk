#include <string.h>
#include "usb_config.h"
#include "usb_dbg.h"
#include "section.h"
#include "usb_dc_xfer.h"
#include "hal_usb.h"
#include "usb_dc.h"
#include "usb_utils.h"
#include "core_capacity_int.h"

#define MAX_PACKET_SIZE 1024
#define MAX_EP0_SIZE    64

#define SNAK_EFFECT_CHECK_MAX_CNT    (100)

uint8_t g_otg_is_reset_flow_done; // for illegal host
uint16_t g_otg_debug_selection = 0xffff;

static int32_t do_setup_data_phase(T_USB_DC *pcd);

#if !MPI_SUPPORT
static T_USB_DC_ISO_XFER_FAIL_HANDLER p_usb_dc_iso_in_xfer_fail_handler = NULL;
static T_USB_DC_ISO_XFER_FAIL_HANDLER p_usb_dc_iso_out_xfer_fail_handler = NULL;
#endif

static void usb_dc_core_reset(void);
uint32_t usb_dc_read_dev_out_ep_intr(dwc_ep_t *_ep);
void ep0_out_start(T_USB_DC *pcd);

void usb_dc_enable_global_interrupts(void)
{
    gahbcfg_data_t ahbcfg = {.d32 = 0 };

    ahbcfg.b.glblintrmsk = 1;   /* Enable interrupts */
    DWC_MODIFY_REG32(&REGS_CORE_GLOBAL->gahbcfg, 0, ahbcfg.d32);
}

void usb_dc_disable_global_interrupts(void)
{
    gahbcfg_data_t ahbcfg = {.d32 = 0 };

    ahbcfg.b.glblintrmsk = 1;   /* Disable interrupts */
    DWC_MODIFY_REG32(&REGS_CORE_GLOBAL->gahbcfg, ahbcfg.d32, 0);
}

void usb_dc_enable_common_interrupts(void)
{
    dwc_otg_core_global_regs_t *global_regs = REGS_CORE_GLOBAL;
    gintmsk_data_t intr_mask = {.d32 = 0 };

    /* Clear any pending OTG Interrupts */
    DWC_WRITE_REG32(&global_regs->gotgint, 0xFFFFFFFF);

    /* Clear any pending interrupts */
    DWC_WRITE_REG32(&global_regs->gintsts, 0xFFFFFFFF);

    // intr_mask.b.otgintr = 1;

    // intr_mask.b.conidstschng = 1;
    intr_mask.b.wkupintr = 1;
    intr_mask.b.disconnect = 0;
    intr_mask.b.usbsuspend = 1;
    // intr_mask.b.sessreqintr = 1;
    DWC_WRITE_REG32(&global_regs->gintmsk, intr_mask.d32);
}

void usb_dc_init_devspd(void)
{
    uint32_t val;
    dcfg_data_t dcfg;

    if (core_capacity_phy_speed_get() == HAL_USB_SPEED_FULL)
    {
        /* High speed PHY running at full speed */
        val = 0x1;
    }
    else
    {
        /* High speed PHY running at high speed */
        val = 0x0;
    }

    USB_PRINT_INFO1("usb_dc_init_devspd:"" Initializing DCFG.DevSpd to 0x%1x", val);

    dcfg.d32 = DWC_READ_REG32(&REGS_DEV_GLOBAL->dcfg);
    dcfg.b.devspd = val;
    DWC_WRITE_REG32(&REGS_DEV_GLOBAL->dcfg, dcfg.d32);
}

static uint32_t usb_dc_calc_num_in_eps(void)
{
    uint32_t num_in_eps = 0;
    hwcfg1_data_t hwcfg1 = {.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->ghwcfg1)};
    hwcfg2_data_t hwcfg2 = {.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->ghwcfg2)};
    hwcfg4_data_t hwcfg4 = {.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->ghwcfg4)};
    uint32_t num_eps = hwcfg2.b.num_dev_ep;
    uint32_t num_tx_fifos = hwcfg4.b.num_in_eps;
    int i;

    hwcfg1.d32 = hwcfg1.d32 >> 2;
    for (i = 0; i < num_eps; ++i)
    {
        if (!(hwcfg1.d32 & 0x1))
        {
            num_in_eps++;
        }

        hwcfg1.d32 >>= 2;
    }

    if (hwcfg4.b.ded_fifo_en)
    {
        num_in_eps =
            (num_in_eps > num_tx_fifos) ? num_tx_fifos : num_in_eps;
    }

    return num_in_eps;
}

static uint32_t usb_dc_calc_num_out_eps(void)
{
    uint32_t num_out_eps = 0;
    hwcfg1_data_t hwcfg1 = {.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->ghwcfg1)};
    hwcfg2_data_t hwcfg2 = {.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->ghwcfg2)};
    uint32_t num_eps = hwcfg2.b.num_dev_ep;
    int i;

    hwcfg1.d32 = hwcfg1.d32 >> 3;
    for (i = 0; i < num_eps; ++i)
    {
        if (!(hwcfg1.d32 & 0x1))
        {
            num_out_eps++;
        }

        hwcfg1.d32 >>= 2;
    }
    return num_out_eps;
}


static void usb_dc_core_init(T_USB_DC *udc)
{
    uint32_t temp = 0;
    dwc_otg_core_global_regs_t *global_regs = REGS_CORE_GLOBAL;
    gahbcfg_data_t ahbcfg = {.d32 = 0 };
    gusbcfg_data_t usbcfg = {.d32 = 0 };
    hwcfg2_data_t hwcfg2 = {.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->ghwcfg2)};

    usbcfg.d32 = DWC_READ_REG32(&global_regs->gusbcfg);

    /* Program the ULPI External VBUS bit if needed */
    usbcfg.b.ulpi_ext_vbus_drv = 0;

    /* Set external TS Dline pulsing */
    usbcfg.b.term_sel_dl_pulse = 0;
    DWC_WRITE_REG32(&global_regs->gusbcfg, usbcfg.d32);

    /* Reset the Controller */
    usb_dc_core_reset();

    /* Initialize parameters from Hardware configuration registers. */
    udc->num_in_eps = usb_dc_calc_num_in_eps();
    udc->num_out_eps = usb_dc_calc_num_out_eps();

    //4 This part is for reading the correct global->dtxfsiz[ ] values  (>>>)//AddedByJD
    {
        usbcfg.d32 = temp;
        DWC_WRITE_REG32(&REGS_CORE_GLOBAL->gusbcfg, usbcfg.d32);
        DWC_MDELAY(OTG_IP_DELAY);
    }

    /* This programming sequence needs to happen in FS mode before any other
     * programming occurs */
    if ((core_capacity_phy_speed_get() == HAL_USB_SPEED_FULL) &&
        (core_capacity_phy_type_get() == DWC_PHY_TYPE_PARAM_FS))
    {
        /* If FS mode with FS PHY */
        /* core_init() is now called on every switch so only call the
         * following for the first time through. */
        if (!udc->phy_init_done)
        {
            udc->phy_init_done = 1;
            usbcfg.d32 = DWC_READ_REG32(&global_regs->gusbcfg);
            usbcfg.b.physel = 1;
            DWC_WRITE_REG32(&global_regs->gusbcfg, usbcfg.d32);

            /* Reset after a PHY select */
            usb_dc_core_reset();
        }

        {
            usb_dc_init_devspd();
        }

    } /* endif speed == DWC_SPEED_PARAM_FULL */
    else
    {
        /* High speed PHY. */
        if (!udc->phy_init_done)
        {
            udc->phy_init_done = 1;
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
            usb_dc_core_reset();
        }
    }

    usbcfg.d32 = DWC_READ_REG32(&global_regs->gusbcfg);
    usbcfg.b.ulpi_fsls = 0;
    usbcfg.b.ulpi_clk_sus_m = 0;
    DWC_WRITE_REG32(&global_regs->gusbcfg, usbcfg.d32);

    /* Program the GAHBCFG Register. */
    switch (hwcfg2.b.architecture)
    {
    case DWC_INT_DMA_ARCH:
        /* Old value was DWC_GAHBCFG_INT_DMA_BURST_INCR - done for
           Host mode ISOC in issue fix - vahrama */
        ahbcfg.b.hburstlen = DWC_GAHBCFG_INT_DMA_BURST_INCR4;
        break;

    }

    ahbcfg.b.dmaenable = (core_capacity_dma_mode_get() != DMA_MODE_NA);
    DWC_WRITE_REG32(&global_regs->gahbcfg, ahbcfg.d32);

    /*
     * Program the GUSBCFG register.
     */
    usbcfg.d32 = DWC_READ_REG32(&global_regs->gusbcfg);
    // bbpro op_mode is DWC_MODE_NO_SRP_CAPABLE_DEVICE
    switch (hwcfg2.b.op_mode)
    {
    case DWC_MODE_NO_SRP_CAPABLE_DEVICE:
        usbcfg.b.hnpcap = 0;
        usbcfg.b.srpcap = 0;
        break;
    }

    DWC_WRITE_REG32(&global_regs->gusbcfg, usbcfg.d32);

    gotgctl_data_t gotgctl = {.d32 = 0 };
    gotgctl.b.otgver = 0;
    DWC_MODIFY_REG32(&REGS_CORE_GLOBAL->gotgctl, 0,
                     gotgctl.d32);


    usbcfg.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->gusbcfg);

    usbcfg.b.force_dev_mode = 1;

    DWC_WRITE_REG32(&REGS_CORE_GLOBAL->gusbcfg, usbcfg.d32);
    DWC_MDELAY(OTG_IP_DELAY);
}

static void usb_dc_core_deinit(T_USB_DC *udc)
{
    udc->phy_init_done = 0;
}

void usb_dc_enable_device_interrupts(void)
{
    gintmsk_data_t intr_mask = {.d32 = 0 };
    dwc_otg_core_global_regs_t *global_regs = REGS_CORE_GLOBAL;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_CIL_CORE_INIT);

    //USB_PRINT_TRACE0("usb_dc_enable_device_interrupts:"" ++");


    /* Disable all interrupts. */
    DWC_WRITE_REG32(&global_regs->gintmsk, 0);

    /* Clear any pending interrupts */
    DWC_WRITE_REG32(&global_regs->gintsts, 0xFFFFFFFF);

    /* Enable the common interrupts */
    usb_dc_enable_common_interrupts();

    /* Enable interrupts */
    intr_mask.b.usbreset = 1;
    intr_mask.b.enumdone = 1;
    /* Disable Disconnect interrupt in Device mode */
    intr_mask.b.disconnect = 0;

    if (!core_capacity_mpi_enable())
    {
        intr_mask.b.inepintr = 1;
        intr_mask.b.outepintr = 1;
    }

//    intr_mask.b.erlysuspend = 1;

    //intr_mask.b.incomplisoout = 1;
    // if (!core_if->dma_desc_enable)
    // {
    //     intr_mask.b.incomplisoin = 1;
    // }

#ifdef DWC_EN_ISOC
    if (core_capacity_dma_mode_get() == DMA_MODE_SCATTER_GATHER)
    {

        dctl_data_t dctl = {.d32 = 0 };
        dctl.b.ifrmnum = 1;
        DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->dctl,
                         0, dctl.d32);
    }
    else if (core_capacity_dma_mode_get() == DMA_MODE_NA)
    {
        intr_mask.b.incomplisoin = 1;
        intr_mask.b.incomplisoout = 1;
    }
#endif /* DWC_EN_ISOC */
//  intr_mask.b.sofintr = 1;
    DWC_MODIFY_REG32(&global_regs->gintmsk, intr_mask.d32, intr_mask.d32);

    if (dbg)
    {
        USB_PRINT_TRACE2("usb_dc_enable_device_interrupts:"" END, gintmsk=%08x, dctl 0x%x",
                         DWC_READ_REG32(&global_regs->gintmsk),  DWC_READ_REG32(&REGS_DEV_GLOBAL->dctl));
    }
}

void usb_dc_core_dev_init(T_USB_DC *udc)
{
    int i;
    dwc_otg_core_global_regs_t *global_regs = REGS_CORE_GLOBAL;
    dcfg_data_t dcfg = {.d32 = 0 };
    grstctl_t resetctl = {.d32 = 0 };
    uint32_t rx_fifo_size;
    fifosize_data_t nptxfifosize = { 0 };
    fifosize_data_t txfifosize = { 0 };
    dthrctl_data_t dthrctl;
    gdfifocfg_data_t gdfifocfg = {.d32 = 0 };
    hwcfg3_data_t hwcfg3 = {.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->ghwcfg3) };
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_CIL_CORE_INIT);
    uint8_t num_in_eps = udc->num_in_eps;
    uint8_t num_out_eps = udc->num_out_eps;
    /* Restart the Phy Clock */
    pcgcctl_data_t pcgcctl = {.d32 = 0 };
    /* Restart the Phy Clock */
    pcgcctl.b.stoppclk = 1;
    DWC_MODIFY_REG32(REG_PCGCCTL, pcgcctl.d32, 0);
    DWC_UDELAY(10);

    /* Device configuration register */
    usb_dc_init_devspd();
    dcfg.d32 = DWC_READ_REG32(&REGS_DEV_GLOBAL->dcfg);
    dcfg.b.descdma = ((core_capacity_dma_mode_get() == DMA_MODE_SCATTER_GATHER)) ? 1 : 0;
    dcfg.b.perfrint = DWC_DCFG_FRAME_INTERVAL_80;
//    dcfg.b.endevoutnak = 1;
    DWC_WRITE_REG32(&REGS_DEV_GLOBAL->dcfg, dcfg.d32);

    /* Configure data FIFO sizes */
    if (core_capacity_dynamic_fifo_enable())
    {

        rx_fifo_size = core_capacity_ep_rx_fifo_size_get();
        DWC_WRITE_REG32(&global_regs->grxfsiz, rx_fifo_size);
        /*
         * Tx FIFOs These FIFOs are numbered from 1 to 15.
         * Indexes of the FIFO size module parameters in the
         * dev_tx_fifo_size array and the FIFO size registers in
         * the dtxfsiz array run from 0 to 14.
         */

        /* Non-periodic Tx FIFO */
        nptxfifosize.b.depth = core_capacity_epn_tx_fifo_size_get(0);
        nptxfifosize.b.startaddr = core_capacity_ep_rx_fifo_size_get();

        DWC_WRITE_REG32(&global_regs->gnptxfsiz, nptxfifosize.d32);
        if (dbg)
        {

            USB_PRINT_TRACE2("usb_dc_core_dev_init:"" new gnptxfsiz=%08x, new grxfsiz=%08x",
                             DWC_READ_REG32(&global_regs->gnptxfsiz), DWC_READ_REG32(&global_regs->grxfsiz));
        }
        txfifosize.b.startaddr =
            nptxfifosize.b.startaddr + nptxfifosize.b.depth;

        for (i = 0; i < num_in_eps; i++)
        {

            txfifosize.b.depth =
                core_capacity_epn_tx_fifo_size_get(i + 1);
            DWC_WRITE_REG32(&global_regs->dtxfsiz[i],
                            txfifosize.d32);
            if (dbg)
            {

                USB_PRINT_TRACE2("usb_dc_core_dev_init:"" new dtxfsiz[%d]=%08x",
                                 i, DWC_READ_REG32(&global_regs->dtxfsiz[i]));
            }

            txfifosize.b.startaddr += txfifosize.b.depth;
        }

        /* Calculating DFIFOCFG for Device mode to include RxFIFO and NPTXFIFO
         * Before 3.00a EpInfoBase was being configured in ep enable/disable
         * routine as well. Starting from 3.00a it will be set to the end of
         * allocated FIFO space here due to ep 0 OUT always keeping enabled
         */
        gdfifocfg.d32 = DWC_READ_REG32(&global_regs->gdfifocfg);
        gdfifocfg.b.gdfifocfg = (hwcfg3.d32 >> 16);
        DWC_WRITE_REG32(&global_regs->gdfifocfg, gdfifocfg.d32);

        gdfifocfg.b.epinfobase = txfifosize.b.startaddr;
        DWC_WRITE_REG32(&global_regs->gdfifocfg, gdfifocfg.d32);
    }

    /* Flush the FIFOs */
    usb_dc_flush_tx_fifo(0x10);   /* all Tx FIFOs */
    usb_dc_flush_rx_fifo();

    /* Flush the Learning Queue. */
    resetctl.b.intknqflsh = 1;
    DWC_WRITE_REG32(&REGS_CORE_GLOBAL->grstctl, resetctl.d32);

    /* Clear all pending Device Interrupts */
    /** @todo - if the condition needed to be checked
     *  or in any case all pending interrutps should be cleared?
     */

    if (core_capacity_mpi_enable())
    {
        for (i = 0; i <= num_in_eps; ++i)
        {
            DWC_WRITE_REG32(&REGS_DEV_GLOBAL->diepeachintmsk[i], 0);
        }

        for (i = 0; i <= num_out_eps; ++i)
        {
            DWC_WRITE_REG32(&REGS_DEV_GLOBAL->doepeachintmsk[i], 0);
        }

        DWC_WRITE_REG32(&REGS_DEV_GLOBAL->deachint, 0xFFFFFFFF);
        DWC_WRITE_REG32(&REGS_DEV_GLOBAL->deachintmsk, 0);
    }
    else
    {
        DWC_WRITE_REG32(&REGS_DEV_GLOBAL->diepmsk, 0);
        DWC_WRITE_REG32(&REGS_DEV_GLOBAL->doepmsk, 0);
        DWC_WRITE_REG32(&REGS_DEV_GLOBAL->daint, 0xFFFFFFFF);
        DWC_WRITE_REG32(&REGS_DEV_GLOBAL->daintmsk, 0);
    }

    for (i = 0; i <= num_in_eps; i++)
    {
        depctl_data_t depctl;
        depctl.d32 = DWC_READ_REG32(&REGS_DEV_IN_EPS(i)->diepctl);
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

        DWC_WRITE_REG32(&REGS_DEV_IN_EPS(i)->diepctl, depctl.d32);
        DWC_WRITE_REG32(&REGS_DEV_IN_EPS(i)->dieptsiz, 0);
        DWC_WRITE_REG32(&REGS_DEV_IN_EPS(i)->diepdma, 0);
        DWC_WRITE_REG32(&REGS_DEV_IN_EPS(i)->diepint, 0xFF);
    }

    for (i = 1; i <= num_out_eps; i++)
    {
        depctl_data_t depctl;
        depctl.d32 = DWC_READ_REG32(&REGS_DEV_OUT_EPS(i)->doepctl);
        if (depctl.b.epena)
        {
            int j = 0;
            dctl_data_t dctl = {.d32 = 0 };
            gintmsk_data_t gintsts = {.d32 = 0 };
            doepint_data_t doepint = {.d32 = 0 };
            dctl.b.sgoutnak = 1;
            DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->dctl, 0, dctl.d32);
#if !DMA_ENABLE
            device_grxsts_data_t status;
            if (!core_if->dma_enable)
            {
                do
                {
                    j++;
                    DWC_UDELAY(10);
                    gintsts.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->gintsts);
                    if (j == 100000)
                    {
                        break;
                    }
                }
                while (!gintsts.b.rxstsqlvl);
                status.d32 = DWC_READ_REG32(&global_regs->grxstsp);
                if (status.b.pktsts == DWC_DSTS_GOUT_NAK)
                {
                    USB_PRINT_WARN0("usb_dc_core_dev_init:"" Global OUT NAK");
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
                gintsts.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->gintsts);
                if (j == 100000)
                {
                    break;
                }
            }
            while (!gintsts.b.goutnakeff);
            gintsts.d32 = 0;
            gintsts.b.goutnakeff = 1;
            DWC_WRITE_REG32(&REGS_CORE_GLOBAL->gintsts, gintsts.d32);

            depctl.d32 = 0;
            depctl.b.epdis = 1;
            depctl.b.snak = 1;
            j = 0;
            DWC_WRITE_REG32(&REGS_DEV_OUT_EPS(i)->doepctl, depctl.d32);
            do
            {
                j++;
                DWC_UDELAY(10);
                doepint.d32 =
                    DWC_READ_REG32(&REGS_DEV_OUT_EPS(i)->doepint);
                if (j == 100000)
                {
                    break;
                }
            }
            while (!doepint.b.epdisabled);

            doepint.b.epdisabled = 1;
            DWC_WRITE_REG32(&REGS_DEV_OUT_EPS(i)->doepint, doepint.d32);

            dctl.d32 = 0;
            dctl.b.cgoutnak = 1;
            DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->dctl, 0, dctl.d32);
        }
        else
        {
            depctl.d32 = 0;
        }

        DWC_WRITE_REG32(&REGS_DEV_OUT_EPS(i)->doepctl, depctl.d32);
        DWC_WRITE_REG32(&REGS_DEV_OUT_EPS(i)->doeptsiz, 0);
        DWC_WRITE_REG32(&REGS_DEV_OUT_EPS(i)->doepdma, 0);
        DWC_WRITE_REG32(&REGS_DEV_OUT_EPS(i)->doepint, 0xFF);
    }

    if (core_capacity_dynamic_fifo_enable() && core_capacity_dma_mode_get() != DMA_MODE_NA)
    {
        udc->setup_desc_index = 0;

        dthrctl.d32 = 0;

        DWC_WRITE_REG32(&REGS_DEV_GLOBAL->dtknqr3_dthrctl,
                        dthrctl.d32);

    }

    usb_dc_enable_device_interrupts();

    // {
    //     diepmsk_data_t msk = {.d32 = 0 };
    //     msk.b.txfifoundrn = 1;
    //     if (core_capacity_mpi_enable())
    //     {
    //         DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->diepeachintmsk[0],
    //                          msk.d32, msk.d32);
    //     }
    //     else
    //     {
    //         DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->diepmsk,
    //                          msk.d32, msk.d32);
    //     }
    // }
    if (core_capacity_mpi_enable())
    {
        /* Set NAK on Babble */
        dctl_data_t dctl = {.d32 = 0 };
        dctl.b.nakonbble = 1;
        DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->dctl, 0, dctl.d32);
    }

}

void usb_dc_ep0_interrupt_enable(dwc_ep_t *ep)
{
    daint_data_t daintmsk = {.d32 = 0 };

    daintmsk.b.inep0 = 1;
    daintmsk.b.outep0 = 1;
    if (core_capacity_mpi_enable())
    {
        DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->deachintmsk, 0, daintmsk.d32);
    }
    else
    {
        DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->daintmsk, 0, daintmsk.d32);
    }
    USB_PRINT_INFO2("usb_dc_ep0_interrupt_enable:0x%x-0x%x",
                    DWC_READ_REG32(&REGS_DEV_GLOBAL->deachintmsk), DWC_READ_REG32(&REGS_DEV_GLOBAL->doepeachintmsk[0]));
}

void usb_dc_ep0_interrupt_disable(dwc_ep_t *ep)
{
    daint_data_t daintmsk = {.d32 = 0 };

    daintmsk.b.inep0 = 1;
    daintmsk.b.outep0 = 1;
    if (core_capacity_mpi_enable())
    {
        DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->deachintmsk, daintmsk.d32, 0);
    }
    else
    {
        DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->daintmsk, daintmsk.d32, 0);
    }
}

void usb_dc_epn_interrupt_enable(dwc_ep_t *ep)
{
    daint_data_t daintmsk = {.d32 = 0 };
    uint8_t num = ep->num;
    bool is_in = ep->is_in;

    if (is_in)
    {
        daintmsk.ep.in |= (1 << num);
    }
    else
    {
        daintmsk.ep.out |= (1 << num);
    }
    if (core_capacity_mpi_enable())
    {
        DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->deachintmsk, 0, daintmsk.d32);
    }
    else
    {
        DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->daintmsk, 0, daintmsk.d32);
    }
}

void usb_dc_epn_interrupt_disable(dwc_ep_t *ep)
{
    daint_data_t daintmsk = {.d32 = 0 };
    uint8_t num = ep->num;
    bool is_in = ep->is_in;

    if (is_in)
    {
        daintmsk.ep.in |= (1 << num);
    }
    else
    {
        daintmsk.ep.out |= (1 << num);
    }
    if (core_capacity_mpi_enable())
    {
        DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->deachintmsk, daintmsk.d32, 0);
    }
    else
    {
        DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->daintmsk, daintmsk.d32, 0);
    }
}

void usb_dc_ep_interrupt_enable(T_USB_DC_EP *ep)
{
    if (ep->dwc_ep.num == 0)
    {
        usb_dc_ep0_interrupt_enable(&ep->dwc_ep);
    }
    else
    {
        usb_dc_epn_interrupt_enable(&ep->dwc_ep);
    }
}

void usb_dc_ep_interrupt_disable(T_USB_DC_EP *ep)
{
    if (ep->dwc_ep.num == 0)
    {
        usb_dc_ep0_interrupt_disable(&ep->dwc_ep);
    }
    else
    {
        usb_dc_epn_interrupt_disable(&ep->dwc_ep);
    }
}

void usb_dc_ep0_activate(dwc_ep_t *ep)
{
    dsts_data_t dsts;
    depctl_data_t diepctl;
    depctl_data_t doepctl;
    dctl_data_t dctl = {.d32 = 0 };
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_EO0);

    /* Read the Device Status and Endpoint 0 Control registers */
    dsts.d32 = DWC_READ_REG32(&REGS_DEV_GLOBAL->dsts);
    diepctl.d32 = DWC_READ_REG32(&REGS_DEV_IN_EPS(0)->diepctl);
    doepctl.d32 = DWC_READ_REG32(&REGS_DEV_OUT_EPS(0)->doepctl);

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

    DWC_WRITE_REG32(&REGS_DEV_IN_EPS(0)->diepctl, diepctl.d32);

    dctl.b.cgnpinnak = 1;
    DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->dctl, dctl.d32, dctl.d32);
    ep->active = 1;
    if (dbg)
    {
        USB_PRINT_TRACE3("usb_dc_ep0_activate: doepctl0=%0x, diepctl0=%0x, dctl=%x",
                         doepctl.d32,
                         DWC_READ_REG32(&REGS_DEV_IN_EPS(0)->diepctl), DWC_READ_REG32(&REGS_DEV_GLOBAL->dctl));
    }

}

void usb_dc_ep_activate(dwc_ep_t *ep)
{
    depctl_data_t depctl;
    volatile uint32_t *addr;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_CIL);

    /* Read DEPCTLn register */
    if (ep->is_in == 1)
    {
        addr = &REGS_DEV_IN_EPS(ep->num)->diepctl;
    }
    else
    {
        addr = &REGS_DEV_OUT_EPS(ep->num)->doepctl;
    }

    /* If the EP is already active don't change the EP Control
     * register. */
    depctl.d32 = DWC_READ_REG32(addr);
    if (!depctl.b.usbactep)
    {
        depctl.b.mps = ep->maxpacket;
        depctl.b.eptype = ep->type;
        if (ep->is_in)
        {
            depctl.b.txfnum = ep->tx_fifo_num;
        }
        depctl.b.setd0pid = 1;
        depctl.b.usbactep = 1;

        DWC_WRITE_REG32(addr, depctl.d32);
    }

    /* Enable the Interrupt for this EP */
    if (core_capacity_mpi_enable())
    {
        uint8_t dma_mode = core_capacity_dma_mode_get();
        if (ep->is_in == 1)
        {
            diepmsk_data_t diepmsk = {.d32 = 0 };
            diepmsk.b.xfercompl = 1;
            diepmsk.b.timeout = 1;
            diepmsk.b.epdisabled = 1;
            diepmsk.b.ahberr = 1;
            diepmsk.b.intknepmis = 1;
            if (!core_capacity_dynamic_fifo_enable() && dma_mode != DMA_MODE_NA)
            {
                diepmsk.b.intknepmis = 0;
            }
            diepmsk.b.txfifoundrn = 1;  //?????
            if (ep->type == DWC_OTG_EP_TYPE_ISOC)
            {
                if (dma_mode == DMA_MODE_SCATTER_GATHER)
                {
                    diepmsk.b.bna = 1;
                }
            }

            DWC_WRITE_REG32(&REGS_DEV_GLOBAL->diepeachintmsk[ep->num], diepmsk.d32);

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
                if (dma_mode == DMA_MODE_SCATTER_GATHER)
                {
                    doepmsk.b.bna = 1;
                }
            }

            DWC_WRITE_REG32(&REGS_DEV_GLOBAL->doepeachintmsk[ep->num], doepmsk.d32);
        }
    }
    else
    {
        if (ep->type == DWC_OTG_EP_TYPE_ISOC)
        {
            if (ep->is_in)
            {
//                diepmsk_data_t diepmsk = {.d32 = 0 };
//                diepmsk.b.nak = 1;
//                DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->diepmsk, 0, diepmsk.d32);
            }
            else
            {
                /* data book show this information !!! */
                /* Applies to control OUT endpoints only. */
                doepmsk_data_t doepmsk = {.d32 = 0 };
                doepmsk.b.outtknepdis = 1;
                DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->doepmsk, 0, doepmsk.d32);
            }
        }
    }
    usb_dc_epn_interrupt_enable(ep);
    if (dbg)
    {

        USB_PRINT_INFO4("usb_dc_ep_activate:"" EP%d-%d,active = %d,DAINTMSK = %08x",
                        ep->num,
                        ep->is_in,
                        ep->active,
                        DWC_READ_REG32(&REGS_DEV_GLOBAL->daintmsk));
    }



    dctl_data_t dctl = {.d32 = 0 };
    dctl.d32 = DWC_READ_REG32(&REGS_DEV_GLOBAL->dctl);
    USB_PRINT_INFO1("usb_dc_ep_activate: dctl = %x", dctl.d32);

//#ifdef _IGNORE_FRM_NUM_
//    dctl.b.ifrmnum = 1;
//    DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->dctl, 0, dctl.d32);
//    USB_PRINT_INFO1("usb_dc_ep_activate: dctl = %x", dctl.d32);
//#endif

    ep->active = 1;
    return;
}

int usb_dc_ep_deactivate(dwc_ep_t *ep)
{
    depctl_data_t depctl = {.d32 = 0 };
    volatile uint32_t *depctl_addr = 0;
    volatile uint32_t *depint_addr = 0;
//    dcfg_data_t dcfg;
//    uint8_t i = 0;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_CIL);
    uint8_t loop = 0;
    int status = 0;

    ep->active = 0;
    usb_dc_epn_interrupt_disable(ep);

    dctl_data_t dctl = {.d32 = 0 };
    dctl.d32 = DWC_READ_REG32(&REGS_DEV_GLOBAL->dctl);
    USB_PRINT_INFO1("usb_dc_ep_deactivate: dctl = %x", dctl.d32);

    /* Read DEPCTLn register */
    if (ep->is_in == 1)
    {
        depctl_addr = &REGS_DEV_IN_EPS(ep->num)->diepctl;
        depint_addr = &REGS_DEV_IN_EPS(ep->num)->diepint;
    }
    else
    {
        depctl_addr = &REGS_DEV_OUT_EPS(ep->num)->doepctl;
        depint_addr = &REGS_DEV_OUT_EPS(ep->num)->doepint;
    }

    depctl.d32 = DWC_READ_REG32(depctl_addr);

    depctl.b.usbactep = 0;

    if (ep->is_in == 1)
    {
        depctl.b.txfnum = 0;
    }

    if (core_capacity_dma_mode_get() == DMA_MODE_SCATTER_GATHER)
    {
        depctl.b.epdis = 1;
    }

    DWC_WRITE_REG32(depctl_addr, depctl.d32);
    depctl.d32 = DWC_READ_REG32(depctl_addr);
    if (core_capacity_dma_mode_get() != DMA_MODE_NA && depctl.b.epena)
    {
        depctl_data_t depctl = {.d32 = 0 };
        if (ep->is_in)
        {
            diepint_data_t diepint = {.d32 = 0 };

            depctl.b.snak = 1;
            DWC_WRITE_REG32(depctl_addr, depctl.d32);
            do
            {
                DWC_UDELAY(10);
                diepint.d32 =
                    DWC_READ_REG32(depint_addr);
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
            DWC_WRITE_REG32(depint_addr, diepint.d32);
            depctl.d32 = 0;
            depctl.b.epdis = 1;
            depctl.b.txfnum = 0;
            depctl.b.usbactep = 0;
            DWC_WRITE_REG32(depctl_addr, depctl.d32);
            loop = 0;
            do
            {
                DWC_UDELAY(10);
                diepint.d32 =
                    DWC_READ_REG32(depint_addr);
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
            DWC_WRITE_REG32(depint_addr, diepint.d32);
        }
        else
        {
            dctl_data_t dctl = {.d32 = 0};
            gintmsk_data_t gintsts = {.d32 = 0};
            doepint_data_t doepint = {.d32 = 0};
            dctl.b.sgoutnak = 1;
            DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->dctl, 0, dctl.d32);
            do
            {
                DWC_UDELAY(10);
                gintsts.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->gintsts);
            }
            while (!gintsts.b.goutnakeff);
            gintsts.d32 = 0;
            gintsts.b.goutnakeff = 1;
            DWC_WRITE_REG32(&REGS_CORE_GLOBAL->gintsts, gintsts.d32);

            depctl.d32 = 0;
            depctl.b.epdis = 1;
            depctl.b.snak = 1;
            DWC_WRITE_REG32(depctl_addr, depctl.d32);
            do
            {
                DWC_UDELAY(10);
                doepint.d32 = DWC_READ_REG32(depint_addr);
            }
            while (!doepint.b.epdisabled);

            doepint.b.epdisabled = 1;
            DWC_WRITE_REG32(depint_addr, doepint.d32);

            dctl.d32 = 0;
            dctl.b.cgoutnak = 1;
            DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->dctl, 0, dctl.d32);

            depctl.b.usbactep = 0;
            DWC_WRITE_REG32(depctl_addr, depctl.d32);
        }
    }


    uint32_t epint = DWC_READ_REG32(depint_addr);
    DWC_WRITE_REG32(depint_addr, epint);

    if (dbg)
    {

        USB_PRINT_TRACE4("usb_dc_ep_deactivate: ep%d-%d, dctl %x, diepint %x",
                         ep->is_in, ep->num, DWC_READ_REG32(&REGS_DEV_GLOBAL->dctl),
                         DWC_READ_REG32(depint_addr));

    }

    return status;
}

static void _usb_dc_ep_set_stall(dwc_ep_t *dwc_ep)
{
    depctl_data_t depctl = {.d32 = 0 };
    volatile uint32_t *depctl_addr = 0;

    if (dwc_ep->is_in == 1)
    {
        depctl_addr = &(REGS_DEV_IN_EPS(dwc_ep->num)->diepctl);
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
        depctl_addr = &(REGS_DEV_OUT_EPS(dwc_ep->num)->doepctl);
        depctl.d32 = DWC_READ_REG32(depctl_addr);

        /* set the stall bit */
        depctl.b.stall = 1;
        DWC_WRITE_REG32(depctl_addr, depctl.d32);
    }
}

void usb_dc_ep_set_stall(T_USB_DC *pcd, T_USB_DC_EP *ep)
{
    dwc_ep_t *dwc_ep = &ep->dwc_ep;
    uint8_t addr = ep->addr;

    USB_PRINT_INFO1("usb_dc_ep_set_stall:"" ep 0x%x", addr);
    if (addr == 0)
    {
        dwc_ep->is_in = 1;
        _usb_dc_ep_set_stall(dwc_ep);
        dwc_ep->is_in = 0;
        _usb_dc_ep_set_stall(dwc_ep);
        pcd->ep0state = EP0_IDLE;
        ep->stopped = 1;
        ep0_out_start(pcd);
    }
    else
    {
        _usb_dc_ep_set_stall(dwc_ep);
        ep->stopped = 1;
        ep->stall = 1;
    }

    //USB_PRINT_TRACE1("usb_dc_ep_set_stall:"" DEPCTL=%0x", DWC_READ_REG32(depctl_addr));

    return;
}

void usb_dc_ep_clear_stall(T_USB_DC *pcd, T_USB_DC_EP *ep)
{
    dwc_ep_t *dwc_ep = &ep->dwc_ep;
    depctl_data_t depctl;
    volatile uint32_t *depctl_addr;

    if (dwc_ep->is_in == 1)
    {
        depctl_addr = &(REGS_DEV_IN_EPS(dwc_ep->num)->diepctl);
    }
    else
    {
        depctl_addr = &(REGS_DEV_OUT_EPS(dwc_ep->num)->doepctl);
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
    if (dwc_ep->type == DWC_OTG_EP_TYPE_INTR ||
        dwc_ep->type == DWC_OTG_EP_TYPE_BULK)
    {
        depctl.b.setd0pid = 1;  /* DATA0 */
    }

    DWC_WRITE_REG32(depctl_addr, depctl.d32);

    usb_dc_ep_activate(dwc_ep);
    ep->stall = 0;
    ep->stopped = 0;
    USB_PRINT_INFO3("usb_dc_ep_clear_stall, ep%d-%d DEPCTL=%0x", dwc_ep->num, (dwc_ep->is_in),
                    DWC_READ_REG32(depctl_addr));
    return;
}

void usb_dc_flush_tx_fifo(const int num)
{
    dwc_otg_core_global_regs_t *global_regs = REGS_CORE_GLOBAL;
    volatile grstctl_t greset = {.d32 = 0 };
    int count = 0;

    //USB_PRINT_TRACE1("usb_dc_flush_tx_fifo:"" Flush Tx FIFO %d", num);

    greset.b.txfflsh = 1;
    greset.b.txfnum = num;
    DWC_WRITE_REG32(&global_regs->grstctl, greset.d32);

    do
    {
        greset.d32 = DWC_READ_REG32(&global_regs->grstctl);
        if (++count > 10000)
        {
            USB_PRINT_WARN2("usb_dc_flush_tx_fifo:"" HANG! GRSTCTL=%0x GNPTXSTS=0x%08x",
                            greset.d32,  DWC_READ_REG32(&global_regs->gnptxsts));
            break;
        }
        DWC_UDELAY(1);
    }
    while (greset.b.txfflsh == 1);

    /* Wait for 3 PHY Clocks */
    DWC_UDELAY(1);
}

void usb_dc_flush_rx_fifo(void)
{
    dwc_otg_core_global_regs_t *global_regs = REGS_CORE_GLOBAL;
    volatile grstctl_t greset = {.d32 = 0 };
    int count = 0;

    greset.b.rxfflsh = 1;
    DWC_WRITE_REG32(&global_regs->grstctl, greset.d32);

    do
    {
        greset.d32 = DWC_READ_REG32(&global_regs->grstctl);
        if (++count > 10000)
        {
            USB_PRINT_WARN1("usb_dc_flush_rx_fifo:"" HANG! GRSTCTL=%0x", greset.d32);
            break;
        }
        DWC_UDELAY(1);
    }
    while (greset.b.rxfflsh == 1);

    /* Wait for 3 PHY Clocks */
    DWC_UDELAY(1);
}

void usb_dc_core_reset(void)
{
    dwc_otg_core_global_regs_t *global_regs = REGS_CORE_GLOBAL;
    volatile grstctl_t greset = {.d32 = 0 };
    int count = 0;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_CIL_CORE_INIT);
    if (dbg)
    {
        USB_PRINT_TRACE0("usb_dc_core_reset: ++");
    }
    /* Wait for AHB master IDLE state. */
    do
    {
        DWC_UDELAY(10);
        greset.d32 = DWC_READ_REG32(&global_regs->grstctl);
        if (++count > 100000)
        {
            USB_PRINT_WARN1("usb_dc_core_reset:"" HANG! AHB Idle GRSTCTL=%0x", greset.d32);
            return;
        }
    }
    while (greset.b.ahbidle == 0);

    /* Core Soft Reset */
    count = 0;
    greset.b.csftrst = 1;
    DWC_WRITE_REG32(&global_regs->grstctl, greset.d32);
#if defined(CONFIG_SOC_SERIES_RTL87X3D) || defined(IC_RTL87X3E_C)
    do
    {
        greset.d32 = DWC_READ_REG32(&global_regs->grstctl);
        if (++count > 10000)
        {
            USB_PRINT_WARN1("usb_dc_core_reset:"" HANG! Soft Reset GRSTCTL=%0x", greset.d32);
            break;
        }
        DWC_UDELAY(1);
    }
    while (greset.b.csftrst == 1);
    /* Wait for 3 PHY Clocks */
    DWC_UDELAY(100);
    //USB_PRINT_TRACE0("usb_dc_core_reset:"" END");
#elif defined(IC_RTL87X2J) || defined(CONFIG_SOC_SERIES_RTL87X3G)
    do
    {
        greset.d32 = DWC_READ_REG32(&global_regs->grstctl);
        if (++count > 10000)
        {
            USB_PRINT_WARN1("usb_dc_core_reset:"" HANG! Soft Reset GRSTCTL=%0x", greset.d32);
            break;
        }
        DWC_UDELAY(1);
    }
    while (greset.b.csftrstdone == 0);

    greset.d32 = DWC_READ_REG32(&global_regs->grstctl);
    greset.b.csftrst = 0;
    greset.b.csftrstdone = 1;
    DWC_WRITE_REG32(&global_regs->grstctl, greset.d32);

    count = 0;
    do
    {
        DWC_UDELAY(10);
        greset.d32 = DWC_READ_REG32(&global_regs->grstctl);
        if (++count > 100000)
        {
//            USB_PRINT_WARN1("usb_dc_core_reset:"" HANG! AHB Idle GRSTCTL=%0x", greset.d32);
            return;
        }
    }
    while (greset.b.ahbidle == 0);
    /* Wait for 3 PHY Clocks */
    DWC_UDELAY(1);
    //USB_PRINT_TRACE0("usb_dc_core_reset:"" END");
#endif
}

USB_USER_SPEC_SECTION
uint8_t usb_dc_is_device_mode(void)
{
    return 1;
}

uint32_t usb_dc_read_dev_out_ep_intr(dwc_ep_t *_ep)
{
    uint32_t v = 0;
    doepmsk_data_t msk = {.d32 = 0 };

    if (!core_capacity_mpi_enable())
    {
        msk.d32 = DWC_READ_REG32(&REGS_DEV_GLOBAL->doepmsk);
        v = DWC_READ_REG32(&REGS_DEV_OUT_EPS(_ep->num)->doepint) & msk.d32;
    }
    else
    {
        msk.d32 = DWC_READ_REG32(&REGS_DEV_GLOBAL->doepeachintmsk[_ep->num]);

        v = DWC_READ_REG32(&REGS_DEV_OUT_EPS(_ep->num)->doepint) & msk.d32;
        USB_PRINT_INFO2("usb_dc_read_dev_out_ep_intr:0x%x-0x%x", msk.d32,
                        DWC_READ_REG32(&REGS_DEV_OUT_EPS(_ep->num)->doepint));
    }
    return v;
}

USB_USER_SPEC_SECTION
static inline uint32_t usb_dc_read_dev_in_ep_intr(dwc_ep_t *ep)
{
    uint32_t v, msk, emp;
    v = 0;
    if (!core_capacity_mpi_enable())
    {
        msk = DWC_READ_REG32(&REGS_DEV_GLOBAL->diepmsk);
        emp = DWC_READ_REG32(&REGS_DEV_GLOBAL->InEpTxfEmpMsk);
        msk |= ((emp >> ep->num) & 0x1) << 7;
        v = DWC_READ_REG32(&REGS_DEV_IN_EPS(ep->num)->diepint) & msk;
    }
    else
    {
        msk = DWC_READ_REG32(&REGS_DEV_GLOBAL->diepeachintmsk[ep->num]);
        emp = DWC_READ_REG32(&REGS_DEV_GLOBAL->InEpTxfEmpMsk);
        msk |= ((emp >> ep->num) & 0x1) << 7;
        v = DWC_READ_REG32(&REGS_DEV_IN_EPS(ep->num)->diepint) & msk;
    }

    return v;
}

#if !MPI_SUPPORT
void usb_dc_iso_xfer_fail_handler_init(T_USB_DC_ISO_XFER_FAIL_HANDLER in_handler,
                                       T_USB_DC_ISO_XFER_FAIL_HANDLER out_handler)
{
    p_usb_dc_iso_in_xfer_fail_handler = in_handler;
    p_usb_dc_iso_out_xfer_fail_handler = out_handler;
}
#endif

USB_USER_SPEC_SECTION
void usb_dc_request_done(T_USB_DC_EP *ep, T_USB_DC_REQUEST *req,
                         int32_t status)
{
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_PCD);
    T_USB_DC *udc = ep->pcd;
    T_CRITICAL_REGION_HANDLE lock = udc->critical_region_handle;
    T_HAL_USB_REQUEST_BLOCK *urb = &req->urb;
    T_HAL_USB_ISR_HOOKS *hooks = (T_HAL_USB_ISR_HOOKS *)ep->priv;
    int opt = 0;

    if (dbg)
    {
        USB_PRINT_INFO4("usb_dc_request_done: ep%d-%d pcd(ep, req)(%p, %p)",
                        ep->dwc_ep.num, ep->dwc_ep.is_in, ep, req);
    }

    critical_region_enter(lock, &opt);
    ep->cur_req = NULL;
    critical_region_exit(lock, &opt);
    urb->status = status;

    if (urb->complete_in_isr)
    {
        if (urb->complete)
        {
            urb->complete(urb);
        }
    }
    else
    {

        T_HAL_USB_IRQ irq;
        if (UE_GET_DIR(ep->addr) == USB_DIR_IN)
        {
            if (UE_GET_ADDR(ep->addr) == 0)
            {
                irq = HAL_USB_IEP0_IRQ_XFER_DONE;
            }
            else
            {
                irq = HAL_USB_IEPn_IRQ_XFER_DONE;
            }
        }
        else
        {
            if (UE_GET_ADDR(ep->addr) == 0)
            {
                irq = HAL_USB_OEP0_IRQ_XFER_DONE;
            }
            else
            {
                irq = HAL_USB_OEPn_IRQ_XFER_DONE;
            }
        }
        T_HAL_USB_ISR_PARAM isr_param = {.xfer_done.is_iso = 0, .xfer_done.urb = urb};
        USB_DC_ISR_HANDLER_HOOKS(hooks, irq, &isr_param);
    }

}

/**
 * This function terminates all the requsts in the EP request queue.
 */
void usb_dc_request_nuke(T_USB_DC_EP *ep)
{
    T_USB_DC_REQUEST *req = ep->cur_req;

    ep->stopped = 1;

    if (req)
    {
        usb_dc_request_done(ep, req, -DWC_E_SHUTDOWN);
    }
}

/**
 * PCD Callback function for stopping the PCD when switching to Host
 * mode.
 *
 * @param p void pointer to the <code>T_USB_DC</code>
 */
int usb_dc_deinit(T_USB_DC *pcd)
{
    int i;
    T_USB_DC_EP *ep;

    gintmsk_data_t intr_mask = {.d32 = 0 };

    USB_PRINT_WARN0("usb_dc_deinit:");


    /* don't disconnect drivers more than once */
    if (pcd->ep0state == EP0_DISCONNECT)
    {
        return 0;
    }
    pcd->ep0state = EP0_DISCONNECT;

    usb_dc_core_deinit(pcd);
    /* Disable the NP Tx Fifo Empty Interrupt. */
    intr_mask.b.nptxfempty = 1;
    DWC_MODIFY_REG32(&REGS_CORE_GLOBAL->gintmsk,
                     intr_mask.d32, 0);

    /* Flush the FIFOs */
    /**@todo NGS Flush Periodic FIFOs */
    usb_dc_flush_tx_fifo(0x10);
    usb_dc_flush_rx_fifo();

    /* prevent new request submissions, kill any outstanding requests  */
    ep = &pcd->ep0;
    usb_dc_request_nuke(ep);
    /* prevent new request submissions, kill any outstanding requests  */
    for (i = 0; i < pcd->num_in_eps; i++)
    {
        T_USB_DC_EP *ep = &pcd->in_ep[i];
        usb_dc_request_nuke(ep);
        if (ep->dwc_ep.xfer_nuke)
        {
            ep->dwc_ep.xfer_nuke(&ep->dwc_ep);
        }
    }
    /* prevent new request submissions, kill any outstanding requests  */
    for (i = 0; i < pcd->num_out_eps; i++)
    {
        T_USB_DC_EP *ep = &pcd->out_ep[i];
        usb_dc_request_nuke(ep);
        if (ep->dwc_ep.xfer_nuke)
        {
            ep->dwc_ep.xfer_nuke(&ep->dwc_ep);
        }
    }

    critical_region_relase(pcd->critical_region_handle);
    return 1;
}

void usb_dc_init_ep(T_USB_DC *pcd, T_USB_DC_EP *pcd_ep,
                    uint32_t is_in, uint32_t ep_num)
{
    dwc_ep_t *dwc_ep = &pcd_ep->dwc_ep;
    /* Init EP structure */
    pcd_ep->desc = 0;
    pcd_ep->pcd = pcd;
    pcd_ep->stopped = 1;
    pcd_ep->stall = 0;
    pcd_ep->addr = ((is_in << 7) | ep_num);
    pcd_ep->magic = PCD_EP_VALIDITY_MAGIC;
    pcd_ep->cur_req = NULL;

    /* Init DWC ep structure */
    dwc_ep->is_in = is_in;
    dwc_ep->num = ep_num;
    dwc_ep->active = 0;
    dwc_ep->tx_fifo_num = ep_num;
    /* Control until ep is actvated */
    dwc_ep->type = DWC_OTG_EP_TYPE_CONTROL;
    dwc_ep->maxpacket = MAX_PACKET_SIZE;
}

/**
 * Initialize ep's
 */
void usb_dc_eps_init(T_USB_DC *pcd)
{
    int i;
    T_USB_DC_EP *ep = 0;
    uint8_t num_in_eps = pcd->num_in_eps;
    uint8_t num_out_eps = pcd->num_out_eps;

    /**
     * Initialize the EP0 structure.
     */
    ep = &pcd->ep0;

    usb_dc_init_ep(pcd, ep, 0, 0);// init ctrl ep
    pcd->ep0state = EP0_DISCONNECT;
    ep->dwc_ep.maxpacket = MAX_EP0_SIZE;
    ep->dwc_ep.type = DWC_OTG_EP_TYPE_CONTROL;

    if (num_in_eps != MAX_EPS_CHANNELS - 1 || num_out_eps != MAX_EPS_CHANNELS - 1)
    {
        USB_PRINT_ERROR2("usb_dc_eps_init, num_in_eps: %d, num_out_eps: %d", num_in_eps, num_out_eps);
        return;
    }
    for (i = 0; i < num_in_eps; i++)
    {
        ep = &pcd->in_ep[i];
        usb_dc_init_ep(pcd, ep, 1 /* IN */, i + 1);
    }

    for (i = 0; i < num_out_eps; i++)
    {

        ep = &pcd->out_ep[i];
        usb_dc_init_ep(pcd, ep, 0 /* OUT */, i + 1);
    }
}

/**
 * This function initialized the PCD portion of the driver.
 *
 */
int usb_dc_init(T_USB_DC *pcd)
{
    pcd->critical_region_handle = critical_region_create();
    usb_dc_core_init(pcd);
    /*
     * Initialized the Core for Device mode here if there is nod ADP support.
     * Otherwise it will be done later in dwc_otg_adp_start routine.
     */
    if (usb_dc_is_device_mode() /*&& !core_if->adp_enable */)
    {
        usb_dc_core_dev_init(pcd);
    }

    usb_dc_eps_init(pcd);

    return 0;
}

/**
 * This function is being called from gadget
 * to enable PCD endpoint.
 */
int usb_dc_ep_enable(T_USB_DC *pcd,
                     const uint8_t *ep_desc, T_USB_DC_EP *usb_ep)
{
    T_USB_DC_EP *ep = (T_USB_DC_EP *)usb_ep;
    const T_USB_ENDPOINT_DESC *desc;
//    fifosize_data_t dptxfsiz = {.d32 = 0 };
//    gdfifocfg_data_t gdfifocfg = {.d32 = 0 };
//    gdfifocfg_data_t gdfifocfgbase = {.d32 = 0 };
    uint32_t fail_line = 0;
    dwc_ep_t *dwc_ep = &ep->dwc_ep;
    int retval = 0;

    desc = (const T_USB_ENDPOINT_DESC *)ep_desc;

    if (!desc)
    {
        usb_dc_ep0_activate(&(pcd->ep0.dwc_ep));
        ep0_out_start(pcd);
        //ep = &pcd->ep0;
        //retval = 0;
        //USB_PRINT_ERROR0("usb_dc_ep_enable:"" Bind usb_ep to pcd ep0");
        goto end;
    }

    if (desc->wMaxPacketSize == 0)
    {
        fail_line = __LINE__;
        retval = -DWC_E_INVALID;
        goto end;
    }

    ep->desc = desc;

    /*
     * Activate the EP
     */
    ep->stopped = 0;
    dwc_ep->is_in = (UE_GET_DIR(desc ->bEndpointAddress) == USB_DIR_IN);
    dwc_ep->maxpacket = UGETW(desc->wMaxPacketSize);

    dwc_ep->type = desc->bmAttributes & USB_EP_TYPE_MASK;

    if (dwc_ep->is_in)
    {

        dwc_ep->tx_fifo_num = dwc_ep->num;

    }

    retval = usb_dc_xfer_init(&ep->dwc_ep);
    if (retval != 0)
    {
        fail_line = __LINE__;
        goto end;
    }

    if (dwc_ep->type == DWC_OTG_EP_TYPE_ISOC)
    {
        dwc_ep->bInterval = 1 << (ep->desc->bInterval - 1);
        dwc_ep->frame_num = 0xFFFFFFFF;

        ep->isr_handler = (dwc_ep->is_in) ? pcd->iso_iep_isr_handler : pcd->iso_oep_isr_handler;
    }

    usb_dc_ep_activate(&ep->dwc_ep);

end:
    USB_PRINT_TRACE6("usb_dc_ep_enable ep num %d, type %d, mps %d, desc 0x%x, fail line %d, ret %d",
                     dwc_ep->num, \
                     dwc_ep->type, dwc_ep->maxpacket, ep->desc, fail_line, retval);
    return retval;
}

/**
 * This function is being called from gadget
 * to disable PCD endpoint.
 */
int usb_dc_ep_disable(T_USB_DC *pcd, T_USB_DC_EP *ep_handle)
{
    T_USB_DC_EP *ep;
//    gdfifocfg_data_t gdfifocfgbase = {.d32 = 0 };
//    gdfifocfg_data_t gdfifocfg = {.d32 = 0 };
//    fifosize_data_t dptxfsiz = {.d32 = 0 };
    uint32_t fail_line = 0;
    uint8_t ep_num = 0;
    uint8_t is_in = 0;
    int retval = 0;

    ep = (T_USB_DC_EP *)ep_handle;

    if (!ep || !ep->desc)
    {
        fail_line = __LINE__;
        retval = -DWC_E_INVALID;
        goto end;
    }

    ep_num = ep->dwc_ep.num;
    is_in = ep->dwc_ep.is_in;
    /* clear ep_queue, and complete it*/
    usb_dc_request_nuke(ep);

    ep->desc = NULL;
    ep->stopped = 1;

    if (usb_dc_ep_deactivate(&ep->dwc_ep) == -DWC_E_IO)
    {
        fail_line = __LINE__;
        retval = -DWC_E_IO;
        goto end;
    }

    if (ep->dwc_ep.is_in)
    {
        if (core_capacity_dynamic_fifo_enable())
        {
            /* Flush the Tx FIFO */
            usb_dc_flush_tx_fifo(ep->dwc_ep.tx_fifo_num);
        }
    }
    usb_dc_xfer_deinit(&ep->dwc_ep);

end:

    USB_PRINT_WARN4("usb_dc_ep_disable, EP%d DIR=%d disabled, fail line %d, ret %d",
                    ep_num, is_in, fail_line, retval);

    return 0;

}

USB_USER_SPEC_SECTION
int usb_dc_ep_xfer(T_USB_DC *pcd, T_USB_DC_EP *ep_handle,  T_USB_DC_REQUEST *req_handle)
{
    T_HAL_USB_REQUEST_BLOCK *urb = &req_handle->urb;
    T_USB_DC_EP *ep = (T_USB_DC_EP *)ep_handle;
    dwc_ep_t *dwc_ep = NULL;
    T_CRITICAL_REGION_HANDLE lock = pcd->critical_region_handle;
    int opt = 0;
    T_USB_DC_XFER_PARAM *xfer_param = NULL;
    uint32_t total_len = 0;
    uint8_t *buf = NULL;
    uint32_t fail_line = 0;
    int ret = 0;

    if (!ep || ep->stopped || (!ep->desc && ep->dwc_ep.num != 0) || !urb)
    {
        ret = -DWC_E_INVALID;
        fail_line = __LINE__;
        goto end;
    }

    total_len = urb->length;
    buf = urb->buf;

    dwc_ep = &ep->dwc_ep;
    xfer_param = &dwc_ep->xfer_param.non_iso;

#ifdef _FIX_SUSPEND_BUG_MERGE_BB2_
    // should not send when suspend
    dsts_data_t dsts;
    dsts.d32 = DWC_READ_REG32(&REGS_DEV_GLOBAL->dsts);
    if (dsts.b.suspsts || ep->stopped)
    {
        ret = -DWC_E_SHUTDOWN;
        fail_line = __LINE__;
        goto end;
    }
#endif

    critical_region_enter(lock, &opt);
    if (ep->cur_req)
    {
        critical_region_exit(lock, &opt);
        ret = -DWC_E_IN_PROGRESS;
        fail_line = __LINE__;
        goto end;
    }
    ep->cur_req = req_handle;
    critical_region_exit(lock, &opt);

    xfer_param->total_len = total_len;
    xfer_param->remaining_len = total_len;
    xfer_param->buf = buf;
    xfer_param->actual_len = 0;
    xfer_param->sent_zlp = urb->zlp;

    /* Start the transfer */
    /* EP0 Transfer? */
    if (dwc_ep->num == 0)
    {
        usb_dc_xfer_ctrl_data_start(dwc_ep);
    }       // non-ep0 endpoints
    else
    {
        usb_dc_xfer_start(dwc_ep);
    }

end:
    if (ret)
    {
        USB_PRINT_INFO6("usb_dc_ep_xfer, req 0x%x, xfer_param 0x%x, total_len %d, buf 0x%x, fail line:%d, ret %d",
                        req_handle, xfer_param, total_len, buf, fail_line, ret);
    }
    //USB_PRINT_TRACE0("usb_dc_ep_queue:"" END");
    return ret;
}


void usb_dc_soft_connect(T_USB_DC *pcd)
{
    dctl_data_t dctl = { 0 };

    if (usb_dc_is_device_mode())
    {
        dctl.b.sftdiscon = 1;
        DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->dctl, dctl.d32, 0);

    }
    else
    {
        //USB_PRINT_INFO0("usb_dc_disconnect_us:"" NOT SUPPORTED IN HOST MODE");
    }
    return;
}

void usb_dc_soft_disconnect(T_USB_DC *pcd)
{
    dctl_data_t dctl = { 0 };

    if (usb_dc_is_device_mode())
    {
        dctl.b.sftdiscon = 1;

        DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->dctl, 0, dctl.d32);


    }
    else
    {
        //USB_PRINT_INFO0("usb_dc_disconnect_us:"" NOT SUPPORTED IN HOST MODE");
    }
    return;
}


int usb_dc_remote_wakeup(T_USB_DC *pcd)
{
    // BBLITE: this function share otg mode & normal mode
    // so, remove usb_dc_initiate_srp

    dsts_data_t dsts;
    gotgctl_data_t gotgctl;
    /*
     * This function starts the Protocol if no session is in progress. If
     * a session is already in progress, but the device is suspended,
     * remote wakeup signaling is started.
     */

    /* Check if valid session */
    gotgctl.d32 =
        DWC_READ_REG32(&REGS_CORE_GLOBAL->gotgctl);
    if (gotgctl.b.bsesvld)//B-Session Valid (BSesVld)
    {
        /* Check if suspend state */
        usb_dc_disable_global_interrupts();
        dsts.d32 =
            DWC_READ_REG32(&REGS_DEV_GLOBAL->dsts);
        if (dsts.b.suspsts)
        {
            dctl_data_t dctl = { 0 };

            pcgcctl_data_t power = {.d32 = 0 };
            {
                power.d32 = 0;
                power.b.stoppclk = 1;
                DWC_MODIFY_REG32(REG_PCGCCTL, power.d32, 0);
            }

            dctl.b.rmtwkupsig = 1;
            DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->dctl, 0, dctl.d32);

            DWC_MDELAY(2);
            DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->dctl, dctl.d32, 0);
            USB_PRINT_TRACE0("usb_dc_remote_wakeup generate wakeup signal");
        }
        usb_dc_enable_global_interrupts();
    }

    return 0;

}

/**
 * This function returns pointer to in ep struct with number ep_num
 */
USB_USER_SPEC_SECTION
T_USB_DC_EP *get_in_ep(T_USB_DC *pcd, uint32_t ep_num)
{

    if (ep_num > pcd->num_in_eps)
    {
        return NULL;
    }
    else if (ep_num == 0)
    {
        return &pcd->ep0;
    }
    else
    {
        return &pcd->in_ep[ep_num - 1];
    }
}

/**
 * This function returns pointer to out ep struct with number ep_num
 */
T_USB_DC_EP *get_out_ep(T_USB_DC *pcd, uint32_t ep_num)
{

    if (ep_num > pcd->num_out_eps)
    {
        return NULL;
    }
    else if (ep_num == 0)
    {
        return &pcd->ep0;
    }
    else
    {
        return  &pcd->out_ep[ep_num - 1];
    }
}

/**
 * This functions gets a pointer to an EP from the wIndex address
 * value of the control request.
 */
T_USB_DC_EP *get_ep_by_addr(T_USB_DC *pcd, uint16_t wIndex)
{
    T_USB_DC_EP *ep;
    uint32_t ep_num = UE_GET_ADDR(wIndex);

    if (ep_num == 0)
    {
        ep = &pcd->ep0;
    }
    else if (UE_GET_DIR(wIndex) == USB_DIR_IN)       /* in ep */
    {
        ep = &pcd->in_ep[ep_num - 1];
    }
    else
    {
        ep = &pcd->out_ep[ep_num - 1];
    }

    return ep;
}

/**
 * This function handles the SOF Interrupts. At this time the SOF
 * Interrupt is disabled.
 */
int32_t usb_dc_handle_sof_intr(T_USB_DC *pcd)
{
    gintsts_data_t gintsts;

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.sofintr = 1;
    DWC_WRITE_REG32(&REGS_CORE_GLOBAL->gintsts, gintsts.d32);
    //USB_PRINT_TRACE0("usb_dc_handle_sof_intr:"" SOF END");

    return 1;
}

///**
// * This interrupt indicates that ...
// */
//int32_t usb_dc_handle_early_suspend_intr(T_USB_DC *pcd)
//{
//    gintsts_data_t gintsts;
//    USB_PRINT_TRACE0("usb_dc_handle_early_suspend_intr:"" Early Suspend Detected");
//    /* Clear interrupt */
//    gintsts.d32 = 0;
//    gintsts.b.erlysuspend = 1;
//    DWC_WRITE_REG32(&REGS_CORE_GLOBAL->gintsts, gintsts.d32);
//    //USB_PRINT_TRACE0("usb_dc_handle_early_suspend_intr:"" END");
//    return 1;
//}

void ep0_out_start(T_USB_DC *pcd)
{
    depctl_data_t doepctl = {.d32 = 0 };
    dwc_otg_dev_out_ep_regs_t *out_regs = REGS_DEV_OUT_EPS(0);
    T_USB_DC_XFER_PARAM *xfer_param = &pcd->ep0.dwc_ep.xfer_param.non_iso;

    doepctl.d32 = DWC_READ_REG32(&out_regs->doepctl);
    if (doepctl.b.epena)
    {
        doepint_data_t doepint = {.d32 = usb_dc_read_dev_out_ep_intr(&pcd->ep0.dwc_ep)};
        if (core_capacity_dma_mode_get() != DMA_MODE_SCATTER_GATHER && doepint.b.stsphsercvd)
        {
            pcd->premature_status = 1;
        }
        USB_PRINT_INFO1("ep0_out_start:"" return for ep0 already Enable:0x%x", doepctl.d32);
        return;
    }

    pcd->premature_status = 0;
    xfer_param->buf = (uint8_t *)pcd->setup_pkt;
    usb_dc_xfer_ctrl_setup_start(&pcd->ep0.dwc_ep);
}

/**
 * This interrupt occurs when a USB Reset is detected. When the USB
 * Reset Interrupt occurs the device state is set to DEFAULT and the
 * EP0 state is set to IDLE.
 *  -#  Set the NAK bit for all OUT endpoints (DOEPCTLn.SNAK = 1)
 *  -#  Unmask the following interrupt bits
 *      - DAINTMSK.INEP0 = 1 (Control 0 IN endpoint)
 *  - DAINTMSK.OUTEP0 = 1 (Control 0 OUT endpoint)
 *  - DOEPMSK.SETUP = 1
 *  - DOEPMSK.XferCompl = 1
 *  - DIEPMSK.XferCompl = 1
 *  - DIEPMSK.TimeOut = 1
 *  -# Program the following fields in the endpoint specific registers
 *  for Control OUT EP 0, in order to receive a setup packet
 *  - DOEPTSIZ0.Packet Count = 3 (To receive up to 3 back to back
 *    setup packets)
 *  - DOEPTSIZE0.Transfer Size = 24 Bytes (To receive up to 3 back
 *    to back setup packets)
 *      - In DMA mode, DOEPDMA0 Register with a memory address to
 *        store any setup packets received
 * At this point, all the required initialization, except for enabling
 * the control 0 OUT endpoint is done, for receiving SETUP packets.
 */
int32_t usb_dc_handle_reset_intr(T_USB_DC *pcd)
{
    depctl_data_t doepctl = {.d32 = 0 };
    doepmsk_data_t doepmsk = {.d32 = 0 };
    diepmsk_data_t diepmsk = {.d32 = 0 };
    dcfg_data_t dcfg = {.d32 = 0 };
    grstctl_t resetctl = {.d32 = 0 };
    dctl_data_t dctl = {.d32 = 0 };
    int i = 0;
    gintsts_data_t gintsts;
    pcgcctl_data_t power = {.d32 = 0 };


    power.d32 = DWC_READ_REG32(REG_PCGCCTL);
    if (power.b.stoppclk)
    {
        power.d32 = 0;
        power.b.stoppclk = 1;
        DWC_MODIFY_REG32(REG_PCGCCTL, power.d32, 0);

        power.b.pwrclmp = 1;
        DWC_MODIFY_REG32(REG_PCGCCTL, power.d32, 0);

        power.b.rstpdwnmodule = 1;
        DWC_MODIFY_REG32(REG_PCGCCTL, power.d32, 0);
    }

    USB_PRINT_WARN0("usb_dc_handle_reset_intr:"" USB RESET");

#ifdef DWC_EN_ISOC
    for (i = 1; i < MAX_EPS_CHANNELS; ++i)
    {
        T_USB_DC_EP *ep;
        dwc_ep_t *dwc_ep;
        ep = get_in_ep(pcd, i);
        if (ep != 0)
        {
            dwc_ep = &ep->dwc_ep;
            dwc_ep->next_frame = 0xffffffff;
        }
    }
#endif /* DWC_EN_ISOC */

    /* Clear the Remote Wakeup Signalling */
    dctl.b.rmtwkupsig = 1;
    DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->dctl, dctl.d32, 0);

    /* Set NAK for all OUT EPs */
    doepctl.b.snak = 1;
    for (i = 0; i <= pcd->num_out_eps; i++)
    {
        DWC_WRITE_REG32(&REGS_DEV_OUT_EPS(i)->doepctl, doepctl.d32);
    }

    /* Flush the NP Tx FIFO */
    usb_dc_flush_tx_fifo(0x10);
    /* Flush the Learning Queue */
    resetctl.b.intknqflsh = 1;
    DWC_WRITE_REG32(&REGS_CORE_GLOBAL->grstctl, resetctl.d32);

    doepmsk.b.setup = 1;
    doepmsk.b.xfercompl = 1;
    doepmsk.b.ahberr = 1;

    if (core_capacity_dma_mode_get() != DMA_MODE_NA)
    {
        doepmsk.b.stsphsercvd = 1;
    }
    // if (core_capacity_dma_mode_get() == DMA_MODE_SCATTER_GATHER)
    // {
    //     doepmsk.b.bna = 1;
    // }

    diepmsk.b.xfercompl = 1;
    diepmsk.b.ahberr = 1;

    if (core_capacity_dma_mode_get() == DMA_MODE_SCATTER_GATHER)
    {
        diepmsk.b.bna = 1;
    }

    if (core_capacity_mpi_enable())
    {
        DWC_WRITE_REG32(&REGS_DEV_GLOBAL->doepeachintmsk[0],
                        doepmsk.d32);
        DWC_WRITE_REG32(&REGS_DEV_GLOBAL->diepeachintmsk[0],
                        diepmsk.d32);
    }
    else
    {
        DWC_WRITE_REG32(&REGS_DEV_GLOBAL->doepmsk, doepmsk.d32);

        DWC_WRITE_REG32(&REGS_DEV_GLOBAL->diepmsk, diepmsk.d32);
    }
    usb_dc_ep0_interrupt_enable(&pcd->ep0.dwc_ep);

    /* Reset Device Address */
    dcfg.d32 = DWC_READ_REG32(&REGS_DEV_GLOBAL->dcfg);
    dcfg.b.devaddr = 0;
    DWC_WRITE_REG32(&REGS_DEV_GLOBAL->dcfg, dcfg.d32);

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.usbreset = 1;
    DWC_WRITE_REG32(&REGS_CORE_GLOBAL->gintsts, gintsts.d32);


    g_otg_is_reset_flow_done = 1;
    //USB_PRINT_INFO0("usb_dc_handle_reset_intr:"" USB RESET END");

    return 1;
}


static int usb_dc_get_device_speed(void)
{
    dsts_data_t dsts;
    int speed = 0;
    dsts.d32 = DWC_READ_REG32(&REGS_DEV_GLOBAL->dsts);

    switch (dsts.b.enumspd)
    {
    case DWC_DSTS_ENUMSPD_HS_PHY_30MHZ_OR_60MHZ:
        speed = HAL_USB_SPEED_HIGH;
        break;
    case DWC_DSTS_ENUMSPD_FS_PHY_30MHZ_OR_60MHZ:
    case DWC_DSTS_ENUMSPD_FS_PHY_48MHZ:
        speed = HAL_USB_SPEED_FULL;
        break;

    case DWC_DSTS_ENUMSPD_LS_PHY_6MHZ:
        speed = HAL_USB_SPEED_UNSUPPORTED;
        break;
    }

    return speed;
}

/**
 * Read the device status register and set the device speed in the
 * data structure.
 * Set up EP0 to receive SETUP packets by calling dwc_ep0_activate.
 */
int32_t usb_dc_handle_enum_done_intr(T_USB_DC *pcd)
{
    T_USB_DC_EP *ep0 = &pcd->ep0;
    gintsts_data_t gintsts;
    gusbcfg_data_t gusbcfg;
    dwc_otg_core_global_regs_t *global_regs =
        REGS_CORE_GLOBAL;
    uint8_t utmi16b, utmi8b;
    int speed;
    dcfg_data_t dcfg;
    //USB_PRINT_INFO0("usb_dc_handle_enum_done_intr:"" ++");


    /* WA for the case when SW gets SPEED ENUM without first USB RESET case
    * due to USB RESET issued by the host earlier. Anyways USB Reset routine
    * needs to be called to at least program EP 0 OUT - vahrama
    */
    dcfg.d32 = DWC_READ_REG32(&REGS_DEV_GLOBAL->dcfg);
    USB_PRINT_INFO1("usb_dc_handle_enum_done_intr:"" dcfg = %x", dcfg.d32);

    //USB_PRINT_INFO3("usb_dc_handle_enum_done_intr:"" dcfg = %x,%x,%x",
    //                pcd->core_if->otg_ver, dcfg.b.devaddr, g_otg_is_reset_flow_done);

    if (g_otg_is_reset_flow_done == 0)
    {
        USB_PRINT_WARN0("usb_dc_handle_enum_done_intr:"" reset flow in enum intr");
        usb_dc_handle_reset_intr(pcd);
    }


    utmi16b = 5;    //vahrama old value was 6;
    utmi8b = 9;

    pcd->ep0state = EP0_IDLE;

    ep0->stopped = 0;
    speed = usb_dc_get_device_speed();
    pcd->enum_speed = speed;

    T_HAL_USB_IRQ irq = HAL_USB_SYS_IRQ_ENUM_DONE;
    T_HAL_USB_ISR_PARAM isr_param = {.enum_done.speed = (T_HAL_USB_SPEED)speed};
    USB_DC_ISR_HANDLER_HOOKS((T_HAL_USB_ISR_HOOKS *)pcd->priv, irq, &isr_param);

    /* Set USB turnaround time based on device speed and PHY interface. */
    gusbcfg.d32 = DWC_READ_REG32(&global_regs->gusbcfg);
    if (speed == HAL_USB_SPEED_HIGH)
    {
        hwcfg2_data_t hwcfg2 = {.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->ghwcfg2)};
        hwcfg4_data_t hwcfg4 = {.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->ghwcfg4)};
        uint8_t hs_phy_type = hwcfg2.b.hs_phy_type;
        uint8_t utmi_phy_data_width = hwcfg4.b.utmi_phy_data_width;
        //USB_PRINT_INFO1("usb_dc_handle_enum_done_intr(): phy_type = %d",GET_CORE_IF(pcd)->hwcfg2.b.hs_phy_type);
        if (hs_phy_type == DWC_HWCFG2_HS_PHY_TYPE_ULPI)
        {
            /* ULPI interface */
            gusbcfg.b.usbtrdtim = 9;
        }
        if (hs_phy_type == DWC_HWCFG2_HS_PHY_TYPE_UTMI)
        {
            /* UTMI+ interface */
            if (utmi_phy_data_width == 0)
            {
                gusbcfg.b.usbtrdtim = utmi8b;
            }
            else if (utmi_phy_data_width == 1)
            {
                gusbcfg.b.usbtrdtim = utmi16b;
            }
            else if (core_capacity_phy_utmi_width_get() == 8)
            {
                gusbcfg.b.usbtrdtim = utmi8b;
            }
            else
            {
                gusbcfg.b.usbtrdtim = utmi16b;
            }
        }
        if (hs_phy_type == DWC_HWCFG2_HS_PHY_TYPE_UTMI_ULPI)
        {
            /* UTMI+  OR  ULPI interface */
            if (gusbcfg.b.ulpi_utmi_sel == 1)
            {
                /* ULPI interface */
                gusbcfg.b.usbtrdtim = 9;
            }
            else
            {
                /* UTMI+ interface */
                if (core_capacity_phy_utmi_width_get() == 16)
                {
                    gusbcfg.b.usbtrdtim = utmi16b;
                }
                else
                {
                    gusbcfg.b.usbtrdtim = utmi8b;
                }
            }
        }
    }
    else
    {
        /* Full or low speed */
        gusbcfg.b.usbtrdtim = 9;
    }
    DWC_WRITE_REG32(&global_regs->gusbcfg, gusbcfg.d32);

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.enumdone = 1;
    DWC_WRITE_REG32(&REGS_CORE_GLOBAL->gintsts, gintsts.d32);
    if (speed == HAL_USB_SPEED_FULL)
    {
        USB_PRINT_INFO0("usb_dc_handle_enum_done_intr:"" FULL SPEED");
    }
    else
    {
        USB_PRINT_INFO0("usb_dc_handle_enum_done_intr:"" HIGH SPEED");
    }

    return 1;
}

/**
 * This interrupt indicates that the ISO OUT Packet was dropped due to
 * Rx FIFO full or Rx Status Queue Full.  If this interrupt occurs
 * read all the data from the Rx FIFO.
 */
//int32_t usb_dc_handle_isoc_out_packet_dropped_intr(T_USB_DC *pcd)
//{
//    gintmsk_data_t intr_mask = {.d32 = 0 };
//    gintsts_data_t gintsts;

//    intr_mask.b.isooutdrop = 1;
//    DWC_MODIFY_REG32(&REGS_CORE_GLOBAL->gintmsk,
//                     intr_mask.d32, 0);

//    /* Clear interrupt */
//    gintsts.d32 = 0;
//    gintsts.b.isooutdrop = 1;
//    DWC_WRITE_REG32(&REGS_CORE_GLOBAL->gintsts,
//                    gintsts.d32);

//    USB_PRINT_WARN0("usb_dc_handle_isoc_out_packet_dropped_intr:"" END");
//    return 1;
//}

/**
 * This function starts the Zero-Length Packet for the IN status phase
 * of a 2 stage control transfer.
 */
void do_setup_in_status_phase(T_USB_DC *pcd)
{

    T_USB_DC_EP *ep0 = &pcd->ep0;
    T_USB_DC_XFER_PARAM *xfer_param = &ep0->dwc_ep.xfer_param.non_iso;
    T_CRITICAL_REGION_HANDLE lock = pcd->critical_region_handle;
    int opt = 0;

    if (pcd->ep0state == EP0_STALL)
    {
        USB_PRINT_WARN0("do_setup_in_status_phase:"" EP0 STALL");
        return;
    }

    pcd->ep0state = EP0_IN_STATUS_PHASE;

    ep0->dwc_ep.is_in = 1;
    xfer_param->total_len = 0;
    xfer_param->remaining_len = 0;
    xfer_param->buf = (uint8_t *)pcd->setup_pkt;
    xfer_param->actual_len = 0;
    xfer_param->sent_zlp = 0;
    critical_region_enter(lock, &opt);
    usb_dc_xfer_ctrl_data_start(&ep0->dwc_ep);
    /* Prepare for more SETUP Packets */
    ep0_out_start(pcd);
    pcd->ep0state = EP0_IDLE;
    critical_region_exit(lock, &opt);;
    /* Prepare for more SETUP Packets */
    //ep0_out_start(GET_CORE_IF(pcd), pcd);
}

/**
 * This function starts the Zero-Length Packet for the OUT status phase
 * of a 2 stage control transfer.
 */
void do_setup_out_status_phase(T_USB_DC *pcd)
{
    T_USB_DC_EP *ep0 = &pcd->ep0;
    T_USB_DC_XFER_PARAM *xfer_param = &ep0->dwc_ep.xfer_param.non_iso;
    if (pcd->ep0state == EP0_STALL)
    {
        USB_PRINT_WARN0("do_setup_out_status_phase:"" EP0 STALLED");
        return;
    }
    pcd->ep0state = EP0_OUT_STATUS_PHASE;

    ep0->dwc_ep.is_in = 0;
    xfer_param->total_len = 0;
    xfer_param->remaining_len = 0;
    xfer_param->buf = (uint8_t *)pcd->setup_pkt;
    xfer_param->actual_len = 0;
    xfer_param->sent_zlp = 0;
    usb_dc_xfer_ctrl_data_start(&ep0->dwc_ep);
}


/**
 * This function is called when the SET_FEATURE TEST_MODE Setup packet
 * is sent from the host.  The Device Control register is written with
 * the Test Mode bits set to the specified Test Mode.  This is done as
 * a tasklet so that the "Status" phase of the control transfer
 * completes before transmitting the TEST packets.
 *
 * @todo This has not been tested since the tasklet struct was put
 * into the PCD struct!
 *
 */
// test mode commnad is for usb2
void usb_dc_do_test_mode(void *data)
{
    dctl_data_t dctl;
    T_USB_DC *pcd = (T_USB_DC *) data;
    int test_mode = pcd->test_mode;

    dctl.d32 = DWC_READ_REG32(&REGS_DEV_GLOBAL->dctl);
    dctl.b.tstctl = test_mode;

    USB_PRINT_INFO1("do_test_mode:"" test mode = %d", test_mode);
    DWC_WRITE_REG32(&REGS_DEV_GLOBAL->dctl, dctl.d32);
}

void pcd_setup(T_USB_DC *pcd)
{
    T_USB_DEVICE_REQUEST ctrl = pcd->setup_pkt->req;
    T_USB_DC_EP *ep0 = &pcd->ep0;

    USB_PRINT_TRACE5("pcd_setup:"" SETUP %02x.%02x v%04x i%04x l%04x",
                     ctrl.bmRequestType, ctrl.bRequest,
                     UGETW(ctrl.wValue), UGETW(ctrl.wIndex),
                     UGETW(ctrl.wLength));
    /* Clean up the request queue */
    usb_dc_request_nuke(ep0);
    ep0->stopped = 0;

    if (ctrl.bmRequestType & USB_DIR_IN)
    {
        ep0->dwc_ep.is_in = 1;
        pcd->ep0state = EP0_IN_DATA_PHASE;
        //USB_PRINT_TRACE0("pcd_setup:"" change pcd->ep0state to EP0_IN_DATA_PHASE");
    }
    else
    {
        ep0->dwc_ep.is_in = 0;
        pcd->ep0state = EP0_OUT_DATA_PHASE;
        //USB_PRINT_TRACE0("pcd_setup:"" change pcd->ep0state to EP0_OUT_DATA_PHASE");

    }

    if (UGETW(ctrl.wLength) == 0)
    {
        ep0->dwc_ep.is_in = 1;
        pcd->ep0state = EP0_IN_STATUS_PHASE;
        //USB_PRINT_TRACE0("pcd_setup:"" change pcd->ep0state to EP0_IN_STATUS_PHASE");
    }
    else
    {

    }

    T_HAL_USB_IRQ irq = HAL_USB_OEP0_IRQ_SETUP;
    T_HAL_USB_ISR_PARAM isr_param = {.setup.setup_pkt = (uint8_t *) &ctrl};
    USB_DC_ISR_HANDLER_HOOKS((T_HAL_USB_ISR_HOOKS *)ep0->priv, irq, &isr_param);
}

/**
 * This function completes the ep0 control transfer.
 */
int32_t ep0_complete_request(T_USB_DC_EP *ep)
{
    T_USB_DC_REQUEST *req = ep->cur_req;
    T_USB_DC *pcd = ep->pcd;
    T_USB_DC_XFER_PARAM *xfer_param = &ep->dwc_ep.xfer_param.non_iso;

    if (req == NULL)
    {
        USB_PRINT_ERROR0("ep0_complete_request:"" no pending req in ep queue, exit");
        return 0;
    }

    req->urb.actual = xfer_param->actual_len;
    if (req->urb.zlp)
    {
        req->urb.zlp = 0;
    }

    if (ep->dwc_ep.is_in)
    {
        do_setup_out_status_phase(pcd);
    }
    else
    {
        do_setup_in_status_phase(pcd);
    }

    usb_dc_request_done(ep, req, 0);

    return 1;

}

/**
 * This function completes the request for the EP. If there are
 * additional requests for the EP in the queue they will be started.
 */
USB_USER_SPEC_SECTION
void complete_ep(T_USB_DC_EP *ep)
{
    T_USB_DC_REQUEST *req = ep->cur_req;
    dwc_ep_t *dwc_ep = &ep->dwc_ep;
    int is_last = 0;
    T_USB_DC_XFER_PARAM *xfer_param = &ep->dwc_ep.xfer_param.non_iso;

    if (req == NULL)
    {
        USB_PRINT_ERROR0("complete_ep, cur_req is NULL");
        return;
    }

    is_last = usb_dc_xfer_complete(dwc_ep);

    /* Complete the request */
    if (is_last)
    {
        req->urb.actual = xfer_param->actual_len;
        usb_dc_request_done(ep, req, 0);
    }
    //USB_PRINT_TRACE0("complete_ep:"" complete_ep(): END");
}


static int32_t handle_ep0_in_complete_intr(T_USB_DC_EP *ep0)
{
    T_USB_DC *pcd = ep0->pcd;
    USB_PRINT_INFO1("handle_ep0_in_complete_intr:%d", pcd->ep0state);
    if (pcd->ep0state == EP0_IN_DATA_PHASE)
    {
        do_setup_data_phase(pcd);
    }
    else if (pcd->ep0state == EP0_IN_STATUS_PHASE)
    {
//      ep0_complete_request(ep0);

        pcd->ep0state = EP0_IDLE;
        ep0->stopped = 1;
        ep0->dwc_ep.is_in = 0;  /* OUT for next SETUP */
        ep0_out_start(pcd);
    }

    return 0;
}

USB_USER_SPEC_SECTION
static inline uint32_t usb_dc_read_dev_all_in_ep_intr(void)
{
    uint32_t v = 0;

    if (!core_capacity_mpi_enable())
    {
        v = DWC_READ_REG32(&REGS_DEV_GLOBAL->daint)
            & DWC_READ_REG32(&REGS_DEV_GLOBAL->daintmsk);
    }
    else
    {
        v = DWC_READ_REG32(&REGS_DEV_GLOBAL->deachint) & DWC_READ_REG32(&REGS_DEV_GLOBAL->deachintmsk);
    }

    return (v & 0xffff);
}

USB_USER_SPEC_SECTION
int32_t usb_dc_handle_in_epn_intr(T_USB_DC_EP *ep, uint8_t epnum)
{
#define CLEAR_IN_EP_INTR(__epnum,__intr) \
    do { \
        diepint_data_t diepint = {.d32=0}; \
        diepint.b.__intr = 1; \
        DWC_WRITE_REG32(&REGS_DEV_IN_EPS(__epnum)->diepint, \
                        diepint.d32); \
    } while (0)

    diepint_data_t diepint = {.d32 = 0 };
    dwc_ep_t *dwc_ep = &ep->dwc_ep;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_IN_INT);

    diepint.d32 = usb_dc_read_dev_in_ep_intr(dwc_ep);

    if (dbg)
    {

        USB_PRINT_TRACE2("usb_dc_handle_in_epn_intr:"" EP %d Interrupt Register - 0x%x",
                         epnum,
                         diepint.d32);
    }
    /* Transfer complete */
    if (diepint.b.xfercompl)
    {

        uint32_t fifoemptymsk = 0x1 << dwc_ep->num;
        DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->InEpTxfEmpMsk,
                         fifoemptymsk, 0);
        /* Clear the bit in DIEPINTn for this interrupt */
        CLEAR_IN_EP_INTR(epnum, xfercompl);

        /* Complete the transfer */
        if (epnum == 0)
        {
            handle_ep0_in_complete_intr(ep);
        }
        else
        {
            complete_ep(ep);
            if (diepint.b.nak)
            {
                CLEAR_IN_EP_INTR(epnum, nak);
            }
        }
        diepint.b.xfercompl = 0;
    }

    /** IN EP BNA Intr */
    if (diepint.b.bna)
    {
        CLEAR_IN_EP_INTR(epnum, bna);
        if (core_capacity_dma_mode_get() == DMA_MODE_SCATTER_GATHER)
        {
            dwc_ep->xfer_exception = USB_DC_XFER_EXCEPTION_BNA;

            if (dwc_ep->type != DWC_OTG_EP_TYPE_ISOC)
            {
                usb_dc_xfer_exception_handle(dwc_ep);

            }
            else
            {
#if !MPI_SUPPORT /*if mpi not support, iso interrupt only process complete interrupt*/
                if (p_usb_dc_iso_in_xfer_fail_handler)
                {
                    p_usb_dc_iso_in_xfer_fail_handler(ep->pcd, ep);
                }
#endif
            }
            dwc_ep->xfer_exception = USB_DC_XFER_EXCEPTION_NONE;
        }
        diepint.b.bna = 0;
    }

    if (diepint.d32)
    {
        USB_PRINT_WARN2("usb_dc_handle_in_epn_intr, EP%d unexcepted interrupt 0x%x",
                        epnum, diepint.d32);
        DWC_WRITE_REG32(&REGS_DEV_IN_EPS(epnum)->diepint, \
                        diepint.d32);
    }

    return 0;
#undef CLEAR_IN_EP_INTR
}


/**
 * This interrupt indicates that an IN EP has a pending Interrupt.
 * The sequence for handling the IN EP interrupt is shown below:
 * -#   Read the Device All Endpoint Interrupt register
 * -#   Repeat the following for each IN EP interrupt bit set (from
 *      LSB to MSB).
 * -#   Read the Device Endpoint Interrupt (DIEPINTn) register
 * -#   If "Transfer Complete" call the request complete function
 * -#   If "Endpoint Disabled" complete the EP disable procedure.
 * -#   If "AHB Error Interrupt" log error
 * -#   If "Time-out Handshake" log error
 * -#   If "IN Token Received when TxFIFO Empty" write packet to Tx
 *      FIFO.
 * -#   If "IN Token EP Mismatch" (disable, this is handled by EP
 *      Mismatch Interrupt)
 */
USB_USER_SPEC_SECTION
int32_t usb_dc_handle_in_ep_intr(T_USB_DC *pcd)
{
    uint32_t ep_intr;
    uint16_t epnum = 0;

    //USB_PRINT_INFO0("usb_dc_handle_in_ep_intr:"" ++");
    /* Read in the device interrupt bits */
    ep_intr = (uint16_t)usb_dc_read_dev_all_in_ep_intr();

    /* Service the Device IN interrupts for each endpoint */
    for (epnum = 0; epnum <= pcd->num_in_eps; epnum++)
    {
        if (ep_intr & (0x1 << epnum))
        {
            T_USB_DC_EP *ep = get_in_ep(pcd, epnum);
            if (epnum == 0)
            {
                usb_dc_handle_in_epn_intr(ep, 0);
            }
            else
            {
                if (ep->isr_handler)
                {
                    ep->isr_handler(ep, epnum);
                }
            }
        }
    }
    //USB_PRINT_INFO0("usb_dc_handle_in_ep_intr:"" END");
    return 1;

}

//refer to Table 10-7 OF programming guide
//priority OUT_EP0_INTR_XFERCOMPL > OUT_EP0_INTR_SI > OUT_EP0_INTR_SPD
#define OUT_EP0_INTR_XFERCOMPL      (1 << 0)
#define OUT_EP0_INTR_SPD            (1 << 3)
#define OUT_EP0_INTR_SI             (1 << 5)
#define OUT_EP0_INTR_ALL            (OUT_EP0_INTR_XFERCOMPL | OUT_EP0_INTR_SPD | OUT_EP0_INTR_SI)
#define OUT_EP0_INTRS_CASE_A        (OUT_EP0_INTR_XFERCOMPL)
#define OUT_EP0_INTRS_CASE_B        (OUT_EP0_INTR_SPD)
#define OUT_EP0_INTRS_CASE_C        (OUT_EP0_INTR_XFERCOMPL|OUT_EP0_INTR_SPD)
#define OUT_EP0_INTRS_CASE_D        (OUT_EP0_INTR_SI)
#define OUT_EP0_INTRS_CASE_E        (OUT_EP0_INTR_XFERCOMPL|OUT_EP0_INTR_SI)

static int32_t do_setup_data_phase(T_USB_DC *pcd)
{
    T_USB_DC_EP *ep0 = &pcd->ep0;

    if (pcd->ep0state == EP0_OUT_DATA_PHASE || pcd->ep0state == EP0_IN_DATA_PHASE)
    {
        if (usb_dc_xfer_ctrl_data_complete(&ep0->dwc_ep))
        {
            if (pcd->ep0state == EP0_OUT_DATA_PHASE)
            {
                pcd->backup_buf = (uint8_t *)(USB_UTILS_ALIGN_ROUNDUP((uint32_t)ep0->dwc_ep.xfer_param.non_iso.buf,
                                                                      4));
            }
            ep0_complete_request(ep0);
        }

    }

    return 0;
}

static int32_t do_setup_phase(T_USB_DC *pcd, doepint_data_t doepint)
{
    T_USB_DC_EP *ep0 = &pcd->ep0;
    T_USB_DC_REQUEST *req = ep0->cur_req;
    T_USB_DC_XFER_PARAM *xfer_param = (T_USB_DC_XFER_PARAM *)&ep0->dwc_ep.xfer_param.non_iso;
    if (pcd->ep0state != EP0_IDLE)
    {
        if (req)
        {
            if (xfer_param->actual_len != xfer_param->total_len &&
                pcd->ep0state == EP0_OUT_DATA_PHASE)
            {
                if (ep0->cur_req)
                {
                    memcpy((uint8_t *)&pcd->setup_pkt->req,
                           (uint8_t *)ep0->cur_req->urb.buf + xfer_param->actual_len, 8);
                }
            }
            req->urb.actual = xfer_param->actual_len;
            usb_dc_request_done(ep0, req, -ECONNRESET);
            memset(xfer_param, 0, sizeof(T_USB_DC_XFER_PARAM));
        }
        pcd->ep0state = EP0_IDLE;
    }
    else
    {
        if ((core_capacity_dma_mode_get() != DMA_MODE_SCATTER_GATHER) && pcd->premature_status &&
            pcd->backup_buf)
        {
            memcpy((uint8_t *)&pcd->setup_pkt->req,
                   (uint8_t *)pcd->backup_buf, 8);
            pcd->premature_status = 0;
            pcd->backup_buf = NULL;
        }
    }

    pcd_setup(pcd);


    return 0;
}

static int32_t handle_ep0_out_intrs(T_USB_DC_EP *ep0)
{
    T_USB_DC *pcd = ep0->pcd;
    doepint_data_t doepint = {.d32 = 0};
    dwc_otg_dev_in_ep_regs_t *in_regs = REGS_DEV_IN_EPS(0);
//    dwc_otg_dev_out_ep_regs_t *out_regs = REGS_DEV_OUT_EPS(0);
    depctl_data_t depctl = {.d32 = 0};
    doepint.d32 = usb_dc_read_dev_out_ep_intr(&ep0->dwc_ep) & OUT_EP0_INTR_ALL;
    dev_dma_desc_sts_t status = {.d32 = 0};
    static bool setup_received = false;
    T_USB_DC_XFER_PARAM *xfer_param = (T_USB_DC_XFER_PARAM *)&ep0->dwc_ep.xfer_param.non_iso;
    bool dma_desc_enable = (core_capacity_dma_mode_get() == DMA_MODE_SCATTER_GATHER);
    /* In case of DDMA look at SR bit to go to the Data Stage */
    USB_PRINT_INFO2("handle_ep0_out_intrs:0x%x, %d", doepint.d32, pcd->ep0state);
    DWC_WRITE_REG32(&REGS_DEV_OUT_EPS(0)->doepint, doepint.d32);
    if (dma_desc_enable)
    {
        status.d32 = pcd->setup_desc_addr[pcd->setup_desc_index]->status.d32;
        if ((pcd->ep0state == EP0_OUT_STATUS_PHASE) ||
            (xfer_param->actual_len != xfer_param->total_len
             && pcd->ep0state == EP0_OUT_DATA_PHASE))
        {
            status.d32 = pcd->out_desc_addr->status.d32;
        }
    }

    switch (doepint.d32 & OUT_EP0_INTR_ALL)
    {
    case OUT_EP0_INTRS_CASE_A:
    case OUT_EP0_INTRS_CASE_E:
        {
            if ((dma_desc_enable && !status.b.sr) || (!dma_desc_enable &&
                                                      !doepint.b.stuppktrcvd))/*out data/status phase*/
            {
                if (pcd->ep0state == EP0_OUT_DATA_PHASE)
                {
                    if (!dma_desc_enable && doepint.b.stsphsercvd)
                    {
                        /*When the Host switches to the Status stage prematurely, the OUT endpoint
                        remains enabled and when the next Setup token is received for this endpoint,
                        populated to the current buffer in the buffer list created for the Data stage. Th
                        endpoint is then disabled and the application must decode the new Setup da
                        and determine the type of Control Transfer being initiated by the USB Host*/
                        pcd->premature_status = 1;

                    }
                    do_setup_data_phase(pcd);
                }
                else if (pcd->ep0state == EP0_IN_DATA_PHASE) /*out status pahse*/
                {
                    diepint_data_t diepint0 = {.d32 = 0};
                    diepint0.d32 = DWC_READ_REG32(&REGS_DEV_IN_EPS(0)->diepint);

                    /* Clear IN xfercompl if set */
                    if (diepint0.b.xfercompl)
                    {
                        diepint0.d32 = 0;
                        diepint0.b.xfercompl = 1;
                        handle_ep0_in_complete_intr(ep0);
                        DWC_WRITE_REG32(&REGS_DEV_IN_EPS(0)->diepint, diepint0.d32);
                    }
                }
                else if (pcd->ep0state == EP0_OUT_STATUS_PHASE) /*out status phase done*/
                {
                    pcd->ep0state = EP0_IDLE;
                    ep0_out_start(pcd);
                }
            }
            else
            {
                setup_received = true;
            }
        }
        break;

    case OUT_EP0_INTRS_CASE_B:
    case OUT_EP0_INTRS_CASE_C:
        {
            if (dma_desc_enable)
            {
                if (doepint.b.xfercompl && status.b.sr)
                {
                    setup_received = true;
                }
            }
            else
            {
                setup_received = true;
            }

            if (setup_received)
            {
                do_setup_phase(pcd, doepint);
                setup_received = false;
            }
        }
        break;

    case OUT_EP0_INTRS_CASE_D:
        {
            depctl.d32 = DWC_READ_REG32(&in_regs->diepctl);
            depctl.b.cnak = 1;
            DWC_WRITE_REG32(&in_regs->diepctl, depctl.d32);
        }
        break;

    default:
        return  -EOPNOTSUPP;
    }

    return 0;
}


static inline uint32_t usb_dc_read_dev_all_out_ep_intr(void)
{
    uint32_t v;
    v = 0;
    if (!core_capacity_mpi_enable())
    {
        v = DWC_READ_REG32(&REGS_DEV_GLOBAL->daint) &
            DWC_READ_REG32(&REGS_DEV_GLOBAL->daintmsk);
    }
    else
    {
        v = DWC_READ_REG32(&REGS_DEV_GLOBAL->deachint) &
            DWC_READ_REG32(&REGS_DEV_GLOBAL->deachintmsk);
    }

    return ((v & 0xffff0000) >> 16);
}

int32_t usb_dc_handle_out_epn_intr(T_USB_DC_EP *ep, uint8_t epnum)
{
#define CLEAR_OUT_EP_INTR(__epnum,__intr) \
    do { \
        doepint_data_t doepint = {.d32=0}; \
        doepint.b.__intr = 1; \
        DWC_WRITE_REG32(&REGS_DEV_OUT_EPS(__epnum)->doepint, \
                        doepint.d32); \
    } while (0)

    doepint_data_t doepint = {.d32 = 0 };
    dwc_ep_t *dwc_ep = &ep->dwc_ep;
    bool dma_desc_enable = (core_capacity_dma_mode_get() == DMA_MODE_SCATTER_GATHER);
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_OUT_INT);

    doepint.d32 = usb_dc_read_dev_out_ep_intr(dwc_ep);

    if (dbg)
    {
        USB_PRINT_INFO1("usb_dc_handle_out_ep_intr:"" doepint = 0x%08x",
                        doepint.d32);
    }

    if (epnum == 0 && (doepint.d32 & OUT_EP0_INTR_ALL))
    {
        handle_ep0_out_intrs(ep);
        doepint.d32 &= (~OUT_EP0_INTR_ALL);
    }
    /* Transfer complete */
    if (doepint.b.xfercompl)
    {
        CLEAR_OUT_EP_INTR(epnum, xfercompl);
        //USB_PRINT_TRACE1("usb_dc_handle_out_ep_intr:"
        //                 " detect transfer complete at EP%d,"
        //                 "data was move to ext mem from FIFO", epnum);
        if (dwc_ep->type == DWC_OTG_EP_TYPE_ISOC)
        {
            USB_PRINT_WARN0("usb_dc_handle_out_ep_intr: ISO Should be handle in irq");
        }
        else
        {
            complete_ep(ep);
        }
        doepint.b.xfercompl = 0;
    }

    /** OUT EP BNA Intr */
    if (doepint.b.bna)
    {
        USB_PRINT_WARN2("usb_dc_handle_out_ep_intr:"" OUT EP %u type %u BNA Intr ",
                        epnum, dwc_ep->type);
        CLEAR_OUT_EP_INTR(epnum, bna);
        if (dma_desc_enable)
        {
            dwc_ep->xfer_exception = USB_DC_XFER_EXCEPTION_BNA;

            if (dwc_ep->type != DWC_OTG_EP_TYPE_ISOC)
            {
                usb_dc_xfer_exception_handle(dwc_ep);
            }
            else
            {
#if !MPI_SUPPORT /*if mpi not support, iso interrupt only process complete interrupt*/
                if (p_usb_dc_iso_out_xfer_fail_handler)
                {
                    p_usb_dc_iso_out_xfer_fail_handler(ep->pcd, ep);
                }
#endif

            }
            dwc_ep->xfer_exception = USB_DC_XFER_EXCEPTION_NONE;
        }

        doepint.b.bna = 0;
    }

    if (doepint.b.outtknepdis)
    {
        USB_PRINT_WARN1("usb_dc_handle_out_ep_intr:"
                        " EP%d OUT Token received when EP is disabled",
                        epnum);
        CLEAR_OUT_EP_INTR(epnum, outtknepdis);
#if !MPI_SUPPORT /*if mpi not support, iso interrupt only process complete interrupt*/
        dwc_ep->xfer_exception = USB_DC_XFER_EXCEPTION_TKNEPDIS;
        if (dwc_ep->type == DWC_OTG_EP_TYPE_ISOC)
        {
            p_usb_dc_iso_out_xfer_fail_handler(ep->pcd, ep);
            doepmsk_data_t doepmsk = {.d32 = 0};
            doepmsk.b.outtknepdis = 1;
            DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->doepmsk,
                             doepmsk.d32, 0);
        }
        dwc_ep->xfer_exception = USB_DC_XFER_EXCEPTION_NONE;
#endif
        doepint.b.outtknepdis = 0;
    }

    if (doepint.d32)
    {
        USB_PRINT_WARN2("usb_dc_handle_out_ep_intr, EP%d unexcepted interrupt 0x%x",
                        epnum, doepint.d32);
        DWC_WRITE_REG32(&REGS_DEV_OUT_EPS(epnum)->doepint, \
                        doepint.d32);
    }
    return 0;
#undef CLEAR_OUT_EP_INTR
}

/**
 * This interrupt indicates that an OUT EP has a pending Interrupt.
 * The sequence for handling the OUT EP interrupt is shown below:
 * -#   Read the Device All Endpoint Interrupt register
 * -#   Repeat the following for each OUT EP interrupt bit set (from
 *      LSB to MSB).
 * -#   Read the Device Endpoint Interrupt (DOEPINTn) register
 * -#   If "Transfer Complete" call the request complete function
 * -#   If "Endpoint Disabled" complete the EP disable procedure.
 * -#   If "AHB Error Interrupt" log error
 * -#   If "Setup Phase Done" process Setup Packet (See Standard USB
 *      Command Processing)
 */
int32_t usb_dc_handle_out_ep_intr(T_USB_DC *pcd)
{

    uint32_t ep_intr;
    uint32_t epnum = 0;
    uint8_t num_out_eps = pcd->num_out_eps;

    //USB_PRINT_TRACE0("usb_dc_handle_out_ep_intr:"" ++");

    /* Read in the device interrupt bits */
    ep_intr = usb_dc_read_dev_all_out_ep_intr();
    for (epnum = 0; epnum <= num_out_eps; epnum++)
    {
        if (ep_intr & (0x1 << epnum))
        {
            T_USB_DC_EP *ep = get_out_ep(pcd, epnum);
            // usb_dc_handle_out_epn_intr(ep, epnum);
            if (epnum == 0)
            {
                usb_dc_handle_out_epn_intr(ep, 0);
            }
            else
            {
                if (ep->isr_handler)
                {
                    ep->isr_handler(ep, epnum);
                }
            }
        }
    }
    //USB_PRINT_INFO0("usb_dc_handle_out_ep_intr:"" END");

    return 0;
}

/**
 * usb_dc_intrerrupt handler.
 *
 * The PCD handles the device interrupts.  Many conditions can cause a
 * device interrupt. When an interrupt occurs, the device interrupt
 * service routine determines the cause of the interrupt and
 * dispatches handling to the appropriate function. These interrupt
 * handling functions are described below.
 *
 * All interrupt registers are processed from LSB to MSB.
 *
 */
USB_USER_SPEC_SECTION
int usb_dc_handle_intr(T_USB_DC *pcd)
{
    gintsts_data_t gintr_status;
    int32_t retval = 0;

    if (usb_dc_is_device_mode())
    {
        gintr_status.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->gintsts) & DWC_READ_REG32(
                               &REGS_CORE_GLOBAL->gintmsk);

        if (gintr_status.b.sofintr)
        {
            retval |= usb_dc_handle_sof_intr(pcd);
        }

//        if (gintr_status.b.erlysuspend)
//        {
//            retval |= usb_dc_handle_early_suspend_intr(pcd);
//        }


        if (gintr_status.b.usbreset)
        {
            retval |= usb_dc_handle_reset_intr(pcd);
        }
        if (gintr_status.b.enumdone)
        {
            retval |= usb_dc_handle_enum_done_intr(pcd);
        }
//        if (gintr_status.b.isooutdrop)
//        {
//            retval |=
//                usb_dc_handle_isoc_out_packet_dropped_intr(pcd);
//        }

        if (gintr_status.b.inepint)
        {
            if (!core_capacity_mpi_enable())
            {
                retval |= usb_dc_handle_in_ep_intr(pcd);
            }
        }
        if (gintr_status.b.outepintr)
        {
            if (!core_capacity_mpi_enable())
            {
                retval |= usb_dc_handle_out_ep_intr(pcd);
            }
        }
#if (DMA_MODE != DMA_MODE_SCATTER_GATHER)
        // if (gintr_status.b.incomplisoin)
        // {
        //     extern int32_t usb_dc_handle_incomplete_isoc_in_intr(T_USB_DC * pcd);
        //     retval |=
        //         usb_dc_handle_incomplete_isoc_in_intr(pcd);
        // }
        // if (gintr_status.b.incomplisoout)
        // {
        //     extern int32_t usb_dc_handle_incomplete_isoc_out_intr(T_USB_DC * pcd);
        //     retval |=
        //         usb_dc_handle_incomplete_isoc_out_intr(pcd);
        // }
#endif
        /* In MPI mode Device Endpoints interrupts are asserted
         * without setting outepintr and inepint bits set, so these
         * Interrupt handlers are called without checking these bit-fields
         */
        if (core_capacity_mpi_enable())
        {

        }
    }
    //USB_PRINT_TRACE1("usb_dc_handle_intr:"" END, retval = %d", retval);
    return retval;
}

/** This function will log a debug message
 *
 * @param core_if Programming view of DWC_otg controller.
 */
int32_t usb_dc_handle_mode_mismatch_intr(T_USB_DC *udc)
{
    gintsts_data_t gintsts;

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.modemismatch = 1;
    DWC_WRITE_REG32(&REGS_CORE_GLOBAL->gintsts, gintsts.d32);
    return 1;
}

/**
 * This interrupt indicates that the DWC_otg controller has detected a
 * resume or remote wakeup sequence. If the DWC_otg controller is in
 * low power mode, the handler must brings the controller out of low
 * power mode. The controller automatically begins resume
 * signaling. The handler schedules a time to stop resume signaling.
 */
int32_t usb_dc_handle_wakeup_detected_intr(T_USB_DC *pcd)
{

    gintsts_data_t gintsts;


    if (usb_dc_is_device_mode())
    {
        dctl_data_t dctl = {.d32 = 0 };
        USB_PRINT_INFO1("usb_dc_handle_wakeup_detected_intr:"" DSTS=0x%0x",
                        DWC_READ_REG32(&REGS_DEV_GLOBAL->dsts));

        if (pcd->lx_state == USB_DC_LX_STATE_L2)
        {
#ifdef PARTIAL_POWER_DOWN
            if (core_if->hwcfg4.b.power_optimiz)
            {
                pcgcctl_data_t power = {.d32 = 0 };

                power.d32 = DWC_READ_REG32(REG_PCGCCTL);

                USB_PRINT_INFO1("usb_dc_handle_wakeup_detected_intr:"" PCGCCTL=%0x",
                                power.d32);

                power.b.stoppclk = 0;
                DWC_WRITE_REG32(REG_PCGCCTL, power.d32);

                power.b.pwrclmp = 0;
                DWC_WRITE_REG32(REG_PCGCCTL, power.d32);

                power.b.rstpdwnmodule = 0;
                DWC_WRITE_REG32(REG_PCGCCTL, power.d32);
            }
#endif
            /* Clear the Remote Wakeup Signaling */
            dctl.b.rmtwkupsig = 1;
            DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->
                             dctl, dctl.d32, 0);

#ifdef _BBLITE_FIX_OTG_BUG_STOP_PCLK_

            pcgcctl_data_t power = {.d32 = 0 };
            {
                power.d32 = 0;
                power.b.stoppclk = 1;
                DWC_MODIFY_REG32(REG_PCGCCTL, power.d32, 0);
            }

#endif

        }
        T_HAL_USB_IRQ irq =  HAL_USB_SYS_IRQ_RESUME;
        USB_DC_ISR_HANDLER_HOOKS((T_HAL_USB_ISR_HOOKS *)pcd->priv, irq, NULL);
        /** Change to L0 state*/
        pcd->lx_state = USB_DC_LX_STATE_L0;
    }

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.wkupintr = 1;
    DWC_WRITE_REG32(&REGS_CORE_GLOBAL->gintsts, gintsts.d32);

    return 1;
}


///** This interrupt indicates that restore command after Hibernation
// * was completed by the core. */
//int32_t usb_dc_handle_restore_done_intr(void)
//{
//    pcgcctl_data_t pcgcctl;
//    USB_PRINT_TRACE0("usb_dc_handle_restore_done_intr:"" ++");
//    //TODO De-assert restore signal. 8.a
//    pcgcctl.d32 = DWC_READ_REG32(REG_PCGCCTL);
//    if (pcgcctl.b.restoremode == 1)
//    {
//        gintmsk_data_t gintmsk = {.d32 = 0 };
//        /*
//         * If restore mode is Remote Wakeup,
//         * unmask Remote Wakeup interrupt.
//         */
//        gintmsk.b.wkupintr = 1;
//        DWC_MODIFY_REG32(&REGS_CORE_GLOBAL->gintmsk,
//                         0, gintmsk.d32);
//    }

//    return 1;
//}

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
int32_t usb_dc_handle_suspend_intr(T_USB_DC *pcd)
{
//    dsts_data_t dsts;
    gintsts_data_t gintsts;
//    dcfg_data_t dcfg;

    USB_PRINT_TRACE0("usb_dc_handle_suspend_intr:"" USB SUSPEND");

    if (usb_dc_is_device_mode())
    {
#ifdef _BBLITE_FIX_OTG_BUG_STOP_PCLK_
        // stop pclk = 1
        // pcgcctl_data_t power = {.d32 = 0 };
        // {
        //     //DWC_UDELAY(10);
        //     power.d32 = 0;
        //     power.b.stoppclk = 1;
        //     DWC_MODIFY_REG32(REG_PCGCCTL,  0, power.d32);
        // }

#endif

        T_HAL_USB_IRQ irq = HAL_USB_SYS_IRQ_SUSPEND;
        USB_DC_ISR_HANDLER_HOOKS((T_HAL_USB_ISR_HOOKS *)pcd->priv, irq, NULL);
    }

    /* Change to L2(suspend) state */
    pcd->lx_state = USB_DC_LX_STATE_L2;

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.usbsuspend = 1;
    DWC_WRITE_REG32(&REGS_CORE_GLOBAL->gintsts, gintsts.d32);

    return 1;
}

uint32_t usb_dc_read_common_intr(void)
{
//    gahbcfg_data_t gahbcfg = {.d32 = 0 };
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

    gintsts.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->gintsts);
    gintmsk.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->gintmsk);

    return ((gintsts.d32 & gintmsk.d32) & gintmsk_common.d32);
}

/* MACRO for clearing interupt bits in GPWRDN register */
#define CLEAR_GPWRDN_INTR(__intr) \
    do { \
        gpwrdn_data_t gpwrdn = {.d32=0}; \
        gpwrdn.b.__intr = 1; \
        DWC_MODIFY_REG32(&__REGS_CORE_GLOBAL->gpwrdn, \
                         0, gpwrdn.d32); \
    } while (0)

int32_t usb_dc_handle_common_intr(T_USB_DC *udc)
{
    int retval = 0;
    gintsts_data_t gintsts;

    gintsts.d32 = usb_dc_read_common_intr();


    if (gintsts.b.modemismatch)
    {
        //USB_PRINT_INFO0("usb_dc_handle_mode_mismatch_intr\n");
        retval |= usb_dc_handle_mode_mismatch_intr(udc);
        gintsts.b.modemismatch = 0;
    }

    if (gintsts.b.wkupintr)
    {
        //USB_PRINT_INFO0("usb_dc_handle_wakeup_detected_intr\n");
        retval |= usb_dc_handle_wakeup_detected_intr(udc);
        gintsts.b.wkupintr = 0;
    }
    if (gintsts.b.usbsuspend)
    {
        //USB_PRINT_INFO0("usb_dc_handle_usb_suspend_intr\n");
        retval |= usb_dc_handle_suspend_intr(udc);
        gintsts.b.usbsuspend = 0;
    }

    if ((gintsts.d32 != 0))
    {
        DWC_WRITE_REG32(&REGS_CORE_GLOBAL->gintsts, gintsts.d32);
        USB_PRINT_TRACE2("usb_dc_handle_common_intr:"" END, unexpected_interrupt = %x, retval= %x",
                         gintsts.d32, retval); // if retval = 0, do nothing
    }
    return retval;
}



