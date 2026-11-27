#include <string.h>
#include "errno.h"
#include "section.h"
#include "usb_dc_xfer.h"
#include "usb_utils.h"

#define BDMA_PARAM(ep)   ((T_USB_DC_XFER_BDMA_PARAM*)ep->xfer_param.iso.priv)

extern uint16_t g_otg_debug_selection;
/**
 * This function sets latest iso packet information(non-PTI mode)
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param ep The EP to start the transfer on.
 *
 */
RAM_TEXT_SECTION
int usb_dc_xfer_bdma_iso_pkt_set(dwc_ep_t *ep)
{
    deptsiz_data_t deptsiz = {.d32 = 0 };
//    dma_addr_t dma_addr;
    uint32_t offset;
    uint32_t xfersize = 0;
    T_USB_DC_ISO_XFER_PARAM *xfer_param = (T_USB_DC_ISO_XFER_PARAM *)&ep->xfer_param.iso;
//    uint8_t proc_buf_num = xfer_param->proc_buf_num;
    uint32_t data_per_frame = xfer_param->data_per_frame;
    T_USB_DC_ISO_PKT_INFO *pkt_info = xfer_param->pkt_info;
    uint8_t pkt_cnt = xfer_param->pkt_cnt;
//    uint8_t pkt_per_frm = xfer_param->pkt_per_frm;
    uint32_t xfer_len = pkt_cnt * ep->maxpacket;
    uint32_t xferd_len = 0;
    T_USB_DC_XFER_BDMA_PARAM *bdma_param = (T_USB_DC_XFER_BDMA_PARAM *)xfer_param->priv;
    uint8_t cur_pkt_idx = bdma_param->cur_pkt_idx;
    uint16_t dbg = g_otg_debug_selection;

    if (ep->is_in)
    {
        deptsiz.d32 =
            DWC_READ_REG32(&REGS_DEV_IN_EPS(ep->num)->dieptsiz);
        offset = data_per_frame;
    }
    else
    {
        deptsiz.d32 =
            DWC_READ_REG32(&REGS_DEV_OUT_EPS(ep->num)->doeptsiz);
        xfer_len = USB_UTILS_ALIGN_ROUNDUP(xfer_len, 4);
        offset = USB_UTILS_ALIGN_ROUNDUP(data_per_frame, 4);
    }
    xfersize = deptsiz.b.xfersize;
    xferd_len = xfer_len - xfersize;

    for (uint8_t i = 0; i < pkt_cnt; i++)
    {
        if (!xferd_len)
        {
            pkt_info[cur_pkt_idx].status = -DWC_E_NO_DATA;
            return ESUCCESS;
        }
        if (dbg)
        {
            USB_PRINT_INFO8("usb_dc_xfer_bdma_iso_pkt_set is in:%d, :%d, 0x%x, %d, %d, %d, %d, %d", ep->is_in,
                            cur_pkt_idx, pkt_info,
                            pkt_info[cur_pkt_idx].length, pkt_info[cur_pkt_idx].offset, pkt_info[cur_pkt_idx].status, xfersize,
                            xferd_len);
        }
        pkt_info[cur_pkt_idx].length = (xferd_len > data_per_frame) ? data_per_frame : xferd_len;
        pkt_info[cur_pkt_idx].offset = cur_pkt_idx * offset;
        pkt_info[cur_pkt_idx].status = 0;
        xferd_len -= pkt_info[cur_pkt_idx].length;
        cur_pkt_idx++;
        bdma_param->cur_pkt_idx = cur_pkt_idx;
        bdma_param->cur_dma_addr += offset;

    }
    return ESUCCESS;
}

