/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#include "stdlib.h"
#include "string.h"
#include "trace.h"
#include "gap_le_types.h"
#include "ble_ext_adv.h"
#include "app_cfg.h"
#include "app_main.h"
#include "app_report.h"
#include "bt_types.h"
#include "app_customer_ble.h"
#include "app_adv_stop_cause.h"
#include "app_ble_gap.h"
#include "gap_conn_le.h"
#include "gap_bond_le.h"
#include "bt_bond_le.h"
#include "ble_conn.h"
#include "app_ble_gap.h"
#include "app_ble_rand_addr_mgr.h"
#include <stdlib.h>
#include "gatt_builtin_services.h"

typedef struct ADV_Q_ELEM  ADV_Q_ELEM;

typedef struct ADV_Q_ELEM
{
    ADV_Q_ELEM *p_next;
    uint8_t handle;                 //
    T_BLE_EXT_ADV_MGR_STATE state; //used in adv_start/stop
    uint8_t adv_data[31]; //ble_ext_adv_mgr_init_adv_params does not copy adv_data, we should preserve one.
    uint32_t adv_data_len;
    uint8_t scan_rsp[31]; //ble_ext_adv_mgr_init_adv_params does not copy adv_data, we should preserve one.
    uint32_t scan_rsp_len;
} ADV_Q_ELEM;


typedef struct
{
    uint8_t adv_handle;
    T_LE_EXT_ADV_LEGACY_ADV_PROPERTY adv_prop;
    uint16_t interval_min;
    uint16_t interval_max;
    T_GAP_LOCAL_ADDR_TYPE own_addr_type;
    uint8_t own_addr[6];
    T_GAP_REMOTE_ADDR_TYPE peer_addr_type;
    uint8_t peer_addr[6];
    uint8_t *adv_data;
    uint16_t adv_data_len;
    uint8_t *scan_rsp;
    uint16_t scan_rsp_len;
} ADV_PARAMS;

typedef struct
{
    uint16_t    cmd_id;
    uint8_t     adv_handle;
    uint8_t     adv_prop;
    uint16_t    interval_min;
    uint16_t    interval_max;
    uint8_t     own_addr_type;
    uint8_t     own_addr[6];
    uint8_t     peer_addr_type;
    uint8_t     peer_addr[6];
    uint16_t    adv_data_len;
    uint8_t     adv_data[];
} __attribute__((packed)) ADV_PARAMS_CMD;


typedef struct
{
    uint16_t    len;
    uint8_t     data[];
} __attribute__((packed)) SCAN_RSP;



static struct
{
    struct
    {
        T_OS_QUEUE q;
    } advs;

} ble =
{
    .advs = {.q = {}}
};


static ADV_Q_ELEM *find_adv_elem_by_hdl(uint8_t handle)
{
    ADV_Q_ELEM *tmp = (ADV_Q_ELEM *)ble.advs.q.p_first;
    for (; tmp != NULL; tmp = tmp->p_next)
    {
        if (tmp->handle == handle)
        {
            return tmp;
        }
    }

    return NULL;
}


static void adv_callback(uint8_t cb_type, void *p_cb_data)
{
    T_BLE_EXT_ADV_CB_DATA cb_data;
    memcpy(&cb_data, p_cb_data, sizeof(T_BLE_EXT_ADV_CB_DATA));
    switch (cb_type)
    {
    case BLE_EXT_ADV_STATE_CHANGE:
        {
            struct
            {
                uint8_t handle;
                uint8_t state;
                uint8_t stop_cause;
            } __attribute__((packed)) rpt = {};

            ADV_Q_ELEM *p_adv_elem = find_adv_elem_by_hdl(cb_data.p_ble_conn_info->adv_handle);
            rpt.handle = cb_data.p_ble_conn_info->adv_handle;

            if (p_adv_elem)
            {
                p_adv_elem->state = cb_data.p_ble_state_change->state;
                rpt.state = p_adv_elem->state;
                if (p_adv_elem->state == BLE_EXT_ADV_MGR_ADV_ENABLED)
                {
                    APP_PRINT_TRACE1("adv_callback: BLE_EXT_ADV_MGR_ADV_ENABLED, adv_handle %d",
                                     cb_data.p_ble_state_change->adv_handle);
                    rpt.stop_cause = 0;
                }
                else if (p_adv_elem->state == BLE_EXT_ADV_MGR_ADV_DISABLED)
                {
                    APP_PRINT_TRACE1("adv_callback: BLE_EXT_ADV_MGR_ADV_DISABLED, adv_handle %d",
                                     cb_data.p_ble_state_change->adv_handle);
                    switch (cb_data.p_ble_state_change->stop_cause)
                    {
                    case BLE_EXT_ADV_STOP_CAUSE_APP: // customer define cause
                        APP_PRINT_TRACE1("adv_callback: BLE_EXT_ADV_STOP_CAUSE_APP app_cause 0x%02x",
                                         cb_data.p_ble_state_change->app_cause);
                        break;

                    case BLE_EXT_ADV_STOP_CAUSE_CONN:
                        APP_PRINT_TRACE0("adv_callback: BLE_EXT_ADV_STOP_CAUSE_CONN");
                        break;

                    case BLE_EXT_ADV_STOP_CAUSE_TIMEOUT:
                        APP_PRINT_TRACE0("adv_callback: BLE_EXT_ADV_STOP_CAUSE_TIMEOUT");
                        break;

                    default:
                        APP_PRINT_TRACE1("adv_callback: stop_cause %d",
                                         cb_data.p_ble_state_change->stop_cause);
                        break;
                    }
                    rpt.stop_cause = cb_data.p_ble_state_change->stop_cause;
                }
                app_report_event(CMD_PATH_UART, EVENT_XM_LE_ADV_STATE, 0, (uint8_t *)&rpt, sizeof(rpt));
            }
        }
        break;

    case BLE_EXT_ADV_SET_CONN_INFO:
        {
            ADV_Q_ELEM *p_adv_elem = find_adv_elem_by_hdl(cb_data.p_ble_conn_info->adv_handle);

            if (p_adv_elem)
            {
                APP_PRINT_TRACE1("adv_callback: BLE_EXT_ADV_SET_CONN_INFO conn_id 0x%x",
                                 cb_data.p_ble_conn_info->conn_id);
                p_adv_elem->state = ble_ext_adv_mgr_get_adv_state(p_adv_elem->handle);
            }
        }
        break;

    default:
        break;
    }
    return;
}

