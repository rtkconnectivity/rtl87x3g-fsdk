/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
//#include "utils.h"
#include "hal_usbh.h"
#include "usbh_core.h"
#include "usb_utils.h"
#include "usb_errno.h"
#include "usbh_isr.h"
#include "usbh_mgr_int.h"

#include "os_sched.h"

#define CTRL_XFER_DATA_PHASE_MAX_SIZE   (1024 * 4)

#define USB_IF_DESCS_MAX_SIZE          (1024 * 4)

#define CTRL_XFER_QUEUE_NUM             (10)

#define CTRL_REQUEST_GET_DESC_CONSTRUCT(setup, type, len)  {\
        (setup).bmRequestType = USB_DIR_IN|USB_TYPE_STANDARD|USB_RECIP_DEVICE; \
        (setup).bRequest = USB_REQ_CODE_GET_DESCRIPTOR; \
        (setup).wValue = type << 8; \
        (setup).wIndex = 0; \
        (setup).wLength = len; \
    }

#define CTRL_REQUEST_SET_ADDR_CONSTRUCT(setup, addr)  {\
        (setup).bmRequestType = USB_DIR_OUT|USB_TYPE_STANDARD|USB_RECIP_DEVICE; \
        (setup).bRequest = USB_REQ_CODE_SET_ADDRESS; \
        (setup).wValue = addr; \
        (setup).wIndex = 0; \
        (setup).wLength = 0; \
    }

#define CTRL_REQUEST_SET_CONFIG_CONSTRUCT(setup, config)  {\
        (setup).bmRequestType = USB_DIR_OUT|USB_TYPE_STANDARD|USB_RECIP_DEVICE; \
        (setup).bRequest = USB_REQ_CODE_SET_CONFIGURATION; \
        (setup).wValue = config; \
        (setup).wIndex = 0; \
        (setup).wLength = 0; \
    }

typedef enum
{
    HOST_STATUS_IDLE,
    HOST_STATUS_DEV_CONNECTED,
    HOST_STATUS_DEV_DISCONNECTED,
    HOST_STATUS_DEV_SPEED_ENUM_DONE,

    HOST_STATUS_DEV_ENUMERATING,
    HOST_STATUS_DEV_MAXPACKETSIZE0_GOT,
    HOST_STATUS_DEV_CONFIGED,
    HOST_STATUS_DEV_CLASS_ACTIVE,

    HOST_STATUS_SUSPENDED,

} T_HOST_STATUS;

struct _usb_host;
typedef struct _usb_host T_USB_HOST;

typedef struct _pipe
{
    uint8_t used: 1;
    uint8_t idle: 1;
    uint8_t dir: 2;
    uint8_t is_iso: 1;
    uint8_t rsv: 3;
    union
    {
        T_HAL_USBH_REQUEST_BLOCK *urb;
        T_HAL_USBH_ISO_REQUEST_BLOCK *iso_urb;
    };

    T_USBH_CHANNEL_HANDLE chnl;
    T_USB_ENDPOINT_DESC ep_desc;
    T_USB_HOST *host;

    void *priv;
} T_PIPE;

typedef struct _driver_item
{
    struct _driver_item *p_next;
    uint8_t active;
    T_USB_HOST_CLASS_DRIVER driver;
} T_DRIVER_ITEM;

typedef union _usb_total_config_desc
{
    T_USB_CONFIG_DESC cfg_desc;
    uint8_t descs[USB_IF_DESCS_MAX_SIZE];
} T_USB_TOTAL_CONFIG_DESC;

typedef struct _dev_info
{
    T_USB_DEVICE_DESC dev_desc;
    T_USB_TOTAL_CONFIG_DESC cfg_descs;
    uint8_t max_packet_size0;
    uint8_t addr;
    uint8_t speed;
} T_DEV_INFO;

typedef struct _usb_host_xfer_item
{
    struct _usb_host_xfer_item *p_next;
    T_USB_HOST_XFER xfer;
} T_USB_HOST_XFER_ITEM;

struct _usb_host
{
    T_HOST_STATUS status;
    T_DEV_INFO device;

    T_HAL_USBH_REQUEST_BLOCK *ctrl_urb;
    T_PIPE *pipe0_in;
    T_PIPE *pipe0_out;
    T_USB_UTILS_LIST ctrl_xfer_queue_idle;
    T_USB_UTILS_LIST ctrl_xfer_queue_pending;
    /* base of the contiguous xfer-item block allocated in usbh_ctrl_xfer_init;
     * kept so usbh_deinit() can free it (the list only reaches element 0). */
    void *ctrl_xfer_items;

    T_USB_UTILS_LIST drivers;
    T_PIPE pipes[];
};

T_USB_HOST *g_usb_host;

static int usbh_ctrl_xfer_setup_complete(T_HAL_USBH_REQUEST_BLOCK *urb);
static int usbh_ctrl_xfer_data_complete(T_HAL_USBH_REQUEST_BLOCK *urb);
static int usbh_ctrl_xfer_status_complete(T_HAL_USBH_REQUEST_BLOCK *urb);
static int usbh_ctrl_xfer_next(T_USB_HOST *host);

static inline T_PIPE *usbh_ctrl_xfer_pipe_get(T_USB_PIPE_DIR dir)
{
    T_PIPE *pipe = (dir == USB_PIPE_DIR_OUT) ? g_usb_host->pipe0_out : g_usb_host->pipe0_in;

    return pipe;
}

