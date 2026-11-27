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
#include "usb_portable.h"
#include "usb_utils.h"
#include "usb_errno.h"

/**
 * \brief Allocate USB host ISO URB
 *
 * \param size Buffer size in bytes
 * \return Pointer to ISO URB, NULL if allocation failed
 */
T_HAL_USBH_ISO_REQUEST_BLOCK *hal_usbh_iso_urb_alloc(uint32_t size)
{
    T_USB_HC_ISO_REQUEST *iso_req;
    T_HAL_USBH_ISO_REQUEST_BLOCK *iso_urb;

    iso_req = (T_USB_HC_ISO_REQUEST *)pkt_ram_alloc(sizeof(T_USB_HC_ISO_REQUEST));
    if (iso_req == NULL)
    {
        USB_PRINT_ERROR1("hal_usbh_iso_urb_alloc: failed to allocate iso_req, size(%d)",
                         sizeof(T_USB_HC_ISO_REQUEST));
        return NULL;
    }
    memset(iso_req, 0, sizeof(T_USB_HC_ISO_REQUEST));

    iso_urb = &iso_req->urb;

    iso_urb->buf0 = (uint8_t *)pkt_ram_alloc(size * 2);
    if (iso_urb->buf0 == NULL)
    {
        USB_PRINT_ERROR1("hal_usbh_iso_urb_alloc: failed to allocate buffer, size(%d)", size);
        pkt_ram_free(iso_req);
        return NULL;
    }

    iso_urb->buf1 = iso_urb->buf0 + size;

    return iso_urb;
}

/**
 * \brief Free USB host ISO URB
 *
 * \param iso_urb ISO URB returned by hal_usbh_iso_urb_alloc
 * \return 0 on success, negative error code on failure
 */
int hal_usbh_iso_urb_free(T_HAL_USBH_ISO_REQUEST_BLOCK *iso_urb)
{
    T_USB_HC_ISO_REQUEST *iso_req;

    if (iso_urb == NULL)
    {
        return -EINVAL;
    }

    iso_req = USB_UTILS_CONTAINER_OF(iso_urb, T_USB_HC_ISO_REQUEST, urb);

    if (iso_urb->buf0 != NULL)
    {
        pkt_ram_free(iso_urb->buf0);
        iso_urb->buf0 = NULL;
        iso_urb->buf1 = NULL;
    }

    USB_PRINT_INFO1("hal_usbh_iso_urb_free: iso_req(0x%x)", iso_req);

    pkt_ram_free(iso_req);

    return 0;
}

/**
 * \brief Start ISO transfer on channel
 *
 * \param chnl Channel handle
 * \param urb ISO URB
 * \return 0 on success, negative error code on failure
 */
int hal_usbh_iso_channel_start(T_USBH_CHANNEL_HANDLE chnl, T_HAL_USBH_ISO_REQUEST_BLOCK *urb)
{
    T_USB_HC_CHANNEL *_chnl = (T_USB_HC_CHANNEL *)chnl;
    T_USB_HC_ISO_REQUEST *iso_req = USB_UTILS_CONTAINER_OF(urb, T_USB_HC_ISO_REQUEST, urb);

    return usb_hc_iso_xfer_start(_chnl, iso_req);
}

/**
 * \brief Stop ISO transfer on channel
 *
 * \param chnl Channel handle
 * \param urb ISO URB (optional, can be NULL)
 * \return 0 on success, negative error code on failure
 */
int hal_usbh_iso_channel_stop(T_USBH_CHANNEL_HANDLE chnl, T_HAL_USBH_ISO_REQUEST_BLOCK *urb)
{
    T_USB_HC_CHANNEL *_chnl = (T_USB_HC_CHANNEL *)chnl;
    T_USB_HC_ISO_REQUEST *iso_req = USB_UTILS_CONTAINER_OF(urb, T_USB_HC_ISO_REQUEST, urb);

    return usb_hc_iso_xfer_stop(_chnl, iso_req);
}

