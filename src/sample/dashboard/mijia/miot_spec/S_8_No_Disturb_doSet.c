/**
* Copyright (C) 2013-2015
*
* @file   S_8_No_Disturb_doSet.c
*
* @remark
*
*/

#include "S_8_No_Disturb_doSet.h"
#include "iid.h"
#include "json/jsmi.h"

#include "app_main.h"
#include "lock_setting.h"

#define UART_LOG_ENABLE     0
#if UART_LOG_ENABLE
#include "data_uart.h"
#endif

static void P_8_1_No_Disturb_doSet(property_operation_t *o)
{
    // 判断数据格式是否正确，如果错误，返回代码: OPERATION_ERROR_VALUE
    //    if (o->value->format != PROPERTY_FORMAT_BOOL)
    // 判断数据取值范围是否合法，如果不合法，返回代码: OPERATION_ERROR_VALUE
    // TODO: 执行写操作

    // 如果成功，返回代码: OPERATION_OK
    o->code = OPERATION_OK;

    return;
}

static void P_8_2_Enable_Time_Period_doSet(property_operation_t *o)
{
    // 判断数据格式是否正确，如果错误，返回代码: OPERATION_ERROR_VALUE
    //    if (o->value->format != PROPERTY_FORMAT_BOOL)
    // 判断数据取值范围是否合法，如果不合法，返回代码: OPERATION_ERROR_VALUE
    // TODO: 执行写操作

    // 如果成功，返回代码: OPERATION_OK
    char buffer[256] = {0};
    char timestamp[32] = {0};
    uint8_t repeat = 0;
    bool enable = 0;

    uint32_t length = o->value->data.string.length > sizeof(buffer) ? \
                      sizeof(buffer) : o->value->data.string.length;
    memcpy(buffer, o->value->data.string.value, length);

#if UART_LOG_ENABLE
    data_uart_print("set no disturb: %s\r\n", buffer);
#endif

    jsmi_parser_t parser = jsmi_parser_create(buffer, length);
    const jsmitok_t *tok_parent = NULL;
    const jsmitok_t *tok_array = NULL;

    tok_parent = jsmi_key_value(parser, tok_parent, "params");
    if (NULL == tok_parent)
    {
        MI_LOG_ERROR("Cannot find params\n");
        o->code = OPERATION_ERROR_VALUE;
        goto end;
    }

    memset(xiaomi_lock_setting.no_disturb, 0, sizeof(xiaomi_lock_setting.no_disturb)); //40byte

    for (int i = 0; i < JSMI_TOKCHILDREN(tok_parent); i++)
    {
        tok_array = jsmi_array_value(parser, tok_parent, i);
        if (NULL == tok_array)
        {
            MI_LOG_ERROR("Cannot parse array\n");
            o->code = OPERATION_ERROR_VALUE;
            goto end;
        }

        if (0 != jsmi_get_value_str(parser, tok_array, "timestamp", timestamp, sizeof(timestamp)))
        {
            MI_LOG_ERROR("Cannot parse timestamp\n");
            o->code = OPERATION_ERROR_VALUE;
            goto end;
        }

        if (0 != jsmi_get_value_uint8(parser, tok_array, "repeat", &repeat))
        {
            MI_LOG_ERROR("Cannot parse repeat\n");
            o->code = OPERATION_ERROR_VALUE;
            goto end;
        }

        if (0 != jsmi_get_value_bool(parser, tok_array, "enable", &enable))
        {
            MI_LOG_ERROR("Cannot parse repeat\n");
            o->code = OPERATION_ERROR_VALUE;
            goto end;
        }

        if (i < 5)
        {
            int start_hour, start_min, start_sec, end_hour, end_min, end_sec;

            sscanf(timestamp, "%d:%d:%d-%d:%d:%d", &start_hour, &start_min,
                   &start_sec, &end_hour, &end_min, &end_sec);
            xiaomi_lock_setting.no_disturb[i].start_hour = start_hour;
            xiaomi_lock_setting.no_disturb[i].start_min = start_min;
            xiaomi_lock_setting.no_disturb[i].start_sec = start_sec;
            xiaomi_lock_setting.no_disturb[i].end_hour = end_hour;
            xiaomi_lock_setting.no_disturb[i].end_min = end_min;
            xiaomi_lock_setting.no_disturb[i].end_sec = end_sec;
            xiaomi_lock_setting.no_disturb[i].repeat = repeat;
            xiaomi_lock_setting.no_disturb[i].enable = enable;
        }
    }
    lock_setting_store();

    // 如果成功，返回代码: OPERATION_OK
    o->code = OPERATION_OK;

end:
    MI_LOG_INFO("set no disturb code %d, size %d\r\n", o->code,
                tok_parent ? JSMI_TOKCHILDREN(tok_parent) : 0);
#if UART_LOG_ENABLE
    data_uart_print("set no disturb code %d, size %d\r\n", o->code,
                    tok_parent ? JSMI_TOKCHILDREN(tok_parent) : 0);
#endif
    jsmi_parser_delete(parser);

    return;
}

void S_8_No_Disturb_doSet(property_operation_t *o)
{
    switch (o->piid)
    {
    case IID_8_1_No_Disturb:
        P_8_1_No_Disturb_doSet(o);
        break;

    case IID_8_2_Enable_Time_Period:
        P_8_2_Enable_Time_Period_doSet(o);
        break;

    default:
        o->code = OPERATION_ERROR_CANNOT_WRITE;
        break;
    }
}
