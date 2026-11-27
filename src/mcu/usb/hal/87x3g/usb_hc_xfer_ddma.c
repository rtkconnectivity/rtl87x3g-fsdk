/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#include <stdlib.h>
#include <string.h>
#include "dwc_otg_regs.h"
#include "usb_hc.h"
#include "usb_hc_xfer_ddma.h"
#include "usb_utils.h"
#include "usb_errno.h"
#include "core_capacity.h"
#include "cpu_setting.h"

#define HC_DDMA_MAX_XFER_LEN   (65535)

/**
 * \brief Initialize DDMA transfer for channel
 *
 * Reference: DWC_OTG_Host_Scatter_Gather_DMA_Register_Settings.md Section 6
 */
int usb_hc_xfer_ddma_init(T_USB_HC_CHANNEL *chnl)
{
    T_USB_HC_XFER_DDMA_PARAM *ddma_param;
    uint32_t size;

    ddma_param = (T_USB_HC_XFER_DDMA_PARAM *)chnl->info.priv;
    if (ddma_param == NULL)
    {
        size = sizeof(T_USB_HC_XFER_DDMA_PARAM);
        ddma_param = (T_USB_HC_XFER_DDMA_PARAM *)USB_HC_MALLOC(size);
        if (ddma_param == NULL)
        {
            return -ENOMEM;
        }
        memset(ddma_param, 0, size);
        chnl->info.priv = ddma_param;
    }

    chnl->xfer_param.max_xfer_len = HC_DDMA_MAX_XFER_LEN;

    return 0;
}

/**
 * \brief Deinitialize DDMA transfer for channel
 */
int usb_hc_xfer_ddma_deinit(T_USB_HC_CHANNEL *chnl)
{
    T_USB_HC_XFER_DDMA_PARAM *ddma_param;

    ddma_param = (T_USB_HC_XFER_DDMA_PARAM *)chnl->info.priv;
    if (ddma_param != NULL)
    {
        if (ddma_param->desc_list != NULL)
        {
            USB_HC_FREE(ddma_param->desc_list_raw);
            ddma_param->desc_list_raw = NULL;
            ddma_param->desc_list = NULL;
        }
        USB_HC_FREE(ddma_param);
        chnl->info.priv = NULL;
    }

    return 0;
}

/**
 * \brief Initialize DMA descriptor chain
 *
 * Reference: DWC_OTG_Host_Scatter_Gather_DMA_Register_Settings.md Section 2
 */
