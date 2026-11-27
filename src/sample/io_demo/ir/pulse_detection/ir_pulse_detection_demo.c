/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

/*============================================================================*
 *                              Header Files
 *============================================================================*/
#include "rtl876x_pinmux.h"
#include "rtl876x_rcc.h"
#include "rtl876x_nvic.h"
#include "rtl876x_ir.h"
#include "vector_table.h"
#include "os_task.h"
#include "os_msg.h"
#include "string.h"
#include "trace.h"
/** @defgroup  IR_PULSE_DETECTION_DEMO  IR PULSE DETECTION DEMO
    * @brief  Ir pulse detection implementation demo code
    * @{
    */

/*============================================================================*
 *                              Macros
 *============================================================================*/
/** @defgroup IR_PULSE_DETECTION_Demo_Exported_Macros IR Pulse Detection Demo Exported Macros
  * @brief
  * @{
  */

#define IR_RECV_PIN                     P2_2
#define IR_RX_FIFO_THR_LEVEL            2
#define IR_RX_MAX_NUMBER                50
#define IR_RX_SAMPLE_CLOCK              40000 //unit KHz

/* queue size */
#define IO_DEMO_EVENT_QUEUE_SIZE         0x10
#define IO_DEMO_EVENT_IR_RX              0x01

/** @} */ /* End of group IR_PULSE_DETECTION_Demo_Exported_Macros */

/*============================================================================*
 *                              Variables
 *============================================================================*/
/** @defgroup IR_PULSE_DETECTION_Demo_Exported_Variables IR Pulse Detection Demo Exported Variables
  * @brief
  * @{
  */

/* Buffer which store receiving data */
static uint32_t IR_DataStruct[IR_RX_MAX_NUMBER] = {0};

/* Number of data which has been sent */
static uint16_t rx_count = 0;

/* task handle & queue handle */
static void *io_queue_handle;
static void *iodemo_app_task_handle;
static void io_demo_task(void *param);

/** @} */ /* End of group IR_PULSE_DETECTION_Demo_Exported_Variables */

static void ir_handler(void);
/*============================================================================*
 *                              Functions
 *============================================================================*/
/** @defgroup IR_PULSE_DETECTION_Demo_Exported_Functions IR Pulse Detection Demo Exported Functions
  * @brief
  * @{
  */

/**
  * @brief  initialization of pinmux settings and pad settings.
  * @param   No parameter.
  * @return  void
  */
static void board_ir_init(void)
{
    Pad_Config(IR_RECV_PIN, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_DISABLE, PAD_OUT_LOW);
    Pinmux_Config(IR_RECV_PIN, IRDA_RX);
}

/**
  * @brief  Initialize IR peripheral.
  * @param   No parameter.
  * @return  void
  */
static void driver_ir_init(void)
{
    /* Enable IR clock */
    RCC_PeriphClockCmd(APBPeriph_IR, APBPeriph_IR_CLOCK, ENABLE);

    /* Initialize IR */
    IR_InitTypeDef IR_InitStruct;
    IR_StructInit(&IR_InitStruct);

    IR_InitStruct.IR_Freq               =
        IR_RX_SAMPLE_CLOCK;                               /* IR RX sample clock is 40MHz */
    IR_InitStruct.IR_Mode               = IR_MODE_RX;                       /* IR receiveing mode */
    IR_InitStruct.IR_RxStartMode        = IR_RX_AUTO_MODE;
    IR_InitStruct.IR_RxFIFOThrLevel     =
        IR_RX_FIFO_THR_LEVEL;             /* Configure RX FIFO threshold level to trigger IR_INT_RF_LEVEL interrupt */
    IR_InitStruct.IR_RxFIFOFullCtrl     =
        IR_RX_FIFO_FULL_DISCARD_NEWEST;   /* Discard the lastest received dta if RX FIFO is full */
    IR_InitStruct.IR_RxTriggerMode      = IR_RX_DOUBLE_EDGE;                /* Configure trigger type */
    IR_InitStruct.IR_RxFilterTime       =
        IR_RX_FILTER_TIME_50ns;           /* If high to low or low to high transition time <= 50ns,Filter out it. */
    IR_InitStruct.IR_RxCntThrType       =
        IR_RX_Count_Low_Level;            /* RX level timeout trigger level */
    IR_InitStruct.IR_RxCntThr           =
        2000000;                             /* 2000000 * 0.000025ms = 50ms, RX level timeout cnt.You can use it to decide to stop receiving IR data */
    IR_Init(&IR_InitStruct);

    RamVectorTableUpdate(IR_VECTORn, (IRQ_Fun)ir_handler);

    /* Enable IR threshold interrupt. when RX FIFO offset >= threshold value, trigger interrupt*/
    /* Enable IR counter threshold interrupt to stop receiving data */
    IR_INTConfig(IR_INT_RF_LEVEL | IR_INT_RX_CNT_THR, ENABLE);
    IR_MaskINTConfig(IR_INT_RF_LEVEL | IR_INT_RX_CNT_THR, DISABLE);

    /* Configure NVIC */
    NVIC_InitTypeDef NVIC_InitStruct;
    NVIC_InitStruct.NVIC_IRQChannel = IR_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPriority = 2;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);

    IR_ClearRxFIFO();
    IR_Cmd(IR_MODE_RX, ENABLE);

}

