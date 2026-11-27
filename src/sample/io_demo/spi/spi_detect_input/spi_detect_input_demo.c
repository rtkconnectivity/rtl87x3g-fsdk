/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

/*============================================================================*
 *                              Header Files
 *============================================================================*/
#include "string.h"
#include "stdlib.h"
#include "rtl876x_rcc.h"
#include "rtl876x_spi.h"
#include "rtl876x_nvic.h"
#include "rtl876x_pinmux.h"
#include "rtl876x_gdma.h"
#include "dma_channel.h"
#include "trace.h"
#include "os_task.h"
#include "os_msg.h"
#include "os_timer.h"
#include "pwm.h"

#define PIN_SPI1_MISO               P0_3

#define SPI_FREQ                                400000
#define SPI_CLOCK_DIV                           (40000000 / SPI_FREQ)
#define IO_DEMO_EVENT_QUEUE_SIZE                0x10
#define IO_DEMO_EVENT_SPI_CAL                   0x01
#define SPI_RX_DMA_CHANNEL_NUM                  spi_rx_dma_ch_num
#define SPI_RX_DMA_CHANNEL                      DMA_CH_BASE(spi_rx_dma_ch_num)
#define SPI_RX_DMA_IRQ                          DMA_CH_IRQ(spi_rx_dma_ch_num)
/*
    NOTE:
    This parameter affects the minimum frequency that can be detected.
    The larger the buffer size, the smaller the detectable frequency.
*/
#define SPI_READBUF_SIZE                        10 * 1024       //10k, it must be a multiple of 4.
#define SPI_READBUF_MAX_INDEX                   (SPI_READBUF_SIZE / 4 - 1)
#define SPI_READBUF_DETECT_MAX_BIT_NUM          (SPI_READBUF_SIZE / 2 * 8)
#define SPI_DETECT_MIN_FREQ                     (SPI_FREQ / SPI_READBUF_DETECT_MAX_BIT_NUM)     //Under the current parameter, the minimum frequency that can be detected.

/*
    NOTE:
    This parameter affects the frequency of triggering DMA interrupts for calculations.
    The smaller the parameter, the more frequent the interrupts and calculations.
*/
#define SPI_READBUF_BLOCK_SIZE      256     //It can be divided by the buffer size.
#define SPI_READBUF_BLOCK_CNT       (SPI_READBUF_SIZE / SPI_READBUF_BLOCK_SIZE)


#define FREQ_RESULT_MAX_NUM                 5   //The number of frequency results that can be saved currently.
#define FREQ_RESULT_CAL_AVERAGE_NUM         5   //The number of frequencies used to calculate the average value.

#define DEBUG_SPI_CAL_INPUT         0
#define USE_PWM_INPUT               0

#if (DEBUG_SPI_CAL_INPUT == 1)
#define PIN_SPI1_SCK                P0_1
#define PIN_SPI1_MOSI               P0_2
#define PIN_SPI1_CS                 P1_3
#endif

typedef struct t_spi_detect_input_state
{
    bool first_cal_flag;
    bool first_bit_level;
    bool cal_level;
    uint8_t level_toggle_cnt;
    uint8_t freq_index;
    uint8_t freq_count;
    uint32_t *buf;
    uint32_t buf_index;
    uint32_t total_0;
    uint32_t total_1;
    float freq_average;
    float freq_total;
    float freq_result[FREQ_RESULT_MAX_NUM];
} T_SPI_DETECT_INPUT_STATE;

T_SPI_DETECT_INPUT_STATE *spi_state = NULL;
static void *io_queue_handle;
static void *iodemo_app_task_handle;
static uint8_t spi_rx_dma_ch_num = 0xa5;
static GDMA_LLIDef GDMA_LLIStruct[SPI_READBUF_BLOCK_CNT];
static void spi_rx_dma_handler(void);

