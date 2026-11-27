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
#include "gui_server.h"
#include "rtl876x_pinmux.h"

int main(void)
{
    //wdg_disable();
    DBG_DIRECT("main task function line = %d!", __LINE__);

#if defined(__GNUC__) && !defined(__ARMCC_VERSION)
    /* Under GCC there is no $Sub$$main, so the pre-init done by the ARM Compiler
     * entry (log pin remap, PSRAM/flash bring-up) is performed here.
     * __ARMCC_VERSION must be excluded: armclang (AC6) also defines __GNUC__. */
    app_gcc_preinit();
#endif

    extern void rtk_lcd_hal_init(void);
    rtk_lcd_hal_init();
    gui_server_init();
    gui_set_keep_active_time(0xffffffff);
//    {
//        typedef void PROC();
//        extern const unsigned long SHT$$INIT_ARRAY$$Base[];
//        extern const unsigned long SHT$$INIT_ARRAY$$Limit[];

//        const unsigned long *base = SHT$$INIT_ARRAY$$Base;
//        const unsigned long *lim  = SHT$$INIT_ARRAY$$Limit;

//        for (; base != lim; base++)
//        {
//          PROC *proc = (PROC *)((const char *)base + *base);
//          (*proc)();
//        }
//    }

#if defined(__GNUC__) && !defined(__ARMCC_VERSION)
    /* armclang starts the scheduler from $Sub$$main already. */
    os_sched_start();
#endif

}
