#include <string.h>
#include "usb_spec20.h"
#include "usb_errno.h"
#include "usb_hc.h"
#include "usb_hc_xfer.h"
#include "usb_hc_iso.h"
#include "usb_utils.h"
#include "core_capacity.h"

#include "usb_rtk_power_seq.h"
#include "section.h"


#define USB_HC_MAX_PACKET_CNT       (15)
#define USB_HC_MAX_XFER_SIZE        (65535)
#define USB_HC_SETUP_PKT_SIZE       (8)
static int fail_line = 0;

#define ISR_ENTER_HOOK(hooks, ret)   \
    {   \
        if(hooks && hooks->enter)    \
            ret = hooks->enter();         \
    }

#define ISR_EXIT_HOOK(hooks, ret)   \
    {   \
        if(hooks && hooks->exit)    \
            ret = hooks->exit();         \
    }

#define ISR_HANDLER_HOOK(hooks, irq, param, ret)   \
    {   \
        if(hooks && hooks->handler)    \
            ret = hooks->handler(irq, param);         \
    }

int usb_hc_channel_n_intr_handle(T_USB_HC_CHANNEL *chnl, uint8_t chnl_num);

T_USB_HC_CHANNEL *usb_hc_channel_alloc(T_USB_HC *hcd)
{
    T_USB_HC_CHANNEL *chs_all = hcd->channels;
    T_USB_HC_CHANNEL *chnl = NULL;

    for (uint8_t i = 0; i < USB_HC_CHANNEL_MAX; i++)
    {
        USB_PRINT_INFO5("usb_hc_channel_alloc:%d, %d, 0x%x, 0x%x, 0x%x", i, chs_all[i].status, hcd, chs_all,
                        &chs_all[i]);
        if (chs_all[i].status == USB_HC_CH_STATUS_IDLE)
        {
            chnl = &chs_all[i];
            chnl->status = USB_HC_CH_STATUS_ALLOCATED;
            chnl->hc = hcd;
            USB_HC_XFER_DO_INIT(chnl);
            break;
        }
    }

    return chnl;
}

int usb_hc_channel_free(T_USB_HC_CHANNEL *chnl)
{
    if (chnl == NULL)
    {
        return -ENOENT;
    }

    /* Guard against double-free / re-entrancy: if already IDLE (freed, or the
     * inline complete callback below recursed back into this function) return
     * immediately. Set IDLE up-front so a recursive call bails here, and so a
     * stray new submit from the callback hits usb_hc_xfer_start's -EPERM. */
    if (chnl->status == USB_HC_CH_STATUS_IDLE)
    {
        return 0;
    }
    chnl->status = USB_HC_CH_STATUS_IDLE;

    /* Terminate any in-flight request on this channel with -ESHUTDOWN, so a
     * blocked synchronous caller is woken. Must complete INLINE: this runs in
     * task context (unmount/pipe_free) and the urb is freed right after this
     * returns; usb_hc_xfer_done's complete_in_isr==0 path would defer via a
     * message referencing the soon-freed urb -> use-after-free. */
    if (chnl->xfer_type == USB_EP_TYPE_ISOC)
    {
        if (chnl->cur_iso_req)
        {
            usb_hc_iso_xfer_stop(chnl, chnl->cur_iso_req);
        }
    }
    else if (chnl->cur_req && chnl->cur_req->urb.complete)
    {
        T_USB_HC_REQUEST *req = chnl->cur_req;
        chnl->cur_req = NULL;                      /* clear before complete (recursion safety) */
        req->urb.status = -ESHUTDOWN;
        req->urb.actual = chnl->xfer_param.actual_len;
        req->urb.complete(&req->urb);
    }

    /* Deinitialize transfer layer (idempotent: no-op when priv already NULL) */
    USB_HC_XFER_DO_DEINIT(chnl);

    return 0;
}

int usb_hc_channel_init(T_USB_HC_CHANNEL *chnl)
{
    uint32_t intr_enable;
    hcintmsk_data_t hc_intr_mask = {.d32 = 0};
    hcint_data_t hc_intr =  {.d32 = 0xffffffff};
    gintmsk_data_t gintmsk = {.d32 = 0 };
    hcchar_data_t hcchar;
    hcsplt_data_t hcsplt;
    uint8_t chnl_num = chnl->info.num;
    dwc_otg_hc_regs_t *hc_regs = REGS_HOST_CHANNELS(chnl_num);

    USB_PRINT_INFO2("usb_hc_channel_init:0x%x, 0x%x", chnl_num, hc_regs);

    chnl->xfer_type = chnl->info.ep.b.type;
    if (chnl->info.ep.b.type == USB_EP_TYPE_CONTROL)
    {
        chnl->info.data_toggle = USB_PID_SETUP;
    }
    else
    {
        chnl->info.data_toggle = USB_PID_DATA0;
    }
    hc_intr.b.reserved14_31 = 0;
    DWC_WRITE_REG32(&hc_regs->hcint, hc_intr.d32);

    hc_intr_mask.b.chhltd = 1;
    if (core_capacity_dma_mode_get() != DMA_MODE_NA)
    {
        if (core_capacity_dma_mode_get() == DMA_MODE_BUFFER)
        {
            hc_intr_mask.b.ahberr = 1;
        }
        else
        {
            if (chnl->info.ep.b.type == USB_EP_TYPE_ISOC)
            {
                hc_intr_mask.b.xfercompl = 1;
                hc_intr_mask.b.bna = 1;
            }
        }
    }
    DWC_WRITE_REG32(&hc_regs->hcintmsk, hc_intr_mask.d32);

    intr_enable = (1 << chnl_num);
    DWC_MODIFY_REG32(&REGS_HOST_GLOBAL->haintmsk, 0, intr_enable);

    gintmsk.b.hcintr = 1;
    DWC_MODIFY_REG32(&REGS_CORE_GLOBAL->gintmsk, 0, gintmsk.d32);

    hcchar.d32 = 0;
    hcchar.b.devaddr = chnl->info.dev_addr;
    hcchar.b.epnum = chnl->info.ep.b.num;
    hcchar.b.epdir = chnl->info.ep.b.is_in;
    hcchar.b.lspddev = 0;
    hcchar.b.eptype = chnl->info.ep.b.type;
    hcchar.b.mps = chnl->info.ep.b.mps;

    DWC_WRITE_REG32(&REGS_HOST_CHANNELS(chnl_num)->hcchar, hcchar.d32);

    hcsplt.d32 = 0;
    if (chnl->info.split.b.enable)
    {
        hcsplt.b.compsplt = chnl->info.split.b.complete_split;
        hcsplt.b.xactpos = chnl->info.split.b.xact_pos;
        hcsplt.b.hubaddr = chnl->info.split.b.hub_addr;
        hcsplt.b.prtaddr = chnl->info.split.b.port_addr;
    }
    DWC_WRITE_REG32(&REGS_HOST_CHANNELS(chnl_num)->hcsplt, hcsplt.d32);
    if (chnl->info.ep.b.type == USB_EP_TYPE_ISOC)
    {
        // hcsplt.b.xactpos = DWC_HCSPLIT_XACTPOS_ALL;
        chnl->intr_handler = usb_hc_iso_channel_n_intr_handle;
    }
    else
    {
        chnl->xfer_param.max_xfer_len = USB_HC_MAX_XFER_SIZE;
        chnl->intr_handler = usb_hc_channel_n_intr_handle;
    }

    chnl->status = USB_HC_CH_STATUS_INITED;
    return 0;
}

