/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */
#ifndef __LOOP_QUEUE_H
#define __LOOP_QUEUE_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdbool.h>
#include <stdint.h>

/* Defines ------------------------------------------------------------------*/
#define LOOP_QUEUE_BUF_SIZE_MAX     512

/* Globals ------------------------------------------------------------------*/
typedef struct
{
    uint8_t     buf[LOOP_QUEUE_BUF_SIZE_MAX];
    uint16_t    data_size;  /**< in queue data size*/
    uint16_t    in_index;   /**< index of in queue */
    uint16_t    out_index;  /**< index of out queue */
} LoopQueue_TypeDef;

extern LoopQueue_TypeDef ISO7816_RX_Queue;

void loop_queue_init(LoopQueue_TypeDef *pDataPacket);
bool loop_queue_is_full(LoopQueue_TypeDef *pDataPacket);
bool loop_queue_is_empty(LoopQueue_TypeDef *pDataPacket);
bool loop_queue_data_out(uint8_t *pBuf, uint16_t *pDataLen);

#ifdef __cplusplus
}
#endif

#endif

