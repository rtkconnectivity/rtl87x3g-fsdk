/**
 * @copyright Copyright (C) 2023 Realtek Semiconductor Corporation.
 *
 * @file usb_dc_xfer.h
 * @version 1.0
 * @brief
 *
 * @note:
 */
#ifndef _USB_DC_XFER_H_
#define _USB_DC_XFER_H_
#include "usb_dc_xfer_ddma.h"
#include "usb_dc_xfer_bdma.h"
#if (DMA_MODE == DMA_MODE_SCATTER_GATHER)
#define USB_DC_XFER_FUNC(process) usb_dc_xfer_ddma_##process
#else
#define USB_DC_XFER_FUNC(process) usb_dc_xfer_bdma##_##process
#endif

#define usb_dc_xfer_init(dwc_ep)                    USB_DC_XFER_FUNC(init)(dwc_ep)
#define usb_dc_xfer_deinit(dwc_ep)                  USB_DC_XFER_FUNC(deinit)(dwc_ep)
#define usb_dc_xfer_start(dwc_ep)                   USB_DC_XFER_FUNC(start)(dwc_ep)
#define usb_dc_xfer_stop(dwc_ep)                    USB_DC_XFER_FUNC(stop)(dwc_ep)
#define usb_dc_xfer_complete(dwc_ep)                USB_DC_XFER_FUNC(complete)(dwc_ep)
#define usb_dc_xfer_iso_start(dwc_ep)               USB_DC_XFER_FUNC(iso_start)(dwc_ep)
#define usb_dc_xfer_iso_stop(dwc_ep)                USB_DC_XFER_FUNC(iso_stop)(dwc_ep)
#define usb_dc_xfer_iso_pkt_set(dwc_ep)             USB_DC_XFER_FUNC(iso_pkt_set)(dwc_ep)
#define usb_dc_xfer_iso_complete(dwc_ep)            USB_DC_XFER_FUNC(iso_complete)(dwc_ep)
#define usb_dc_xfer_ctrl_setup_start(dwc_ep)        USB_DC_XFER_FUNC(ctrl_setup_start)(dwc_ep)
#define usb_dc_xfer_ctrl_data_start(dwc_ep)         USB_DC_XFER_FUNC(ctrl_data_start)(dwc_ep)
#define usb_dc_xfer_ctrl_data_complete(dwc_ep)      USB_DC_XFER_FUNC(ctrl_data_complete)(dwc_ep)

#define usb_dc_xfer_exception_handle(dwc_ep)        USB_DC_XFER_FUNC(exception_handle)(dwc_ep)
#define usb_dc_xfer_iso_exception_handle(dwc_ep)    USB_DC_XFER_FUNC(iso_exception_handle)(dwc_ep)
#endif // ! 