#if (USE_PWM_INPUT == 1)
#define SPI_CAL_PWM_SOURCE               (1000000)
#define SPI_CAL_PWM_OUT_PIN              ADC_0

uint32_t pwm_freq[10] = {1000, 1300, 1500, 1900, 2200, 2400, 2800, 3200, 3800, 4000};
uint8_t pwm_freq_index = 0;
uint32_t spi_cal_pwm_low_cnt = 9000;
uint32_t spi_cal_pwm_high_cnt = 1000;
static void *pwm_timer_handle = NULL;
static T_PWM_HANDLE demo_pwm_handle;
#endif

uint8_t spi_cal_cnt(uint32_t data, uint8_t mask_cnt)
{
    uint8_t cnt = 0;

    if (spi_state->cal_level)
    {
        data = ~data;
    }

    if (mask_cnt == 0)
    {
        cnt = __builtin_clz(data);
    }
    else
    {
        data &= (1 << (32 - mask_cnt)) - 1;
        cnt = __builtin_clz(data) - mask_cnt;
    }

    if (spi_state->cal_level)
    {
        spi_state->total_1 += cnt;
    }
    else
    {
        spi_state->total_0 += cnt;
    }

#if (DEBUG_SPI_CAL_INPUT == 1)
    IO_PRINT_INFO6("spi_cal_cnt: cal_level %d data 0x%x mask_cnt %d cnt %d total_1 %d total_0 %d",
                   spi_state->cal_level, data, mask_cnt, cnt, spi_state->total_1, spi_state->total_0);
#endif
    return cnt;
}

bool spi_cal_check_current_word_finish(uint32_t cnt)
{
    if (cnt < 32)
    {
        /* Current level finish, toggle level */
        spi_state->cal_level = !spi_state->cal_level;

        /* Level toggle once */
        spi_state->level_toggle_cnt++;
#if (DEBUG_SPI_CAL_INPUT == 1)
        IO_PRINT_INFO3("spi_cal_check_current_word_finish: cal_level %d level_toggle_cnt %d buf_index %d",
                       spi_state->cal_level, spi_state->level_toggle_cnt, spi_state->buf_index);
#endif
    }
    else
    {
        /* Current level not finish , cal next buf */
        spi_state->buf_index++;
#if (DEBUG_SPI_CAL_INPUT == 1)
        IO_PRINT_INFO1("spi_cal_check_current_word_finish: cal next buf_index %d", spi_state->buf_index);
#endif
        return true;
    }

    return false;
}

