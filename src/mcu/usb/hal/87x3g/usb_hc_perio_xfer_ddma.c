/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#include <stdlib.h>
#include <string.h>
#include "dwc_otg_regs.h"
#include "usb_hc.h"
#include "usb_hc_perio_xfer.h"
#include "usb_hc_xfer_ddma.h"
#include "usb_utils.h"
#include "usb_errno.h"
#include "core_capacity.h"
#include "cpu_setting.h"

#define DMA_DESC_NUM_MAX_GENERIC             (64)
#define DMA_DESC_NUM_MAX_HS_ISOC             (256)

#define USB_HC_ISO_DDMA_DBG  0  /* 1 = verbose ISO DDMA debug logs */

typedef struct _usb_hc_xfer_iso_ddma_param
{
    T_USB_HC_DDMA_DESC *desc_list;
    T_USB_HC_DDMA_DESC *desc_list_raw; /**< Original malloc pointer (pre-alignment) */
    uint16_t ntd_active;           /**< Active descriptor count */
    uint16_t td_first;      /**< Next descriptor to read back (completion scan) */
    uint16_t td_last;       /**< Next descriptor to fill */
    uint16_t ntd_max;       /**< Descriptor ring capacity */

    uint8_t intrvl_ms;
    uint8_t intrvl_sof;

    uint16_t frames_skip;

    uint8_t sched_info;
    uint8_t mc;

    uint32_t max_xfer_len;  /**< Max bytes per packet */
    uint8_t xfer_started;   /**< CHENA written once; set after first channel start */

} T_USB_HC_XFER_ISO_DDMA_PARAM;

/* ============================================================================
 * Internal helpers
 * ========================================================================= */

static uint16_t usb_hc_max_dma_desc_num_get(T_USB_HC_CHANNEL *chnl)
{
    T_HAL_USBH_SPEED speed = chnl->hc->dev_spd;
    uint8_t xfer_type = chnl->xfer_type;

    return (xfer_type == USB_EP_TYPE_ISOC && speed == HAL_USBH_SPEED_HIGH)
           ? DMA_DESC_NUM_MAX_HS_ISOC
           : DMA_DESC_NUM_MAX_GENERIC;
}

static uint16_t usb_hc_iso_xfer_frame_idx_to_desc_idx(T_USB_HC_CHANNEL *chnl, int frame_idx)
{
    T_HAL_USBH_SPEED speed = chnl->hc->dev_spd;

    if (speed == HAL_USBH_SPEED_HIGH)
    {
        /* Each full frame maps to a group of 8 consecutive descriptors */
        return (uint16_t)((frame_idx & (DMA_DESC_NUM_MAX_HS_ISOC / 8 - 1)) * 8);
    }
    else
    {
        return (uint16_t)(frame_idx & (DMA_DESC_NUM_MAX_GENERIC - 1));
    }
}

static uint16_t usb_hc_iso_xfer_ddma_start_desc_idx_calc(T_USB_HC_CHANNEL *chnl, uint8_t pkt_cnt)
{
    /* priv must be assigned before calling this */
    T_USB_HC_XFER_ISO_DDMA_PARAM *iso_ddma_param =
        (T_USB_HC_XFER_ISO_DDMA_PARAM *)chnl->iso_xfer_param.priv;
    uint16_t hfnum = (uint16_t)(DWC_READ_REG32(&REGS_HOST_GLOBAL->hfnum) & 0x3FFF);
    uint16_t start_desc_idx;

    if (chnl->hc->dev_spd == HAL_USBH_SPEED_HIGH)
    {
        /* strip microframe bits [2:0]; HFNUM[2:0] = micro-frame number in HS */
        uint16_t full_frame = hfnum & ~(uint16_t)0x7;
        uint16_t target = (uint16_t)((full_frame + iso_ddma_param->frames_skip) & 0x3FFF);
        target &= ~(uint16_t)0x7;
        start_desc_idx = usb_hc_iso_xfer_frame_idx_to_desc_idx(chnl, (target >> 3) & 63);
    }
    else
    {
#if USB_HC_ISO_DDMA_DBG
        USB_PRINT_INFO2(": hfnum=%d start_desc_idx=%d", hfnum,
                        iso_ddma_param->td_first);
#endif
        start_desc_idx = usb_hc_iso_xfer_frame_idx_to_desc_idx(
                             chnl, (hfnum + iso_ddma_param->frames_skip) & 63);
        // return iso_ddma_param->frames_skip;
    }
    start_desc_idx = USB_UTILS_ALIGN_ROUNDUP(start_desc_idx, pkt_cnt * 2) % iso_ddma_param->ntd_max;

    return start_desc_idx;

}

/* Descriptor-ring index step for one ISO packet, in desc-list units.
 * HS: polling is in microframes; the 256-entry ring is indexed by microframe -> step = polling.
 * FS: polling is in SOF frames; the 64-entry ring is indexed by SOF frame -> step = polling. */
RAM_TEXT_SECTION
static uint16_t usb_hc_iso_desc_step(T_USB_HC_CHANNEL *chnl)
{
    return (uint16_t)chnl->info.ep.b.polling;
}

RAM_TEXT_SECTION
static uint16_t usb_hc_desc_idx_inc(uint16_t ntd_max, uint16_t desc_idx, uint16_t inc)
{
    return (uint16_t)((desc_idx + inc) % ntd_max);
}

static uint16_t usb_hc_desc_idx_dec(uint16_t ntd_max, uint16_t desc_idx, uint16_t inc)
{
    return (uint16_t)((desc_idx + ntd_max - inc) % ntd_max);
}

