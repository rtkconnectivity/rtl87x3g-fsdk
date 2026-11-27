/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef __APP_LOWER_INIT__
#define __APP_LOWER_INIT__

#ifdef __cplusplus
extern "C" {
#endif

void system_lower_init(void);

#if defined(__GNUC__) && !defined(__ARMCC_VERSION)
void app_gcc_preinit(void);
#endif

#ifdef __cplusplus
}
#endif

#endif
