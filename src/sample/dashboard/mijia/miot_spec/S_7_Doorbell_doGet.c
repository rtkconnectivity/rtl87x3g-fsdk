/**
* Copyright (C) 2013-2015
*
* @file   S_7_Doorbell_doGet.c
*
* @remark
*
*/

#include "S_7_Doorbell_doGet.h"
#include "iid.h"

#include "app_main.h"
#include "lock_setting.h"

/**
 * 格式: property_value_new_uchar(整数)　
 * 取值: 最小值: 1, 最大值: 256, 步长: 1
 */
static void P_7_2_Volume_doGet(property_operation_t *o)
{
    o->value = property_value_new_uchar(
                   xiaomi_lock_setting.doorbell_volume); // TODO: 这里需要读到属性真正的值
}

/**
 * 格式: property_value_new_uchar(整数)　
 * 取值: 最小值: 1, 最大值: 256, 步长: 1
 */
static void P_7_3_Ringtone_doGet(property_operation_t *o)
{
    o->value = property_value_new_uchar(
                   xiaomi_lock_setting.doorbell_ringtone); // TODO: 这里需要读到属性真正的值
}

void S_7_Doorbell_doGet(property_operation_t *o)
{
    switch (o->piid)
    {
    case IID_7_2_Volume:
        P_7_2_Volume_doGet(o);
        break;

    case IID_7_3_Ringtone:
        P_7_3_Ringtone_doGet(o);
        break;

    default:
        o->code = OPERATION_ERROR_CANNOT_READ;
        break;
    }
}
