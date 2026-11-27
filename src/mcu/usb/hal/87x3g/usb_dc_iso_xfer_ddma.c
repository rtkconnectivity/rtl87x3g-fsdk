#include <string.h>
#include "errno.h"
#include "section.h"
#include "usb_dc_xfer.h"
#include "usb_spec20.h"
#include "usb_utils.h"
#include "cpu_setting.h"

extern uint16_t g_otg_debug_selection;

#define DDMA_MAX_XFER_LEN   (65535)
#define DDMA_MAX_DESC_CNT   (8)

#define GET_ISO_DMA_DESC(ep)   (((T_USB_DC_XFER_DDMA_PARAM*)ep->xfer_param.iso.priv)->dma_desc)
#define GET_ISO_DMA_DESC_CNT(ep)   (((T_USB_DC_XFER_DDMA_PARAM*)ep->xfer_param.iso.priv)->cnt)


RAM_TEXT_SECTION
void usb_dc_xfer_ddma_init_iso_ddma(dwc_ep_t *dwc_ep, uint8_t buf_num)
{
    dwc_otg_dev_dma_desc_t *dma_desc = NULL;
    T_USB_DC_ISO_XFER_PARAM *xfer_param = &dwc_ep->xfer_param.iso;
    dev_dma_desc_sts_t sts = {.d32 = 0 };
    dma_addr_t dma_ad = (dma_addr_t)((buf_num == 0) ? xfer_param->buf0 : xfer_param->buf1);
    uint32_t data_per_desc = 0;
    uint32_t pkt_per_frm = xfer_param->pkt_per_frm;
    uint32_t desc_cnt = GET_ISO_DMA_DESC_CNT(dwc_ep);
    uint32_t data_per_frame = xfer_param->data_per_frame;

    dma_desc = GET_ISO_DMA_DESC(dwc_ep) + desc_cnt * buf_num;
    if (dwc_ep->is_in == 0)
    {
        sts.b_iso_out.bs = BS_DMA_DONE;
        sts.b_iso_out.rxsts = 0;
        sts.b_iso_out.l = 0;
        sts.b_iso_out.sp = 0;
        sts.b_iso_out.ioc = 0;
        sts.b_iso_out.pid = 0;
        sts.b_iso_out.framenum = 0;
        for (uint32_t i = 0; i < desc_cnt; i += pkt_per_frm)
        {
            bool last_loop = (i == (desc_cnt - pkt_per_frm));
            for (uint32_t j = 0; j < pkt_per_frm; ++j)
            {
                data_per_desc =
                    ((j + 1) * dwc_ep->maxpacket > data_per_frame) ? data_per_frame -
                    j * dwc_ep->maxpacket : dwc_ep->maxpacket;
                data_per_desc = USB_UTILS_ALIGN_ROUNDUP(data_per_desc, 4);
                sts.b_iso_out.rxbytes = data_per_desc;
                dma_desc->buf = dma_ad;
                if (last_loop && (j == pkt_per_frm - 1))
                {
                    sts.b_iso_out.ioc = 1;
                    sts.b_iso_out.l = buf_num;
                    dma_desc->status.d32 = sts.d32;
                }
                else
                {
                    dma_desc->status.d32 = sts.d32;
                    dma_ad += data_per_desc;
                    dma_desc++;
                }
            }
        }

        dma_desc = GET_ISO_DMA_DESC(dwc_ep) + desc_cnt * buf_num;
        for (uint32_t i = 0; i < desc_cnt; i += pkt_per_frm)
        {
            bool last_loop = (i == (desc_cnt - pkt_per_frm));
            for (uint32_t j = 0; j < pkt_per_frm; ++j)
            {
                __DSB();
                if (last_loop && (j == pkt_per_frm - 1))
                {
                    dma_desc->status.b_iso_out.bs = BS_HOST_READY;
                }
                else
                {
                    dma_desc->status.b_iso_out.bs = BS_HOST_READY;
                    dma_desc++;
                }
            }
        }
    }
    else
    {
        sts.b_iso_in.bs = BS_DMA_DONE;
        sts.b_iso_in.txsts = 0;
        sts.b_iso_in.sp =
            (data_per_frame % dwc_ep->maxpacket) ? 1 : 0;
        sts.b_iso_in.ioc = 0;
        sts.b_iso_in.pid = pkt_per_frm;
        sts.b_iso_in.framenum = dwc_ep->next_frame;
        sts.b_iso_in.txbytes = data_per_frame;
        sts.b_iso_in.l = 0;
        for (uint32_t i = 0; i < desc_cnt - 1; i++)
        {
            dma_desc->buf = dma_ad;
            dma_desc->status.d32 = sts.d32;
            sts.b_iso_in.framenum += dwc_ep->bInterval;
            dma_ad += data_per_frame;
            dma_desc++;
            // USB_PRINT_INFO3("usb_dc_xfer_ddma_init_iso_ddma, dma_desc %d, buf 0x%x, status 0x%x",
            //                 i, dma_ad, sts.d32);
        }
        sts.b_iso_in.ioc = 1;
        sts.b_iso_in.l = buf_num;
        dma_desc->buf = dma_ad;
        dma_desc->status.d32 = sts.d32;

        dma_desc = GET_ISO_DMA_DESC(dwc_ep) + desc_cnt * buf_num;
        for (uint32_t i = 0; i < desc_cnt; i++)
        {
            __DSB();
            dma_desc->status.b_iso_in.bs = BS_HOST_READY;
            dma_desc++;
            // USB_PRINT_INFO3("usb_dc_xfer_ddma_init_iso_ddma, dma_desc %d, buf 0x%x, status 0x%x",
            //                 i, dma_ad, sts.d32);
        }

        dwc_ep->next_frame =
            sts.b_iso_in.framenum + dwc_ep->bInterval * 1;
        // USB_PRINT_INFO2("usb_dc_xfer_ddma_init_iso_ddma, buf 0x%x, status 0x%x", dma_ad, sts.d32);
    }

    __DSB();

}

