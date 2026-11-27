/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

/* Includes ------------------------------------------------------------------*/
#include <string.h>
#include "loop_queue.h"
#include "os_sync.h"
#include "trace.h"
/* Globals ------------------------------------------------------------------*/
LoopQueue_TypeDef ISO7816_RX_Queue;

/* Functions ------------------------------------------------------------------*/

void loop_queue_init(LoopQueue_TypeDef *pLoopQueue)
{
    pLoopQueue->data_size = 0;
    pLoopQueue->in_index  = 0;     /**< index of in queue */
    pLoopQueue->out_index = 0;     /**< index of out queue */
}

bool loop_queue_is_full(LoopQueue_TypeDef *pLoopQueue)
{
    if ((pLoopQueue->data_size) >= (LOOP_QUEUE_BUF_SIZE_MAX))
    {
        loop_queue_init(pLoopQueue);
        IO_PRINT_INFO0("loop_queue_is_full: RX_Queue data_size >= 512");
        return true;
    }
    return false;
}

bool loop_queue_is_empty(LoopQueue_TypeDef *pLoopQueue)
{
    return pLoopQueue->data_size == 0;
}

bool loop_queue_data_out(uint8_t *pBuf, uint16_t *pDataLen)
{
    bool result = false;
    uint32_t data_len = ISO7816_RX_Queue.data_size;
    if (data_len > 0)
    {
        *pDataLen = data_len;
//        IO_PRINT_INFO2("loop_queue_data_out: data_len %d, out_index 0x%x", data_len, ISO7816_RX_Queue.out_index);
        ISO7816_RX_Queue.out_index &= (LOOP_QUEUE_BUF_SIZE_MAX - 1);
        if ((ISO7816_RX_Queue.out_index + data_len) <= LOOP_QUEUE_BUF_SIZE_MAX)
        {
            memcpy(pBuf, &ISO7816_RX_Queue.buf[ISO7816_RX_Queue.out_index], data_len);
            ISO7816_RX_Queue.out_index += data_len;
        }
        else
        {
            uint16_t remain_len = LOOP_QUEUE_BUF_SIZE_MAX - ISO7816_RX_Queue.out_index;
            memcpy(pBuf, &ISO7816_RX_Queue.buf[ISO7816_RX_Queue.out_index], remain_len);
            uint16_t left_len = data_len - remain_len;
            memcpy(&pBuf[remain_len], &ISO7816_RX_Queue.buf[0], left_len);
            ISO7816_RX_Queue.out_index = left_len;
        }
        uint32_t s = os_lock();
        ISO7816_RX_Queue.data_size -= data_len;
        os_unlock(s);
        if (LOOP_QUEUE_BUF_SIZE_MAX == ISO7816_RX_Queue.out_index)
        {
            ISO7816_RX_Queue.out_index = 0;
        }
        result = true;
    }
    return result;
}