int usb_hc_channel_halt(T_USB_HC_CHANNEL *chnl)
{
    chnl->cur_req = NULL;
    chnl->status = USB_HC_CH_STATUS_HALTED;

    return 0;
}

static void usbb_hc_xfer_param_init(T_USB_HC_XFER_PARAM *xfer_param, T_USB_HC_REQUEST *req)
{
    xfer_param->actual_len = 0;
    xfer_param->total_len = req->urb.length;
    xfer_param->xfer_len = req->urb.length;
    xfer_param->remaining_len = req->urb.length;
    xfer_param->buf = req->urb.buf;
    // DBG_DIRECT("usbb_hc_xfer_param_init:total_len(%d)-xfer_len(%d)-remaining_len(%d)-buf(0x%x)",
    //            xfer_param->total_len, xfer_param->xfer_len, xfer_param->remaining_len, xfer_param->buf);
}

static void usb_hc_data_toggle_save(T_USB_HC_CHANNEL *chnl, uint8_t chnl_num)
{
    dwc_otg_hc_regs_t *hc_reg = REGS_HOST_CHANNELS(chnl_num);
    hctsiz_data_t hctsiz = {.d32 = DWC_READ_REG32(&hc_reg->hctsiz)};
    USB_PRINT_INFO2("usb_hc_data_toggle_save pre:%d, cur:%d", chnl->info.data_toggle, hctsiz.b.pid);
    chnl->info.data_toggle = hctsiz.b.pid;
}

uint32_t usb_hc_read_hprt0(void)
{
    hprt0_data_t hprt0;

    hprt0.d32 = DWC_READ_REG32(REG_HOST_PORT0);
    hprt0.b.prtena = 0;
    hprt0.b.prtconndet = 0;
    hprt0.b.prtenchng = 0;
    hprt0.b.prtovrcurrchng = 0;

    return hprt0.d32;
}

int usb_hc_xfer_start(T_USB_HC_CHANNEL *chnl, T_USB_HC_REQUEST *req)
{
    uint8_t chnl_num = chnl->info.num;
    dwc_otg_hc_regs_t *hc_regs = REGS_HOST_CHANNELS(chnl_num);
    uint8_t dma_mode = core_capacity_dma_mode_get();
    T_USB_HC *hcd = (T_USB_HC *)chnl->hc;
    int ret = 0;

    if ((chnl->status != USB_HC_CH_STATUS_INITED && chnl->status != USB_HC_CH_STATUS_HALTED) ||
        (hcd->status.b.port_connected == 0))
    {
        USB_PRINT_ERROR3("usb_hc_xfer_start:0x%x-0x%x-%d", chnl, chnl->status,
                         hcd->status.b.port_connected);
        ret = -EPERM;
        fail_line = __LINE__;
        return ret;
    }

    chnl->cur_req = req;

    usbb_hc_xfer_param_init(&chnl->xfer_param, req);

    /* Delegate to transfer layer */
    ret = USB_HC_XFER_DO_START(chnl, req);
    if (ret != 0)
    {
        USB_PRINT_ERROR2("usb_hc_xfer_start: xfer layer failed, ret=%d, line=%d", ret, __LINE__);
        return ret;
    }

    USB_PRINT_INFO2("usb_hc_xfer_start:0x%x-0x%x", DWC_READ_REG32(&hc_regs->hcintmsk),
                    DWC_READ_REG32(&REGS_HOST_GLOBAL->haintmsk));

    return ret;
}

// static bool usb_hc_xfer_complete(T_USB_HC_CHANNEL *chnl)
// {
//     return (chnl->xfer_param.remaining_len == 0);
// }

int usb_hc_xfer_continue(T_USB_HC_CHANNEL *chnl)
{
    /* Delegate to transfer layer */
    return USB_HC_XFER_DO_CONTINUE(chnl);
}

