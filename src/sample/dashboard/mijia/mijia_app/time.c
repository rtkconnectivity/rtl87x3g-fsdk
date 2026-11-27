/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#include "time.h"
#include "rtc_calendar.h"
#include "trace.h"

static time_t offset_time_in_sec;             /* Time passed since Unix epoch */


time_t time(time_t *p_time)
{
    time_t seconds = rtc_calendar_get_timestamp();
    seconds += offset_time_in_sec;

    if (p_time != NULL)
    {
        *p_time = seconds;
    }

    APP_PRINT_INFO1("rtc_calendar_get_timestamp: seconds %d", seconds);

    return seconds;
}

void time_correction(time_t new_time)
{
    APP_PRINT_INFO1("rtc_calendar_get_timestamp: time_correction new_time %d", new_time);
    time_t current_time = time(NULL);

    if (new_time > current_time)
    {
        offset_time_in_sec += new_time - current_time;
    }
    else
    {
        offset_time_in_sec -= current_time - new_time;
    }
}
