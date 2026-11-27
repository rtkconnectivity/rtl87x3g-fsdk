/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if F_APP_SPI_ROLE_MASTER
#include "app_spi_api.h"
#include "rtl876x_rcc.h"
#include "rtl876x_spi.h"
#include "rtl876x_nvic.h"
#include "rtl876x_pinmux.h"
#include "rtl876x_gdma.h"
#include "os_sync.h"
#include "vector_table.h"
#include "dma_channel.h"
#include "trace.h"
#include "pm.h"
#include "io_debug.h"
#include "hal_gpio.h"
#include "hal_gpio_int.h"
#include "section.h"

#include "stdlib.h"

#include "app_dlps.h"
#include "app_frame_ring.h"
#include "app_spi_common.h"
#include "app_util.h"
#include "app_cmd.h"
#include "app_msg.h"
#include "app_timer.h"
#include "board.h"

#define SPI_40M_SUPPORT 0
#if SPI_40M_SUPPORT
#include "clock_manager.h"
#endif

static uint8_t sendbuf[SPI_XMIT_SIZE];

static uint8_t spi_tx_seq = 0;
static uint8_t spi_tx_dma_ch_num = 0xa5;
#if APP_SPI_USE_FIXED_DMA_CHANNEL
static uint8_t spi_rx_dma_ch_num = APP_SPI_FIXED_CHANNEL;
#else
static uint8_t spi_rx_dma_ch_num = 0xa5;
#endif
static bool spi_master_init_flag = false;
static bool app_spi_master_idle = true;

#define SPI_TX_DMA_CHANNEL_NUM     spi_tx_dma_ch_num
#define SPI_TX_DMA_CHANNEL         DMA_CH_BASE(spi_tx_dma_ch_num)
#define SPI_TX_DMA_IRQ             DMA_CH_IRQ(spi_tx_dma_ch_num)
#define SPI_RX_DMA_CHANNEL_NUM     spi_rx_dma_ch_num
#define SPI_RX_DMA_CHANNEL         DMA_CH_BASE(spi_rx_dma_ch_num)
#define SPI_RX_DMA_IRQ             DMA_CH_IRQ(spi_rx_dma_ch_num)
#define SPI_RX_DMA_VECTOR          DMA_CH_VECTOR(spi_rx_dma_ch_num)

static T_FRAME_RING ring_recv_mgr;
static T_FRAME_RING ring_send_mgr;

static void app_spi_master_tx_dma_handler(void);
static void app_spi_master_rx_dma_handler(void);
static void app_spi_master_kick_tx(void);

void app_spi_master_dma_trigger(void);

/* Copy the oldest queued TX frame into sendbuf and start a transaction, but only
 * when the SPI is idle. Called from the send path (thread) and from the DMA-done
 * ISR (to drain the next queued frame), so the idle check + claim runs under
 * os_lock. Does nothing if a transaction is in flight or the send ring is empty;
 * the in-flight transaction's completion will kick the next frame. */
static void app_spi_master_kick_tx(void)
{
    uint32_t s = os_lock();
    if (!app_spi_master_idle)
    {
        os_unlock(s);
        return;
    }

    if (!app_frame_ring_read_copy(&ring_send_mgr, sendbuf))
    {
        /* nothing queued */
        os_unlock(s);
        return;
    }

    app_spi_master_idle = false;
    os_unlock(s);

    app_spi_master_dma_trigger();
}

T_SPI_SEND_ERR_CODE app_spi_master_send_raw_data(uint8_t *p_data, uint16_t len)
{
    APP_PRINT_INFO0("app_spi_master_send_raw_data");

    if (len > SPI_XMIT_SIZE)
    {
        return SPI_SEND_ERR_LEN;
    }

    void *wBuf;
    app_frame_ring_get_write_buf(&ring_send_mgr, &wBuf);

    uint8_t *p_ring_buf = (uint8_t *)wBuf;
    memset(p_ring_buf, 0, SPI_XMIT_SIZE);

    if (p_data != NULL)
    {
        memcpy(p_ring_buf, p_data, len);
    }

    app_frame_ring_set_write_done(&ring_send_mgr);

    app_spi_master_kick_tx();

    return SPI_SEND_SUC;
}