bool spi_cal_freq(uint32_t max_index)
{
    uint8_t temp_cnt = 0;

#if (DEBUG_SPI_CAL_INPUT == 1)
    IO_PRINT_INFO3("spi_cal_freq: buf_index %d max_index %d first_cal_flag %d", spi_state->buf_index,
                   max_index, spi_state->first_cal_flag);
#endif
    if ((spi_state->buf_index == 0) || (spi_state->first_cal_flag))
    {
        if (spi_state->buf_index == 0)
        {
            /* Prevent all 0 or all 1 */
            spi_state->first_bit_level = spi_state->buf[0] >> 31;
#if (DEBUG_SPI_CAL_INPUT == 1)
            IO_PRINT_INFO1("spi_cal_freq: first_bit_level %d", spi_state->first_bit_level);
#endif
        }
        while (((spi_state->buf[spi_state->buf_index] == 0x0) && (!spi_state->first_bit_level)) ||
               ((spi_state->buf[spi_state->buf_index] == 0xffffffff) && (spi_state->first_bit_level)))
        {
            spi_state->buf_index++;

            if ((spi_state->buf_index > max_index) || (spi_state->buf_index > SPI_READBUF_MAX_INDEX))
            {
                /* The current frequency (freq) is too small, exceeding the maximum length of the buffer, and will be treated as 0Hz. */
                if ((spi_state->buf_index > SPI_READBUF_MAX_INDEX) && (spi_state->first_cal_flag))
                {

                    spi_state->freq_result[spi_state->freq_index] = 0;
                    spi_state->freq_total += spi_state->freq_result[spi_state->freq_index];
#if (DEBUG_SPI_CAL_INPUT == 1)
                    IO_PRINT_INFO5("spi_cal_freq: freq too small index %d freq %f total_1 %d total_0 %d total_freq %f",
                                   spi_state->freq_index, TRACE_FLOAT(spi_state->freq_result[spi_state->freq_index]),
                                   spi_state->total_1, spi_state->total_0, TRACE_FLOAT(spi_state->freq_total));
#endif
                    spi_state->freq_index++;
                    spi_state->freq_index = spi_state->freq_index % FREQ_RESULT_MAX_NUM;

                    spi_state->freq_count++;

                    if (spi_state->freq_count >= FREQ_RESULT_CAL_AVERAGE_NUM)
                    {
                        spi_state->freq_average = spi_state->freq_total / FREQ_RESULT_CAL_AVERAGE_NUM;
                        spi_state->freq_total = 0;
                        spi_state->freq_count = 0;
                        IO_PRINT_INFO1("spi_cal_freq: freq_average %f", TRACE_FLOAT(spi_state->freq_average));
                    }

                    spi_state->total_1 = 0;
                    spi_state->total_0 = 0;
                    spi_state->level_toggle_cnt = 0;
                }
#if (DEBUG_SPI_CAL_INPUT == 1)
                IO_PRINT_INFO1("spi_cal_freq: drop all buf_index %d", spi_state->buf_index);
#endif
                return false;
            }
        }

#if (DEBUG_SPI_CAL_INPUT == 1)
        IO_PRINT_INFO2("spi_cal_freq: find fisrt word index %d value 0x%x", spi_state->buf_index,
                       spi_state->buf[spi_state->buf_index]);
#endif

        if (!spi_state->first_bit_level)
        {
            /* Drop 0, cal 1 */
            temp_cnt = __builtin_clz(spi_state->buf[spi_state->buf_index]);
            spi_state->cal_level = 1;
            temp_cnt += spi_cal_cnt(spi_state->buf[spi_state->buf_index], temp_cnt);
#if (DEBUG_SPI_CAL_INPUT == 1)
            IO_PRINT_INFO1("spi_cal_freq: drop 0, cal 1, temp_cnt %d", temp_cnt);
#endif
        }
        else
        {
            /* Drop 1, cal 0 */
            temp_cnt = __builtin_clz(~spi_state->buf[spi_state->buf_index]);
            spi_state->cal_level = 0;
            temp_cnt += spi_cal_cnt(spi_state->buf[spi_state->buf_index], temp_cnt);
#if (DEBUG_SPI_CAL_INPUT == 1)
            IO_PRINT_INFO1("spi_cal_freq: drop 1, cal 0, temp_cnt %d", temp_cnt);
#endif
        }

        if (spi_cal_check_current_word_finish(temp_cnt))
        {
            temp_cnt = 0;
        }

        spi_state->first_cal_flag = false;
    }

    while (spi_state->buf_index <= max_index)
    {
        temp_cnt += spi_cal_cnt(spi_state->buf[spi_state->buf_index], temp_cnt);

        if (spi_cal_check_current_word_finish(temp_cnt))
        {
            temp_cnt = 0;
        }

        if (spi_state->level_toggle_cnt == 2)
        {
            if (spi_state->total_1 + spi_state->total_0)
            {
                spi_state->freq_result[spi_state->freq_index] = (float)SPI_FREQ / ((float)spi_state->total_1 +
                                                                                   (float)spi_state->total_0);
                spi_state->freq_total += spi_state->freq_result[spi_state->freq_index];
#if (DEBUG_SPI_CAL_INPUT == 1)
                IO_PRINT_INFO5("spi_cal_freq: index %d freq %f total_1 %d total_0 %d total_freq %f",
                               spi_state->freq_index, TRACE_FLOAT(spi_state->freq_result[spi_state->freq_index]),
                               spi_state->total_1, spi_state->total_0, TRACE_FLOAT(spi_state->freq_total));
#endif
                spi_state->freq_index++;
                spi_state->freq_index = spi_state->freq_index % FREQ_RESULT_MAX_NUM;

                spi_state->freq_count++;

                if (spi_state->freq_count >= FREQ_RESULT_CAL_AVERAGE_NUM)
                {
                    spi_state->freq_average = spi_state->freq_total / FREQ_RESULT_CAL_AVERAGE_NUM;
                    spi_state->freq_total = 0;
                    spi_state->freq_count = 0;
                    IO_PRINT_INFO1("spi_cal_freq: freq_average %f", TRACE_FLOAT(spi_state->freq_average));
                }
            }

            spi_state->total_1 = 0;
            spi_state->total_0 = 0;
            spi_state->level_toggle_cnt = 0;
        }
    }

#if (DEBUG_SPI_CAL_INPUT == 1)
    IO_PRINT_INFO5("spi_cal_freq: finish buf_index %d total_1 %d total_0 %d level_toggle_cnt %d freq_count %d",
                   spi_state->buf_index, spi_state->total_1, spi_state->total_0, spi_state->level_toggle_cnt,
                   spi_state->freq_count);
#endif

    return true;
}