static int usbh_ctrl_xfer_setup_complete(T_HAL_USBH_REQUEST_BLOCK *urb)
{
    T_USB_HOST_XFER_ITEM *ctrl_xfer_item = (T_USB_HOST_XFER_ITEM *)urb->priv;
    T_USB_HOST_XFER *ctrl_xfer = (T_USB_HOST_XFER *)&ctrl_xfer_item->xfer;
    T_PIPE *pipe = (T_PIPE *)ctrl_xfer->pipe;
    USB_PRINT_INFO2("usbh_ctrl_xfer_setup_complete 0x%p-%d", pipe, ctrl_xfer->len);
    pipe->idle = 1;

    ctrl_xfer->status = USB_HOST_XFER_STATUS_OK;
    if (urb->status == 0)
    {
        if (ctrl_xfer->len)
        {
            if (UE_GET_DIR(ctrl_xfer->setup.bmRequestType) == USB_DIR_IN)
            {
                pipe = usbh_ctrl_xfer_pipe_get(USB_PIPE_DIR_IN);
            }
            else
            {
                pipe = usbh_ctrl_xfer_pipe_get(USB_PIPE_DIR_OUT);
            }
        }
        else
        {
            pipe = usbh_ctrl_xfer_pipe_get(USB_PIPE_DIR_IN);
        }
        pipe->idle = 0;
        pipe->urb->chnl_handle = pipe->chnl;
        pipe->urb->length = ctrl_xfer->len;
        pipe->urb->complete = (ctrl_xfer->len != 0) ? usbh_ctrl_xfer_data_complete :
                              usbh_ctrl_xfer_status_complete;
        pipe->urb->priv = ctrl_xfer_item;
        pipe->urb->token = HAL_USBH_TOKEN_DATA;
        ctrl_xfer->pipe = (T_USB_HOST_PIPE *)pipe;

        if (ctrl_xfer->len)
        {
            if (UE_GET_DIR(ctrl_xfer->setup.bmRequestType) == USB_DIR_OUT)
            {
                memcpy(pipe->urb->buf, ctrl_xfer->data, ctrl_xfer->len);
                hal_usbh_channel_tx(pipe->urb->chnl_handle, pipe->urb);
            }
            else
            {
                hal_usbh_channel_rx(pipe->urb->chnl_handle, pipe->urb);
            }
        }
        else
        {
            hal_usbh_channel_rx(pipe->urb->chnl_handle, pipe->urb);
        }
    }
    else
    {
        ctrl_xfer->status = USB_HOST_XFER_STATUS_ERROR;

        if (ctrl_xfer->complete)
        {
            ctrl_xfer->complete(ctrl_xfer);
        }
    }

    return 0;
}

static int usbh_ctrl_xfer_data_complete(T_HAL_USBH_REQUEST_BLOCK *urb)
{
    T_USB_HOST_XFER_ITEM *ctrl_xfer_item = (T_USB_HOST_XFER_ITEM *)urb->priv;
    T_USB_HOST_XFER *ctrl_xfer = (T_USB_HOST_XFER *)&ctrl_xfer_item->xfer;
    T_PIPE *pipe = (T_PIPE *)ctrl_xfer->pipe;
    T_USB_HOST *host = pipe->host;

    USB_PRINT_INFO5("usbh_ctrl_xfer_data_complete:0x%p-%d-%d-0x%x-0x%x", pipe, urb->status,
                    urb->actual, pipe->urb->buf[0], pipe->urb->buf[1]);
    pipe->idle = 1;

    ctrl_xfer->status = USB_HOST_XFER_STATUS_OK;

    if (urb->status == 0)
    {
        if (UE_GET_DIR(ctrl_xfer->setup.bmRequestType) == USB_DIR_IN)
        {
            pipe = usbh_ctrl_xfer_pipe_get(USB_PIPE_DIR_OUT);
        }
        else
        {
            pipe = usbh_ctrl_xfer_pipe_get(USB_PIPE_DIR_IN);
        }

        ctrl_xfer->data = pipe->urb->buf;
        ctrl_xfer->actual = pipe->urb->actual;

        pipe->idle = 0;
        pipe->urb->chnl_handle = pipe->chnl;
        pipe->urb->length = 0;
        pipe->urb->complete = usbh_ctrl_xfer_status_complete;
        pipe->urb->priv = ctrl_xfer_item;
        ctrl_xfer->pipe = (T_USB_HOST_PIPE *)pipe;

        if (UE_GET_DIR(ctrl_xfer->setup.bmRequestType) == USB_DIR_IN)
        {
            hal_usbh_channel_tx(pipe->urb->chnl_handle, pipe->urb);
        }
        else
        {
            hal_usbh_channel_rx(pipe->urb->chnl_handle, pipe->urb);
        }
    }
    else
    {
        if (urb->status == -ENOTSUPP)
        {
            ctrl_xfer->status = USB_HOST_XFER_STATUS_STALL;
        }
        else
        {
            ctrl_xfer->status = USB_HOST_XFER_STATUS_ERROR;
        }
        if (ctrl_xfer->complete)
        {
            ctrl_xfer->complete(ctrl_xfer);
        }

        USB_UTILS_LIST_INSERT_TAIL(&host->ctrl_xfer_queue_idle, ctrl_xfer_item);

        if (urb->status != USB_HOST_XFER_STATUS_ERROR)
        {
            usbh_ctrl_xfer_next(host);
        }
    }

    return 0;
}

static int usbh_ctrl_xfer_status_complete(T_HAL_USBH_REQUEST_BLOCK *urb)
{
    T_USB_HOST_XFER_ITEM *ctrl_xfer_item = (T_USB_HOST_XFER_ITEM *)urb->priv;
    T_PIPE *pipe = (T_PIPE *)ctrl_xfer_item->xfer.pipe;
    T_USB_HOST *host = pipe->host;

    USB_PRINT_INFO2("usbh_ctrl_xfer_status_complete :0x%p-0x%p", ctrl_xfer_item,
                    ctrl_xfer_item->xfer.complete);

    if (urb->status == 0)
    {
        ctrl_xfer_item->xfer.status = USB_HOST_XFER_STATUS_OK;
    }
    else if (urb->status == -ENOTSUPP)
    {
        ctrl_xfer_item->xfer.status = USB_HOST_XFER_STATUS_STALL;
    }
    else
    {
        ctrl_xfer_item->xfer.status = USB_HOST_XFER_STATUS_ERROR;
    }

    pipe->idle = 1;

    if (ctrl_xfer_item->xfer.complete)
    {
        ctrl_xfer_item->xfer.complete(&ctrl_xfer_item->xfer);
    }

    USB_UTILS_LIST_INSERT_TAIL(&host->ctrl_xfer_queue_idle, ctrl_xfer_item);

    if (urb->status != USB_HOST_XFER_STATUS_ERROR)
    {
        usbh_ctrl_xfer_next(host);
    }

    return 0;
}