static bool adv_start(uint8_t handle, uint16_t duration_10ms)
{
    ADV_Q_ELEM *p_adv_elem = find_adv_elem_by_hdl(handle);

    if (p_adv_elem)
    {
        if (p_adv_elem->state == BLE_EXT_ADV_MGR_ADV_DISABLED)
        {
            if (ble_ext_adv_mgr_enable(handle, duration_10ms) == GAP_CAUSE_SUCCESS)
            {
                return true;
            }
            else
            {
                return false;
            }
        }
        else
        {
            APP_PRINT_TRACE0("customer_adv_start: Already started");
            return true;
        }
    }
    return false;
}


static bool adv_stop(uint8_t handle, uint8_t app_cause)
{
    if (ble_ext_adv_mgr_disable(handle, app_cause) == GAP_CAUSE_SUCCESS)
    {
        return true;
    }
    else
    {
        return false;
    }
}


static bool adv_data_update(uint8_t handle, uint16_t adv_data_len, uint8_t *p_adv_data)
{
    ADV_Q_ELEM *p_adv_elem = find_adv_elem_by_hdl(handle);

    if (p_adv_data && p_adv_elem)
    {
        memcpy(p_adv_elem->adv_data, p_adv_data, adv_data_len);
        p_adv_elem->adv_data_len = adv_data_len;
    }
    else
    {
        return false;
    }

    if (ble_ext_adv_mgr_set_adv_data(p_adv_elem->handle, p_adv_elem->adv_data_len,
                                     p_adv_elem->adv_data) == GAP_CAUSE_SUCCESS)
    {
        return true;
    }
    else
    {
        return false;
    }
}


static bool scan_rsp_data_update(uint8_t handle, uint16_t scan_rsp_data_len,
                                 uint8_t *p_scan_rsp_data)
{
    ADV_Q_ELEM *p_adv_elem = find_adv_elem_by_hdl(handle);

    if (p_scan_rsp_data && p_adv_elem)
    {
        memcpy(p_adv_elem->scan_rsp, p_scan_rsp_data, scan_rsp_data_len);
        p_adv_elem->scan_rsp_len = scan_rsp_data_len;
    }
    else
    {
        return false;
    }

    if (ble_ext_adv_mgr_set_scan_response_data(p_adv_elem->handle, p_adv_elem->scan_rsp_len,
                                               p_adv_elem->scan_rsp) == GAP_CAUSE_SUCCESS)
    {
        return true;
    }
    else
    {
        return false;
    }
}


static bool change_adv_interval(uint8_t handle, uint16_t adv_interval)
{
    if (ble_ext_adv_mgr_change_adv_interval(handle, adv_interval) == GAP_SUCCESS)
    {
        return true;
    }
    else
    {
        return false;
    }
}