/**
  * @brief  initialization of pinmux settings and pad settings.
  * @param   No parameter.
  * @return  void
  */
static void board_spi_init(void)
{
#if (DEBUG_SPI_CAL_INPUT == 1)
    Pinmux_Config(PIN_SPI1_SCK, SPI1_CLK_MASTER);
    Pinmux_Config(PIN_SPI1_MOSI, SPI1_MO_MASTER);
    Pinmux_Config(PIN_SPI1_CS, SPI1_SS_N_0_MASTER);
#endif
    Pinmux_Config(PIN_SPI1_MISO, SPI1_MI_MASTER);

#if (DEBUG_SPI_CAL_INPUT == 1)
    Pad_Config(PIN_SPI1_SCK, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_ENABLE,
               PAD_OUT_HIGH);
    Pad_Config(PIN_SPI1_MOSI, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_ENABLE,
               PAD_OUT_HIGH);
    Pad_Config(PIN_SPI1_CS, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_ENABLE, PAD_OUT_HIGH);
#endif
    Pad_Config(PIN_SPI1_MISO, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_ENABLE,
               PAD_OUT_HIGH);

}

/**
  * @brief  Initialize SPI peripheral.
  * @param   No parameter.
  * @return  void
  */
static void driver_spi_init(void)
{
    /* turn on SPI clock */
    RCC_PeriphClockCmd(APBPeriph_SPI1, APBPeriph_SPI1_CLOCK, ENABLE);

    SPI_InitTypeDef  SPI_InitStructure;
    SPI_StructInit(&SPI_InitStructure);

    SPI_InitStructure.SPI_Direction   = SPI_Direction_RxOnly;
#ifndef CONFIG_SOC_SERIES_RTL87X3G
    SPI_InitStructure.SPI_Mode        = SPI_Mode_Master;
#endif
    SPI_InitStructure.SPI_DataSize    = SPI_DataSize_32b;
    SPI_InitStructure.SPI_CPOL        = SPI_CPOL_Low;
    SPI_InitStructure.SPI_CPHA        = SPI_CPHA_1Edge;
    SPI_InitStructure.SPI_BaudRatePrescaler  = SPI_CLOCK_DIV;
    SPI_InitStructure.SPI_FrameFormat = SPI_Frame_Motorola;
    SPI_InitStructure.SPI_NDF =  SPI_READBUF_SIZE / 4;
    SPI_InitStructure.SPI_RxWaterlevel        = 1;

    SPI_Init(SPI1, &SPI_InitStructure);
    SPI_Cmd(SPI1, ENABLE);
}

