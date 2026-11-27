/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

/*
 * File      : gui_port.h
 */
#ifndef __GUI_PORT_FLAGS_H__
#define __GUI_PORT_FLAGS_H__

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define              RTL8763EP                       1
/* armclang (AC6) also defines __GNUC__, so exclude it explicitly. The Keil
 * build keeps TARGET_RTL8773E because its prebuilt gui.lib was produced that
 * way; the GCC build gets TARGET_RTL8773G from gcc/CMakeLists.txt. */
#if defined(__GNUC__) && !defined(__ARMCC_VERSION)
#ifndef TARGET_RTL8773G
#define              TARGET_RTL8773G                 1
#endif
#else
#ifndef TARGET_RTL8773E
#define              TARGET_RTL8773E                 1
#endif
#endif
#define              ENABLE_RTK_GUI_FONT_RTK_MEM     1
#define              ENABLE_RTK_GUI                  1
#define              ENABLE_RTK_GUI_OS_HEAP          1
#define              ENABLE_RTK_GUI_FONT_STB         1


#ifdef __cplusplus
}
#endif

#endif