static uint8_t adv_create(ADV_PARAMS *p_params)
{
    ADV_Q_ELEM *p_elem = calloc(1, sizeof(*p_elem));

    if (p_params->adv_data)
    {
        memcpy(p_elem->adv_data, p_params->adv_data, p_params->adv_data_len);
        p_elem->adv_data_len = p_params->adv_data_len;
    }

    if (p_params->scan_rsp)
    {
        memcpy(p_elem->scan_rsp, p_params->scan_rsp, p_params->scan_rsp_len);
        p_elem->scan_rsp_len = p_params->scan_rsp_len;
    }

    p_elem->state = BLE_EXT_ADV_MGR_ADV_DISABLED;

    ble_ext_adv_mgr_init_adv_params(&p_elem->handle, p_params->adv_prop, p_params->interval_min,
                                    p_params->interval_max, p_params->own_addr_type, p_params->peer_addr_type, p_params->peer_addr,
                                    GAP_ADV_FILTER_ANY, p_elem->adv_data_len, p_elem->adv_data,
                                    p_elem->scan_rsp_len, p_elem->scan_rsp, p_params->own_addr);

    APP_PRINT_TRACE2("app_customer_ble adv_create: adv_data %b, le_single_random_addr %s",
                     TRACE_BINARY(sizeof(p_elem->adv_data), p_elem->adv_data),
                     TRACE_BDADDR(app_cfg_nv.le_single_random_addr));

    /* set adv event handle callback*/
    ble_ext_adv_mgr_register_callback(adv_callback, p_elem->handle);

    os_queue_in(&ble.advs.q, p_elem);

    return p_elem->handle;
}


static void adv_param_update(ADV_PARAMS *p_params)
{
    T_GAP_CAUSE ble_ext_adv_mgr_set_adv_param(uint8_t adv_handle,
                                              uint16_t adv_event_prop,
                                              uint32_t primary_adv_interval_min, uint32_t primary_adv_interval_max,
                                              uint8_t primary_adv_channel_map,
                                              T_GAP_LOCAL_ADDR_TYPE own_address_type,
                                              T_GAP_REMOTE_ADDR_TYPE peer_address_type, uint8_t *p_peer_address,
                                              T_GAP_ADV_FILTER_POLICY filter_policy, int8_t tx_power,
                                              T_GAP_PHYS_PRIM_ADV_TYPE primary_adv_phy, uint8_t secondary_adv_max_skip,
                                              T_GAP_PHYS_TYPE secondary_adv_phy, uint8_t adv_sid,
                                              bool scan_req_notification_enable);

    ble_ext_adv_mgr_set_adv_param(p_params->adv_handle,
                                  p_params->adv_prop, p_params->interval_min, p_params->interval_max,
                                  GAP_ADVCHAN_ALL, p_params->own_addr_type, p_params->peer_addr_type,
                                  p_params->peer_addr, GAP_ADV_FILTER_ANY, 127, GAP_PHYS_PRIM_ADV_1M, 0,
                                  GAP_PHYS_1M, 0, false);

    adv_data_update(p_params->adv_handle, p_params->adv_data_len, p_params->adv_data);
    scan_rsp_data_update(p_params->adv_handle, p_params->scan_rsp_len, p_params->scan_rsp);
}


void app_customer_ble_conn_cmpl_rpt(T_APP_LE_LINK *p_link)
{
    struct
    {
        uint8_t state;
        uint8_t app_link_id;
        uint16_t conn_handle;
        uint8_t role;
        uint8_t addr_type;
        uint8_t addr[6];
        uint16_t conn_interval;
        uint16_t conn_latency;
        uint16_t sup_tout;
    } __attribute__((packed)) rpt;

    T_GAP_CONN_INFO conn_info = {};
    rpt.state = LE_LINK_STATE_CONNECTED;
    rpt.app_link_id = p_link->id;
    rpt.conn_handle = p_link->conn_handle;
    if (le_get_conn_info(p_link->conn_id, &conn_info))
    {
        rpt.role = conn_info.role;
        rpt.addr_type = conn_info.remote_bd_type;
        memcpy(rpt.addr, conn_info.remote_bd, 6);
    }
    else
    {
        return;
    }

    le_get_conn_param(GAP_PARAM_CONN_INTERVAL, &rpt.conn_interval, p_link->conn_id);
    le_get_conn_param(GAP_PARAM_CONN_LATENCY, &rpt.conn_latency, p_link->conn_id);
    le_get_conn_param(GAP_PARAM_CONN_TIMEOUT, &rpt.sup_tout, p_link->conn_id);

    app_report_event(CMD_PATH_UART, EVENT_XM_LE_CON_STATE, 0, (uint8_t *)&rpt, sizeof(rpt));

    gcss_handle_le_connected(p_link->conn_handle);
}


void app_customer_ble_conn_update_rpt(T_APP_LE_LINK *p_link, uint8_t res)
{
    struct
    {
        uint8_t app_link_id;
        uint8_t update_res;
        uint16_t conn_interval;
        uint16_t conn_latency;
        uint16_t sup_tout;
    } __attribute__((packed)) rpt;

    rpt.app_link_id = p_link->id;
    uint8_t conn_id = p_link->conn_id;

    le_get_conn_param(GAP_PARAM_CONN_INTERVAL, &rpt.conn_interval, conn_id);
    le_get_conn_param(GAP_PARAM_CONN_LATENCY, &rpt.conn_latency, conn_id);
    le_get_conn_param(GAP_PARAM_CONN_TIMEOUT, &rpt.sup_tout, conn_id);
    rpt.update_res = res;
    app_report_event(CMD_PATH_UART, EVENT_XM_LE_CON_PARAM, 0, (uint8_t *)&rpt, sizeof(rpt));
}

