/**
 * @copyright Copyright (C) 2023 Realtek Semiconductor Corporation.
 *
 * @file xfer_bdma.h
 * @version 1.0
 * @brief
 *
 * @note:
 */
#ifndef __USB_DC_XFER_BDMA_H__
#define __USB_DC_XFER_BDMA_H__
#include "usb_dc.h"

typedef uint32_t dma_addr_t;
typedef struct _t_usb_dc_xfer_bdma_param
{
    uint8_t cur_pkt_idx;
    dma_addr_t cur_dma_addr;
} T_USB_DC_XFER_BDMA_PARAM;

int usb_dc_xfer_bdma_init(dwc_ep_t *dwc_ep);
int usb_dc_xfer_bdma_deinit(dwc_ep_t *dwc_ep);
int usb_dc_xfer_bdma_start(dwc_ep_t *dwc_ep);
int usb_dc_xfer_bdma_stop(dwc_ep_t *dwc_ep);
int usb_dc_xfer_bdma_complete(dwc_ep_t *dwc_ep);
int usb_dc_xfer_bdma_iso_start(dwc_ep_t *dwc_ep);
int usb_dc_xfer_bdma_iso_stop(dwc_ep_t *dwc_ep);
int usb_dc_xfer_bdma_iso_pkt_set(dwc_ep_t *dwc_ep);
int usb_dc_xfer_bdma_iso_complete(dwc_ep_t *dwc_ep);
int usb_dc_xfer_bdma_ctrl_setup_start(dwc_ep_t *dwc_ep);
int usb_dc_xfer_bdma_ctrl_data_start(dwc_ep_t *dwc_ep);
int usb_dc_xfer_bdma_ctrl_data_complete(dwc_ep_t *dwc_ep);

int usb_dc_xfer_bdma_exception_handle(dwc_ep_t *dwc_ep);
int usb_dc_xfer_bdma_iso_exception_handle(dwc_ep_t *dwc_ep);
#endif // !__USB_DC_XFER_BDMA_H__
