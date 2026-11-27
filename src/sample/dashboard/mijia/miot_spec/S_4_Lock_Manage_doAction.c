/**
* Copyright (C) 2013-2015
*
* @file   S_4_Lock_Manage_doAction.c
*
* @remark
*
*/
#include <time.h>
#include "json/jsmi.h"
#include "S_4_Lock_Manage_doAction.h"
//#include "S_2_Light_doChange.h"
#include "iid.h"

#include "app_main.h"
#include "lock_manage.h"
#include "lock_operation.h"
#include "secure_auth/mible_secure_auth.h"

#define UART_LOG_ENABLE     0
#if UART_LOG_ENABLE
#include "data_uart.h"
#endif
/**
 * 将Action调用转换为强类型的函数调用。
 */
static void A_4_1_Add_Lock_User_doInvoke(action_operation_t *o)
{
    // 检查输入参数个数
#if 1
    if (o->in->size != 2)
    {
        o->code = OPERATION_INVALID;
        return;
    }
#endif
    // 检查登陆状态&本地设置
    if (get_mi_authorization() == UNAUTHORIZATION && xiaomi_lock.s_local_settings == false)
    {
        o->code = OPERATION_ERROR_INNER;
        return;
    }

    // 输出结果个数
    o->out->size = 4;

    // TODO: 调用真正的执行函数
    uint16_t user_id = o->in->arguments[0].value->data.number.ushortValue;
    uint8_t user_type = o->in->arguments[1].value->data.number.ucharValue;
    uint16_t error = add_lock_user(&user_id, user_type);

    o->out->arguments[0].piid = 7;
    o->out->arguments[0].value = property_value_new_ushort(error);
    o->out->arguments[1].piid = 1;
    o->out->arguments[1].value = property_value_new_ushort(user_id);
    o->out->arguments[2].piid = 2;
    o->out->arguments[2].value = property_value_new_uchar(user_type);
    o->out->arguments[3].piid = 6;
    o->out->arguments[3].value = property_value_new_ulong(time(NULL));

    o->code = OPERATION_OK;

#if UART_LOG_ENABLE
    data_uart_debug("Add_Lock_User: err %d, uid %d, type %d, time %d\r\n",
                    error, user_id, user_type, time(NULL));
#endif
}

static void A_4_2_Delete_Lock_User_doInvoke(action_operation_t *o)
{
    // 检查输入参数个数
#if 1
    if (o->in->size != 2)
    {
        o->code = OPERATION_INVALID;
        return;
    }
#endif
    // 检查登陆状态&本地设置
    if (get_mi_authorization() == UNAUTHORIZATION && xiaomi_lock.s_local_settings == false)
    {
        o->code = OPERATION_ERROR_INNER;
        return;
    }

    // 输出结果个数
    o->out->size = 1;

    // TODO: 调用真正的执行函数
    uint16_t user_id = o->in->arguments[0].value->data.number.ushortValue;
    uint8_t user_type = o->in->arguments[1].value->data.number.ucharValue;
    uint16_t error = delete_lock_user(user_id, user_type);

    o->out->arguments[0].piid = 7;
    o->out->arguments[0].value = property_value_new_ushort(error);

    o->code = OPERATION_OK;

#if UART_LOG_ENABLE
    data_uart_debug("Delete_Lock_User: err %d\r\n", error);
#endif
}

static void A_4_3_Add_Unlock_Method_doInvoke(action_operation_t *o)
{
    // 检查输入参数个数
#if 1
    if (o->in->size != 4)
    {
        o->code = OPERATION_INVALID;
        return;
    }
#endif
    // 检查登陆状态&本地设置
    if (get_mi_authorization() == UNAUTHORIZATION && xiaomi_lock.s_local_settings == false)
    {
        o->code = OPERATION_ERROR_INNER;
        return;
    }

    // 输出结果个数
    o->out->size = 5;

    // TODO: 调用真正的执行函数
    uint16_t error = 0;
    uint16_t user_id = o->in->arguments[0].value->data.number.ushortValue;
    uint8_t op_method = o->in->arguments[1].value->data.number.ucharValue;
    uint16_t op_id = o->in->arguments[2].value->data.number.ushortValue;
    char buffer[128] = {0};
    uint32_t length = o->in->arguments[3].value->data.string.length > sizeof(buffer) ? \
                      sizeof(buffer) : o->in->arguments[3].value->data.string.length;
    memcpy(buffer, o->in->arguments[3].value->data.string.value, length);
    jsmi_parser_t parser = jsmi_parser_create(buffer, length);
    char pw[32] = {0};
    credential_t cred = {0};
    MI_LOG_INFO("[A_4_3_Add_Unlock_Method_doInvoke]strlen %d, data: %s\n", length, buffer);
    MI_LOG_HEXDUMP(buffer, length);

    if (0 == jsmi_get_value_str(parser, NULL, "pw", pw, sizeof(pw)))
    {
        cred.credential = atoi(pw);

        if (op_method == IID_2_2_8_Periodic_Password)
        {
            uint32_t s_from, s_to, s_end;
            uint8_t s_repeat;
            if ((0 != jsmi_get_value_uint32(parser, NULL, "from", &s_from) ||
                 0 != jsmi_get_value_uint32(parser, NULL, "to", &s_to) ||
                 0 != jsmi_get_value_uint8(parser, NULL, "repeat", &s_repeat) ||
                 0 != jsmi_get_value_uint32(parser, NULL, "end", &s_end)))
            {
#if UART_LOG_ENABLE
                data_uart_print("period pw err: %s\r\n", buffer);
#endif
                error = IID_4_7_5_MI_ERR_INVALID_PARAM;
            }
            else
            {
                cred.from_time = s_from;
                cred.to_time = s_to;
                cred.end_time = s_end;
                cred.repeat_time = s_repeat;
                error = start_credential_add(user_id, op_method, &op_id, &cred);
#if UART_LOG_ENABLE
                data_uart_print("period pw err: %d, buf %s\r\n", error, buffer);
#endif
            }
        }
        else
        {
            error = start_credential_add(user_id, op_method, &op_id, &cred);
        }

    }
    else
    {
        error = start_credential_add(user_id, op_method, &op_id, NULL);
    }
    jsmi_parser_delete(parser);

    o->out->arguments[0].piid = 7;
    o->out->arguments[0].value = property_value_new_ushort(error);
    o->out->arguments[1].piid = 1;
    o->out->arguments[1].value = property_value_new_ushort(user_id);
    o->out->arguments[2].piid = 3;
    o->out->arguments[2].value = property_value_new_uchar(op_method);
    o->out->arguments[3].piid = 4;
    o->out->arguments[3].value = property_value_new_ushort(op_id);
    o->out->arguments[4].piid = 6;
    o->out->arguments[4].value = property_value_new_ulong(time(NULL));

    o->code = OPERATION_OK;

#if UART_LOG_ENABLE
    data_uart_debug("password: %d\r\n", cred.credential);
    data_uart_debug("Add_Unlock_Method: err %d, uid %d, op_method %d, op_id %d, time %d\r\n",
                    error, user_id, op_method, op_id, time(NULL));
#endif
}

