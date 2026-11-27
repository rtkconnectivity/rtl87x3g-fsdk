/*
 * lock_manage.h
 *
 *  Created on: 2022/12/1
 *      Author: mi
 */

#ifndef __LOCK_MANAGE_H__
#define __LOCK_MANAGE_H__

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define MIBLE_USER_MAX_NUM                          25
#define MIBLE_UNLOCK_METHOD_MAX_NUM                 10
#define MIBLE_LOCK_MANAGE_REC_ID_BASE               0x1000

typedef enum
{
    USER_OWNER = 0,
    USER_ADMIN,
    USER_NORMAL,
    USER_GUEST,
} lock_user_type_t;

#if defined ( __CC_ARM )
__PACKED typedef struct
{
    uint32_t credential;    //replace to actual format
    uint8_t  repeat_time;   //0:null, 1:every_day, 2:week, 3:2week, 4:month
    uint32_t from_time;
    uint32_t to_time;
    uint32_t end_time;
} credential_t;             //17byte

__PACKED typedef struct
{
    uint8_t  op_method;     //1:ble, 2:finger, 3:password
    uint16_t op_id;         //1~65534: op, 65535: unknown id
    uint32_t creat_time;
    credential_t cred;
} lock_op_t;                //24byte

__PACKED typedef struct
{
    uint16_t user_id;
    uint8_t  user_type;
    uint8_t  op_num;
    uint32_t creat_time;
    lock_op_t lock_op[MIBLE_UNLOCK_METHOD_MAX_NUM];
} lock_user_t;              //248 byte

__PACKED typedef struct
{
    uint8_t  is_exec;
    uint8_t  curr_step;
    uint8_t  curr_method;
    uint16_t curr_uid;
    uint16_t curr_opid;
    uint16_t max_uid;
    uint16_t max_opid;
} lock_manage_state_t;
#elif defined ( __GNUC__ )
typedef struct __PACKED
{
    uint32_t credential;    //replace to actual format
    uint8_t  repeat_time;   //0:null, 1:every_day, 2:week, 3:2week, 4:month
    uint32_t from_time;
    uint32_t to_time;
    uint32_t end_time;
} credential_t;             //17byte

typedef struct __PACKED
{
    uint8_t  op_method;     //1:ble, 2:finger, 3:password
    uint16_t op_id;         //1~65534: op, 65535: unknown id
    uint32_t creat_time;
    credential_t cred;
} lock_op_t;                //24byte

typedef struct __PACKED
{
    uint16_t user_id;
    uint8_t  user_type;
    uint8_t  op_num;
    uint32_t creat_time;
    lock_op_t lock_op[MIBLE_UNLOCK_METHOD_MAX_NUM];
} lock_user_t;              //248 byte

typedef struct __PACKED
{
    uint8_t  is_exec;
    uint8_t  curr_step;
    uint8_t  curr_method;
    uint16_t curr_uid;
    uint16_t curr_opid;
    uint16_t max_uid;
    uint16_t max_opid;
} lock_manage_state_t;

#elif defined   ( __GNUC__ )
__attribute__((packed))  typedef struct
{
    uint32_t credential;    //replace to actual format
    uint8_t  repeat_time;   //0:null, 1:every_day, 2:week, 3:2week, 4:month
    uint32_t from_time;
    uint32_t to_time;
    uint32_t end_time;
} credential_t;             //17byte

__attribute__((packed))  typedef struct
{
    uint8_t  op_method;     //1:ble, 2:finger, 3:password
    uint16_t op_id;         //1~65534: op, 65535: unknown id
    uint32_t creat_time;
    credential_t cred;
} lock_op_t;                //24byte

__attribute__((packed))  typedef struct
{
    uint16_t user_id;
    uint8_t  user_type;
    uint8_t  op_num;
    uint32_t creat_time;
    lock_op_t lock_op[MIBLE_UNLOCK_METHOD_MAX_NUM];
} lock_user_t;              //248 byte

__attribute__((packed))  typedef struct
{
    uint8_t  is_exec;
    uint8_t  curr_step;
    uint8_t  curr_method;
    uint16_t curr_uid;
    uint16_t curr_opid;
    uint16_t max_uid;
    uint16_t max_opid;
} lock_manage_state_t;
#elif defined ( __GNUC__ )
typedef struct __attribute__((packed))
{
    uint32_t credential;    //replace to actual format
    uint8_t  repeat_time;   //0:null, 1:every_day, 2:week, 3:2week, 4:month
    uint32_t from_time;
    uint32_t to_time;
    uint32_t end_time;
} credential_t;             //17byte

typedef struct __attribute__((packed))
{
    uint8_t  op_method;     //1:ble, 2:finger, 3:password
    uint16_t op_id;         //1~65534: op, 65535: unknown id
    uint32_t creat_time;
    credential_t cred;
} lock_op_t;                //24byte

typedef struct __attribute__((packed))
{
    uint16_t user_id;
    uint8_t  user_type;
    uint8_t  op_num;
    uint32_t creat_time;
    lock_op_t lock_op[MIBLE_UNLOCK_METHOD_MAX_NUM];
} lock_user_t;              //248 byte

typedef struct __attribute__((packed))
{
    uint8_t  is_exec;
    uint8_t  curr_step;
    uint8_t  curr_method;
    uint16_t curr_uid;
    uint16_t curr_opid;
    uint16_t max_uid;
    uint16_t max_opid;
} lock_manage_state_t;
#endif

int sync_lock_user(bool report_en, uint16_t *p_uid);
int sync_unlock_method(bool report_en, uint16_t *p_opid);

int add_lock_user(uint16_t *p_uid, uint8_t type);
int delete_lock_user(uint16_t user_id, uint8_t type);

int start_credential_add(uint16_t user_id, uint8_t op_method, uint16_t *p_opid, credential_t *cred);
int cancel_credential_add(void);
int delete_unlock_method(uint16_t user_id, uint16_t op_id);

void process_cred_add(uint32_t finger);

#endif //__LOCK_MANAGE_H__
