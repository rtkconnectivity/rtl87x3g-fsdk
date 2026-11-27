/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if F_APP_HONEY_GUI
#include "trace.h"
#include <gui_win.h>
#include <gui_text.h>
#include "gui_port.h"
#include "gui_message.h"
#include "gui_server.h"
#include "draw_font.h"
#include "font_mem.h"
#include "gui_img.h"
#include "gui_win.h"

#include "app_timer.h"
#include "app_dashboard_ota_display.h"
#include "app_dashboard_data.h"
#include "ui_ota_resource.h"
#include "gui_view.h"
#include "gui_view_instance.h"
/*============================================================================*
 *                              Macros
 *============================================================================*/
#define CURRENT_VIEW_NAME "dashboard_ota_view"
#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 480
/*============================================================================*
 *                              Variables
 *============================================================================*/
static gui_view_t *ota_view = NULL;
static gui_view_t *current_view = NULL;
gui_win_t *win_ota_screen;
static gui_text_t *ota_percentage_text = NULL;
static gui_text_t *ota_status_text = NULL;
static gui_img_t *ota_failed_img = NULL;
// static gui_img_t *ota_progress_bar = NULL;
static uint8_t dashboard_ota_timer_id = 0;
static uint8_t timer_idx_delay_display = 0;
static char ota_percentage_str[32] = "0%";
static char ota_status_str[64] = "OTA Updating...";
static bool ota_is_active = false;

gui_img_t *ota_failed;

static dashboard_ota_screen_tab_type_t dashboard_ota_tab_default_type =
    DASHBOARD_OTA_PROGRESSBAR_TAB;
extern void dashboard_app_thread_stop(void);
extern void dashboard_app_thread_start(void);

void app_dashboard_ota_screen_set_default_tab_type(dashboard_ota_screen_tab_type_t tab_type)
{
    dashboard_ota_tab_default_type = tab_type;
}

void app_dashboard_ota_screen_progresbar_tab(dashboard_ota_screen_tab_type_t tab_type)
{
    if (tab_type == DASHBOARD_OTA_PROGRESSBAR_TAB)
    {
        if (ota_percentage_text)
        {
            gui_obj_hidden(GUI_BASE(ota_percentage_text), false);
        }
        if (ota_status_text)
        {
            gui_obj_hidden(GUI_BASE(ota_status_text), false);
        }
        if (ota_failed_img)
        {
            gui_obj_hidden(GUI_BASE(ota_failed_img), true);
        }
    }
    else if (tab_type == DASHBOARD_OTA_FAILED_TAB)
    {
        if (ota_percentage_text)
        {
            gui_obj_hidden(GUI_BASE(ota_percentage_text), true);
        }
        if (ota_status_text)
        {
            gui_obj_hidden(GUI_BASE(ota_status_text), true);
        }
        if (ota_failed_img)
        {
            gui_obj_hidden(GUI_BASE(ota_failed_img), false);
        }
    }
    else
    {
        gui_log("app_dashboard_ota_screen_progresbar_tab: error tab type\n");
    }
}
static void update_ota_percentage_display(void)
{
    float percentage = app_dashboard_data_ota_get_percentage();
    snprintf(ota_percentage_str, sizeof(ota_percentage_str), "%.0f%%", percentage * 100);

    if (ota_percentage_text != NULL)
    {
        gui_text_content_set(ota_percentage_text, ota_percentage_str, strlen(ota_percentage_str));
    }

    gui_log("OTA: Update percentage %s\n", ota_percentage_str);
}
static void update_ota_status(const char *status)
{
    if (status != NULL)
    {
        snprintf(ota_status_str, sizeof(ota_status_str), "%s", status);
        if (ota_status_text != NULL)
        {
            gui_text_content_set(ota_status_text, ota_status_str, strlen(ota_status_str));
        }
    }
}
static void show_ota_failed(bool show)
{
    if (show)
    {
        app_dashboard_ota_screen_progresbar_tab(DASHBOARD_OTA_FAILED_TAB);
    }
    else
    {
        app_dashboard_ota_screen_progresbar_tab(DASHBOARD_OTA_PROGRESSBAR_TAB);
    }
}
void app_dashboard_ota_screen_ui_design(gui_view_t *view)
{
    gui_log("dashboard_ota_screen_ui_design\n");
    win_ota_screen = gui_win_create(GUI_BASE(view), "win_ota_screen", 0, 0, 800, 480);

    gui_font_mem_init(HARMONYOS_SIZE28_BITS1_FONT_BIN);
    gui_font_mem_init(HARMONYOS_SIZE32_BITS1_FONT_BIN);
    gui_font_mem_init(HARMONYOS_SIZE56_BITS1_FONT_BIN);

    ota_status_text = gui_text_create(win_ota_screen, "ota_status",
                                      SCREEN_WIDTH / 2 - 200, 150,
                                      400, 50);
    gui_text_set(ota_status_text, ota_status_str, GUI_FONT_SRC_BMP,
                 gui_rgb(255, 255, 255), strlen(ota_status_str), 32);
    gui_text_mode_set(ota_status_text, CENTER);

    // ota_progress_bar = NULL;

    ota_percentage_text = gui_text_create(win_ota_screen, "ota_percentage",
                                          SCREEN_WIDTH / 2 - 150, 320,
                                          300, 80);
    gui_text_set(ota_percentage_text, ota_percentage_str, GUI_FONT_SRC_BMP,
                 gui_rgb(0, 255, 0), strlen(ota_percentage_str), 56);
    gui_text_mode_set(ota_percentage_text, CENTER);

    ota_failed_img = gui_img_create_from_mem(win_ota_screen, "ota_failed",
                                             OTA_FAILED_BIN,
                                             SCREEN_WIDTH / 2 - 100, 190,
                                             200, 200);
    gui_obj_hidden(GUI_BASE(ota_failed_img), true);

    app_dashboard_ota_screen_progresbar_tab(dashboard_ota_tab_default_type);
    update_ota_percentage_display();
}

