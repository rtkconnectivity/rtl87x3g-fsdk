/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if F_APP_WIFI_SPI_MAP_SUPPORT
#include <string.h>
#include "trace.h"
#include "rtl876x_rcc.h"
#include "rtl876x_spi.h"
#include "rtl876x_nvic.h"
#include "vector_table.h"
#include "section.h"
#include "rtl876x_gdma.h"
#include "rtl876x_pinmux.h"
#include "dma_channel.h"
#include "pm.h"
#include "app_spi_data_parser.h"
#include "app_gui.h"
#include "section.h"
#include "board.h"

/*============================================================================*
 *                              Macros
 *============================================================================*/


#define SPI_MASTER_CLOCK_KHZ             10000 //10MHz\


#define SPI_CLK_SLAVE                    SPI0_CLK_SLAVE
#define SPI_MO_SLAVE                     SPI0_SI_SLAVE
#define SPI_MI_SLAVE                     SPI0_SO_SLAVE
#define SPI_SS_N_0_SLAVE                 SPI0_SS_N_0_SLAVE

#define SPI_SLAVE                        SPI0
#define SPI_SLAVE_VECTORn                SPI0_VECTORn
#define SPI_SLAVE_IRQn                   SPI0_IRQn
#define APBPeriph_SPI_CLOCK              APBPeriph_SPI0_CLOCK
#define APBPeriph_SPI                    APBPeriph_SPI0

#define DMA_Handshake_SPI_SLAVE_RX       GDMA_Handshake_SPI0_RX

#define MULTI_BLOCK_DMA_CHANNEL_NUM     multi_block_dma_ch_num
#define MULTI_BLOCK_DMA_CHANNEL         DMA_CH_BASE(multi_block_dma_ch_num)
#define MULTI_BLOCK_DMA_IRQ             DMA_CH_IRQ(multi_block_dma_ch_num)

//#define         MULTI_BLOCK_NUM                     15
/*============================================================================*
 *                              Variables
 *============================================================================*/
P_CALLBACK p_spi_console_callback = NULL;
static uint32_t GDMA_SendBuffer ;
static uint8_t *GDMA_RecvBuffer;


static GDMA_LLIDef GDMA_LLIStruct[MULTI_BLOCK_NUM];
static uint8_t multi_block_dma_ch_num = 0xa5;

uint8_t *start_read_buf = (uint8_t *)PSRAM_RX_BUF0_ADDR;
static uint8_t *current_read_buf = 0;
static uint8_t spi_slave_rx_ch_num = 0x55;

/*============================================================================*
 *                              Functions
 *============================================================================*/
static void multi_block_dma_handler(void);
static void board_spi_init(void)
{
    Pinmux_Config(PIN_SPI_SCK, SPI_CLK_SLAVE);
    Pinmux_Config(PIN_SPI_MOSI, SPI_MO_SLAVE);
    Pinmux_Config(PIN_SPI_MISO, SPI_MI_SLAVE);
    Pinmux_Config(PIN_SPI_CS, SPI_SS_N_0_SLAVE);

    Pad_Config(PIN_SPI_SCK, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_DISABLE,
               PAD_OUT_HIGH);
    Pad_Config(PIN_SPI_MOSI, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_DISABLE,
               PAD_OUT_HIGH);
    Pad_Config(PIN_SPI_MISO, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_DISABLE,
               PAD_OUT_HIGH);
    Pad_Config(PIN_SPI_CS, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_DISABLE, PAD_OUT_HIGH);
}

