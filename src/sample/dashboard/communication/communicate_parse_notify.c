/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#include "board.h"
#include "communicate_parse.h"
#include "communicate_parse_notify.h"
#include "communicate_protocol.h"
#include "communicate_task.h"
#include "app_dashboard_data.h"
#include "trace.h"


/**
* @brief   resolve notify command received from remote APP
* @param   key: L2 key
* @param   pValue: received value pointer
* @param   length: value length
* @retval  error code
*/
void resolve_Notify_command(uint8_t key, uint8_t *pValue, uint16_t length, uint8_t messaye_type)
{
    APP_PRINT_INFO1("resolve_Notify_command KEY is %d", key);
    APP_PRINT_INFO1("resolve_Notify_command length is %d", length);
    APP_PRINT_INFO1("resolve_Notify_command pValue is %s", TRACE_STRING(pValue));
    APP_PRINT_INFO1("resolve_Notify_command pValue is %b", TRACE_BINARY(length, pValue));
    switch (key)
    {
    case KEY_INCOMMING_CALL:

    case KEY_INCOMMING_CALL_ACCEPT:
#if F_APP_HONEY_GUI
    case KEY_INCOMMING_CALL_REFUSE:
        {
            app_dashboard_data_update_phone_status(key, pValue, length);
            break;
        }
    case KEY_INCOMMING_MESSAGE:
        {

            app_dashboard_data_update_message_status(pValue + 1, length, messaye_type);

            break;
        }
#endif
    default:
        break;
    }
}
