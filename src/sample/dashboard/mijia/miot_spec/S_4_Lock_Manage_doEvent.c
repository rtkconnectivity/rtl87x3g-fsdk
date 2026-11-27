/**
 * Copyright (C) 2013-2015
 *
 * @file   S_4_Lock_Manage_doEvent.c
 *
 * @remark
 *
 */

#include "S_4_Lock_Manage_doEvent.h"
#include "miio_user_api.h"
#include "iid.h"

#define UART_LOG_ENABLE     0
#if UART_LOG_ENABLE
#include "data_uart.h"
#endif

void E_4_1_Update_Lock_User_doEvent(uint16_t error, uint16_t user_id, uint8_t user_type,
                                    uint32_t utc)
{
    if (get_mi_authorization() == UNAUTHORIZATION)
    {
        MI_LOG_ERROR("device unlogin!\n");
        return;
    }

    // 初始化参数列表
    arguments_t *newArgs = arguments_new();
    if (newArgs == NULL)
    {
        MI_LOG_ERROR("arguments_new failed!\n");
        return;
    }

    // 参数个数
    newArgs->size = 4;
    newArgs->arguments[0].piid = 7;
    newArgs->arguments[0].value = property_value_new_ushort(error);
    newArgs->arguments[1].piid = 1;
    newArgs->arguments[1].value = property_value_new_ushort(user_id);
    newArgs->arguments[2].piid = 2;
    newArgs->arguments[2].value = property_value_new_uchar(user_type);
    newArgs->arguments[3].piid = 6;
    newArgs->arguments[3].value = property_value_new_ulong(utc);

    // 发送消息到服务器
    if (miio_gatt_event_occurred(4, 1, newArgs) != 0)
    {
        MI_LOG_ERROR("send_event_occurred failed!\n");
    }

#if UART_LOG_ENABLE
    data_uart_print("Update_Lock_User: err %d, uid %d, type %d, time %d\r\n",
                    error, user_id, user_type, utc);
#endif
}

void E_4_2_Update_Unlock_Method_doEvent(uint16_t error, uint16_t user_id, uint8_t op_method,
                                        uint16_t op_id, uint32_t utc)
{
    if (get_mi_authorization() == UNAUTHORIZATION)
    {
        MI_LOG_ERROR("device unlogin!\n");
        return;
    }

    // 初始化参数列表
    arguments_t *newArgs = arguments_new();
    if (newArgs == NULL)
    {
        MI_LOG_ERROR("arguments_new failed!\n");
        return;
    }

    // 参数个数
    newArgs->size = 5;
    newArgs->arguments[0].piid = 7;
    newArgs->arguments[0].value = property_value_new_ushort(error);
    newArgs->arguments[1].piid = 1;
    newArgs->arguments[1].value = property_value_new_ushort(user_id);
    newArgs->arguments[2].piid = 3;
    newArgs->arguments[2].value = property_value_new_uchar(op_method);
    newArgs->arguments[3].piid = 4;
    newArgs->arguments[3].value = property_value_new_ushort(op_id);
    newArgs->arguments[4].piid = 6;
    newArgs->arguments[4].value = property_value_new_ulong(utc);

    // 发送消息到服务器
    if (miio_gatt_event_occurred(4, 2, newArgs) != 0)
    {
        MI_LOG_ERROR("send_event_occurred failed!\n");
    }

#if UART_LOG_ENABLE
    data_uart_print("Update_Unlock_Method: err %d, uid %d, op %d, oid %d, time %d\r\n",
                    error, user_id, op_method, op_id, utc);
#endif
}

void E_4_3_Add_Credential_Event_doEvent(uint8_t state, uint8_t cur_step, uint8_t all_step)
{
    if (get_mi_authorization() == UNAUTHORIZATION)
    {
        MI_LOG_ERROR("device unlogin!\n");
        return;
    }

    // 初始化参数列表
    arguments_t *newArgs = arguments_new();
    if (newArgs == NULL)
    {
        MI_LOG_ERROR("arguments_new failed!\n");
        return;
    }

    // 参数个数
    newArgs->size = 3;
    newArgs->arguments[0].piid = 8;
    newArgs->arguments[0].value = property_value_new_uchar(state);
    newArgs->arguments[1].piid = 9;
    newArgs->arguments[1].value = property_value_new_uchar(cur_step);
    newArgs->arguments[2].piid = 10;
    newArgs->arguments[2].value = property_value_new_uchar(all_step);

    // 发送消息到服务器
    if (miio_gatt_event_occurred(4, 3, newArgs) != 0)
    {
        MI_LOG_ERROR("send_event_occurred failed!\n");
    }

#if UART_LOG_ENABLE
    data_uart_print("Add_Credential_Event: state %d, step %d/%d\r\n", state, cur_step, all_step);
#endif
}