static void usb_hc_ddma_init_desc_chain(T_USB_HC_CHANNEL *chnl)
{
    T_USB_HC_XFER_DDMA_PARAM *ddma_param;
    T_USB_HC_XFER_PARAM *xfer_param;
    uint32_t max_xfer_len;
    uint32_t xfer_est;
    uint32_t offset;
    uint8_t desc_cnt;
    uint8_t i;
    uint8_t is_in = chnl->info.ep.b.is_in;
    uint16_t max_pkt_size = chnl->info.ep.b.mps;

    ddma_param = (T_USB_HC_XFER_DDMA_PARAM *)chnl->info.priv;
    xfer_param = &chnl->xfer_param;
    max_xfer_len = xfer_param->max_xfer_len;
    xfer_est = xfer_param->remaining_len;
    offset = 0;

    /* Calculate descriptor count based on transfer size */
    if (xfer_est)
    {
        desc_cnt = (xfer_est + max_xfer_len - 1) / max_xfer_len;
    }
    else
    {
        desc_cnt = 1;
    }

    if (desc_cnt > HC_DDMA_MAX_DESC_CNT)
    {
        desc_cnt = HC_DDMA_MAX_DESC_CNT;
    }
    ddma_param->cnt = desc_cnt;


    if (ddma_param->desc_list_raw == NULL)
    {
        ddma_param->desc_list_raw = (T_USB_HC_DDMA_DESC *)USB_HC_MALLOC(
                                        desc_cnt * sizeof(T_USB_HC_DDMA_DESC) + 512);
        ddma_param->desc_list = (T_USB_HC_DDMA_DESC *)USB_UTILS_ALIGN_ROUNDUP(
                                    (uint32_t)ddma_param->desc_list_raw, 512);
        memset(ddma_param->desc_list, 0, desc_cnt * sizeof(T_USB_HC_DDMA_DESC));
    }

    /* Initialize descriptor chain */
    for (i = 0; i < desc_cnt; ++i)
    {
        if (xfer_est > max_xfer_len)
        {

            ddma_param->desc_list[i].status.b.a = 1;
            ddma_param->desc_list[i].status.b.eol = 0;
            ddma_param->desc_list[i].status.b.ioc = 0;
            ddma_param->desc_list[i].status.b.n_bytes = max_xfer_len;
            ddma_param->desc_list[i].buf = (uint32_t)(xfer_param->buf + offset);
            xfer_est -= max_xfer_len;
            offset += max_xfer_len;
        }
        else
        {
            /* Last descriptor */
            if (is_in)
            {
                ddma_param->desc_list[i].status.b.a = 1;
                ddma_param->desc_list[i].status.b.eol = 1;
                ddma_param->desc_list[i].status.b.ioc = 1;
                ddma_param->desc_list[i].status.b.n_bytes = xfer_est;
                ddma_param->desc_list[i].buf = (uint32_t)(xfer_param->buf + offset);
            }
            else
            {
                ddma_param->desc_list[i].status.b.sup = (chnl->info.data_toggle) == USB_PID_SETUP ? 1 : 0;
                ddma_param->desc_list[i].status.b.a = 1;
                ddma_param->desc_list[i].status.b.eol = 1;
                ddma_param->desc_list[i].status.b.ioc = 1;
                ddma_param->desc_list[i].status.b.n_bytes = xfer_est;
                ddma_param->desc_list[i].buf = (uint32_t)(xfer_param->buf + offset);
                USB_PRINT_INFO5("usb_hc_ddma_init_desc_chain: ch(%d) desc_cnt(%d) total_len(%d),status=0x%x, buf=0x%x",
                                chnl->info.num, desc_cnt, xfer_param->total_len, ddma_param->desc_list[i].status.d32,
                                ddma_param->desc_list[i].buf);
            }
        }
    }

    __DSB();
}

/**
 * \brief Start DDMA transfer
 *
 * Reference: DWC_OTG_Host_Scatter_Gather_DMA_Register_Settings.md Section 6
 *
 * Register programming sequence:
 * 1. Program descriptor chain in memory
 * 2. HCDMAn - Descriptor pointer
 * 3. HCTSIZn - PID and scheduling info
 * 4. HCCHARn - Channel characteristics with ChEna=1
 *
 * Note: Split transactions are NOT supported in DDMA mode
 */