bool app_customer_ble_mtu_rpt(uint8_t app_link_id)
{
    if (app_db.le_link[app_link_id].state == LE_LINK_STATE_CONNECTED)
    {
        struct
        {
            uint8_t app_link_id;
            uint16_t mtu;
        } __attribute__((packed)) rpt;

        rpt.app_link_id = app_link_id;

        enum hdr_sz {att_hdr_sz = 3};
        rpt.mtu = app_db.le_link[app_link_id].mtu_size - att_hdr_sz;

        app_report_event(CMD_PATH_UART, EVENT_XM_LE_ATT_MTU, 0, (uint8_t *)&rpt, sizeof(rpt));
        return true;
    }

    return false;
}

bool app_customer_ble_bond_cfm_rpt(uint8_t app_link_id)
{
    struct
    {
        uint8_t app_link_id;
        uint32_t display_val;
    } __attribute__((packed)) rpt;

    rpt.app_link_id = app_link_id;
    le_bond_get_display_key(app_db.le_link[app_link_id].conn_id, &rpt.display_val);
    APP_PRINT_INFO1("GAP_MSG_LE_BOND_USER_CONFIRMATION display_value = %d", rpt.display_val);
    app_report_event(CMD_PATH_UART, EVENT_XM_LE_USER_CONFIRMATION_REQ, 0, (uint8_t *)&rpt, sizeof(rpt));

    return true;
}


void app_customer_ble_pair_status_rpt(uint8_t app_link_id, uint16_t cause, uint8_t *resolved_addr)
{
    struct
    {
        uint8_t  app_link_id;
        uint16_t cause;
        uint8_t  addr[6];
    } __attribute__((packed)) rpt;

    rpt.app_link_id = app_link_id;
    rpt.cause = cause;
    if (cause == GAP_SUCCESS)
    {
        memcpy(rpt.addr, resolved_addr, 6);
    }
    else
    {
        return;
    }
    app_report_event(CMD_PATH_UART, EVENT_LE_PAIR_STATUS, 0, (uint8_t *)&rpt, sizeof(rpt));
}


void app_customer_ble_rand_addr_rpt(uint8_t rand_addr[6])
{
    APP_PRINT_TRACE1("app_customer_ble_rand_addr_rpt: rand_addr %s", TRACE_BDADDR(rand_addr));

    app_report_event(CMD_PATH_UART, EVENT_XM_LE_ADDR, 0, rand_addr, 6);
}

void app_customer_ble_link_key_rpt(uint8_t app_link_id, T_GAP_REMOTE_ADDR_TYPE addr_type,
                                   uint8_t addr[6])
{
    T_LE_BOND_ENTRY *p_entry = NULL;

    struct
    {
        uint8_t  app_link_id;
        uint8_t  addr_type;
        uint8_t  addr[6];
        uint8_t  ltk_len;
        uint8_t  ltk[16];
    } __attribute__((packed)) rpt;

    rpt.app_link_id = app_link_id;
    rpt.addr_type = addr_type;
    memcpy(rpt.addr, addr, 6);

    uint8_t local_bd_addr[6] = {0};
    uint8_t local_bd_type = LE_BOND_LOCAL_ADDRESS_ANY;
    extern bool le_get_conn_local_addr(uint16_t conn_handle, uint8_t *bd_addr, uint8_t *bd_type);
    le_get_conn_local_addr(app_db.le_link[app_link_id].conn_handle, local_bd_addr, &local_bd_type);
    p_entry = bt_le_find_key_entry(addr, addr_type, local_bd_addr, local_bd_type);
    bool ret = bt_le_get_dev_ltk(p_entry, false, &rpt.ltk_len, rpt.ltk);

    APP_PRINT_TRACE6("app_customer_ble_link_key_rpt: p_entry %p, ret %d, addr_type %d, addr %s, link_key_len %d, link_key %b",
                     p_entry, ret, addr_type, TRACE_BDADDR(rpt.addr), rpt.ltk_len,
                     TRACE_BINARY(rpt.ltk_len, rpt.ltk));

    app_report_event(CMD_PATH_UART, EVENT_XM_LE_LINK_KEY, 0, (uint8_t *)&rpt, sizeof(rpt));
}

