/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include "gui_api.h"
#include "stdarg.h"
#include "edge-impulse-sdk/porting/ei_classifier_porting.h"


EI_IMPULSE_ERROR ei_run_impulse_check_canceled()
{
    return EI_IMPULSE_OK;
}

void ei_printf(const char *format, ...)
{
    return;
//    va_list args;
//    va_start(args, format);
//    char buf[256];
//    vsnprintf(buf, sizeof(buf), format, args);

//    gui_log("[EI LOG MODULE]%s", buf);

//    va_end(args);
}

void ei_printf_float(float f)
{
    //gui_log("[EI LOG MODULE]%f", f);
}

void *ei_malloc(uint32_t n)
{
    return gui_malloc(n);
}

void *ei_calloc(size_t nitems, size_t size)
{
    void *ptr = gui_malloc(nitems * size);
    memset(ptr, 0x00, nitems * size);
    return ptr;
}

void ei_free(void *rmem)
{
    gui_free(rmem);
}

extern "C"
{
    extern uint32_t sys_timestamp_get_us(void);
}
uint64_t ei_read_timer_us()
{
    uint32_t time_start = sys_timestamp_get_us();
    return time_start;
}






