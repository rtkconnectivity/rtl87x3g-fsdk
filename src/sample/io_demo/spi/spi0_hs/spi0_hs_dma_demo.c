/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

/*============================================================================*
 *                              Header Files
 *============================================================================*/
#include "trace.h"
#include "rtl876x_pinmux.h"
#include "rtl876x_rcc.h"
#include "rtl876x_spi.h"
#include "pm.h"
#include "rtl876x_gdma.h"
#include "rtl876x_nvic.h"
#include "vector_table.h"

#if defined (CONFIG_SOC_SERIES_RTL8773D)
#include "pll.h"
#endif

#if defined(TARGET_RTL87X3E)
#include "clock_manager.h"
#endif

#if defined(CONFIG_SOC_SERIES_RTL8773E)
#include "clock_manager.h"
extern int32_t pm_pll_enable(ACTIVE_CLK_SRC_TYPE active_clk_src);
#endif

#if defined (CONFIG_SOC_SERIES_RTL87X3G)
#include "clock.h"
#include "dma_channel.h"
#endif

/** @defgroup  SPI0_HS_DEMO  SPI0 HS Demo
    * @brief  SPI0 hs implementation demo code
    * @{
    */

/*============================================================================*
 *                              Macros
 *============================================================================*/
/** @defgroup SPI_Demo_Exported_Macros SPI Demo Exported Macros
  * @brief
  * @{
  */

/* If use SPI0_HS, recommend to use these pin */
#if defined (CONFIG_SOC_SERIES_RTL8773D)
#define SPI_HS_SCK                P1_3
#define SPI_HS_MOSI               P1_4
#define SPI_HS_MISO               P1_5
#define SPI_HS_CS                 P1_2
#endif

#if defined(TARGET_RTL87X3E)
#define SPI_HS_SCK                P1_4
#define SPI_HS_MOSI               P1_6
#define SPI_HS_MISO               P1_5
#define SPI_HS_CS                 P1_7
#endif

#if defined(CONFIG_SOC_SERIES_RTL87X3G) || defined(CONFIG_SOC_SERIES_RTL8773E)
#define SPI_HS_SCK                P4_2
#define SPI_HS_MOSI               P4_4
#define SPI_HS_MISO               P4_3
#define SPI_HS_CS                 P4_5
#endif

#define DMA_BUFFER_SIZE            1024
#define SEND_BUF_LEN               DMA_BUFFER_SIZE
#define READ_BUF_LEN               DMA_BUFFER_SIZE
static uint8_t sendbuf[DMA_BUFFER_SIZE];
static uint8_t readbuf[DMA_BUFFER_SIZE];
static uint8_t spi_tx_dma_ch_num = 0;  /* SPI_HS use dma channel 0 due to high performance */
static uint8_t spi_rx_dma_ch_num = 1;  /* SPI_HS use dma channel 1 due to high performance */

#define SPI_TX_DMA_CHANNEL_NUM     spi_tx_dma_ch_num
#define SPI_TX_DMA_CHANNEL         DMA_CH_BASE(spi_tx_dma_ch_num)
#define SPI_TX_DMA_IRQ             DMA_CH_IRQ(spi_tx_dma_ch_num)
#define SPI_TX_DMA_VECTOR          DMA_CH_VECTOR(spi_tx_dma_ch_num)

#define SPI_RX_DMA_CHANNEL_NUM     spi_rx_dma_ch_num
#define SPI_RX_DMA_CHANNEL         DMA_CH_BASE(spi_rx_dma_ch_num)
#define SPI_RX_DMA_IRQ             DMA_CH_IRQ(spi_rx_dma_ch_num)
#define SPI_RX_DMA_VECTOR          DMA_CH_VECTOR(spi_rx_dma_ch_num)

#if defined (CONFIG_SOC_SERIES_RTL87X3G)
#define SPI_CLK_MASTER                   SPI1_CLK_MASTER
#define SPI_MO_MASTER                    SPI1_MO_MASTER
#define SPI_MI_MASTER                    SPI1_MI_MASTER
#define SPI_SS_N_0_MASTER                SPI1_SS_N_0_MASTER

#define SPI_MST                          SPI1
#define SPI_HS_MST                       SPI1_HS
#define APBPeriph_SPI_CLOCK              APBPeriph_SPI1_CLOCK
#define APBPeriph_SPI                    APBPeriph_SPI1

#define DMA_Handshake_SPI_MST_RX         GDMA_Handshake_SPI1_RX
#define DMA_Handshake_SPI_MST_TX         GDMA_Handshake_SPI1_TX

