/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef MIJIA_BLE_GAP_H
#define MIJIA_BLE_GAP_H

#include "stdint.h"
#include "stdbool.h"

void app_mijia_ble_handle_conn_update(uint8_t conn_id, uint8_t status);
void app_mijia_ble_handle_disconnected(uint8_t conn_id, uint16_t disc_cause);
void app_mijia_ble_handle_connected(uint8_t conn_id);


#endif
