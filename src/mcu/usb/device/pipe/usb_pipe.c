/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */
#include <stdlib.h>
#include <string.h>
#include "usb_pipe.h"
#include "trace.h"
#include "os_sync.h"
#include "errno.h"
#include "usb_spec20.h"
#include "usb_utils.h"
#include "usb_composite_dev.h"
#include "hal_usb.h"
#include "usb_task.h"

static int fail_line = 0;

typedef struct _t_usb_pipe_req
{
    struct _t_usb_pipe_req *p_next;
    void *buf;
    uint32_t len;
} T_USB_PIPE_REQ;

typedef struct _t_usb_pipe_tx
{
    void *buf;
    T_USB_PIPE_REQ *cur_req;
    T_USB_UTILS_LIST pending_reqs;
    T_USB_UTILS_LIST idle_reqs;
    T_USB_PIPE_REQ reqs[];
} T_USB_PIPE_TX;

typedef struct _t_usb_pipe_rx
{
    uint8_t idx;
    T_HAL_USB_REQUEST_BLOCK *urb0;
    T_HAL_USB_REQUEST_BLOCK *urb1;
} T_USB_PIPE_RX;

typedef struct _t_usb_pipe_db
{
    struct _t_usb_pipe_db *p_next;
    bool is_in;
    void *ep_handle;
    T_USB_PIPE_ATTR attr;
    T_HAL_USB_REQUEST_BLOCK *urb;
    T_USB_ENDPOINT_DESC **ep_desc;
    USB_PIPE_CB cb;
    union
    {
        T_USB_PIPE_TX *tx;
        T_USB_PIPE_RX *rx;
    } priv;
} T_USB_PIPE_DB;

static int usb_pipe_ep_data_send(void *handle, uint8_t *buf, uint32_t len);
static int usb_pipe_out_cb(T_HAL_USB_REQUEST_BLOCK *urb);

T_USB_UTILS_LIST g_pipe_list = {.count = 0};

static T_USB_PIPE_DB *usb_pipe_match(void *drv)
{
    T_USB_PIPE_DB *walker = NULL;

    if (USB_UTILS_LIST_EMPTY(&g_pipe_list) == false)
    {
        USB_UTILS_LIST_FOREACH(&g_pipe_list,  T_USB_PIPE_DB *, walker)
        {
            if (walker->ep_handle == drv)
            {
                return walker;
            }
        }
    }

    return NULL;
}

