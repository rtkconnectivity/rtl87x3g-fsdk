/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

/*============================================================================*
 *                              Header Files
 *============================================================================*/
#include "rtl876x_rcc.h"
#include "rtl876x_spi.h"
#include "rtl876x_nvic.h"
#include "rtl876x_pinmux.h"
#include "vector_table.h"
#include "trace.h"

/** @defgroup  SPI_SLAVE_DEMO  SPI SLAVE DEMO
    * @brief  Spi work in slave mode implementation demo code
    * @{
    */

/*============================================================================*
 *                              Macros
 *============================================================================*/
/** @defgroup SPI_Slave_Demo_Exported_Macros SPI Slave Demo Exported Macros
  * @brief
  * @{
  */

#define PIN_SPI0_SCK                MIC1_P
#define PIN_SPI0_MOSI               MIC2_P
#define PIN_SPI0_MISO               MIC1_N
#define PIN_SPI0_CS                 MIC2_N

#ifdef CONFIG_SOC_SERIES_RTL87X3G
#define SPI_SLV                          SPI_SLAVE
#define SPI_SLV_VECTORn                  SPI_SLAVE_VECTORn
#define SPI_SLV_IRQn                     SPI_SLAVE_IRQn
#define APBPeriph_SPI_CLOCK              APBPeriph_SPI0_SLAVE_CLOCK
#define APBPeriph_SPI                    APBPeriph_SPI0_SLAVE
#else
#define SPI_SLV                          SPI0
#define SPI_SLV_VECTORn                  SPI0_VECTORn
#define SPI_SLV_IRQn                     SPI0_IRQn
#define APBPeriph_SPI_CLOCK              APBPeriph_SPI0_CLOCK
#define APBPeriph_SPI                    APBPeriph_SPI0
#endif

/** @} */ /* End of group SPI_Slave_Demo_Exported_Macros */

/*============================================================================*
 *                              Functions
 *============================================================================*/
/** @defgroup SPI_Slave_Demo_Exported_Functions SPI Slave Demo Exported Functions
  * @brief
  * @{
  */

static void spi0_handler(void);

/**
  * @brief  initialization of pinmux settings and pad settings.
  * @param   No parameter.
  * @return  void
  */
static void board_spi_slave_init(void)
{
#ifdef CONFIG_SOC_SERIES_RTL87X3G
    Pinmux_Config(PIN_SPI0_SCK, SPI_CLK_SLAVE);
    Pinmux_Config(PIN_SPI0_MOSI, SPI_SI_SLAVE);
    Pinmux_Config(PIN_SPI0_MISO, SPI_SO_SLAVE);
    Pinmux_Config(PIN_SPI0_CS, SPI_SS_N_0_SLAVE);
#else
    Pinmux_Config(PIN_SPI0_SCK, SPI0_CLK_SLAVE);
    Pinmux_Config(PIN_SPI0_MOSI, SPI0_SI_SLAVE);
    Pinmux_Config(PIN_SPI0_MISO, SPI0_SO_SLAVE);
    Pinmux_Config(PIN_SPI0_CS, SPI0_SS_N_0_SLAVE);
#endif

    Pad_Config(PIN_SPI0_SCK, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_ENABLE,
               PAD_OUT_HIGH);
    Pad_Config(PIN_SPI0_MOSI, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_ENABLE,
               PAD_OUT_HIGH);
    Pad_Config(PIN_SPI0_MISO, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_ENABLE,
               PAD_OUT_HIGH);
    Pad_Config(PIN_SPI0_CS, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_ENABLE, PAD_OUT_HIGH);

}

/**
  * @brief  Initialize SPI peripheral.
  * @param   No parameter.
  * @return  void
  */
static void driver_spi_slave_init(void)
{
    /* turn on SPI clock */
    SPI_DeInit(SPI_SLV);
    RCC_PeriphClockCmd(APBPeriph_SPI, APBPeriph_SPI_CLOCK, ENABLE);

    SPI_InitTypeDef  SPI_InitStructure;
    SPI_StructInit(&SPI_InitStructure);

    SPI_InitStructure.SPI_Direction   = SPI_Direction_FullDuplex;
#ifndef CONFIG_SOC_SERIES_RTL87X3G
    SPI_InitStructure.SPI_Mode        = SPI_Mode_Slave;
#endif
    SPI_InitStructure.SPI_DataSize    = SPI_DataSize_8b;
    SPI_InitStructure.SPI_CPOL        = SPI_CPOL_High;
    SPI_InitStructure.SPI_CPHA        = SPI_CPHA_1Edge;
    SPI_InitStructure.SPI_BaudRatePrescaler  = 100;

    SPI_InitStructure.SPI_RxThresholdLevel  =
        0;/* cause SPI_INT_RXF interrupt if data length in receive FIFO  >= SPI_RxThresholdLevel + 1*/
    SPI_InitStructure.SPI_FrameFormat = SPI_Frame_Motorola;

    SPI_Init(SPI_SLV, &SPI_InitStructure);
    SPI_Cmd(SPI_SLV, ENABLE);

    RamVectorTableUpdate(SPI_SLV_VECTORn, spi0_handler);
    /* detect receive data */
    SPI_INTConfig(SPI_SLV, SPI_INT_RXF, ENABLE);
    /* Config SPI interrupt */
    NVIC_InitTypeDef NVIC_InitStruct;
    NVIC_InitStruct.NVIC_IRQChannel = SPI_SLV_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPriority = 3;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);
}

/**
  * @brief  demo code of operation about ADC.
  * @param   No parameter.
  * @return  void
  */
void spi_slave_demo(void)
{
    /* Configure PAD and pinmux firstly! */
    board_spi_slave_init();

    /* Initialize ADC peripheral */
    driver_spi_slave_init();
}


static void spi0_handler(void)
{
    uint8_t len = 0;
    uint8_t idx = 0;
    uint8_t SPI_ReadINTBuf[16] = {0, 0, 0, 0};

    if (SPI_GetINTStatus(SPI_SLV, SPI_INT_RXF) == SET)
    {
        /* It is recommended to post the os msg to the task thread for data processing. */
        len = SPI_GetRxFIFOLen(SPI_SLV);
        for (idx = 0; idx < len; idx++)
        {
            /* must read all data in receive FIFO , otherwise cause SPI_INT_RXF interrupt again */
            SPI_ReadINTBuf[idx] = SPI_ReceiveData(SPI_SLV);
            IO_PRINT_INFO2("spi0_handler: SPI_ReadINTBuf[%d] 0x%x", idx, SPI_ReadINTBuf[idx]);
        }
    }
}

/** @} */ /* End of group SPI_Slave_Demo_Exported_Functions */
/** @} */ /* End of group SPI_SLAVE_DEMO */

