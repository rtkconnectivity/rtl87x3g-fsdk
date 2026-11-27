/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef __USB_HID_REPORT_H__
#define __USB_HID_REPORT_H__

#include <stdint.h>
#include "app_msg.h"
#include "usb_host_detect.h"

typedef bool (*USB_HID_REPORT_CB)(uint8_t *data, uint8_t size);

/* handle os msg of hid report */
void usb_hid_report_handle(void);

/* Buffer HID data and ensure a fixed interval between each HID report transmission */
bool usb_hid_report_buffered_send(uint8_t *data, uint8_t size);

/* Register the callback for sending HID reports to the USB host and set the buffer size */
void usb_hid_report_register_cb(USB_HID_REPORT_CB cb, uint16_t buf_size, uint16_t msg_type,
                                uint16_t msg_sub_type);

void usb_hid_report_disable_timer_send(bool disable);

void usb_hid_set_report_interval(uint32_t interval);

#endif