/**
  * @brief  Initialize GDMA peripheral.
  * @param   No parameter.
  * @return  void
  */
static void spi_receive_dma_init(void)
{
    if (!GDMA_channel_request(&spi_rx_dma_ch_num, spi_rx_dma_handler, true))
    {
        IO_PRINT_ERROR0("spi_receive_dma_init: rx channel request fail");
        return;
    }

    RCC_PeriphClockCmd(APBPeriph_GDMA, APBPeriph_GDMA_CLOCK, ENABLE);
    GDMA_InitTypeDef GDMA_InitStruct;
    /*--------------GDMA init-----------------------------*/
    GDMA_StructInit(&GDMA_InitStruct);
    GDMA_InitStruct.GDMA_ChannelNum      = SPI_RX_DMA_CHANNEL_NUM;
    GDMA_InitStruct.GDMA_DIR             = GDMA_DIR_PeripheralToMemory;//GDMA_DIR_PeripheralToMemory
    GDMA_InitStruct.GDMA_BufferSize      = SPI_READBUF_SIZE / 4;
    GDMA_InitStruct.GDMA_SourceInc       = DMA_SourceInc_Fix;
    GDMA_InitStruct.GDMA_DestinationInc  = DMA_DestinationInc_Inc;
    GDMA_InitStruct.GDMA_SourceDataSize  = GDMA_DataSize_Word;
    GDMA_InitStruct.GDMA_DestinationDataSize = GDMA_DataSize_Word;
    GDMA_InitStruct.GDMA_SourceMsize      = GDMA_Msize_1;
    GDMA_InitStruct.GDMA_DestinationMsize = GDMA_Msize_1;
#ifdef CONFIG_SOC_SERIES_RTL87X3G
    GDMA_InitStruct.GDMA_SourceAddr      = (uint32_t)SPI1->SPI_DR;
#else
    GDMA_InitStruct.GDMA_SourceAddr      = (uint32_t)SPI1->DR;
#endif
    GDMA_InitStruct.GDMA_DestinationAddr = (uint32_t)(spi_state->buf);
    GDMA_InitStruct.GDMA_SourceHandshake = GDMA_Handshake_SPI1_RX;
    GDMA_InitStruct.GDMA_Multi_Block_Mode = LLI_TRANSFER;
    GDMA_InitStruct.GDMA_Multi_Block_En = 1;
    GDMA_InitStruct.GDMA_Multi_Block_Struct = (uint32_t)GDMA_LLIStruct;

    for (int i = 0; i < SPI_READBUF_BLOCK_CNT; i++)
    {
        if (i == (SPI_READBUF_BLOCK_CNT - 1))
        {
            GDMA_LLIStruct[i].SAR = GDMA_InitStruct.GDMA_SourceAddr;
            GDMA_LLIStruct[i].DAR = (uint32_t)(&(spi_state->buf[i * (SPI_READBUF_BLOCK_SIZE / 4)]));
            GDMA_LLIStruct[i].LLP = 0;
            /* configure low 32 bit of CTL register */
            GDMA_LLIStruct[i].CTL_LOW = BIT(0)
                                        | (GDMA_InitStruct.GDMA_DestinationDataSize << 1)
                                        | (GDMA_InitStruct.GDMA_SourceDataSize << 4)
                                        | (GDMA_InitStruct.GDMA_DestinationInc << 7)
                                        | (GDMA_InitStruct.GDMA_SourceInc << 9)
                                        | (GDMA_InitStruct.GDMA_DestinationMsize << 11)
                                        | (GDMA_InitStruct.GDMA_SourceMsize << 14)
                                        | (GDMA_InitStruct.GDMA_DIR << 20);
            /* configure high 32 bit of CTL register */
            GDMA_LLIStruct[i].CTL_HIGH = SPI_READBUF_BLOCK_SIZE / 4;
        }
        else
        {
            GDMA_LLIStruct[i].SAR = GDMA_InitStruct.GDMA_SourceAddr;
            GDMA_LLIStruct[i].DAR = (uint32_t)(&(spi_state->buf[i * (SPI_READBUF_BLOCK_SIZE / 4)]));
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
            GDMA_LLIStruct[i].CTL_HIGH = SPI_READBUF_BLOCK_SIZE / 4;
        }
    }

#if (DEBUG_SPI_CAL_INPUT == 1)
    for (int i = 0; i < SPI_READBUF_BLOCK_CNT; i++)
    {
        APP_PRINT_TRACE2("spi_receive_dma_init: LLI index %d DAR 0x%x", i, GDMA_LLIStruct[i].DAR);
    }
#endif

    GDMA_Init(SPI_RX_DMA_CHANNEL, &GDMA_InitStruct);

    GDMA_INTConfig(SPI_RX_DMA_CHANNEL_NUM, GDMA_INT_Block, ENABLE);

    /*-----------------GDMA IRQ init-------------------*/
    NVIC_InitTypeDef nvic_init_struct;
    nvic_init_struct.NVIC_IRQChannel         = SPI_RX_DMA_IRQ;
    nvic_init_struct.NVIC_IRQChannelCmd      = (FunctionalState)ENABLE;
    nvic_init_struct.NVIC_IRQChannelPriority = 3;
    NVIC_Init(&nvic_init_struct);
}