static inline uint16_t usb_hc_iso_ddma_addr_align_calc(uint16_t ntd)
{
    uint16_t align = 1;
    uint8_t exponent = 0;
    while (ntd > 1)
    {
        ntd >>= 1;
        exponent++;
    }
    align = (uint16_t)(1 << (exponent + 3));

    return align;
}
/* ============================================================================
 * Init / Deinit
 * ========================================================================= */

int usb_hc_iso_xfer_ddma_init(T_USB_HC_CHANNEL *chnl)
{
    T_USB_HC_XFER_ISO_DDMA_PARAM *iso_ddma_param;
    T_HAL_USBH_SPEED speed = chnl->hc->dev_spd;
    uint32_t align = 512;

    iso_ddma_param = (T_USB_HC_XFER_ISO_DDMA_PARAM *)chnl->iso_xfer_param.priv;
    if (iso_ddma_param == NULL)
    {
        iso_ddma_param = (T_USB_HC_XFER_ISO_DDMA_PARAM *)USB_HC_MALLOC(
                             sizeof(T_USB_HC_XFER_ISO_DDMA_PARAM));
        if (iso_ddma_param == NULL)
        {
            return -ENOMEM;
        }
        memset(iso_ddma_param, 0, sizeof(T_USB_HC_XFER_ISO_DDMA_PARAM));

        iso_ddma_param->ntd_max = usb_hc_max_dma_desc_num_get(chnl);
        iso_ddma_param->max_xfer_len = (speed == HAL_USBH_SPEED_HIGH) ? 1024 : 1023;

        /* derive MC from wMaxPacketSize bits[12:11] for high-bandwidth HS ISOC */
        {
            uint8_t mc = (uint8_t)(((chnl->info.ep.b.mps >> 11) & 0x3) + 1);
            iso_ddma_param->mc = (mc > 3) ? 3 : mc;
        }

        /* adaptive frames_skip based on current micro-frame position */
        if (speed == HAL_USBH_SPEED_HIGH)
        {
            uint16_t hfnum = (uint16_t)(DWC_READ_REG32(&REGS_HOST_GLOBAL->hfnum) & 0x3FFF);
            // iso_ddma_param->frames_skip = ((hfnum & 0x7) >= 5) ? (2 * 8) : (1 * 8);
            iso_ddma_param->frames_skip = (5 * 8);
        }
        else
        {
            iso_ddma_param->frames_skip = 5;
        }

        align = usb_hc_iso_ddma_addr_align_calc(iso_ddma_param->ntd_max);
        /* TODO: HS ISOC desc list (256*8=2048 B) should be 512-byte aligned for AHB bursts */
        iso_ddma_param->desc_list_raw = (T_USB_HC_DDMA_DESC *)USB_HC_MALLOC(
                                            iso_ddma_param->ntd_max * sizeof(T_USB_HC_DDMA_DESC) + align);
        if (iso_ddma_param->desc_list_raw == NULL)
        {
            USB_HC_FREE(iso_ddma_param);
            return -ENOMEM;
        }

        iso_ddma_param->desc_list = (T_USB_HC_DDMA_DESC *)USB_UTILS_ALIGN_ROUNDUP(
                                        (uint32_t)iso_ddma_param->desc_list_raw, align);

        memset(iso_ddma_param->desc_list, 0,
               iso_ddma_param->ntd_max * sizeof(T_USB_HC_DDMA_DESC));

        /* priv must be set before calling start_desc_idx_calc,
         * which reads iso_ddma_param->frames_skip via chnl->iso_xfer_param.priv */
        chnl->iso_xfer_param.priv = iso_ddma_param;

        iso_ddma_param->td_first = usb_hc_iso_xfer_ddma_start_desc_idx_calc(chnl,
                                                                            chnl->iso_xfer_param.pkt_cnt);
        iso_ddma_param->td_last  = iso_ddma_param->td_first;
    }

    chnl->iso_xfer_param.priv = iso_ddma_param;

#if USB_HC_ISO_DDMA_DBG
    USB_PRINT_INFO5("usb_hc_iso_xfer_ddma_init: ch(%d) ntd_max(%d) max_xfer_len(%d) mc(%d) align(%d)",
                    chnl->info.num, iso_ddma_param->ntd_max,
                    iso_ddma_param->max_xfer_len, iso_ddma_param->mc, align);
    USB_PRINT_INFO5("usb_hc_iso_xfer_ddma_init: frames_skip(%d) td_first(%d) td_last(%d) desc_list(0x%x), hfnum(0x%x)",
                    iso_ddma_param->frames_skip, iso_ddma_param->td_first,
                    iso_ddma_param->td_last, iso_ddma_param->desc_list,
                    (uint16_t)(DWC_READ_REG32(&REGS_HOST_GLOBAL->hfnum) & 0x3FFF));
    USB_PRINT_INFO2("usb_hc_iso_xfer_ddma_init: iso_xfer_param(0x%x) pkt_cnt(%d)",
                    &chnl->iso_xfer_param, chnl->iso_xfer_param.pkt_cnt);
#endif

    return 0;
}

