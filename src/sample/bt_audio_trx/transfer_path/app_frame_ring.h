/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef _APP_FRAME_RING_H_
#define _APP_FRAME_RING_H_

#include "stdint.h"
#include "stdbool.h"

/*
 * Fixed-size frame FIFO ring for the SPI transfer path (SPSC: one producer, one
 * consumer). Used for both the RX path (SPI DMA fills a slot, the app drains it)
 * and the TX path (the app fills a slot, SPI DMA drains it).
 */
#ifndef FRAME_RING_SLOT_NUM
#define FRAME_RING_SLOT_NUM   2
#endif

typedef struct
{
    void    *buffer[FRAME_RING_SLOT_NUM]; /* fixed slot storage, provided at init */
    uint16_t slot_size;                   /* bytes copied per read (== SPI_XMIT_SIZE) */
    volatile uint8_t write_index;         /* slot the producer fills / hands to DMA */
    volatile uint8_t read_index;          /* oldest committed (unread) slot */
    volatile uint8_t count;               /* committed-but-unread slots, 0..FRAME_RING_SLOT_NUM */
    volatile uint32_t drop_cnt;           /* diagnostics: frames dropped on overflow */
} T_FRAME_RING;

/* buf_array: FRAME_RING_SLOT_NUM valid pointers, each to >= slot_size bytes. */
void app_frame_ring_init(T_FRAME_RING *ring, void *buf_array[], uint16_t slot_size);

/* Producer: get the slot to fill next (hand to DMA / memcpy into). Always returns
 * a usable slot; if the ring is full the oldest unread frame is dropped first. */
void app_frame_ring_get_write_buf(T_FRAME_RING *ring, void **p_write_buf);

/* Producer: commit the slot returned by the last get_write_buf as readable. */
void app_frame_ring_set_write_done(T_FRAME_RING *ring);

/* Consumer: atomically copy the OLDEST committed frame into dst (slot_size bytes)
 * and release its slot. Returns false if the ring is empty. */
bool app_frame_ring_read_copy(T_FRAME_RING *ring, void *dst);

/* True if at least one committed frame is available (cheap unlocked peek). */
bool app_frame_ring_readable(T_FRAME_RING *ring);

#endif
