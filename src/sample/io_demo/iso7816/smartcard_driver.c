/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

/* Includes ------------------------------------------------------------------*/
#include "smartcard_driver.h"
#include "rtl_iso7816.h"
#include "loop_queue.h"
#include "trace.h"
#include "rtl876x_nvic.h"
#include "rtl876x_pinmux.h"
#include "rtl876x_rcc.h"
#include "vector_table.h"

/* Globals ------------------------------------------------------------------*/
volatile uint8_t TX_Done_Flag = 0;
extern uint8_t PTS_Flag;

void ISO7816_Handler(void);

/* Functions ------------------------------------------------------------------*/
/**
 * @brief  Initialization of pinmux settings and pad settings.
 * @param  No parameter.
 * @return void
 */
void board_iso7816_init(void)
{
    Pad_Config(ISO7816_VCC_PIN, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE,
               PAD_OUT_LOW);
    Pad_Config(ISO7816_CLK_PIN, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE,
               PAD_OUT_LOW);
    Pad_Config(ISO7816_RST_PIN, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE,
               PAD_OUT_LOW);
    Pad_Config(ISO7816_IO_PIN, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE,
               PAD_OUT_LOW);

    Pinmux_Config(ISO7816_VCC_PIN, ISO7816_VCC_EN);
    Pinmux_Config(ISO7816_CLK_PIN, ISO7816_CLK);
    Pinmux_Config(ISO7816_RST_PIN, ISO7816_RST);
    Pinmux_Config(ISO7816_IO_PIN, ISO7816_IO);
}

/**
 * @brief  Initialize iso7816 peripheral.
 * @param  No parameter.
 * @return void
 */
void driver_iso7816_init(void)
{
    RCC_PeriphClockCmd(APBPeriph_ISO7816, APBPeriph_ISO7816_CLOCK, ENABLE);

    ISO7816_InitTypeDef ISO7816_InitStruct;
    ISO7816_StructInit(&ISO7816_InitStruct);
    ISO7816_InitStruct.ISO7816_IntegerF       = 372;
    ISO7816_InitStruct.ISO7816_IntegerD       = 1;
    ISO7816_InitStruct.ISO7816_ProtocolType   = ISO7816_PROTOCOL_TYPE_CLR;
    /* RX fifo >= 2*RxAFWaterLevel enter ISO7816_INT_RX_FIFO_ALMOST_FULL */
    ISO7816_InitStruct.ISO7816_RxAFWaterLevel = ISO7816_RXAF_TRIGGER_LEVEL;
    ISO7816_Init(&ISO7816_InitStruct);

    ISO7816_INTConfig(ISO7816_INT_TX_DONE, ENABLE);
    ISO7816_INTConfig(ISO7816_INT_RX_FIFO_NOT_EMPTY, ENABLE);
    ISO7816_INTConfig(ISO7816_INT_RX_FIFO_UNDERFLOW, ENABLE);

    RamVectorTableUpdate(ISO7816_VECTORn, ISO7816_Handler);

    /* Enable ISO7816 IRQ */
    NVIC_InitTypeDef NVIC_InitStruct;
    NVIC_InitStruct.NVIC_IRQChannel         = ISO7816_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelCmd      = (FunctionalState)ENABLE;
    NVIC_InitStruct.NVIC_IRQChannelPriority = 3;
    NVIC_Init(&NVIC_InitStruct);
}

