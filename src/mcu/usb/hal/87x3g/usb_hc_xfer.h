/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef __USB_HC_XFER_H__
#define __USB_HC_XFER_H__

#include "usb_hc.h"
#include "core_capacity_int.h"
#include "usb_hc_xfer_bdma.h"
#include "usb_hc_xfer_ddma.h"

/**
 * \brief USB Host Controller Transfer Abstraction Layer
 *
 * This layer provides a unified interface for BDMA and DDMA transfer modes.
 * The actual implementation is selected at compile-time based on DMA_MODE.
 *
 * DMA_MODE_BUFFER       - Buffer DMA mode (single buffer transfer)
 * DMA_MODE_SCATTER_GATHER - Descriptor DMA mode (scatter-gather)
 */
//#undef DMA_MODE
//#define DMA_MODE  DMA_MODE_BUFFER
#if (DMA_MODE == DMA_MODE_SCATTER_GATHER)
#define USB_HC_XFER_FUNC(process) usb_hc_xfer_ddma_##process
#else
#define USB_HC_XFER_FUNC(process) usb_hc_xfer_bdma_##process
#endif

/**
 * \brief Initialize channel transfer parameters
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
#define USB_HC_XFER_DO_INIT(chnl)            USB_HC_XFER_FUNC(init)(chnl)

/**
 * \brief Deinitialize channel transfer parameters
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
#define USB_HC_XFER_DO_DEINIT(chnl)          USB_HC_XFER_FUNC(deinit)(chnl)

/**
 * \brief Start a transfer on the channel
 * \param chnl Pointer to USB HC channel
 * \param req Pointer to USB HC request
 * \return 0 on success, negative error code on failure
 */
#define USB_HC_XFER_DO_START(chnl, req)      USB_HC_XFER_FUNC(start)(chnl, req)

/**
 * \brief Continue a transfer (for multi-packet transfers)
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
#define USB_HC_XFER_DO_CONTINUE(chnl)        USB_HC_XFER_FUNC(continue)(chnl)

/**
 * \brief Handle transfer completion
 * \param chnl Pointer to USB HC channel
 * \param status Transfer status (0 = success, negative = error)
 * \return 0 on success, negative error code on failure
 */
#define USB_HC_XFER_DO_COMPLETE(chnl, status) USB_HC_XFER_FUNC(complete)(chnl, status)

/**
 * \brief Stop an active transfer
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
#define USB_HC_XFER_DO_STOP(chnl)            USB_HC_XFER_FUNC(stop)(chnl)

/**
 * \brief Handle transfer exception (BNA, error conditions)
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
#define USB_HC_XFER_DO_EXCEPTION_HANDLE(chnl) USB_HC_XFER_FUNC(exception_handle)(chnl)

#endif /* __USB_HC_XFER_H__ */