#include <string.h>
#include "errno.h"
#include "section.h"
#include "dwc_otg_regs.h"
#include "usb_dc_xfer.h"
#include "usb_spec20.h"
#include "usb_dbg.h"
#include "usb_utils.h"
#include "core_capacity_int.h"
#include "cpu_setting.h"

extern uint16_t g_otg_debug_selection;

#define DDMA_MAX_XFER_LEN   (65535)
#define DDMA_MAX_DESC_CNT   (8)

#define GET_DMA_DESC(ep)   (((T_USB_DC_XFER_DDMA_PARAM*)ep->xfer_param.non_iso.priv)->dma_desc)
#define GET_DMA_DESC_CNT(ep)   (((T_USB_DC_XFER_DDMA_PARAM*)ep->xfer_param.non_iso.priv)->cnt)

USB_USER_SPEC_SECTION
static bool intr_out_ep_with_unaligned_mps(dwc_ep_t *ep)
{
    return ((!ep->is_in) && (ep->type == DWC_OTG_EP_TYPE_INTR) && (ep->maxpacket % 4));
}

USB_USER_SPEC_SECTION
static uint32_t get_max_xfer_len(dwc_ep_t *ep)
{
    uint32_t max_xfer_len = 0;
    if (intr_out_ep_with_unaligned_mps(ep))
    {
        max_xfer_len = ep->maxpacket;
    }
    else
    {
        max_xfer_len = USB_UTILS_ALIGN_ROUNDDOWN(DDMA_MAX_XFER_LEN, ep->maxpacket);
    }

    return max_xfer_len;
}
/**
 * This function initializes dma descriptor chain.
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param ep The EP to start the transfer on.
 */
USB_USER_SPEC_SECTION
static void usb_dc_init_dma_desc_chain(dwc_ep_t *ep)
{
    dwc_otg_dev_dma_desc_t *dma_desc =  GET_DMA_DESC(ep);
    uint32_t offset = 0;
    uint8_t desc_cnt = GET_DMA_DESC_CNT(ep);
    T_USB_DC_XFER_PARAM *xfer_param = (T_USB_DC_XFER_PARAM *)&ep->xfer_param.non_iso;
    int i;
    unsigned maxxfer_local =  get_max_xfer_len(ep);
    uint32_t xfer_est = xfer_param->remaining_len;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_CIL);

    if (dbg)
    {
        USB_PRINT_TRACE5("usb_dc_init_dma_desc_chain, desc_cnt = 0x%d, ep->desc_addr = 0x%x, maxxfer_local = 0x%x, ep->maxpacket = %x, xfer_est = 0x%x",
                         desc_cnt, dma_desc, maxxfer_local, ep->maxpacket, xfer_est);
    }

    offset = 0;
    for (i = 0; i < desc_cnt; ++i)
    {
        /** DMA Descriptor Setup */
        if (xfer_est > maxxfer_local)
        {
            dma_desc->status.b.bs = BS_HOST_BUSY;
            dma_desc->status.b.l = 0;
            dma_desc->status.b.ioc = 0;
            dma_desc->status.b.sp = 0;
            if (ep->is_in)
            {
                dma_desc->status.b.bytes = maxxfer_local;
            }
            else
            {
                dma_desc->status.b.bytes = USB_UTILS_ALIGN_ROUNDUP(maxxfer_local, 4);
            }
            dma_desc->buf = (uint32_t)(xfer_param->buf + offset);
            dma_desc->status.b.sts = 0;
            dma_desc->status.b.bs = BS_HOST_READY;
            xfer_est -= maxxfer_local;
            offset += maxxfer_local;
        }
        else
        {
            dma_desc->status.b.bs = BS_HOST_BUSY;
            dma_desc->status.b.l = 1;
            dma_desc->status.b.ioc = 1;
            if (ep->is_in)
            {
                dma_desc->status.b.sp =
                    (xfer_est %
                     ep->maxpacket) ? 1 : ((xfer_param->sent_zlp) ? 1 : 0);
                dma_desc->status.b.bytes = xfer_est;
            }
            else
            {
                dma_desc->status.b.bytes = USB_UTILS_ALIGN_ROUNDUP(xfer_est, 4);;
            }
            dma_desc->buf = (uint32_t)(xfer_param->buf + offset);
            dma_desc->status.b.sts = 0;
            dma_desc->status.b.bs = BS_HOST_READY;
        }
        dma_desc++;
    }
}