int usb_hc_iso_xfer_ddma_deinit(T_USB_HC_CHANNEL *chnl)
{
    T_USB_HC_XFER_ISO_DDMA_PARAM *iso_ddma_param;


    iso_ddma_param = (T_USB_HC_XFER_ISO_DDMA_PARAM *)chnl->iso_xfer_param.priv;
    if (iso_ddma_param != NULL)
    {
        if (iso_ddma_param->desc_list_raw != NULL)
        {
            USB_HC_FREE(iso_ddma_param->desc_list_raw);
            iso_ddma_param->desc_list_raw = NULL;
            iso_ddma_param->desc_list = NULL;
        }
        USB_HC_FREE(iso_ddma_param);
        chnl->iso_xfer_param.priv = NULL;
    }


    return 0;
}

/* ============================================================================
 * Debug helpers
 * ========================================================================= */

#if USB_HC_ISO_DDMA_DBG
static void usb_hc_perio_frlist_dump(T_USB_HC_CHANNEL *chnl)
{
    T_USB_HC *hcd = chnl->hc;
    T_USB_HC_PERIO_FRLIST *frlist = &hcd->frame_list;
    uint8_t i;

    USB_PRINT_INFO1("=== frlist(0x%x) entries ===", (uint32_t)frlist->entry);
    for (i = 0; i < USB_HC_FRAME_LIST_SIZE; i += 4)
    {
        USB_PRINT_INFO6("  [%2d-%2d] 0x%08x 0x%08x 0x%08x 0x%08x",
                        i, i + 3,
                        frlist->entry[i],
                        frlist->entry[i + 1],
                        frlist->entry[i + 2],
                        frlist->entry[i + 3]);
    }
    USB_PRINT_INFO0("=== frlist dump end ===");
}

static void usb_hc_iso_ddma_dump_desc_list(T_USB_HC_CHANNEL *chnl)
{
    T_USB_HC_XFER_ISO_DDMA_PARAM *iso_ddma_param =
        (T_USB_HC_XFER_ISO_DDMA_PARAM *)chnl->iso_xfer_param.priv;
    uint16_t i;

    if (!iso_ddma_param || !iso_ddma_param->desc_list)
    {
        return;
    }

    USB_PRINT_INFO6("=== ch(%d) desc_list(0x%x) ntd_max=%d td_first=%d td_last=%d, hcdma 0x%x ===",
                    chnl->info.num, iso_ddma_param->desc_list,
                    iso_ddma_param->ntd_max,
                    iso_ddma_param->td_first, iso_ddma_param->td_last,
                    DWC_READ_REG32(&REGS_HOST_CHANNELS(chnl->info.num)->hcdma));
    USB_PRINT_INFO3("=== hcchar 0x%x hctsiz 0x%x hfrnum 0x%x ====",
                    DWC_READ_REG32(&REGS_HOST_CHANNELS(chnl->info.num)->hcchar),
                    DWC_READ_REG32(&REGS_HOST_CHANNELS(chnl->info.num)->hctsiz),
                    (uint16_t)(DWC_READ_REG32(&REGS_HOST_GLOBAL->hfnum) & 0x3FFF));

    if (iso_ddma_param->td_last > iso_ddma_param->td_first)
    {
        for (i = iso_ddma_param->td_first; i < iso_ddma_param->td_last; i++)
        {
            USB_PRINT_INFO5("  [%3d] buf=0x%08x n_bytes=%4d a=%d ioc=%d",
                            i,
                            iso_ddma_param->desc_list[i].buf,
                            iso_ddma_param->desc_list[i].status.b_isoc.n_bytes,
                            iso_ddma_param->desc_list[i].status.b_isoc.a,
                            iso_ddma_param->desc_list[i].status.b_isoc.ioc);
            USB_PRINT_INFO2("        sts=%d raw=0x%08x",
                            iso_ddma_param->desc_list[i].status.b_isoc.sts,
                            iso_ddma_param->desc_list[i].status.d32);
        }
    }
    else
    {
        for (i = iso_ddma_param->td_first; i < iso_ddma_param->ntd_max; i++)
        {
            USB_PRINT_INFO5("  [%3d] buf=0x%08x n_bytes=%4d a=%d ioc=%d",
                            i,
                            iso_ddma_param->desc_list[i].buf,
                            iso_ddma_param->desc_list[i].status.b_isoc.n_bytes,
                            iso_ddma_param->desc_list[i].status.b_isoc.a,
                            iso_ddma_param->desc_list[i].status.b_isoc.ioc);
            USB_PRINT_INFO2("        sts=%d raw=0x%08x",
                            iso_ddma_param->desc_list[i].status.b_isoc.sts,
                            iso_ddma_param->desc_list[i].status.d32);
        }
        for (i = 0; i < iso_ddma_param->td_last; i++)
        {
            USB_PRINT_INFO5("  [%3d] buf=0x%08x n_bytes=%4d a=%d ioc=%d",
                            i,
                            iso_ddma_param->desc_list[i].buf,
                            iso_ddma_param->desc_list[i].status.b_isoc.n_bytes,
                            iso_ddma_param->desc_list[i].status.b_isoc.a,
                            iso_ddma_param->desc_list[i].status.b_isoc.ioc);
            USB_PRINT_INFO2("        sts=%d raw=0x%08x",
                            iso_ddma_param->desc_list[i].status.b_isoc.sts,
                            iso_ddma_param->desc_list[i].status.d32);
        }
    }

    USB_PRINT_INFO1("=== ch(%d) desc_list dump end ===", chnl->info.num);
}
#else
#define usb_hc_perio_frlist_dump(chnl)         ((void)0)
#define usb_hc_iso_ddma_dump_desc_list(chnl)   ((void)0)
#endif

/* ============================================================================
 * Descriptor chain fill
 * ========================================================================= */


