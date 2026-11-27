/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */
#include <stdbool.h>
#include "rtl876x_nvic.h"
#include "hal_usbh.h"
#include "usbh_isr.h"
#include "usb_task.h"
#include "usbh_mgr_int.h"
//TODO

static T_USBH_ISR_BH_FUNC *g_usbh_isr_bh_func = NULL;

typedef enum
{
    USBH_ISR_MSG_UNDEFINED,
    USBH_ISR_MSG_PORT_STS_CHANGE,
    USBH_ISR_MSG_CHANNEL_XFER_DONE,
    USBH_ISR_MSG_CHANNEL_STALLED,

} T_USBH_ISR_MSG;

static uint8_t g_usbh_isr_pending = 0;

static int32_t usbh_isr_enter(void)
{
    NVIC_DisableIRQ(USB_IRQn);

    return 0;
}

static int32_t usbh_isr_exit(void)
{
    if (g_usbh_isr_pending == 0)
    {
        NVIC_EnableIRQ(USB_IRQn);
    }

    return 0;
}
int32_t usbh_intr_handler(T_HAL_USBH_IRQ irq, T_HAL_USBH_ISR_PARAM *param)
{
    T_USB_TASK_MSG msg = {.group = USB_TASK_MSG_GROUP_HOST_HAL, .type = USBH_ISR_MSG_UNDEFINED, };
    bool msg_send = true;

    switch (irq)
    {

    case HAL_USBH_SYS_IRQ_PORT_STS_CHANGE:
        {
            USB_PRINT_INFO3("usbh_port_intr_handler:0x%x-%d-%d", irq, param->port_status_change.status,
                            param->port_status_change.spd);
            msg.type = USBH_ISR_MSG_PORT_STS_CHANGE;
            msg.var[0] = param->port_status_change.status;
            msg.var[1] = param->port_status_change.spd;
        }
        break;

    case HAL_USBH_CHANNEL_IRQ_STALLED:
        {
            msg.type = USBH_ISR_MSG_CHANNEL_STALLED;
            if (param->stalled.channel)
            {
                msg.complex.buf = (uint8_t *)param->stalled.channel;
                msg.complex.len = sizeof(T_USBH_CHANNEL_HANDLE);
            }
            else
            {
                USB_PRINT_ERROR0("usbh_port_intr_handler:invalid stalled");
                msg_send = false;
            }
        }
        break;

    case HAL_USBH_CHANNEL_IRQ_XFER_DONE:
        {
            msg.type = USBH_ISR_MSG_CHANNEL_XFER_DONE;
            if (param->xfer_done.urb && !param->xfer_done.urb->complete_in_isr)
            {
                msg.complex.buf = (uint8_t *)param->xfer_done.urb;
                msg.complex.len = sizeof(T_HAL_USBH_REQUEST_BLOCK);
            }
            else
            {
                USB_PRINT_ERROR0("usbh_port_intr_handler:invalid xfer_done");
                msg_send = false;
            }
        }
        break;
    default:
        break;
    }

    if (msg_send)
    {
        USB_PRINT_INFO1("usbh_port_intr_handler:%d", msg.type);
        usb_task_msg_send(&msg);
        g_usbh_isr_pending++;
    }
    return 0;
}

int usbh_isr_msg_handle(T_USB_TASK_MSG *usb_msg)
{
    T_USBH_ISR_MSG type = (T_USBH_ISR_MSG)usb_msg->type;
    T_USBH_MGR_PORT_STATE state = usbh_mgr_state_get();

    if (state == USBH_MGR_PORT_STATE_PDN || state == USBH_MGR_PORT_STATE_SUSPENDED)
    {
        USB_PRINT_INFO1("usbh_isr_msg_handle, usb already power down or suspend:%d", g_usbh_isr_pending);
        g_usbh_isr_pending--;
        if (state == USBH_MGR_PORT_STATE_SUSPENDED && g_usbh_isr_pending == 0)
        {
            NVIC_EnableIRQ(USB_IRQn);
        }
        return -EPERM;
    }

    switch (type)
    {
    case USBH_ISR_MSG_PORT_STS_CHANGE:
        {
            uint8_t port_status = (uint8_t)usb_msg->var[0];
            uint8_t speed = (uint8_t)usb_msg->var[1];
            if (g_usbh_isr_bh_func && g_usbh_isr_bh_func->port_sts_change)
            {
                g_usbh_isr_bh_func->port_sts_change(port_status, speed);
            }
        }
        break;

    case USBH_ISR_MSG_CHANNEL_XFER_DONE:
        {
            T_HAL_USBH_REQUEST_BLOCK *urb = (T_HAL_USBH_REQUEST_BLOCK *)usb_msg->complex.buf;
            if (urb && urb->complete)
            {
                urb->complete(urb);
            }
        }
        break;

    case USBH_ISR_MSG_CHANNEL_STALLED:
        {
            T_USBH_CHANNEL_HANDLE *channel = (T_USBH_CHANNEL_HANDLE *)usb_msg->complex.buf;
            if (g_usbh_isr_bh_func && g_usbh_isr_bh_func->channel_stalled)
            {
                g_usbh_isr_bh_func->channel_stalled(channel);
            }
        }
        break;

    default:
        break;
    }

    g_usbh_isr_pending--;
    if (g_usbh_isr_pending == 0)
    {
        NVIC_EnableIRQ(USB_IRQn);
    }

    return 0;
}

