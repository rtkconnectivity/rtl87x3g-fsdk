/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if F_APP_HONEY_GUI
#include "draw_font.h"
#include "ui_resource.h"
#include "gui_win.h"
#include "gui_img.h"
#include "gui_text.h"
#include "gui_obj.h"
#include "gui_fb.h"
#include "font_mem.h"
#include "gui_view.h"
#include "gui_view_instance.h"

/*============================================================================*
 *                           Function Declaration
 *============================================================================*/
static void dashboard_qspi_speed_design(gui_view_t *view);
static void clear_dashboard_qspi_speed_view(gui_view_t *view);

/*============================================================================*
*                              Macros
*============================================================================*/
#define CURRENT_VIEW_NAME "dashboard_qspi_speed_view"
/*============================================================================*
 *                              Variables
 *============================================================================*/
// static gui_view_t *current_view = NULL;
GUI_VIEW_INSTANCE(CURRENT_VIEW_NAME, false, dashboard_qspi_speed_design,
                  clear_dashboard_qspi_speed_view);
gui_text_t *text = NULL;
uint8_t num = 100;
char str[4] = {0};

void app_panel_text_animate_cback(void *P)
{
    GUI_UNUSED(P);
    num++;
    sprintf(str, "%d", num);
    gui_text_content_set(text, str, strlen(str));
}
static void clear_dashboard_qspi_speed_view(gui_view_t *view)
{
    (void)view;
}
static void dashboard_qspi_speed_design(gui_view_t *view)
{
    gui_font_mem_init(HARMONYOS_SIZE28_BITS1_FONT_BIN);
    gui_log("dashboard_qspi_speed_design");
    // current_view = view;

    gui_win_t *win = gui_win_create(view, "win", 0, 0, 410, 502);
    gui_img_t *bg1 = gui_img_create_from_mem(win, "bg1", BG_410_502_BIN, 0, 0, 0, 0);
    gui_img_set_mode(bg1, IMG_BYPASS_MODE);

    text = gui_text_create(view, "text", 210, 251, 80, 50);
    sprintf(str, "%d", num);
    gui_text_set(text, str, GUI_FONT_SRC_BMP, gui_rgb(0xff, 0xff, 0xff), strlen(str), 28);
    gui_text_type_set(text, HARMONYOS_SIZE28_BITS1_FONT_BIN, FONT_SRC_MEMADDR);
    gui_text_mode_set(text, CENTER);

    gui_obj_create_timer(GUI_BASE(text), 30000, 0, app_panel_text_animate_cback);
}

static int app_init(void)
{
    gui_win_t *win_view = gui_win_create(gui_obj_get_root(), 0, 0, 0, 0, 0);
    gui_view_create(win_view, CURRENT_VIEW_NAME, 0, 0, 0, 0);
    return 0;
}
//GUI_INIT_APP_EXPORT(app_init);

#endif
