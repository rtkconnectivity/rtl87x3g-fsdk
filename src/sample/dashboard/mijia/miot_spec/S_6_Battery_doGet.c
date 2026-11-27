/**
* Copyright (C) 2013-2015
*
* @file   S_6_Battery_doGet.c
*
* @remark
*
*/

#include "S_6_Battery_doGet.h"
#include "iid.h"

#include "app_main.h"
#include "lock_operation.h"

/**
 * 格式: property_value_new_uchar(整数)　
 * 取值: 最小值: 1, 最大值: 256, 步长: 1
 */
static void P_6_1003_Battery_doGet(property_operation_t *o)
{
    o->value = property_value_new_uchar(
                   xiaomi_lock.s_battery); // TODO: 这里需要读到属性真正的值
}

void S_6_Battery_doGet(property_operation_t *o)
{
    switch (o->piid)
    {
    case IID_6_1003_Battery:
        P_6_1003_Battery_doGet(o);
        break;

    default:
        o->code = OPERATION_ERROR_CANNOT_READ;
        break;
    }
}