RAM_TEXT_SECTION
static int usb_hc_iso_ddma_init_desc_chain(T_USB_HC_CHANNEL *chnl, uint8_t buf_num)
{
    T_USB_HC_ISO_XFER_PARAM *iso_xfer_param = &chnl->iso_xfer_param;
    T_USB_HC_XFER_ISO_DDMA_PARAM *iso_ddma_param;
    T_USB_HC_ISO_PKT_INFO *pkt_info;
    uint8_t *buf;
    uint8_t pkt_cnt;
    uint16_t step;
    uint16_t start_idx;
    uint16_t desc_idx;
    uint32_t xfer_len;
    uint8_t i;

    /* assign iso_ddma_param BEFORE any use of it */
    iso_ddma_param = (T_USB_HC_XFER_ISO_DDMA_PARAM *)iso_xfer_param->priv;
    if (iso_ddma_param == NULL)
    {
        return -ENOENT;
    }
    if (iso_ddma_param->desc_list == NULL)
    {
        return -ENOMEM;
    }

    pkt_info = (buf_num == 0) ? iso_xfer_param->pkt_info0 : iso_xfer_param->pkt_info1;
    buf      = (buf_num == 0) ? iso_xfer_param->buf0      : iso_xfer_param->buf1;
    pkt_cnt  = iso_xfer_param->pkt_cnt;

    /* HS: one SOF frame = 8 micro-frame descriptor slots -> multiply by 8 */
    step = usb_hc_iso_desc_step(chnl);

    // /* Prevent overfilling the descriptor ring */
    if (iso_ddma_param->ntd_active + pkt_cnt > iso_ddma_param->ntd_max)
    {
        USB_PRINT_ERROR3("usb_hc_iso_ddma_init_desc_chain: ring full ntd=%d pkt_cnt=%d ntd_max=%d",
                         iso_ddma_param->ntd_active, pkt_cnt, iso_ddma_param->ntd_max);
        return -EBUSY;
    }

    start_idx = iso_ddma_param->td_last;
    desc_idx  = start_idx;

#if USB_HC_ISO_DDMA_DBG
    USB_PRINT_INFO5("usb_hc_iso_ddma_init_desc_chain: ch(%d) buf_num(%d) start_idx(%d) step(%d) pkt_cnt(%d)",
                    chnl->info.num, buf_num, start_idx, step, pkt_cnt);
#endif

    /* Pass 1: write buf/n_bytes/ioc -- do NOT set A bit yet */
    for (i = 0; i < pkt_cnt; i++)
    {
        xfer_len = pkt_info[i].length;
        if (xfer_len > iso_ddma_param->max_xfer_len)
        {
            xfer_len = iso_ddma_param->max_xfer_len;
        }

        iso_ddma_param->desc_list[desc_idx].status.d32 = 0;
        iso_ddma_param->desc_list[desc_idx].status.b_isoc.n_bytes = xfer_len;
        iso_ddma_param->desc_list[desc_idx].buf = (uint32_t)(buf + pkt_info[i].offset);
        iso_ddma_param->ntd_active++;

        if (i == pkt_cnt - 1)
        {
            iso_ddma_param->desc_list[desc_idx].status.b_isoc.ioc = 1;  /* IOC bit, not "active" */
            break;
        }

        // USB_PRINT_INFO4("  [fill] desc[%d]: buf(0x%x) n_bytes(%d) ioc(%d)",
        //                 desc_idx, iso_ddma_param->desc_list[desc_idx].buf,
        //                 xfer_len, (i == pkt_cnt - 1) ? 1 : 0);

        desc_idx = usb_hc_desc_idx_inc(iso_ddma_param->ntd_max, desc_idx, step);
    }

    /* Memory barrier: ensure buf/n_bytes/ioc are visible to hardware before A=1 */
    __DSB();

    /* Pass 2: activate from start_idx for exactly pkt_cnt descriptors */
    desc_idx = start_idx;
    for (i = 0; i < pkt_cnt; i++)
    {
        iso_ddma_param->desc_list[desc_idx].status.b_isoc.a = 1;
#if USB_HC_ISO_DDMA_DBG
        USB_PRINT_INFO3("  [activate] desc[%d]: A=1 0x%x 0x%x", desc_idx,
                        iso_ddma_param->desc_list[desc_idx].status.d32,
                        iso_ddma_param->desc_list[desc_idx].buf);
#endif
        desc_idx = usb_hc_desc_idx_inc(iso_ddma_param->ntd_max, desc_idx, step);
        __DSB();
    }

    /* desc_idx now points to the next empty slot -- use it directly */
    iso_ddma_param->td_last = desc_idx;

#if USB_HC_ISO_DDMA_DBG
    USB_PRINT_INFO4("usb_hc_iso_ddma_init_desc_chain: done ch(%d) ntd(%d) td_last(%d) buf_num(%d)",
                    chnl->info.num, iso_ddma_param->ntd_active, iso_ddma_param->td_last, buf_num);
#endif

    return 0;
}

/* ============================================================================
 * Channel start
 * ========================================================================= */