static void spi0_handler(void)
{
    uint8_t len = 0;
    uint8_t idx = 0;
    uint8_t fifo_count = 0;
    uint8_t SPI_ReadINTBuf[16] = {0, 0, 0, 0};

    if (SPI_GetINTStatus(SPI0, SPI_INT_RXF) == SET)
    {
        len = SPI_GetRxFIFOLen(SPI0);
        IO_PRINT_WARN0("spi0_handler:SPI_INT_RXF ");
        SPI_ClearINTPendingBit(SPI0, SPI_INT_RXF);
        for (idx = 0; idx < len; idx++)
        {
            /* must read all data in receive FIFO , otherwise cause SPI_INT_RXF interrupt again */
            SPI_ReadINTBuf[idx] = SPI_ReceiveData(SPI0);
            IO_PRINT_INFO2("spi0_handler: SPI_ReadINTBuf[%d] 0x%x", idx, SPI_ReadINTBuf[idx]);
        }
    }
    if (SPI_GetINTStatus(SPI0, SPI_INT_RXO) == SET)
    {
        len = SPI_GetRxFIFOLen(SPI0);
        IO_PRINT_WARN0("spi0_handler:SPI_INT_RXO ");
        SPI_ClearINTPendingBit(SPI0, SPI_INT_RXO);
    }
    if (SPI_GetINTStatus(SPI0, SPI_INT_RIG) == SET)
    {
        IO_PRINT_INFO0("SPI_INT_RIG!");
        SPI_INTConfig(SPI0, SPI_INT_RIG, DISABLE);
    }
}
static void driver_slave_spi_init(void)
{
    RCC_PeriphClockCmd(APBPeriph_SPI, APBPeriph_SPI_CLOCK, ENABLE);

    SPI_InitTypeDef  SPI_InitStructure;
    SPI_StructInit(&SPI_InitStructure);

    SPI_InitStructure.SPI_Direction          = SPI_Direction_RxOnly;
    SPI_InitStructure.SPI_Mode               = SPI_Mode_Slave;
    SPI_InitStructure.SPI_DataSize           = SPI_DataSize_8b;
    SPI_InitStructure.SPI_CPOL               = SPI_CPOL_Low;
    SPI_InitStructure.SPI_CPHA               = SPI_CPHA_1Edge;

    SPI_InitStructure.SPI_RxWaterlevel       =
        31; //Adjust waterlevel due to MSIZE, rxwaterlevel = rxmsize - 1

    SPI_Init(SPI_SLAVE, &SPI_InitStructure);
    SPI_Cmd(SPI_SLAVE, ENABLE);

    RamVectorTableUpdate(SPI0_VECTORn, spi0_handler);
    /* detect receive data */
    SPI_INTConfig(SPI0, SPI_INT_RXO, DISABLE);
    //  SPI_INTConfig(SPI0, SPI_INT_RIG, ENABLE);
    /* Config SPI interrupt */
    NVIC_InitTypeDef NVIC_InitStruct;
    NVIC_InitStruct.NVIC_IRQChannel = SPI0_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPriority = 3;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);
}

/** @} */ /* End of group GDMA_MULTIBLOCK_Exported_Variables */

/*============================================================================*
 *                              Functions
 *============================================================================*/
/** @defgroup GDMA_Multiblock_Demo_Exported_Functions Gdma multiblock Demo Exported Functions
  * @brief
  * @{
  */

/**
  * @brief  Initialize GDMA peripheral.
  * @param   No parameter.
  * @return  void
  */
