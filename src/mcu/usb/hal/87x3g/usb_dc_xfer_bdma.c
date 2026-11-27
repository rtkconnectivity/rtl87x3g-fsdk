#include <string.h>
#include "errno.h"
#include "section.h"
#include "dwc_otg_regs.h"
#include "usb_dc_xfer.h"
#include "usb_utils.h"
#include "core_capacity_int.h"

extern uint16_t g_otg_debug_selection;

int usb_dc_xfer_bdma_init(dwc_ep_t *dwc_ep)
{
    return ESUCCESS;
}

int usb_dc_xfer_bdma_deinit(dwc_ep_t *dwc_ep)
{
    return ESUCCESS;
}

int usb_dc_xfer_bdma_start(dwc_ep_t *dwc_ep)
{
    deptsiz_data_t deptsiz;
    depctl_data_t depctl;
    dwc_ep_t *ep = dwc_ep;
    uint8_t is_in = dwc_ep->is_in;
    T_USB_DC_XFER_PARAM *xfer_param = (T_USB_DC_XFER_PARAM *)&dwc_ep->xfer_param.non_iso;
    uint32_t xfer_len = xfer_param->remaining_len;
    int ret = ESUCCESS;

    if (is_in)
    {
        xfer_param->xfer_len = xfer_len;
        dwc_otg_dev_in_ep_regs_t *in_regs =
            REGS_DEV_IN_EPS(ep->num);
        deptsiz.d32 = DWC_READ_REG32(&(in_regs->dieptsiz));
        if (xfer_len == 0)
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
            deptsiz.b.xfersize = xfer_len;
            deptsiz.b.pktcnt = USB_UTILS_ALIGN_ROUNDUP(xfer_len, dwc_ep->maxpacket) / dwc_ep->maxpacket;
        }
        if (ep->type != DWC_OTG_EP_TYPE_ISOC)
        {
            deptsiz.b.mc = 1;
        }
        DWC_WRITE_REG32(&in_regs->dieptsiz, deptsiz.d32);
        DWC_WRITE_REG32(&(in_regs->diepdma), (uint32_t) xfer_param->buf);
        depctl.d32 = DWC_READ_REG32(&(in_regs->diepctl));
        depctl.b.cnak = 1;
        depctl.b.epena = 1;
        DWC_WRITE_REG32(&in_regs->diepctl, depctl.d32);
    }
    else
    {
        dwc_otg_dev_out_ep_regs_t *out_regs =
            REGS_DEV_OUT_EPS(ep->num);
        deptsiz.d32 = DWC_READ_REG32(&(out_regs->doeptsiz));
        /* Program the transfer size and packet count as follows:
        *
        *      pktcnt = N
        *      xfersize = N * maxpacket
        */
        if (xfer_len == 0)
        {
            /* Zero Length Packet */
            deptsiz.b.xfersize = ep->maxpacket;
            deptsiz.b.pktcnt = 1;
        }
        else
        {
            xfer_param->xfer_len = USB_UTILS_ALIGN_ROUNDUP(xfer_len, dwc_ep->maxpacket);
            deptsiz.b.pktcnt = xfer_param->xfer_len / dwc_ep->maxpacket;
        }
        deptsiz.b.xfersize = xfer_param->xfer_len;
        DWC_WRITE_REG32(&out_regs->doeptsiz, deptsiz.d32);
        DWC_WRITE_REG32(&(out_regs->doepdma), (uint32_t) xfer_param->buf);
        /* EP enable */
        depctl.d32 = DWC_READ_REG32(&(out_regs->doepctl));
        depctl.b.cnak = 1;
        depctl.b.epena = 1;
        DWC_WRITE_REG32(&out_regs->doepctl, depctl.d32);
    }
    USB_PRINT_INFO3("usb_dc_xfer_bdma_start, is in:%d, total len:%d, xfer len:%d", ep->is_in,
                    xfer_param->total_len,
                    xfer_param->xfer_len);
    return ret;
}