int usb_hc_iso_xfer_ddma_start(T_USB_HC_CHANNEL *chnl)
{
    T_USB_HC *hcd = chnl->hc;
    hcchar_data_t   hcchar  = {.d32 = 0};
    hcsplt_data_t   hcsplt  = {.d32 = 0};
    hctsiz_data_t   hctsiz  = {.d32 = 0};
    hcintmsk_data_t hcintmsk = {.d32 = 0};
    uint8_t  chnl_num = chnl->info.num;
    dwc_otg_hc_regs_t *hc_regs = REGS_HOST_CHANNELS(chnl_num);
    T_USB_HC_ISO_XFER_PARAM      *iso_xfer_param  = &chnl->iso_xfer_param;
    T_USB_HC_XFER_ISO_DDMA_PARAM *iso_ddma_param;
    uint8_t intrvl_full_sof = 0;
    uint8_t sched_info = 0;
    int ret;

    if (chnl->status != USB_HC_CH_STATUS_INITED &&
        chnl->status != USB_HC_CH_STATUS_HALTED)
    {
        USB_PRINT_ERROR2("usb_hc_iso_xfer_ddma_start: channel status error 0x%x-0x%x",
                         chnl, chnl->status);
        return -EPERM;
    }

    /* assign iso_ddma_param at the top, before ANY access */
    iso_ddma_param = (T_USB_HC_XFER_ISO_DDMA_PARAM *)iso_xfer_param->priv;
    if (iso_ddma_param == NULL)
    {
        USB_PRINT_ERROR1("usb_hc_iso_xfer_ddma_start: iso_ddma_param NULL on ch %d", chnl_num);
        return -ENOENT;
    }

    chnl->info.data_toggle = USB_PID_DATA0;
    chnl->status = USB_HC_CH_STATUS_IN_PROGRESS;

    if (iso_xfer_param->pkt_cnt == 0)
    {
        iso_xfer_param->pkt_cnt = 1;
    }

#if USB_HC_ISO_DDMA_DBG
    USB_PRINT_INFO5("usb_hc_iso_xfer_ddma_start: ISO mode - "
                    "buf0(0x%x) buf1(0x%x) data_per_frame(%d) pkt_cnt(%d) proc_buf(%d)",
                    iso_xfer_param->buf0,
                    iso_xfer_param->buf1,
                    iso_xfer_param->data_per_frame,
                    iso_xfer_param->pkt_cnt,
                    iso_xfer_param->proc_buf_num);
#endif

    /* Fill descriptors for both ping-pong buffers */
    /* check each call independently */
    ret = usb_hc_iso_ddma_init_desc_chain(chnl, 0);
    if (ret != 0)
    {
        USB_PRINT_ERROR1("usb_hc_iso_xfer_ddma_start: init desc chain buf0 failed %d", ret);
        return ret;
    }
    ret = usb_hc_iso_ddma_init_desc_chain(chnl, 1);
    if (ret != 0)
    {
        USB_PRINT_ERROR1("usb_hc_iso_xfer_ddma_start: init desc chain buf1 failed %d", ret);
        return ret;
    }

    /* ISOC channel is started only once; subsequent calls only replenish descriptors */
    if (iso_ddma_param->xfer_started)
    {
        USB_PRINT_INFO1("usb_hc_iso_xfer_ddma_start: ch %d already running, descriptors replenished",
                        chnl_num);
        return 0;
    }

    /* ---- First-time channel start ---- */

    if (chnl->info.split.b.enable)
    {
        hcsplt.d32 = DWC_READ_REG32(&hc_regs->hcsplt);
        hcsplt.b.spltena = 1;
        DWC_WRITE_REG32(&hc_regs->hcsplt, hcsplt.d32);
    }

    /* Compute SCHINFO (micro-frame schedule bitmap) and intrvl_full_sof */
    if (hcd->dev_spd == HAL_USBH_SPEED_HIGH)
    {
        if (chnl->info.ep.b.polling < 8)
        {
            /* Sub-frame interval: schedule within one SOF */
            uint8_t intrvl_usof = chnl->info.ep.b.polling;
            intrvl_full_sof = 1;
            sched_info = 0;
            for (uint8_t i = 0; i < 8; i += intrvl_usof)
            {
                sched_info |= (uint8_t)(1 << i);
            }
        }
        else
        {
            /* Interval spans one or more full SOF frames */
            intrvl_full_sof = chnl->info.ep.b.polling / 8;
            sched_info = 1;
        }
    }
    else
    {
        intrvl_full_sof = chnl->info.ep.b.polling;
        sched_info = 0xff;  /* FS/LS: schedule every micro-frame slot */
    }

#if USB_HC_ISO_DDMA_DBG
    USB_PRINT_INFO2("usb_hc_iso_xfer_ddma_start: intrvl_full_sof(%d) sched_info(0x%02x)",
                    intrvl_full_sof, sched_info);
#endif

    /* Write FrameList and enable periodic scheduling */
    usb_hc_perio_frlist_update(chnl, 1);

    /* HCTSIZ: NTD = descriptor ring size - 1, SCHINFO, PID=DATA0 */
    hctsiz.b_ddma.schinfo = sched_info;
    hctsiz.b_ddma.ntd = iso_ddma_param->ntd_max - 1;
    hctsiz.b_ddma.pid = chnl->info.data_toggle;
    DWC_WRITE_REG32(&hc_regs->hctsiz, hctsiz.d32);
#if USB_HC_ISO_DDMA_DBG
    USB_PRINT_INFO4("usb_hc_iso_xfer_ddma_start: HCTSIZ(0x%x) ntd(%d) schinfo(0x%02x) pid(%d)",
                    hctsiz.d32, hctsiz.b_ddma.ntd,
                    hctsiz.b_ddma.schinfo, hctsiz.b_ddma.pid);
#endif

    /* HCDMA: base address of descriptor ring (fixed for channel lifetime) */
    DWC_WRITE_REG32(&hc_regs->hcdma, (uint32_t)iso_ddma_param->desc_list);
#if USB_HC_ISO_DDMA_DBG
    USB_PRINT_INFO2("usb_hc_iso_xfer_ddma_start: HCDMA(0x%x) desc_list(0x%x)",
                    DWC_READ_REG32(&hc_regs->hcdma), iso_ddma_param->desc_list);
#endif

    /* ISOC DDMA interrupt mask: XferCompl + FrmOvrun + ACK required;
     * CHHLTD is NOT set -- ISOC channel must not halt on completion */
    hcintmsk.d32 = DWC_READ_REG32(&hc_regs->hcintmsk);
    hcintmsk.b.xfercompl = 1;
    // hcintmsk.b.frmovrun  = 1;
    // hcintmsk.b.ack       = 1;
    hcintmsk.b.chhltd    = 1;
    // hcintmsk.b.bna       = 1;   /* DDMA ring-wrap: BNA halts channel; handler re-enables it */
    // hcintmsk.b.frm_list_roll = 1;
    if (chnl->info.ep.b.is_in)
    {
        hcintmsk.b.xacterr = 1;
        hcintmsk.b.bblerr  = 1;
    }
    DWC_WRITE_REG32(&hc_regs->hcintmsk, hcintmsk.d32);
#if USB_HC_ISO_DDMA_DBG
    USB_PRINT_INFO5("usb_hc_iso_xfer_ddma_start: HCINTMSK(0x%x) xfercompl(%d) frmovrun(%d) ack(%d) chhltd(%d)",
                    hcintmsk.d32, hcintmsk.b.xfercompl, hcintmsk.b.frmovrun,
                    hcintmsk.b.ack, hcintmsk.b.chhltd);
#endif

    /* HCCHAR: set MC and enable channel -- written exactly once for ISOC */
    hcchar.d32 = DWC_READ_REG32(&hc_regs->hcchar);
    hcchar.b.multicnt = iso_ddma_param->mc;
    hcchar.b.chen  = 1;
    hcchar.b.chdis = 0;
    hcchar.b.oddfrm = 0;
    DWC_WRITE_REG32(&hc_regs->hcchar, hcchar.d32);
#if USB_HC_ISO_DDMA_DBG
    USB_PRINT_INFO4("usb_hc_iso_xfer_ddma_start: HCCHAR(0x%x) multicnt(%d) chen(%d) chdis(%d)",
                    hcchar.d32, hcchar.b.multicnt, hcchar.b.chen, hcchar.b.chdis);
#endif

    iso_ddma_param->xfer_started = 1;  /* CHENA must not be written again */

    //usb_hc_iso_ddma_dump_desc_list(chnl);

    USB_PRINT_INFO4("usb_hc_iso_xfer_ddma_start: ch(%d) started -- hcdma(0x%x) hctsiz(0x%x) hcchar(0x%x)",
                    chnl_num,
                    DWC_READ_REG32(&hc_regs->hcdma),
                    DWC_READ_REG32(&hc_regs->hctsiz),
                    DWC_READ_REG32(&hc_regs->hcchar));

    return 0;
}

