/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef _COMMUNICATE_TASK_H_
#define _COMMUNICATE_TASK_H_

#include "app_msg.h"
#include "stdbool.h"
#include <communicate_protocol.h>
#include "board.h"
typedef void (* pfunc)(void);
/**
 * @brief  Initialize App task
 * @return void
 */


int communicate_task_init(void);
bool send_msg_to_communicatetask(T_IO_MSG *p_msg);
bool cb_send_to_queue(pfunc func);
uint16_t communicate_get_conn_handle(void);
uint16_t communicate_get_cid(void);
#if USE_HRS_MASTER
bool cb_l1receive_to_queue(void *buf);
#endif
#endif