static int usb_dc_xfer_bdma_zlp_start(dwc_ep_t *dwc_ep)
{
    deptsiz_data_t deptsiz;
    depctl_data_t depctl;
    dwc_ep_t *ep = dwc_ep;
    uint8_t is_in = dwc_ep->is_in;
    T_USB_DC_XFER_PARAM *xfer_param = (T_USB_DC_XFER_PARAM *)&dwc_ep->xfer_param.non_iso;
    int ret = ESUCCESS;
    if (is_in)
    {
        dwc_otg_dev_in_ep_regs_t *in_regs =
            REGS_DEV_IN_EPS(ep->num);
        deptsiz.d32 = DWC_READ_REG32(&(in_regs->dieptsiz));
        deptsiz.b.xfersize = 0;
        deptsiz.b.pktcnt = 1;
        deptsiz.b.mc = 1;
        DWC_WRITE_REG32(&in_regs->dieptsiz, deptsiz.d32);
        DWC_WRITE_REG32(&(in_regs->diepdma), (uint32_t) xfer_param->buf);
        depctl.d32 = DWC_READ_REG32(&(in_regs->diepctl));
        depctl.b.cnak = 1;
        depctl.b.epena = 1;
        DWC_WRITE_REG32(&in_regs->diepctl, depctl.d32);
    }
    else
    {
        dwc_otg_dev_out_ep_regs_t *out_regs =
            REGS_DEV_OUT_EPS(ep->num);
        deptsiz.d32 = DWC_READ_REG32(&(out_regs->doeptsiz));
        deptsiz.b.xfersize = ep->maxpacket;
        deptsiz.b.pktcnt = 1;
        DWC_WRITE_REG32(&out_regs->doeptsiz, deptsiz.d32);
        DWC_WRITE_REG32(&(out_regs->doepdma), (uint32_t) xfer_param->buf);
        /* EP enable */
        depctl.d32 = DWC_READ_REG32(&(out_regs->doepctl));
        depctl.b.cnak = 1;
        depctl.b.epena = 1;
        DWC_WRITE_REG32(&out_regs->doepctl, depctl.d32);
    }
    return ret;
}

int usb_dc_xfer_bdma_stop(dwc_ep_t *dwc_ep)
{
    int ret = ESUCCESS;
    return ret;
}

int usb_dc_xfer_bdma_complete(dwc_ep_t *dwc_ep)
{
    deptsiz_data_t deptsiz = {.d32 = 0};
    dwc_ep_t *ep = dwc_ep;
    uint8_t is_in = dwc_ep->is_in;
    T_USB_DC_XFER_PARAM *xfer_param = &dwc_ep->xfer_param.non_iso;
    int is_last = 0;
    if (is_in)
    {
        dwc_otg_dev_in_ep_regs_t *in_regs =
            REGS_DEV_IN_EPS(ep->num);
        uint32_t byte_sent = 0;
        deptsiz.d32 = DWC_READ_REG32(&in_regs->dieptsiz);
        if (deptsiz.b.xfersize == 0
            && deptsiz.b.pktcnt == 0)
        {
            byte_sent = xfer_param->xfer_len;
            xfer_param->buf += byte_sent;
            xfer_param->actual_len += byte_sent;
            xfer_param->remaining_len -= byte_sent;
            if (xfer_param->remaining_len)
            {
                usb_dc_xfer_bdma_start(ep);
            }
            else if (xfer_param->sent_zlp)
            {
                /*
                    * This fragment of code should initiate 0
                    * length transfer in case if it is queued
                    * a transfer with size divisible to EPs max
                    * packet size and with usb_request zero field
                    * is set, which means that after data is transfered,
                    * it is also should be transfered
                    * a 0 length packet at the end. For Slave and
                    * Buffer DMA modes in this case SW has
                    * to initiate 2 transfers one with transfer size,
                    * and the second with 0 size. For Descriptor
                    * DMA mode SW is able to initiate a transfer,
                    * which will handle all the packets including
                    * the last  0 length.
                    */
                xfer_param->sent_zlp = 0;
                usb_dc_xfer_bdma_zlp_start(ep);
            }
            else
            {
                is_last = 1;
            }
        }
    }
    else
    {
        dwc_otg_dev_out_ep_regs_t *out_regs =
            REGS_DEV_OUT_EPS(ep->num);
        uint32_t byte_recvd = 0;
        deptsiz.d32 = 0;
        deptsiz.d32 = DWC_READ_REG32(&out_regs->doeptsiz);
        byte_recvd = xfer_param->xfer_len - deptsiz.b.xfersize;
        xfer_param->buf += byte_recvd;/** pointer to the transfer buffer */
        xfer_param->actual_len += byte_recvd; /** Number of bytes transferred. */
        xfer_param->remaining_len -= xfer_param->xfer_len;
        if (xfer_param->remaining_len)
        {
            usb_dc_xfer_bdma_start(ep);
        }
        else if (xfer_param->sent_zlp)
        {
            xfer_param->sent_zlp = 0;
            usb_dc_xfer_bdma_zlp_start(ep);
        }
        else
        {
            is_last = 1;
        }
    }
    USB_PRINT_INFO4("usb_dc_xfer_bdma_complete, is in:%d, total len:%d, xfer len:%d, remaining_len:%d",
                    ep->is_in,
                    xfer_param->total_len,
                    xfer_param->xfer_len, xfer_param->remaining_len);
    return is_last;
}

