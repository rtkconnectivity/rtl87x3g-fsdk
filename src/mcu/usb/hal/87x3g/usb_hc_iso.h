/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef __USB_HC_ISO_H__
#define __USB_HC_ISO_H__

#include <stdint.h>
#include "usb_hc.h"
#include "hal_usbh.h"

/**
 * \brief USB Host ISO Transfer Core API
 *
 * This module provides the core ISO transfer functionality for USB Host.
 * It uses the periodic transfer abstraction layer (BDMA/DDMA).
 */

/**
 * \brief Start ISO transfer on channel
 *
 * \param chnl Channel handle
 * \param urb ISO URB
 * \return 0 on success, negative error code on failure
 */
int usb_hc_iso_xfer_start(T_USB_HC_CHANNEL *chnl, T_USB_HC_ISO_REQUEST *iso_req);

/**
 * \brief Stop ISO transfer on channel
 *
 * \param chnl Channel handle
 * \param urb ISO URB (optional, can be NULL)
 * \return 0 on success, negative error code on failure
 */
int usb_hc_iso_xfer_stop(T_USB_HC_CHANNEL *chnl, T_USB_HC_ISO_REQUEST *iso_req);

int usb_hc_iso_channel_n_intr_handle(T_USB_HC_CHANNEL *chnl, uint8_t chnl_num);

#endif /* __USB_HC_ISO_H__ */