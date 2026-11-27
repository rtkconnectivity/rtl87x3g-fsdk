/*
 * lock_operation.h
 *
 *  Created on: 2022/12/1
 *      Author: mi
 */

#ifndef __LOCK_OPERATION_H__
#define __LOCK_OPERATION_H__

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define RECORD_ID_LOCK_STATE            0x80

typedef struct
{
    uint8_t     s_door;                 //1:lock, 2:unlock, 3:open & timeout, 4:ajar

    bool        s_dead_bolt;            //fangshe
    bool        s_latch_bolt;           //xieshe
    bool        s_triangle_bolt;        //jiaoshe
    bool        s_child_bolt;

    bool        s_child_lock;
    bool        s_anti_lock;
    uint8_t     s_button_func;
    bool        s_awayhome_mode;
    bool        s_awayhome_enable;
    bool        s_twostep_verify;
    bool        s_local_settings;
    uint8_t     s_face_sensitivity;
    uint8_t     s_face_sleep_time;

    uint8_t     s_battery;

    float       s_timezone;
} lock_state_t;

extern lock_state_t xiaomi_lock;

void lock_state_indicate(uint8_t state);

void process_door_blot(bool dead, bool latch, bool triangle);

void process_child_blot(bool child);

int process_password_unlock(uint32_t password);

int process_finger_unlock(uint32_t finger);

int process_onetime_password(uint32_t password);

int process_nfc_unlock(uint32_t nfc);

int process_face_unlock(uint32_t face);

bool lock_state_restore(void);

int lock_state_store(void);

int clear_unlock_cooldown(void);

#endif //__LOCK_OPERATION_H__
