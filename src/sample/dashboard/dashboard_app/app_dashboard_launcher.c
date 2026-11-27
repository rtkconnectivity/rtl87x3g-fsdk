/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if F_APP_HONEY_GUI
#include <gui_win.h>
#include <gui_text.h>
#include "draw_font.h"
#include "gui_img.h"
#include "time.h"
#include "app_dashboard_launcher.h"
#include "app_dashboard_main_display.h"
#include "gui_win.h"
#include "gui_components_init.h"
#include "app_dashboard_connected_display.h"
#include "app_dashboard_data.h"
#include "font_mem.h"
#include "gui_view.h"
#include "gui_view_instance.h"
#ifndef _WIN32
#include <trace.h>
#include "gap.h"
#include "profile_server.h"
#include "gap_msg.h"
#include <simple_ble_service.h>
#include "bas.h"
#include "gap_bond_le.h"
#include "app_msg.h"
#include "gap_conn_le.h"
#include "os_mem.h"
#endif // !_WIN32
/*============================================================================*
 *                            Macros
 *============================================================================*/
#define CURRENT_VIEW_NAME "dashboard_view"
/*============================================================================*
 *                           Function Declaration
 *============================================================================*/
static void app_dashboard_launcher_ui_design(gui_view_t *view);
static void app_dashboard_launcher_clean(gui_view_t *view);
/*============================================================================*
 *                              Variables
 *============================================================================*/
/** @addtogroup  PERIPH_SEVER_CALLBACK Profile Server Callback Event Handler
    * @brief Handle profile server callback event
    * @{
    */
#ifndef _WIN32
T_SERVER_ID simp_srv_id; /**< Simple ble service id*/
T_SERVER_ID bas_srv_id;  /**< Battery service id */
/** @} */ /* End of group PERIPH_SEVER_CALLBACK */
/** @defgroup  PERIPH_GAP_MSG GAP Message Handler
    * @brief Handle GAP Message
    * @{
    */
T_GAP_DEV_STATE gap_dev_state = {0, 0, 0, 0};                 /**< GAP device state */
T_GAP_CONN_STATE gap_conn_state = GAP_CONN_STATE_DISCONNECTED; /**< GAP connection state */
#endif

GUI_VIEW_INSTANCE(CURRENT_VIEW_NAME, false, app_dashboard_launcher_ui_design,
                  app_dashboard_launcher_clean);

extern gui_win_t *win_connected_display;
extern gui_win_t *win_main_display;


static void app_dashboard_launcher_clean(gui_view_t *view)
{
    GUI_UNUSED(view);
}
static void app_dashboard_launcher_update(void *p)
{
    GUI_UNUSED(p);
    app_dashboard_auto_refresh_data_demo();
}

static void app_dashboard_launcher_ui_design(gui_view_t *view)
{
    gui_obj_t *parent = GUI_BASE(view);
    win_connected_display = gui_win_create(parent, "win_connected_display", 0, 0, 800, 480);
    win_main_display = gui_win_create(parent, "win_main_display", 0, 0, 800, 480);


    gui_font_mem_init(HARMONYOS_SIZE28_BITS1_FONT_BIN);
    gui_font_mem_init(HARMONYOS_SIZE32_BITS1_FONT_BIN);
    gui_font_mem_init(HARMONYOS_SIZE56_BITS1_FONT_BIN);

    app_dashboard_create_main_display(win_main_display);
    app_dashboard_create_connected_display(win_connected_display);
    gui_obj_hidden(GUI_BASE(win_main_display), false);
    gui_obj_hidden(GUI_BASE(win_connected_display), true);


    app_dashboard_initialize_data();
    gui_obj_create_timer(parent, 25, -1, app_dashboard_launcher_update);
}

static int app_init(void)
{
    gui_set_keep_active_time(0xffffffff);

    gui_win_t *win_view = gui_win_create(gui_obj_get_root(), 0, 0, 0, 0, 0);

    // Use string literal instead of pointer to avoid NULL dereference
    gui_view_create(win_view, "dashboard_view", 0, 0, 0, 0);
    return 0;
}
GUI_INIT_APP_EXPORT(app_init);
#endif
