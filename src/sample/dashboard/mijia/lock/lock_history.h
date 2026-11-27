/*
 * lock_history.h
 *
 *  Created on: 2022/12/20
 *      Author: mi
 */

#ifndef __LOCK_HISTORY_H__
#define __LOCK_HISTORY_H__

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define MIBLE_LOCK_HISTORY_REC_ID_BASE              0x8000
#define MIBLE_LOCK_HISTORY_TYPE_ABNORMAL            1
#define MIBLE_LOCK_HISTORY_TYPE_DOOR                2
#define MIBLE_LOCK_HISTORY_TYPE_DOORBELL            3
#define MIBLE_LOCK_HISTORY_TYPE_USER_ADD            4
#define MIBLE_LOCK_HISTORY_TYPE_USER_DELETE         5
#define MIBLE_LOCK_HISTORY_TYPE_USER_KEY_ADD        0
#define MIBLE_LOCK_HISTORY_TYPE_USER_KEY_DELETE     (1<<5)

#define MIBLE_LOCK_HISTORY_MASK_POSITION            0xC0
#define MIBLE_LOCK_HISTORY_MASK_METHOD              0x3F
#define MIBLE_LOCK_HISTORY_MASK_USER_KEY            0x1F

#if defined ( __CC_ARM )
__PACKED typedef struct
{
    uint8_t  pos_method;
    uint16_t op_id;
    uint8_t  lock_action;
} lock_data_t;

__PACKED typedef struct
{
    uint8_t  reserve;
    uint16_t sub_type;
    uint8_t  ab_condition;
} abnormal_data_t;

__PACKED typedef struct
{
    uint8_t  reserve;
    uint16_t sub_type;
    uint8_t  door_state;
} door_data_t;

__PACKED typedef struct
{
    uint8_t  reserve;
    uint16_t sub_type;
    uint8_t  reserve2;
} doorbell_data_t;

__PACKED typedef struct
{
    uint8_t  reserve;
    uint8_t  sub_type;
    uint8_t  user_type;
    uint8_t  user_id;
} user_data_t;

__PACKED typedef struct
{
    uint8_t  pos_method;
    uint16_t op_id;
    uint8_t  user_id;
} user_key_data_t;

__PACKED typedef struct
{
    uint32_t utc_time;
    __PACKED union
    {
        lock_data_t     lock;
        abnormal_data_t abnormal;
        door_data_t     door;
        doorbell_data_t doorbell;
        user_data_t     user;
        user_key_data_t user_key;
    } data;
} lock_history_t;

__PACKED typedef struct
{
    uint16_t    last_index;
    uint8_t     reserve[6];
} lock_history_manage_t;
#elif defined   ( __GNUC__ )
__attribute__((packed))  typedef struct
{
    uint8_t  pos_method;
    uint16_t op_id;
    uint8_t  lock_action;
} lock_data_t;

__attribute__((packed))  typedef struct
{
    uint8_t  reserve;
    uint16_t sub_type;
    uint8_t  ab_condition;
} abnormal_data_t;

__attribute__((packed))  typedef struct
{
    uint8_t  reserve;
    uint16_t sub_type;
    uint8_t  door_state;
} door_data_t;

__attribute__((packed))  typedef struct
{
    uint8_t  reserve;
    uint16_t sub_type;
    uint8_t  reserve2;
} doorbell_data_t;

__attribute__((packed))  typedef struct
{
    uint8_t  reserve;
    uint8_t  sub_type;
    uint8_t  user_type;
    uint8_t  user_id;
} user_data_t;

__attribute__((packed))  typedef struct
{
    uint8_t  pos_method;
    uint16_t op_id;
    uint8_t  user_id;
} user_key_data_t;

__attribute__((packed))  typedef struct
{
    uint32_t utc_time;
    __PACKED union
    {
        lock_data_t     lock;
        abnormal_data_t abnormal;
        door_data_t     door;
        doorbell_data_t doorbell;
        user_data_t     user;
        user_key_data_t user_key;
    } data;
} lock_history_t;

__attribute__((packed))  typedef struct
{
    uint16_t    last_index;
    uint8_t     reserve[6];
} lock_history_manage_t;
#endif

void lock_history_store(uint8_t pos, uint8_t method, uint16_t op_id, uint8_t lock_action);
void lock_history_notify(uint32_t history_time);

#endif //__LOCK_HISTORY_H__