static int usbh_ctrl_xfer_submit(T_USB_HOST *host, T_USB_HOST_XFER *ctrl_xfer)
{
    T_PIPE *pipe = usbh_ctrl_xfer_pipe_get(USB_PIPE_DIR_OUT);
    T_USB_HOST_XFER_ITEM *ctrl_xfer_item = NULL;

    USB_UTILS_LIST_PEEK_REMOVE_HEAD(&(host->ctrl_xfer_queue_idle), T_USB_HOST_XFER_ITEM *,
                                    ctrl_xfer_item);
    if (ctrl_xfer_item == NULL)
    {
        ctrl_xfer->status = USB_HOST_XFER_STATUS_ERROR;
        if (ctrl_xfer->complete)
        {
            ctrl_xfer->complete(ctrl_xfer);
        }
        //TODO add errno
        goto end;
    }

    ctrl_xfer->pipe = (T_USB_HOST_PIPE)pipe;
    ctrl_xfer->actual = 0;
    memcpy(&ctrl_xfer_item->xfer, ctrl_xfer, sizeof(T_USB_HOST_XFER));
    USB_UTILS_LIST_INSERT_TAIL(&host->ctrl_xfer_queue_pending, ctrl_xfer_item);
    if (!(pipe->idle))
    {
//        ctrl_xfer->status = USB_HOST_XFER_STATUS_ERROR;
//        if(ctrl_xfer->complete)
//        {
//            ctrl_xfer->complete(ctrl_xfer);
//        }
        //TODO add errno
        goto end;
    }

    USB_UTILS_LIST_PEEK_REMOVE_HEAD(&host->ctrl_xfer_queue_pending, T_USB_HOST_XFER_ITEM *,
                                    ctrl_xfer_item);
    pipe->idle = 0;
    memcpy(pipe->urb->buf, &ctrl_xfer_item->xfer.setup, sizeof(T_USB_DEVICE_REQUEST));
    USB_PRINT_INFO2("usbh_ctrl_xfer_submit %p setup: %b", ctrl_xfer_item, TRACE_BINARY(8,
                    &ctrl_xfer_item->xfer.setup));
    pipe->urb->length = sizeof(T_USB_DEVICE_REQUEST);
    pipe->urb->chnl_handle = pipe->chnl;
    pipe->urb->complete_in_isr = ctrl_xfer_item->xfer.complete_in_isr;
    pipe->urb->complete = usbh_ctrl_xfer_setup_complete;
    pipe->urb->token = HAL_USBH_TOKEN_SETUP;
    pipe->urb->priv = ctrl_xfer_item;

    USB_PRINT_INFO2("usbh_ctrl_xfer_submit pre_xfer 0x%p 0x%p \r\n", ctrl_xfer_item->xfer.pre_xfer,
                    ctrl_xfer_item->xfer.complete);
    if (ctrl_xfer_item->xfer.pre_xfer)
    {
        ctrl_xfer_item->xfer.pre_xfer(&ctrl_xfer_item->xfer);
    }
    USB_HOST_XFER_DEBUG_TRACE_PRINT(&ctrl_xfer_item->xfer);
    hal_usbh_channel_tx(pipe->urb->chnl_handle, pipe->urb);
    os_delay(10);
end:
    USB_PRINT_INFO2("usbh_ctrl_xfer_submit %d-%p", pipe->idle, ctrl_xfer_item);
    return 0;
}

static int usbh_ctrl_xfer_next(T_USB_HOST *host)
{
    T_PIPE *pipe = usbh_ctrl_xfer_pipe_get(USB_PIPE_DIR_OUT);
    T_USB_HOST_XFER_ITEM *ctrl_xfer_item = NULL;
    USB_PRINT_INFO2("usbh_ctrl_xfer_next 0x%p-%d", pipe, pipe->idle);
    if (!pipe->idle)
    {
        return 0;
    }

    // os_delay(10);

    USB_UTILS_LIST_PEEK_REMOVE_HEAD(&host->ctrl_xfer_queue_pending, T_USB_HOST_XFER_ITEM *,
                                    ctrl_xfer_item);
    USB_PRINT_INFO1("usbh_ctrl_xfer_next cur xfer 0x%p", ctrl_xfer_item);
    if (ctrl_xfer_item)
    {
        pipe->idle = 0;
        if (ctrl_xfer_item->xfer.pre_xfer)
        {
            ctrl_xfer_item->xfer.pre_xfer(&ctrl_xfer_item->xfer);
        }
        USB_PRINT_INFO2("usbh_ctrl_xfer_next %p setup: %b", ctrl_xfer_item, TRACE_BINARY(8,
                        &ctrl_xfer_item->xfer.setup));
        memcpy(pipe->urb->buf, &ctrl_xfer_item->xfer.setup, sizeof(T_USB_DEVICE_REQUEST));
        pipe->urb->length = sizeof(T_USB_DEVICE_REQUEST);
        pipe->urb->chnl_handle = pipe->chnl;;
        pipe->urb->complete = usbh_ctrl_xfer_setup_complete;
        pipe->urb->priv = ctrl_xfer_item;
        pipe->urb->token = HAL_USBH_TOKEN_SETUP;

        USB_HOST_XFER_DEBUG_TRACE_PRINT(&ctrl_xfer_item->xfer);
        hal_usbh_channel_tx(pipe->urb->chnl_handle, pipe->urb);
    }

    return 0;
}

static int32_t usbh_get_dev_desc_complete(T_USB_HOST_XFER *xfer)
{

    T_USB_HOST *host = (T_USB_HOST *)xfer->priv;

    USB_PRINT_INFO8("usbh_get_dev_desc_complete %d %d 0x%x-0x%x-0x%x-0x%x-0x%x-0x%p", xfer->status,
                    xfer->actual, xfer->data[0], xfer->data[1], xfer->data[2], xfer->data[3], xfer->data[4], xfer);
    if (xfer->status == USB_HOST_XFER_STATUS_OK)
    {
        memcpy(&(host->device.dev_desc), xfer->data, xfer->actual);
    }


    return 0;
}

static int32_t usbh_get_cfg_desc_complete(T_USB_HOST_XFER *xfer)
{

    T_USB_HOST *host = (T_USB_HOST *)xfer->priv;

    USB_PRINT_INFO8("usbh_get_cfg_desc_complete %d 0x%x-0x%x-0x%x-0x%x-0x%x-0x%p-0x%p", xfer->actual,
                    xfer->data[0], xfer->data[1], xfer->data[2], xfer->data[3], xfer->data[4], xfer, host);
    if (xfer->status == USB_HOST_XFER_STATUS_OK)
    {
        memcpy(&(host->device.cfg_descs), xfer->data, xfer->actual);
    }

    return 0;
}