/**
 * This function reinitialize DMA Descriptors for Isochronous transfer
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param dwc_ep The EP to start the transfer on.
 *
 */
RAM_TEXT_SECTION
static void usb_dc_xfer_ddma_reinit_iso_ddma(dwc_ep_t *dwc_ep)
{
    /** Reinit closed DMA Descriptors*/
    /** ISO OUT EP */
    uint8_t proc_buf_num = dwc_ep->xfer_param.iso.proc_buf_num;
    T_USB_DC_EP *ep = ((T_USB_DC_EP *)USB_UTILS_CONTAINER_OF(dwc_ep, T_USB_DC_EP, dwc_ep));
    T_USB_DC_ISO_XFER_PARAM *xfer_param = &dwc_ep->xfer_param.iso;

    if (dwc_ep->is_in == 0)
    {
        usb_dc_xfer_ddma_init_iso_ddma(dwc_ep, proc_buf_num);
        dwc_ep->xfer_param.iso.proc_buf_num = (proc_buf_num ^ 1) & 0x1;
        xfer_param->pkt_info = (T_USB_DC_ISO_PKT_INFO *)((xfer_param->proc_buf_num == 0) ?
                                                         ep->iso_req_handle->iso_pkt0 : ep->iso_req_handle->iso_pkt1);

    }
    else
    {
        /** ISO IN EP */
        dwc_ep->xfer_param.iso.proc_buf_num = (proc_buf_num ^ 1) & 0x1;
        xfer_param->pkt_info = (T_USB_DC_ISO_PKT_INFO *)((xfer_param->proc_buf_num == 0) ?
                                                         ep->iso_req_handle->iso_pkt0 : ep->iso_req_handle->iso_pkt1);
        usb_dc_xfer_ddma_init_iso_ddma(dwc_ep, dwc_ep->xfer_param.iso.proc_buf_num);
//        diepint_data_t diepint = {.d32 = DWC_READ_REG32(&REGS_DEV_IN_EPS(dwc_ep->num)->diepint)};
//        if (diepint.b.bna)
//        {
//            volatile uint32_t *addr = &REGS_DEV_IN_EPS(dwc_ep->num)->diepctl;
//            volatile uint32_t *dma_reg = &REGS_DEV_IN_EPS(dwc_ep->num)->diepdma;
//            depctl_data_t depctl = {.d32 = 0 };
//            DWC_WRITE_REG32(dma_reg, GET_ISO_DMA_DESC(dwc_ep) + GET_ISO_DMA_DESC_CNT(
//                                dwc_ep) * dwc_ep->xfer_param.iso.proc_buf_num);
//            depctl.b.cnak = 1;
//            depctl.b.epena = 1;
//            DWC_MODIFY_REG32(addr, depctl.d32, depctl.d32);
//            diepint.d32 = 0;
//            diepint.b.bna = 1;
//            DWC_WRITE_REG32(&REGS_DEV_IN_EPS(dwc_ep->num)->diepint, diepint.d32);
//        }
    }
//    dwc_ep->proc_buf_num = (dwc_ep->proc_buf_num ^ 1) & 0x1;
}