#if 0
void app_spi_master_handle_raw_data(uint8_t *p_data, uint16_t len)
{
    APP_PRINT_INFO0("app_spi_master_hadnle_raw_data");

    if (len > SPI_XMIT_SIZE)
    {
        return;
    }

    uint8_t *p_packed_data = NULL;
    p_packed_data = malloc(len);
    if (p_data == NULL)
    {
        return;
    }
    memcpy(p_data, sendbuf, len);
    app_wifi_transfer_handle_raw_data(p_data, len);
    free(p_data);
}
#endif

uint8_t app_spi_master_send_data(uint16_t cmd_id, uint8_t *p_data, uint16_t len)
{
    /* Bump the seq for every call so a gap at the RX end still flags a lost frame.
     * A frame dropped by the ring on overflow already carries its seq (stamped at
     * enqueue below), so its loss shows up as a seq gap at RX just the same. */
    spi_tx_seq++;
    if (spi_tx_seq == 0)
    {
        spi_tx_seq = 1;
    }
    APP_PRINT_INFO1("app_spi_master_send_data: spi_tx_seq 0x%x", spi_tx_seq);

    uint16_t total_len = len + 6;
    if (p_data != NULL)
    {
        if (len == 0 || total_len > SPI_XMIT_SIZE)
        {
            return SPI_SEND_ERR_LEN;
        }
    }

    void *wBuf;
    app_frame_ring_get_write_buf(&ring_send_mgr, &wBuf);

    uint8_t *p_ring_buf = (uint8_t *)wBuf;
    memset(p_ring_buf, 0, SPI_XMIT_SIZE);

    p_ring_buf[0] = CMD_SYNC_BYTE;
    p_ring_buf[1] = spi_tx_seq;
    p_ring_buf[2] = (uint8_t)(len + 2);
    p_ring_buf[3] = (uint8_t)((len + 2) >> 8);
    p_ring_buf[4] = (uint8_t)cmd_id;
    p_ring_buf[5] = (uint8_t)(cmd_id >> 8);

    if (p_data != NULL)
    {
        memcpy(&p_ring_buf[6], p_data, len);
    }

    p_ring_buf[SPI_XMIT_SIZE - 1] = app_util_calc_checksum(&p_ring_buf[1], SPI_XMIT_SIZE - 2);

    app_frame_ring_set_write_done(&ring_send_mgr);

    app_spi_master_kick_tx();

    return SPI_SEND_SUC;
}

void app_spi_master_cmd_set_parser(void)
{
    uint8_t err_code = 0;
    uint8_t check_sum = 0;
    uint16_t cmd_len = 0;
    uint8_t rx_seq = 0;
    uint8_t *p_data = NULL;

    if (!app_frame_ring_readable(&ring_recv_mgr))
    {
        err_code = 1;
        goto ERR;
    }

    p_data = malloc(SPI_XMIT_SIZE);
    if (p_data == NULL)
    {
        err_code = 2;
        goto ERR;
    }

    if (!app_frame_ring_read_copy(&ring_recv_mgr, p_data))
    {
        err_code = 1;
        goto ERR;
    }

#if F_APP_WIFI_SPI_CMD
    if (p_data[0] == 0x54 && p_data[1] == 0x58)
    {
        cmd_len = (uint16_t)(p_data[2] | (p_data[3] << 8));
        APP_PRINT_INFO1("app_spi_master_cmd_set_parser: %b", TRACE_BINARY(cmd_len + 8, p_data));
#if 0
        app_wifi_transfer_handle_raw_data(p_data, SPI_XMIT_SIZE);
#endif
    }
    else
#endif
    {
        if (p_data[0] == SPI_CMD_SYNC_INVALID)
        {
            err_code = 5;
            goto ERR;
        }

        if (p_data[0] != CMD_SYNC_BYTE)
        {
            err_code = 3;
            goto ERR;
        }

        check_sum = app_util_calc_checksum(&p_data[1], SPI_XMIT_SIZE - 2);
        if (p_data[SPI_XMIT_SIZE - 1] != check_sum)
        {
            err_code = 4;
            goto ERR;
        }
        rx_seq = p_data[1];
        cmd_len = (uint16_t)(p_data[2] | (p_data[3] << 8));
        app_handle_cmd_set(&p_data[4], cmd_len, CMD_PATH_SPI, rx_seq, 0); //from cmd_id
    }



    free(p_data);
    return;
ERR:
    APP_PRINT_ERROR1("app_spi_master_cmd_set_parser: err_code -%d", err_code);
    if (p_data != NULL)
    {
        free(p_data);
    }
}