static int32_t usbh_set_addr_complete(T_USB_HOST_XFER *xfer)
{
    T_USB_HOST *host = (T_USB_HOST *)xfer->priv;
    T_USB_ENDPOINT_DESC ep0_desc = {.bDescriptorType = USB_EP_TYPE_CONTROL, .bEndpointAddress = 0x00, .wMaxPacketSize = host->device.max_packet_size0, };

    if (xfer->status == USB_HOST_XFER_STATUS_OK)
    {
        usbh_pipe_open(host->pipe0_out, &ep0_desc);

        ep0_desc.bEndpointAddress = 0x80;
        usbh_pipe_open(host->pipe0_in, &ep0_desc);

        usbh_mgr_state_set(USBH_MGR_PORT_STATE_DEV_ADDRESSED, 0);
    }
    USB_PRINT_INFO2("usbh_set_addr_complete %d-%dd", host->device.max_packet_size0, xfer->status);

    return 0;
}


static int32_t usbh_get_dev_desc8_complete(T_USB_HOST_XFER *xfer)
{
    T_USB_HOST *host = (T_USB_HOST *)xfer->priv;
    USB_PRINT_INFO8("usb_host_get_desc8_complete %d 0x%x-0x%x-0x%x-0x%x-0x%x-0x%p-0x%p", xfer->actual,
                    xfer->data[0], xfer->data[1], xfer->data[2], xfer->data[3], xfer->data[7], xfer, host);
    if (xfer->status == USB_HOST_XFER_STATUS_OK)
    {
        memcpy(&(host->device.dev_desc), xfer->data, xfer->actual);

        host->status = HOST_STATUS_DEV_MAXPACKETSIZE0_GOT;
        USB_PRINT_INFO1("usb_host_get_desc8_complete bMaxPacketSize0:%d",
                        host->device.dev_desc.bMaxPacketSize0);
        host->device.max_packet_size0 = host->device.dev_desc.bMaxPacketSize0;

        hal_usbh_port_reset();

        platform_delay_ms(20);
    }

    return 0;
}

static int32_t usbh_get_full_cfg_descs_pre_xfer(T_USB_HOST_XFER *xfer)
{
    T_USB_HOST *host = (T_USB_HOST *)xfer->priv;
    xfer->len = host->device.cfg_descs.cfg_desc.wTotalLength;
    xfer->setup.wLength = xfer->len;
    USB_PRINT_INFO1("usbh_get_full_cfg_descs_pre_xfer %d", xfer->len);
    return 0;
}

static T_USB_INTERFACE_DESC *usbh_dev_if_descs_get(T_USB_CONFIG_DESC *descs, uint8_t if_num)
{
    T_USB_INTERFACE_DESC *if_desc = NULL;
    T_USB_DESC_HDR *desc_hdr = NULL;
    uint16_t len_total = descs->wTotalLength;
    uint16_t offset = 0;
    while (offset < len_total)
    {
        desc_hdr = (T_USB_DESC_HDR *)((uint8_t *)descs + offset);

        if (desc_hdr->bDescriptorType == USB_DESC_TYPE_INTERFACE)
        {
            if (((T_USB_INTERFACE_DESC *)desc_hdr)->bInterfaceNumber == if_num)
            {
                if_desc = (T_USB_INTERFACE_DESC *)desc_hdr;
                break;
            }
        }

        offset +=  desc_hdr->bLength;
    }

    return if_desc;
}


int32_t usbh_dev_ep_desc_traverse(T_USB_HOST_CLASS_DRIVER *driver,
                                  T_USB_INTERFACE_DESC *if_descs, USB_HOST_CLASS_DRIVER_CB cb)
{
    uint8_t ep_cnt = if_descs->bNumEndpoints;
    T_USB_DESC_HDR *desc_hdr = (T_USB_DESC_HDR *)(if_descs + 1);
    int32_t ret = 0;

    USB_PRINT_INFO3("usbh_dev_ep_desc_traverse 0x%p 0x%p %d", if_descs, desc_hdr, ep_cnt);
    for (uint8_t i = 0; i < ep_cnt; i++)
    {
        USB_PRINT_INFO2("usbh_dev_ep_desc_traverse 0x%p %d", desc_hdr, desc_hdr->bDescriptorType);
        if (desc_hdr->bDescriptorType == USB_DESC_TYPE_ENDPOINT)
        {
            if (cb)
            {
                cb(driver, desc_hdr);
            }
        }
        desc_hdr = (T_USB_DESC_HDR *)((uint32_t)desc_hdr + desc_hdr->bLength);

        if (desc_hdr->bDescriptorType == USB_DESC_TYPE_INTERFACE)
        {
            ret = 0;
            break;
        }
    }

    return ret;
}

static T_DRIVER_ITEM *usbh_class_driver_get(uint8_t class, uint8_t subclass)
{
    T_DRIVER_ITEM *class_driver_item = NULL;

    USB_UTILS_LIST_FOREACH(&g_usb_host->drivers, T_DRIVER_ITEM *, class_driver_item)
    {
        if ((class_driver_item->driver.class == class) && (class_driver_item->driver.subclass == subclass))
        {
            return class_driver_item;
        }
    }

    return NULL;
}

static int32_t usbh_set_cfg_complete(T_USB_HOST_XFER *xfer)
{
    T_USB_HOST *host = (T_USB_HOST *)xfer->priv;
    uint8_t if_num_total = host->device.cfg_descs.cfg_desc.bNumInterfaces;
    T_USB_INTERFACE_DESC *if_desc = NULL;
    uint8_t class = 0;
    uint8_t subclass = 0;

    if (xfer->status == USB_HOST_XFER_STATUS_OK)
    {
        for (uint8_t i = 0; i < if_num_total; i++)
        {
            if_desc = usbh_dev_if_descs_get(&host->device.cfg_descs.cfg_desc, i);
            USB_PRINT_INFO2("usbh_set_cfg_complete:0x%p, %d", if_desc, i);
            if (if_desc)
            {
                class = if_desc->bInterfaceClass;
                subclass = if_desc->bInterfaceSubClass;

                T_DRIVER_ITEM *driver_item = usbh_class_driver_get(class, subclass);

                USB_PRINT_INFO3("usbh_set_cfg_complete:%d, %d, 0x%p", class, subclass, driver_item);
                if (driver_item && driver_item->driver.mount)
                {
                    driver_item->driver.mount(&driver_item->driver, if_desc);
                    driver_item->active = 1;
                }

            }
        }

        usbh_mgr_state_set(USBH_MGR_PORT_STATE_DEV_CONFIGURED, 0);
    }

    return 0;
}

