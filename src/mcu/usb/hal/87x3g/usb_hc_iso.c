/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "usb_spec20.h"
#include "hal_usbh.h"
#include "usb_hc.h"
#include "usb_hc_iso.h"
#include "usb_hc_perio_xfer.h"
#include "usb_portable.h"
#include "usb_utils.h"
#include "usb_errno.h"


static void usbb_hc_iso_xfer_param_init(T_USB_HC_ISO_XFER_PARAM *xfer_param,
                                        T_USB_HC_ISO_REQUEST *iso_req)
{
    xfer_param->data_per_frame = iso_req->urb.data_per_frame;
    xfer_param->buf_proc_intrvl = iso_req->urb.buf_proc_intrvl;
    xfer_param->proc_buf_num = 0;
    xfer_param->pkt_per_frm = 1;
    xfer_param->buf0 = iso_req->urb.buf0;
    xfer_param->buf1 = iso_req->urb.buf1;
    xfer_param->pkt_cnt = iso_req->urb.pkt_cnt;
    xfer_param->pkt_info0 = (T_USB_HC_ISO_PKT_INFO *)iso_req->urb.iso_pkt0;
    xfer_param->pkt_info1 = (T_USB_HC_ISO_PKT_INFO *)iso_req->urb.iso_pkt1;
    xfer_param->priv = NULL;
}

/**
 * \brief Start ISO transfer on channel
 *
 * \param chnl Channel handle
 * \param urb ISO URB
 * \return 0 on success, negative error code on failure
 * \return 0 on success, negative error code on failure
 */
int usb_hc_iso_xfer_start(T_USB_HC_CHANNEL *chnl, T_USB_HC_ISO_REQUEST *iso_req)
{
    int ret;

    if (chnl == NULL || iso_req == NULL)
    {
        USB_PRINT_ERROR2("usb_hc_iso_channel_start: invalid param chnl(0x%x) urb(0x%x)",
                         chnl, iso_req);
        return -EINVAL;
    }

    usbb_hc_iso_xfer_param_init(&chnl->iso_xfer_param, iso_req);

    /* Initialize periodic transfer for ISO if needed (use unified macro) */
    ret = USB_HC_ISO_XFER_INIT(chnl);
    if (ret != 0 && ret != -EEXIST)  /* -EEXIST means already initialized */
    {
        USB_PRINT_ERROR1("usb_hc_iso_channel_start: perio_xfer_init failed(%d)", ret);
        return ret;
    }

    /* Start ISO transfer (use unified macro - automatically selects BDMA or DDMA) */
    ret = USB_HC_ISO_XFER_START(chnl);
    if (ret != 0)
    {
        USB_PRINT_ERROR1("usb_hc_iso_channel_start: perio_xfer_start failed(%d)", ret);
        return ret;
    }

    /* Store request in channel */
    chnl->cur_iso_req = iso_req;

//    USB_PRINT_INFO4("usb_hc_iso_channel_start: chnl(%d) buf(0x%x) length(%d) ret(%d)",
//                    chnl->info.num, urb->buf, urb->length, ret);

    return 0;
}

/**
 * \brief Stop ISO transfer on channel
 *
 * \param chnl Channel handle
 * \param urb ISO URB (optional, can be NULL)
 * \return 0 on success, negative error code on failure
 */
int usb_hc_iso_xfer_stop(T_USB_HC_CHANNEL *chnl, T_USB_HC_ISO_REQUEST *iso_req)
{
    T_USB_HC_REQUEST *req;
    int ret;

    if (chnl == NULL)
    {
        USB_PRINT_ERROR1("usb_hc_iso_channel_stop: invalid param chnl(0x%x)", chnl);
        return -EINVAL;
    }

    /* Get request from channel */
    req = (T_USB_HC_REQUEST *)chnl->cur_iso_req;
    if (req == NULL)
    {
        USB_PRINT_INFO1("usb_hc_iso_channel_stop: no active request on chnl(%d)",
                        chnl->info.num);
        return 0;
    }

    /* Stop periodic transfer (use unified macro) */
    ret = USB_HC_ISO_XFER_STOP(chnl);
    if (ret != 0)
    {
        USB_PRINT_ERROR1("usb_hc_iso_channel_stop: perio_xfer_stop failed(%d)", ret);
    }

    // /* Free request structure */
    // pkt_ram_free(req);
    chnl->cur_iso_req = NULL;

    /* Deinitialize periodic transfer (use unified macro) */
    USB_HC_ISO_XFER_DEINIT(chnl);

    USB_PRINT_INFO2("usb_hc_iso_channel_stop: chnl(%d) ret(%d)",
                    chnl->info.num, ret);

    return ret;
}