RAM_TEXT_SECTION
static void dma_multiblock_init(void)
{
    uint16_t i, j = 0;
    RCC_PeriphClockCmd(APBPeriph_GDMA, APBPeriph_GDMA_CLOCK, ENABLE);
    GDMA_InitTypeDef GDMA_InitStruct;

    IO_PRINT_INFO1("dma_multiblock_init GDMA_channel_get_active_mask=  0x%x",
                   GDMA_channel_get_active_mask);

    if (multi_block_dma_ch_num == 0xa5)
    {
        if (!GDMA_channel_request(&multi_block_dma_ch_num, multi_block_dma_handler, true))
        {
            return;
        }
    }
    IO_PRINT_INFO1(" dma_multiblock_init multi_block_dma_ch_num = %d !", multi_block_dma_ch_num);

    /*--------------initialize test buffer---------------------*/
    GDMA_SendBuffer = (uint32_t)SPI_SLAVE->DR;
    GDMA_RecvBuffer = start_read_buf;

    GDMA_StructInit(&GDMA_InitStruct);
    GDMA_InitStruct.GDMA_ChannelNum      = MULTI_BLOCK_DMA_CHANNEL_NUM;
    GDMA_InitStruct.GDMA_DIR             = GDMA_DIR_PeripheralToMemory;
    GDMA_InitStruct.GDMA_BufferSize      = TEST_SIZE;//determine total transfer size
    GDMA_InitStruct.GDMA_SourceInc       = DMA_SourceInc_Fix;
    GDMA_InitStruct.GDMA_DestinationInc  = DMA_DestinationInc_Inc;
    GDMA_InitStruct.GDMA_SourceDataSize  = GDMA_DataSize_Byte;
    GDMA_InitStruct.GDMA_DestinationDataSize = GDMA_DataSize_Byte;
    GDMA_InitStruct.GDMA_SourceMsize      = GDMA_Msize_32;
    GDMA_InitStruct.GDMA_DestinationMsize = GDMA_Msize_32;
    GDMA_InitStruct.GDMA_SourceAddr      = (uint32_t)GDMA_SendBuffer;
    GDMA_InitStruct.GDMA_DestinationAddr = (uint32_t)GDMA_RecvBuffer;
    GDMA_InitStruct.GDMA_SourceHandshake     = DMA_Handshake_SPI_SLAVE_RX;
    GDMA_InitStruct.GDMA_Multi_Block_Mode = LLI_TRANSFER;
    GDMA_InitStruct.GDMA_Multi_Block_En = 1;
    GDMA_InitStruct.GDMA_Multi_Block_Struct = (uint32_t)GDMA_LLIStruct;

    for (int i = 0; i < MULTI_BLOCK_NUM; i++)
    {
        if (i == (MULTI_BLOCK_NUM - 1))
        {
            //GDMA_LLIStruct[i].LLP=0;
            GDMA_LLIStruct[i].SAR = (uint32_t)GDMA_SendBuffer;
            GDMA_LLIStruct[i].DAR = (uint32_t)(GDMA_RecvBuffer + i * TEST_SIZE);
            GDMA_LLIStruct[i].LLP = (uint32_t)&GDMA_LLIStruct[0];// go back to start
            /* configure low 32 bit of CTL register */
            GDMA_LLIStruct[i].CTL_LOW = BIT(0)
                                        | (GDMA_InitStruct.GDMA_DestinationDataSize << 1)
                                        | (GDMA_InitStruct.GDMA_SourceDataSize << 4)
                                        | (GDMA_InitStruct.GDMA_DestinationInc << 7)
                                        | (GDMA_InitStruct.GDMA_SourceInc << 9)
                                        | (GDMA_InitStruct.GDMA_DestinationMsize << 11)
                                        | (GDMA_InitStruct.GDMA_SourceMsize << 14)
                                        | (GDMA_InitStruct.GDMA_DIR << 20)
                                        | (GDMA_InitStruct.GDMA_Multi_Block_Mode & LLP_SELECTED_BIT);
            /* configure high 32 bit of CTL register */
            GDMA_LLIStruct[i].CTL_HIGH = GDMA_InitStruct.GDMA_BufferSize;
        }
        else
        {
            GDMA_LLIStruct[i].SAR = (uint32_t)GDMA_SendBuffer;
            GDMA_LLIStruct[i].DAR = (uint32_t)(GDMA_RecvBuffer + i * TEST_SIZE);
            GDMA_LLIStruct[i].LLP = (uint32_t)&GDMA_LLIStruct[i + 1];
            /* configure low 32 bit of CTL register */
            GDMA_LLIStruct[i].CTL_LOW = BIT(0)
                                        | (GDMA_InitStruct.GDMA_DestinationDataSize << 1)
                                        | (GDMA_InitStruct.GDMA_SourceDataSize << 4)
                                        | (GDMA_InitStruct.GDMA_DestinationInc << 7)
                                        | (GDMA_InitStruct.GDMA_SourceInc << 9)
                                        | (GDMA_InitStruct.GDMA_DestinationMsize << 11)
                                        | (GDMA_InitStruct.GDMA_SourceMsize << 14)
                                        | (GDMA_InitStruct.GDMA_DIR << 20)
                                        | (GDMA_InitStruct.GDMA_Multi_Block_Mode & LLP_SELECTED_BIT);
            /* configure high 32 bit of CTL register */
            GDMA_LLIStruct[i].CTL_HIGH = GDMA_InitStruct.GDMA_BufferSize;
        }
    }
    GDMA_Init(MULTI_BLOCK_DMA_CHANNEL, &GDMA_InitStruct);

    /*-----------------GDMA IRQ init-------------------*/
    NVIC_InitTypeDef nvic_init_struct;
    nvic_init_struct.NVIC_IRQChannel         = MULTI_BLOCK_DMA_IRQ;
    nvic_init_struct.NVIC_IRQChannelCmd      = (FunctionalState)ENABLE;
    nvic_init_struct.NVIC_IRQChannelPriority = 3;
    NVIC_Init(&nvic_init_struct);

    GDMA_INTConfig(MULTI_BLOCK_DMA_CHANNEL_NUM, GDMA_INT_Block, ENABLE);
    // GDMA_Cmd(MULTI_BLOCK_DMA_CHANNEL_NUM, ENABLE);
}
void spi_dma_deinit(void)
{
    SPI_GDMACmd(SPI_SLAVE, SPI_GDMAReq_Rx, DISABLE);
    SPI_INTConfig(SPI0, SPI_INT_RXO, DISABLE);
    GDMA_INTConfig(MULTI_BLOCK_DMA_CHANNEL_NUM, GDMA_INT_Block, DISABLE);
    GDMA_Cmd(MULTI_BLOCK_DMA_CHANNEL_NUM, DISABLE);
    /* disable SPI GDMA Rx Function */
}