int usb_dc_xfer_ddma_init(dwc_ep_t *dwc_ep)
{
    uint8_t ep_type = dwc_ep->type;
    T_USB_DC_XFER_DDMA_PARAM *ddma_param = NULL;
    uint8_t desc_cnt = 0;
    int ret = ESUCCESS;
    if (ep_type != USB_EP_TYPE_ISOC)
    {
        if (intr_out_ep_with_unaligned_mps(dwc_ep))
        {
            desc_cnt = DDMA_MAX_DESC_CNT;
        }
        else
        {
            desc_cnt = 1;
        }
        uint32_t size = sizeof(T_USB_DC_XFER_DDMA_PARAM) + desc_cnt * sizeof(dwc_otg_dev_dma_desc_t);
        ddma_param = pkt_ram_alloc(size);
        if (!ddma_param)
        {
            ret = -ENOMEM;
            return ret;
        }
        memset(ddma_param, 0, size);
        ddma_param->cnt = desc_cnt;
        dwc_ep->xfer_param.non_iso.priv = ddma_param;
        dwc_ep->xfer_nuke = usb_dc_xfer_ddma_deinit;
    }
    return ret;
}

int usb_dc_xfer_ddma_deinit(dwc_ep_t *dwc_ep)
{
    uint8_t ep_type = dwc_ep->type;
    T_USB_DC_XFER_DDMA_PARAM *ddma_param = (T_USB_DC_XFER_DDMA_PARAM *)dwc_ep->xfer_param.non_iso.priv;
    int ret = ESUCCESS;
    if (ep_type != USB_EP_TYPE_ISOC)
    {
        dwc_ep->xfer_nuke = NULL;
        if (ddma_param)
        {
            pkt_ram_free(ddma_param);
            dwc_ep->xfer_param.non_iso.priv = NULL;
        }
    }
    return ret;
}

USB_USER_SPEC_SECTION
int usb_dc_xfer_ddma_start(dwc_ep_t *dwc_ep)
{
    depctl_data_t depctl;
    dwc_otg_dev_dma_desc_t *dma_desc = GET_DMA_DESC(dwc_ep);
    uint8_t desc_cnt = GET_DMA_DESC_CNT(dwc_ep);
    T_USB_DC_XFER_PARAM *xfer_param = (T_USB_DC_XFER_PARAM *)&dwc_ep->xfer_param.non_iso;
    int ret = 0;

    if (intr_out_ep_with_unaligned_mps(dwc_ep))
    {
        uint32_t max_xfer_len = get_max_xfer_len(dwc_ep);
        xfer_param->xfer_len = (desc_cnt * max_xfer_len) > xfer_param->remaining_len ? \
                               xfer_param->remaining_len : (desc_cnt * max_xfer_len);
    }
    else
    {
        xfer_param->xfer_len = xfer_param->remaining_len;
    }

    usb_dc_init_dma_desc_chain(dwc_ep);

    if (dwc_ep->is_in)
    {
        dwc_otg_dev_in_ep_regs_t *in_regs = REGS_DEV_IN_EPS(dwc_ep->num);
        DWC_WRITE_REG32(&in_regs->diepdma, dma_desc);
        __DSB();
        depctl.d32 = DWC_READ_REG32(&(in_regs->diepctl));
        depctl.b.cnak = 1;
        depctl.b.epena = 1;
        DWC_WRITE_REG32(&in_regs->diepctl, depctl.d32);
    }
    else
    {
        dwc_otg_dev_out_ep_regs_t *out_regs =
            REGS_DEV_OUT_EPS(dwc_ep->num);
        DWC_WRITE_REG32(&out_regs->doepdma, dma_desc);
        __DSB();
        depctl.d32 = DWC_READ_REG32(&(out_regs->doepctl));
        depctl.b.cnak = 1;
        depctl.b.epena = 1;
        DWC_WRITE_REG32(&out_regs->doepctl, depctl.d32);
    }
    if (ret)
    {
        USB_PRINT_INFO1("usb_dc_xfer_ddma_start, ret:%d", ret);
    }
    return ret;
}