int usb_hc_xfer_done(T_USB_HC_CHANNEL *chnl, int status)
{
    T_USB_HC_REQUEST *cur_req = chnl->cur_req;
    T_USB_HC *hcd = chnl->hc;
    T_HAL_USBH_ISR_PARAM isr_param;
    int ret = 0;

    chnl->status = USB_HC_CH_STATUS_INITED;

    if (cur_req &&  cur_req->urb.complete)
    {
        chnl->cur_req = NULL;
        cur_req->urb.status = status;
        cur_req->urb.actual = chnl->xfer_param.actual_len;
        USB_PRINT_INFO1("usb_hc_xfer_done, complete_in_isr:%d", cur_req->urb.complete_in_isr);
        if (cur_req->urb.complete_in_isr && cur_req->urb.complete)
        {
            cur_req->urb.complete(&cur_req->urb);
        }
        else
        {
            isr_param.xfer_done.urb = &cur_req->urb;
            ISR_HANDLER_HOOK(hcd->channel_isr_hook, HAL_USBH_CHANNEL_IRQ_XFER_DONE, &isr_param, ret);
        }
    }


    return ret;

}

int usb_hc_channel_n_complete_intr_handle(T_USB_HC_CHANNEL *chnl)
{
    int sp = 0;

    /* Delegate to transfer layer for parameter update */
    USB_HC_XFER_DO_COMPLETE(chnl, 0);
    usb_hc_data_toggle_save(chnl, chnl->info.num);
    if (chnl->xfer_param.remaining_len != 0)
    {
        usb_hc_xfer_continue(chnl);
    }
    else
    {
        usb_hc_xfer_done(chnl, 0);
    }

    return 0;
}


static int usb_hc_all_channels_intr_get(uint8_t chnl_num)
{
    return (DWC_READ_REG32(&REGS_HOST_GLOBAL->haint));
}

static int32_t usb_hc_channel_n_stall_intr_handle(T_USB_HC_CHANNEL *chnl)
{

    chnl->halt_reason = HC_XFER_HALT_REASON_STALL;
    if (chnl->info.ep.b.type == USB_EP_TYPE_CONTROL)
    {

        usb_hc_xfer_done(chnl, -ENOTSUPP);
    }

    if (chnl->info.ep.b.type ==  USB_EP_TYPE_BULK || chnl->info.ep.b.type == USB_EP_TYPE_INT)
    {

        usb_hc_xfer_done(chnl, -EPIPESTALL);
        /*
         * USB protocol requires resetting the data toggle for bulk
         * and interrupt endpoints when a CLEAR_FEATURE(ENDPOINT_HALT)
         * setup command is issued to the endpoint. Anticipate the
         * CLEAR_FEATURE command since a STALL has occurred and reset
         * the data toggle now.
         */
        chnl->info.data_toggle = USB_PID_DATA0;
    }

    usb_hc_channel_halt(chnl);

    return 1;
}

int usb_hc_channel_n_intr_chhltd_handle(T_USB_HC_CHANNEL *chnl, uint8_t chnl_num)
{
    dwc_otg_hc_regs_t *hc_regs = REGS_HOST_CHANNELS(chnl_num);
    hcint_data_t hcint = {.d32 = DWC_READ_REG32(&hc_regs->hcint)};
//  T_HAL_USBH_ISR_PARAM isr_param;
    T_USB_HC *hcd = chnl->hc;
    int ret = 0;
    USB_PRINT_INFO1("usb_hc_channel_n_intr_chhltd_handle, 0x%x", hcint.d32);

//  memset(&isr_param, 0, sizeof(T_HAL_USBH_ISR_PARAM));

    if (hcint.b.xfercompl)
    {
        CLEAR_HCINT(chnl_num, xfercompl);
        usb_hc_channel_n_complete_intr_handle(chnl);
//      isr_param.xfer_done.urb = &chnl->cur_req->urb;
//      ISR_HANDLER_HOOK(hcd->channel_isr_hook, HAL_USB_CHANNEL_IRQ_XFER_DONE, &isr_param, ret);
    }

    if (hcint.b.stall)
    {
        CLEAR_HCINT(chnl_num, stall);
        usb_hc_channel_n_stall_intr_handle(chnl);
//      isr_param.stalled.channel = (T_USBH_CHANNEL_HANDLE)ch;
//      ISR_HANDLER_HOOK(hcd->channel_isr_hook, HAL_USB_CHANNEL_IRQ_STALLED, &isr_param, ret);
    }

    if (hcint.b.bna)
    {
        CLEAR_HCINT(chnl_num, bna);
        USB_PRINT_INFO1("usb_hc_channel_n_intr_chhltd_handle: BNA on channel %d", chnl_num);
        USB_HC_XFER_DO_EXCEPTION_HANDLE(chnl);
    }

    if (hcint.b.ahberr)
    {
        CLEAR_HCINT(chnl_num, ahberr);
        USB_PRINT_ERROR1("usb_hc_channel_n_intr_chhltd_handle: AHB error on channel %d", chnl_num);
        USB_HC_XFER_DO_EXCEPTION_HANDLE(chnl);
        chnl->halt_reason = HC_XFER_HALT_REASON_AHB_ERR;
    }

    return 0;
}


int usb_hc_channel_n_intr_handle(T_USB_HC_CHANNEL *chnl, uint8_t chnl_num)
{
    hcint_data_t hcint = {.d32 = usb_hc_channel_n_intr_get(chnl_num)};
    dwc_otg_hc_regs_t *hc_regs = REGS_HOST_CHANNELS(chnl_num);
    USB_PRINT_INFO2("usb_hc_channel_n_intr_handle %d-0x%x", chnl_num, hcint.d32);

    if (hcint.b.chhltd)
    {
        CLEAR_HCINT(chnl_num, chhltd);
        usb_hc_channel_n_intr_chhltd_handle(chnl, chnl_num);
    }

    return 0;

}