int32_t usbh_suspendn_intr_handler(T_HAL_USBH_IRQ irq, T_HAL_USBH_ISR_PARAM *param)
{
    USB_PRINT_INFO0("usbh_suspendn_intr_handler");
    usbh_mgr_do_resume(T_USBH_MGR_SUSPEND_EXIT_REASON_REMOTE_WAKEUP);
    return 0;
}

static T_HAL_USBH_ISR_HOOKS usbh_suspendn_isr_hook =
{
    .enter = NULL,
    .handler = usbh_suspendn_intr_handler,
    .exit = NULL
};

static T_HAL_USBH_ISR_HOOKS usbh_isr_hook =
{
    .enter = usbh_isr_enter,
    .handler = usbh_intr_handler,
    .exit = usbh_isr_exit
};

void usbh_isr_bh_func_register(T_USBH_ISR_BH_FUNC *handler)
{
    g_usbh_isr_bh_func = handler;
}

void usbh_isr_bh_func_unregister(T_USBH_ISR_BH_FUNC *handler)
{
    g_usbh_isr_bh_func = NULL;
}

void usbh_isr_suspendn_enable(void)
{
    NVIC_InitTypeDef nvic_init_struct;
    nvic_init_struct.NVIC_IRQChannel         = SUSPEND_N_INT_IRQn;
    nvic_init_struct.NVIC_IRQChannelCmd      = (FunctionalState)ENABLE;
    nvic_init_struct.NVIC_IRQChannelPriority = 6;
    NVIC_Init(&nvic_init_struct);
}

void usbh_isr_suspendn_disable(void)
{
    NVIC_InitTypeDef nvic_init_struct;
    nvic_init_struct.NVIC_IRQChannel         = SUSPEND_N_INT_IRQn;
    nvic_init_struct.NVIC_IRQChannelCmd      = (FunctionalState)DISABLE;
    nvic_init_struct.NVIC_IRQChannelPriority = 6;
    NVIC_Init(&nvic_init_struct);
}

void usbh_isr_nvic_enable(void)
{
    hal_usbh_isr_update(HAL_USBH_IRQ_GROUP_SYS, &usbh_isr_hook);
    hal_usbh_isr_update(HAL_USBH_IRQ_GROUP_CHANNELS, &usbh_isr_hook);

    hal_usbh_isr_update(HAL_USBH_IRQ_GROUP_SUSPENDN, &usbh_suspendn_isr_hook);

    NVIC_InitTypeDef nvic_init_struct;
    nvic_init_struct.NVIC_IRQChannel         = USB_IRQn;
    nvic_init_struct.NVIC_IRQChannelCmd      = (FunctionalState)ENABLE;
    nvic_init_struct.NVIC_IRQChannelPriority = 3;
    NVIC_Init(&nvic_init_struct);
    usbh_isr_suspendn_enable();
}

void usbh_isr_enable(void)
{
    usbh_isr_nvic_enable();
    hal_usbh_global_intr_enable();
}

void usbh_isr_disable(void)
{
    /* Mirror of usbh_isr_enable(): enable() masks the global interrupt last,
     * so disable() must mask it too (was missing). */
    hal_usbh_global_intr_disable();

    usbh_isr_suspendn_disable();
    NVIC_InitTypeDef nvic_init_struct;
    nvic_init_struct.NVIC_IRQChannel         = USB_IRQn;
    nvic_init_struct.NVIC_IRQChannelCmd      = (FunctionalState)DISABLE;
    nvic_init_struct.NVIC_IRQChannelPriority = 3;
    NVIC_Init(&nvic_init_struct);

    /* Any in-flight bottom-half messages will never be dispatched now; clear
     * the pending count so a future usbh_isr_exit() can re-enable the IRQ. */
    g_usbh_isr_pending = 0;
}