static int32_t usbh_dev_attach(T_USB_HOST *host)
{
//    uint8_t dev_spd = host->device.speed;
    T_USB_HOST_XFER ctrl_xfer;
    T_USB_ENDPOINT_DESC ep0_desc = {.bDescriptorType = USB_EP_TYPE_CONTROL, .wMaxPacketSize = host->device.max_packet_size0};

    memset(&ctrl_xfer, 0, sizeof(T_USB_HOST_XFER));

    if (host->status == HOST_STATUS_IDLE)
    {
        host->status = HOST_STATUS_DEV_CONNECTED;
        USB_PRINT_INFO0("usbh_dev_attach");
        platform_delay_ms(300);

        hal_usbh_port_reset();
        platform_delay_ms(20);;
    }
    else if (host->status == HOST_STATUS_DEV_CONNECTED)
    {
        host->status = HOST_STATUS_DEV_ENUMERATING;
        USB_PRINT_INFO1("usbh_dev_attach speed:%d", host->device.speed);
        ep0_desc.bEndpointAddress = 0x00;
        usbh_pipe_open(host->pipe0_out, &ep0_desc);
        ep0_desc.bEndpointAddress = 0x80;
        usbh_pipe_open(host->pipe0_in, &ep0_desc);

        ctrl_xfer.len = 8;
        ctrl_xfer.complete = usbh_get_dev_desc8_complete;
        ctrl_xfer.trace = "get device descriptor(8B)";
        ctrl_xfer.priv = host;
        CTRL_REQUEST_GET_DESC_CONSTRUCT(ctrl_xfer.setup, USB_DESC_TYPE_DEVICE, ctrl_xfer.len)
        usbh_ctrl_xfer_submit(host, &ctrl_xfer);
    }
    else if (host->status == HOST_STATUS_DEV_MAXPACKETSIZE0_GOT)
    {

        ep0_desc.bEndpointAddress = 0x00;
        usbh_pipe_open(host->pipe0_out, &ep0_desc);
        ep0_desc.bEndpointAddress = 0x80;
        usbh_pipe_open(host->pipe0_in, &ep0_desc);
        host->device.addr = 1;

        ctrl_xfer.len = 0;
        ctrl_xfer.complete = usbh_set_addr_complete;
        ctrl_xfer.trace = "set address";
        ctrl_xfer.priv = host;
        CTRL_REQUEST_SET_ADDR_CONSTRUCT(ctrl_xfer.setup, host->device.addr)
        usbh_ctrl_xfer_submit(host, &ctrl_xfer);

        ctrl_xfer.len = sizeof(T_USB_DEVICE_DESC);
        ctrl_xfer.complete = usbh_get_dev_desc_complete;
        ctrl_xfer.trace = "get device descriptor";
        CTRL_REQUEST_GET_DESC_CONSTRUCT(ctrl_xfer.setup, USB_DESC_TYPE_DEVICE, sizeof(T_USB_DEVICE_DESC));
        usbh_ctrl_xfer_submit(host, &ctrl_xfer);

        ctrl_xfer.len = sizeof(T_USB_CONFIG_DESC);
        ctrl_xfer.complete = usbh_get_cfg_desc_complete;
        ctrl_xfer.trace = "get config descriptor";
        CTRL_REQUEST_GET_DESC_CONSTRUCT(ctrl_xfer.setup, USB_DESC_TYPE_CONFIG, sizeof(T_USB_CONFIG_DESC));
        usbh_ctrl_xfer_submit(host, &ctrl_xfer);

        ctrl_xfer.len = 0xff;
        ctrl_xfer.pre_xfer = usbh_get_full_cfg_descs_pre_xfer;
        ctrl_xfer.complete = usbh_get_cfg_desc_complete;
        ctrl_xfer.trace = "get full config descriptors";
        CTRL_REQUEST_GET_DESC_CONSTRUCT(ctrl_xfer.setup, USB_DESC_TYPE_CONFIG, ctrl_xfer.len);
        usbh_ctrl_xfer_submit(host, &ctrl_xfer);

        ctrl_xfer.len = 0;
        ctrl_xfer.pre_xfer = NULL;
        ctrl_xfer.complete = usbh_set_cfg_complete;
        ctrl_xfer.trace = "set config";
        CTRL_REQUEST_SET_CONFIG_CONSTRUCT(ctrl_xfer.setup, 1);
        usbh_ctrl_xfer_submit(host, &ctrl_xfer);
    }

    return 0;
}


int usbh_dev_detach(T_USB_HOST *host)
{
    T_USB_HOST_XFER_ITEM *xfer_item = NULL;
    T_DRIVER_ITEM *class_driver_item = NULL;
    USB_PRINT_INFO0("usbh_dev_detach");

    USB_UTILS_LIST_FOREACH(&host->drivers, T_DRIVER_ITEM *, class_driver_item)
    {
        if (class_driver_item->active)
        {
            if (class_driver_item->driver.unmount)
            {
                class_driver_item->driver.unmount(&class_driver_item->driver, NULL);
            }
            class_driver_item->active = 0;
        }

    }

    host->status = HOST_STATUS_IDLE;
    memset(&host->device, 0, sizeof(host->device));
    host->device.max_packet_size0 = 8;

    host->pipe0_out->idle = 1;
    host->pipe0_in->idle = 1;

    USB_UTILS_LIST_FOREACH(&host->ctrl_xfer_queue_pending, T_USB_HOST_XFER_ITEM *, xfer_item)
    {
        USB_UTILS_LIST_REMOVE(&host->ctrl_xfer_queue_pending, xfer_item);
        USB_UTILS_LIST_INSERT_TAIL(&host->ctrl_xfer_queue_idle, xfer_item);
    }

    return 0;
}

int usbh_class_driver_register(T_USB_HOST_CLASS_DRIVER *driver)
{
    T_DRIVER_ITEM *driver_item = (T_DRIVER_ITEM *)common_ram_alloc(sizeof(T_DRIVER_ITEM));
    if (driver_item)
    {
        memcpy(&driver_item->driver, driver, sizeof(T_USB_HOST_CLASS_DRIVER));
        USB_UTILS_LIST_INSERT_TAIL(&g_usb_host->drivers, driver_item);
    }

    return 0;
}

int usbh_class_driver_unregister(T_USB_HOST_CLASS_DRIVER *driver)
{
    T_DRIVER_ITEM *driver_item = NULL;
    int s = 0;

    USB_UTILS_CRITICAL_ENTER(s);
    USB_UTILS_LIST_FOREACH(&g_usb_host->drivers, T_DRIVER_ITEM *, driver_item)
    {
        if (driver_item->driver.class == driver->class &&
            driver_item->driver.subclass == driver->subclass &&
            driver_item->driver.mount == driver->mount)
        {
            USB_UTILS_LIST_REMOVE(&g_usb_host->drivers, driver_item);
            USB_UTILS_CRITICAL_EXIT(s);
            common_ram_free(driver_item);
            return 0;
        }
    }
    USB_UTILS_CRITICAL_EXIT(s);

    return -ENOENT;
}

