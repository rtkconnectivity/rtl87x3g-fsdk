/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef _APP_CUSTOMER_BLE_H_
#define _APP_CUSTOMER_BLE_H_

#include "stdint.h"
#include "stdbool.h"
#include "app_link_util_cs.h"
#include "app_cmd.h"
#include "gap_callback_le.h"

void app_customer_ble_init(void);

void app_customer_ble_handle_cmd(uint8_t app_idx, T_CMD_PATH cmd_path, uint8_t *cmd_ptr,
                                 uint16_t cmd_len, uint8_t *ack_pkt);

void app_customer_ble_conn_cmpl_rpt(T_APP_LE_LINK *p_link);

bool app_customer_ble_mtu_rpt(uint8_t app_link_id);

bool app_customer_ble_bond_cfm_rpt(uint8_t app_link_id);

void app_customer_ble_conn_update_rpt(T_APP_LE_LINK *p_link, uint8_t res);

void app_customer_ble_pair_status_rpt(uint8_t app_link_id, uint16_t cause, uint8_t *resolved_addr);

void app_customer_gen_scan_rsp(void);

void app_customer_ble_rand_addr_rpt(uint8_t rand_addr[6]);

void app_customer_ble_set_data_len_rpt(T_LE_DATA_LEN_CHANGE_INFO *p_info);

void app_customer_ble_link_key_rpt(uint8_t app_link_id, T_GAP_REMOTE_ADDR_TYPE addr_type,
                                   uint8_t addr[6]);

void app_customer_ble_phy_upd_rpt(T_LE_PHY_UPDATE_INFO *p_info);

void app_customer_ble_ignore_slave_latency(T_LE_DISABLE_SLAVE_LATENCY_RSP *rsp);

void app_customer_ble_scan_info_rpt(T_LE_EXT_ADV_REPORT_INFO *p_info);

void app_customer_ble_set_key_distribution(void);

void app_customer_ble_init(void);
#endif