RAM_TEXT_SECTION
int usb_dc_xfer_bdma_iso_start(dwc_ep_t *dwc_ep)
{
    deptsiz_data_t deptsiz = {.d32 = 0 };
    depctl_data_t depctl = {.d32 = 0 };
    dsts_data_t dsts = {.d32 = 0 };
    volatile uint32_t *addr;
    dwc_ep_t *ep = dwc_ep;
    uint32_t is_in = dwc_ep->is_in;
    T_USB_DC_ISO_XFER_PARAM *xfer_param = (T_USB_DC_ISO_XFER_PARAM *)&ep->xfer_param.iso;
    uint8_t proc_buf_num = xfer_param->proc_buf_num;
//    uint32_t data_per_frame = xfer_param->data_per_frame;
    dma_addr_t dma_addr = (dma_addr_t)((proc_buf_num) ? xfer_param->buf1 : xfer_param->buf0);
//    uint8_t pkt_per_frm = xfer_param->pkt_per_frm;
    uint8_t pkt_cnt = xfer_param->pkt_cnt;
    uint32_t xfer_len = pkt_cnt * dwc_ep->maxpacket;
    T_USB_DC_XFER_BDMA_PARAM *bdma_param = xfer_param->priv;
    uint16_t dbg = g_otg_debug_selection;
    int ret = 0;

    if (bdma_param == NULL)
    {
        bdma_param = pkt_ram_alloc(sizeof(T_USB_DC_XFER_BDMA_PARAM));
        if (!bdma_param)
        {
            ret = -ENOMEM;
            goto end;
        }
        bdma_param->cur_pkt_idx = 0;
        bdma_param->cur_dma_addr = dma_addr;
        xfer_param->priv = bdma_param;
    }
    else
    {
        dma_addr = bdma_param->cur_dma_addr;
    }
    if (is_in)
    {
        addr =  &REGS_DEV_IN_EPS(ep->num)->diepctl;
        deptsiz.b.xfersize = xfer_len;
        deptsiz.b.pktcnt = pkt_cnt;
        deptsiz.b.mc = deptsiz.b.pktcnt;
        DWC_WRITE_REG32(&REGS_DEV_IN_EPS(ep->num)->dieptsiz,
                        deptsiz.d32);
        DWC_WRITE_REG32(&(REGS_DEV_IN_EPS(ep->num)->diepdma),
                        (uint32_t) dma_addr);
    }
    else
    {
        addr = &REGS_DEV_OUT_EPS(ep->num)->doepctl;
        deptsiz.b.pktcnt = pkt_cnt;
        deptsiz.b.xfersize = USB_UTILS_ALIGN_ROUNDUP(xfer_len, 4);
        DWC_WRITE_REG32(&REGS_DEV_OUT_EPS(ep->num)->doeptsiz, deptsiz.d32);
        DWC_WRITE_REG32(&(REGS_DEV_OUT_EPS(ep->num)->doepdma),
                        (uint32_t) dma_addr);
    }
    depctl.d32 = 0;
    if (ep->bInterval == 1)
    {
        dsts.d32 =
            DWC_READ_REG32(&REGS_DEV_GLOBAL->dsts);
        ep->next_frame = dsts.b.soffn + ep->bInterval;
    }
    else
    {
        ep->next_frame += ep->bInterval;
    }
    if (ep->next_frame & 0x1)
    {
        depctl.b.setd1pid = 1;
    }
    else
    {
        depctl.b.setd0pid = 1;
    }
    depctl.b.epena = 1;
    depctl.b.cnak = 1;
    //USB_PRINT_TRACE0("dwc_otg_iso_ep_start_frm_transfer:"" enable ISO EP & clear nak");
    DWC_MODIFY_REG32(addr, 0, depctl.d32);
end:
    if (dbg)
    {
        USB_PRINT_INFO3("usb_dc_xfer_bdma_iso_start, is in %d, pkt cnt %d, ret %d", ep->is_in,  pkt_cnt,
                        ret);
    }
    return ret;
}

