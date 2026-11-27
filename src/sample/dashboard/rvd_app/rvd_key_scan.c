/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if F_APP_RVD_FEATURE_SUPPORT
#include "os_timer.h"
#include <os_msg.h>
#include <os_task.h>
#include <os_sync.h>
#include "trace.h"
#include "stdarg.h"
#include "os_sched.h"
#include "trace.h"
#include "board.h"
#include "rtl876x_pinmux.h"
#include "trace.h"
#include "rtl876x.h"

#include "hal_gpio.h"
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
#include "app_gui.h"
#include "rvd.h"
/**
 * @brief Maps a board key press to an RVD key state in the XML DOM.
 *
 * This function detects key press and release events on a specified GPIO pin and updates the corresponding
 * RVD key state in the XML DOM using the `gui_xml_dom_write_key_array` function.
 *
 * @param pin_index The GPIO pin index associated with the key (e.g., ADC_2 or P3_5).
 * @param dom_index The RVD key index in the XML DOM key array (e.g., 49, 50).
 */
static void board_key_to_rvd(uint8_t pin_index, uint8_t dom_index)
{
    // Array to track the state (pressed/released) of each GPIO pin
    static bool button_states[INT8_MAX + 1] = {0};
    T_GPIO_LEVEL gpio_value;

    // Read GPIO input level (inverted due to pull-up configuration)
    gpio_value = !hal_gpio_get_input_level(pin_index);

    // Detect key press
    if (!button_states[pin_index])
    {
        if (gpio_value)
        {
            // Log key press event for debugging
            DBG_DIRECT("rvd press@%d,%d", pin_index, dom_index);
            // Mark key as pressed
            button_states[pin_index] = 1;
        }
    }
    // Detect key release
    if (!gpio_value && button_states[pin_index])
    {
        // Log key release event for debugging
        DBG_DIRECT("rvd release@%d,%d", pin_index, dom_index);
        // Mark key as released
        button_states[pin_index] = 0;
        // Update RVD key state to indicate release (up = true, down = false)
        gui_xml_dom_write_key_array(dom_index, 1, 0);
    }
}

/**
 * @brief Key scanning task entry point for RVD key functionality.
 *
 * This function initializes the GPIO pins for key inputs and continuously scans for key events
 * on the specified pins (ADC_2 and P3_5). It calls `board_key_to_rvd` to process each key
 * and updates the RVD firmware's key states accordingly.
 *
 * @param param Unused parameter (reserved for task entry compatibility).
 */
static void key_entry(void *param)
{
    // Initialize GPIO hardware
    hal_gpio_init();
    // Configure ADC_2 pin as input with pull-up resistor
    hal_gpio_init_pin(ADC_2, GPIO_TYPE_AUTO, GPIO_DIR_INPUT, GPIO_PULL_UP);
    // Configure P3_5 pin as input with pull-up resistor
    hal_gpio_init_pin(P3_5, GPIO_TYPE_AUTO, GPIO_DIR_INPUT, GPIO_PULL_UP);

    // Infinite loop for continuous key scanning
    while (1)
    {
        // Process KEY1 (ADC_2, RVD key index 49)
        board_key_to_rvd(ADC_2, 49); // EVB KEY 1
        // Process KEY3 (P3_5, RVD key index 50)
        board_key_to_rvd(P3_5, 50); // EVB KEY 3
        // Delay for 30ms to control scanning rate
        os_delay(30);
    }
}

/**
 * @brief Initializes the RVD key scanning functionality.
 *
 * This function creates a task that runs the `key_entry` function to handle key scanning
 * and mapping to RVD key states. The task is created with a specified priority and stack size.
 */
void rvd_key_scan_init(void)
{
    void *handle = NULL;
    // Create OS task for key scanning with name "key", priority 1, and stack size 2000
    os_task_create(&handle, "key", key_entry, 0, 2000, 1);
}
#endif