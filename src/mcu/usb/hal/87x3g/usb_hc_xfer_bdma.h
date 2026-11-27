/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef __USB_HC_XFER_BDMA_H__
#define __USB_HC_XFER_BDMA_H__

#include "usb_hc.h"

/**
 * \brief USB Host Controller BDMA Transfer Interface
 *
 * BDMA (Buffer DMA) mode provides single-buffer transfer capability.
 * Each transfer operates on a single buffer without scatter-gather support.
 */

/**
 * \brief BDMA transfer parameter structure
 */
typedef struct _usb_hc_xfer_bdma_param
{
    uint32_t saved_hctsiz;    /**< Saved HCTSIZ register value */
    uint32_t saved_hcdma;     /**< Saved HCDMA register value */

} T_USB_HC_XFER_BDMA_PARAM;

/**
 * \brief Initialize BDMA transfer for channel
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_xfer_bdma_init(T_USB_HC_CHANNEL *chnl);

/**
 * \brief Deinitialize BDMA transfer for channel
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_xfer_bdma_deinit(T_USB_HC_CHANNEL *chnl);

/**
 * \brief Start BDMA transfer
 * \param chnl Pointer to USB HC channel
 * \param req Pointer to USB HC request
 * \return 0 on success, negative error code on failure
 */
int usb_hc_xfer_bdma_start(T_USB_HC_CHANNEL *chnl, T_USB_HC_REQUEST *req);

/**
 * \brief Continue BDMA transfer (multi-packet)
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_xfer_bdma_continue(T_USB_HC_CHANNEL *chnl);

/**
 * \brief Handle BDMA transfer completion
 * \param chnl Pointer to USB HC channel
 * \param status Transfer status (0 = success, negative = error)
 * \return 0 on success, negative error code on failure
 */
int usb_hc_xfer_bdma_complete(T_USB_HC_CHANNEL *chnl, int status);

/**
 * \brief Stop BDMA transfer
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_xfer_bdma_stop(T_USB_HC_CHANNEL *chnl);

/**
 * \brief Handle BDMA exception (errors, BNA)
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_xfer_bdma_exception_handle(T_USB_HC_CHANNEL *chnl);

#endif /* __USB_HC_XFER_BDMA_H__ */