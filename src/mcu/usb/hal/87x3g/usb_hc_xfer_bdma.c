/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#include <stdlib.h>
#include <string.h>
#include "dwc_otg_regs.h"
#include "usb_hc.h"
#include "usb_hc_xfer_bdma.h"
#include "usb_utils.h"
#include "core_capacity.h"

#define USB_HC_BDMA_MAX_XFER_SIZE    (65535)

/**
 * \brief Initialize BDMA transfer for channel
 */
int usb_hc_xfer_bdma_init(T_USB_HC_CHANNEL *chnl)
{
    T_USB_HC_XFER_BDMA_PARAM *bdma_param;

    bdma_param = (T_USB_HC_XFER_BDMA_PARAM *)chnl->info.priv;
    if (bdma_param == NULL)
    {
        bdma_param = (T_USB_HC_XFER_BDMA_PARAM *)USB_HC_MALLOC(sizeof(T_USB_HC_XFER_BDMA_PARAM));
        if (bdma_param == NULL)
        {
            return -ENOMEM;
        }
        memset(bdma_param, 0, sizeof(T_USB_HC_XFER_BDMA_PARAM));
        chnl->info.priv = bdma_param;
    }

    chnl->xfer_param.max_xfer_len = USB_HC_BDMA_MAX_XFER_SIZE;

    return 0;
}

/**
 * \brief Deinitialize BDMA transfer for channel
 */
int usb_hc_xfer_bdma_deinit(T_USB_HC_CHANNEL *chnl)
{
    T_USB_HC_XFER_BDMA_PARAM *bdma_param;

    bdma_param = (T_USB_HC_XFER_BDMA_PARAM *)chnl->info.priv;
    if (bdma_param != NULL)
    {
        USB_HC_FREE(bdma_param);
        chnl->info.priv = NULL;
    }

    return 0;
}

/**
 * \brief Start BDMA transfer
 *
 * Reference: DWC_OTG_Host_Buffer_DMA_Register_Settings.md Section 1-4
 *
 * Register programming sequence:
 * 1. HCTSIZn - Transfer size, packet count, PID
 * 2. HCSPLTn - Split control (if applicable)
 * 3. HCCHARn - Channel characteristics with ChEna=1
 */