/**
* @brief  GDMA interrupt handler function.
* @param   No parameter.
* @return  void
*/
uint32_t cnt_dma = 0;

RAM_TEXT_SECTION
static void multi_block_dma_handler(void)
{
    cnt_dma++;
    GDMA_ClearAllTypeINT(MULTI_BLOCK_DMA_CHANNEL_NUM);
    IO_PRINT_INFO1("multi_block_dma_handler! cnt_dma %d des_addr:%x des_addr_start:%x ", cnt_dma);
    if (p_spi_console_callback)
    {
        p_spi_console_callback(EVT_DATA_IND, 0, TEST_SIZE);
    }
}

static void spi_dma_rx_data(uint8_t *p_recv_buf, uint16_t len)
{
    /* Enable SPI GDMA Rx Function */
    SPI_GDMACmd(SPI_SLAVE, SPI_GDMAReq_Rx, DISABLE);
    SPI_GDMACmd(SPI_SLAVE, SPI_GDMAReq_Rx, ENABLE);
    GDMA_Cmd(MULTI_BLOCK_DMA_CHANNEL_NUM, ENABLE);
    SPI_INTConfig(SPI0, SPI_INT_RXO, ENABLE);
}

bool spi_slave_rx_dma_hs_init(P_CALLBACK p_callback)
{
    p_spi_console_callback = p_callback;
    IO_PRINT_INFO0("spi_slave_rx_dma_hs_init");

    uint32_t required_mhz = 0;

    board_spi_init();

    driver_slave_spi_init();

    //spi_slave_read_dma_init();
    dma_multiblock_init();
#ifdef CONFIG_SOC_SERIES_RTL8773E
    /* need to adjust slow clk to 2.5MHz when spi master clk > 5MHz */
    if (SPI_MASTER_CLOCK_KHZ > 5000)
    {
        required_mhz = 4;
    }
#endif

    pm_cpu_slow_freq_set(required_mhz);

    /*-----------------start to read data-----------*/
    spi_dma_rx_data(current_read_buf, TEST_SIZE);
    return p_spi_console_callback(EVT_OPENED, NULL, 0);
}
#endif

