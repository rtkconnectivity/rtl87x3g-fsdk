/**
* Copyright (C) 2013-2015
*
* @file   S_8_No_Disturb_doGet.c
*
* @remark
*
*/

#include "S_8_No_Disturb_doGet.h"
#include "iid.h"
#include "json/jsmi.h"

#include "app_main.h"
#include "lock_setting.h"

#define UART_LOG_ENABLE     0
#if UART_LOG_ENABLE
#include "data_uart.h"
#endif

/**
 * 格式: property_value_new_boolean(1 或 0)　
 * 取值: 1 或　0
 */
static void P_8_1_No_Disturb_doGet(property_operation_t *o)
{
    o->value = property_value_new_boolean(0); // TODO: 这里需要读到属性真正的值
}

/**
 * 格式: property_value_new_string(字符串)　
 * 取值: 字符串，没有限制取值范围
 */
static void P_8_2_Enable_Time_Period_doGet(property_operation_t *o)
{
    char buffer[256] = {0};
    char timestamp[32] = {0};

    jsmi_composer_t composer = jsmi_composer_create(buffer, sizeof(buffer));
    if (composer == NULL)
    {
        o->code = OPERATION_INVALID;
        return;
    }

    uint8_t array_size = 0;
    no_disturb_t tmp = {0};
    for (int i = 0;
         i < (sizeof(xiaomi_lock_setting.no_disturb) / sizeof(xiaomi_lock_setting.no_disturb[0])); i++)
    {
        if (memcmp(&tmp, &xiaomi_lock_setting.no_disturb[i], sizeof(no_disturb_t)) == 0)
        {
            break;
        }
        array_size ++;
    }

    jsmi_set_object_begin(composer);
    jsmi_set_key(composer, "params");
    jsmi_set_array_begin(composer);
    for (int i = 0; i < array_size; i++)
    {
        if (i != 0) { jsmi_set_comma(composer); }
        jsmi_set_object_begin(composer);
        sprintf(timestamp, "%02d:%02d:%02d-%02d:%02d:%02d", xiaomi_lock_setting.no_disturb[i].start_hour,
                xiaomi_lock_setting.no_disturb[i].start_min, xiaomi_lock_setting.no_disturb[i].start_sec,
                xiaomi_lock_setting.no_disturb[i].end_hour, xiaomi_lock_setting.no_disturb[i].end_min,
                xiaomi_lock_setting.no_disturb[i].end_sec);
        jsmi_set_key_value_str(composer, "timestamp", (const char *)timestamp, 1);
        jsmi_set_key_value_uint8(composer, "repeat", xiaomi_lock_setting.no_disturb[i].repeat, 1);
        jsmi_set_key_value_bool(composer, "enable", xiaomi_lock_setting.no_disturb[i].enable, 0);
        jsmi_set_object_end(composer, 0);
    }
    jsmi_set_array_end(composer, 0);
    jsmi_set_object_end(composer, 0);

    MI_LOG_INFO("get no disturb len %d: %s\r\n", composer->js_len, buffer);
#if UART_LOG_ENABLE
    data_uart_print("get no disturb len %d: %s\r\n", composer->js_len, buffer);
#endif

    o->value = property_value_new_string(buffer); // TODO: 这里需要读到属性真正的值
    o->code = OPERATION_OK;

    jsmi_composer_delete(composer);
}

void S_8_No_Disturb_doGet(property_operation_t *o)
{
    switch (o->piid)
    {
    case IID_8_1_No_Disturb:
        P_8_1_No_Disturb_doGet(o);
        break;

    case IID_8_2_Enable_Time_Period:
        P_8_2_Enable_Time_Period_doGet(o);
        break;

    default:
        o->code = OPERATION_ERROR_CANNOT_READ;
        break;
    }
}
