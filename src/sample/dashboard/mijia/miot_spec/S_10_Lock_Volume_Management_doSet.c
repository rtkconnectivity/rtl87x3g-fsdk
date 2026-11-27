/**
* Copyright (C) 2013-2015
*
* @file   S_10_Lock_Volume_Management_doSet.c
*
* @remark
*
*/

#include "S_10_Lock_Volume_Management_doSet.h"
#include "iid.h"

#include "app_main.h"
#include "lock_setting.h"

static void P_10_1_Door_Operation_Volume_doSet(property_operation_t *o)
{
    // 判断数据格式是否正确，如果错误，返回代码: OPERATION_ERROR_VALUE
    //    if (o->value->format != PROPERTY_FORMAT_BOOL)
    // 判断数据取值范围是否合法，如果不合法，返回代码: OPERATION_ERROR_VALUE
    // TODO: 执行写操作
    xiaomi_lock_setting.door_operation_volume = o->value->data.number.ucharValue;
    lock_setting_store();

    // 如果成功，返回代码: OPERATION_OK
    o->code = OPERATION_OK;

    return;
}

static void P_10_2_Door_Open_Reminder_Volume_doSet(property_operation_t *o)
{
    // 判断数据格式是否正确，如果错误，返回代码: OPERATION_ERROR_VALUE
    //    if (o->value->format != PROPERTY_FORMAT_BOOL)
    // 判断数据取值范围是否合法，如果不合法，返回代码: OPERATION_ERROR_VALUE
    // TODO: 执行写操作
    xiaomi_lock_setting.door_open_reminder_volume = o->value->data.number.ucharValue;
    lock_setting_store();

    // 如果成功，返回代码: OPERATION_OK
    o->code = OPERATION_OK;

    return;
}

static void P_10_3_Door_Open_Reminder_Time_doSet(property_operation_t *o)
{
    // 判断数据格式是否正确，如果错误，返回代码: OPERATION_ERROR_VALUE
    //    if (o->value->format != PROPERTY_FORMAT_BOOL)
    // 判断数据取值范围是否合法，如果不合法，返回代码: OPERATION_ERROR_VALUE
    // TODO: 执行写操作
    xiaomi_lock_setting.door_open_reminder_time = o->value->data.number.ucharValue;
    lock_setting_store();

    // 如果成功，返回代码: OPERATION_OK
    o->code = OPERATION_OK;

    return;
}

static void P_10_4_Door_Ajar_Reminder_Volume_doSet(property_operation_t *o)
{
    // 判断数据格式是否正确，如果错误，返回代码: OPERATION_ERROR_VALUE
    //    if (o->value->format != PROPERTY_FORMAT_BOOL)
    // 判断数据取值范围是否合法，如果不合法，返回代码: OPERATION_ERROR_VALUE
    // TODO: 执行写操作
    xiaomi_lock_setting.door_ajar_reminder_volume = o->value->data.number.ucharValue;
    lock_setting_store();

    // 如果成功，返回代码: OPERATION_OK
    o->code = OPERATION_OK;

    return;
}

static void P_10_5_Door_Ajar_Reminder_Time_doSet(property_operation_t *o)
{
    // 判断数据格式是否正确，如果错误，返回代码: OPERATION_ERROR_VALUE
    //    if (o->value->format != PROPERTY_FORMAT_BOOL)
    // 判断数据取值范围是否合法，如果不合法，返回代码: OPERATION_ERROR_VALUE
    // TODO: 执行写操作
    xiaomi_lock_setting.door_ajar_reminder_time = o->value->data.number.ucharValue;
    lock_setting_store();

    // 如果成功，返回代码: OPERATION_OK
    o->code = OPERATION_OK;

    return;
}

static void P_10_6_Door_Lock_Broken_Reminder_Volume_doSet(property_operation_t *o)
{
    // 判断数据格式是否正确，如果错误，返回代码: OPERATION_ERROR_VALUE
    //    if (o->value->format != PROPERTY_FORMAT_BOOL)
    // 判断数据取值范围是否合法，如果不合法，返回代码: OPERATION_ERROR_VALUE
    // TODO: 执行写操作
    xiaomi_lock_setting.door_lock_broken_reminder_volume = o->value->data.number.ucharValue;
    lock_setting_store();

    // 如果成功，返回代码: OPERATION_OK
    o->code = OPERATION_OK;

    return;
}

static void P_10_7_Door_Lock_Broken_Reminder_Time_doSet(property_operation_t *o)
{
    // 判断数据格式是否正确，如果错误，返回代码: OPERATION_ERROR_VALUE
    //    if (o->value->format != PROPERTY_FORMAT_BOOL)
    // 判断数据取值范围是否合法，如果不合法，返回代码: OPERATION_ERROR_VALUE
    // TODO: 执行写操作
    xiaomi_lock_setting.door_lock_broken_reminder_time = o->value->data.number.ucharValue;
    lock_setting_store();

    // 如果成功，返回代码: OPERATION_OK
    o->code = OPERATION_OK;

    return;
}

static void P_10_8_Language_doSet(property_operation_t *o)
{
    // 判断数据格式是否正确，如果错误，返回代码: OPERATION_ERROR_VALUE
    //    if (o->value->format != PROPERTY_FORMAT_BOOL)
    // 判断数据取值范围是否合法，如果不合法，返回代码: OPERATION_ERROR_VALUE
    // TODO: 执行写操作
    xiaomi_lock_setting.language = o->value->data.number.ucharValue;
    lock_setting_store();

    // 如果成功，返回代码: OPERATION_OK
    o->code = OPERATION_OK;

    return;
}

void S_10_Lock_Volume_Management_doSet(property_operation_t *o)
{
    switch (o->piid)
    {
    case IID_10_1_Door_Operation_Volume:
        P_10_1_Door_Operation_Volume_doSet(o);
        break;

    case IID_10_2_Door_Open_Reminder_Volume:
        P_10_2_Door_Open_Reminder_Volume_doSet(o);
        break;

    case IID_10_3_Door_Open_Reminder_Time:
        P_10_3_Door_Open_Reminder_Time_doSet(o);
        break;

    case IID_10_4_Door_Ajar_Reminder_Volume:
        P_10_4_Door_Ajar_Reminder_Volume_doSet(o);
        break;

    case IID_10_5_Door_Ajar_Reminder_Time:
        P_10_5_Door_Ajar_Reminder_Time_doSet(o);
        break;

    case IID_10_6_Door_Lock_Broken_Reminder_Volume:
        P_10_6_Door_Lock_Broken_Reminder_Volume_doSet(o);
        break;

    case IID_10_7_Door_Lock_Broken_Reminder_Time:
        P_10_7_Door_Lock_Broken_Reminder_Time_doSet(o);
        break;

    case IID_10_8_Language:
        P_10_8_Language_doSet(o);
        break;

    default:
        o->code = OPERATION_ERROR_CANNOT_WRITE;
        break;
    }
}