static void app_spi_master_board_init(void)
{
    Pinmux_Config(PIN_MASTER_SPI0_SCK, SPI0_CLK_MASTER);
    Pinmux_Config(PIN_MASTER_SPI0_MOSI, SPI0_MO_MASTER);
    Pinmux_Config(PIN_MASTER_SPI0_MISO, SPI0_MI_MASTER);
    Pinmux_Config(PIN_MASTER_SPI0_CS, SPI0_SS_N_0_MASTER);
    Pad_Config(PIN_MASTER_SPI0_SCK, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_DISABLE,
               PAD_OUT_LOW);
    Pad_Config(PIN_MASTER_SPI0_MOSI, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_DISABLE,
               PAD_OUT_LOW);
    Pad_Config(PIN_MASTER_SPI0_MISO, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_DISABLE,
               PAD_OUT_LOW);
    Pad_Config(PIN_MASTER_SPI0_CS, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_DISABLE,
               PAD_OUT_LOW);
}

static void app_spi_master_pad_pull_up(void)
{
    Pad_Config(PIN_MASTER_SPI0_SCK, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE,
               PAD_OUT_LOW);
    Pad_Config(PIN_MASTER_SPI0_MOSI, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE,
               PAD_OUT_LOW);
    Pad_Config(PIN_MASTER_SPI0_MISO, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE,
               PAD_OUT_LOW);
    Pad_Config(PIN_MASTER_SPI0_CS, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE,
               PAD_OUT_LOW);
}

static void app_spi_master_driver_init(void)
{
#if SPI_40M_SUPPORT
    /* If choose pll as spi0 clock source, config pll */
    ActiveMux_InitType mux_config = {.mux_enable = true};
    mux_config.mux_sel = CKO1_PLL4;
    mux_config.mux_src = CKO1_PLL4_SRC;
    /* PLL4 set up 160M due to dsp */
    set_active_clock_mux_output(mux_config);
    /* SPI0 clock source switch to pll clock */
    RCC_SPIClkSourceSwitch(SPI0, SPI_CLOCK_SOURCE_PLL);
#endif
    RCC_PeriphClockCmd(APBPeriph_SPI0, APBPeriph_SPI0_CLOCK, ENABLE);
    SPI_InitTypeDef  SPI_InitStructure;
    SPI_StructInit(&SPI_InitStructure);
    SPI_InitStructure.SPI_Direction   = SPI_Direction_FullDuplex;
#if (CONFIG_SOC_SERIES_RTL87X3G == 1)
#else
    SPI_InitStructure.SPI_Mode        = SPI_Mode_Master;
#endif

    SPI_InitStructure.SPI_DataSize    = SPI_DataSize_8b;
    SPI_InitStructure.SPI_CPHA        = SPI_CPHA_1Edge;

#if F_APP_WIFI_SPI_CMD
    SPI_InitStructure.SPI_CPOL        = SPI_CPOL_Low;
    SPI_InitStructure.SPI_BaudRatePrescaler  = 2;
    /* If spi0 clock greater than 10M, SPI_RxSampleDly need to be set 1*/
    SPI_InitStructure.SPI_RxSampleDly = 1;
#else
    SPI_InitStructure.SPI_CPOL        = SPI_CPOL_High;
    SPI_InitStructure.SPI_BaudRatePrescaler  = 10;
#endif
    SPI_InitStructure.SPI_FrameFormat = SPI_Frame_Motorola;
    SPI_InitStructure.SPI_TxDmaEn             = ENABLE;
    SPI_InitStructure.SPI_RxDmaEn             = ENABLE;

    SPI_InitStructure.SPI_TxWaterlevel        = 46;
    SPI_InitStructure.SPI_RxWaterlevel        = 31;
    SPI_Init(SPI0, &SPI_InitStructure);
    SPI_Cmd(SPI0, ENABLE);
}