int usb_dc_xfer_ddma_stop(dwc_ep_t *dwc_ep)
{
    int ret = ESUCCESS;
    return ret;
}

USB_USER_SPEC_SECTION
int usb_dc_xfer_ddma_complete(dwc_ep_t *dwc_ep)
{
    dev_dma_desc_sts_t desc_sts = { 0 };
    dwc_otg_dev_dma_desc_t *dma_desc = GET_DMA_DESC(dwc_ep);
    T_USB_DC_XFER_PARAM *xfer_param = &dwc_ep->xfer_param.non_iso;
    uint8_t desc_cnt = GET_DMA_DESC_CNT(dwc_ep);
    int is_last = 0;
    bool is_in = dwc_ep->is_in;
    uint32_t remaining_byte = 0;
    uint32_t i = 0;
    bool intr_oep_with_unaligned_mps = intr_out_ep_with_unaligned_mps(dwc_ep);

    xfer_param->sent_zlp = 0;

    for (i = 0; i < desc_cnt; ++i)
    {
        desc_sts = dma_desc->status;
        if (intr_oep_with_unaligned_mps)
        {
            if (desc_sts.b.sp)
            {
                remaining_byte += (desc_sts.b.bytes + dwc_ep->maxpacket -
                                   USB_UTILS_ALIGN_ROUNDUP(dwc_ep->maxpacket, 4));
            }
        }
        else
        {
            remaining_byte += desc_sts.b.bytes;
        }
        dma_desc++;
    }

    if (is_in)
    {
        if (remaining_byte == 0)
        {
            xfer_param->actual_len = xfer_param->xfer_len;
            is_last = 1;
        }
        else
        {
            USB_PRINT_WARN0("usb_dc_xfer_ddma_complete:"" Incomplete transfer");
        }
    }
    else
    {
        // bulk or intrrupt
        /* bulk/interrupt out donot NAK automatically even when ep is disabled in ddma mode
        set nak firstly in  xfercompl interrupt, nak will be cleared when ep is enabled again
        This is only a workaround
        */
        depctl_data_t depctl = {.d32 = 0 };
        depctl.b.snak = 1;
        DWC_MODIFY_REG32(&REGS_DEV_OUT_EPS(dwc_ep->num)->doepctl, 0, depctl.d32);
        if (intr_oep_with_unaligned_mps && (remaining_byte == 0))
        {
            xfer_param->remaining_len -= xfer_param->xfer_len;
            xfer_param->actual_len += xfer_param->xfer_len;
            if (xfer_param->remaining_len)
            {
                usb_dc_xfer_ddma_start(dwc_ep);
            }
            else
            {
                is_last = 1;
            }
        }
        else
        {
            xfer_param->actual_len = xfer_param->xfer_len - remaining_byte;
            is_last = 1;
        }
    }
    return is_last;
}

