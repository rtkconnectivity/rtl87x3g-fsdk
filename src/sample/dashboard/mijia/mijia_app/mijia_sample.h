/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef MIJIA_SAMPLE_H
#define MIJIA_SAMPLE_H

#include "stdint.h"
#include "stdbool.h"

void user_app_init(void);
void user_app_main_thread(void);
void app_mijia_sample_handle_action(uint8_t action);
void mijia_sampe_rtc_init(void);
bool get_is_fisrt_recvd(void);
void set_is_fisrt_recvd(bool state);
void app_mijia_sample_handle_cmd(uint8_t app_idx, uint8_t cmd_path, uint8_t *cmd_ptr,
                                 uint16_t cmd_len, uint8_t *ack_pkt);

#endif
