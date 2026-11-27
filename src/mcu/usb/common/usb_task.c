/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */
#include <string.h>
#include <stdlib.h>
#include "os_msg.h"
#include "os_task.h"
#include "errno.h"
#include "trace.h"
#include "usb_task.h"
#include "usb_isr.h"
#include "usb_dm_int.h"
#include "usb_utils.h"

static void *usb_task_handle = NULL;
static void *usb_task_msg_queue = NULL;
static T_USB_UTILS_LIST usb_task_msg_handler_list;

typedef struct _usb_msg_handler_item
{
    struct _usb_msg_handler_item *p_next;
    uint8_t group;
    T_USB_TASK_MSG_HANDLER handler;
} T_USB_MSG_HANDLER_ITEM;


#define USB_MSG_SEND(queue, msg, wait)  os_msg_send(queue, msg, wait)
#define USB_MSG_RECV(queue, msg, wait)  os_msg_recv(queue, msg, wait)
#define USB_TASK_CREATE(ret) do{    \
        os_msg_queue_create(&usb_task_msg_queue, "usb task queue", 0x20, sizeof(T_USB_TASK_MSG));\
        ret = (int)os_task_create(&usb_task_handle, "usb_task", usb_task, NULL, 1024 * 2, 1);   \
    }while(0)
#define USB_TASK_RELEASE(ret) do{    \
        ret = (int)os_task_delete(usb_task_handle);   \
        usb_task_handle = NULL;   \
    }while(0)
#define USB_TASK_PRIORITY_GET(priority)  os_task_priority_get(usb_task_handle, &priority)
#define USB_TASK_PRIORITY_SET(priority)  os_task_priority_set(usb_task_handle, priority)

typedef enum
{
    USB_MISC_MSG_PENDING,
} T_USB_MISC_MSG_TYPE;

int usb_task_msg_send(T_USB_TASK_MSG *msg)
{
    return USB_MSG_SEND(usb_task_msg_queue, msg, 0);
}

static void usb_task_pending_call_run(T_USB_TASK_MSG *msg)
{
    T_USB_TASK_PENDING_CALL func = (T_USB_TASK_PENDING_CALL)msg->var[0];
    void *param = (void *)msg->var[1];

    if (func)
    {
        func(param);
    }
}

static int usb_task_misc_msg_handle(T_USB_TASK_MSG *msg)
{
    uint8_t type = msg->type;

    if (type == USB_MISC_MSG_PENDING)
    {
        usb_task_pending_call_run(msg);
    }

    return 0;
}

static void usb_task_msg_handle(T_USB_TASK_MSG *msg)
{
    uint8_t group = msg->group;
    T_USB_MSG_HANDLER_ITEM *item = NULL;
    bool handled = false;

    USB_UTILS_LIST_FOREACH(&usb_task_msg_handler_list, T_USB_MSG_HANDLER_ITEM *, item)
    {
        if (item->group == group)
        {
            item->handler(msg);
            handled = true;
            break;
        }
    }
    USB_PRINT_INFO1("usb_task_msg_handle, group:0x%x", group);
    if (handled == false)
    {
        USB_PRINT_ERROR1("usb_task_msg_handle, invalid group:0x%x", group);
    }

}

void usb_task(void *param)
{
    T_USB_TASK_MSG usb_msg;

    while (1)
    {
        if (USB_MSG_RECV(usb_task_msg_queue, &usb_msg, 0xFFFFFFFFUL) == true)
        {
            usb_task_msg_handle(&usb_msg);
        }
    }
}

int usb_task_priority_set(uint16_t priority)
{
    USB_TASK_PRIORITY_SET(priority);

    return 0;
}

uint16_t usb_task_priority_get(void)
{
    uint16_t priority = 0xffff;

    USB_TASK_PRIORITY_GET(priority);

    return priority;
}

int usb_task_create(void)
{
    int ret = ESUCCESS;

    if (usb_task_handle == NULL)
    {
        USB_UTILS_LIST_INIT(&usb_task_msg_handler_list);
        usb_task_msg_handler_register(USB_TASK_MSG_GROUP_MISC, usb_task_misc_msg_handle);
        USB_TASK_CREATE(ret);
    }
    else
    {
        USB_PRINT_ERROR0("usb_task_create, already exist");
        ret = -EINVAL;
    }

    return ret;

}

int usb_task_release(void)
{
    int ret = ESUCCESS;
    T_USB_MSG_HANDLER_ITEM *item = NULL;

    USB_TASK_RELEASE(ret);

    if (usb_task_msg_queue)
    {
        os_msg_queue_delete(usb_task_msg_queue);
        usb_task_msg_queue = NULL;
    }

    /* Drain and free the handler list (mirror of the registrations done in
     * usb_task_create() and by each module). */
    USB_UTILS_LIST_FOREACH(&usb_task_msg_handler_list, T_USB_MSG_HANDLER_ITEM *, item)
    {
        USB_UTILS_LIST_REMOVE(&usb_task_msg_handler_list, item);
        free(item);
    }

    return ret;
}

int usb_task_pending_call(T_USB_TASK_PENDING_CALL func, void *param)
{
    int ret = ESUCCESS;

    T_USB_TASK_MSG msg =
    {
        .group = USB_TASK_MSG_GROUP_MISC,
        .type = USB_MISC_MSG_PENDING,
        .var[0] = (uint32_t)func,
        .var[1] = (uint32_t)param,
    };
    ret = usb_task_msg_send(&msg);

    return ret;
}


int usb_task_msg_handler_register(uint8_t group, T_USB_TASK_MSG_HANDLER handler)
{
    T_USB_MSG_HANDLER_ITEM *item = NULL;
    int ret = 0;

    USB_UTILS_LIST_FOREACH(&usb_task_msg_handler_list, T_USB_MSG_HANDLER_ITEM *, item)
    {
        if (item->group == group)
        {
            USB_PRINT_ERROR0("usb_task_msg_handler_register, already exist");
            return -EINVAL;
        }
    }

    item = malloc(sizeof(T_USB_MSG_HANDLER_ITEM));
    if (item)
    {
        item->group = group;
        item->handler = handler;
        USB_UTILS_LIST_INSERT_TAIL(&usb_task_msg_handler_list, item);
    }
    else
    {
        USB_PRINT_ERROR0("usb_task_msg_handler_register, no mem");
        ret = -ENOMEM;
    }

    return ret;
}

int usb_task_msg_handler_unregister(uint8_t group)
{
    T_USB_MSG_HANDLER_ITEM *item = NULL;

    USB_UTILS_LIST_FOREACH(&usb_task_msg_handler_list, T_USB_MSG_HANDLER_ITEM *, item)
    {
        if (item->group == group)
        {
            USB_UTILS_LIST_REMOVE(&usb_task_msg_handler_list, item);
            free(item);
            return ESUCCESS;
        }
    }

    return -EINVAL;
}