int usb_dc_xfer_ddma_ctrl_data_start(dwc_ep_t *dwc_ep)
{
    depctl_data_t depctl = {.d32 = 0};
    dwc_otg_dev_dma_desc_t *dma_desc = NULL;
    dwc_ep_t *ep = dwc_ep;
    T_USB_DC *udc = ((T_USB_DC_EP *)USB_UTILS_CONTAINER_OF(ep, T_USB_DC_EP, dwc_ep))->pcd;
    T_USB_DC_XFER_PARAM *xfer_param = (T_USB_DC_XFER_PARAM *)&ep->xfer_param.non_iso;
    int ret = ESUCCESS;

    if (ep->is_in)
    {
        xfer_param->xfer_len = (xfer_param->remaining_len > ep->maxpacket) ? ep->maxpacket :
                               xfer_param->remaining_len;
        dwc_otg_dev_in_ep_regs_t *in_regs = REGS_DEV_IN_EPS(0);

        depctl.d32 = DWC_READ_REG32(&in_regs->diepctl);
        if (depctl.b.epena)
        {
            USB_PRINT_INFO0("usb_dc_xfer_ddma_ctrl_data_start:"" ep already enable, exit");
            return ret;
        }

        if (core_capacity_dynamic_fifo_enable())
        {
            usb_dc_flush_tx_fifo(ep->tx_fifo_num);
        }
        dma_desc = udc->in_desc_addr;
        dma_desc->status.d32 = 0;
        /** DMA Descriptor Setup */
        dma_desc->status.b.bs = BS_HOST_BUSY;
        dma_desc->status.b.l = 1;
        dma_desc->status.b.ioc = 1;
        dma_desc->status.b.sp =
            (xfer_param->xfer_len == ep->maxpacket) ? 0 : 1;
        dma_desc->status.b.bytes = xfer_param->xfer_len;
        dma_desc->buf = (uint32_t)(xfer_param->buf);
        dma_desc->status.b.sts = 0;
        dma_desc->status.b.sr = 0;
        dma_desc->status.b.bs = BS_HOST_READY;
        /** DIEPDMA0 Register write */
        DWC_WRITE_REG32(&in_regs->diepdma, dma_desc);
        __DSB();
        depctl.d32 = DWC_READ_REG32(&in_regs->diepctl);
        depctl.b.cnak = 1;
        depctl.b.epena = 1;
        DWC_WRITE_REG32(&in_regs->diepctl, depctl.d32);
    }
    else
    {
        xfer_param->xfer_len = ep->maxpacket;
        dwc_otg_dev_out_ep_regs_t *out_regs = REGS_DEV_OUT_EPS(0);
        dma_desc = udc->out_desc_addr;
        dma_desc->status.d32 = 0;
        /** DMA Descriptor Setup */
        dma_desc->status.b.bs = BS_HOST_BUSY;
        dma_desc->status.b.mtrf = 0;
        dma_desc->status.b.sr = 0;
        dma_desc->status.b.l = 1;
        dma_desc->status.b.ioc = 1;
        dma_desc->status.b.bytes = xfer_param->xfer_len;
        dma_desc->buf = (uint32_t)(xfer_param->buf);
        dma_desc->status.b.sts = 0;
        dma_desc->status.b.bs = BS_HOST_READY;
        DWC_WRITE_REG32(&out_regs->doepdma, dma_desc);
        __DSB();
        depctl.d32 = DWC_READ_REG32(&out_regs->doepctl);
        depctl.b.cnak = 1;
        depctl.b.epena = 1;
        DWC_WRITE_REG32(&(out_regs->doepctl), depctl.d32);
    }
    USB_PRINT_INFO4("usb_dc_xfer_ddma_ctrl_data_start, xfer_param:0x%x, is in:%d, total len:%d, xfer len:%d",
                    xfer_param, ep->is_in,
                    xfer_param->total_len, xfer_param->xfer_len);
    return ret;
}