void spi_detect_dma_start(void)
{
#if (DEBUG_SPI_CAL_INPUT == 1)
    APP_PRINT_TRACE0("spi_detect_dma_start");
#endif
    uint8_t send_buf[4] = {1, 2, 3, 4};

    spi_state->first_cal_flag = true;
    spi_state->buf_index = 0;
    spi_state->total_0 = 0;
    spi_state->total_1 = 0;
    spi_state->freq_index = 0;
    spi_state->freq_total = 0;
    spi_state->freq_count = 0;
    spi_state->level_toggle_cnt = 0;

    GDMA_SetLLPMode(SPI_RX_DMA_CHANNEL, 0);
    GDMA_SetLLPAddress(SPI_RX_DMA_CHANNEL, (uint32_t)&GDMA_LLIStruct[0]);
    GDMA_SetLLPMode(SPI_RX_DMA_CHANNEL, LLI_TRANSFER);

    SPI_GDMACmd(SPI1, SPI_GDMAReq_Rx, DISABLE);
    SPI_GDMACmd(SPI1, SPI_GDMAReq_Rx, ENABLE);
    GDMA_Cmd(SPI_RX_DMA_CHANNEL_NUM, ENABLE);

    SPI_SendBuffer(SPI1, send_buf, 1);
}

void spi_detect_check_dma(uint8_t event)
{
    uint32_t current_dma_addr = SPI_RX_DMA_CHANNEL->RSVD1;
    uint32_t start_dma_addr = (uint32_t)(spi_state->buf);

    uint32_t max_index = (current_dma_addr - start_dma_addr) / 4 - 1;

#if (DEBUG_SPI_CAL_INPUT == 1)
    APP_PRINT_TRACE5("spi_detect_check_dma: current_addr 0x%x start_addr 0x%x, max_index %d buf0 0x%x bufmax 0x%x",
                     current_dma_addr, start_dma_addr, max_index, spi_state->buf,
                     &(spi_state->buf[SPI_READBUF_MAX_INDEX]));
#endif
    spi_cal_freq(max_index);

    if (spi_state->buf_index > SPI_READBUF_MAX_INDEX)
    {
        spi_detect_dma_start();
    }
}

/**
  * @brief  IO_Demo Task Handle.
  * @param   No parameter.
  * @return  void
  */
static void io_demo_task(void *param)
{
    uint8_t event = 0;

    spi_detect_dma_start();

    /* loop rx and tx */
    while (1)
    {
        /* rx end */
        if (os_msg_recv(io_queue_handle, &event, 0xFFFFFFFF) == true)
        {
            if (event == IO_DEMO_EVENT_SPI_CAL)
            {
                spi_detect_check_dma(IO_DEMO_EVENT_SPI_CAL);
            }
        }
    }
}

