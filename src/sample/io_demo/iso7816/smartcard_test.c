/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

/* Includes ------------------------------------------------------------------*/
#include <stdlib.h>
#include <string.h>
#include "smartcard_driver.h"
#include "rtl_iso7816.h"
#include "smartcard.h"
#include "loop_queue.h"
#include "trace.h"
#include "platform_utils.h"

ISO7816_APDU_T ISO7816_T0;

/**
 * @brief   Brief testing of T0 card protocol interface.
 * @return  None.
 */
static void smartcard_t0_demo(void)
{
    uint16_t rx_data_len = 0;
    uint16_t tx_data_len = 5;
    uint8_t *data = NULL;
    TX_Done_Flag = 0;

    ISO7816_T0.APDU_S.header.CLA = 0x00;
    ISO7816_T0.APDU_S.header.INS = 0x84;
    ISO7816_T0.APDU_S.header.P1  = 0x00;
    ISO7816_T0.APDU_S.header.P2  = 0x00;
    ISO7816_T0.APDU_S.body.Le    = 0x08;

    data = malloc(tx_data_len);
    memcpy(data, (uint8_t *)&ISO7816_T0.APDU_S.header, sizeof(ISO7816_Header_T));
    memcpy(data + sizeof(ISO7816_Header_T), (uint8_t *)&ISO7816_T0.APDU_S.body.Le, sizeof(uint8_t));

    ISO7816_INTConfig(ISO7816_INT_RX_FIFO_NOT_EMPTY, DISABLE);
    ISO7816_INTConfig(ISO7816_INT_RX_FIFO_ALMOST_FULL, ENABLE);

    ISO7816_SendData(data, tx_data_len);
    while (!TX_Done_Flag);

    platform_delay_us(20000); //wait rx all data done

    if (ISO7816_RX_Queue.data_size > 0)
    {
        uint8_t ret = loop_queue_data_out(ISO7816_T0.buffer, &rx_data_len);

        for (uint32_t i = 0; i < rx_data_len; i++)
        {
            IO_PRINT_INFO2("smartcard_t0_demo: ISO7816_T0.buffer[%d] = 0x%x", i, ISO7816_T0.buffer[i]);
        }
    }

    if (rx_data_len > 2)
    {
        ISO7816_T0.APDU_R.SW1 = ISO7816_T0.buffer[rx_data_len - 2];
        ISO7816_T0.APDU_R.SW2 = ISO7816_T0.buffer[rx_data_len - 1];
        memcpy(ISO7816_T0.APDU_R.Data, ISO7816_T0.buffer, rx_data_len - 2);
    }

    if ((0x90 == ISO7816_T0.APDU_R.SW1) && (0x00 == ISO7816_T0.APDU_R.SW2)
        && (ISO7816_T0.APDU_S.header.INS == ISO7816_T0.APDU_R.Data[0]))
    {
        IO_PRINT_INFO0("smartcard_t0_demo: test success!");
    }
    else
    {
        IO_PRINT_ERROR0("smartcard_t0_demo: test fail, deactive card!");
        ISO7816_CardDeactive();
    }

    free(data);
}

void smartcard_demo(void)
{
    uint8_t protocol = 0;

    board_iso7816_init();
    driver_iso7816_init();

    ISO7816_ERR_E result = ISO7816_CardInit(&protocol);

    if (result)
    {
        IO_PRINT_ERROR1("smartcard_demo: card init failed, deactive card, result 0x%x", result);
        ISO7816_CardDeactive();
    }
    else
    {
        if (ISO7816_PROTOCOL_T0 == protocol)
        {
            smartcard_t0_demo();
        }
        else
        {
            return;
        }
    }
}