RAM_TEXT_SECTION
int usb_hc_channels_intr_handle(T_USB_HC *hcd)
{
    haint_data_t haint = {.d32 = DWC_READ_REG32(&REGS_HOST_GLOBAL->haint) };
    int ret = 0;

//    USB_PRINT_INFO1("usb_hc_channels_intr_handle:0x%x", haint.d32);
    for (uint8_t i = 0; i < USB_HC_CHANNEL_MAX; i++)
    {
        T_USB_HC_CHANNEL *chnl = &hcd->channels[i];

        if (haint.b2.chint & (1 << i))
        {
            if (chnl->status <= USB_HC_CH_STATUS_ALLOCATED)
            {
                USB_PRINT_ERROR2("usb_hc_channels_intr_handle, channel [%d] status error %d", i, chnl->status);
                continue;
            }
            if (chnl->intr_handler)
            {
                chnl->intr_handler(chnl, i);
            }
        }

    }

    return ret;
}

int usb_hc_request_nuke(T_USB_HC *hcd)
{
    for (uint8_t i = 0; i < USB_HC_CHANNEL_MAX; i++)
    {
        T_USB_HC_CHANNEL *chnl = &hcd->channels[i];

        /* Handle ISO here too (before clearing the cur_req/cur_iso_req union):
         * stop the periodic schedule and clear the frame-list entry. */
        if (chnl->xfer_type == USB_EP_TYPE_ISOC)
        {
            if (chnl->cur_iso_req)
            {
                usb_hc_iso_xfer_stop(chnl, chnl->cur_iso_req);   /* clears cur_iso_req */
            }
        }
        else if (chnl->cur_req)
        {
            usb_hc_xfer_done(chnl, -ESHUTDOWN);                  /* clears cur_req */
        }

        chnl->cur_req = NULL;   /* union catch-all (cur_req/cur_iso_req) */
    }

    return 0;
}

int usb_hc_disconnect(T_USB_HC *hcd)
{
    gintsts_data_t intr;
    hcchar_data_t hcchar;
    hcintmsk_data_t hcintmsk;
    hcint_data_t hcint;

    intr.d32 = 0;
    intr.b.nptxfempty = 1;
    intr.b.ptxfempty = 1;
    intr.b.hcintr = 1;
    DWC_MODIFY_REG32(&REGS_CORE_GLOBAL->gintmsk, intr.d32, 0);
    DWC_MODIFY_REG32(&REGS_CORE_GLOBAL->gintsts, intr.d32, 0);

    usb_hc_request_nuke(hcd);

    for (uint8_t i = 0; i < USB_HC_CHANNEL_MAX; i++)
    {
        hcchar.d32 = DWC_READ_REG32(&REGS_HOST_CHANNELS(i)->hcchar);
        USB_PRINT_INFO1("usb_hc_disconnect:0x%x", hcchar.d32);
        if (hcchar.b.chen)
            /* Halt the channel. */
        {
            hcchar.b.chdis = 1;
            DWC_WRITE_REG32(&REGS_HOST_CHANNELS(i)->hcchar, hcchar.d32);
        }
        DWC_WRITE_REG32(&REGS_HOST_CHANNELS(i)->hcintmsk, 0);
        DWC_WRITE_REG32(&REGS_HOST_CHANNELS(i)->hcint, 0xFFFFFFFF);
    }

    /* ISO software teardown (cur_iso_req / periodic schedule / frame-list) is
     * now done inside usb_hc_request_nuke() above, before the union is cleared. */

    hcd->status.b.port_connected = 0;
    hcd->dev_spd = HAL_USBH_SPEED_UNSUPPORTED;
    return 0;
}

// void usb_hc_channels_spd_set(T_USB_HC *hcd, uint8_t spd)
// {
//     T_USB_HC_CHANNEL *chs = hcd->channels;
//     for (uint8_t i = 0; i < USB_HC_CHANNEL_MAX; i++)
//     {
//         chs[i].info.spd = spd;
//     }
// }

int usb_hc_port_intr_handle(T_USB_HC *hcd)
{
    hprt0_data_t hprt0 = {.d32 = DWC_READ_REG32(DWC_HOST_PORT_REGS_OFFSET)};
    T_HAL_USBH_ISR_PARAM isr_param;
    bool isr_handled = false;
    int ret = 0;
    USB_PRINT_INFO1("usb_hc_port_intr_handle:0x%x", hprt0.d32);

    memset(&isr_param, 0, sizeof(T_HAL_USBH_ISR_PARAM));

    if (hprt0.b.prtconndet)
    {
        hcd->status.b.port_connected = 1;
        isr_param.port_status_change.status = HAL_USBH_STATUS_CONNECTED;
        isr_param.port_status_change.spd = HAL_USBH_SPEED_UNSUPPORTED;
        isr_handled = true;
    }

    if (hprt0.b.prtenchng)
    {
        if (hprt0.b.prtena)
        {
            isr_param.port_status_change.status = HAL_USBH_STATUS_RESET_DONE;
            isr_param.port_status_change.spd = (hprt0.b.prtspd == 0) ? HAL_USBH_SPEED_HIGH :
                                               HAL_USBH_SPEED_FULL;
            isr_handled = true;

            hcd->dev_spd = isr_param.port_status_change.spd;
            // usb_hc_channels_spd_set(hcd, hcd->dev_spd);
        }
    }
    if (isr_handled)
    {
        ISR_HANDLER_HOOK(hcd->port_isr_hook, HAL_USBH_SYS_IRQ_PORT_STS_CHANGE, &isr_param, ret);
    }

    hprt0.b.prtena = 0;
    DWC_WRITE_REG32(DWC_HOST_PORT_REGS_OFFSET, hprt0.d32);

    return ret;
}

int usb_hc_core_intr(T_USB_HC *hcd)
{
    return (DWC_READ_REG32(&REGS_CORE_GLOBAL->gintsts) &
            DWC_READ_REG32(&REGS_CORE_GLOBAL->gintmsk));
}