static int usb_dc_xfer_ddma_iso_nuke(dwc_ep_t *dwc_ep)
{
    T_USB_DC_XFER_DDMA_PARAM *ddma_param = (T_USB_DC_XFER_DDMA_PARAM *)dwc_ep->xfer_param.iso.priv;
    if (ddma_param)
    {
        pkt_ram_free(ddma_param);
        dwc_ep->xfer_param.iso.priv = NULL;
    }

    return ESUCCESS;
}

int usb_dc_xfer_ddma_iso_start(dwc_ep_t *dwc_ep)
{
    depctl_data_t depctl = {.d32 = 0 };
    T_USB_DC_XFER_DDMA_PARAM *ddma_param = NULL;
    dwc_otg_dev_dma_desc_t *dma_desc = NULL;
    T_USB_DC_ISO_XFER_PARAM *xfer_param = &dwc_ep->xfer_param.iso;
    uint32_t desc_cnt = xfer_param->buf_proc_intrvl * xfer_param->pkt_per_frm / dwc_ep->bInterval;
    volatile uint32_t *addr;
    uint32_t ddma_param_size = sizeof(T_USB_DC_XFER_DDMA_PARAM) + desc_cnt * 2 * sizeof(
                                   dwc_otg_dev_dma_desc_t);
    int ret = 0;

    ddma_param = pkt_ram_alloc(ddma_param_size);
    if (!ddma_param)
    {
        ret = -ENOMEM;
        goto end;
    }
    memset(ddma_param, -1, ddma_param_size);
    ddma_param->cnt = desc_cnt;
    dma_desc = ddma_param->dma_desc;
    dwc_ep->xfer_param.iso.priv = ddma_param;
    dwc_ep->xfer_nuke = usb_dc_xfer_ddma_iso_nuke;
    usb_dc_xfer_ddma_init_iso_ddma(dwc_ep, 0);
    if (dwc_ep->is_in == 0)
    {
        usb_dc_xfer_ddma_init_iso_ddma(dwc_ep, 1);
        dwc_otg_dev_out_ep_regs_t *out_regs =
            REGS_DEV_OUT_EPS(dwc_ep->num);
        /** Write dma_ad into DOEPDMA register */
        DWC_WRITE_REG32(&(out_regs->doepdma),
                        (uint32_t) dma_desc);
        addr = &REGS_DEV_OUT_EPS(dwc_ep->num)->doepctl;
    }
    else
    {
        dwc_otg_dev_in_ep_regs_t *in_regs =
            REGS_DEV_IN_EPS(dwc_ep->num);
        /** Write dma_ad into diepdma register */
        DWC_WRITE_REG32(&(in_regs->diepdma),
                        (uint32_t) dma_desc);
        addr = &REGS_DEV_IN_EPS(dwc_ep->num)->diepctl;
    }
    __DSB();
    depctl.d32 = 0;
    depctl.b.epena = 1;
    depctl.b.usbactep = 1;
    depctl.b.cnak = 1;
    DWC_MODIFY_REG32(addr, depctl.d32, depctl.d32);
end:
    USB_PRINT_INFO1("usb_dc_xfer_ddma_iso_start, ret:%d", ret);
    return ret;
}