T_USB_HOST_PIPE usbh_pipe_alloc(uint8_t dir, uint32_t mtu, uint8_t is_iso)
{
    T_PIPE *pipes =  g_usb_host->pipes;

    for (uint8_t i = 0; i < HAL_USBH_CHNL_MAX; i++)
    {
        USB_PRINT_INFO3("usbh_pipe_alloc %d %d %d", i, dir, pipes[i].used);
        if (pipes[i].used == 0)
        {
            pipes[i].dir = dir;
            pipes[i].used = 1;
            pipes[i].is_iso = is_iso;
            pipes[i].chnl = hal_usbh_channel_alloc();
            pipes[i].idle = 1;
            pipes[i].host = g_usb_host;
            if (is_iso)
            {
                pipes[i].iso_urb = hal_usbh_iso_urb_alloc(mtu);
            }
            else if (i == HAL_USBH_CHNL_0 || i == HAL_USBH_CHNL_1)
            {
                pipes[i].urb = g_usb_host->ctrl_urb;
            }
            else
            {
                pipes[i].urb = (T_HAL_USBH_REQUEST_BLOCK *)hal_usbh_urb_alloc(mtu);
            }
            USB_PRINT_INFO4("usbh_pipe_alloc %d %d 0x%x 0x%x", i, dir, pipes[i].chnl, &pipes[i]);
            return &pipes[i];
        }
    }

    return NULL;
}


int32_t usbh_pipe_free(T_USB_HOST_PIPE pipe)
{
    T_PIPE *_pipe = (T_PIPE *)pipe;

    if (_pipe)
    {
        USB_PRINT_INFO2("usbh_pipe_free 0x%p 0x%p", pipe, _pipe->chnl);
        _pipe->used = 0;
        hal_usbh_channel_free(_pipe->chnl);
        _pipe->chnl = NULL;
        _pipe->idle = 1;
        if (_pipe->is_iso)
        {
            /* Symmetric with usbh_pipe_alloc: only the iso_urb container is
             * owned by the pipe layer. The per-packet iso_pkt0/iso_pkt1 arrays
             * are owned by the class driver that allocated them and must be
             * freed there before this call (while iso_urb is still valid). */
            if (_pipe->iso_urb)
            {
                hal_usbh_iso_urb_free(_pipe->iso_urb);
            }
        }
        else
        {
            hal_usbh_urb_free(_pipe->urb);
        }
        _pipe->urb = NULL;
        _pipe->is_iso = 0;
    }

    return 0;
}

//static T_USB_HOST_PIPE usbh_pipe_get_by_ch_handle(T_USBH_CHANNEL_HANDLE chnl)
//{
//    T_PIPE *pipes = g_usb_host->pipes;
//    for (uint8_t i = 0; i < HAL_USBH_CHNL_MAX; i++)
//    {
//        if (pipes[i].chnl == chnl)
//        {
//            return &pipes[i];
//        }
//    }

//    return NULL;
//}

int usbh_pipe_ctrl_xfer_submit(T_USB_HOST_XFER *xfer, uint32_t timeout)
{
    return usbh_ctrl_xfer_submit(g_usb_host, xfer);
}

int32_t usbh_pipe_open(T_USB_HOST_PIPE pipe, T_USB_ENDPOINT_DESC *ep_desc)
{
    T_PIPE *_pipe = (T_PIPE *)pipe;
    memcpy(&_pipe->ep_desc, ep_desc, sizeof(T_USB_ENDPOINT_DESC));
    return hal_usbh_channel_init(_pipe->chnl, _pipe->host->device.addr, ep_desc);
}

T_USB_ENDPOINT_DESC *usbh_pipe_ep_desc_get(T_USB_HOST_PIPE pipe)
{
    return &((T_PIPE *)pipe)->ep_desc;
}

static int usbh_pipe_urb_complete(T_HAL_USBH_REQUEST_BLOCK *urb)
{
    T_USB_HOST_XFER *xfer = (T_USB_HOST_XFER *)urb->priv;
    T_PIPE *pipe = (T_PIPE *)xfer->pipe;

    pipe->idle = 1;
    USB_PRINT_INFO3("usbh_pipe_urb_complete %d 0x%p 0x%p", urb->status, pipe, xfer->complete);

    xfer->actual = urb->actual;

    if (urb->status == 0)
    {
        xfer->status = USB_HOST_XFER_STATUS_OK;
        if (xfer->data && pipe->dir == USB_PIPE_DIR_IN)
        {
            memcpy(xfer->data, urb->buf, urb->actual);
        }
    }
    else if (urb->status == -EPIPESTALL)
    {
        xfer->status = USB_HOST_XFER_STATUS_STALL;
    }
    else if (urb->status == -ESHUTDOWN)
    {
        /* Device removed: distinct status so class drivers can terminate the
         * transfer instead of attempting (doomed) stall recovery. */
        xfer->status = USB_HOST_XFER_STATUS_NO_DEV;
    }
    else
    {
        /* Any other error: map explicitly so the reused xfer struct does not
         * leak a stale (e.g. OK) status to the completion callback. */
        xfer->status = USB_HOST_XFER_STATUS_ERROR;
    }

    if (xfer->complete)
    {
        xfer->complete(xfer);
    }

    return 0;
}

int usbh_pipe_xfer_submit(T_USB_HOST_PIPE pipe, T_USB_HOST_XFER *xfer, uint32_t timeout)
{
    T_PIPE *_pipe = (T_PIPE *)pipe;

    if (!(_pipe->idle))
    {
//        ctrl_xfer->status = USB_HOST_XFER_STATUS_ERROR;
//        if(ctrl_xfer->complete)
//        {
//            ctrl_xfer->complete(ctrl_xfer);
//        }
        //TODO add errno
        goto end;
    }
    _pipe->idle = 0;
    _pipe->urb->length = xfer->len;
    _pipe->urb->chnl_handle = _pipe->chnl;
    _pipe->urb->complete = usbh_pipe_urb_complete;
    _pipe->urb->token = HAL_USBH_TOKEN_DATA;
    _pipe->urb->complete_in_isr = xfer->complete_in_isr;
    _pipe->urb->priv = xfer;

    USB_PRINT_INFO2("usbh_pipe_xfer_submit pre_xfer 0x%p 0x%p", xfer->pre_xfer, xfer->complete);
    USB_HOST_XFER_DEBUG_TRACE_PRINT(xfer);
    if (xfer->pre_xfer)
    {
        xfer->pre_xfer(xfer);
    }

    if (_pipe->dir == USB_PIPE_DIR_OUT)
    {
        memcpy(_pipe->urb->buf, xfer->data, xfer->len);
        hal_usbh_channel_tx(_pipe->urb->chnl_handle, _pipe->urb);
    }
    else
    {
        // xfer->data = _pipe->urb->buf;
        hal_usbh_channel_rx(_pipe->urb->chnl_handle, _pipe->urb);
    }
end:
    USB_PRINT_INFO5("usbh_pipe_xfer_submit 0x%p  0x%p  0x%p 0x%p  %d", _pipe, _pipe->urb,
                    _pipe->urb->priv, _pipe->urb->chnl_handle, _pipe->idle);
    return 0;
}