#else
#define SPI_CLK_MASTER                   SPI0_CLK_MASTER
#define SPI_MO_MASTER                    SPI0_MO_MASTER
#define SPI_MI_MASTER                    SPI0_MI_MASTER
#define SPI_SS_N_0_MASTER                SPI0_SS_N_0_MASTER

#define SPI_MST                          SPI0
#define SPI_HS_MST                       SPI0_HS
#define APBPeriph_SPI_CLOCK              APBPeriph_SPI0_CLOCK
#define APBPeriph_SPI                    APBPeriph_SPI0

#define DMA_Handshake_SPI_MST_RX         GDMA_Handshake_SPI0_RX
#define DMA_Handshake_SPI_MST_TX         GDMA_Handshake_SPI0_TX
#endif

/** @} */ /* End of group SPI_Demo_Exported_Macros */

/*============================================================================*
 *                              Functions
 *============================================================================*/

/** @defgroup SPI_Demo_Exported_Functions SPI transfer Exported Functions
    * @brief
    * @{
    */
/**
  * @brief  initialization of pinmux settings and pad settings.
  * @param   No parameter.
  * @return  void
  */
static void board_spi_init(void)
{
    Pinmux_Config(SPI_HS_SCK, SPI_CLK_MASTER);
    Pinmux_Config(SPI_HS_MOSI, SPI_MO_MASTER);
    Pinmux_Config(SPI_HS_MISO, SPI_MI_MASTER);
    Pinmux_Config(SPI_HS_CS, SPI_SS_N_0_MASTER);

    Pad_Config(SPI_HS_SCK, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_DISABLE, PAD_OUT_LOW);
    Pad_Config(SPI_HS_MOSI, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_DISABLE,
               PAD_OUT_LOW);
    Pad_Config(SPI_HS_MISO, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_DISABLE,
               PAD_OUT_LOW);
    Pad_Config(SPI_HS_CS, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_DISABLE, PAD_OUT_LOW);
}

static void spi_tx_dma_handler(void)
{
    GDMA_ClearINTPendingBit(SPI_TX_DMA_CHANNEL_NUM, GDMA_INT_Transfer);
    IO_PRINT_INFO0("spi_tx_dma_handler");
    /* It is recommended to post the os msg to the task thread for data processing. */
}

static void spi_rx_dma_handler(void)
{
    GDMA_ClearINTPendingBit(SPI_RX_DMA_CHANNEL_NUM, GDMA_INT_Transfer);
    /* It is recommended to post the os msg to the task thread for data processing. */

    IO_PRINT_INFO0("spi_rx_dma_handler");
    for (uint16_t i = 0; i < READ_BUF_LEN; i++)
    {
        IO_PRINT_INFO2("spi_rx_dma_handler: readbuf[%d] 0x%x", i, readbuf[i]);
    }
    GDMA_Cmd(SPI_RX_DMA_CHANNEL_NUM, ENABLE);
}

/**
  * @brief  Initialize SPI peripheral.
  * @param   No parameter.
  * @return  void
  */