static void A_4_4_Cancel_Unlock_Method_doInvoke(action_operation_t *o)
{
    // 检查输入参数个数
#if 0
    if (o->in->size != 0)
    {
        o->code = OPERATION_INVALID;
        return;
    }
#endif
    // 输出结果个数
    o->out->size = 1;

    // TODO: 调用真正的执行函数
    uint16_t error = cancel_credential_add();

    o->out->arguments[0].piid = 7;
    o->out->arguments[0].value = property_value_new_ushort(error);

    o->code = OPERATION_OK;

#if UART_LOG_ENABLE
    data_uart_debug("Cancel_Unlock_Method: err %d\r\n", error);
#endif
}

static void A_4_5_Delete_Unlock_Method_doInvoke(action_operation_t *o)
{
    // 检查输入参数个数
#if 1
    if (o->in->size != 2)
    {
        o->code = OPERATION_INVALID;
        return;
    }
#endif
    // 检查登陆状态&本地设置
    if (get_mi_authorization() == UNAUTHORIZATION && xiaomi_lock.s_local_settings == false)
    {
        o->code = OPERATION_ERROR_INNER;
        return;
    }

    // 输出结果个数
    o->out->size = 1;

    // TODO: 调用真正的执行函数
    uint16_t user_id = o->in->arguments[0].value->data.number.ushortValue;
    uint16_t op_id = o->in->arguments[1].value->data.number.ushortValue;
    uint16_t error = delete_unlock_method(user_id, op_id);

    o->out->arguments[0].piid = 7;
    o->out->arguments[0].value = property_value_new_ushort(error);

    o->code = OPERATION_OK;

#if UART_LOG_ENABLE
    data_uart_debug("Delete_Unlock_Method: err %d\r\n", error);
#endif
}

static void A_4_6_Sync_Lock_User_doInvoke(action_operation_t *o)
{
    // 检查输入参数个数
#if 0
    if (o->in->size != 0)
    {
        o->code = OPERATION_INVALID;
        return;
    }
#endif
    // 输出结果个数
    o->out->size = 1;

    // TODO: 调用真正的执行函数
    uint16_t error = sync_lock_user(true, NULL);

    o->out->arguments[0].piid = 7;
    o->out->arguments[0].value = property_value_new_ushort(error);

    o->code = OPERATION_OK;

#if UART_LOG_ENABLE
    data_uart_debug("Sync_Lock_User: err %d\r\n", error);
#endif
}

static void A_4_7_Sync_Unlock_Method_doInvoke(action_operation_t *o)
{
    // 检查输入参数个数
#if 0
    if (o->in->size != 0)
    {
        o->code = OPERATION_INVALID;
        return;
    }
#endif
    // 输出结果个数
    o->out->size = 1;

    // TODO: 调用真正的执行函数
    uint16_t error = sync_unlock_method(true, NULL);

    o->out->arguments[0].piid = 7;
    o->out->arguments[0].value = property_value_new_ushort(error);

    o->code = OPERATION_OK;

#if UART_LOG_ENABLE
    data_uart_debug("Sync_Unlock_Method: err %d\r\n", error);
#endif
}

void S_4_Lock_Manage_doAction(action_operation_t *o)
{
    switch (o->aiid)
    {
    case IID_4_1_Add_Lock_User:
        A_4_1_Add_Lock_User_doInvoke(o);
        break;

    case IID_4_2_Delete_Lock_User:
        A_4_2_Delete_Lock_User_doInvoke(o);
        break;

    case IID_4_3_Add_Unlock_Method:
        A_4_3_Add_Unlock_Method_doInvoke(o);
        break;

    case IID_4_4_Cancel_Unlock_Method:
        A_4_4_Cancel_Unlock_Method_doInvoke(o);
        break;

    case IID_4_5_Delete_Unlock_Method:
        A_4_5_Delete_Unlock_Method_doInvoke(o);
        break;

    case IID_4_6_Sync_Lock_User:
        A_4_6_Sync_Lock_User_doInvoke(o);
        break;

    case IID_4_7_Sync_Unlock_Method:
        A_4_7_Sync_Unlock_Method_doInvoke(o);
        break;

    default:
        o->code = OPERATION_INVALID;
        break;
    }
}
