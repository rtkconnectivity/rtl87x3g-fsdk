/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if F_APP_WIFI_SPI_MAP_SUPPORT
#include <string.h>
#include "rtl876x_nvic.h"
#include "rtl876x_uart.h"
#include "rtl876x_rcc.h"
#include "vector_table.h"
#include "rtl876x_pinmux.h"
#include "trace.h"
#include "app_gui.h"
#include "section.h"
#include "board.h"

#define TEST_PIN            0xff//P1_1


/*============================================================================*
 *                              Variables
 *============================================================================*/
typedef enum
{
    ATCMD_RF_OFF,
    ATCMD_RF_ON = 1,
    ATCMD_CONNECT_AP,
    ATCMD_START_SERVER,
} T_UART_TX_CMD_TYPE;


static uint8_t DemoStrBuffer[100];
static uint8_t *uart_tx_curr_addr;
static uint32_t uart_tx_len;
char *turn_on_rf  = "ATRF=0x0003000000000627\r\n";// Turn uart_tx_cmd RF
char *turn_off_rf = "ATRF=0x0004000000000627\r\n";// Turn off RF
char *conncet_ap = "ATPN=mytest,12345678\r\n"; // "ATPN=TP-LINK_CH1,\r\n";// conncet_ap
char *star_server = "ATWT=-s\r\n";// conncet_ap
char *def = "uart cmd default\r\n";// conncet_ap
uint8_t RxBuffer[100];
uint8_t RxCount = 0;

/*============================================================================*
 *                              Functions
 *============================================================================*/


static void UART2_interrupt_handler(void);

static void board_uart_init(void)
{
    Pad_Config(UART_TX_PIN, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_DISABLE, PAD_OUT_LOW);
    Pad_Config(UART_RX_PIN, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_LOW);

    Pinmux_Config(UART_TX_PIN, UART2_TX);
    Pinmux_Config(UART_RX_PIN, UART2_RX);
}
void uart_interrupt_disable(void)
{
    UART_INTConfig(UART2, UART_INT_RD_AVA  | UART_INT_IDLE, DISABLE);
    UART_INTConfig(UART2, UART_INT_FIFO_EMPTY, DISABLE);
}
/**
  * @brief  Initialize UART2 peripheral.
  * @param   No parameter.
  * @return  void
  */
static void driver_uart_init(void)
{
    /* turn uart_tx_cmd UART2 clock */
    RCC_PeriphClockCmd(APBPeriph_UART2, APBPeriph_UART2_CLOCK, ENABLE);

    /* uart init */
    UART_InitTypeDef uartInitStruct;
    UART_StructInit(&uartInitStruct);

    UART_Init(UART2, &uartInitStruct);

    //enable rx interrupt and line status interrupt
    // UART_INTConfig(UART2, UART_INT_RD_AVA  | UART_INT_IDLE, ENABLE);

    RamVectorTableUpdate(UART2_VECTORn, UART2_interrupt_handler);

    NVIC_InitTypeDef NVIC_InitStruct;
    NVIC_InitStruct.NVIC_IRQChannel = UART2_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPriority = 3;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);
}

static void uart_send_data(uint8_t *buf, uint32_t len)
{
    uint32_t tx_len = len > UART_TX_FIFO_SIZE ? UART_TX_FIFO_SIZE : len;

    UART_SendData(UART2, buf, tx_len);

    uart_tx_curr_addr = buf + tx_len;
    uart_tx_len = len - tx_len;

    UART_INTConfig(UART2, UART_INT_FIFO_EMPTY, ENABLE);
    //UART_INTConfig(UART2, UART_INT_IDLE, ENABLE);
}

void uart_tx_atcmd_init(void)
{
    /* Configure PAD and pinmux firstly! */
    board_uart_init();

    /* Initialize UART2 peripheral */
    driver_uart_init();

}


void uart_tx_atcmd(T_UART_TX_CMD_TYPE uart_tx_cmd)
{
    IO_PRINT_INFO1("uart_tx_atcmd uart_tx_cmd = %d  !", uart_tx_cmd);
    uint16_t  strLen = 0;
    uart_tx_atcmd_init();
    char *send_buf = NULL;

    switch (uart_tx_cmd)
    {
    case ATCMD_RF_ON:
        {
            send_buf = turn_on_rf;

        }
        break;
    case ATCMD_RF_OFF:
        {
            send_buf = turn_off_rf;
        }
        break;

    case ATCMD_CONNECT_AP:
        {
            send_buf = conncet_ap;
        }

        break;
    case ATCMD_START_SERVER:
        {
            send_buf = star_server;
        }

        break;
    default:
        send_buf = def;
        break;

    }

    strLen = strlen(send_buf);
    memcpy(DemoStrBuffer, send_buf, strLen);

    uart_tx_curr_addr = DemoStrBuffer;
    uart_tx_len = strLen;
    uart_send_data(uart_tx_curr_addr, uart_tx_len);
}

RAM_TEXT_SECTION
static void UART2_interrupt_handler(void)
{
    uint32_t int_status = 0, line_status;
    uint8_t recv_len;
    /* tx fifo empty */
    if (UART_GetFlagState(UART2, UART_FLAG_RX_IDLE) == SET)
    {
        //clear Flag
        UART_INTConfig(UART2, UART_INT_IDLE, DISABLE);

    }

    /* read interrupt id */
    int_status = UART_GetIID(UART2);
    // DBG_DIRECT("UART2_interrupt_handler int_status = %x  !", int_status);
    switch (int_status)
    {

    case UART_INT_ID_TX_EMPTY:
        UART_INTConfig(UART2, UART_INT_FIFO_EMPTY, DISABLE);
        UART_GetIID(UART2);
        if (uart_tx_len)
        {
            uart_send_data(uart_tx_curr_addr, uart_tx_len);
        }
        break;

    /* rx data valiable */
    case UART_INT_ID_RX_LEVEL_REACH:
        recv_len = UART_GetRxFIFOLen(UART2);
        UART_ReceiveData(UART2, &RxBuffer[RxCount], recv_len);
        RxCount += recv_len;
        break;

    case UART_INT_ID_RX_TMEOUT:
        recv_len = UART_GetRxFIFOLen(UART2);
        UART_ReceiveData(UART2, &RxBuffer[RxCount], recv_len);
        RxCount += recv_len;

        break;

    /* receive line status interrupt */
    case UART_INT_ID_LINE_STATUS:
        line_status = UART2->LSR;
        UART2->RB_THR = line_status;

        break;
    default:
        break;
    }
    return;
}

void app_ant_init(void)
{

    uart_tx_atcmd_init();
    uart_tx_atcmd(ATCMD_START_SERVER);
}
#endif

/** @} */ /* End of group UART_Interrupt_Exported_Functions */
/** @} */ /* End of group UART_DEMO */