int usb_dc_xfer_bdma_ctrl_data_start(dwc_ep_t *dwc_ep)
{
    depctl_data_t depctl = {.d32 = 0};
    deptsiz0_data_t deptsiz = {.d32 = 0};
    dwc_ep_t *ep = dwc_ep;
    T_USB_DC_XFER_PARAM *xfer_param = (T_USB_DC_XFER_PARAM *)&ep->xfer_param.non_iso;
    int ret = ESUCCESS;

    if (ep->is_in)
    {
        dwc_otg_dev_in_ep_regs_t *in_regs = REGS_DEV_IN_EPS(0);

        depctl.d32 = DWC_READ_REG32(&in_regs->diepctl);
        if (depctl.b.epena)
        {
            USB_PRINT_INFO0("usb_dc_xfer_bdma_ctrl_data_start:"" ep already enable, exit");
            return ret;
        }

        if (core_capacity_dynamic_fifo_enable())
        {
            usb_dc_flush_tx_fifo(ep->tx_fifo_num);
        }
        xfer_param->xfer_len = (xfer_param->remaining_len > ep->maxpacket) ? ep->maxpacket :
                               xfer_param->remaining_len;
        deptsiz.d32 = DWC_READ_REG32(&in_regs->dieptsiz);
        if (xfer_param->xfer_len == 0)
        {
            deptsiz.b.xfersize = 0;
        }
        else
        {
            /* Program the transfer size and packet count
             *      as follows: xfersize = N * maxpacket +
             *      short_packet pktcnt = N + (short_packet
             *      exist ? 1 : 0)
             */
            deptsiz.b.xfersize = xfer_param->xfer_len;
        }
        deptsiz.b.pktcnt = 1;
        DWC_WRITE_REG32(&in_regs->dieptsiz, deptsiz.d32);
        DWC_WRITE_REG32(&(in_regs->diepdma), (uint32_t)xfer_param->buf);
        depctl.d32 = DWC_READ_REG32(&in_regs->diepctl);
        depctl.b.cnak = 1;
        depctl.b.epena = 1;
        DWC_WRITE_REG32(&in_regs->diepctl, depctl.d32);
    }
    else
    {
        dwc_otg_dev_out_ep_regs_t *out_regs = REGS_DEV_OUT_EPS(0);
        deptsiz.d32 = DWC_READ_REG32(&out_regs->doeptsiz);
        /* Program the transfer size and packet count as follows:
         *      xfersize = N * (maxpacket + 4 - (maxpacket % 4))
         *      pktcnt = N                                                                                      */
        /* Zero Length Packet */
        xfer_param->xfer_len = ep->maxpacket;
        deptsiz.b.xfersize = xfer_param->xfer_len;
        deptsiz.b.pktcnt = 1;
        deptsiz.b.supcnt = 1;
        DWC_WRITE_REG32(&out_regs->doeptsiz, deptsiz.d32);
        DWC_WRITE_REG32(&(out_regs->doepdma), (uint32_t)xfer_param->buf);
        depctl.d32 = DWC_READ_REG32(&out_regs->doepctl);
        depctl.b.cnak = 1;
        depctl.b.epena = 1;
        DWC_WRITE_REG32(&(out_regs->doepctl), depctl.d32);
    }
    USB_PRINT_INFO3("usb_dc_xfer_bdma_ctrl_data_start, is in:%d, total len:%d, xfer len:%d", ep->is_in,
                    xfer_param->total_len, xfer_param->xfer_len);
    return ret;
}