RAM_TEXT_SECTION
int usb_hc_intr_handle(T_USB_HC *hcd)
{
    gintsts_data_t gintsts = {.d32 = usb_hc_core_intr(hcd)};
    T_HAL_USBH_ISR_PARAM isr_param;
    int ret = 0;

    USB_PRINT_INFO1("usb_hc_intr_handle:0x%x", gintsts.d32);
    ISR_ENTER_HOOK(hcd->port_isr_hook, ret);

    if (gintsts.b.disconnect)
    {
        CLEAR_GINT(disconnect);
        usb_hc_disconnect(hcd);

        isr_param.port_status_change.status = HAL_USBH_STATUS_DISCONNECTED;
        isr_param.port_status_change.spd = HAL_USBH_SPEED_UNSUPPORTED;
        ISR_HANDLER_HOOK(hcd->port_isr_hook, HAL_USBH_SYS_IRQ_PORT_STS_CHANGE, &isr_param, ret);

        gintsts.b.disconnect = 0;
    }

    if (gintsts.b.portintr)
    {
        usb_hc_port_intr_handle(hcd);

        gintsts.b.portintr = 0;
    }

    if (gintsts.b.hcintr)
    {
        usb_hc_channels_intr_handle(hcd);

        gintsts.b.hcintr = 0;
    }

    if (gintsts.d32)
    {
        USB_PRINT_WARN1("usb_hc_intr_handle: unhandled gintsts:0x%x", gintsts.d32);
        DWC_WRITE_REG32(&REGS_CORE_GLOBAL->gintsts, gintsts.d32);
    }

    ISR_EXIT_HOOK(hcd->port_isr_hook, ret);
    return ret;
}

void usb_hc_common_intr_enable(void)
{
    dwc_otg_core_global_regs_t *global_regs = REGS_CORE_GLOBAL;
    gintmsk_data_t intr_mask = {.d32 = 0 };

    /* Clear any pending OTG Interrupts */
    DWC_WRITE_REG32(&global_regs->gotgint, 0xFFFFFFFF);

    /* Clear any pending interrupts */
    DWC_WRITE_REG32(&global_regs->gintsts, 0xFFFFFFFF);


    intr_mask.b.modemismatch = 1;

    intr_mask.b.conidstschng = 1;
    intr_mask.b.wkupintr = 1;
    intr_mask.b.disconnect = 0;
    intr_mask.b.usbsuspend = 1;
    intr_mask.b.sessreqintr = 1;

    DWC_WRITE_REG32(&global_regs->gintmsk, intr_mask.d32);
}

void usb_hc_host_intr_enable(void)
{
    dwc_otg_core_global_regs_t *global_regs = REGS_CORE_GLOBAL;
    gintmsk_data_t intr_mask = {.d32 = 0 };


    /* Disable all interrupts. */
    DWC_WRITE_REG32(&global_regs->gintmsk, 0);

    /* Clear any pending interrupts. */
    DWC_WRITE_REG32(&global_regs->gintsts, 0xFFFFFFFF);

    /* Enable the common interrupts */
    usb_hc_common_intr_enable();

    /*
     * Enable host mode interrupts without disturbing common
     * interrupts.
     */

    intr_mask.b.disconnect = 1;
    intr_mask.b.portintr = 1;
    intr_mask.b.hcintr = 1;

    DWC_MODIFY_REG32(&global_regs->gintmsk, intr_mask.d32, intr_mask.d32);
}


void usb_hc_host_intr_disable(void)
{
    dwc_otg_core_global_regs_t *global_regs = REGS_CORE_GLOBAL;
    gintmsk_data_t intr_mask = {.d32 = 0 };

    USB_PRINT_INFO0("usb_hc_host_intr_disable");

    intr_mask.b.sofintr = 1;
    intr_mask.b.portintr = 1;
    intr_mask.b.hcintr = 1;
    intr_mask.b.ptxfempty = 1;
    intr_mask.b.nptxfempty = 1;

    DWC_MODIFY_REG32(&global_regs->gintmsk, intr_mask.d32, 0);
}

void usb_hc_core_reset(void)
{
    dwc_otg_core_global_regs_t *global_regs = REGS_CORE_GLOBAL;
    volatile grstctl_t greset = {.d32 = 0 };
    int count = 0;
    USB_PRINT_INFO0("usb_hc_core_reset");
    /* Wait for AHB master IDLE state. */
    do
    {
        platform_delay_ms(10);
        greset.d32 = DWC_READ_REG32(&global_regs->grstctl);
        if (++count > 100000)
        {
            USB_PRINT_WARN1("usb_hc_core_reset:"" HANG! AHB Idle GRSTCTL=%0x", greset.d32);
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
            USB_PRINT_WARN1("usb_hc_core_reset:"" HANG! Soft Reset GRSTCTL=%0x", greset.d32);
            break;
        }
        platform_delay_ms(1);
    }
    while (greset.b.csftrstdone == 0);

    greset.d32 = DWC_READ_REG32(&global_regs->grstctl);
    greset.b.csftrst = 0;
    greset.b.csftrstdone = 1;
    DWC_WRITE_REG32(&global_regs->grstctl, greset.d32);

    count = 0;
    do
    {
        platform_delay_ms(10);
        greset.d32 = DWC_READ_REG32(&global_regs->grstctl);
        if (++count > 100000)
        {
            USB_PRINT_WARN1("usb_hc_core_reset:"" HANG! AHB Idle GRSTCTL=%0x", greset.d32);
            return;
        }
    }
    while (greset.b.ahbidle == 0);
    /* Wait for 3 PHY Clocks */
    platform_delay_ms(1);

}