int usb_hc_iso_xfer_ddma_stop(T_USB_HC_CHANNEL *chnl)
{
    uint8_t chnl_num = chnl->info.num;
    dwc_otg_hc_regs_t *hc_regs = REGS_HOST_CHANNELS(chnl_num);
    hcchar_data_t hcchar = {.d32 = 0};
    T_USB_HC_XFER_ISO_DDMA_PARAM *iso_ddma_param;

    iso_ddma_param = (T_USB_HC_XFER_ISO_DDMA_PARAM *)chnl->iso_xfer_param.priv;

    /* Remove this channel from the periodic FrameList so the scheduler stops
     * issuing transactions for it (reverse of the enable in _start). */
    usb_hc_perio_frlist_update(chnl, 0);

    /* Halt the channel. ISOC enables CHENA exactly once in _start, so disable
     * it here. Mirrors usb_hc_xfer_ddma_stop: request disable, do not block. */
    hcchar.d32 = DWC_READ_REG32(&hc_regs->hcchar);
    hcchar.b.chen = 0;
    hcchar.b.chdis = 1;
    DWC_WRITE_REG32(&hc_regs->hcchar, hcchar.d32);

    /* Mask and clear all pending interrupts for this channel. */
    DWC_WRITE_REG32(&hc_regs->hcintmsk, 0);
    DWC_WRITE_REG32(&hc_regs->hcint, 0xFFFFFFFF);

    /* Reset DDMA ring tracking so a subsequent _start re-arms cleanly. */
    if (iso_ddma_param != NULL)
    {
        iso_ddma_param->xfer_started = 0;
        iso_ddma_param->ntd_active   = 0;
        iso_ddma_param->td_first     = 0;
        iso_ddma_param->td_last      = 0;
    }

    chnl->status = USB_HC_CH_STATUS_INITED;

    USB_PRINT_INFO1("usb_hc_iso_xfer_ddma_stop: ch(%d) stopped", chnl_num);

    return 0;
}

/* ============================================================================
 * Exception handling
 * ========================================================================= */