/**
  * @brief  demo code of IR receive data.
  * @param   No parameter.
  * @return  void
  */
void ir_pulse_detection_demo(void)
{
    os_task_create(&iodemo_app_task_handle, "app", io_demo_task, NULL, 384 * 4, 2);

    os_msg_queue_create(&io_queue_handle, "irRxQ", IO_DEMO_EVENT_QUEUE_SIZE, sizeof(uint8_t));
}

static void io_demo_task(void *param)
{
    uint32_t high_cnt = 0;
    uint32_t low_cnt = 0;
    uint32_t total_cnt = 0;
    uint32_t freq = 0;
    uint8_t event = 0;

    /* Initialize IR */
    board_ir_init();
    driver_ir_init();

    while (1)
    {
        if (os_msg_recv(io_queue_handle, &event, 0xFFFFFFFF) == true)
        {
            if (event == IO_DEMO_EVENT_IR_RX)
            {
                for (uint8_t i = 0; i < rx_count; i++)
                {
                    if (IR_DataStruct[i] & BIT(31))
                    {
                        /* High level time cnt */
                        high_cnt = (IR_DataStruct[i] & 0x7FFFFFFF) + 1;
                    }
                    else
                    {
                        /* Low level time cnt */
                        low_cnt = IR_DataStruct[i] + 1;
                    }
                }
                total_cnt = high_cnt + low_cnt;
                if (total_cnt != 0)
                {
                    freq = IR_RX_SAMPLE_CLOCK * 1000 / total_cnt;   //Hz
                }
                IO_PRINT_INFO3("ir_pulse_detection_demo: freq %d, high_cnt %d, low_cnt %d", freq, high_cnt,
                               low_cnt);
            }
        }
    }
}

/**
* @brief IR interrupt handler function.
* @param   No parameter.
* @return  void
*/
static void ir_handler(void)
{
    uint16_t len = 0;
    uint8_t event = IO_DEMO_EVENT_IR_RX;

    /* Receive by interrupt */
    if (IR_GetINTStatus(IR_INT_RF_LEVEL) == SET)
    {
        IR_MaskINTConfig(IR_INT_RF_LEVEL, ENABLE);
        len = IR_GetRxDataLen();

        if (rx_count + len > IR_RX_MAX_NUMBER)
        {
            rx_count = 0;
        }
        IR_ReceiveBuf(IR_DataStruct + rx_count, len);

        rx_count += len;
        IO_PRINT_INFO2("IR_INT_RF_LEVEL: len %d, rx_count %d", len, rx_count);

        if (os_msg_send(io_queue_handle, &event, 0) == false)
        {
            IO_PRINT_ERROR0("ir_handler: Send Queue Error");
        }

        IR_ClearINTPendingBit(IR_INT_RF_LEVEL_CLR);
        IR_MaskINTConfig(IR_INT_RF_LEVEL, DISABLE);
    }

    /* Stop to receive IR data */
    if (IR_GetINTStatus(IR_INT_RX_CNT_THR) == SET)
    {
        IR_MaskINTConfig(IR_INT_RX_CNT_THR, ENABLE);
        /* Read remaining data */
        len = IR_GetRxDataLen();

        if (rx_count + len > IR_RX_MAX_NUMBER)
        {
            rx_count = 0;
        }
        IR_ReceiveBuf(IR_DataStruct + rx_count, len);

        rx_count += len;
        IO_PRINT_INFO2("IR_INT_RX_CNT_THR: len %d, rx_count %d", len, rx_count);

        if (os_msg_send(io_queue_handle, &event, 0) == false)
        {
            IO_PRINT_ERROR0("ir_handler: Send Queue Error");
        }

        IR_ClearINTPendingBit(IR_INT_RX_CNT_THR_CLR);
        IR_MaskINTConfig(IR_INT_RX_CNT_THR, DISABLE);
    }
}

/** @} */ /* End of group IR_PULSE_DETECTION_Demo_Exported_Functions */
/** @} */ /* End of group IR_PULSE_DETECTION_DEMO */



