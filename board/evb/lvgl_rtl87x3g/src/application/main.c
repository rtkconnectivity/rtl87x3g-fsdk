/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#include <stdio.h>
#include <trace.h>
#include "os_sched.h"
#include "app_lower_init.h"
#include "platform_utils.h"
#include "wdg.h"
#include "system_status_api.h"
#include "os_heap.h"
#include "stdint.h"
#include "string.h"
#include "mem_config.h"

/* shm_data_copy() / ram_config() live in app_lower_init.c. */

int main(void)
{
    wdg_disable();
    DBG_DIRECT("main task function line = %d! freeRTOS", __LINE__);

    /* armclang routes main -> $Sub$$main, which already did the bring-up;
     * GCC has no such hook, so it runs system_lower_init() itself.
     * __GNUC__ alone is not enough: armclang defines it too. */
#if defined(__GNUC__) && !defined(__ARMCC_VERSION)
    system_lower_init();
#else
    DBG_DIRECT("in main via $Super$$main (bring-up already done)");
#endif

    extern void rt_lvgl_demo_init(void);
    rt_lvgl_demo_init();

#if defined(__GNUC__) && !defined(__ARMCC_VERSION)
    os_sched_start();
    while (1)
    {
        __asm volatile("nop");
    }
#endif
}