void app_dashboard_switch_to_ota(void)
{
    gui_log("app_dashboard_switch_to_ota\n");

    if (!ota_is_active)
    {
        gui_view_t *from_view = gui_view_get_current();
        if (from_view != NULL)
        {
            current_view = from_view;
            gui_view_switch_direct(from_view, CURRENT_VIEW_NAME,
                                   SWITCH_OUT_ANIMATION_FADE, SWITCH_IN_ANIMATION_FADE);
            ota_is_active = true;
            gui_log("Switched to OTA view\n");
        }
    }
}

void app_dashboard_switch_to_launcher(void)
{
    gui_log("app_dashboard_switch_to_launcher\n");

    if (ota_is_active && current_view != NULL)
    {
        gui_view_t *ota_view_current = gui_view_get_current();
        if (ota_view_current != NULL)
        {
            gui_view_switch_direct(ota_view_current, "dashboard_view",
                                   SWITCH_OUT_ANIMATION_FADE, SWITCH_IN_ANIMATION_FADE);
            ota_is_active = false;
            current_view = NULL;
            gui_log("Switched back to dashboard view\n");
        }
    }
}

static void gui_update_event_cb(gui_msg_t *msg)
{
    gui_log("gui_update_event_cb: event type %d\n",  msg->sub_event);
    switch (msg->sub_event)
    {
    case GUI_USER_EVENT_GUI_APP_SWITCH_TO_LAUNCHER:
//        gui_port_set_dc_section_hook();
        app_dashboard_switch_to_launcher();
        break;

    case GUI_USER_EVENT_GUI_APP_SWITCH_TO_OTA:
//        gui_port_reset_dc_section_hook();
        app_dashboard_switch_to_ota();
        break;

    default:
        APP_PRINT_ERROR0("gui_update_event_cb: invalid subevent");
        break;
    }
}

void app_dashboard_update_msg_to_gui(gui_user_event_t event, void *data)
{
    gui_log("app_dashboard_update_msg_to_gui: event type %d\n",  event);
    gui_msg_t p_msg;
    p_msg.event = GUI_EVENT_USER_DEFINE;
    p_msg.sub_event = event;
    p_msg.payload = data;
    p_msg.cb = (gui_msg_cb)gui_update_event_cb;
    gui_send_msg_to_server(&p_msg);
}

void app_dashboard_ota_screen_set_percentage(float percentage)
{
    gui_log("app_dashboard_ota_screen_set_percentage: percentage %f", percentage);
    update_ota_percentage_display();
}

void app_dashboard_ota_handle_start_event(uint32_t total_num, uint32_t current_num)
{
    gui_log("OTA: Start event, total=%d, current=%d\n", total_num, current_num);

    app_stop_timer(&timer_idx_delay_display);

    app_dashboard_update_msg_to_gui(GUI_USER_EVENT_GUI_APP_SWITCH_TO_OTA, NULL);

    update_ota_status("OTA Updating...");
    show_ota_failed(false);
    update_ota_percentage_display();
}

/**
 * @brief Handle OTA data continue event
 */
void app_dashboard_ota_handle_data_continue_event(uint32_t total_num, uint32_t current_num)
{
    gui_log("OTA: Continue event, %d/%d\n", current_num, total_num);
    update_ota_percentage_display();
}

/**
 * @brief Handle OTA finish event
 */
void app_dashboard_ota_handle_finish_event(void)
{
    gui_log("OTA: Finish event\n");

    update_ota_status("OTA Complete!");
    update_ota_percentage_display();

    // Auto return to main view after 3 seconds
    app_start_timer(&timer_idx_delay_display, "ota_return",
                    dashboard_ota_timer_id, 0, 0, false, 3000);
}
void app_dashboard_ota_handle_failed_event(void)
{
    gui_log("OTA: Failed event\n");

    update_ota_status("OTA Failed!");
    show_ota_failed(true);
}

static void ota_timer_callback(uint8_t timer_evt, uint16_t param)
{
    gui_log("OTA Timer: event=%d\n", timer_evt);

    if (timer_evt == 0) // Return to dashboard view
    {
        app_stop_timer(&timer_idx_delay_display);
        app_dashboard_update_msg_to_gui(GUI_USER_EVENT_GUI_APP_SWITCH_TO_LAUNCHER, NULL);
    }
}

void app_dashboard_ota_init(void)
{
    app_timer_reg_cb(ota_timer_callback, &dashboard_ota_timer_id);
}

GUI_VIEW_INSTANCE(CURRENT_VIEW_NAME, false, app_dashboard_ota_screen_ui_design, NULL);
#endif
