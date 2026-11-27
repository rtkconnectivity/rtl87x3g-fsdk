/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#include "gui_api.h"

static uint32_t total_size = 0;
void *tvg_custom_malloc(size_t size)
{
    return gui_lower_malloc(size);
}

void tvg_custom_free(void *ptr)
{
    gui_lower_free(ptr);
}

void *tvg_custom_realloc(void *ptr, size_t size)
{
    return gui_lower_realloc(ptr, size);
}

