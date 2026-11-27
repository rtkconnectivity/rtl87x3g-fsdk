/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if F_APP_LVGL_FEATURE_SUPPORT
#include "lvgl.h"
#include "stdio.h"
#include <string.h>
//#include "app_msg.h"
#include "trace.h"
#include "os_sync.h"
#include "os_task.h"
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "lv_port_fs.h"

#if LV_USE_DEMO_WIDGETS
#include "lv_demo_widgets.h"
#endif
#include "os_timer.h"
#include "trace.h"

#define APP_TASK_PRIORITY               1   /* Task priorities. */
#define APP_TASK_STACK_SIZE             (512 * 16)

extern void disp_enable_update(void);
extern void disp_disable_update(void);

#if (LVGL_VERSION_MAJOR == 9)
static void port_log(lv_log_level_t level, const char *format, ...)
#else
static void port_log(const char *format, ...)
#endif
{
    va_list args;
    va_start(args, format);
    char buf[512];
    vsnprintf(buf, sizeof(buf), format, args);
    DBG_DIRECT("[GUI MODULE]%s", buf);
    va_end(args);
}

static void lv_tick_cb(void *pxTimer)
{
    lv_tick_inc(10);
}

//static void load_font_bin_file(void)
//{
//    lv_font_t *my_font;
//#if (LVGL_VERSION_MAJOR == 9)
//    my_font = lv_binfont_create("F:/font/simkai_size32_bits1_font.bin");
//#else
//    my_font = lv_font_load("F:/font/simkai_size32_bits1_font.bin");
//#endif
//    lv_obj_t *label = lv_label_create(lv_scr_act());
//    lv_obj_set_style_text_font(label, my_font, LV_PART_MAIN | LV_STATE_DEFAULT);
//    lv_label_set_text(label, "AAAAAAAAAAAAAA");
//    lv_obj_align(label, LV_ALIGN_TOP_LEFT, 0, 0);
//}

static void load_font_c_file(void)
{
    lv_obj_t *label = lv_label_create(lv_scr_act());
    extern const lv_font_t simkai_size32_bits1_font;
    lv_obj_set_style_text_font(label, &simkai_size32_bits1_font, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_label_set_text(label, "AAAAAAAAAAAAAA");
    lv_obj_align(label, LV_ALIGN_TOP_LEFT, 0, 0);
}

static void lvgl_demo_run(void *p)
{
    static void *lv_tick_timer = NULL;
    os_timer_create(&lv_tick_timer, "lvgl tick", 1, 10, true,
                    lv_tick_cb);
    os_timer_start(&lv_tick_timer);

    lv_init();
    lv_log_register_print_cb((lv_log_print_g_cb_t)port_log);
    lv_port_disp_init();
    lv_port_indev_init();

    lv_port_fs_init();


    LV_LOG("Running LVGL widget... \n");
    LV_LOG("Please stand by... \n");
    LV_LOG("NOTE: You will NOT see anything until the end. \n");

    lv_demo_widgets();

    while (1)
    {
        lv_timer_handler();                 //! run lv task at the max speed
    }
}

int rt_lvgl_demo_init(void)
{
    static void *lvgl_task_handle;
    os_task_create(&lvgl_task_handle, "lvgl", lvgl_demo_run, 0, APP_TASK_STACK_SIZE,
                   APP_TASK_PRIORITY);
    return 0;
}
#endif
