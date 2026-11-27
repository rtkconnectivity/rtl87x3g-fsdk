/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef __CONSOLE_USB_H__
#define __CONSOLE_USB_H__
#include "console.h"

/**
 * \brief usb console init
 * \param cb console callback
 * \return true if success else false
 */
bool console_usb_init(P_CONSOLE_CALLBACK cb);

/**
 * \brief usb console write
 * \param buf data buffer
 * \param len data length
 * \return true if success else false
 */
bool console_usb_write(uint8_t *buf, uint32_t len);

/**
 * \brief get usb console callback
 * \return console callback function pointer
 */
P_CONSOLE_CALLBACK console_usb_cb_get(void);
#endif
