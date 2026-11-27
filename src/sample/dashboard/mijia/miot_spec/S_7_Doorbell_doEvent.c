/**
 * Copyright (C) 2013-2015
 *
 * @file   S_7_Doorbell_doEvent.c
 *
 * @remark
 *
 */

#include <time.h>
#include "S_7_Doorbell_doEvent.h"
#include "miio_user_api.h"
#include "iid.h"
#include "lock_operation.h"
#include "lock_history.h"

#define UART_LOG_ENABLE     0

#if UART_LOG_ENABLE
#include "data_uart.h"
#endif

extern int gatt_send_event_occurred_internal(uint8_t siid, uint16_t eiid, arguments_t *newArgs);

void E_7_1006_Doorbell_Ring_doEvent(void)
{
    if (get_mi_reg_stat() == 0)
    {
        MI_LOG_ERROR("device unregistered!\n");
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
    newArgs->size = 1;
    newArgs->arguments[0].piid = 1;
    //xiaomi_lock.s_utc = time(NULL);//mible_systime_utc_get();
    newArgs->arguments[0].value = property_value_new_ulong(time(NULL));

    //发送消息到手机
    if (get_mi_authorization())
    {
        gatt_send_event_occurred_internal(7, 1006, newArgs);
    }
    //event is Urgent, 发送消息到服务器
    miio_ble_event_occurred(7, 1006, newArgs, 1);

#if UART_LOG_ENABLE
    lock_history_store(0, 0, MIBLE_LOCK_HISTORY_TYPE_DOORBELL, 0);
    data_uart_print("Doorbell_Ring: utc %d\r\n", time(NULL));
#endif
}

