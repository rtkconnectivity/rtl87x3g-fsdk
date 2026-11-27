/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#include "guidef.h"
#include "gui_port.h"
#include "os_sched.h"
#include "os_sync.h"
#include "wdg.h"
#include "kb_algo.h"
#include "wheel_algo.h"
#include "tp_algo.h"
#include "gui_api.h"
#include "trace.h"

#include "lcd_sh8601z_410_502_qspi.h"
#include "touch_CHSC6417.h"
#include "key_button_8773g.h"



static gui_touch_port_data_t raw_data = {0};

static gui_wheel_port_data_t wheel_port_data = {0};

// Keyboard state variables
static bool home_state = false;
static bool back_state = false;
static bool menu_state = false;
static bool power_state = false;
static uint32_t home_timestamp_ms_press = 0;
static uint32_t home_timestamp_ms_release = 0;
static uint32_t back_timestamp_ms_press = 0;
static uint32_t back_timestamp_ms_release = 0;
static uint32_t menu_timestamp_ms_press = 0;
static uint32_t menu_timestamp_ms_release = 0;
static uint32_t power_timestamp_ms_press = 0;
static uint32_t power_timestamp_ms_release = 0;

/***touch device***/
gui_touch_port_data_t *port_touchpad_get_data()
{
    TOUCH_DATA touch_raw_data;
    bool pressing = 0;
    /*get touch data*/
    uint32_t s = os_lock();
    touch_raw_data = get_raw_touch_data();
    os_unlock(s);

    raw_data.x_coordinate_start = touch_raw_data.x_start;
    raw_data.y_coordinate_start = touch_raw_data.y_start;
    raw_data.timestamp_ms_start = touch_raw_data.timestamp_ms_start;

    raw_data.x_coordinate = touch_raw_data.x;
    raw_data.y_coordinate = touch_raw_data.y;
    raw_data.timestamp_ms = touch_raw_data.timestamp_ms_pressing;

    raw_data.width = 0;
    pressing = touch_raw_data.is_press;

    //gui_log("x %d y %d time %d press %d",raw_data.x_coordinate, raw_data.y_coordinate, raw_data.timestamp_ms, pressing);
    if (pressing == true)
    {
        raw_data.event = GUI_TOUCH_EVENT_DOWN;
    }
    else
    {
        raw_data.event = GUI_TOUCH_EVENT_UP;
    }
    return &raw_data;
//    uint16_t x = 0;
//    uint16_t y = 0;
//    bool pressing = 0;

//    if (rtk_touch_hal_read_all(&x, &y, &pressing) == false)
//    {
//        return NULL;
//    }
//    if (pressing == true)
//    {
//        raw_data.event = 2;
//    }
//    else
//    {
//        raw_data.event = 1;
//    }


//    raw_data.timestamp_ms = os_sys_time_get();

//    raw_data.width = 0;
//    raw_data.x_coordinate = x;
//    raw_data.y_coordinate = y;
//    gui_log("event = %d, x = %d, y = %d, \n", raw_data.event, raw_data.x_coordinate, raw_data.y_coordinate);

//    return &raw_data;
}

/***kb device***/
void port_button_set_indicate(void (*callback)(void))
{
    return;
}

void port_kb_update_state(void)
{
    T_GPIO_KEY key;

    uint32_t s = os_lock();
    key = gpio_button_read_key();
    os_unlock(s);

    // Map key_id to corresponding button state
    // Adjust the key_id mapping according to your hardware configuration
    switch (key.key_id)
    {
    case 0: // Home button
        if (GPIO_KEY_PRESSED == key.current_state)
        {
            home_state = true;
            home_timestamp_ms_press = key.press_timestamp;
        }
        else if (GPIO_KEY_RELEASED == key.current_state)
        {
            home_state = false;
            home_timestamp_ms_release = key.release_timestamp;
        }
        break;

    case 1: // Back button
        if (GPIO_KEY_PRESSED == key.current_state)
        {
            back_state = true;
            back_timestamp_ms_press = key.press_timestamp;
        }
        else if (GPIO_KEY_RELEASED == key.current_state)
        {
            back_state = false;
            back_timestamp_ms_release = key.release_timestamp;
        }
        break;

    case 2: // Menu button
        if (GPIO_KEY_PRESSED == key.current_state)
        {
            menu_state = true;
            menu_timestamp_ms_press = key.press_timestamp;
        }
        else if (GPIO_KEY_RELEASED == key.current_state)
        {
            menu_state = false;
            menu_timestamp_ms_release = key.release_timestamp;
        }
        break;

    case 3: // Power button
        if (GPIO_KEY_PRESSED == key.current_state)
        {
            power_state = true;
            power_timestamp_ms_press = key.press_timestamp;
        }
        else if (GPIO_KEY_RELEASED == key.current_state)
        {
            power_state = false;
            power_timestamp_ms_release = key.release_timestamp;
        }
        break;

    default:
        break;
    }
}

/***wheel device***/
//todo
gui_wheel_port_data_t *port_wheel_get_data(void)
{
    return &wheel_port_data;
}

static struct gui_indev indev =
{
    .tp_get_data = port_touchpad_get_data,
    .wheel_get_port_data = port_wheel_get_data,

    .touch_timeout_ms = 30,
    .long_button_time_ms = 800,
    .short_button_time_ms = 300,
    .quick_slide_time_ms = 50,

    .kb_long_button_time_ms = 2000,
    .kb_short_button_time_ms = 60,

};

extern void gui_indev_info_register(struct gui_indev *info);
void gui_port_indev_init(void)
{
    extern void touch_driver_init(void);
    touch_driver_init();
    gpio_button_init();
    touch_set_timeout_ms(indev.touch_timeout_ms);
    DBG_DIRECT("func: %s line = %d!", __FUNCTION__, __LINE__);
    gui_indev_info_register(&indev);

    // Create keyboard input devices using the new API
    gui_kb_create("Home", &home_state,
                  &home_timestamp_ms_press,
                  &home_timestamp_ms_release);
    gui_kb_create("Back", &back_state,
                  &back_timestamp_ms_press,
                  &back_timestamp_ms_release);
    gui_kb_create("Menu", &menu_state,
                  &menu_timestamp_ms_press,
                  &menu_timestamp_ms_release);
    gui_kb_create("Power", &power_state,
                  &power_timestamp_ms_press,
                  &power_timestamp_ms_release);
}

