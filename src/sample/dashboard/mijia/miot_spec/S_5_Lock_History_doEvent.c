/**
 * Copyright (C) 2013-2015
 *
 * @file   S_5_Lock_History_doEvent.c
 *
 * @remark
 *
 */

#include "S_5_Lock_History_doEvent.h"
#include "miio_user_api.h"
#include "iid.h"

#define UART_LOG_ENABLE     0
#if UART_LOG_ENABLE
#include "data_uart.h"
#endif

void E_5_1_History_Notify_Complete_doEvent(uint32_t last_time)
{
    if (get_mi_authorization() == UNAUTHORIZATION)
    {
        MI_LOG_ERROR("device unlogin!\n");
    }
    // 初始化参数列表
    arguments_t *newArgs = arguments_new();
    if (newArgs == NULL)
    {
        MI_LOG_ERROR("arguments_new failed!\n");
        return;
    }

    // 参数个数
    newArgs->size = 1;
    newArgs->arguments[0].piid = 6;             //last-history-time
    newArgs->arguments[0].value = property_value_new_ulong(last_time);

    // 发送消息到服务器
    if (miio_gatt_event_occurred(5, 1, newArgs) != 0)
    {
        MI_LOG_ERROR("send_event_occurred failed!\n");
    }

#if UART_LOG_ENABLE
    data_uart_print("History_Notify_Complete: last_time %d\r\n", last_time);
#endif
}