static void usb_hc_core_init(T_USB_HC *hcd)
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
    usb_hc_core_reset();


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
        USB_PRINT_WARN0("FS PHY TYPE");
    }
    DWC_WRITE_REG32(&global_regs->gusbcfg, usbcfg.d32);
    /* Reset after setting the PHY parameters */
    usb_hc_core_reset();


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
    usbcfg.b.hnpcap = 0;
    usbcfg.b.srpcap = 0;
    DWC_WRITE_REG32(&global_regs->gusbcfg, usbcfg.d32);

    gotgctl_data_t gotgctl = {.d32 = 0 };
    gotgctl.b.otgver = 0;
    DWC_MODIFY_REG32(&REGS_CORE_GLOBAL->gotgctl, 0,
                     gotgctl.d32);


    usbcfg.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->gusbcfg);

    usbcfg.b.force_host_mode = 1;

    DWC_WRITE_REG32(&REGS_CORE_GLOBAL->gusbcfg, usbcfg.d32);
    platform_delay_ms(100);

    USB_PRINT_INFO7("usb_hc_core_init usbcfg:0x%x-0x%x-0x%x-0x%x-0x%x-0x%x-0x%x",
                    DWC_READ_REG32(&REGS_CORE_GLOBAL->gusbcfg),
                    DWC_READ_REG32(&REGS_CORE_GLOBAL->gintsts),   DWC_READ_REG32(&REGS_CORE_GLOBAL->ghwcfg1),
                    DWC_READ_REG32(&REGS_CORE_GLOBAL->ghwcfg2), DWC_READ_REG32(&REGS_CORE_GLOBAL->ghwcfg3),
                    DWC_READ_REG32(&REGS_CORE_GLOBAL->ghwcfg4), DWC_READ_REG32(&REGS_CORE_GLOBAL->gsnpsid));
}

void usb_hc_flush_tx_fifo(uint8_t num)
{
    dwc_otg_core_global_regs_t *global_regs = REGS_CORE_GLOBAL;
    volatile grstctl_t greset = {.d32 = 0 };
    int count = 0;


    greset.b.txfflsh = 1;
    greset.b.txfnum = num;
    DWC_WRITE_REG32(&global_regs->grstctl, greset.d32);

    do
    {
        greset.d32 = DWC_READ_REG32(&global_regs->grstctl);
        if (++count > 10000)
        {
            USB_PRINT_WARN2("usb_hc_flush_tx_fifo() HANG! GRSTCTL=%x GNPTXSTS=0x%08x\n",
                            greset.d32,
                            DWC_READ_REG32(&global_regs->gnptxsts));
            break;
        }
        platform_delay_ms(100);
    }
    while (greset.b.txfflsh == 1);

    /* Wait for 3 PHY Clocks */
    platform_delay_ms(100);
}

void usb_hc_flush_rx_fifo(void)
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
            USB_PRINT_WARN1("usb_hc_flush_rx_fifo() HANG! GRSTCTL=%x\n",
                            greset.d32);
            break;
        }
        platform_delay_ms(1);
    }
    while (greset.b.rxfflsh == 1);

    /* Wait for 3 PHY Clocks */
    platform_delay_ms(1);
}

void init_fslspclksel(void)
{
    uint32_t val;
    hcfg_data_t hcfg;

    /* High speed PHY running at full speed or high speed */
    USB_PRINT_INFO0("init_fslspclksel: DWC_HCFG_30_60_MHZ");
    val = DWC_HCFG_30_60_MHZ;//0


    USB_PRINT_INFO1("Initializing HCFG.FSLSPClkSel to 0x%1x\n", val);
    hcfg.d32 = DWC_READ_REG32(&REGS_HOST_GLOBAL->hcfg);
    hcfg.b.fslspclksel = val;
    DWC_WRITE_REG32(&REGS_HOST_GLOBAL->hcfg, hcfg.d32);
}

static uint32_t host_rx_fifo_size = 512;
static uint32_t host_nperio_tx_fifo_size = 512; //dwc_param_host_nperio_tx_fifo_size_default
static uint32_t host_perio_tx_fifo_size = 512;

