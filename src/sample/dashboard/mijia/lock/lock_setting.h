/*
 * lock_setting.h
 *
 *  Created on: 2022/12/1
 *      Author: mi
 */

#ifndef __LOCK_SETTING_H__
#define __LOCK_SETTING_H__

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define RECORD_ID_LOCK_SETTING          0x81

typedef struct
{
    uint8_t     start_hour;
    uint8_t     start_min;
    uint8_t     start_sec;
    uint8_t     end_hour;
    uint8_t     end_min;
    uint8_t     end_sec;
    uint8_t     enable;
    uint8_t     repeat;                 //0: no repeat, 0xff: everyday, bit0~7: week
} no_disturb_t;

typedef struct
{
    uint8_t     doorbell_volume;
    uint8_t     doorbell_ringtone;

    uint8_t     door_operation_volume;
    uint8_t     door_open_reminder_volume;
    uint8_t     door_open_reminder_time;
    uint8_t     door_ajar_reminder_volume;
    uint8_t     door_ajar_reminder_time;
    uint8_t     door_lock_broken_reminder_volume;
    uint8_t     door_lock_broken_reminder_time;
    uint8_t     language;
    uint8_t     reserve[2];

    no_disturb_t no_disturb[5];
} lock_setting_t;

extern lock_setting_t xiaomi_lock_setting;

bool lock_setting_restore(void);

int lock_setting_store(void);

#endif //__LOCK_SETTING_H__