static int usb_dc_xfer_ddma_ctrl_data_continue(dwc_ep_t *dwc_ep)
{
    depctl_data_t depctl = {.d32 = 0};
    dwc_otg_dev_dma_desc_t *dma_desc = NULL;
    dwc_ep_t *ep = dwc_ep;
    T_USB_DC *udc = ((T_USB_DC_EP *)USB_UTILS_CONTAINER_OF(ep, T_USB_DC_EP, dwc_ep))->pcd;
    T_USB_DC_XFER_PARAM *xfer_param = (T_USB_DC_XFER_PARAM *)&ep->xfer_param.non_iso;
    int ret = ESUCCESS;
    if (ep->is_in)
    {
        dwc_otg_dev_in_ep_regs_t *in_regs = REGS_DEV_IN_EPS(0);
        xfer_param->xfer_len = (xfer_param->remaining_len > ep->maxpacket) ? ep->maxpacket :
                               xfer_param->remaining_len;
        dma_desc = udc->in_desc_addr;
        /** DMA Descriptor Setup */
        dma_desc->status.b.bs = BS_HOST_BUSY;
        dma_desc->status.b.l = 1;
        dma_desc->status.b.ioc = 1;
        dma_desc->status.b.sp =
            (xfer_param->xfer_len == ep->maxpacket) ? 0 : 1;
        dma_desc->status.b.bytes = xfer_param->xfer_len;
        dma_desc->buf = (uint32_t)(xfer_param->buf);
        dma_desc->status.b.sts = 0;
        dma_desc->status.b.bs = BS_HOST_READY;
        /** DIEPDMA0 Register write */
        DWC_WRITE_REG32(&in_regs->diepdma, dma_desc);
        __DSB();
        depctl.d32 = DWC_READ_REG32(&in_regs->diepctl);
        depctl.b.cnak = 1;
        depctl.b.epena = 1;
        DWC_WRITE_REG32(&in_regs->diepctl, depctl.d32);
    }
    else
    {
        dwc_otg_dev_out_ep_regs_t *out_regs = REGS_DEV_OUT_EPS(0);
        depctl.d32 = DWC_READ_REG32(&out_regs->doepctl);
        dma_desc = udc->out_desc_addr;
        /** DMA Descriptor Setup */
        dma_desc->status.b.bs = BS_HOST_BUSY;
        dma_desc->status.b.l = 1;
        dma_desc->status.b.ioc = 1;
        dma_desc->status.b.bytes = ep->maxpacket;
        dma_desc->buf = (uint32_t)(xfer_param->buf);
        dma_desc->status.b.sts = 0;
        dma_desc->status.b.bs = BS_HOST_READY;
        /** DOEPDMA0 Register write */
        DWC_WRITE_REG32(&out_regs->doepdma, dma_desc);
        __DSB();
        depctl.b.cnak = 1;
        depctl.b.epena = 1;
        DWC_WRITE_REG32(&out_regs->doepctl, depctl.d32);
    }
    USB_PRINT_INFO2("usb_dc_xfer_ddma_ctrl_data_continue, total len:%d, xferd len:%d",
                    xfer_param->total_len,
                    xfer_param->xfer_len);
    return ret;
}

int usb_dc_xfer_ddma_ctrl_data_complete(dwc_ep_t *dwc_ep)
{
    uint8_t is_in = dwc_ep->is_in;
    dev_dma_desc_sts_t desc_sts = {.d32 = 0};
    uint32_t byte_xferd = 0;
    T_USB_DC_XFER_PARAM *xfer_param = (T_USB_DC_XFER_PARAM *)&dwc_ep->xfer_param.non_iso;
    T_USB_DC *udc = ((T_USB_DC_EP *)USB_UTILS_CONTAINER_OF(dwc_ep, T_USB_DC_EP, dwc_ep))->pcd;
    int is_last = 0;

    if (is_in)
    {
        desc_sts = udc->in_desc_addr->status;
        byte_xferd = xfer_param->xfer_len - desc_sts.b.bytes;
    }
    else
    {
        desc_sts = udc->out_desc_addr->status;
        byte_xferd = dwc_ep->maxpacket - desc_sts.b.bytes;
    }
    xfer_param->remaining_len -= byte_xferd;
    xfer_param->actual_len += byte_xferd;
    xfer_param->buf += byte_xferd;
    USB_PRINT_INFO5("usb_dc_xfer_ddma_ctrl_data_complete, xfer len:%d, actual xfer len:%d, total xferd len:%d,\
    total len:%d, zlp:%d", xfer_param->xfer_len, byte_xferd, xfer_param->actual_len,
                    xfer_param->total_len,
                    xfer_param->sent_zlp);
    if (xfer_param->actual_len < xfer_param->total_len)
    {
        usb_dc_xfer_ddma_ctrl_data_continue(dwc_ep);
    }
    else if (xfer_param->sent_zlp)
    {
        usb_dc_xfer_ddma_ctrl_data_continue(dwc_ep);
        xfer_param->sent_zlp = 0;
    }
    else
    {
        is_last = 1;
    }
    return is_last;
}