void ISO7816_Handler(void)
{
    uint16_t rx_len = 0;
    uint16_t int_status = ISO7816_GetINTStatus();
    uint8_t err_status = ISO7816_GetErrStatus();

    if (err_status)
    {
        IO_PRINT_ERROR1("ISO7816_Handler: err_status 0x%x", err_status);
        ISO7816_ClearErrStatus(err_status);
    }

    if (int_status & ISO7816_INT_TX_DONE)
    {
        IO_PRINT_INFO0("ISO7816_Handler: ISO7816_INT_TX_DONE");
        TX_Done_Flag = 1;

        if (PTS_Flag)
        {
            PTS_Flag = 0;
        }
    }

    if (int_status & ISO7816_INT_RX_FIFO_NOT_EMPTY)
    {
        ISO7816_INTConfig(ISO7816_INT_RX_FIFO_NOT_EMPTY, DISABLE);
        while (ISO7816_GetFlagStatus(ISO7816_FLAG_RX_FIFO_NOT_EMPTY) != RESET)
        {
            if (!loop_queue_is_full(&ISO7816_RX_Queue))
            {
                ISO7816_ReceiveData(&ISO7816_RX_Queue.buf[ISO7816_RX_Queue.in_index], 1);
                IO_PRINT_INFO2("ISO7816_Handler: rx buf[%d] = 0x%x", ISO7816_RX_Queue.in_index,
                               ISO7816_RX_Queue.buf[ISO7816_RX_Queue.in_index]);
                ISO7816_RX_Queue.in_index = (ISO7816_RX_Queue.in_index + 1) &
                                            (LOOP_QUEUE_BUF_SIZE_MAX - 1);
                ISO7816_RX_Queue.data_size ++;
            }
        }
        ISO7816_INTConfig(ISO7816_INT_RX_FIFO_NOT_EMPTY, ENABLE);
    }

    if (int_status & ISO7816_INT_RX_FIFO_ALMOST_FULL)
    {
        ISO7816_INTConfig(ISO7816_INT_RX_FIFO_ALMOST_FULL, DISABLE);
        if (ISO7816_GetFlagStatus(ISO7816_FLAG_RX_FIFO_ALMOST_FULL) != RESET)
        {
            if (!loop_queue_is_full(&ISO7816_RX_Queue))
            {
                rx_len = ISO7816_RXAF_TRIGGER_LEVEL * 2;
                if (ISO7816_RX_Queue.in_index + rx_len < LOOP_QUEUE_BUF_SIZE_MAX)
                {
                    ISO7816_ReceiveData(&ISO7816_RX_Queue.buf[ISO7816_RX_Queue.in_index], rx_len);
                    ISO7816_RX_Queue.in_index = (ISO7816_RX_Queue.in_index + rx_len) &
                                                (LOOP_QUEUE_BUF_SIZE_MAX - 1);
                    ISO7816_RX_Queue.data_size += rx_len;
                }
                else
                {
                    rx_len = LOOP_QUEUE_BUF_SIZE_MAX - ISO7816_RX_Queue.in_index;
                    ISO7816_ReceiveData(&ISO7816_RX_Queue.buf[ISO7816_RX_Queue.in_index], rx_len);
                    ISO7816_RX_Queue.in_index = (ISO7816_RX_Queue.in_index + rx_len) &
                                                (LOOP_QUEUE_BUF_SIZE_MAX - 1);
                    ISO7816_RX_Queue.data_size += rx_len;
                }
            }

            IO_PRINT_INFO1("ISO7816_Handler: ISO7816_INT_RX_FIFO_ALMOST_FULL, data_size = %d",
                           ISO7816_RX_Queue.data_size);
        }
        ISO7816_INTConfig(ISO7816_INT_RX_FIFO_ALMOST_FULL, ENABLE);
        ISO7816_INTConfig(ISO7816_INT_RX_FIFO_NOT_EMPTY, ENABLE);
    }

    if (int_status & ISO7816_INT_CHAR_WAIT_TIMEOUT)
    {
        IO_PRINT_INFO0("ISO7816_Handler: ISO7816_INT_CHAR_WAIT_TIMEOUT");
    }

    if (int_status & ISO7816_INT_GP_COUNTER)
    {
        IO_PRINT_INFO0("ISO7816_Handler: ISO7816_INT_GP_COUNTER");
    }

    if (int_status & ISO7816_INT_RX_FIFO_UNDERFLOW)
    {
        IO_PRINT_INFO0("ISO7816_Handler: ISO7816_INT_RX_FIFO_UNDERFLOW");
    }

    if (int_status & ISO7816_INT_TX_FIFO_EMPTY)
    {
        IO_PRINT_INFO0("ISO7816_Handler: ISO7816_INT_TX_FIFO_EMPTY");
    }

    if (int_status & ISO7816_INT_TX_FIFO_NOT_FULL)
    {
        IO_PRINT_INFO0("ISO7816_Handler: ISO7816_INT_TX_FIFO_NOT_FULL");
    }

    if (int_status & ISO7816_INT_RX_FIFO_FULL)
    {
        IO_PRINT_INFO0("ISO7816_Handler: ISO7816_INT_RX_FIFO_FULL");
    }

    if (int_status & ISO7816_INT_TX_FIFO_OVERFLOW)
    {
        IO_PRINT_INFO0("ISO7816_Handler: ISO7816_INT_TX_FIFO_OVERFLOW");
    }

    if (int_status & ISO7816_INT_RX_FIFO_OVERFLOW)
    {
        IO_PRINT_INFO0("ISO7816_Handler: ISO7816_INT_RX_FIFO_OVERFLOW");
    }
}