RAM_TEXT_SECTION
int usb_hc_iso_xfer_ddma_exception_handle(T_USB_HC_CHANNEL *chnl)
{
    uint8_t chnl_num = chnl->info.num;
    dwc_otg_hc_regs_t *hc_regs = REGS_HOST_CHANNELS(chnl_num);
    hcint_data_t hcint = {.d32 = DWC_READ_REG32(&hc_regs->hcint)};
    int ret = 0;

    USB_PRINT_INFO2("usb_hc_perio_xfer_ddma_exception_handle: ch(%d) hcint(0x%x)",
                    chnl_num, hcint.d32);

    if (hcint.b.bna)
    {
        USB_PRINT_INFO1("usb_hc_perio_xfer_ddma_exception_handle: BNA on channel %d",
                        chnl_num);
        ret = -EAGAIN;
    }

    /* FRMOVRUN: the scheduling window was missed; flag for retry */
    if (hcint.b.frmovrun)
    {
        USB_PRINT_WARN1("usb_hc_perio_xfer_ddma_exception_handle: FrameOverrun on channel %d",
                        chnl_num);
        ret = -EAGAIN;
    }

    if (hcint.b.xacterr)
    {
        USB_PRINT_ERROR1("usb_hc_perio_xfer_ddma_exception_handle: Transaction error on channel %d",
                         chnl_num);
        ret = -EIO;
    }

    if (hcint.b.bblerr)
    {
        USB_PRINT_ERROR1("usb_hc_perio_xfer_ddma_exception_handle: Babble error on channel %d",
                         chnl_num);
        ret = -EIO;
    }

    if (hcint.b.stall)
    {
        USB_PRINT_ERROR1("usb_hc_perio_xfer_ddma_exception_handle: STALL on channel %d",
                         chnl_num);
        ret = -EIO;
    }

    return ret;
}

/* ============================================================================
 * Periodic schedule helpers
 * ========================================================================= */

int usb_hc_perio_schedule_enable(uint32_t
                                 flbaddr)
{
    DWC_WRITE_REG32(&REGS_HOST_GLOBAL->hflbaddr, flbaddr);
    __DSB();
    hcfg_data_t hcfg = {.d32 = DWC_READ_REG32(&REGS_HOST_GLOBAL->hcfg)};

    hcfg.b.perschedena = 1;
    hcfg.b.frlisten    = HCFG_FRLISTEN;  /* FRLISTEN_64 -- must match USB_HC_FRAME_LIST_SIZE=64 */
    DWC_WRITE_REG32(&REGS_HOST_GLOBAL->hcfg, hcfg.d32);

#if USB_HC_ISO_DDMA_DBG
    USB_PRINT_INFO1("usb_hc_perio_schedule_enable: hcfg(0x%x)",
                    DWC_READ_REG32(&REGS_HOST_GLOBAL->hcfg));
#endif
    return 0;
}

int usb_hc_perio_schedule_disable(void)
{
    hcfg_data_t hcfg = {.d32 = DWC_READ_REG32(&REGS_HOST_GLOBAL->hcfg)};

    hcfg.b.perschedena = 0;
    DWC_WRITE_REG32(&REGS_HOST_GLOBAL->hcfg, hcfg.d32);

    return 0;
}

/* Interval is derived from the channel so callers don't need to pass it. */
int usb_hc_perio_frlist_update(T_USB_HC_CHANNEL *chnl, uint8_t enable)
{
    T_USB_HC *hcd = chnl->hc;
    uint8_t chnl_num = chnl->info.num;
    T_USB_HC_PERIO_FRLIST *frlist = &hcd->frame_list;
    hcfg_data_t hcfg;
    uint8_t intrvl_full_sof;
    uint8_t i;

    if (chnl_num >= USB_HC_CHANNEL_MAX)
    {
        return -EINVAL;
    }

    /* Derive FrameList step from channel interval */
    if (hcd->dev_spd == HAL_USBH_SPEED_HIGH)
    {
        intrvl_full_sof = (chnl->info.ep.b.polling < 8)
                          ? 1
                          : (uint8_t)(chnl->info.ep.b.polling / 8);
    }
    else
    {
        intrvl_full_sof = chnl->info.ep.b.polling;
    }
    if (intrvl_full_sof == 0)
    {
        intrvl_full_sof = 1;
    }

    // /* ISOC enable -- start from td_first-aligned frame to avoid first-packet delay */
    // if (enable && chnl->xfer_type == USB_EP_TYPE_ISOC)
    // {
    //     T_USB_HC_XFER_ISO_DDMA_PARAM *iso_p =
    //         (T_USB_HC_XFER_ISO_DDMA_PARAM *)chnl->iso_xfer_param.priv;
    //     uint8_t start = 0;
    //     if (iso_p != NULL)
    //     {
    //         start = (uint8_t)((iso_p->td_first /
    //             (hcd->dev_spd == HAL_USBH_SPEED_HIGH ? 8u : 1u)) % USB_HC_FRAME_LIST_SIZE);
    //         start = (uint8_t)((start / intrvl_full_sof) * intrvl_full_sof);
    //     }
    //     i = start;
    //     do
    //     {
    //         frlist->entry[i] |= (uint32_t)(1 << chnl_num);
    //         i = (uint8_t)((i + intrvl_full_sof) % USB_HC_FRAME_LIST_SIZE);
    //     } while (i != start);
    // }
    // else
    // {
    /* disable path or non-ISOC: iterate from index 0 */
    for (i = 0; i < USB_HC_FRAME_LIST_SIZE; i += intrvl_full_sof)
    {
        if (enable)
        {
            frlist->entry[i] |= (uint32_t)(1 << chnl_num);
        }
        else
        {
            frlist->entry[i] &= ~(uint32_t)(1 << chnl_num);
        }
    }
    // }
    __DSB();
    /* write HFLBADDR only on first enable, atomically before HCFG.PERSCHEDENA */
    hcfg.d32 = DWC_READ_REG32(&REGS_HOST_GLOBAL->hcfg);
    if (!hcfg.b.perschedena)
    {
        usb_hc_perio_schedule_enable((uint32_t)frlist->entry);
    }

    USB_PRINT_INFO3("usb_hc_perio_frlist_update: chnl(%d) enable(%d) hflbaddr(0x%x)",
                    chnl_num, enable, (uint32_t)frlist->entry);

    usb_hc_perio_frlist_dump(chnl);

    return 0;
}