RAM_TEXT_SECTION
int usb_hc_iso_xfer_urb_complete(T_USB_HC_CHANNEL *chnl)
{
    uint8_t proc_buf_num = chnl->iso_xfer_param.proc_buf_num ^ 1;
    if (chnl->cur_iso_req && chnl->cur_iso_req->urb.complete)
    {
        return chnl->cur_iso_req->urb.complete(&chnl->cur_iso_req->urb, proc_buf_num);
    }

    return 0;
}

RAM_TEXT_SECTION
int usb_hc_iso_channel_n_complete_intr_handle(T_USB_HC_CHANNEL *chnl)
{
    int is_last = 0;

    is_last = USB_HC_ISO_XFER_COMPLETE(chnl, 0);

    if (is_last)
    {
        usb_hc_iso_xfer_urb_complete(chnl);
    }
    return 0;
}

RAM_TEXT_SECTION
int usb_hc_iso_channel_n_intr_chhltd_handle(T_USB_HC_CHANNEL *chnl, uint8_t chnl_num)
{
    dwc_otg_hc_regs_t *hc_regs = REGS_HOST_CHANNELS(chnl_num);
    hcint_data_t hcint = {.d32 = DWC_READ_REG32(&hc_regs->hcint)};
//  T_HAL_USBH_ISR_PARAM isr_param;
    T_USB_HC *hcd = chnl->hc;
    int ret = 0;
    USB_PRINT_INFO1("usb_hc_iso_channel_n_intr_chhltd_handle, 0x%x", hcint.d32);

//  memset(&isr_param, 0, sizeof(T_HAL_USBH_ISR_PARAM));

    if (hcint.b.xfercompl)
    {
        CLEAR_HCINT(chnl_num, xfercompl);
        usb_hc_iso_channel_n_complete_intr_handle(chnl);
//      isr_param.xfer_done.urb = &chnl->cur_req->urb;
//      ISR_HANDLER_HOOK(hcd->channel_isr_hook, HAL_USB_CHANNEL_IRQ_XFER_DONE, &isr_param, ret);
    }


    return 0;
}

RAM_TEXT_SECTION
int usb_hc_iso_channel_n_intr_handle(T_USB_HC_CHANNEL *chnl, uint8_t chnl_num)
{
    hcint_data_t hcint = {.d32 = usb_hc_channel_n_intr_get(chnl_num)};
    dwc_otg_hc_regs_t *hc_regs = REGS_HOST_CHANNELS(chnl_num);
    USB_PRINT_INFO2("usb_hc_iso_channel_n_intr_handle %d-0x%x", chnl_num, hcint.d32);

    /* DDMA ISO: channel does not halt on completion, so chhltd never fires.
     * xfercompl must be handled directly here (fires when IoC=1 descriptor is processed). */
    if (hcint.b.xfercompl)
    {
        USB_PRINT_INFO2("usb_hc_iso_channel_n_intr_handle cur ddma 0x%x, hptxsts 0x%x",
                        DWC_READ_REG32(&hc_regs->hcdmab), DWC_READ_REG32(&REGS_HOST_GLOBAL->hptxsts));
        CLEAR_HCINT(chnl_num, xfercompl);
        usb_hc_iso_channel_n_complete_intr_handle(chnl);
    }

    /* Must clear frm_list_roll every wrap (~64ms for FS) or it causes interrupt storm. */
    if (hcint.b.frm_list_roll)
    {
        USB_PRINT_INFO2("usb_hc_iso_channel_n_intr_handle cur ddma 0x%x, hptxsts 0x%x",
                        DWC_READ_REG32(&hc_regs->hcdmab), DWC_READ_REG32(&REGS_HOST_GLOBAL->hptxsts));
        CLEAR_HCINT(chnl_num, frm_list_roll);
    }

    if (hcint.b.bna)
    {
        CLEAR_HCINT(chnl_num, bna);
        USB_HC_ISO_XFER_EXCEPTION_HANDLE(chnl);
    }

    if (hcint.b.frmovrun)
    {
        CLEAR_HCINT(chnl_num, frmovrun);
        USB_HC_ISO_XFER_EXCEPTION_HANDLE(chnl);
    }

    if (hcint.b.ack)
    {
        CLEAR_HCINT(chnl_num, ack);
    }

    if (hcint.b.xacterr)
    {
        CLEAR_HCINT(chnl_num, xacterr);
        USB_HC_ISO_XFER_EXCEPTION_HANDLE(chnl);
    }

    if (hcint.b.bblerr)
    {
        CLEAR_HCINT(chnl_num, bblerr);
        USB_HC_ISO_XFER_EXCEPTION_HANDLE(chnl);
    }

    /* chhltd: fires in BDMA mode; kept for BDMA compatibility.
     * In DDMA mode xfercompl is already handled above. */
    if (hcint.b.chhltd)
    {
        CLEAR_HCINT(chnl_num, chhltd);
        usb_hc_iso_channel_n_intr_chhltd_handle(chnl, chnl_num);
    }

    return 0;
}
