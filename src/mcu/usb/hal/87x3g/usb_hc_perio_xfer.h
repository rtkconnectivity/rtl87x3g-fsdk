/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef __USB_HC_PERIO_XFER_H__
#define __USB_HC_PERIO_XFER_H__

#include "dwc_otg_regs.h"
#include "usb_hc.h"
#include "core_capacity_int.h"

/**
 * \brief USB Host Controller Periodic Transfer Interface
 *
 * Periodic transfer supports Isochronous and Interrupt endpoints.
 * Uses Periodic Frame List for scheduling.
 *
 * Reference: DWC_OTG_Host_Scatter_Gather_DMA_Register_Settings.md
 *            Section 8 - Periodic Transfers (Isochronous & Interrupt)
 */



/* Max descriptors per periodic transfer */
#define USB_HC_PERIO_MAX_DESC_CNT       (4)

/* Periodic transfer type */


/**
 * \brief Periodic transfer parameter structure
 */
typedef struct _usb_hc_xfer_perio_param
{
    uint8_t frame_idx;                      /**< Current frame index */
    uint8_t frlist_size;                    /**< Frame list size */
    uint16_t b_interval;                    /**< bInterval for periodic */
    uint16_t mc;                            /**< Multi-count (transactions per micro-frame) */
    uint8_t sched_info;                     /**< Scheduling info for periodic */
    uint8_t proc_buf_num;                   /**< Current processing buffer (0 or 1) */
    uint16_t cur_pkt_idx;                   /**< Current packet index */


    T_USB_HC_PERIO_FRLIST *frlist;          /**< Periodic frame list */
    void *priv;                              /**< Private data */

} T_USB_HC_XFER_PERIO_PARAM;

/**
 * \brief Initialize periodic transfer for channel
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_iso_xfer_bdma_init(T_USB_HC_CHANNEL *chnl);

/**
 * \brief Deinitialize periodic transfer for channel
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_iso_xfer_bdma_deinit(T_USB_HC_CHANNEL *chnl);

/**
 * \brief Start periodic transfer (BDMA mode)
 * \param chnl Pointer to USB HC channel
 * \param req Pointer to USB HC request
 * \return 0 on success, negative error code on failure
 */
int usb_hc_iso_xfer_bdma_start(T_USB_HC_CHANNEL *chnl);

/**
 * \brief Continue periodic transfer (BDMA mode)
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_perio_xfer_bdma_continue(T_USB_HC_CHANNEL *chnl);

/**
 * \brief Handle periodic transfer completion (BDMA mode)
 * \param chnl Pointer to USB HC channel
 * \param status Transfer status (0 = success, negative = error)
 * \return 0 on success, negative error code on failure
 */
int usb_hc_iso_xfer_bdma_complete(T_USB_HC_CHANNEL *chnl, int status);

/**
 * \brief Stop periodic transfer (BDMA mode)
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_iso_xfer_bdma_stop(T_USB_HC_CHANNEL *chnl);

/**
 * \brief Handle periodic transfer exception (BDMA mode)
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_perio_xfer_bdma_exception_handle(T_USB_HC_CHANNEL *chnl);

/**
 * \brief Initialize ISO transfer for channel (DDMA mode)
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_iso_xfer_ddma_init(T_USB_HC_CHANNEL *chnl);

/**
 * \brief Deinitialize periodic transfer for channel (DDMA mode)
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_iso_xfer_ddma_deinit(T_USB_HC_CHANNEL *chnl);

/**
 * \brief Start periodic transfer (DDMA mode)
 * \param chnl Pointer to USB HC channel
 * \param req Pointer to USB HC request
 * \return 0 on success, negative error code on failure
 */
int usb_hc_iso_xfer_ddma_start(T_USB_HC_CHANNEL *chnl);

/**
 * \brief Continue periodic transfer (DDMA mode)
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_iso_xfer_ddma_continue(T_USB_HC_CHANNEL *chnl);

/**
 * \brief Handle periodic transfer completion (DDMA mode)
 * \param chnl Pointer to USB HC channel
 * \param status Transfer status (0 = success, negative = error)
 * \return 0 on success, negative error code on failure
 */
