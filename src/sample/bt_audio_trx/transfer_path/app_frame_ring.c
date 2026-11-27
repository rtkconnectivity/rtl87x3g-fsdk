/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if (F_APP_SPI_ROLE_MASTER || F_APP_SPI_ROLE_SLAVE)

#include "trace.h"
#include "app_frame_ring.h"
#include "os_sync.h"
#include "string.h"

void app_frame_ring_init(T_FRAME_RING *ring, void *buf_array[], uint16_t slot_size)
{
    memset(ring, 0, sizeof(T_FRAME_RING));
    for (uint8_t i = 0; i < FRAME_RING_SLOT_NUM; i++)
    {
        ring->buffer[i] = buf_array[i];
    }
    ring->slot_size = slot_size;
}

void app_frame_ring_get_write_buf(T_FRAME_RING *ring, void **p_write_buf)
{
    uint32_t s = os_lock();
    if (ring->count >= FRAME_RING_SLOT_NUM)
    {
        /* Ring full: drop the oldest unread frame so the freshest data keeps
         * flowing in order. Safe against the consumer because read_copy() holds
         * os_lock across its whole copy, so no read is in progress here. */
        ring->read_index = (uint8_t)((ring->read_index + 1) % FRAME_RING_SLOT_NUM);
        ring->count--;
        ring->drop_cnt++;
        APP_PRINT_WARN1("app_frame_ring_get_write_buf: overflow, drop oldest, drop_cnt %u",
                        ring->drop_cnt);
    }
    *p_write_buf = ring->buffer[ring->write_index];
    os_unlock(s);
}

void app_frame_ring_set_write_done(T_FRAME_RING *ring)
{
    uint32_t s = os_lock();
    ring->write_index = (uint8_t)((ring->write_index + 1) % FRAME_RING_SLOT_NUM);
    ring->count++;
    os_unlock(s);
}

bool app_frame_ring_readable(T_FRAME_RING *ring)
{
    return (ring->count != 0);
}

bool app_frame_ring_read_copy(T_FRAME_RING *ring, void *dst)
{
    uint32_t s = os_lock();
    if (ring->count == 0)
    {
        os_unlock(s);
        return false;
    }
    memcpy(dst, ring->buffer[ring->read_index], ring->slot_size);
    ring->read_index = (uint8_t)((ring->read_index + 1) % FRAME_RING_SLOT_NUM);
    ring->count--;
    os_unlock(s);
    return true;
}

#endif