int usb_dc_xfer_ddma_iso_stop(dwc_ep_t *dwc_ep)
{
    depctl_data_t depctl = {.d32 = 0 };
    volatile uint32_t *addr;
    dwc_ep_t *ep = dwc_ep;
    T_USB_DC_XFER_DDMA_PARAM *ddma_param = (T_USB_DC_XFER_DDMA_PARAM *)dwc_ep->xfer_param.iso.priv;

    if (ep->is_in == 1)
    {
        addr = &REGS_DEV_IN_EPS(ep->num)->diepctl;
    }
    else
    {
        addr = &REGS_DEV_OUT_EPS(ep->num)->doepctl;
    }
    /* disable the ep */
    depctl.d32 = DWC_READ_REG32(addr);
    depctl.b.epdis = 1;
    depctl.b.snak = 1;
    DWC_WRITE_REG32(addr, depctl.d32);
    if (ep->is_in == 1)
    {
        depctl.d32 =
            DWC_READ_REG32(&REGS_DEV_IN_EPS(ep->num)->diepctl);
        fifosize_data_t txfifosize;
        txfifosize.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->dtxfsiz[ep->tx_fifo_num - 1]);
        dtxfsts_data_t dtxfs = {.d32 = 0};
        dtxfs.d32 = DWC_READ_REG32(&REGS_DEV_IN_EPS(ep->num)->dtxfsts);
        USB_PRINT_INFO5("usb_dc_xfer_ddma_iso_stop:""ep%d fifonum=%d,depctl=0x%x,txfifosize=0x%x, txfs_free=0x%x",
                        ep->num, ep->tx_fifo_num, depctl.d32, txfifosize.b.depth, dtxfs.b.txfspcavail);
        if (txfifosize.b.depth > dtxfs.b.txfspcavail)
        {
            usb_dc_flush_tx_fifo(ep->tx_fifo_num);
        }
    }

    dwc_ep->xfer_nuke = NULL;
    if (ddma_param)
    {
        pkt_ram_free(ddma_param);
        dwc_ep->xfer_param.iso.priv = NULL;
    }

    return ESUCCESS;
}

RAM_TEXT_SECTION
int usb_dc_xfer_ddma_iso_pkt_set(dwc_ep_t *dwc_ep)
{
    dwc_otg_dev_dma_desc_t *dma_desc = GET_ISO_DMA_DESC(dwc_ep);
    uint8_t desc_cnt = GET_ISO_DMA_DESC_CNT(dwc_ep);
    T_USB_DC_ISO_XFER_PARAM *xfer_param = &dwc_ep->xfer_param.iso;
    dev_dma_desc_sts_t sts = {.d32 = 0 };
    T_USB_DC_ISO_PKT_INFO *iso_packet = xfer_param->pkt_info;
    uint8_t proc_buf_num = xfer_param->proc_buf_num;
    uint32_t pkt_per_frm = xfer_param->pkt_per_frm;
    uint32_t data_per_frame = xfer_param->data_per_frame;
    uint32_t data_per_desc = 0;
    uint32_t offset = 0;
    int i, j;
    /** Reinit closed DMA Descriptors*/
    /** ISO OUT EP */
    dma_desc += desc_cnt * proc_buf_num;
    if (dwc_ep->is_in == 0)
    {
        offset = 0;
        for (i = 0; i < desc_cnt; i += pkt_per_frm)
        {
            //bool last_loop = (i == (desc_cnt - pkt_per_frm));
            for (j = 0; j < pkt_per_frm; ++j)
            {
                data_per_desc =
                    ((j + 1) * dwc_ep->maxpacket > data_per_frame) ? data_per_frame -
                    j * dwc_ep->maxpacket : dwc_ep->maxpacket;
                data_per_desc = USB_UTILS_ALIGN_ROUNDUP(data_per_desc, 4);
                sts.d32 = dma_desc->status.d32;
                /* Write status in iso_packet_decsriptor  */
                iso_packet->status =
                    sts.b_iso_out.rxsts +
                    (sts.b_iso_out.bs ^ BS_DMA_DONE);
                if (iso_packet->status)
                {
                    iso_packet->status = -DWC_E_NO_DATA;
                }

                iso_packet->length = data_per_desc - sts.b_iso_out.rxbytes;
                iso_packet->offset = offset;
                offset += data_per_desc;
                dma_desc++;
                iso_packet++;
            }
//            USB_PRINT_INFO5("set_ddma_iso_pkts_info[out], iso_packet:0x%x, dma idx:%d, sts:%x %d, data_per_desc:%d",
//                            (iso_packet - 1),  i, sts.d32,
//                            sts.b_iso_out.rxbytes, data_per_desc);
        }
    }
    else
    {
        /** ISO IN EP */
        offset = 0;
        for (i = 0; i < desc_cnt - 1; i++)
        {
            sts.d32 = dma_desc->status.d32;
            /* Write status in iso packet descriptor */
            iso_packet->status =
                sts.b_iso_in.txsts +
                (sts.b_iso_in.bs ^ BS_DMA_DONE);
            if (iso_packet->status != 0)
            {
                iso_packet->status = -DWC_E_NO_DATA;
            }
            /* Bytes has been transfered */
            iso_packet->length = data_per_frame - sts.b_iso_in.txbytes;
            iso_packet->offset = offset;
            offset += data_per_frame;
            dma_desc++;
            iso_packet++;
        }
        sts.d32 = dma_desc->status.d32;
        while (sts.b_iso_in.bs == BS_DMA_BUSY)
        {
            sts.d32 = dma_desc->status.d32;
        }
        /* Write status in iso packet descriptor ??? do be done with ERROR codes */
        iso_packet->status =
            sts.b_iso_in.txsts + (sts.b_iso_in.bs ^ BS_DMA_DONE);
        if (iso_packet->status != 0)
        {
            iso_packet->status = -DWC_E_NO_DATA;
        }
        /* Bytes has been transfered */
        iso_packet->length = data_per_frame - sts.b_iso_in.txbytes;
        iso_packet->offset = offset;
        // USB_PRINT_INFO5("set_ddma_iso_pkts_info[in], iso_packet:0x%x, dma idx:%d, sts:%x %d, data_per_desc:%d",
        //                 (iso_packet - 1),  i, sts.d32,
        //                 sts.b_iso_out.rxbytes, data_per_desc);
    }
    return ESUCCESS;
}

