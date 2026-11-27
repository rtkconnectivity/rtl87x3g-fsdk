/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */
#ifndef __USB_ISR_H__
#define __USB_ISR_H__
#include <stdint.h>
#include "hal_usbh.h"
#include "usb_task.h"

/**
 * \addtogroup USBH_ISR
 * \brief This module mainly provides components for implementing USB host interrupt service routine.
 * @{
 */

/** \defgroup USBH_ISR_Exported_Functions USB Host ISR Exported Types
 * @{
 */

/**
 * \brief usb host interrupt service routine bottom half function
 * \param port_sts_change port status change callback
 * \param channel_stalled channel stall callback
 */
typedef struct _usbh_isr_bh_func
{
    int (*port_sts_change)(uint8_t status, uint8_t spd);

    int (*channel_stalled)(T_USBH_CHANNEL_HANDLE *channel);

} T_USBH_ISR_BH_FUNC;

/**
 * \brief register usb host isr bottom half function
 * \param driver usb host isr bottom half function
 */
void usbh_isr_bh_func_register(T_USBH_ISR_BH_FUNC *driver);

/**
 * \brief unregister usb host isr bottom half function
 * \param driver usb host isr bottom half function
 */
void usbh_isr_bh_func_unregister(T_USBH_ISR_BH_FUNC *driver);
/**
 * \brief register usb host isr hooks (vector table) and enable NVIC (CPU-side)
 */
void usbh_isr_nvic_enable(void);

/**
 * \brief enable usb host isr (nvic/hooks + controller global interrupt)
 */
void usbh_isr_enable(void);

/**
 * \brief disable usb host isr
 */
void usbh_isr_disable(void);

/**
 * \brief usb host isr message handle
 * \param usb_msg usb task message
 */
int usbh_isr_msg_handle(T_USB_TASK_MSG *usb_msg);

/** @} */ /* End of group USBH_ISR_Exported_Functions */
/** @}*/
#endif