int usb_hc_iso_xfer_ddma_complete(T_USB_HC_CHANNEL *chnl, int status);

/**
 * \brief Stop periodic transfer (DDMA mode)
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_iso_xfer_ddma_stop(T_USB_HC_CHANNEL *chnl);

/**
 * \brief Handle periodic transfer exception (DDMA mode)
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_iso_xfer_ddma_exception_handle(T_USB_HC_CHANNEL *chnl);

/**
 * \brief Enable periodic schedule in host configuration
 * \return 0 on success, negative error code on failure
 */
int usb_hc_perio_schedule_enable(uint32_t flbaddr);

/**
 * \brief Disable periodic schedule in host configuration
 * \return 0 on success, negative error code on failure
 */
int usb_hc_perio_schedule_disable(void);

/**
 * \brief Update periodic frame list with channel
 * \param chnl  Pointer to USB HC channel (interval and channel number derived from here)
 * \param enable 1 = schedule this channel, 0 = remove channel from schedule
 * \return 0 on success, negative error code on failure
 */
int usb_hc_perio_frlist_update(T_USB_HC_CHANNEL *chnl, uint8_t enable);

/* ============================================================================
 * Periodic Transfer Abstraction Layer (BDMA/DDMA unified interface)
 * Reference: usb_hc_xfer.h pattern
 * ========================================================================= */

/**
 * \brief Periodic transfer macro selection based on DMA mode
 *
 * DMA_MODE_BUFFER       - Buffer DMA mode (single buffer transfer)
 * DMA_MODE_SCATTER_GATHER - Descriptor DMA mode (scatter-gather)
 */
#if (DMA_MODE == DMA_MODE_SCATTER_GATHER)
#define USB_HC_PERIO_XFER_FUNC(process) usb_hc_iso_xfer_ddma_##process
#else
#define USB_HC_PERIO_XFER_FUNC(process) usb_hc_iso_xfer_bdma_##process
#endif

/**
 * \brief Initialize periodic transfer for channel
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
#define USB_HC_ISO_XFER_INIT(chnl)            USB_HC_PERIO_XFER_FUNC(init)(chnl)

/**
 * \brief Deinitialize periodic transfer for channel
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
#define USB_HC_ISO_XFER_DEINIT(chnl)          USB_HC_PERIO_XFER_FUNC(deinit)(chnl)

/**
 * \brief Start periodic transfer
 * \param chnl Pointer to USB HC channel
 * \param req Pointer to USB HC request
 * \return 0 on success, negative error code on failure
 */
#define USB_HC_ISO_XFER_START(chnl)           USB_HC_PERIO_XFER_FUNC(start)(chnl)

/**
 * \brief Continue periodic transfer
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
#define USB_HC_ISO_XFER_CONTINUE(chnl)        USB_HC_PERIO_XFER_FUNC(continue)(chnl)

/**
 * \brief Handle periodic transfer completion
 * \param chnl Pointer to USB HC channel
 * \param status Transfer status (0 = success, negative = error)
 * \return 0 on success, negative error code on failure
 */
#define USB_HC_ISO_XFER_COMPLETE(chnl, status) USB_HC_PERIO_XFER_FUNC(complete)(chnl, status)

/**
 * \brief Stop periodic transfer
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
#define USB_HC_ISO_XFER_STOP(chnl)            USB_HC_PERIO_XFER_FUNC(stop)(chnl)

/**
 * \brief Handle periodic transfer exception
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
#define USB_HC_ISO_XFER_EXCEPTION_HANDLE(chnl) USB_HC_PERIO_XFER_FUNC(exception_handle)(chnl)

/* ============================================================================
 * ISO Transfer Specific Functions (with Ping-Pong Buffer Support)
 * ========================================================================= */