static int usb_dc_xfer_bdma_ctrl_data_continue(dwc_ep_t *dwc_ep)
{
    depctl_data_t depctl = {.d32 = 0};
    deptsiz0_data_t deptsiz = {.d32 = 0};
    dwc_ep_t *ep = dwc_ep;
    T_USB_DC_XFER_PARAM *xfer_param = (T_USB_DC_XFER_PARAM *)&ep->xfer_param.non_iso;
    int ret = ESUCCESS;
    if (ep->is_in)
    {
        dwc_otg_dev_in_ep_regs_t *in_regs = REGS_DEV_IN_EPS(0);
        deptsiz.d32 = DWC_READ_REG32(&in_regs->dieptsiz);
        xfer_param->xfer_len = (xfer_param->remaining_len > ep->maxpacket) ? ep->maxpacket :
                               xfer_param->remaining_len;
        deptsiz.b.xfersize = xfer_param->xfer_len;
        deptsiz.b.pktcnt = 1;
        DWC_WRITE_REG32(&in_regs->dieptsiz, deptsiz.d32);
        DWC_WRITE_REG32(&(in_regs->diepdma), (uint32_t)xfer_param->buf);
        depctl.d32 = DWC_READ_REG32(&in_regs->diepctl);
        depctl.b.cnak = 1;
        depctl.b.epena = 1;
        DWC_WRITE_REG32(&in_regs->diepctl, depctl.d32);
    }
    else
    {
        dwc_otg_dev_out_ep_regs_t *out_regs = REGS_DEV_OUT_EPS(0);
        deptsiz.d32 = DWC_READ_REG32(&out_regs->doeptsiz);
        /* Program the transfer size and packet count
         *      as follows: xfersize = N * maxpacket +
         *      short_packet pktcnt = N + (short_packet
         *      exist ? 1 : 0)
         */
        deptsiz.b.xfersize = ep->maxpacket;
        deptsiz.b.pktcnt = 1;
        DWC_WRITE_REG32(&out_regs->doeptsiz, deptsiz.d32);
        DWC_WRITE_REG32(&(out_regs->doepdma),
                        (uint32_t) xfer_param->buf);
        depctl.d32 = DWC_READ_REG32(&out_regs->doepctl);
        depctl.b.cnak = 1;
        depctl.b.epena = 1;
        DWC_WRITE_REG32(&out_regs->doepctl, depctl.d32);
    }
    USB_PRINT_INFO2("usb_dc_xfer_bdma_ctrl_data_continue, total len:%d, xferd len:%d",
                    xfer_param->total_len,
                    xfer_param->xfer_len);
    return ret;
}

int usb_dc_xfer_bdma_ctrl_setup_start(dwc_ep_t *dwc_ep)
{
    deptsiz0_data_t doeptsize0 = {.d32 = 0 };
    depctl_data_t doepctl = {.d32 = 0 };
    T_USB_DC_XFER_PARAM *xfer_param = (T_USB_DC_XFER_PARAM *)&dwc_ep->xfer_param.non_iso;
    int ret = ESUCCESS;

    doeptsize0.b.supcnt = 1;
    doeptsize0.b.pktcnt = 1;
    doeptsize0.b.xfersize = 8 * 3;
    DWC_WRITE_REG32(&REGS_DEV_OUT_EPS(0)->doeptsiz,
                    doeptsize0.d32);
    DWC_WRITE_REG32(&REGS_DEV_OUT_EPS(0)->doepdma, (uint32_t)(xfer_param->buf));

    doepctl.d32 = 0;
    doepctl.b.epena = 1;
    DWC_MODIFY_REG32(&REGS_DEV_OUT_EPS(0)->doepctl, 0, doepctl.d32);
    return ret;
}

int usb_dc_xfer_bdma_ctrl_data_complete(dwc_ep_t *dwc_ep)
{
    uint8_t is_in = dwc_ep->is_in;
    deptsiz0_data_t deptsiz = {.d32 = 0};
    uint32_t byte_xferd = 0;
    T_USB_DC_XFER_PARAM *xfer_param = (T_USB_DC_XFER_PARAM *)&dwc_ep->xfer_param.non_iso;
    int is_last = 0;

    if (is_in)
    {
        dwc_otg_dev_in_ep_regs_t *in_regs = REGS_DEV_IN_EPS(0);
        deptsiz.d32 = DWC_READ_REG32(&in_regs->dieptsiz);
        byte_xferd = xfer_param->xfer_len - deptsiz.b.xfersize;
    }
    else
    {
        dwc_otg_dev_out_ep_regs_t *out_regs = REGS_DEV_OUT_EPS(0);
        deptsiz.d32 = DWC_READ_REG32(&out_regs->doeptsiz);
        byte_xferd = dwc_ep->maxpacket - deptsiz.b.xfersize;
    }
    xfer_param->remaining_len -= byte_xferd;
    xfer_param->actual_len += byte_xferd;
    xfer_param->buf += byte_xferd;
    USB_PRINT_INFO5("usb_dc_xfer_bdma_ctrl_data_complete, xfer len:%d, actual xfer len:%d, total xferd len:%d,\
    total len:%d, zlp:%d", xfer_param->xfer_len, byte_xferd, xfer_param->actual_len,
                    xfer_param->total_len,
                    xfer_param->sent_zlp);
    if (xfer_param->actual_len < xfer_param->total_len)
    {
        usb_dc_xfer_bdma_ctrl_data_continue(dwc_ep);
    }
    else if (xfer_param->sent_zlp)
    {
        usb_dc_xfer_bdma_ctrl_data_continue(dwc_ep);
        xfer_param->sent_zlp = 0;
    }
    else
    {
        is_last = 1;
    }
    return is_last;
}

int usb_dc_xfer_bdma_exception_handle(dwc_ep_t *dwc_ep)
{
    return ESUCCESS;
}