int usb_hc_core_host_init(T_USB_HC *hcd)
{
    dwc_otg_core_global_regs_t *global_regs = REGS_CORE_GLOBAL;
    hprt0_data_t hprt0 = {.d32 = 0 };
    fifosize_data_t nptxfifosize;
    fifosize_data_t ptxfifosize;
    uint16_t rxfsiz, nptxfsiz, hptxfsiz;
    gdfifocfg_data_t gdfifocfg = {.d32 = 0 };
    hwcfg3_data_t hwcfg3 = {.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->ghwcfg3) };
    int i;
    hcchar_data_t hcchar;
    hcfg_data_t hcfg;
    hfir_data_t hfir;
    dwc_otg_hc_regs_t *hc_regs;
    int num_channels;
    gotgctl_data_t gotgctl = {.d32 = 0 };
    pcgcctl_data_t pcgcctl = {.d32 = 0 };

    /* Restart the Phy Clock */
    pcgcctl.b.stoppclk = 1;
    DWC_MODIFY_REG32(REG_PCGCCTL, pcgcctl.d32, 0);
    platform_delay_ms(10);

    init_fslspclksel();
    hcfg.d32 = DWC_READ_REG32(&REGS_HOST_GLOBAL->hcfg);
    hcfg.b.dis_tx_ipgap_dly_check = 1;
    hcfg.b.descdma = ((core_capacity_dma_mode_get() == DMA_MODE_SCATTER_GATHER)) ? 1 : 0;
    //hcfg.b.frlisten = ((core_capacity_dma_mode_get() == DMA_MODE_SCATTER_GATHER)) ? HCFG_FRLISTEN : 0;
    DWC_WRITE_REG32(&REGS_HOST_GLOBAL->hcfg, hcfg.d32);

    //DWC_WRITE_REG32(&REGS_HOST_GLOBAL->hflbaddr, (uint32_t)hcd->frame_list.entry);

    if (core_capacity_phy_speed_get() == 0)
    {
        USB_PRINT_INFO0(" flow error ?");
        hcfg.d32 = DWC_READ_REG32(&REGS_HOST_GLOBAL->hcfg);
        hcfg.b.fslssupp = 1;
        DWC_WRITE_REG32(&REGS_HOST_GLOBAL->hcfg, hcfg.d32);

    }

    /* Configure data FIFO sizes */
    if (core_capacity_dynamic_fifo_enable())
    {
        DWC_WRITE_REG32(&global_regs->grxfsiz,
                        host_rx_fifo_size);

        nptxfifosize.b.depth = host_nperio_tx_fifo_size;
        nptxfifosize.b.startaddr = host_rx_fifo_size;
        DWC_WRITE_REG32(&global_regs->gnptxfsiz, nptxfifosize.d32);

        ptxfifosize.b.depth = host_perio_tx_fifo_size;
        ptxfifosize.b.startaddr =
            nptxfifosize.b.startaddr + nptxfifosize.b.depth;
        DWC_WRITE_REG32(&global_regs->hptxfsiz, ptxfifosize.d32);


        gdfifocfg.d32 = DWC_READ_REG32(&global_regs->gdfifocfg);
        rxfsiz = (DWC_READ_REG32(&global_regs->grxfsiz) & 0x0000ffff);
        nptxfsiz = (DWC_READ_REG32(&global_regs->gnptxfsiz) >> 16);
        hptxfsiz = (DWC_READ_REG32(&global_regs->hptxfsiz) >> 16);
        gdfifocfg.b.epinfobase = rxfsiz + nptxfsiz + hptxfsiz;
        gdfifocfg.b.gdfifocfg = (hwcfg3.d32 >> 16);
        // gdfifocfg.b.gdfifocfg = gdfifocfg.b.epinfobase + 64;
        DWC_WRITE_REG32(&global_regs->gdfifocfg, gdfifocfg.d32);
        USB_PRINT_INFO4("usb_hc_core_host_init 0x%x 0x%x 0x%x 0X%x",  DWC_READ_REG32(&global_regs->grxfsiz),
                        DWC_READ_REG32(&global_regs->gnptxfsiz), DWC_READ_REG32(&global_regs->hptxfsiz),
                        DWC_READ_REG32(&global_regs->gdfifocfg));


    }

    /* TODO - check this */
    /* Clear Host Set HNP Enable in the OTG Control Register */
    gotgctl.b.hstsethnpen = 1;
    DWC_MODIFY_REG32(&global_regs->gotgctl, gotgctl.d32, 0);
    /* Make sure the FIFOs are flushed. */
    usb_hc_flush_tx_fifo(0x10 /* all TX FIFOs */);
    usb_hc_flush_rx_fifo();

    /* Clear Host Set HNP Enable in the OTG Control Register */
    gotgctl.b.hstsethnpen = 1;
    DWC_MODIFY_REG32(&global_regs->gotgctl, gotgctl.d32, 0);

    if (core_capacity_dma_mode_get() != DMA_MODE_SCATTER_GATHER)
    {
        /* Flush out any leftover queued requests. */
        num_channels = USB_HC_CHANNEL_MAX;

        /* Halt all channels to put them into a known state. */
        for (i = 0; i < num_channels; i++)
        {
            int count = 0;
            hc_regs = REGS_HOST_CHANNELS(i);
            hcchar.d32 = DWC_READ_REG32(&hc_regs->hcchar);
            hcchar.b.chen = 1;
            hcchar.b.chdis = 1;
            hcchar.b.epdir = 0;
            DWC_WRITE_REG32(&hc_regs->hcchar, hcchar.d32);
            USB_PRINT_INFO1("usb_hc_core_host_init(): Halt channel %d\n", i);
            do
            {
                hcchar.d32 = DWC_READ_REG32(&hc_regs->hcchar);
                if (++count > 1000)
                {
                    USB_PRINT_INFO1("usb_hc_core_host_init: Unable to clear halt on channel %d\n", i);
                    break;
                }
                platform_delay_ms(1);
            }
            while (hcchar.b.chen);
        }
    }


    hprt0.d32 = usb_hc_read_hprt0();
    USB_PRINT_INFO1("Init: Power Port (0x%x)\n", hprt0.b.prtpwr);
    if (hprt0.b.prtpwr == 0)
    {
        hprt0.b.prtpwr = 1;
        DWC_WRITE_REG32(REG_HOST_PORT0, hprt0.d32);
    }
    USB_PRINT_INFO1("Init: Power Port after (0x%x)\n",  DWC_READ_REG32(REG_HOST_PORT0));

    usb_hc_host_intr_enable();

    return 0;
}

int usb_hc_channels_init(T_USB_HC *hcd)
{
    T_USB_HC_CHANNEL *chs = hcd->channels;
    for (uint8_t i = 0; i < USB_HC_CHANNEL_MAX; i++)
    {
        chs[i].info.num = i;
        chs[i].info.spd = 1;
    }

    return 0;
}

void usb_hc_port_isr_hook_register(T_USB_HC *hcd, T_HAL_USBH_ISR_HOOKS *hook)
{
    hcd->port_isr_hook = hook;
}

void usb_hc_channel_isr_hook_register(T_USB_HC *hcd, T_HAL_USBH_ISR_HOOKS *hook)
{
    hcd->channel_isr_hook = hook;
}

int usb_hc_init(T_USB_HC *hcd)
{
    usb_hc_core_init(hcd);
    usb_hc_core_host_init(hcd);
    usb_hc_channels_init(hcd);

    return 0;
}

/* Mirror of usb_hc_init(): quiesce the controller and reset its software
 * state. g_hcd is a static instance, so no memory is freed here. */