static int32_t usb_pipe_tx_init(T_USB_PIPE_DB *pipe, uint8_t pending_req_num)
{
    T_HAL_USB_REQUEST_BLOCK *urb = NULL;
    void *ep_handle = pipe->ep_handle;
    T_USB_PIPE_REQ *req = NULL;

    int32_t ret = 0;

    pipe->is_in = 1;
    if (pipe->attr.direct)
    {
        urb = hal_usb_urb_alloc(0);
        urb->buf = NULL;
    }
    else
    {
        urb = hal_usb_urb_alloc(pipe->attr.mtu);
    }

    urb->ep_handle = ep_handle;
    urb->complete_in_isr = pipe->attr.high_throughput;
    urb->priv = pipe;
    urb->zlp = pipe->attr.zlp;
    pipe->urb = urb;

    if (pending_req_num != 0)
    {
        uint32_t mtu4 = USB_UTILS_ALIGN_ROUNDUP(pipe->attr.mtu, 4);//4 byte aligned

        pipe->priv.tx = malloc(sizeof(T_USB_PIPE_TX) + pending_req_num * sizeof(T_USB_PIPE_REQ));
        if (!pipe->priv.tx)
        {
            fail_line = __LINE__;
            ret = -ENOMEM;
            goto end;
        }
        memset(pipe->priv.tx, 0, sizeof(T_USB_PIPE_TX) + pending_req_num * sizeof(T_USB_PIPE_REQ));
        //TODO: add pkt ram alloc for BB2
        if (pipe->attr.direct)
        {
            pipe->priv.tx->buf = (uint8_t *)USB_PKT_RAM_ALLOC(pending_req_num * mtu4);
        }
        else
        {
            pipe->priv.tx->buf = (uint8_t *)malloc(pending_req_num * mtu4);
        }


        if (!pipe->priv.tx->buf)
        {
            fail_line = __LINE__;
            ret = -ENOMEM;
            goto end;
        }
        memset(pipe->priv.tx->buf, 0, pending_req_num * mtu4);
        USB_UTILS_LIST_INIT(&(pipe->priv.tx->pending_reqs));
        USB_UTILS_LIST_INIT(&(pipe->priv.tx->idle_reqs));
        T_USB_PIPE_REQ *reqs = pipe->priv.tx->reqs;
        for (uint8_t i = 0; i < pending_req_num; i++)
        {
            req = reqs + i;
            memset(req, 0, sizeof(T_USB_PIPE_REQ));
            req->buf = (uint8_t *)pipe->priv.tx->buf + i * mtu4;
            USB_UTILS_LIST_INSERT_TAIL(&(pipe->priv.tx->idle_reqs), req);
        }
    }
end:
    USB_PRINT_INFO2("""usb_pipe_tx_init, pipe %x, fail line %d", pipe, fail_line);
    return ret;
}

static int32_t usb_pipe_rx_init(T_USB_PIPE_DB *pipe)
{
    T_HAL_USB_REQUEST_BLOCK *urb = NULL;
    void *ep_handle = pipe->ep_handle;
    int32_t ret = 0;

    pipe->is_in = 0;
    if (pipe->attr.direct)
    {
        urb = hal_usb_urb_alloc(0);
        urb->ep_handle = ep_handle;
        urb->complete_in_isr = pipe->attr.high_throughput;
        urb->complete = usb_pipe_out_cb;
        urb->priv = pipe;
        urb->length = pipe->attr.mtu;
        urb->buf = NULL;
        pipe->urb = urb;
    }
    else
    {
        pipe->priv.rx = malloc(sizeof(T_USB_PIPE_RX));
        if (!pipe->priv.rx)
        {
            fail_line = __LINE__;
            ret = -ENOMEM;
            goto end;
        }
        memset(pipe->priv.rx, 0, sizeof(T_USB_PIPE_RX));

        urb = hal_usb_urb_alloc(pipe->attr.mtu);
        urb->ep_handle = ep_handle;
        urb->complete_in_isr = pipe->attr.high_throughput;
        urb->complete = usb_pipe_out_cb;
        urb->priv = pipe;
        urb->length = pipe->attr.mtu;
        pipe->priv.rx->urb0 = urb;
        urb = hal_usb_urb_alloc(pipe->attr.mtu);
        urb->ep_handle = ep_handle;
        urb->complete_in_isr = pipe->attr.high_throughput;
        urb->complete = usb_pipe_out_cb;
        urb->priv = pipe;
        urb->length = pipe->attr.mtu;
        pipe->priv.rx->urb1 = urb;

        pipe->priv.rx->idx = 0;
        pipe->urb = pipe->priv.rx->urb0;
    }

end:
    USB_PRINT_INFO2("usb_pipe_rx_init, pipe %x, fail line %d", pipe, fail_line);
    return ret;
}

void *usb_pipe_open(T_USB_ENDPOINT_DESC **desc, uint8_t ep_addr, T_USB_PIPE_ATTR attr,
                    uint8_t pending_req_num, USB_PIPE_CB cb)
{
    T_USB_PIPE_DB *pipe = NULL;
    void *ep_handle = NULL;

    ep_handle = hal_usb_ep_handle_get(ep_addr);
    pipe = usb_pipe_match(ep_handle);
    if (pipe)
    {
        if (pipe->attr.direct && pipe->urb)
        {
            pipe->urb->buf = NULL;
        }
        goto end;
    }

    pipe = (T_USB_PIPE_DB *)malloc(sizeof(T_USB_PIPE_DB));
    if (!pipe)
    {
        fail_line = __LINE__;
        goto end;
    }
    memset(pipe, 0, sizeof(T_USB_PIPE_DB));

    memcpy(&(pipe->attr), &attr, sizeof(T_USB_PIPE_ATTR));
    pipe->ep_handle = ep_handle;
    if (USB_UTILS_LIST_EMPTY(&g_pipe_list))
    {
        USB_UTILS_LIST_INIT(&g_pipe_list);
    }
    USB_UTILS_LIST_INSERT_TAIL(&g_pipe_list, pipe);

    pipe->ep_desc = desc;
    pipe->cb = cb;

    if ((ep_addr & USB_DIR_MASK) == USB_DIR_IN)
    {
        usb_pipe_tx_init(pipe, pending_req_num);
    }
    else
    {
        usb_pipe_rx_init(pipe);
    }

end:
    USB_PRINT_INFO2("usb_pipe_open, pipe %x, fail line %d", pipe, fail_line);
    return pipe;
}

static int usb_pipe_tx_deinit(T_USB_PIPE_DB *pipe)
{
    T_USB_PIPE_REQ *req = NULL;

    if (pipe->urb)
    {
        hal_usb_urb_free(pipe->urb);
        pipe->urb = NULL;
    }

    if (pipe->priv.tx)
    {
        if (pipe->priv.tx->buf)
        {
            if (pipe->attr.direct)
            {
                USB_PKT_RAM_FREE(pipe->priv.tx->buf);
            }
            else
            {
                free(pipe->priv.tx->buf);
            }
            pipe->priv.tx->buf = NULL;
        }
        USB_UTILS_LIST_FOREACH(&pipe->priv.tx->idle_reqs, T_USB_PIPE_REQ *, req)
        {
            USB_UTILS_LIST_REMOVE(&pipe->priv.tx->idle_reqs, req);
        }
        USB_UTILS_LIST_FOREACH(&pipe->priv.tx->pending_reqs, T_USB_PIPE_REQ *, req)
        {
            USB_UTILS_LIST_REMOVE(&pipe->priv.tx->pending_reqs, req);
        }
        free(pipe->priv.tx);
        pipe->priv.tx = NULL;
    }

    return ESUCCESS;
}

static int usb_pipe_rx_deinit(T_USB_PIPE_DB *pipe)
{
    if (pipe->attr.direct)
    {
        if (pipe->urb)
        {
            hal_usb_urb_free(pipe->urb);
            pipe->urb = NULL;
        }
    }
    else
    {
        if (pipe->priv.rx)
        {
            if (pipe->priv.rx->urb0)
            {
                hal_usb_urb_free(pipe->priv.rx->urb0);
                pipe->priv.rx->urb0 = NULL;
            }
            if (pipe->priv.rx->urb1)
            {
                hal_usb_urb_free(pipe->priv.rx->urb1);
                pipe->priv.rx->urb1 = NULL;
            }
            free(pipe->priv.rx);
            pipe->priv.rx = NULL;
        }
    }

    return ESUCCESS;
}


int _usb_pipe_close(T_USB_PIPE_DB *pipe)
{
    uint32_t s = os_lock();
    pipe->ep_handle = NULL;
    pipe->cb = NULL;

    if (pipe->is_in)
    {
        usb_pipe_tx_deinit(pipe);
    }
    else
    {
        usb_pipe_rx_deinit(pipe);
    }
    memset(&pipe->attr, 0, sizeof(T_USB_PIPE_ATTR));
    pipe->ep_desc = NULL;
    free(pipe);
    os_unlock(s);

    return ESUCCESS;
}

int usb_pipe_close(void *handle)
{
    T_USB_PIPE_DB *pipe = (T_USB_PIPE_DB *)handle;
    T_USB_PIPE_DB *pipe_tmp = NULL;
    bool found = false;

    if (pipe)
    {
        uint32_t s = os_lock();
        USB_UTILS_LIST_FOREACH(&g_pipe_list,  T_USB_PIPE_DB *, pipe_tmp)
        {
            if (pipe_tmp == pipe)
            {
                found = true;
                USB_UTILS_LIST_REMOVE(&g_pipe_list, pipe_tmp);
                break;
            }
        }
        os_unlock(s);

        if (!found)
        {
            USB_PRINT_ERROR1("usb_pipe_close fail pipe 0x%x", pipe);
            return -ENXIO;
        }
        usb_task_pending_call((T_USB_TASK_PENDING_CALL)_usb_pipe_close, pipe);
    }

    return ESUCCESS;
}

int usb_pipe_pending_num_get(void *handle)
{
    T_USB_PIPE_DB *pipe = (T_USB_PIPE_DB *)handle;
    if (!pipe)
    {
        return -EFAULT;
    }

    return pipe->priv.tx->pending_reqs.count;
}

USB_USER_SPEC_SECTION
static void usb_pipe_pending_req_handle(T_USB_PIPE_DB *pipe)
{
    bool send_now = false;
    T_USB_PIPE_REQ  *req = NULL;
    uint32_t s;

    s = os_lock();
    if (pipe->priv.tx && pipe->priv.tx->cur_req == NULL && pipe->priv.tx->pending_reqs.count > 0)
    {
        USB_UTILS_LIST_REMOVE_HEAD(&(pipe->priv.tx->pending_reqs), req);
        pipe->priv.tx->cur_req = req;
        send_now = true;
    }
    os_unlock(s);

    if (send_now)
    {
        usb_pipe_ep_data_send(pipe, pipe->priv.tx->cur_req->buf, pipe->priv.tx->cur_req->len);
    }
}

USB_USER_SPEC_SECTION
static int usb_pipe_in_xfer_done(T_HAL_USB_REQUEST_BLOCK *urb)
{
    int ret = ESUCCESS;
    uint32_t s;
    T_USB_PIPE_DB *pipe = urb->priv;
    if (!pipe)
    {
        fail_line = __LINE__;
        ret = -EFAULT;
        goto end;
    }

    if (pipe->cb)
    {
        pipe->cb(pipe, urb->buf, urb->actual, urb->status);
    }
    s = os_lock();
    if (pipe->priv.tx)
    {
        if (urb->status != ESUCCESS)
        {
            usb_pipe_flush(pipe);
            os_unlock(s);
        }
        else
        {
            USB_UTILS_LIST_INSERT_TAIL(&(pipe->priv.tx->idle_reqs), pipe->priv.tx->cur_req);
            pipe->priv.tx->cur_req = NULL;
            os_unlock(s);

            usb_pipe_pending_req_handle(pipe);
        }
    }
    else
    {
        os_unlock(s);
    }

end:
    if (ret != ESUCCESS)
    {
        USB_PRINT_INFO5("usb_pipe_in_xfer_done, result %d, fail line %d, length %d, actual 0x%x, urb status %d",
                        ret, fail_line, urb->length, urb->actual, urb->status);
    }
    return ret;
}

USB_USER_SPEC_SECTION
static int usb_pipe_ep_data_send(void *handle, uint8_t *buf, uint32_t len)
{
    T_HAL_USB_REQUEST_BLOCK *urb = NULL;
    T_USB_ENDPOINT_DESC *ep_desc = NULL;
    T_USB_PIPE_DB *pipe = (T_USB_PIPE_DB *)handle;
    int ret = ESUCCESS;
    if (!pipe)
    {
        fail_line = __LINE__;
        ret = -EFAULT;
        goto end;
    }

    urb = pipe->urb;
    ep_desc = *(pipe->ep_desc);
    if (!ep_desc)
    {
        fail_line = __LINE__;
        ret = -EFAULT;
        goto end;
    }
    urb->length = len;
    urb->ep_handle = pipe->ep_handle;
    if (!pipe->attr.direct)
    {
        memcpy(urb->buf, buf, len);
    }
    else
    {
        if ((uint32_t)buf & 0x03)
        {
            USB_PRINT_ERROR1("usb_pipe_ep_data_send, buf %x not 4 byte aligned", buf);
            fail_line = __LINE__;
            ret = -EFAULT;
            goto end;
        }
        urb->buf = buf;
    }
    urb->complete = usb_pipe_in_xfer_done;
    urb->zlp = (pipe->attr.zlp && ((len % ep_desc->wMaxPacketSize) == 0));
    // if (pipe->attr.zlp)
    // {
    //     if ((urb->length % ep_desc->wMaxPacketSize) == 0)
    //     {
    //         urb->zlp = 1;// send zlp
    //     }
    //     else
    //     {
    //         urb->zlp = 0;// send zlp
    //     }
    // }
    // urb->zlp = pipe->attr.zlp;
    ret = hal_usb_ep_tx(urb->ep_handle, urb);
    if (ret != ESUCCESS)
    {
        fail_line = __LINE__;
        ret = -EINVAL;
        goto end;
    }

end:
    if (ret != ESUCCESS)
    {
        USB_PRINT_INFO4("usb_pipe_ep_data_send, result %d, fail line %d, buf %x, len %d", ret, fail_line,
                        buf, len);
    }
    return ret;
}

USB_USER_SPEC_SECTION
int usb_pipe_flush(void *handle)
{
    T_USB_PIPE_DB *pipe = (T_USB_PIPE_DB *)handle;
    T_USB_PIPE_REQ *req = NULL;
    int s = 0;
    int ret = ESUCCESS;

    s = os_lock();
    if (pipe)
    {
        if (pipe->is_in)
        {
            if (pipe->priv.tx)
            {
                req = pipe->priv.tx->cur_req;
                if (req)
                {
                    USB_UTILS_LIST_INSERT_TAIL(&pipe->priv.tx->idle_reqs, req);
                }
                pipe->priv.tx->cur_req = NULL;
                USB_UTILS_LIST_FOREACH(&pipe->priv.tx->pending_reqs, T_USB_PIPE_REQ *, req)
                {
                    USB_UTILS_LIST_INSERT_TAIL(&pipe->priv.tx->idle_reqs, req);
                }
                USB_UTILS_LIST_INIT(&pipe->priv.tx->pending_reqs);
            }

        }

        if (pipe->attr.direct && pipe->urb)
        {
            pipe->urb->buf = NULL;
        }
    }
    os_unlock(s);

    return ret;
}

int usb_pipes_nuke(int err)
{
    T_USB_PIPE_DB *pipe = NULL;
    int s = 0;

    s = os_lock();
    USB_UTILS_LIST_FOREACH(&g_pipe_list, T_USB_PIPE_DB *, pipe)
    {
        usb_pipe_flush(pipe);
    }
    os_unlock(s);

    return ESUCCESS;
}

USB_USER_SPEC_SECTION
int usb_pipe_send(void *handle, void *buf, uint32_t len)
{
    int ret = ESUCCESS;
    bool send_now = true;
    T_USB_PIPE_REQ  *req = NULL;
    T_USB_PIPE_DB *pipe = (T_USB_PIPE_DB *)handle;
    uint32_t s;
    uint8_t *buf_to_send = buf;
    uint32_t len_to_send = len;

    if (!pipe)
    {
        fail_line = __LINE__;
        ret = -EFAULT;
        goto end;
    }

    if (len > pipe->attr.mtu)
    {
        fail_line = __LINE__;
        ret = -EFAULT;
        goto end;
    }

    s = os_lock();
    if (pipe->priv.tx)
    {

        USB_UTILS_LIST_REMOVE_HEAD(&(pipe->priv.tx->idle_reqs), req);
        if (!req)
        {
            if (pipe->attr.congestion_ctrl == USB_PIPE_CONGESTION_CTRL_DROP_FIRST)
            {
                USB_UTILS_LIST_REMOVE_HEAD(&(pipe->priv.tx->pending_reqs), req);
            }
            else
            {
                fail_line = __LINE__;
                ret = -EFAULT;
                os_unlock(s);
                goto end;
            }
        }

        memcpy(req->buf, buf, len);
        req->len = len;
        // USB_PRINT_INFO2("usb_pipe_send:0x%x-0x%x", pipe->priv.tx->pending_reqs.count,
        //                 pipe->priv.tx->cur_req);
        if (pipe->priv.tx->pending_reqs.count > 0 || pipe->priv.tx->cur_req != NULL)
        {
            USB_UTILS_LIST_INSERT_TAIL(&(pipe->priv.tx->pending_reqs), req);
            send_now = false;
        }
        else
        {
            pipe->priv.tx->cur_req = req;
            send_now = true;
        }

        buf_to_send = pipe->priv.tx->cur_req->buf;
        len_to_send =  pipe->priv.tx->cur_req->len;
    }
    os_unlock(s);

    if (send_now)
    {
        ret = usb_pipe_ep_data_send(pipe, buf_to_send, len_to_send);
        if (ret != ESUCCESS)
        {
            if (pipe->cb)
            {
                pipe->cb(pipe, pipe->urb->buf, len_to_send, ret);
            }
            if (pipe->priv.tx)
            {
                usb_pipe_flush(pipe);
            }
        }
    }

end:
    if (ret != ESUCCESS)
    {
        USB_PRINT_INFO2("usb_pipe_send, result %d, fail line %d", ret, fail_line);
    }
    return ret;
}

static int usb_pipe_out_cb(T_HAL_USB_REQUEST_BLOCK *urb)
{
    int32_t status = urb->status;
    int ret = ESUCCESS;
    T_USB_PIPE_DB *pipe = urb->priv;
    uint8_t *buf = urb->buf;

    if (pipe->attr.direct)
    {
        urb->buf = NULL;
    }
    if (status == -ESHUTDOWN)
    {
        fail_line = __LINE__;
        ret = -ESHUTDOWN;
    }

    if (pipe->cb)
    {
        pipe->cb(pipe, buf, urb->actual, urb->status);
    }

//end:
    if (ret < 0)
    {
        USB_PRINT_INFO6("usb_pipe_out_cb, result %d, fail line %d, status %d, buf 0x%x, actual 0x%x, urb:0x%x",
                        ret, fail_line, urb->status, urb->buf, urb->actual, urb);
    }

    return ret;
}

int usb_pipe_recv(void *handle, uint8_t *buf, uint32_t len)
{
    int ret = ESUCCESS;
    T_USB_PIPE_DB *pipe = (T_USB_PIPE_DB *)handle;
    T_HAL_USB_REQUEST_BLOCK *urb = NULL;
    T_USB_PIPE_RX *pipe_rx_priv = NULL;

    if (!pipe)
    {
        fail_line = __LINE__;
        ret = -EFAULT;
        goto end;
    }
    pipe_rx_priv = pipe->priv.rx;
    urb = pipe->urb;
    urb->length = len;
    if (pipe->attr.direct)
    {
        if (urb->buf)
        {
            fail_line = __LINE__;
            ret = -EINPROGRESS;
            goto end;
        }

        if ((uint32_t)buf & 0x03)
        {
            fail_line = __LINE__;
            ret = -EFAULT;
            goto end;
        }
        urb->buf = buf;
    }
    ret = hal_usb_ep_rx(urb->ep_handle, urb);
    if (ret == ESUCCESS)
    {
        if (!pipe->attr.direct)
        {
            pipe_rx_priv->idx = pipe_rx_priv->idx ^ 1;
            pipe->urb = (pipe_rx_priv->idx == 0) ? pipe_rx_priv->urb0 : pipe_rx_priv->urb1;
        }
    }
    else
    {
        if (pipe->attr.direct)
        {
            pipe->urb->buf = NULL;
        }
    }
end:
    if (ret < 0)
    {
        USB_PRINT_INFO2("usb_pipe_recv result %d, fail line %d",  ret, fail_line);
    }
    return ret;
}

int usb_pipe_stall_set(void *handle, int err)
{
    void *ep_handle = NULL;
    T_USB_PIPE_DB *pipe = (T_USB_PIPE_DB *)handle;
    int ret = ESUCCESS;

    if (!pipe)
    {
        fail_line = __LINE__;
        ret = -EFAULT;
        goto end;
    }

    ep_handle = pipe->ep_handle;
    ret = hal_usb_ep_stall_set(ep_handle, err);
end:
    USB_PRINT_INFO2("usb_pipe_stall_set, result %d, fail line %d", ret, fail_line);
    return ret;
}

int usb_pipe_stall_clear(void *handle)
{
    T_USB_PIPE_DB *pipe = (T_USB_PIPE_DB *)handle;
    void *ep_handle = pipe->ep_handle;
    // bool stall = hal_usb_ep_stall_status_get(pipe->urb->ep_handle);

    if (pipe->attr.direct && pipe->urb)
    {
        pipe->urb->buf = NULL;
    }
    hal_usb_ep_stall_clear(ep_handle);
    // if ((ep_desc->bEndpointAddress & USB_DIR_MASK) == USB_DIR_OUT)
    // {
    //     if (stall)
    //     {
    //         usb_pipe_recv(handle);
    //     }
    // }
    return ESUCCESS;
}

T_USB_PIPE_ATTR *usb_pipe_attr_get(void *handle)
{
    T_USB_PIPE_DB *pipe = (T_USB_PIPE_DB *)handle;

    return &(pipe->attr);
}