static int32_t usbh_ctrl_xfer_init(T_USB_HOST *host)
{
    host->ctrl_urb = (T_HAL_USBH_REQUEST_BLOCK *)hal_usbh_urb_alloc(CTRL_XFER_DATA_PHASE_MAX_SIZE);
    host->pipe0_out = usbh_pipe_alloc(USB_PIPE_DIR_OUT, CTRL_XFER_DATA_PHASE_MAX_SIZE, 0);
    host->pipe0_in = usbh_pipe_alloc(USB_PIPE_DIR_IN, CTRL_XFER_DATA_PHASE_MAX_SIZE, 0);

    USB_UTILS_LIST_INIT(&host->ctrl_xfer_queue_idle);
    USB_UTILS_LIST_INIT(&host->ctrl_xfer_queue_pending);

    T_USB_HOST_XFER_ITEM *xfer_items = (T_USB_HOST_XFER_ITEM *)common_ram_alloc(sizeof(
                                                                                    T_USB_HOST_XFER_ITEM) * CTRL_XFER_QUEUE_NUM);
    host->ctrl_xfer_items = xfer_items;
    memset(xfer_items, 0, sizeof(T_USB_HOST_XFER_ITEM) * CTRL_XFER_QUEUE_NUM);
    for (uint8_t i = 0; i < CTRL_XFER_QUEUE_NUM; i++)
    {
        xfer_items->xfer.type = T_USB_HOST_XFER_TYPE_CTRL;
        xfer_items->xfer.status = USB_HOST_XFER_STATUS_OK;
        xfer_items->xfer.setup.bmRequestType = USB_REQUEST_TYPE_UNDEF;
        xfer_items->xfer.priv = g_usb_host;
        USB_UTILS_LIST_INSERT_TAIL(&g_usb_host->ctrl_xfer_queue_idle, xfer_items + i);
        USB_PRINT_INFO3("usbh_ctrl_xfer_init:0x%p-0x%p-%d", xfer_items + i,
                        g_usb_host->ctrl_xfer_queue_idle.p_first, i);
    }
    host->device.max_packet_size0 = 8;

    return 0;
}

static int32_t usbh_port_sts_change(uint8_t status, uint8_t speed)
{
    if (status ==  HAL_USBH_STATUS_CONNECTED ||
        status ==  HAL_USBH_STATUS_RESET_DONE)
    {
        if (status ==  HAL_USBH_STATUS_RESET_DONE)
        {
            g_usb_host->device.speed = speed;
            usbh_mgr_state_set(USBH_MGR_PORT_STATE_DEV_RESET_DONE, speed);
        }
        else
        {
            usbh_mgr_state_set(USBH_MGR_PORT_STATE_DEV_ATTACHED, 0);
        }
        usbh_dev_attach(g_usb_host);
    }
    else if (status ==  HAL_USBH_STATUS_DISCONNECTED)
    {
        usbh_dev_detach(g_usb_host);
        /* Notify upper layers the device is gone and re-sync the manager port
         * state, otherwise it stays at DEV_CONFIGURED forever (no detach event,
         * and the re-attach state machine may miss the transition). */
        usbh_mgr_state_set(USBH_MGR_PORT_STATE_DEV_DETTACHED, 0);
    }
    else if (status == HAL_USBH_STATUS_RESUMED)
    {

    }

    return 0;
}


static T_USBH_ISR_BH_FUNC g_usbh_isr_bh_func =
{
    .port_sts_change = usbh_port_sts_change,
    .channel_stalled = NULL,
};

//T_HAL_USBH_ISR_HOOKS usbh_port_channel_hook =
//{
//    .enter = NULL,
//    .handler = usb_host_channel_intr_handler,
//    .exit = NULL
//};
int32_t usbh_suspend(void)
{
    T_USB_HOST *host = g_usb_host;
    T_DRIVER_ITEM *class_driver_item = NULL;
    int32_t ret = 0;

    USB_PRINT_INFO0("usbh_suspend");

    USB_UTILS_LIST_FOREACH(&host->drivers, T_DRIVER_ITEM *, class_driver_item)
    {
        if (class_driver_item->active)
        {
            if (class_driver_item->driver.suspend)
            {
                class_driver_item->driver.suspend(&class_driver_item->driver, NULL);
            }
        }

    }


    return ret;
}

static int32_t usbh_resume_done(T_USB_HOST_XFER *xfer)
{
    T_USB_HOST *host = (T_USB_HOST *)xfer->priv;
    T_DRIVER_ITEM *class_driver_item = NULL;

    USB_PRINT_INFO0("usbh_resume_done");
    if (xfer->status == USB_HOST_XFER_STATUS_OK)
    {

        USB_UTILS_LIST_FOREACH(&host->drivers, T_DRIVER_ITEM *, class_driver_item)
        {
            if (class_driver_item->active)
            {
                if (class_driver_item->driver.resume)
                {
                    class_driver_item->driver.resume(&class_driver_item->driver, NULL);
                }
            }

        }

        usbh_mgr_state_set(USBH_MGR_PORT_STATE_DEV_CONFIGURED, 0);
    }

    return 0;
}

