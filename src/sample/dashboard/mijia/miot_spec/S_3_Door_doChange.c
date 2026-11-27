/**
 * Copyright (C) 2013-2015
 *
 * @file   S_3_Door_doChange.c
 *
 * @remark
 *
 */

#include "S_3_Door_doChange.h"
#include "miio_user_api.h"
#include "iid.h"
#include "lock_history.h"

#define UART_LOG_ENABLE     0
#if UART_LOG_ENABLE
#include "data_uart.h"
#endif

void P_3_1021_Door_State_doChange(uint8_t newValue)
{
    if (get_mi_reg_stat())
    {
        miio_ble_property_changed(3, 1021, property_value_new_uchar(newValue), 0);
    }

    if (get_mi_authorization() == UNAUTHORIZATION ||
        miio_gatt_property_changed(3, 1021, property_value_new_uchar(newValue)) != 0)
    {
        MI_LOG_ERROR("send_property_changed failed!\n");
    }
#if UART_LOG_ENABLE
    lock_history_store(0, 0, MIBLE_LOCK_HISTORY_TYPE_DOOR, newValue);
    data_uart_print("Door_State: state %d\r\n", newValue);
#endif
}
