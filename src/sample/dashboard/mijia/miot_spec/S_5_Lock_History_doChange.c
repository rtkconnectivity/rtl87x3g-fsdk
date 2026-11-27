/**
 * Copyright (C) 2013-2015
 *
 * @file   S_5_Lock_History_doChange.c
 *
 * @remark
 *
 */

#include "S_5_Lock_History_doChange.h"
#include "miio_user_api.h"
#include "iid.h"

#define UART_LOG_ENABLE     0
#if UART_LOG_ENABLE
#include "data_uart.h"
#endif
void P_5_1_Lock_History_Data_doChange(int64_t newValue)
{
    if (get_mi_authorization() == UNAUTHORIZATION ||
        miio_gatt_property_changed(5, 1, property_value_new_longlong(newValue)) != 0)
    {
        MI_LOG_ERROR("send_property_changed failed!\n");
    }
#if UART_LOG_ENABLE
    uint32_t    utc;
    uint8_t     pos;
    uint8_t     method;
    uint16_t    id;
    uint8_t     action;
    memcpy((uint8_t *)&utc, (uint8_t *)&newValue, sizeof(utc));
    memcpy((uint8_t *)&method, (uint8_t *)&newValue + 4, sizeof(method));
    pos = method >> 6;
    method = method & 0x3F;
    memcpy((uint8_t *)&id, (uint8_t *)&newValue + 5, sizeof(id));
    memcpy((uint8_t *)&action, (uint8_t *)&newValue + 7, sizeof(action));

    data_uart_print("Lock_History_Data: utc %d, pos %d, method %d, id %d, act %d\r\n",
                    utc, pos, method, id, action);
#endif
}

void P_5_2_Abnormal_Data_doChange(int64_t newValue)
{
    if (get_mi_authorization() == UNAUTHORIZATION ||
        miio_gatt_property_changed(5, 2, property_value_new_longlong(newValue)) != 0)
    {
        MI_LOG_ERROR("send_property_changed failed!\n");
    }

#if UART_LOG_ENABLE
    uint32_t    utc;
    uint8_t     abnormal;
    memcpy((uint8_t *)&utc, (uint8_t *)&newValue, sizeof(utc));
    memcpy((uint8_t *)&abnormal, (uint8_t *)&newValue + 4, sizeof(abnormal));

    data_uart_print("Abnormal_Data: utc %d, abnormal %d\r\n", utc, abnormal);
#endif
}

void P_5_3_Door_Data_doChange(int64_t newValue)
{
    if (get_mi_authorization() == UNAUTHORIZATION ||
        miio_gatt_property_changed(5, 3, property_value_new_longlong(newValue)) != 0)
    {
        MI_LOG_ERROR("send_property_changed failed!\n");
    }

#if UART_LOG_ENABLE
    uint32_t    utc;
    uint8_t     state;
    memcpy((uint8_t *)&utc, (uint8_t *)&newValue, sizeof(utc));
    memcpy((uint8_t *)&state, (uint8_t *)&newValue + 4, sizeof(state));

    data_uart_print("Door_Data: utc %d, state %d\r\n", utc, state);
#endif
}

void P_5_4_Doorbell_Data_doChange(int64_t newValue)
{
    if (get_mi_authorization() == UNAUTHORIZATION ||
        miio_gatt_property_changed(5, 4, property_value_new_longlong(newValue)) != 0)
    {
        MI_LOG_ERROR("send_property_changed failed!\n");
    }

#if UART_LOG_ENABLE
    uint32_t    utc;
    memcpy((uint8_t *)&utc, (uint8_t *)&newValue, sizeof(utc));

    data_uart_print("Doorbell_Data: utc %d\r\n", utc);
#endif
}

void P_5_7_User_Add_doChange(int64_t newValue)
{
    if (get_mi_authorization() == UNAUTHORIZATION ||
        miio_gatt_property_changed(5, 7, property_value_new_longlong(newValue)) != 0)
    {
        MI_LOG_ERROR("send_property_changed failed!\n");
    }

#if UART_LOG_ENABLE
    uint32_t    utc;
    memcpy((uint8_t *)&utc, (uint8_t *)&newValue, sizeof(utc));

    data_uart_print("User_Add: utc %d\r\n", utc);
#endif
}

void P_5_8_User_Delete_doChange(int64_t newValue)
{
    if (get_mi_authorization() == UNAUTHORIZATION ||
        miio_gatt_property_changed(5, 8, property_value_new_longlong(newValue)) != 0)
    {
        MI_LOG_ERROR("send_property_changed failed!\n");
    }

#if UART_LOG_ENABLE
    uint32_t    utc;
    memcpy((uint8_t *)&utc, (uint8_t *)&newValue, sizeof(utc));

    data_uart_print("User_Delete: utc %d\r\n", utc);
#endif
}

void P_5_9_User_Key_Add_doChange(int64_t newValue)
{
    if (get_mi_authorization() == UNAUTHORIZATION ||
        miio_gatt_property_changed(5, 9, property_value_new_longlong(newValue)) != 0)
    {
        MI_LOG_ERROR("send_property_changed failed!\n");
    }

#if UART_LOG_ENABLE
    uint32_t    utc;
    memcpy((uint8_t *)&utc, (uint8_t *)&newValue, sizeof(utc));

    data_uart_print("User_Key_Add: utc %d\r\n", utc);
#endif
}

void P_5_10_User_Key_Delete_doChange(int64_t newValue)
{
    if (get_mi_authorization() == UNAUTHORIZATION ||
        miio_gatt_property_changed(5, 10, property_value_new_longlong(newValue)) != 0)
    {
        MI_LOG_ERROR("send_property_changed failed!\n");
    }

#if UART_LOG_ENABLE
    uint32_t    utc;
    memcpy((uint8_t *)&utc, (uint8_t *)&newValue, sizeof(utc));

    data_uart_print("User_Key_Delete: utc %d\r\n", utc);
#endif
}