RAM_TEXT_SECTION
int usb_dc_xfer_ddma_iso_complete(dwc_ep_t *dwc_ep)
{
    int is_last = 1;
    usb_dc_xfer_ddma_iso_pkt_set(dwc_ep);
    usb_dc_xfer_ddma_reinit_iso_ddma(dwc_ep);// only used here
    return is_last;
}

int usb_dc_xfer_ddma_iso_exception_handle(dwc_ep_t *dwc_ep)
{
    volatile uint32_t *addr;
    volatile uint32_t *dma_reg;
    depctl_data_t depctl = {.d32 = 0 };
    dwc_otg_dev_dma_desc_t *dma_desc = NULL;
    uint8_t desc_cnt = GET_ISO_DMA_DESC_CNT(dwc_ep);
    dev_dma_desc_sts_t sts = {.d32 = 0 };
    int i;
    T_USB_DC_XFER_EXCEPTION exception = dwc_ep->xfer_exception;

    if (exception == USB_DC_XFER_EXCEPTION_BNA)
    {
        sts.d32 = 0;
        if (dwc_ep->is_in)
        {
            dma_desc = GET_ISO_DMA_DESC(dwc_ep) + desc_cnt * dwc_ep->xfer_param.iso.proc_buf_num;
            /* TODO: Currently there are only two groups of dma desc */
            for (i = 0; i < desc_cnt; ++i, ++dma_desc)
            {
                sts.d32 = dma_desc->status.d32;
                // USB_PRINT_INFO3("usb_dc_xfer_ddma_iso_exception_handle: %d, in idx %d, %08x",
                //                 dwc_ep->xfer_param.iso.proc_buf_num, i, sts.d32);
                sts.b_iso_in.bs = BS_HOST_READY;
                dma_desc->status.d32 = sts.d32;
            }
        }
        else
        {
            dma_desc = GET_ISO_DMA_DESC(dwc_ep);
            /* TODO: Currently there are only two groups of dma desc */
            for (i = 0; i < desc_cnt * 2; ++i, ++dma_desc)
            {
                sts.d32 = dma_desc->status.d32;
                USB_PRINT_INFO2("usb_dc_xfer_ddma_iso_exception_handle: out idx %d, %08x",
                                i, sts.d32);
                sts.b_iso_out.bs = BS_HOST_READY;
                dma_desc->status.d32 = sts.d32;
            }
        }

        if (dwc_ep->is_in == 0)
        {
            addr    = &REGS_DEV_OUT_EPS(dwc_ep->num)->doepctl;
            dma_reg = &REGS_DEV_OUT_EPS(dwc_ep->num)->doepdma;
            DWC_WRITE_REG32(dma_reg, (uint32_t)GET_ISO_DMA_DESC(dwc_ep));
        }
        else
        {
            addr    = &REGS_DEV_IN_EPS(dwc_ep->num)->diepctl;
            dma_reg = &REGS_DEV_IN_EPS(dwc_ep->num)->diepdma;
            DWC_WRITE_REG32(dma_reg, (uint32_t)(GET_ISO_DMA_DESC(dwc_ep) + desc_cnt *
                                                dwc_ep->xfer_param.iso.proc_buf_num));
        }
        __DSB();
        /* FIXME: Seems that the diepdma/doepdma is cleared by hardware */
        depctl.b.cnak = 1;
        depctl.b.epena = 1;
        DWC_MODIFY_REG32(addr, depctl.d32, depctl.d32);
    }

    return 0;
}