/* ============================================================================
 * ISO Transfer completion (ping-pong buffer model)
 * ========================================================================= */

RAM_TEXT_SECTION
int usb_hc_iso_xfer_ddma_pkt_update(T_USB_HC_CHANNEL *chnl)
{
    T_USB_HC_ISO_XFER_PARAM      *iso_xfer_param = &chnl->iso_xfer_param;
    T_USB_HC_XFER_ISO_DDMA_PARAM *iso_ddma_param;
    T_USB_HC_ISO_PKT_INFO        *pkt_info;
    host_dma_desc_sts_t desc_sts = {.d32 = 0};
    uint8_t buf_num;
    uint8_t pkt_cnt;
    uint16_t step;
    uint16_t desc_idx;
    uint8_t i;

    iso_ddma_param = (T_USB_HC_XFER_ISO_DDMA_PARAM *)chnl->iso_xfer_param.priv;
    if (iso_ddma_param == NULL)
    {
        return -ENOENT;
    }

    /* derive buf_num from the channel's current processing buffer */
    buf_num  = iso_xfer_param->proc_buf_num;
    pkt_cnt  = iso_xfer_param->pkt_cnt;
    pkt_info = (buf_num == 0) ? iso_xfer_param->pkt_info0 : iso_xfer_param->pkt_info1;

    /* step must match the fill step */
    step     = usb_hc_iso_desc_step(chnl);
    desc_idx = iso_ddma_param->td_first;

#if USB_HC_ISO_DDMA_DBG
    USB_PRINT_INFO4("usb_hc_iso_xfer_ddma_pkt_update: ch(%d) buf_num(%d) td_first(%d) pkt_cnt(%d)",
                    chnl->info.num, buf_num, iso_ddma_param->td_first, pkt_cnt);
#endif

    for (i = 0; i < pkt_cnt; i++)
    {
        uint16_t remainder = 0;
        desc_sts.d32 = iso_ddma_param->desc_list[desc_idx].status.d32;

        if (desc_sts.b_isoc.sts == 0)
        {
            if (chnl->info.ep.b.is_in)
            {
                remainder = desc_sts.b_isoc.n_bytes;
            }
            pkt_info[i].actual = pkt_info[i].length - remainder;
            pkt_info[i].status = ESUCCESS;
        }
        else
        {
            pkt_info[i].actual = 0;
            pkt_info[i].status = -EIO;
        }

#if USB_HC_ISO_DDMA_DBG
        USB_PRINT_INFO5("  [readback] desc[%d]: sts(%d) n_bytes(%d) length(%d) actual(%d)",
                        desc_idx, desc_sts.b_isoc.sts, desc_sts.b_isoc.n_bytes,
                        pkt_info[i].length, pkt_info[i].actual);
#endif

        /* advance through ring by the correct step */
        desc_idx = usb_hc_desc_idx_inc(iso_ddma_param->ntd_max, desc_idx, step);
    }

    /* Advance td_first past the descriptors just consumed */
    iso_ddma_param->td_first = desc_idx;
    iso_ddma_param->ntd_active -= pkt_cnt;

#if USB_HC_ISO_DDMA_DBG
    USB_PRINT_INFO4("usb_hc_iso_xfer_ddma_pkt_update: done ch(%d) pkt_cnt(%d) buf_num(%d) ntd(%d)",
                    chnl->info.num, pkt_cnt, buf_num, iso_ddma_param->ntd_active);
#endif

    return 0;
}

RAM_TEXT_SECTION
int usb_hc_iso_xfer_ddma_complete(T_USB_HC_CHANNEL *chnl, int status)
{
    T_USB_HC_ISO_XFER_PARAM *iso_xfer_param = &chnl->iso_xfer_param;
    T_USB_HC_XFER_ISO_DDMA_PARAM *iso_ddma_param =
        (T_USB_HC_XFER_ISO_DDMA_PARAM *)iso_xfer_param->priv;
    int is_last = 1;

    chnl->status = USB_HC_CH_STATUS_INITED;

#if USB_HC_ISO_DDMA_DBG
    usb_hc_iso_ddma_dump_desc_list(chnl);
#endif

    usb_hc_iso_xfer_ddma_pkt_update(chnl);
    // usb_hc_perio_frlist_update(chnl, 1);
    /* Re-arm the just-completed buffer for the next transfer cycle */
    //if(DWC_READ_REG32(&REGS_HOST_CHANNELS(chnl->info.num)->hcdma) != iso_ddma_param->desc_list)
    {
        usb_hc_iso_ddma_init_desc_chain(chnl, iso_xfer_param->proc_buf_num);
    }

    /* Switch to the other buffer */
    iso_xfer_param->proc_buf_num ^= 1;

    /* iso transfers use iso_xfer_param, not xfer_param union member */
    USB_PRINT_INFO3("usb_hc_iso_xfer_ddma_complete: ch(%d) is_last(%d) td_first(%d)",
                    chnl->info.num, is_last, iso_ddma_param ? iso_ddma_param->td_first : 0);

    return is_last;
}