/**
 * \brief ISO transfer packet info update
 *
 * Updates per-packet information after each frame transfer
 * Reference: Device usb_dc_xfer_bdma_iso_pkt_set()
 *
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_perio_xfer_iso_pkt_update(T_USB_HC_CHANNEL *chnl);

/**
 * \brief ISO transfer complete with ping-pong buffer switch
 *
 * Handles frame completion, switches ping-pong buffer if needed
 * Reference: Device usb_dc_xfer_bdma_iso_complete()
 *
 * \param chnl Pointer to USB HC channel
 * \param status Transfer status (0 = success, negative = error)
 * \return 1 if last buffer processed, 0 otherwise
 */
int usb_hc_perio_xfer_iso_complete(T_USB_HC_CHANNEL *chnl, int status);

/**
 * \brief ISO transfer start (enhanced with ping-pong buffer)
 *
 * \param chnl Pointer to USB HC channel
 * \param req Pointer to USB HC request (enhanced with ISO info)
 * \return 0 on success, negative error code on failure
 */
int usb_hc_perio_xfer_iso_start(T_USB_HC_CHANNEL *chnl, T_USB_HC_REQUEST *req);

/**
 * \brief ISO transfer continue (enhanced with ping-pong buffer)
 *
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_perio_xfer_iso_continue(T_USB_HC_CHANNEL *chnl);

/**
 * \brief Calculate next frame number for ISO scheduling
 *
 * Reference: Device iso transfer next_frame calculation
 *
 * \param chnl Pointer to USB HC channel
 * \param current_frame Current frame number (SOFFN)
 * \return Next frame number
 */
uint32_t usb_hc_perio_xfer_iso_calc_next_frame(T_USB_HC_CHANNEL *chnl, uint32_t current_frame);

/* ============================================================================
 * ISO Transfer Abstraction Layer (BDMA/DDMA unified interface)
 * ========================================================================= */

/**
 * \brief ISO transfer packet info update
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
#define USB_HC_PERIO_XFER_ISO_PKT_UPDATE(chnl)  USB_HC_PERIO_XFER_FUNC(iso_pkt_update)(chnl)

/**
 * \brief ISO transfer complete with ping-pong buffer switch
 * \param chnl Pointer to USB HC channel
 * \param status Transfer status
 * \return 1 if all packets processed, 0 otherwise
 */
#define USB_HC_PERIO_XFER_ISO_COMPLETE(chnl, status) USB_HC_PERIO_XFER_FUNC(iso_complete)(chnl, status)

/**
 * \brief ISO transfer start (with ping-pong buffer)
 * \param chnl Pointer to USB HC channel
 * \param req Pointer to USB HC request
 * \return 0 on success, negative error code on failure
 */
#define USB_HC_PERIO_XFER_ISO_START(chnl, req)  USB_HC_PERIO_XFER_FUNC(iso_start)(chnl, req)

/**
 * \brief ISO transfer continue (with ping-pong buffer)
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
#define USB_HC_PERIO_XFER_ISO_CONTINUE(chnl)    USB_HC_PERIO_XFER_FUNC(iso_continue)(chnl)

/* ============================================================================
 * DDMA-specific ISO Transfer Functions (for direct access when needed)
 * ========================================================================= */

/**
 * \brief ISO transfer packet info update (DDMA mode)
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_perio_xfer_ddma_iso_pkt_update(T_USB_HC_CHANNEL *chnl);

/**
 * \brief ISO transfer complete with buffer switch (DDMA mode)
 * \param chnl Pointer to USB HC channel
 * \param status Transfer status
 * \return 1 if all packets processed, 0 otherwise
 */
int usb_hc_perio_xfer_ddma_iso_complete(T_USB_HC_CHANNEL *chnl, int status);

/**
 * \brief ISO transfer start (DDMA mode with ping-pong buffer)
 * \param chnl Pointer to USB HC channel
 * \param req Pointer to USB HC request
 * \return 0 on success, negative error code on failure
 */
int usb_hc_perio_xfer_ddma_iso_start(T_USB_HC_CHANNEL *chnl, T_USB_HC_REQUEST *req);

/**
 * \brief ISO transfer continue (DDMA mode with ping-pong buffer)
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_perio_xfer_ddma_iso_continue(T_USB_HC_CHANNEL *chnl);

#endif /* __USB_HC_PERIO_XFER_H__ */