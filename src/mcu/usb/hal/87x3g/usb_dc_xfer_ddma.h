/**
 * @copyright Copyright (C) 2023 Realtek Semiconductor Corporation.
 *
 * @file xfer_ddma.h
 * @version 1.0
 * @brief
 *
 * @note:
 */
#ifndef __USB_DC_XFER_DDMA_H__
#define __USB_DC_XFER_DDMA_H__
#include "usb_dc.h"

typedef struct _t_usb_dc_xfer_ddma_param
{
    uint8_t cnt;
    dwc_otg_dev_dma_desc_t dma_desc[];
} T_USB_DC_XFER_DDMA_PARAM;

int usb_dc_xfer_ddma_init(dwc_ep_t *dwc_ep);
int usb_dc_xfer_ddma_deinit(dwc_ep_t *dwc_ep);
int usb_dc_xfer_ddma_start(dwc_ep_t *dwc_ep);
int usb_dc_xfer_ddma_stop(dwc_ep_t *dwc_ep);
int usb_dc_xfer_ddma_complete(dwc_ep_t *dwc_ep);
int usb_dc_xfer_ddma_iso_start(dwc_ep_t *dwc_ep);
int usb_dc_xfer_ddma_iso_stop(dwc_ep_t *dwc_ep);
int usb_dc_xfer_ddma_iso_pkt_set(dwc_ep_t *ep);
int usb_dc_xfer_ddma_iso_complete(dwc_ep_t *dwc_ep);
int usb_dc_xfer_ddma_ctrl_setup_start(dwc_ep_t *dwc_ep);
int usb_dc_xfer_ddma_ctrl_data_start(dwc_ep_t *dwc_ep);
int usb_dc_xfer_ddma_ctrl_data_complete(dwc_ep_t *dwc_ep);

int usb_dc_xfer_ddma_exception_handle(dwc_ep_t *dwc_ep);
int usb_dc_xfer_ddma_iso_exception_handle(dwc_ep_t *dwc_ep);
#endif // !__XFER_DDMA_H__
