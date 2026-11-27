/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if F_APP_CONSOLE_USB_SUPPORT
#include <stddef.h>
#include "console.h"
#include "app_usb_cdc.h"
#include "trace.h"

#if F_APP_CONSOLE_USB_SUPPORT
static P_CONSOLE_CALLBACK p_console_cb = NULL;
#endif

bool console_usb_init(P_CONSOLE_CALLBACK cb)
{
    bool ret = false;
    p_console_cb = cb;
    if (cb)
    {
        ret = cb(CONSOLE_EVT_OPENED, NULL, 0);
    }
    return ret;
}
bool console_usb_write(uint8_t *buf, uint32_t len)
{
    app_usb_cdc_bulk_in_pipe_send(buf, len);
    return true;
}

P_CONSOLE_CALLBACK console_usb_cb_get(void)
{
    return p_console_cb;
}
#endif