static void driver_spi_init(void)
{
    SPI_InitTypeDef SPI_InitStruct;
    uint32_t actual_mhz;
    int32_t ret;

#if defined (CONFIG_SOC_SERIES_RTL8773D)
    /*
        If spi0_hs clock set 40M, cpu freq must greater than 120M.
        If spi0_hs clock set 20M, cpu freq must greater than 80M.
    */
    ret = pm_cpu_freq_set(120, &actual_mhz);

    /* If choose pll as spi0 clock source, enable pll4 in 160M, div2 80MHz */
    pll4_enable_cko1();

    /* SPI0 clock source switch to pll clock */
    RCC_SPIClkSourceSwitch(SPI_MST, SPI_CLOCK_SOURCE_PLL);
    RCC_SPIClkDivConfig(SPI_MST, SPI_CLOCK_DIV_2);
#endif
#if defined(TARGET_RTL87X3E) || defined(CONFIG_SOC_SERIES_RTL8773E)
    ret = pm_cpu_freq_set(100, &actual_mhz);

    /* If choose pll as spi0 clock source, enable pll1 in 200M, div2 100MHz*/
#if defined(TARGET_RTL87X3E)
    set_clock_output(CLK_SRC_PLL1, true);
#else
    pm_pll_enable(CLK_SRC_PLL1);
#endif

    /* SPI0 clock source switch to pll clock */
    RCC_SPIClkSourceSwitch(SPI_MST, SPI_CLOCK_SOURCE_PLL);
    RCC_SPIClkDivConfig(SPI_MST, SPI_CLOCK_DIV_2);
#endif
#if defined (CONFIG_SOC_SERIES_RTL87X3G)
    uint32_t pll_actual_mhz;
    ret = pm_cpu_freq_set(100, &actual_mhz);

    /* If choose pll as spi1 clock source, enable pll1 in 200M, div2 100MHz*/
    clk_register_pre_hook(CLOCK_SPI1_MASTER, 200);
    SPI_ClkSourceSwitch(SPI_MST, SPI_CLOCK_SOURCE_PLL1);
    SPI_ClkDivConfig(SPI_MST, SPI_CLOCK_DIVIDER_2);
    clk_register_post_hook(CLOCK_SPI1_MASTER, 200, &pll_actual_mhz);
#endif

    IO_PRINT_TRACE2("driver_spi_init: spi hs improve cpu freq, ret %d, actual_mhz %d", ret, actual_mhz);

    /* Open SPI0 clock */
    RCC_PeriphClockCmd(APBPeriph_SPI, APBPeriph_SPI_CLOCK, ENABLE);

    /* SPI_HS only support master*/
    SPI_StructInit(&SPI_InitStruct);
    SPI_InitStruct.SPI_Direction = SPI_Direction_FullDuplex;
    SPI_InitStruct.SPI_DataSize = SPI_DataSize_8b;
    SPI_InitStruct.SPI_CPOL = SPI_CPOL_High;
    SPI_InitStruct.SPI_CPHA = SPI_CPHA_1Edge;
    SPI_InitStruct.SPI_BaudRatePrescaler =
        2; /* max clock : clk src(80 or 100) / 2 = 40M or 50MHz */
    SPI_InitStruct.SPI_RxThresholdLevel = 0;
    SPI_InitStruct.SPI_FrameFormat = SPI_Frame_Motorola;
#ifdef CONFIG_SOC_SERIES_RTL87X3G
    SPI_InitStruct.SPI_TxWaterlevel        =
        16;     //Adjust waterlevel due to MSIZE, waterlevel = tx fifo size - msize
    SPI_InitStruct.SPI_RxWaterlevel        =
        15;     //Adjust waterlevel due to MSIZE, waterlevel = msize - 1
#else
    SPI_InitStruct.SPI_Mode = SPI_Mode_Master;
    /* If spi0 clock greater than 10M, SPI_RxSampleDly need to be set 1*/
    SPI_InitStruct.SPI_RxSampleDly = 1;
    SPI_InitStruct.SPI_TxWaterlevel        =
        25;     //Adjust waterlevel due to MSIZE, waterlevel < tx fifo size - msize
    SPI_InitStruct.SPI_RxWaterlevel        =
        31;     //Adjust waterlevel due to MSIZE, waterlevel = msize - 1
#endif

    /* detect receive data */
    SPI_Init(SPI_HS_MST, &SPI_InitStruct);
    SPI_Cmd(SPI_HS_MST, ENABLE);

#ifdef CONFIG_SOC_SERIES_RTL87X3G
    SPI_SetRxSampleDly(SPI_HS_MST, 1);
#endif

    for (uint16_t i = 0; i < SEND_BUF_LEN; i++)
    {
        sendbuf[i] = i;
    }

    RCC_PeriphClockCmd(APBPeriph_GDMA, APBPeriph_GDMA_CLOCK, ENABLE);
    /*--------------GDMA init-----------------------------*/
    GDMA_InitTypeDef GDMA_InitStruct;
    GDMA_StructInit(&GDMA_InitStruct);
    GDMA_InitStruct.GDMA_ChannelNum      = SPI_TX_DMA_CHANNEL_NUM;
    GDMA_InitStruct.GDMA_DIR             = GDMA_DIR_MemoryToPeripheral;
    GDMA_InitStruct.GDMA_BufferSize      = DMA_BUFFER_SIZE;
    GDMA_InitStruct.GDMA_SourceInc       = DMA_SourceInc_Inc;
    GDMA_InitStruct.GDMA_DestinationInc  = DMA_DestinationInc_Fix;
    GDMA_InitStruct.GDMA_SourceDataSize  = GDMA_DataSize_Byte;
    GDMA_InitStruct.GDMA_DestinationDataSize = GDMA_DataSize_Byte;
    GDMA_InitStruct.GDMA_SourceAddr      = (uint32_t)sendbuf;
#ifdef CONFIG_SOC_SERIES_RTL87X3G
    GDMA_InitStruct.GDMA_SourceMsize      = GDMA_Msize_16;
    GDMA_InitStruct.GDMA_DestinationMsize = GDMA_Msize_16;
    GDMA_InitStruct.GDMA_DestinationAddr = (uint32_t)SPI_HS_MST->SPI_DR;
#else
    GDMA_InitStruct.GDMA_SourceMsize      = GDMA_Msize_32;
    GDMA_InitStruct.GDMA_DestinationMsize = GDMA_Msize_32;
    GDMA_InitStruct.GDMA_DestinationAddr = (uint32_t)SPI_HS_MST->DR;
#endif
    GDMA_InitStruct.GDMA_DestHandshake = DMA_Handshake_SPI_MST_TX;

    GDMA_Init(SPI_TX_DMA_CHANNEL, &GDMA_InitStruct);

    RamVectorTableUpdate(SPI_TX_DMA_VECTOR, spi_tx_dma_handler);
    GDMA_INTConfig(SPI_TX_DMA_CHANNEL_NUM, GDMA_INT_Transfer, ENABLE);

    /*-----------------GDMA IRQ init-------------------*/
    NVIC_InitTypeDef nvic_init_struct;
    nvic_init_struct.NVIC_IRQChannel         = SPI_TX_DMA_IRQ;
    nvic_init_struct.NVIC_IRQChannelCmd      = (FunctionalState)ENABLE;
    nvic_init_struct.NVIC_IRQChannelPriority = 3;
    NVIC_Init(&nvic_init_struct);

    for (uint16_t i = 0; i < READ_BUF_LEN; i++)
    {
        readbuf[i] = 0;
    }

    /*--------------GDMA init-----------------------------*/
    GDMA_StructInit(&GDMA_InitStruct);
    GDMA_InitStruct.GDMA_ChannelNum      = SPI_RX_DMA_CHANNEL_NUM;
    GDMA_InitStruct.GDMA_DIR             = GDMA_DIR_PeripheralToMemory;//GDMA_DIR_PeripheralToMemory
    GDMA_InitStruct.GDMA_BufferSize      = DMA_BUFFER_SIZE;
    GDMA_InitStruct.GDMA_SourceInc       = DMA_SourceInc_Fix;
    GDMA_InitStruct.GDMA_DestinationInc  = DMA_DestinationInc_Inc;
    GDMA_InitStruct.GDMA_SourceDataSize  = GDMA_DataSize_Byte;
    GDMA_InitStruct.GDMA_DestinationDataSize = GDMA_DataSize_Byte;
#ifdef CONFIG_SOC_SERIES_RTL87X3G
    GDMA_InitStruct.GDMA_SourceMsize      = GDMA_Msize_16;
    GDMA_InitStruct.GDMA_DestinationMsize = GDMA_Msize_16;
    GDMA_InitStruct.GDMA_SourceAddr      = (uint32_t)SPI_HS_MST->SPI_DR;
#else
    GDMA_InitStruct.GDMA_SourceMsize      = GDMA_Msize_32;
    GDMA_InitStruct.GDMA_DestinationMsize = GDMA_Msize_32;
    GDMA_InitStruct.GDMA_SourceAddr      = (uint32_t)SPI_HS_MST->DR;
#endif
    GDMA_InitStruct.GDMA_DestinationAddr = (uint32_t)(readbuf);
    GDMA_InitStruct.GDMA_SourceHandshake = DMA_Handshake_SPI_MST_RX;

    GDMA_Init(SPI_RX_DMA_CHANNEL, &GDMA_InitStruct);

    RamVectorTableUpdate(SPI_RX_DMA_VECTOR, spi_rx_dma_handler);
    GDMA_INTConfig(SPI_RX_DMA_CHANNEL_NUM, GDMA_INT_Transfer, ENABLE);

    /*-----------------GDMA IRQ init-------------------*/
    nvic_init_struct.NVIC_IRQChannel         = SPI_RX_DMA_IRQ;
    nvic_init_struct.NVIC_IRQChannelCmd      = (FunctionalState)ENABLE;
    nvic_init_struct.NVIC_IRQChannelPriority = 3;
    NVIC_Init(&nvic_init_struct);

    /*-----------------start to receive data-----------*/
    SPI_GDMACmd(SPI_HS_MST, SPI_GDMAReq_Rx, DISABLE);
    SPI_GDMACmd(SPI_HS_MST, SPI_GDMAReq_Rx, ENABLE);
    GDMA_Cmd(SPI_RX_DMA_CHANNEL_NUM, ENABLE);

    SPI_GDMACmd(SPI_HS_MST, SPI_GDMAReq_Tx, DISABLE);
    SPI_GDMACmd(SPI_HS_MST, SPI_GDMAReq_Tx, ENABLE);
    GDMA_Cmd(SPI_TX_DMA_CHANNEL_NUM, ENABLE); //SEND DATA
}

/**
  * @brief  demo code of operation about SPI.
  * @param   No parameter.
  * @return  void
  */
void spi0_hs_dma_demo(void)
{
    /* Configure PAD and pinmux firstly! */
    board_spi_init();

    /* Initialize SPI peripheral */
    driver_spi_init();
}

/** @} */ /* End of group SPI_Demo_Exported_Functions */
/** @} */ /* End of group SPI_DEMO */

