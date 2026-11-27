/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */
#ifndef __USB_TASK_H__
#define __USB_TASK_H__
#include <stdint.h>

/** @defgroup USB_Task USB Task
  * @{
  */

/**
 * @brief msg group that send from isr defined in \ref T_HAL_USB_COMMON_ISR
 *
 */
#define USB_TASK_MSG_GROUP_HAL      0
#define USB_TASK_MSG_GROUP_DM       1
#define USB_TASK_MSG_GROUP_MISC     10

#define USB_TASK_MSG_GROUP_HOST_HAL 40
#define USB_TASK_MSG_GROUP_HOST_MGR 41

typedef void (*T_USB_TASK_PENDING_CALL)(void *param);
/**
 * @brief USB task message
 *
 */
typedef struct _usb_task_msg
{
    uint8_t group;
    uint8_t type;

    union
    {
        struct
        {
            uint8_t *buf;
            uint16_t len;
        } complex;
        uint32_t var[2];
    };

} T_USB_TASK_MSG;

typedef  int (*T_USB_TASK_MSG_HANDLER)(T_USB_TASK_MSG *msg);

/**
 * @brief send message to USB task
 *
 * @param msg: msg to send
 * @return int result, refer to "errno.h"
 */
int usb_task_msg_send(T_USB_TASK_MSG *msg);

/**
 * @brief create USB task
 *
 * @return int
 */
int usb_task_create(void);

/**
 * @brief release USB task
 *
 * @return int
 */
int usb_task_release(void);

/**
 * @brief set USB task priority
 *
 * @param priority new task priority
 * @return int result, refer to "errno.h"
 */
int usb_task_priority_set(uint16_t priority);

/**
 * @brief get USB task priority
 *
 * @return uint16_t current task priority
 */
uint16_t usb_task_priority_get(void);

int usb_task_pending_call(T_USB_TASK_PENDING_CALL func, void *param);

int usb_task_msg_handler_register(uint8_t group, T_USB_TASK_MSG_HANDLER handler);

int usb_task_msg_handler_unregister(uint8_t group);
/** @}*/
/** End of USB_Task
*/
#endif // !__USB_TASK_H__
