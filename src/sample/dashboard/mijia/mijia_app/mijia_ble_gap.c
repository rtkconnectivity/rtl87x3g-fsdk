/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if (CONFIG_REALTEK_APP_DASHBOARD_WITH_MIJIA_SUPPORT == 1)
#include <string.h>
#include "stdlib.h"
#include "mijia_ble_gap.h"
#include "trace.h"
#include "bt_types.h"
#include "mible_type.h"
#include "rtk_common.h"
#include "gap_conn_le.h"
#include "mible_api.h"

void app_mijia_ble_handle_conn_update(uint8_t conn_id, uint8_t status)
{
    if (conn_id == mible_gap_get_mijia_conn_id() && status == GAP_CONN_PARAM_UPDATE_STATUS_SUCCESS)
    {
        APP_PRINT_INFO0("app_mijia_ble_handle_conn_update");
        mible_gap_evt_param_t param;
        memset(&param, 0, sizeof(param));
        uint16_t conn_interval;
        uint16_t conn_slave_latency;
        uint16_t conn_supervision_timeout;

        le_get_conn_param(GAP_PARAM_CONN_INTERVAL, &conn_interval, conn_id);
        le_get_conn_param(GAP_PARAM_CONN_LATENCY, &conn_slave_latency, conn_id);
        le_get_conn_param(GAP_PARAM_CONN_TIMEOUT, &conn_supervision_timeout, conn_id);

        param.conn_handle = le_get_conn_handle(conn_id);
        param.update_conn.conn_param.min_conn_interval = conn_interval;
        param.update_conn.conn_param.max_conn_interval = conn_interval;
        param.update_conn.conn_param.slave_latency = conn_slave_latency;
        param.update_conn.conn_param.conn_sup_timeout = conn_supervision_timeout;
        mible_gap_event_callback(MIBLE_GAP_EVT_CONN_PARAM_UPDATED, &param);
    }
}

void app_mijia_ble_handle_disconnected(uint8_t conn_id, uint16_t disc_cause)
{
    if (conn_id == mible_gap_get_mijia_conn_id())
    {
        APP_PRINT_INFO0("app_mijia_ble_handle_disconnected");

        mible_gap_evt_param_t param;
        memset(&param, 0, sizeof(param));
        param.conn_handle = le_get_conn_handle(conn_id);
        if ((disc_cause != (HCI_ERR | HCI_ERR_REMOTE_USER_TERMINATE)) &&
            (disc_cause != (HCI_ERR | HCI_ERR_LOCAL_HOST_TERMINATE)))
        {
            APP_PRINT_ERROR1("app_mijia_ble_handle_disconnected: connection lost cause 0x%x",
                             disc_cause);
        }

        if (disc_cause == (HCI_ERR | HCI_ERR_CONN_TIMEOUT))
        {
            param.disconnect.reason = CONNECTION_TIMEOUT;
        }
        else if (disc_cause == (HCI_ERR | HCI_ERR_REMOTE_USER_TERMINATE))
        {
            param.disconnect.reason = REMOTE_USER_TERMINATED;
        }
        else if (disc_cause == (HCI_ERR | HCI_ERR_LOCAL_HOST_TERMINATE))
        {
            param.disconnect.reason = LOCAL_HOST_TERMINATED;
        }


        mible_gap_event_callback(MIBLE_GAP_EVT_DISCONNECT, &param);
        mible_gap_reset_mijia_conn_id();
    }
}

void app_mijia_ble_handle_connected(uint8_t conn_id)
{
    if (conn_id == mible_gap_get_mijia_conn_id())
    {
        APP_PRINT_INFO0("app_mijia_ble_handle_connected");
        mible_gap_evt_param_t param;
        memset(&param, 0, sizeof(param));

        T_GAP_CONN_INFO conn_info;
        uint16_t conn_interval;
        uint16_t conn_latency;
        uint16_t conn_supervision_timeout;
        uint8_t  remote_bd[6];
        T_GAP_REMOTE_ADDR_TYPE remote_bd_type;

        le_get_conn_info(conn_id, &conn_info);
        le_get_conn_param(GAP_PARAM_CONN_INTERVAL, &conn_interval, conn_id);
        le_get_conn_param(GAP_PARAM_CONN_LATENCY, &conn_latency, conn_id);
        le_get_conn_param(GAP_PARAM_CONN_TIMEOUT, &conn_supervision_timeout, conn_id);
        le_get_conn_addr(conn_id, remote_bd, (uint8_t *)&remote_bd_type);

        param.conn_handle = le_get_conn_handle(conn_id);
        memcpy(param.connect.peer_addr, remote_bd, GAP_BD_ADDR_LEN);
        param.connect.type = (mible_addr_type_t)remote_bd_type;
        param.connect.role = conn_info.role == GAP_LINK_ROLE_SLAVE ? MIBLE_GAP_PERIPHERAL :
                             MIBLE_GAP_CENTRAL; // TODO:
        param.connect.conn_param.min_conn_interval = conn_interval;
        param.connect.conn_param.max_conn_interval = conn_interval;
        param.connect.conn_param.slave_latency = conn_latency;
        param.connect.conn_param.conn_sup_timeout = conn_supervision_timeout;
        mible_gap_event_callback(MIBLE_GAP_EVT_CONNECTED, &param);
    }
}


#endif
