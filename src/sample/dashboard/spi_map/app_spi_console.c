/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if F_APP_WIFI_SPI_MAP_SUPPORT
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "section.h"
#include "os_sync.h"
#include "os_mem.h"
#include "os_task.h"
#include "trace.h"
#include "app_spi_data_parser.h"

#define CONSOLE_STATE_IDLE      0
#define CONSOLE_STATE_INIT      1
#define CONSOLE_STATE_ACTIVE    2

#define CONSOLE_SIGNAL_BIT_RX_IND   (1 << 0)
#define CONSOLE_SIGNAL_BIT_TX_START (1 << 1)
#define CONSOLE_SIGNAL_BIT_TX_STOP  (1 << 2)
#define CONSOLE_SIGNAL_BIT_MP_IDLE   (1 << 3)

#define CONSOLE_TASK_NAME       "spi_console task"
#define CONSOLE_TASK_PRIORITY   3

typedef struct t_console_param
{
    uint32_t tx_buf_size;
    uint32_t rx_buf_size;
    uint8_t  tx_wakeup_pin;
    uint8_t  rx_wakeup_pin;
} T_CONSOLE_PARAM;


T_CONSOLE spi_console;
extern  uint8_t *start_read_buf;
extern bool spi_slave_rx_dma_hs_init(P_CALLBACK p_callback);

bool spi_console_binary_handle(void)
{
    bool ret = false;
    uint32_t s;

    s = os_lock();
    APP_PRINT_INFO4("spi_console_binary_handle: .rx_buf_count  = %d,.rx_read_idx = %d ,.rx_buf_size  = %d .rx_buf_addr  = 0x%x",
                    spi_console.rx_buf_count, spi_console.rx_read_idx, spi_console.rx_buf_size,
                    spi_console.rx_buf_addr);

    if (spi_console.rx_buf_count != 0)
    {
        if (spi_console.rx_read_idx + spi_console.rx_buf_count <= spi_console.rx_buf_size)
        {
            if (spi_console.parser != NULL)
            {
                spi_console.parser(spi_console.rx_buf_addr + spi_console.rx_read_idx, spi_console.rx_buf_count);
            }
            spi_console.rx_read_idx += spi_console.rx_buf_count;
            if (spi_console.rx_read_idx == spi_console.rx_buf_size)
            {
                spi_console.rx_read_idx = 0;
            }
        }
        else
        {
            uint32_t temp;

            temp = spi_console.rx_buf_size - spi_console.rx_read_idx;

            if (spi_console.parser != NULL)
            {
                spi_console.parser(spi_console.rx_buf_addr + spi_console.rx_read_idx, temp);
                spi_console.parser(spi_console.rx_buf_addr, spi_console.rx_buf_count - temp);
            }
            spi_console.rx_read_idx = spi_console.rx_buf_count - temp;
        }

        spi_console.rx_buf_count = 0;

        ret = true;
    }

    os_unlock(s);

    return ret;
}
void mp_idle_signle_send(void)
{
    os_task_signal_send(spi_console.task_handle, CONSOLE_SIGNAL_BIT_RX_IND);
}
void spi_console_task(void *param)
{
    uint32_t signal;

    spi_console.state = CONSOLE_STATE_ACTIVE;

    while (true)
    {
        signal = 0;

        os_task_signal_recv(&signal, 0xFFFFFFFFUL);

        APP_PRINT_INFO5("spi_console_task: singal 0x%08x, rx_write_idx %d, rx_read_idx %d, tx_write_idx %d, tx_read_idx %d",
                        signal, spi_console.rx_write_idx, spi_console.rx_read_idx, spi_console.tx_write_idx,
                        spi_console.tx_read_idx);

        if (signal & CONSOLE_SIGNAL_BIT_RX_IND)
        {
            spi_console_binary_handle();
        }

        if (signal & CONSOLE_SIGNAL_BIT_MP_IDLE)
        {
            spi_console_binary_handle();
        }
    }
}
RAM_TEXT_SECTION
bool spi_console_callback(T_EVT evt, uint8_t *buf, uint32_t len)
{
    bool ret = true;
    // APP_PRINT_INFO2("spi_console_callback: evt = %d ,len = %d", evt, len);
    switch (evt)
    {
    case EVT_OPENED:
        spi_console.state = CONSOLE_STATE_INIT;
        break;

    case EVT_DATA_IND:
        if (spi_console.state == CONSOLE_STATE_ACTIVE)
        {
            if (len <= spi_console.rx_buf_size)
            {
                /* TODO check ringbuffer overflow */
                if (spi_console.rx_write_idx + len <= spi_console.rx_buf_size)
                {
                    //memcpy(&spi_console.rx_buf_addr[spi_console.rx_write_idx], buf, len);
                    spi_console.rx_buf_count += len;
                    spi_console.rx_write_idx += len;
                    if (spi_console.rx_write_idx == spi_console.rx_buf_size)
                    {
                        spi_console.rx_write_idx = 0;
                    }
                }
                else
                {
                    uint32_t temp;

                    temp = spi_console.rx_buf_size - spi_console.rx_write_idx;
//                    memcpy(&spi_console.rx_buf_addr[spi_console.rx_write_idx], buf, temp);
//                    memcpy(&spi_console.rx_buf_addr[0], &buf[temp], len - temp);
                    spi_console.rx_buf_count += len;
                    spi_console.rx_write_idx  = len - temp;
                }
                os_task_signal_send(spi_console.task_handle, CONSOLE_SIGNAL_BIT_RX_IND);
            }
        }
        break;

    default:
        ret = false;
        break;
    }

    return ret;
}

void spi_console_para_init(void)
{
    spi_console.rx_buf_count    = 0;
    spi_console.rx_write_idx    = 0;
    spi_console.rx_read_idx     = 0;
    spi_console.rx_buf_addr = start_read_buf;
}
static bool spi_console_init(void)
{
    int32_t ret = 0;

    spi_console.rx_buf_size     = CONSOLE_RX_BUFFER_SIZE;//console_param->rx_buf_size;
    spi_console.rx_buf_count    = 0;
    spi_console.rx_write_idx    = 0;
    spi_console.rx_read_idx     = 0;
    spi_console.state           = CONSOLE_STATE_IDLE;
    spi_console.parser          = NULL;
    spi_console.op.init             = spi_slave_rx_dma_hs_init;//console_op->init;
    spi_console.rx_buf_addr = start_read_buf;
    if (spi_console.op.init(spi_console_callback) == false)
    {
        ret = 3;
        goto err_op_init;
    }
    if (os_task_create(&spi_console.task_handle, CONSOLE_TASK_NAME, spi_console_task,
                       NULL, 768, CONSOLE_TASK_PRIORITY) == false)
    {
        ret = 4;
        goto err_task_create;
    }

    return true;

err_task_create:
err_op_init:
    APP_PRINT_ERROR1("spi_console_init: failed %d", -ret);
    return false;
}

void app_spi_console_init(void)
{
    APP_PRINT_ERROR0("app_spi_console_init %d");
    spi_console_init();
}

bool spi_console_register_parser(P_PARSER parser)
{
    if (spi_console.parser == NULL)
    {
        spi_console.parser = parser;
        return true;
    }

    return false;
}

bool spi_console_unregister_parser(void)
{
    if (spi_console.parser != NULL)
    {
        spi_console.parser = NULL;
        return true;
    }

    return false;
}
#endif
