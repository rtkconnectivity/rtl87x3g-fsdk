/**
* Copyright (C) 2013-2015
*
* @file   S_7_Doorbell_doSet.c
*
* @remark
*
*/

#include "S_7_Doorbell_doSet.h"
#include "iid.h"

#include "app_main.h"
#include "lock_setting.h"

static void P_7_2_Volume_doSet(property_operation_t *o)
{
    // 判断数据格式是否正确，如果错误，返回代码: OPERATION_ERROR_VALUE
    //    if (o->value->format != PROPERTY_FORMAT_BOOL)
    // 判断数据取值范围是否合法，如果不合法，返回代码: OPERATION_ERROR_VALUE
    // TODO: 执行写操作
    xiaomi_lock_setting.doorbell_volume = o->value->data.number.ucharValue;
    lock_setting_store();

    // 如果成功，返回代码: OPERATION_OK
    o->code = OPERATION_OK;

    return;
}

static void P_7_3_Ringtone_doSet(property_operation_t *o)
{
    // 判断数据格式是否正确，如果错误，返回代码: OPERATION_ERROR_VALUE
    //    if (o->value->format != PROPERTY_FORMAT_BOOL)
    // 判断数据取值范围是否合法，如果不合法，返回代码: OPERATION_ERROR_VALUE
    // TODO: 执行写操作
    xiaomi_lock_setting.doorbell_ringtone = o->value->data.number.ucharValue;
    lock_setting_store();

    // 如果成功，返回代码: OPERATION_OK
    o->code = OPERATION_OK;

    return;
}

void S_7_Doorbell_doSet(property_operation_t *o)
{
    switch (o->piid)
    {
    case IID_7_2_Volume:
        P_7_2_Volume_doSet(o);
        break;

    case IID_7_3_Ringtone:
        P_7_3_Ringtone_doSet(o);
        break;

    default:
        o->code = OPERATION_ERROR_CANNOT_WRITE;
        break;
    }
}