int usb_dc_xfer_ddma_ctrl_setup_start(dwc_ep_t *dwc_ep)
{
    dwc_otg_dev_dma_desc_t *dma_desc;
    depctl_data_t doepctl = {.d32 = 0 };
    T_USB_DC_XFER_PARAM *xfer_param = (T_USB_DC_XFER_PARAM *)&dwc_ep->xfer_param.non_iso;
    T_USB_DC *udc = ((T_USB_DC_EP *)USB_UTILS_CONTAINER_OF(dwc_ep, T_USB_DC_EP, dwc_ep))->pcd;
    int ret = ESUCCESS;

    udc->setup_desc_index = (udc->setup_desc_index + 1) & 1;
    dma_desc = udc->setup_desc_addr[udc->setup_desc_index];
    dma_desc->status.d32 = 0;
    dma_desc->status.b.bs = BS_HOST_BUSY;

    dma_desc->status.b.sr = 0;
    dma_desc->status.b.mtrf = 0;
    dma_desc->status.b.l = 1;
    dma_desc->status.b.ioc = 1;
    dma_desc->status.b.bytes = dwc_ep->maxpacket;
    dma_desc->buf = (uint32_t)(xfer_param->buf);
    dma_desc->status.b.sts = 0;
    dma_desc->status.b.bs = BS_HOST_READY;
    DWC_WRITE_REG32(&REGS_DEV_OUT_EPS(0)->doepdma, dma_desc);
    __DSB();
    doepctl.d32 = 0;
    doepctl.b.epena = 1;
    DWC_MODIFY_REG32(&REGS_DEV_OUT_EPS(0)->doepctl, 0, doepctl.d32);
    return ret;
}

int usb_dc_xfer_ddma_exception_handle(dwc_ep_t *dwc_ep)
{
    volatile uint32_t *addr;
    depctl_data_t depctl = {.d32 = 0 };
    dev_dma_desc_sts_t sts = {.d32 = 0 };
    uint8_t desc_cnt = GET_DMA_DESC_CNT(dwc_ep);
    dwc_otg_dev_dma_desc_t *dma_desc = GET_DMA_DESC(dwc_ep);
    volatile uint32_t *dma_reg;
    int i, start;
    T_USB_DC_XFER_EXCEPTION exception = dwc_ep->xfer_exception;

    if (exception == USB_DC_XFER_EXCEPTION_BNA)
    {
        if (!desc_cnt)
            USB_PRINT_WARN3("usb_dc_xfer_ddma_incomplete:"" Ep%d-%d Descriptor count = %d ",
                            dwc_ep->num,
                            dwc_ep->is_in, desc_cnt);
        if (core_capacity_cont_on_bna() && !dwc_ep->is_in
            && dwc_ep->type != DWC_OTG_EP_TYPE_CONTROL)
        {
            uint32_t doepdma;
            dwc_otg_dev_out_ep_regs_t *out_regs =
                REGS_DEV_OUT_EPS(dwc_ep->num);
            doepdma = DWC_READ_REG32(&(out_regs->doepdma));
            start = (doepdma - (uint32_t)dma_desc) / sizeof(dwc_otg_dev_dma_desc_t);
            dma_desc = &(dma_desc[start]);
        }
        else
        {
            start = 0;
            if (dwc_ep->num == 0)
            {
                T_USB_DC *udc = ((T_USB_DC_EP *)USB_UTILS_CONTAINER_OF(dwc_ep, T_USB_DC_EP, dwc_ep))->pcd;
                dma_desc = (dwc_otg_dev_dma_desc_t *)((dwc_ep->is_in) ? udc->in_desc_addr : udc->out_desc_addr);
                desc_cnt = 1;
            }
            else
            {
                dma_desc = GET_DMA_DESC(dwc_ep);
            }

        }


        for (i = start; i < desc_cnt; ++i)
        {
            sts.d32 = (dma_desc + i)->status.d32;
            sts.b.bs = BS_HOST_READY;
            (dma_desc + i)->status.d32 = sts.d32;
        }

        if (dwc_ep->is_in == 0)
        {
            addr =
                &REGS_DEV_OUT_EPS(dwc_ep->num)->doepctl;
            dma_reg = &REGS_DEV_OUT_EPS(dwc_ep->num)->doepdma;

        }
        else
        {
            addr =
                &REGS_DEV_IN_EPS(dwc_ep->num)->diepctl;
            dma_reg = &REGS_DEV_IN_EPS(dwc_ep->num)->diepdma;
        }
        DWC_WRITE_REG32(dma_reg, (uint32_t)dma_desc);
        __DSB();
        depctl.b.epena = 1;
        depctl.b.cnak = 1;
        DWC_MODIFY_REG32(addr, 0, depctl.d32);
    }

    return 0;
}