void app_customer_ble_set_data_len_rpt(T_LE_DATA_LEN_CHANGE_INFO *p_info)
{
    struct
    {
        uint8_t   app_link_id;
        uint16_t  max_tx_octets;
        uint16_t  max_tx_time;
        uint16_t  max_rx_octets;
        uint16_t  max_rx_time;
    } __attribute__((packed)) rpt;

    T_APP_LE_LINK *p_link = app_find_le_link_by_conn_id(p_info->conn_id);

    rpt.app_link_id = p_link->id;
    rpt.max_tx_octets = p_info->max_tx_octets;
    rpt.max_tx_time = p_info->max_tx_time;
    rpt.max_rx_octets = p_info->max_rx_octets;
    rpt.max_rx_time = p_info->max_rx_time;

    APP_PRINT_TRACE5("app_customer_ble_set_data_len_rpt: app_link_id %d, max_tx_octets %d, max_tx_time %d, max_rx_octets %d, max_rx_time %d",
                     rpt.app_link_id, rpt.max_tx_octets, rpt.max_tx_time, rpt.max_rx_octets, rpt.max_rx_time);

    app_report_event(CMD_PATH_UART, EVENT_LE_SET_DATA_LEN, 0, (uint8_t *)&rpt, sizeof(rpt));
}

void app_customer_ble_phy_upd_rpt(T_LE_PHY_UPDATE_INFO *p_info)
{
    struct
    {
        uint8_t   app_link_id;
        uint8_t  tx_phy;
        uint8_t  rx_phy;
    } __attribute__((packed)) rpt;

    T_APP_LE_LINK *p_link = app_find_le_link_by_conn_id(p_info->conn_id);

    rpt.app_link_id = p_link->id;
    rpt.tx_phy = p_info->tx_phy;
    rpt.rx_phy = p_info->rx_phy;

    APP_PRINT_TRACE3("app_customer_ble_phy_upd_rpt: app_link_id %d, tx_phy %d, rx_phy %d",
                     rpt.app_link_id, rpt.tx_phy, rpt.rx_phy);

    app_report_event(CMD_PATH_UART, EVENT_LE_PHY_UPD, 0, (uint8_t *)&rpt, sizeof(rpt));
}

void app_customer_ble_scan_info_rpt(T_LE_EXT_ADV_REPORT_INFO *p_info)
{
    /** @brief  Information of le extended advertising report. */
    struct
    {
        uint16_t        event_type;
        uint8_t         addr_type;
        uint8_t         bd_addr[6];
        int8_t          rssi;
        uint8_t         data_len;
        uint8_t         data[]; //max 229 bytes
    }* rpt = NULL;

    uint16_t rpt_len = sizeof(*rpt) + p_info->data_len;
    rpt = malloc(rpt_len);
    if (rpt)
    {
        rpt->event_type = p_info->event_type;
        rpt->addr_type = p_info->addr_type;
        memcpy(rpt->bd_addr, p_info->bd_addr, 6);
        rpt->rssi = p_info->rssi;
        rpt->data_len = p_info->data_len;
        memcpy(rpt->data, p_info->p_data, rpt->data_len);
        app_report_event(CMD_PATH_UART, EVENT_LE_SCAN_INFO, 0, (uint8_t *)rpt, rpt_len);
        APP_PRINT_TRACE5("app_customer_ble_scan_info_rpt: event_type %d, addr_type %d, bd_addr %s, rssi %d, data_len %d",
                         rpt->event_type, rpt->addr_type, TRACE_BDADDR(rpt->bd_addr), rpt->rssi, rpt->data_len);
        free(rpt);
    }
}


void app_customer_ble_ignore_slave_latency(T_LE_DISABLE_SLAVE_LATENCY_RSP *rsp)
{
    enum PARAM_POS
    {
        RES_POS     = 0,
        END_POS     = RES_POS + 1,
    };

    struct
    {
        uint8_t   res;
    } __attribute__((packed)) rpt;

    rpt.res = (rsp->cause == HCI_SUCCESS);
    APP_PRINT_TRACE1("app_customer_ble_ignore_slave_latency: cause %d", rsp->cause);
    app_report_event(CMD_PATH_UART, EVENT_LE_IGNORE_SLAVE_LATENCY, 0, (uint8_t *)&rpt, sizeof(rpt));
}


