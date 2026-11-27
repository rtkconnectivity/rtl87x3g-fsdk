/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if F_GUI_OTA_UI_DEMO
#include "ota_resource.h"
#include "gui_win.h"
#include "gui_img.h"
#include "gui_obj.h"
#include "gui_fb.h"
#include "gui_view_instance.h"


#define CURRENT_VIEW_NAME "ota_view"


void app_ota_ui_design(gui_view_t *view)
{
#ifdef ENABLE_RTK_GUI_SCRIPT_AS_A_APP
#else

    gui_win_t *win = gui_win_create(view, "win", 0, 0, LCD_WIDTH, LCD_HIGHT);
    gui_img_t *bg1 = gui_img_create_from_mem(tb1, "bg1", OTA_FAILED_BIN, 0, 0, 0, 0);
    gui_img_set_mode(bg1, IMG_BYPASS_MODE);
#endif
}
GUI_VIEW_INSTANCE(CURRENT_VIEW_NAME, false, app_ota_ui_design,
                  NULL);
#endif