int usb_dc_xfer_bdma_iso_stop(dwc_ep_t *dwc_ep)
{
    depctl_data_t depctl = {.d32 = 0 };
    volatile uint32_t *addr;
    dwc_ep_t *ep = dwc_ep;
    T_USB_DC_XFER_BDMA_PARAM *bdma_param = ((T_USB_DC_XFER_BDMA_PARAM *)ep->xfer_param.iso.priv);
    int ret = ESUCCESS;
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
        USB_PRINT_INFO5("xfer_bdma_iso_stop:""ep%d fifonum=%d,depctl=0x%x,txfifosize=0x%x, txfs_free=0x%x",
                        ep->num, ep->tx_fifo_num, depctl.d32, txfifosize.b.depth, dtxfs.b.txfspcavail);
        if (txfifosize.b.depth > dtxfs.b.txfspcavail)
        {
            usb_dc_flush_tx_fifo(ep->tx_fifo_num);
        }
    }

    if (bdma_param)
    {
        pkt_ram_free(bdma_param);
        ep->xfer_param.iso.priv = NULL;
    }

    USB_PRINT_INFO1("usb_dc_xfer_bdma_iso_stop, ret:%d", ret);
    return ret;
}


RAM_TEXT_SECTION
int usb_dc_xfer_bdma_iso_complete(dwc_ep_t *dwc_ep)
{
    T_USB_DC_ISO_XFER_PARAM *xfer_param = (T_USB_DC_ISO_XFER_PARAM *)&dwc_ep->xfer_param.iso;
    uint8_t proc_buf_num = xfer_param->proc_buf_num;
//    dma_addr_t dma_addr = (dma_addr_t)((proc_buf_num) ? xfer_param->buf1 : xfer_param->buf0);
    uint8_t pkt_cnt = xfer_param->pkt_cnt;
    T_USB_DC_XFER_BDMA_PARAM *bdma_param = (T_USB_DC_XFER_BDMA_PARAM *)xfer_param->priv;
    T_USB_DC_EP *ep = ((T_USB_DC_EP *)USB_UTILS_CONTAINER_OF(dwc_ep, T_USB_DC_EP, dwc_ep));
    uint8_t cur_pkt_idx = 0;
    uint8_t is_last = 0;

    usb_dc_xfer_bdma_iso_pkt_set(dwc_ep);
    cur_pkt_idx = bdma_param->cur_pkt_idx;
    if (cur_pkt_idx >= pkt_cnt)
    {
        is_last = 1;
        bdma_param->cur_pkt_idx = 0;
        proc_buf_num = (proc_buf_num ^ 1) & 0x1;
        bdma_param->cur_dma_addr = (dma_addr_t)(proc_buf_num ? xfer_param->buf1 : xfer_param->buf0);
        xfer_param->proc_buf_num = proc_buf_num;
    }
    xfer_param->pkt_info = (T_USB_DC_ISO_PKT_INFO *)((xfer_param->proc_buf_num == 0) ?
                                                     ep->iso_req_handle->iso_pkt0 : ep->iso_req_handle->iso_pkt1);
    usb_dc_xfer_bdma_iso_start(dwc_ep);


    return is_last;
}

int usb_dc_xfer_bdma_iso_exception_handle(dwc_ep_t *dwc_ep)
{
    dsts_data_t dsts = {.d32 = DWC_READ_REG32(&REGS_DEV_GLOBAL->dsts)};
    T_USB_DC_XFER_EXCEPTION xfer_exception = dwc_ep->xfer_exception;

    if (xfer_exception == USB_DC_XFER_EXCEPTION_TKNEPDIS)
    {
        if (dwc_ep->bInterval != 1)
        {

            dwc_ep->next_frame = USB_UTILS_ALIGN_ROUNDUP(dsts.b.soffn, dwc_ep->bInterval);
            USB_PRINT_INFO2("usb_dc_xfer_bdma_iso_exception_handle:%d-%d", dwc_ep->bInterval,
                            dwc_ep->next_frame);
        }
        usb_dc_xfer_bdma_iso_start(dwc_ep);
    }
    return ESUCCESS;
}