int usb_hc_xfer_ddma_start(T_USB_HC_CHANNEL *chnl, T_USB_HC_REQUEST *req)
{
    hctsiz_data_t hctsiz = {.d32 = 0};
    hcchar_data_t hcchar = {.d32 = 0};
    uint8_t chnl_num = chnl->info.num;
    dwc_otg_hc_regs_t *hc_regs = REGS_HOST_CHANNELS(chnl_num);
    T_USB_HC_XFER_DDMA_PARAM *ddma_param;
    int ret = 0;

    if (chnl->status != USB_HC_CH_STATUS_INITED && chnl->status != USB_HC_CH_STATUS_HALTED)
    {
        USB_PRINT_ERROR2("usb_hc_xfer_ddma_start: channel status error 0x%x-0x%x", chnl, chnl->status);
        return -EPERM;
    }

    /* Check if split transaction - not supported in DDMA */
    if (chnl->info.split.b.enable)
    {
        USB_PRINT_ERROR0("usb_hc_xfer_ddma_start: split transactions not supported in DDMA mode");
        return -ENOTSUPP;
    }

    /* Initialize transfer parameters */
    chnl->xfer_param.actual_len = 0;
    chnl->xfer_param.total_len = req->urb.length;
    chnl->xfer_param.xfer_len = req->urb.length;
    chnl->xfer_param.remaining_len = req->urb.length;
    chnl->xfer_param.buf = req->urb.buf;
    chnl->cur_req = req;

    /* Set data toggle for control transfer */
    if (chnl->info.ep.b.type == USB_EP_TYPE_CONTROL)
    {
        if (req->urb.token == HAL_USBH_TOKEN_SETUP)
        {
            chnl->info.data_toggle = USB_PID_SETUP;
        }
        else
        {
            chnl->info.data_toggle = USB_PID_DATA1;
        }
    }

    chnl->status = USB_HC_CH_STATUS_IN_PROGRESS;

    /* Initialize descriptor chain */
    usb_hc_ddma_init_desc_chain(chnl);
    ddma_param = (T_USB_HC_XFER_DDMA_PARAM *)chnl->info.priv;

    /* Program HCDMAn - Descriptor pointer */
    DWC_WRITE_REG32(&hc_regs->hcdma, (uint32_t)ddma_param->desc_list);

    __DSB();

    /* Program HCTSIZn - PID and scheduling info */
    hctsiz.b.pid = chnl->info.data_toggle;
    hctsiz.b_ddma.schinfo = 0;  /* All frames for periodic channels */
    DWC_WRITE_REG32(&hc_regs->hctsiz, hctsiz.d32);
    USB_PRINT_INFO3("usb_hc_xfer_ddma_start: ch(%d) type(%d) data_toggle(%d)", chnl_num,
                    chnl->info.ep.b.type, chnl->info.data_toggle);
    /* Program HCCHARn register - enable channel */
    hcchar.d32 = DWC_READ_REG32(&hc_regs->hcchar);
    hcchar.b.multicnt = 1;
    hcchar.b.chen = 1;
    hcchar.b.chdis = 0;
    DWC_WRITE_REG32(&hc_regs->hcchar, hcchar.d32);

    USB_PRINT_INFO7("usb_hc_xfer_ddma_start: ch(%d) total_len(%d)-remaining_len(%d)-hcdma(0x%x)-hcchar(0x%x)-hctsiz(0x%x)-desc_cnt(%d)",
                    chnl_num,
                    chnl->xfer_param.total_len,
                    chnl->xfer_param.remaining_len,
                    DWC_READ_REG32(&hc_regs->hcdma),
                    DWC_READ_REG32(&hc_regs->hcchar),
                    DWC_READ_REG32(&hc_regs->hctsiz),
                    ddma_param->cnt);

    return ret;
}

/**
 * \brief Continue DDMA transfer
 */
int usb_hc_xfer_ddma_continue(T_USB_HC_CHANNEL *chnl)
{
    uint8_t chnl_num = chnl->info.num;
    dwc_otg_hc_regs_t *hc_regs = REGS_HOST_CHANNELS(chnl_num);
    hcchar_data_t hcchar = {.d32 = 0};
    T_USB_HC_XFER_DDMA_PARAM *ddma_param;

    /* Re-initialize descriptor chain for remaining data */
    usb_hc_ddma_init_desc_chain(chnl);
    ddma_param = (T_USB_HC_XFER_DDMA_PARAM *)chnl->info.priv;

    /* Program HCDMAn - Descriptor pointer */
    DWC_WRITE_REG32(&hc_regs->hcdma, (uint32_t)ddma_param->desc_list);

    __DSB();
    /* Re-enable channel */
    hcchar.d32 = DWC_READ_REG32(&hc_regs->hcchar);
    hcchar.b.multicnt = 1;
    hcchar.b.chen = 1;
    hcchar.b.chdis = 0;
    DWC_WRITE_REG32(&hc_regs->hcchar, hcchar.d32);

    USB_PRINT_INFO3("usb_hc_xfer_ddma_continue: ch(%d) remaining_len(%d)-desc_cnt(%d)",
                    chnl_num,
                    chnl->xfer_param.remaining_len,
                    ddma_param->cnt);

    return 0;
}

/**
 * \brief Handle DDMA transfer completion
 *
 * Reference: DWC_OTG_Host_Scatter_Gather_DMA_Register_Settings.md Section 7
 */
