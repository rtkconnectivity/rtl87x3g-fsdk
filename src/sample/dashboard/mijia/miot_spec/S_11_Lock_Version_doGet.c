/**
* Copyright (C) 2013-2015
*
* @file   S_11_Lock_Version_doGet.c
*
* @remark
*
*/

#include "S_11_Lock_Version_doGet.h"
#include "iid.h"

#include "app_main.h"

/**
 * 格式: property_value_new_string(字符串)　
 * 取值: 字符串，没有限制取值范围
 */
static void P_11_1_Front_Panel_Version_doGet(property_operation_t *o)
{
    o->value = property_value_new_string("1234"); // TODO: 这里需要读到属性真正的值
}

/**
 * 格式: property_value_new_string(字符串)　
 * 取值: 字符串，没有限制取值范围
 */
static void P_11_2_Rear_Panel_Version_doGet(property_operation_t *o)
{
    o->value = property_value_new_string("2345"); // TODO: 这里需要读到属性真正的值
}

/**
 * 格式: property_value_new_string(字符串)　
 * 取值: 字符串，没有限制取值范围
 */
static void P_11_3_Fingerprint_Board_Version_doGet(property_operation_t *o)
{
    o->value = property_value_new_string("1.0.0"); // TODO: 这里需要读到属性真正的值
}

/**
 * 格式: property_value_new_string(字符串)　
 * 取值: 字符串，没有限制取值范围
 */
static void P_11_4_Hardware_Version_doGet(property_operation_t *o)
{
    o->value = property_value_new_string("2.0.0"); // TODO: 这里需要读到属性真正的值
}

/**
 * 格式: property_value_new_string(字符串)　
 * 取值: 字符串，没有限制取值范围
 */
static void P_11_5_Voice_Version_doGet(property_operation_t *o)
{
    o->value = property_value_new_string("3456"); // TODO: 这里需要读到属性真正的值
}

/**
 * 格式: property_value_new_string(字符串)　
 * 取值: 字符串，没有限制取值范围
 */
static void P_11_6_Wifi_Version_doGet(property_operation_t *o)
{
    o->value = property_value_new_string("2.3.1_0057"); // TODO: 这里需要读到属性真正的值
}

/**
 * 格式: property_value_new_string(字符串)　
 * 取值: 字符串，没有限制取值范围
 */
static void P_11_7_Camera_Version_doGet(property_operation_t *o)
{
    o->value = property_value_new_string("4567"); // TODO: 这里需要读到属性真正的值
}

void S_11_Lock_Version_doGet(property_operation_t *o)
{
    switch (o->piid)
    {
    case IID_11_1_Front_Panel_Version:
        P_11_1_Front_Panel_Version_doGet(o);
        break;

    case IID_11_2_Rear_Panel_Version:
        P_11_2_Rear_Panel_Version_doGet(o);
        break;

    case IID_11_3_Fingerprint_Board_Version:
        P_11_3_Fingerprint_Board_Version_doGet(o);
        break;

    case IID_11_4_Hardware_Version:
        P_11_4_Hardware_Version_doGet(o);
        break;

    case IID_11_5_Voice_Version:
        P_11_5_Voice_Version_doGet(o);
        break;

    case IID_11_6_Wifi_Version:
        P_11_6_Wifi_Version_doGet(o);
        break;

    case IID_11_7_Camera_Version:
        P_11_7_Camera_Version_doGet(o);
        break;

    default:
        o->code = OPERATION_ERROR_CANNOT_READ;
        break;
    }
}
