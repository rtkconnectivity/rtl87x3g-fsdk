/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef MENU_CONFIG_H__
#define MENU_CONFIG_H__
// <<< Use Configuration Wizard in Context Menu >>>\n
/* Automatically generated file; DO NOT EDIT. */

#define CONFIG_REALTEK_8773G_DEVICE

// <e> LVGL
#define USE_LVGL        1
#if USE_LVGL
// <o> LVGL_VERSION
// <0=> LVGL_VERSION_V8
// <1=> LVGL_VERSION_V9
#define LVGL_VERSION     1

#if (LVGL_VERSION == 0)
#define CONFIG_REALTEK_BUILD_LVGL_V8
#elif (LVGL_VERSION == 1)
#define CONFIG_REALTEK_BUILD_LVGL_V9
#endif

#if defined(CONFIG_REALTEK_BUILD_LVGL_V8) || defined(CONFIG_REALTEK_BUILD_LVGL_V9)

// <c> HoneyGUI Enalbe LVGL DEMO
// #define CONFIG_REALTEK_BUILD_LVGL_DEMO_APP
// </c>

// <c> HoneyGUI Enable LVGL EXAMPLES
//#define CONFIG_REALTEK_BUILD_LVGL_EXAMPLES
// </c>

// <c> HoneyGUI Enable LVGL RLOTTIE
//#define CONFIG_REALTEK_BUILD_LVGL_RLOTTIE
// </c>

// <o> LVGL_DEMO_APP
// <0=> LVGL_BENCHMARK
// <1=> LVGL_WATCH_DEMO
// <2=> LVGL_SQUARELINE_DEMO
#define LVGL_DEMO_APP     0

#if (LVGL_DEMO_APP == 0)
#define CONFIG_REALTEK_BUILD_LVGL_SIMPLE_DEMO
#ifndef CONFIG_REALTEK_BUILD_LVGL_DEMO_APP
#define CONFIG_REALTEK_BUILD_LVGL_DEMO_APP
#endif
#elif (LVGL_DEMO_APP == 1)
#define CONFIG_REALTEK_BUILD_GUI_410_502_LVGL_DEMO
#elif (LVGL_DEMO_APP == 2)
#define CONFIG_REALTEK_BUILD_GUI_410_502_SQUARELINE_DEMO
#endif

#endif
// </e>
#endif

// <c> LCD 410 * 502
#define CONFIG_REALTEK_LCD_SH8601Z_410_502_QSPI
// </c>

// <c> RTK_TOUCH_CHSC6417_ENABLED - TOUCH_CHSC6417 peripheral driver
#define CONFIG_REALTEK_TOUCH_CHSC6417
// </c>

// <c> RTK_KEY_BUTTON_8773E_ENABLED - KEY_BUTTON_8773E peripheral driver
#define CONFIG_REALTEK_KEY_BUTTON_8773G
// </c>


// <c> CONFIG_REALTEK_ROMFS - romfs driver
#define CONFIG_REALTEK_ROMFS
// </c>


// <<< end of configuration section >>>
#endif//MENU_CONFIG_H__