static void app_spi_master_dma_tx_init(void)
{
    sendbuf[0] = SPI_CMD_SYNC_INVALID;
    RCC_PeriphClockCmd(APBPeriph_GDMA, APBPeriph_GDMA_CLOCK, ENABLE);

    GDMA_InitTypeDef GDMA_InitStruct;
    GDMA_StructInit(&GDMA_InitStruct);
    GDMA_InitStruct.GDMA_ChannelNum      = SPI_TX_DMA_CHANNEL_NUM;
    GDMA_InitStruct.GDMA_DIR             = GDMA_DIR_MemoryToPeripheral;//GDMA_DIR_MemoryToPeripheral
    GDMA_InitStruct.GDMA_BufferSize      = SPI_XMIT_SIZE;
    GDMA_InitStruct.GDMA_SourceInc       = DMA_SourceInc_Inc;
    GDMA_InitStruct.GDMA_DestinationInc  = DMA_DestinationInc_Fix;
    GDMA_InitStruct.GDMA_SourceDataSize  = GDMA_DataSize_Byte;
    GDMA_InitStruct.GDMA_DestinationDataSize = GDMA_DataSize_Byte;
#if (CONFIG_SOC_SERIES_RTL87X3G == 1)
    GDMA_InitStruct.GDMA_SourceMsize      = GDMA_Msize_1;
    GDMA_InitStruct.GDMA_DestinationMsize = GDMA_Msize_1;
    GDMA_InitStruct.GDMA_DestinationAddr = (uint32_t)SPI0->SPI_DR;
#else
    GDMA_InitStruct.GDMA_SourceMsize      = GDMA_Msize_16;
    GDMA_InitStruct.GDMA_DestinationMsize = GDMA_Msize_16;
    GDMA_InitStruct.GDMA_DestinationAddr = (uint32_t)SPI0->DR;
#endif
    GDMA_InitStruct.GDMA_SourceAddr      = (uint32_t)sendbuf;
    GDMA_InitStruct.GDMA_DestHandshake = GDMA_Handshake_SPI0_TX;
    GDMA_Init(SPI_TX_DMA_CHANNEL, &GDMA_InitStruct);
    GDMA_INTConfig(SPI_TX_DMA_CHANNEL_NUM, GDMA_INT_Transfer, ENABLE);

    NVIC_InitTypeDef nvic_init_struct;
    nvic_init_struct.NVIC_IRQChannel         = SPI_TX_DMA_IRQ;
    nvic_init_struct.NVIC_IRQChannelCmd      = (FunctionalState)ENABLE;
    nvic_init_struct.NVIC_IRQChannelPriority = 3;
    NVIC_Init(&nvic_init_struct);
}

static void app_spi_master_dma_rx_init(void *readbuf)
{
    RCC_PeriphClockCmd(APBPeriph_GDMA, APBPeriph_GDMA_CLOCK, ENABLE);

    GDMA_InitTypeDef GDMA_InitStruct;
    GDMA_StructInit(&GDMA_InitStruct);
    GDMA_InitStruct.GDMA_ChannelNum      = SPI_RX_DMA_CHANNEL_NUM;
    GDMA_InitStruct.GDMA_DIR             = GDMA_DIR_PeripheralToMemory;//GDMA_DIR_PeripheralToMemory
    GDMA_InitStruct.GDMA_BufferSize      = SPI_XMIT_SIZE;
    GDMA_InitStruct.GDMA_SourceInc       = DMA_SourceInc_Fix;
    GDMA_InitStruct.GDMA_DestinationInc  = DMA_DestinationInc_Inc;
    GDMA_InitStruct.GDMA_SourceDataSize  = GDMA_DataSize_Byte;
    GDMA_InitStruct.GDMA_DestinationDataSize = GDMA_DataSize_Byte;
#if (CONFIG_SOC_SERIES_RTL87X3G == 1)
    GDMA_InitStruct.GDMA_SourceMsize      = GDMA_Msize_1;
    GDMA_InitStruct.GDMA_DestinationMsize = GDMA_Msize_1;
    GDMA_InitStruct.GDMA_SourceAddr      = (uint32_t)SPI0->SPI_DR;
#else
    GDMA_InitStruct.GDMA_SourceMsize      = GDMA_Msize_32;
    GDMA_InitStruct.GDMA_DestinationMsize = GDMA_Msize_32;
    GDMA_InitStruct.GDMA_SourceAddr      = (uint32_t)SPI0->DR;
#endif
    GDMA_InitStruct.GDMA_DestinationAddr = (uint32_t)(readbuf);
    GDMA_InitStruct.GDMA_SourceHandshake = GDMA_Handshake_SPI0_RX;
    GDMA_Init(SPI_RX_DMA_CHANNEL, &GDMA_InitStruct);
#if APP_SPI_USE_FIXED_CHANNEL
    RamVectorTableUpdate(SPI_RX_DMA_VECTOR, app_spi_master_rx_dma_handler);
#endif
    GDMA_INTConfig(SPI_RX_DMA_CHANNEL_NUM, GDMA_INT_Transfer, ENABLE);

    NVIC_InitTypeDef nvic_init_struct;
    nvic_init_struct.NVIC_IRQChannel         = SPI_RX_DMA_IRQ;
    nvic_init_struct.NVIC_IRQChannelCmd      = (FunctionalState)ENABLE;
    nvic_init_struct.NVIC_IRQChannelPriority = 3;
    NVIC_Init(&nvic_init_struct);
}

