/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef _APP_BLUETALKIE_H_
#define _APP_BLUETALKIE_H_


#ifdef __cplusplus
extern "C" {
#endif
/*============================================================================*
  *                           Header Files
  *============================================================================*/

#include <stdint.h>
#include <stdbool.h>
#include "app_cmd.h"
#include "app_main.h"

bool app_bluetalkie_is_internal_event(uint16_t event_id);
void app_bluetalkie_release(uint8_t link_id);
void app_bluetalkie_handle_cmd(uint8_t app_idx, uint8_t cmd_path, uint8_t *cmd_ptr,
                               uint16_t cmd_len, uint8_t *ack_pkt);


#ifdef __cplusplus
}
#endif

#endif //_APP_BLUETALKIE_H_