#if (USE_PWM_INPUT == 1)
static void pwm_callback(void *xTimer)
{
    uint32_t cnt = SPI_CAL_PWM_SOURCE / pwm_freq[pwm_freq_index];
    spi_cal_pwm_high_cnt = cnt / 12;
    spi_cal_pwm_low_cnt = cnt - spi_cal_pwm_high_cnt;
    pwm_change_duty_and_frequency(demo_pwm_handle, spi_cal_pwm_high_cnt, spi_cal_pwm_low_cnt);

    IO_PRINT_TRACE5("pwm_callback index %d freq %d cnt %d high %d low %d", pwm_freq_index,
                    pwm_freq[pwm_freq_index], cnt, spi_cal_pwm_high_cnt, spi_cal_pwm_low_cnt);
    pwm_freq_index = (pwm_freq_index + 1) % 10;
}

void spi_detect_init_pwm_input(void)
{
    demo_pwm_handle = pwm_create("demo_pwm", spi_cal_pwm_high_cnt, spi_cal_pwm_low_cnt, false);
    if (demo_pwm_handle == NULL)
    {
        IO_PRINT_ERROR0("driver_pwm_init: Fail to create pwm handle");
        return;
    }

    pwm_pin_config(demo_pwm_handle, SPI_CAL_PWM_OUT_PIN, PWM_FUNC);
    pwm_start(demo_pwm_handle);

    /* Create test_timer */
    if (pwm_timer_handle == NULL)
    {
        if (!os_timer_create(&pwm_timer_handle, "pwm_timer", 1,
                             2000, true, pwm_callback))
        {
            IO_PRINT_ERROR0("spi_detect_input: pwm_timer Create Fail");
        }
    }

    if (!os_timer_start(&pwm_timer_handle))
    {
        IO_PRINT_ERROR0("test_timer Start Fail");
    }
}
#endif
/**
  * @brief  demo code of operation about SPI.
  * @param   No parameter.
  * @return  void
  */
void spi_detect_input(void)
{
    IO_PRINT_INFO2("spi_detect_input: buf size %d detect min freq %d", SPI_READBUF_SIZE,
                   SPI_DETECT_MIN_FREQ);

    spi_state = (T_SPI_DETECT_INPUT_STATE *)calloc(1, sizeof(T_SPI_DETECT_INPUT_STATE));

    if (spi_state == NULL)
    {
        IO_PRINT_ERROR0("spi_detect_input: spi_state malloc failed");
        return;
    }

    spi_state->buf = (uint32_t *)calloc(SPI_READBUF_SIZE, 1);

    if (spi_state->buf == NULL)
    {
        IO_PRINT_ERROR0("spi_detect_input: buf malloc failed");
        return;
    }

    /* Configure PAD and pinmux firstly! */
    board_spi_init();

    /* Initialize SPI peripheral */
    driver_spi_init();

    spi_receive_dma_init();

#if (USE_PWM_INPUT == 1)
    /* Init pwm input */
    spi_detect_init_pwm_input();
#endif

    os_task_create(&iodemo_app_task_handle, "app", io_demo_task, NULL, 384 * 4, 2);

    os_msg_queue_create(&io_queue_handle, "uartRxQ", IO_DEMO_EVENT_QUEUE_SIZE, sizeof(uint8_t));
}

static void spi_rx_dma_handler(void)
{
    uint8_t event = IO_DEMO_EVENT_SPI_CAL;
    GDMA_ClearINTPendingBit(SPI_RX_DMA_CHANNEL_NUM, GDMA_INT_Block);

    if (os_msg_send(io_queue_handle, &event, 0) == false)
    {
        IO_PRINT_ERROR0("spi_rx_dma_handler: Send Queue Error");
    }
}