void app_spi_master_dma_trigger(void)
{
    app_spi_disable_dlps(APP_SPI_RX_BIT);
    app_spi_disable_dlps(APP_SPI_TX_BIT);
#if F_APP_WIFI_SPI_CMD
    hal_gpio_set_level(PIN_M2S_GPIO, GPIO_LEVEL_LOW);
#else
    hal_gpio_set_level(PIN_M2S_GPIO, GPIO_LEVEL_HIGH);
#endif
}

ISR_TEXT_SECTION
static void app_spi_master_gpio_cb(uint32_t context)
{
    hal_gpio_irq_disable(PIN_S2M_GPIO);
    uint8_t pin_index = (uint32_t)context;
    T_GPIO_LEVEL gpio_level = hal_gpio_get_input_level(pin_index);

    if (gpio_level == GPIO_LEVEL_HIGH)
    {
        GDMA_Cmd(SPI_RX_DMA_CHANNEL_NUM, ENABLE);
        GDMA_Cmd(SPI_TX_DMA_CHANNEL_NUM, ENABLE); //SEND DATA
    }
    hal_gpio_irq_enable(PIN_S2M_GPIO);
}

static void app_spi_master_gpio_init(void)
{
    hal_gpio_init();
    hal_gpio_int_init();

#if F_APP_WIFI_SPI_CMD
    hal_gpio_init_pin(PIN_M2S_GPIO, GPIO_TYPE_CORE, GPIO_DIR_OUTPUT, GPIO_PULL_UP);
    hal_gpio_set_level(PIN_M2S_GPIO, GPIO_LEVEL_HIGH);
#else
    hal_gpio_init_pin(PIN_M2S_GPIO, GPIO_TYPE_CORE, GPIO_DIR_OUTPUT, GPIO_PULL_DOWN);
    hal_gpio_set_level(PIN_M2S_GPIO, GPIO_LEVEL_LOW);
#endif


    hal_gpio_init_pin(PIN_S2M_GPIO, GPIO_TYPE_CORE, GPIO_DIR_INPUT, GPIO_PULL_DOWN);
    hal_gpio_set_up_irq(PIN_S2M_GPIO, GPIO_IRQ_EDGE, GPIO_IRQ_ACTIVE_HIGH, false);
    hal_gpio_register_isr_callback(PIN_S2M_GPIO, app_spi_master_gpio_cb, PIN_S2M_GPIO);
    hal_gpio_irq_enable(PIN_S2M_GPIO);
}