void E_4_4_Add_User_Complete_doEvent(uint16_t user_id, uint8_t user_type, uint32_t utc)
{
    if (get_mi_authorization() == UNAUTHORIZATION)
    {
        MI_LOG_ERROR("device unlogin!\n");
        return;
    }

    // 初始化参数列表
    arguments_t *newArgs = arguments_new();
    if (newArgs == NULL)
    {
        MI_LOG_ERROR("arguments_new failed!\n");
        return;
    }

    // 参数个数
    newArgs->size = 3;
    newArgs->arguments[0].piid = 1;
    newArgs->arguments[0].value = property_value_new_ushort(user_id);
    newArgs->arguments[1].piid = 2;
    newArgs->arguments[1].value = property_value_new_uchar(user_type);
    newArgs->arguments[2].piid = 6;
    newArgs->arguments[2].value = property_value_new_ulong(utc);

    // 发送消息到服务器
    if (miio_gatt_event_occurred(4, 4, newArgs) != 0)
    {
        MI_LOG_ERROR("send_event_occurred failed!\n");
    }

#if UART_LOG_ENABLE
    data_uart_print("Add_User_Complete: user_id %d, utc %d\r\n", user_id, utc);
#endif
}

void E_4_5_Delete_User_Complete_doEvent(uint16_t user_id, uint8_t user_type, uint32_t utc)
{
    if (get_mi_authorization() == UNAUTHORIZATION)
    {
        MI_LOG_ERROR("device unlogin!\n");
        return;
    }

    // 初始化参数列表
    arguments_t *newArgs = arguments_new();
    if (newArgs == NULL)
    {
        MI_LOG_ERROR("arguments_new failed!\n");
        return;
    }

    // 参数个数
    newArgs->size = 3;
    newArgs->arguments[0].piid = 1;
    newArgs->arguments[0].value = property_value_new_ushort(user_id);
    newArgs->arguments[1].piid = 2;
    newArgs->arguments[1].value = property_value_new_uchar(user_type);
    newArgs->arguments[2].piid = 6;
    newArgs->arguments[2].value = property_value_new_ulong(utc);

    // 发送消息到服务器
    if (miio_gatt_event_occurred(4, 5, newArgs) != 0)
    {
        MI_LOG_ERROR("send_event_occurred failed!\n");
    }

#if UART_LOG_ENABLE
    data_uart_print("Delete_User_Complete: user_id %d, utc %d\r\n", user_id, utc);
#endif
}

void E_4_6_Add_User_Key_Complete_doEvent(uint16_t user_id, uint16_t op_id,
                                         uint8_t op_method, uint32_t utc)
{
    if (get_mi_authorization() == UNAUTHORIZATION)
    {
        MI_LOG_ERROR("device unlogin!\n");
        return;
    }

    // 初始化参数列表
    arguments_t *newArgs = arguments_new();
    if (newArgs == NULL)
    {
        MI_LOG_ERROR("arguments_new failed!\n");
        return;
    }

    // 参数个数
    newArgs->size = 4;
    newArgs->arguments[0].piid = 1;
    newArgs->arguments[0].value = property_value_new_ushort(user_id);
    newArgs->arguments[1].piid = 4;
    newArgs->arguments[1].value = property_value_new_ushort(op_id);
    newArgs->arguments[2].piid = 3;
    newArgs->arguments[2].value = property_value_new_uchar(op_method);
    newArgs->arguments[3].piid = 6;
    newArgs->arguments[3].value = property_value_new_ulong(utc);

    // 发送消息到服务器
    if (miio_gatt_event_occurred(4, 6, newArgs) != 0)
    {
        MI_LOG_ERROR("send_event_occurred failed!\n");
    }

#if UART_LOG_ENABLE
    data_uart_print("Add_User_Key_Complete: user_id %d, op_id %d, utc %d\r\n", user_id, op_id, utc);
#endif
}

void E_4_7_Delete_User_Key_Complete_doEvent(uint16_t user_id, uint16_t op_id,
                                            uint8_t op_method, uint32_t utc)
{
    if (get_mi_authorization() == UNAUTHORIZATION)
    {
        MI_LOG_ERROR("device unlogin!\n");
        return;
    }

    // 初始化参数列表
    arguments_t *newArgs = arguments_new();
    if (newArgs == NULL)
    {
        MI_LOG_ERROR("arguments_new failed!\n");
        return;
    }

    // 参数个数
    newArgs->size = 4;
    newArgs->arguments[0].piid = 1;
    newArgs->arguments[0].value = property_value_new_ushort(user_id);
    newArgs->arguments[1].piid = 4;
    newArgs->arguments[1].value = property_value_new_ushort(op_id);
    newArgs->arguments[2].piid = 3;
    newArgs->arguments[2].value = property_value_new_uchar(op_method);
    newArgs->arguments[3].piid = 6;
    newArgs->arguments[3].value = property_value_new_ulong(utc);

    // 发送消息到服务器
    if (miio_gatt_event_occurred(4, 7, newArgs) != 0)
    {
        MI_LOG_ERROR("send_event_occurred failed!\n");
    }

#if UART_LOG_ENABLE
    data_uart_print("Delete_User_Key_Complete: user_id %d, op_id %d, utc %d\r\n", user_id, op_id, utc);
#endif
}