int usb_hc_xfer_ddma_complete(T_USB_HC_CHANNEL *chnl, int status)
{
    T_USB_HC_XFER_DDMA_PARAM *ddma_param;
    uint32_t remaining_byte = 0;
    uint8_t desc_cnt;
    uint8_t i;
    uint8_t is_in = chnl->info.ep.b.is_in;
    uint8_t mps = chnl->info.ep.b.mps;

    ddma_param = (T_USB_HC_XFER_DDMA_PARAM *)chnl->info.priv;
    desc_cnt = ddma_param->cnt;

    /* Calculate actual bytes transferred from descriptor status */
    for (i = 0; i < desc_cnt; ++i)
    {
        if (is_in)
        {
            remaining_byte += ddma_param->desc_list[i].status.b.n_bytes;
        }
        else
        {
            /* For OUT, check tx_sts for status */
            if (ddma_param->desc_list[i].status.b.sts != 0)
            {
                /* Error occurred */
                USB_PRINT_ERROR2("usb_hc_xfer_ddma_complete: TX error %d on desc %d",
                                 ddma_param->desc_list[i].status.b.sts, i);
                status = -EIO;
            }
        }
    }

    if (is_in)
    {
        if (remaining_byte == 0)
        {
            chnl->xfer_param.actual_len = chnl->xfer_param.xfer_len;
        }
        else
        {

            chnl->xfer_param.actual_len = chnl->xfer_param.xfer_len - remaining_byte;
            if (chnl->xfer_param.actual_len % mps != 0)
            {
                chnl->xfer_param.remaining_len = 0; /* Short packet, mark transfer complete */
                goto end;
            }
            else
            {
                USB_PRINT_WARN1("usb_hc_xfer_ddma_complete: Incomplete transfer, remaining %d",
                                remaining_byte);
            }

        }
    }
    else
    {
        chnl->xfer_param.actual_len = chnl->xfer_param.xfer_len;
    }
    chnl->xfer_param.remaining_len -= chnl->xfer_param.actual_len;
end:
    USB_PRINT_INFO4("usb_hc_xfer_ddma_complete: ch(%d) actual_len(%d)-total_len(%d)-status(%d)",
                    chnl->info.num,
                    chnl->xfer_param.actual_len,
                    chnl->xfer_param.total_len,
                    status);

    return 0;
}

/**
 * \brief Stop DDMA transfer
 */
int usb_hc_xfer_ddma_stop(T_USB_HC_CHANNEL *chnl)
{
    uint8_t chnl_num = chnl->info.num;
    dwc_otg_hc_regs_t *hc_regs = REGS_HOST_CHANNELS(chnl_num);
    hcchar_data_t hcchar = {.d32 = 0};

    /* Disable channel */
    hcchar.d32 = DWC_READ_REG32(&hc_regs->hcchar);
    hcchar.b.chen = 0;
    hcchar.b.chdis = 1;
    DWC_WRITE_REG32(&hc_regs->hcchar, hcchar.d32);

    return 0;
}

/**
 * \brief Handle DDMA exception (BNA - Buffer Not Available)
 *
 * Reference: DWC_OTG_Host_Scatter_Gather_DMA_Register_Settings.md Section 12
 */
int usb_hc_xfer_ddma_exception_handle(T_USB_HC_CHANNEL *chnl)
{
    uint8_t chnl_num = chnl->info.num;
    dwc_otg_hc_regs_t *hc_regs = REGS_HOST_CHANNELS(chnl_num);
    hcint_data_t hcint = {.d32 = DWC_READ_REG32(&hc_regs->hcint)};
    T_USB_HC_XFER_DDMA_PARAM *ddma_param;
    int ret = 0;

    USB_PRINT_INFO2("usb_hc_xfer_ddma_exception_handle: ch(%d) hcint(0x%x)", chnl_num, hcint.d32);

    if (hcint.b.bna)
    {
        /* Buffer Not Available - descriptor was inactive */
        USB_PRINT_WARN1("usb_hc_xfer_ddma_exception_handle: BNA on channel %d", chnl_num);

        /* Re-enable descriptors */
        ddma_param = (T_USB_HC_XFER_DDMA_PARAM *)chnl->info.priv;
        if (ddma_param != NULL)
        {
            uint8_t i;
            for (i = 0; i < ddma_param->cnt; ++i)
            {
                ddma_param->desc_list[i].status.b.a = 1;
            }
        }
        __DSB();
        /* Re-enable channel */
        hcchar_data_t hcchar = {.d32 = 0};
        hcchar.d32 = DWC_READ_REG32(&hc_regs->hcchar);
        hcchar.b.chen = 1;
        hcchar.b.chdis = 0;
        DWC_WRITE_REG32(&hc_regs->hcchar, hcchar.d32);
    }

    return ret;
}