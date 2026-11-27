/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

/* LVGL benchmark entry for lvgl_rtl87x3g; layout follows Zephyr samples/lvgl. */

#include "lvgl.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "trace.h"
#include "os_sched.h"
#include "os_task.h"
#include "address_map.h"

#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "lv_port_fs.h"

#include "benchmark/lv_demo_benchmark.h"

/* 0x22000000 is SPIC1 PSRAM (SPIC1_MEM_BASE, a 4MB window that app_lower_init.c
 * maps non-cacheable, like the Zephyr samples/lvgl reference). lv_port_disp.c
 * puts its two full-frame buffers
 * there:
 *     LV_PORT_BUF_PSRAM1 = 0x22000000
 *     LV_PORT_BUF_PSRAM2 = 0x22000000 + 410 * 502 * 16 / 8  (0x22064438)
 * i.e. they span 0x22000000 .. 0x220C8FF0. The LVGL heap therefore starts at
 * SPIC1 + 1MB, past both buffers, and uses the rest of the 4MB window.
 * (The Zephyr sample uses SPIC1 + 512K, which is fine there because its
 * lv_port_disp keeps the frame buffers elsewhere - do not copy that value.) */
#define LVGL_PSRAM_ADDR          (SPIC1_MEM_BASE + 1024 * 1024)
#define LVGL_PSRAM_SIZE          (3 * 1024 * 1024)

#define LVGL_TASK_PRIORITY       1
#define LVGL_TASK_STACK_SIZE     (512 * 24)

static void port_log(lv_log_level_t level, const char *format, ...)
{
    va_list args;
    va_start(args, format);

    char buf[512];
    vsnprintf(buf, sizeof(buf), format, args);

    DBG_DIRECT("[LVGL]%s", buf);

    va_end(args);
}

static void lvgl_demo_run(void *param)
{
    if (lv_is_initialized())
    {
        return;
    }

    lv_init();

    /* LV_MEM_SIZE alone (96K, statically allocated) is far too small for the
     * benchmark scenes, so give the built-in TLSF pool the spare PSRAM. */
    if (lv_mem_add_pool((void *)LVGL_PSRAM_ADDR, LVGL_PSRAM_SIZE) == NULL)
    {
        DBG_DIRECT("[LVGL] failed to add PSRAM pool at 0x%08x", (unsigned)LVGL_PSRAM_ADDR);
    }

    lv_log_register_print_cb((lv_log_print_g_cb_t)port_log);

    /* Hardware counter driven tick, as in the Zephyr sample, instead of a
     * software timer thread. */
    lv_tick_set_cb(sys_timestamp_get);

    lv_port_disp_init();
    lv_port_indev_init();
    lv_port_fs_init();

#if LV_USE_DEMO_BENCHMARK
    lv_demo_benchmark();
#else
#error "lvgl_rtl87x3g runs the LVGL benchmark demo; set LV_USE_DEMO_BENCHMARK 1 in lv_conf.h"
#endif

    while (1)
    {
        lv_timer_handler();
    }
}

void rt_lvgl_demo_init(void)
{
    static void *lvgl_task_handle = NULL;
    os_task_create(&lvgl_task_handle, "lvgl", lvgl_demo_run, 0,
                   LVGL_TASK_STACK_SIZE, LVGL_TASK_PRIORITY);
}