void app_spi_master_init(void)
{
    uint8_t freq_handle = 0;
    uint32_t actual_mhz = 0;
    pm_cpu_freq_req(&freq_handle, 80, &actual_mhz);

    void *recv_bufs[FRAME_RING_SLOT_NUM];
    for (uint8_t i = 0; i < FRAME_RING_SLOT_NUM; i++)
    {
        recv_bufs[i] = malloc(SPI_XMIT_SIZE);
    }
    app_frame_ring_init(&ring_recv_mgr, recv_bufs, SPI_XMIT_SIZE);
    void *wBuf;
    app_frame_ring_get_write_buf(&ring_recv_mgr, &wBuf);

    void *send_bufs[FRAME_RING_SLOT_NUM];
    for (uint8_t i = 0; i < FRAME_RING_SLOT_NUM; i++)
    {
        send_bufs[i] = malloc(SPI_XMIT_SIZE);
    }
    app_frame_ring_init(&ring_send_mgr, send_bufs, SPI_XMIT_SIZE);

    app_spi_master_gpio_init();
    app_spi_master_board_init();
    app_spi_master_driver_init();

    if (!GDMA_channel_request(&spi_tx_dma_ch_num, app_spi_master_tx_dma_handler, true))
    {
        APP_PRINT_ERROR0("app_spi_master_init: tx channel request fail");
        return;
    }
#if APP_SPI_USE_FIXED_CHANNEL
    // Register dma rx callback in app_spi_master_dma_rx_init by RamVectorTableUpdate
#else
    if (!GDMA_channel_request(&spi_rx_dma_ch_num, app_spi_master_rx_dma_handler, true))
    {
        APP_PRINT_ERROR0("app_spi_master_init: rx channel request fail");
        return;
    }
#endif

    app_spi_master_dma_tx_init();
    app_spi_master_dma_rx_init(wBuf);
    spi_master_init_flag = true;

    APP_PRINT_INFO0("app_spi_master_init");
}

static void app_spi_master_tx_dma_handler(void)
{
#if F_APP_WIFI_SPI_CMD
    memset(sendbuf, 0, SPI_XMIT_SIZE);
#endif
    GDMA_SetSourceAddress(SPI_TX_DMA_CHANNEL, (uint32_t)sendbuf);
    GDMA_ClearINTPendingBit(SPI_TX_DMA_CHANNEL_NUM, GDMA_INT_Transfer);
    app_spi_enable_dlps(APP_SPI_TX_BIT);
    if (app_spi_is_transmit_done())
    {
        app_spi_master_idle = true;
        app_spi_master_kick_tx();
    }
}

static void app_spi_master_rx_dma_handler(void)
{
    GDMA_ClearINTPendingBit(SPI_RX_DMA_CHANNEL_NUM, GDMA_INT_Transfer);

    app_frame_ring_set_write_done(&ring_recv_mgr);

    app_spi_msg_send(IO_SPI_MASTER_DATA_IN, NULL);
    void *wBuf;
    app_frame_ring_get_write_buf(&ring_recv_mgr, &wBuf);
    GDMA_SetDestinationAddress(SPI_RX_DMA_CHANNEL, (uint32_t)wBuf);
#if F_APP_WIFI_SPI_CMD
    hal_gpio_set_level(PIN_M2S_GPIO, GPIO_LEVEL_HIGH);
#else
    hal_gpio_set_level(PIN_M2S_GPIO, GPIO_LEVEL_LOW);
#endif
    app_spi_enable_dlps(APP_SPI_RX_BIT);
    if (app_spi_is_transmit_done())
    {
        app_spi_master_idle = true;
        app_spi_master_kick_tx();
    }
}

void app_spi_master_enter_low_power(void)
{
    if (spi_master_init_flag)
    {
        APP_PRINT_INFO0("app_spi_master_enter_low_power");
        app_spi_master_pad_pull_up();
        app_dlps_set_pad_wake_up(PIN_S2M_GPIO, PAD_WAKEUP_POL_HIGH);
    }
}

void app_spi_master_exit_low_power(void)
{
    if (spi_master_init_flag)
    {
        APP_PRINT_INFO0("app_spi_master_exit_low_power");
        void *wBuf;
        app_spi_master_board_init();
        app_spi_master_driver_init();
        app_frame_ring_get_write_buf(&ring_recv_mgr, &wBuf);
        app_spi_master_dma_tx_init();
        app_spi_master_dma_rx_init(wBuf);

        app_dlps_restore_pad(PIN_S2M_GPIO);
    }
}


#endif

