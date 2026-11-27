/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef __APP_DASHBOARD_OTA_DISPLAY_H__
#define __APP_DASHBOARD_OTA_DISPLAY_H__



#ifdef __cplusplus
extern "C" {
#endif
#include "gui_win.h"

typedef enum
{
    GUI_USER_EVENT_GUI_APP_SWITCH_TO_LAUNCHER,
    GUI_USER_EVENT_GUI_APP_SWITCH_TO_OTA,
} gui_user_event_t;

typedef enum
{
    DASHBOARD_OTA_PROGRESSBAR_TAB,
    DASHBOARD_OTA_FAILED_TAB,
} dashboard_ota_screen_tab_type_t;

typedef enum t_app_dashboard_ota_timer
{
    APP_DASHBOARD_TIMER_DELAY_SWITCH_TO_MAIN_SCREEN,
} T_APP_DASHBOARD_OTA_TIMER;

void app_dashboard_update_msg_to_gui(gui_user_event_t event, void *data);
void app_dashboard_create_ota_display(gui_win_t *target_ota_display);
void app_dashboard_ota_handle_start_event(uint32_t total_num, uint32_t current_num);
void app_dashboard_ota_handle_data_continue_event(uint32_t total_num, uint32_t current_num);
void app_dashboard_ota_handle_finish_event(void);
void app_dashboard_ota_handle_failed_event(void);
void app_dashboard_ota_screen_set_percentage(float percentage);
void app_dashboard_ota_screen_set_default_tab_type(dashboard_ota_screen_tab_type_t tab_type);
void app_dashboard_ota_init(void);

#ifdef __cplusplus
}
#endif

#endif