int usb_hc_xfer_bdma_start(T_USB_HC_CHANNEL *chnl, T_USB_HC_REQUEST *req)
{
    hctsiz_data_t hctsiz = {.d32 = 0};
    hcchar_data_t hcchar = {.d32 = 0};
    hcsplt_data_t hcsplt = {.d32 = 0};
    uint16_t num_packets = 0;
    uint8_t chnl_num = chnl->info.num;
    uint32_t max_xfer_size = chnl->xfer_param.max_xfer_len;
    uint16_t max_pkt_count = core_capacity_max_pkt_cnt_get();
    dwc_otg_hc_regs_t *hc_regs = REGS_HOST_CHANNELS(chnl_num);
    uint8_t dma_mode = core_capacity_dma_mode_get();
    int ret = 0;

    if (chnl->status != USB_HC_CH_STATUS_INITED && chnl->status != USB_HC_CH_STATUS_HALTED)
    {
        USB_PRINT_ERROR2("usb_hc_xfer_bdma_start: channel status error 0x%x-0x%x", chnl, chnl->status);
        return -EPERM;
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

    /* Handle ping for high-speed bulk/control OUT */
    if (chnl->info.do_ping && (dma_mode != DMA_MODE_NA))
    {
        hctsiz.b.dopng = 1;
    }

    /* Handle split transactions */
    if (chnl->info.split.b.enable)
    {
        num_packets = 1;
        if (chnl->info.split.b.complete_split && !chnl->info.ep.b.is_in)
        {
            chnl->xfer_param.xfer_len = 0;
        }
        else if (chnl->info.ep.b.is_in || chnl->xfer_param.xfer_len > chnl->info.ep.b.mps)
        {
            chnl->xfer_param.xfer_len = chnl->info.ep.b.mps;
        }
        else if (!chnl->info.ep.b.is_in && (chnl->xfer_param.xfer_len > USB_HC_SPLIT_MAX_XFER_LEN))
        {
            chnl->xfer_param.xfer_len = USB_HC_SPLIT_MAX_XFER_LEN;
        }
        hctsiz.b.xfersize = chnl->xfer_param.xfer_len;
    }
    else
    {
        /* Non-split transfer: control, bulk, interrupt, isochronous */
        if (chnl->info.ep.b.type == USB_EP_TYPE_CONTROL ||
            chnl->info.ep.b.type == USB_EP_TYPE_BULK)
        {
            if (chnl->xfer_param.remaining_len > max_xfer_size)
            {
                chnl->xfer_param.xfer_len = USB_UTILS_ALIGN_ROUNDDOWN(max_xfer_size, chnl->info.ep.b.mps);
            }

            if (chnl->xfer_param.xfer_len)
            {
                num_packets = (chnl->xfer_param.xfer_len + chnl->info.ep.b.mps - 1) / chnl->info.ep.b.mps;
                if (num_packets > max_pkt_count)
                {
                    num_packets = max_pkt_count;
                    chnl->xfer_param.xfer_len = num_packets * chnl->info.ep.b.mps;
                }
                if (chnl->info.ep.b.is_in)
                {
                    chnl->xfer_param.xfer_len = num_packets * chnl->info.ep.b.mps;
                }
            }
            else
            {
                num_packets = 1;
            }

            hctsiz.b.xfersize = chnl->xfer_param.xfer_len;
            hctsiz.b.pktcnt = num_packets;
            hctsiz.b.pid = chnl->info.data_toggle;
        }
        else if (chnl->info.ep.b.type == USB_EP_TYPE_INT ||
                 chnl->info.ep.b.type == USB_EP_TYPE_ISOC)
        {
            /* Interrupt/Isochronous transfer */
            if (chnl->xfer_param.remaining_len > max_xfer_size)
            {
                chnl->xfer_param.xfer_len = USB_UTILS_ALIGN_ROUNDDOWN(max_xfer_size, chnl->info.ep.b.mps);
            }

            num_packets = (chnl->xfer_param.xfer_len + chnl->info.ep.b.mps - 1) / chnl->info.ep.b.mps;
            if (num_packets == 0)
            {
                num_packets = 1;
            }

            hctsiz.b.xfersize = chnl->xfer_param.xfer_len;
            hctsiz.b.pktcnt = num_packets;
            hctsiz.b.pid = chnl->info.data_toggle;
        }
    }

    /* Program HCTSIZn register */
    DWC_WRITE_REG32(&hc_regs->hctsiz, hctsiz.d32);
    chnl->xfer_param.pkt_cnt = num_packets;

    /* Program DMA address */
    if (dma_mode != DMA_MODE_NA)
    {
        DWC_WRITE_REG32(&hc_regs->hcdma, chnl->xfer_param.buf);
    }

    /* Program split control register */
    if (chnl->info.split.b.enable)
    {
        hcsplt.d32 = DWC_READ_REG32(&hc_regs->hcsplt);
        hcsplt.b.spltena = 1;
        DWC_WRITE_REG32(&hc_regs->hcsplt, hcsplt.d32);
    }

    /* Program HCCHARn register - enable channel */
    hcchar.d32 = DWC_READ_REG32(&hc_regs->hcchar);
    hcchar.b.multicnt = 1;
    hcchar.b.chen = 1;
    hcchar.b.chdis = 0;
    DWC_WRITE_REG32(&hc_regs->hcchar, hcchar.d32);

    USB_PRINT_INFO7("usb_hc_xfer_bdma_start: ch(0x%x) xfer_len(%d)-remaining_len(%d)-xfersize(0x%x)-pktcnt(%d)-hcchar(0x%x)-hcdma(0x%x)",
                    chnl,
                    chnl->xfer_param.xfer_len,
                    chnl->xfer_param.remaining_len,
                    DWC_READ_REG32(&hc_regs->hctsiz),
                    num_packets,
                    DWC_READ_REG32(&hc_regs->hcchar),
                    DWC_READ_REG32(&hc_regs->hcdma));

    return ret;
}

/**
 * \brief Continue BDMA transfer (multi-packet continuation)
 */
int usb_hc_xfer_bdma_continue(T_USB_HC_CHANNEL *chnl)
{
    hctsiz_data_t hctsiz = {.d32 = 0};
    hcchar_data_t hcchar = {.d32 = 0};
    uint16_t num_packets = 0;
    uint8_t chnl_num = chnl->info.num;
    uint32_t max_xfer_size = chnl->xfer_param.max_xfer_len;
    uint16_t max_pkt_count = core_capacity_max_pkt_cnt_get();
    dwc_otg_hc_regs_t *hc_regs = REGS_HOST_CHANNELS(chnl_num);
    bool dma_mode = core_capacity_dma_mode_get();

    if (chnl->info.ep.b.type == USB_EP_TYPE_CONTROL ||
        chnl->info.ep.b.type == USB_EP_TYPE_BULK)
    {
        if (chnl->xfer_param.xfer_len > max_xfer_size)
        {
            chnl->xfer_param.xfer_len = USB_UTILS_ALIGN_ROUNDDOWN(max_xfer_size, chnl->info.ep.b.mps);
        }

        if (chnl->xfer_param.xfer_len)
        {
            num_packets = (chnl->xfer_param.xfer_len + chnl->info.ep.b.mps - 1) / chnl->info.ep.b.mps;
            if (num_packets > max_pkt_count)
            {
                num_packets = max_pkt_count;
                chnl->xfer_param.xfer_len = num_packets * chnl->info.ep.b.mps;
            }
        }
        else
        {
            num_packets = 1;
        }

        hctsiz.b.xfersize = chnl->xfer_param.xfer_len;
        hctsiz.b.pktcnt = num_packets;
        hctsiz.b.pid = chnl->info.data_toggle;
    }

    DWC_WRITE_REG32(&hc_regs->hctsiz, hctsiz.d32);
    chnl->xfer_param.pkt_cnt = num_packets;

    if (dma_mode != DMA_MODE_NA)
    {
        DWC_WRITE_REG32(&hc_regs->hcdma, chnl->xfer_param.buf);
    }

    if (chnl->info.split.b.enable)
    {
        hcsplt_data_t hcsplt;
        hcsplt.d32 = DWC_READ_REG32(&hc_regs->hcsplt);
        hcsplt.b.spltena = 1;
        DWC_WRITE_REG32(&hc_regs->hcsplt, hcsplt.d32);
    }

    hcchar.d32 = DWC_READ_REG32(&hc_regs->hcchar);
    hcchar.b.multicnt = 1;
    hcchar.b.chen = 1;
    hcchar.b.chdis = 0;
    DWC_WRITE_REG32(&hc_regs->hcchar, hcchar.d32);

    USB_PRINT_INFO4("usb_hc_xfer_bdma_continue: xfer_len(%d)-remaining_len(%d)-xfersize(0x%x)-pktcnt(%d)",
                    chnl->xfer_param.xfer_len,
                    chnl->xfer_param.remaining_len,
                    DWC_READ_REG32(&hc_regs->hctsiz),
                    num_packets);

    return 0;
}

/**
 * \brief Handle BDMA transfer completion
 *
 * Reference: DWC_OTG_Host_Buffer_DMA_Register_Settings.md Section 8
 */
int usb_hc_xfer_bdma_complete(T_USB_HC_CHANNEL *chnl, int status)
{
    uint8_t chnl_num = chnl->info.num;
    dwc_otg_hc_regs_t *hc_regs = REGS_HOST_CHANNELS(chnl_num);
    hctsiz_data_t hctsiz = {.d32 = 0};
    int sp = 0;

    /* Update transfer parameters based on hardware state */
    hctsiz.d32 = DWC_READ_REG32(&hc_regs->hctsiz);

    if (chnl->info.ep.b.is_in)
    {
        chnl->xfer_param.xfer_len -= hctsiz.b.xfersize;
    }
    chnl->xfer_param.actual_len += chnl->xfer_param.xfer_len;
    chnl->xfer_param.remaining_len -= chnl->xfer_param.xfer_len;
    chnl->xfer_param.buf += chnl->xfer_param.xfer_len;

    if (chnl->info.ep.b.is_in)
    {
        sp = (hctsiz.b.xfersize != 0);
    }

    /* Save data toggle */
    chnl->info.data_toggle = hctsiz.b.pid;

    USB_PRINT_INFO5("usb_hc_xfer_bdma_complete: xfer_len(%d)-actual_len(%d)-remaining_len(%d)-sp(%d)-status(%d)",
                    chnl->xfer_param.xfer_len,
                    chnl->xfer_param.actual_len,
                    chnl->xfer_param.remaining_len,
                    sp,
                    status);

    return 0;
}

/**
 * \brief Stop BDMA transfer
 */
int usb_hc_xfer_bdma_stop(T_USB_HC_CHANNEL *chnl)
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
 * \brief Handle BDMA exception (errors, BNA)
 */
int usb_hc_xfer_bdma_exception_handle(T_USB_HC_CHANNEL *chnl)
{
    uint8_t chnl_num = chnl->info.num;
    dwc_otg_hc_regs_t *hc_regs = REGS_HOST_CHANNELS(chnl_num);
    hcint_data_t hcint = {.d32 = DWC_READ_REG32(&hc_regs->hcint)};
    int ret = 0;

    USB_PRINT_INFO2("usb_hc_xfer_bdma_exception_handle: ch(%d) hcint(0x%x)", chnl_num, hcint.d32);

    if (hcint.b.ahberr)
    {
        /* AHB error */
        USB_PRINT_ERROR1("usb_hc_xfer_bdma_exception_handle: AHB error on channel %d", chnl_num);
        ret = -EIO;
    }

    return ret;
}
