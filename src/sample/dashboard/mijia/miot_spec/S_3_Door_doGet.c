/**
* Copyright (C) 2013-2015
*
* @file   S_3_Door_doGet.c
*
* @remark
*
*/

#include "S_3_Door_doGet.h"
#include "iid.h"

#include "app_main.h"
#include "lock_operation.h"

/**
 * 格式: property_value_new_uchar(整数)　
 * 取值: 最小值: 1, 最大值: 256, 步长: 1
 */
static void P_3_1021_Door_State_doGet(property_operation_t *o)
{
    o->value = property_value_new_uchar(
                   xiaomi_lock.s_door); // TODO: 这里需要读到属性真正的值
}

void S_3_Door_doGet(property_operation_t *o)
{
    switch (o->piid)
    {
    case IID_3_1021_Door_State:
        P_3_1021_Door_State_doGet(o);
        break;

    default:
        o->code = OPERATION_ERROR_CANNOT_READ;
        break;
    }
}