int32_t usbh_resume(void)
{
    T_USB_HOST *host = g_usb_host;
    T_DRIVER_ITEM *class_driver_item = NULL;
    T_USB_HOST_XFER ctrl_xfer;
    T_USB_ENDPOINT_DESC ep0_desc = {.bDescriptorType = USB_EP_TYPE_CONTROL, .wMaxPacketSize = host->device.max_packet_size0};
    int32_t ret = 0;

    // ep0_desc.bEndpointAddress = 0x00;
    // usbh_pipe_open(host->pipe0_out, &ep0_desc);
    // ep0_desc.bEndpointAddress = 0x80;
    // usbh_pipe_open(host->pipe0_in, &ep0_desc);

    // memset(&ctrl_xfer, 0, sizeof(T_USB_HOST_XFER));
    // ctrl_xfer.len = 0;
    // ctrl_xfer.pre_xfer = NULL;
    // ctrl_xfer.complete = usbh_resume_done;
    // ctrl_xfer.trace = "set config";
    // ctrl_xfer.priv = host;
    // CTRL_REQUEST_SET_CONFIG_CONSTRUCT(ctrl_xfer.setup, 1);
    // usbh_ctrl_xfer_submit(host, &ctrl_xfer);

    USB_UTILS_LIST_FOREACH(&host->drivers, T_DRIVER_ITEM *, class_driver_item)
    {
        if (class_driver_item->active)
        {
            if (class_driver_item->driver.resume)
            {
                class_driver_item->driver.resume(&class_driver_item->driver, NULL);
            }
        }

    }

    usbh_mgr_state_set(USBH_MGR_PORT_STATE_DEV_CONFIGURED, 0);

    USB_PRINT_INFO0("usbh_resume");

    return ret;
}

T_HAL_USBH_ISO_REQUEST_BLOCK *usbh_pipe_iso_urb_get(T_USB_HOST_PIPE pipe)
{
    T_PIPE *p = (T_PIPE *)pipe;
    return p ? p->iso_urb : NULL;
}

int usbh_pipe_iso_start(T_USB_HOST_PIPE pipe,
                        T_HAL_USBH_ISO_REQUEST_BLOCK *iso_urb)
{
    T_PIPE *p = (T_PIPE *)pipe;
    iso_urb->chnl_handle = p->chnl;
    return hal_usbh_iso_channel_start(p->chnl, iso_urb);
}

int usbh_pipe_iso_stop(T_USB_HOST_PIPE pipe,
                       T_HAL_USBH_ISO_REQUEST_BLOCK *iso_urb)
{
    T_PIPE *p = (T_PIPE *)pipe;
    return hal_usbh_iso_channel_stop(p->chnl, iso_urb);
}

/* Manager event callback: on stop (port state -> PDN) with a device still
 * attached, proactively run the detach cleanup (unmount + reset core state),
 * reusing the physical-unplug path. The in-flight requests are already nuked
 * synchronously by usb_hc_channel_free (during unmount) / usb_hc_deinit. */
static int usbh_mgr_evt_handle(T_USBH_MGR_EVT evt, T_USBH_MGR_EVT_PARAM *param)
{
    if (evt == USBH_MGR_EVT_PORT_STATE_CHANGED &&
        param->port_state.state == USBH_MGR_PORT_STATE_PDN)
    {
        /* host->status != IDLE means a device was attached and not yet cleaned.
         * After a normal unplug detach already ran (status == IDLE) -> skip. */
        if (g_usb_host && g_usb_host->status != HOST_STATUS_IDLE)
        {
            USB_PRINT_INFO0("usbh_mgr_evt_handle: stop with device attached, force detach");
            usbh_dev_detach(g_usb_host);
        }
    }

    return 0;
}

int usbh_init(void)
{
    uint32_t size = sizeof(T_USB_HOST) + sizeof(T_PIPE) * HAL_USBH_CHNL_MAX;
    g_usb_host = (T_USB_HOST *)common_ram_alloc(size);
    if (g_usb_host)
    {
        memset(g_usb_host, 0, size);

        usbh_ctrl_xfer_init(g_usb_host);

        USB_UTILS_LIST_INIT(&g_usb_host->drivers);

    }
    usbh_isr_bh_func_register(&g_usbh_isr_bh_func);

    /* Subscribe to port-state changes to drive detach on stop (see above). */
    T_USBH_MGR_EVT_MSK msk = {.d32 = 0};
    msk.b.port_sts_changed = 1;
    usbh_mgr_cb_register(msk, usbh_mgr_evt_handle);

    return 0;
}

/* Mirror of usbh_ctrl_xfer_init(): release the ep0 channels, the shared
 * control urb and the xfer-item block. */
static int32_t usbh_ctrl_xfer_deinit(T_USB_HOST *host)
{
    /* pipe0_in / pipe0_out share host->ctrl_urb (see usbh_pipe_alloc for
     * CHNL_0/1), so free the channels here but the urb only once below. */
    if (host->pipe0_in)
    {
        hal_usbh_channel_free(((T_PIPE *)host->pipe0_in)->chnl);
        ((T_PIPE *)host->pipe0_in)->used = 0;
        host->pipe0_in = NULL;
    }
    if (host->pipe0_out)
    {
        hal_usbh_channel_free(((T_PIPE *)host->pipe0_out)->chnl);
        ((T_PIPE *)host->pipe0_out)->used = 0;
        host->pipe0_out = NULL;
    }

    if (host->ctrl_urb)
    {
        hal_usbh_urb_free(host->ctrl_urb);
        host->ctrl_urb = NULL;
    }

    USB_UTILS_LIST_INIT(&host->ctrl_xfer_queue_idle);
    USB_UTILS_LIST_INIT(&host->ctrl_xfer_queue_pending);
    if (host->ctrl_xfer_items)
    {
        common_ram_free(host->ctrl_xfer_items);
        host->ctrl_xfer_items = NULL;
    }

    return 0;
}

int usbh_deinit(void)
{
    T_USB_HOST *host = g_usb_host;
    T_DRIVER_ITEM *driver_item = NULL;

    /* Stop bottom-half dispatch into this layer first. Caller must have run
     * usbh_isr_disable() already (device quiesced) before freeing memory. */
    usbh_mgr_cb_unregister(usbh_mgr_evt_handle);
    usbh_isr_bh_func_unregister(&g_usbh_isr_bh_func);

    if (host == NULL)
    {
        return 0;
    }

    usbh_ctrl_xfer_deinit(host);

    /* Free any class-driver items still on the list (each was allocated in
     * usbh_class_driver_register). */
    USB_UTILS_LIST_FOREACH(&host->drivers, T_DRIVER_ITEM *, driver_item)
    {
        USB_UTILS_LIST_REMOVE(&host->drivers, driver_item);
        common_ram_free(driver_item);
    }

    common_ram_free(host);
    g_usb_host = NULL;

    return 0;
}

uint8_t usbh_dev_speed_get(void)
{
    return g_usb_host ? g_usb_host->device.speed : HAL_USBH_SPEED_FULL;
}
