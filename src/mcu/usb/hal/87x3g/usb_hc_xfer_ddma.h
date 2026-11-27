/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef __USB_HC_XFER_DDMA_H__
#define __USB_HC_XFER_DDMA_H__
#include "dwc_otg_regs.h"
#include "usb_hc.h"

/**
 * \brief USB Host Controller DDMA Transfer Interface
 *
 * DDMA (Descriptor DMA / Scatter-Gather) mode provides multi-descriptor
 * transfer capability with hardware automatic chain processing.
 *
 * Note: Split transactions are NOT supported in DDMA mode.
 */

#define HC_DDMA_MAX_DESC_CNT   (8)

// /**
//  * \brief Host DMA descriptor structure (OUT - Transmit to Device)
//  *
//  * Reference: DWC_OTG_Host_Scatter_Gather_DMA_Register_Settings.md Section 4
//  */
// typedef struct _usb_hc_ddma_desc_out
// {
//     host_dma_desc_sts_t status;
//     uint32_t buf_addr;        /**< Buffer address */
// } T_USB_HC_DDMA_DESC_OUT;

// /**
//  * \brief Host DMA descriptor structure (IN - Receive from Device)
//  *
//  * Reference: DWC_OTG_Host_Scatter_Gather_DMA_Register_Settings.md Section 3
//  */
// typedef struct _usb_hc_ddma_desc_in
// {
//     host_dma_desc_sts_t status;
//     uint32_t buf_addr;        /**< Buffer address */

// } T_USB_HC_DDMA_DESC_IN;

#define T_USB_HC_DDMA_DESC   dwc_otg_host_dma_desc_t
/**
 * \brief DDMA transfer parameter structure
 */
typedef struct _usb_hc_xfer_ddma_param
{
    uint8_t cnt;                              /**< Descriptor count */
    T_USB_HC_DDMA_DESC *desc_list;        /**< OUT descriptor array */
    T_USB_HC_DDMA_DESC *desc_list_raw;  /**< IN descriptor array */
} T_USB_HC_XFER_DDMA_PARAM;

/**
 * \brief Initialize DDMA transfer for channel
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_xfer_ddma_init(T_USB_HC_CHANNEL *chnl);

/**
 * \brief Deinitialize DDMA transfer for channel
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_xfer_ddma_deinit(T_USB_HC_CHANNEL *chnl);

/**
 * \brief Start DDMA transfer
 * \param chnl Pointer to USB HC channel
 * \param req Pointer to USB HC request
 * \return 0 on success, negative error code on failure
 */
int usb_hc_xfer_ddma_start(T_USB_HC_CHANNEL *chnl, T_USB_HC_REQUEST *req);

/**
 * \brief Continue DDMA transfer (multi-packet)
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_xfer_ddma_continue(T_USB_HC_CHANNEL *chnl);

/**
 * \brief Handle DDMA transfer completion
 * \param chnl Pointer to USB HC channel
 * \param status Transfer status (0 = success, negative = error)
 * \return 0 on success, negative error code on failure
 */
int usb_hc_xfer_ddma_complete(T_USB_HC_CHANNEL *chnl, int status);

/**
 * \brief Stop DDMA transfer
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_xfer_ddma_stop(T_USB_HC_CHANNEL *chnl);

/**
 * \brief Handle DDMA exception (BNA, errors)
 * \param chnl Pointer to USB HC channel
 * \return 0 on success, negative error code on failure
 */
int usb_hc_xfer_ddma_exception_handle(T_USB_HC_CHANNEL *chnl);

#endif /* __USB_HC_XFER_DDMA_H__ */