void app_customer_ble_handle_cmd(uint8_t app_idx, T_CMD_PATH cmd_path, uint8_t *cmd_ptr,
                                 uint16_t cmd_len, uint8_t *ack_pkt)
{
    uint16_t cmd_id = (uint16_t)(cmd_ptr[0] | (cmd_ptr[1] << 8));

    APP_PRINT_INFO2("app_customer_ble_handle_cmd: cmd_id 0x%04x, cmd_len %d", cmd_id, cmd_len);

    switch (cmd_id)
    {
    case CMD_XM_LE_START_ADVERTISING:
        {

            struct
            {
                uint16_t cmd_id;
                uint8_t   handle;
                uint16_t duration;
            } __attribute__((packed)) *cmd = (__typeof__(cmd))cmd_ptr;


            APP_PRINT_TRACE2("app_customer_ble_handle_cmd: handle 0x%02x, duration %x", cmd->handle,
                             cmd->duration);

            if (app_db.device_state != APP_DEVICE_STATE_OFF)
            {
                if (adv_start(cmd->handle, cmd->duration * 100) == false)
                {
                    ack_pkt[2] = CMD_SET_STATUS_PROCESS_FAIL;
                }
            }
            else
            {
                ack_pkt[2] = CMD_SET_STATUS_DISALLOW;
            }

            app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);
        }

        break;

    case CMD_XM_LE_STOP_ADVERTISING:
        {
            struct
            {
                uint16_t cmd_id;
                uint8_t   handle;
            } __attribute__((packed)) *cmd = (__typeof__(cmd))cmd_ptr;

            if (adv_stop(cmd->handle, APP_STOP_ADV_CAUSE_CONSOLE_UART) == false)
            {
                ack_pkt[2] = CMD_SET_STATUS_PROCESS_FAIL;
            }

            app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);

        }
        break;

    case CMD_XM_LE_DISC:
        {
            struct
            {
                uint16_t cmd_id;
                uint8_t app_link_id;
            } __attribute__((packed)) *cmd = (__typeof__(cmd))cmd_ptr;

#define ALL_LINK_ID     (0xff)

            if (cmd->app_link_id == ALL_LINK_ID)
            {
                app_ble_gap_disconnect_all(LE_LOCAL_DISC_CAUSE_CONSOLE_UART);
            }
            else
            {
                app_ble_gap_disconnect(&app_db.le_link[cmd->app_link_id], LE_LOCAL_DISC_CAUSE_CONSOLE_UART);
            }

            app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);
        }
        break;

    case CMD_XM_LE_CONN_PARAM_UPDATE:
        {
            struct
            {
                uint16_t cmd_id;
                uint8_t app_link_id;
                uint16_t conn_interval_min;
                uint16_t conn_interval_max;
                uint16_t conn_latency;
                uint16_t conn_supervision_timeout;
            } __attribute__((packed)) *cmd = (__typeof__(cmd))cmd_ptr;

            if (ble_set_prefer_conn_param(app_db.le_link[cmd->app_link_id].conn_id, cmd->conn_interval_min,
                                          cmd->conn_interval_max,
                                          cmd->conn_latency, cmd->conn_supervision_timeout) == false)
            {
                ack_pkt[2] = CMD_SET_STATUS_PROCESS_FAIL;
            }

            APP_PRINT_TRACE5("app_customer_ble_handle_cmd: app_link_id %d, conn_interval_min %d, conn_interval_max %d, "
                             "conn_latency %d, conn_supervision_timeout %d", cmd->app_link_id, cmd->conn_interval_min,
                             cmd->conn_interval_max, cmd->conn_latency, cmd->conn_supervision_timeout);

            gaps_set_peripheral_preferred_conn_param(cmd->conn_interval_min, cmd->conn_interval_max,
                                                     cmd->conn_latency, cmd->conn_supervision_timeout);

            app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);
        }
        break;

    case CMD_XM_LE_ADV_DATA_UPDATE:
        {
            struct
            {
                uint16_t    cmd_id;
                uint8_t     handle;
                uint16_t    adv_data_len;
                uint8_t    adv_data[];
            } __attribute__((packed)) *cmd = (__typeof__(cmd))cmd_ptr;

            APP_PRINT_TRACE3("app_customer_ble_handle_cmd: handle %d, adv_data_len %d, adv_data %b",
                             cmd->handle, cmd->adv_data_len, TRACE_BINARY(cmd->adv_data_len, cmd->adv_data));

            if (cmd->adv_data_len <= 31)
            {
                if (adv_data_update(cmd->handle, cmd->adv_data_len, cmd->adv_data) != true)
                {
                    ack_pkt[2] = CMD_SET_STATUS_PROCESS_FAIL;
                }
            }
            else
            {
                ack_pkt[2] = CMD_SET_STATUS_PARAMETER_ERROR;
            }

            app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);
        }
        break;

    case CMD_XM_LE_SCAN_RSP_DATA_UPDATE:
        {
            struct
            {
                uint16_t    cmd_id;
                uint8_t     handle;
                uint16_t    scan_rsp_len;
                uint8_t     scan_rsp[];
            } __attribute__((packed)) *cmd = (__typeof__(cmd))cmd_ptr;

            APP_PRINT_TRACE3("app_customer_ble_handle_cmd: handle %d, scan_rsp_len %d, scan_rsp %b",
                             cmd->handle, cmd->scan_rsp_len, TRACE_BINARY(cmd->scan_rsp_len, cmd->scan_rsp));

            if (cmd->scan_rsp_len <= 31)
            {
                if (scan_rsp_data_update(cmd->handle, cmd->scan_rsp_len, cmd->scan_rsp) != true)
                {
                    ack_pkt[2] = CMD_SET_STATUS_PROCESS_FAIL;
                }
            }
            else
            {
                ack_pkt[2] = CMD_SET_STATUS_PARAMETER_ERROR;
            }

            app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);
        }

        break;

    case CMD_XM_LE_ADV_INTVAL_UPDATE:
        {
            struct
            {
                uint16_t    cmd_id;
                uint8_t     handle;
                uint16_t    adv_interval;
            } __attribute__((packed)) *cmd = (__typeof__(cmd))cmd_ptr;

            APP_PRINT_TRACE2("app_customer_ble_handle_cmd: handle %d, adv_interval %d",
                             cmd->handle, cmd->adv_interval);

            /*invalid adv interval between 20ms ~ 10.25s*/
            if (cmd->adv_interval >= 0x20 && cmd->adv_interval <= 0x4000)
            {
                if (change_adv_interval(cmd->handle, cmd->adv_interval) != true)
                {
                    ack_pkt[2] = CMD_SET_STATUS_PROCESS_FAIL;
                }
            }
            else
            {
                ack_pkt[2] = CMD_SET_STATUS_PARAMETER_ERROR;
            }

            app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);
        }

        break;

    case CMD_XM_LE_ATT_GET_MTU:
        {
            struct
            {
                uint16_t cmd_id;
                uint8_t  app_link_id;
            } __attribute__((packed)) *cmd = (__typeof__(cmd))cmd_ptr;

            if (app_customer_ble_mtu_rpt(cmd->app_link_id) == true)
            {

            }
            else
            {
                ack_pkt[2] = CMD_SET_STATUS_PARAMETER_ERROR;
                app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);
            }
        }
        break;

    case CMD_XM_LE_GET_ADDR:
        {
            app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);

            uint8_t random_addr[6] = {0};
            app_ble_rand_addr_get(random_addr);
            app_report_event(cmd_path, EVENT_XM_LE_ADDR, app_idx, random_addr, sizeof(random_addr));

        }
        break;

    case CMD_XM_LE_USER_CFM_REQ:
        {
            app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);

            struct
            {
                uint16_t cmd_id;
                uint8_t  app_link_id;
                uint8_t  cfm;
            } __attribute__((packed)) *cmd = (__typeof__(cmd))cmd_ptr;

            if (cmd->cfm == 0x00)
            {
                le_bond_user_confirm(cmd->app_link_id, GAP_CFM_CAUSE_REJECT);
            }
            else if (cmd->cfm == 0x01)
            {
                le_bond_user_confirm(cmd->app_link_id, GAP_CFM_CAUSE_ACCEPT);
            }

            APP_PRINT_INFO2("app_customer_ble_handle_cmd: app_link_id %d, cfm 0x%x", cmd->app_link_id,
                            cmd->cfm);
        }
        break;

    case CMD_XM_LE_BOND_DEL:
        {
            app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);

            struct
            {
                uint16_t cmd_id;
                uint8_t  addr_type;
                uint8_t  addr[6];
            } __attribute__((packed)) *cmd = (__typeof__(cmd))cmd_ptr;

            APP_PRINT_TRACE2("app_customer_ble_handle_cmd: addr type %d, addr %s", cmd->addr_type,
                             TRACE_BDADDR(cmd->addr));
            T_LE_BOND_ENTRY *p_entry = bt_le_find_key_entry(cmd->addr, (T_GAP_REMOTE_ADDR_TYPE)cmd->addr_type,
                                                            NULL, LE_BOND_LOCAL_ADDRESS_ANY);
            bt_le_delete_bond(p_entry);
        }
        break;

    case CMD_XM_LE_BOND_DEL_ALL:
        {
            app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);
            bt_le_clear_all_keys();
        }
        break;

    case CMD_XM_LE_ADV_CREATE:
        {
            app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);

            ADV_PARAMS_CMD *cmd = (__typeof__(cmd))cmd_ptr;
            SCAN_RSP *scan_rsp = (__typeof__(scan_rsp))&cmd->adv_data[cmd->adv_data_len];

            ADV_PARAMS params = {};
            params.adv_prop = (T_LE_EXT_ADV_LEGACY_ADV_PROPERTY)cmd->adv_prop;
            params.interval_min = cmd->interval_min;
            params.interval_max = cmd->interval_max;
            params.own_addr_type = (T_GAP_LOCAL_ADDR_TYPE)cmd->own_addr_type;
            params.peer_addr_type = (T_GAP_REMOTE_ADDR_TYPE)cmd->peer_addr_type;
            memcpy(params.own_addr, cmd->own_addr, 6);
            memcpy(params.peer_addr, cmd->peer_addr, 6);
            params.adv_data_len = cmd->adv_data_len;
            params.adv_data = cmd->adv_data;
            params.scan_rsp_len = scan_rsp->len;
            params.scan_rsp = scan_rsp->data;

            params.adv_handle = adv_create(&params);

            APP_PRINT_TRACE4("app_customer_ble_handle_cmd: adv_data_len %d, adv_data %b, scan_rsp_len %d, scan_rsp %b",
                             params.adv_data_len, TRACE_BINARY(params.adv_data_len, params.adv_data), params.scan_rsp_len,
                             TRACE_BINARY(params.scan_rsp_len, params.scan_rsp));

            APP_PRINT_TRACE8("app_customer_ble_handle_cmd: adv_handle %d, adv_prop 0x%02x, interval_min 0x%x"
                             "interval_max 0x%x, own_addr_type 0x%x, peer_addr_type 0x%x, own_addr %s, peer_addr %s",
                             params.adv_handle, params.adv_prop, params.interval_min, params.interval_max, params.own_addr_type,
                             params.peer_addr_type, TRACE_BDADDR(params.own_addr), TRACE_BDADDR(params.peer_addr));

            app_report_event(cmd_path, EVENT_XM_LE_ADV_CREATED, app_idx, &params.adv_handle,
                             sizeof(params.adv_handle));
        }
        break;

    case CMD_XM_LE_ADV_PARAM_UPD:
        {
            app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);


            ADV_PARAMS_CMD *cmd = (__typeof__(cmd))cmd_ptr;

            SCAN_RSP *scan_rsp = (__typeof__(scan_rsp))&cmd->adv_data[cmd->adv_data_len];

            ADV_PARAMS params = {};
            params.adv_handle = cmd->adv_handle;
            params.adv_prop = (T_LE_EXT_ADV_LEGACY_ADV_PROPERTY)cmd->adv_prop;
            params.interval_min = cmd->interval_min;
            params.interval_max = cmd->interval_max;
            params.own_addr_type = (T_GAP_LOCAL_ADDR_TYPE)cmd->own_addr_type;
            params.peer_addr_type = (T_GAP_REMOTE_ADDR_TYPE)cmd->peer_addr_type;
            memcpy(params.own_addr, cmd->own_addr, 6);
            memcpy(params.peer_addr, cmd->peer_addr, 6);
            params.adv_data_len = cmd->adv_data_len;
            params.adv_data = cmd->adv_data;

            params.scan_rsp_len = scan_rsp->len;
            params.scan_rsp = scan_rsp->data;

            adv_param_update(&params);

            APP_PRINT_TRACE4("app_customer_ble_handle_cmd: adv_data_len %d, adv_data %b, scan_rsp_len %d, scan_rsp %b",
                             params.adv_data_len, TRACE_BINARY(params.adv_data_len, params.adv_data), params.scan_rsp_len,
                             TRACE_BINARY(params.scan_rsp_len, params.scan_rsp));

            APP_PRINT_TRACE8("app_customer_ble_handle_cmd: adv_handle %d, adv_prop 0x%02x, interval_min 0x%x"
                             "interval_max 0x%x, own_addr_type 0x%x, peer_addr_type 0x%x, own_addr %s, peer_addr %s",
                             params.adv_handle, params.adv_prop, params.interval_min, params.interval_max, params.own_addr_type,
                             params.peer_addr_type, TRACE_BDADDR(params.own_addr), TRACE_BDADDR(params.peer_addr));
        }
        break;

    case CMD_XM_LE_GET_PHY:
        {
            struct
            {
                uint16_t cmd_id;
                uint8_t  app_link_id;
            } __attribute__((packed)) *cmd = (__typeof__(cmd))cmd_ptr;

            struct
            {
                uint8_t app_link_id;
                uint8_t rx_phy; // T_GAP_PHYS_TYPE
                uint8_t tx_phy;
            } __attribute__((packed)) rpt = {};

            rpt.app_link_id = cmd->app_link_id;
            le_get_conn_param(GAP_PARAM_CONN_RX_PHY_TYPE, &rpt.rx_phy, app_db.le_link[rpt.app_link_id].conn_id);
            le_get_conn_param(GAP_PARAM_CONN_TX_PHY_TYPE, &rpt.tx_phy, app_db.le_link[rpt.app_link_id].conn_id);
            APP_PRINT_TRACE3("app_customer_ble_handle_cmd: app_link_id %d, rx_phy 0x%x, tx_phy 0x%x",
                             rpt.app_link_id, rpt.rx_phy, rpt.tx_phy);

            app_report_event(cmd_path, EVENT_XM_GET_PHY, app_idx, (uint8_t *)&rpt,
                             sizeof(rpt));
        }
        break;

    default:
        break;
    }
}


void app_customer_ble_set_key_distribution(void)
{
    //Distribution of keys
#define SMP_DIST_ENC_KEY        0x01/*distribute LTK*/
#define SMP_DIST_ID_KEY         0x02/*distribute IRK*/
#define SMP_DIST_SIGN_KEY       0x04/*distribute CSRK*/
#define SMP_DIST_LINK_KEY       0x08/*distribute link key*/

    uint8_t init_key = SMP_DIST_ENC_KEY | SMP_DIST_ID_KEY;
    uint8_t repsonse_key = SMP_DIST_ENC_KEY;
    extern void btif_le_cfg_sc_enc_key_flag(bool clear);
    btif_le_cfg_sc_enc_key_flag(false);
    le_bond_cfg_local_key_distribute(init_key, repsonse_key);
}


void app_customer_ble_init(void)
{
    os_queue_init(&ble.advs.q);
}