int usb_hc_deinit(T_USB_HC *hcd)
{
    hcchar_data_t hcchar;
    pcgcctl_data_t pcgcctl = {.d32 = 0 };

    /* 1. Mask host + global (AHB) interrupts first, so the backstop nuke below
     * cannot race a concurrent channel/port ISR. */
    usb_hc_host_intr_disable();
    usb_hc_global_intr_disable();

    /* Backstop: complete/stop any residual in-flight request (mainly ep0, whose
     * ctrl_urb is long-lived so deferred completion is safe). Class channels are
     * already nuked at usb_hc_channel_free during detach -> their cur_req is NULL
     * here, so this is a no-op for them. */
    usb_hc_request_nuke(hcd);

    /* 2. Halt every channel into a known state and clear its interrupts. */
    for (uint8_t i = 0; i < USB_HC_CHANNEL_MAX; i++)
    {
        int count = 0;
        dwc_otg_hc_regs_t *hc_regs = REGS_HOST_CHANNELS(i);

        hcchar.d32 = DWC_READ_REG32(&hc_regs->hcchar);
        if (hcchar.b.chen)
        {
            hcchar.b.chen = 1;
            hcchar.b.chdis = 1;
            DWC_WRITE_REG32(&hc_regs->hcchar, hcchar.d32);
            do
            {
                hcchar.d32 = DWC_READ_REG32(&hc_regs->hcchar);
                if (++count > 1000)
                {
                    USB_PRINT_WARN1("usb_hc_deinit: unable to halt channel %d", i);
                    break;
                }
                platform_delay_ms(1);
            }
            while (hcchar.b.chen);
        }
        DWC_WRITE_REG32(&hc_regs->hcintmsk, 0);
        DWC_WRITE_REG32(&hc_regs->hcint, 0xFFFFFFFF);
    }

    /* 3. Flush the FIFOs. */
    usb_hc_flush_tx_fifo(0x10 /* all TX FIFOs */);
    usb_hc_flush_rx_fifo();

    /* 4. Stop the PHY clock (mirror of usb_hc_core_host_init restart). */
    pcgcctl.b.stoppclk = 1;
    DWC_MODIFY_REG32(REG_PCGCCTL, 0, pcgcctl.d32);

    /* 5. Reset controller software state. */
    hcd->status.d32 = 0;
    hcd->dev_spd = HAL_USBH_SPEED_UNSUPPORTED;
    for (uint8_t i = 0; i < USB_HC_CHANNEL_MAX; i++)
    {
        hcd->channels[i].cur_req = NULL;
        hcd->channels[i].status = USB_HC_CH_STATUS_IDLE;
    }

    return 0;
}

int usb_hc_port_reset(T_USB_HC *hcd)
{
    USB_PRINT_INFO0("usb_hc_port_reset");
    hprt0_data_t hprt0 = {.d32 = 0 };
    pcgcctl_data_t pcgcctl = {.d32 = 0 };

    hprt0.d32 = usb_hc_read_hprt0();
    hprt0.b.prtrst = 1;
    DWC_WRITE_REG32(REG_HOST_PORT0, hprt0.d32);

    platform_delay_ms(60);

    hprt0.b.prtrst = 0;
    DWC_WRITE_REG32(REG_HOST_PORT0, hprt0.d32);


    return 0;
}

int usb_hc_port_suspend(T_USB_HC *hcd)
{
    hprt0_data_t hprt0 = {.d32 = 0 };
    int timeout = 300;
    int ret = ESUCCESS;

    hprt0.d32 = usb_hc_read_hprt0();
    hprt0.b.prtsusp = 1;
    DWC_WRITE_REG32(REG_HOST_PORT0, hprt0.d32);

    do
    {
        hprt0.d32 = usb_hc_read_hprt0();
        USB_PRINT_INFO1("usb_hc_port_suspend, hprt0:0x%x", hprt0.d32);
        if (hprt0.b.prtsusp)
        {
            break;
        }
        platform_delay_ms(1);
    }
    while (--timeout);

    if (!timeout)
    {
        ret = -ETIMEDOUT;
        goto end;
    }

end:
    USB_PRINT_INFO2("usb_hc_port_suspend, fail_line:%d, ret:%d", fail_line, ret);
    return ret;
}

int usb_hc_port_resume(T_USB_HC *hcd)
{
    hprt0_data_t hprt0 = {.d32 = 0 };
    int ret = ESUCCESS;

    hprt0.d32 = usb_hc_read_hprt0();
    hprt0.b.prtsusp = 0;
    hprt0.b.prtres = 1;
    hprt0.b.prtconndet = 0;
    DWC_WRITE_REG32(REG_HOST_PORT0, hprt0.d32);
    platform_delay_ms(50);
    hprt0.b.prtres = 0;
    DWC_WRITE_REG32(REG_HOST_PORT0, hprt0.d32);
    USB_PRINT_INFO1("usb_hc_port_resume end, hprt0:0x%x", usb_hc_read_hprt0());

end:
    USB_PRINT_INFO2("usb_hc_port_resume, fail_line:%d, ret:%d", fail_line, ret);
    return ret;
}

int usb_hc_port_test_control(T_USB_HC *hcd, T_USBH_TEST_MODE mode)
{
    hprt0_data_t hprt0 = {.d32 = 0 };
    int ret = ESUCCESS;

    hprt0.d32 = usb_hc_read_hprt0();
    hprt0.b.prttstctl  = 1 << mode;
    DWC_WRITE_REG32(REG_HOST_PORT0, hprt0.d32);

    return ret;
}

void usb_hc_global_intr_enable(void)
{
    USB_PRINT_INFO0("usb_hc_global_intr_enable");
    gahbcfg_data_t ahbcfg = {.d32 = 0 };

    ahbcfg.b.glblintrmsk = 1;   /* Enable interrupts */
    DWC_MODIFY_REG32(&REGS_CORE_GLOBAL->gahbcfg, 0, ahbcfg.d32);
}

void usb_hc_global_intr_disable(void)
{
    USB_PRINT_INFO0("usb_hc_global_intr_disable");
    gahbcfg_data_t ahbcfg = {.d32 = 0 };
    ahbcfg.b.glblintrmsk = 1;   /* Disable interrupts */
    DWC_MODIFY_REG32(&REGS_CORE_GLOBAL->gahbcfg, ahbcfg.d32, 0);
}

int usb_hc_sof_num_get(void)
{
    int sof_num = 0;

    sof_num = DWC_READ_REG32(&REGS_HOST_GLOBAL->hfnum) & 0x3FFF;

    return sof_num;
}