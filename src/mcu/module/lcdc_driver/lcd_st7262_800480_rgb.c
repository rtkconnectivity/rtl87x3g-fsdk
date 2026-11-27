/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */
#include "app_gui.h"
#if (TARGET_LCD_DEVICE == LCD_DEVICE_ST7262_RGB)
#include "lcd_st7262_800480_rgb.h"
#include "rtl_lcdc_edpi.h"
#include "rtl_lcdc.h"
#include "rtl876x_pinmux.h"
#include "rtl876x_rcc.h"
#include "mem_config.h"
#include "platform_utils.h"
#include "hal_gpio.h"
#include "board.h"

#define LCDC_DMA_CHANNEL_NUM              0
#define LCDC_DMA_CHANNEL_INDEX            LCDC_DMA_Channel0

void lcd_vdd_init(void)
{
    hal_gpio_init();
    hal_gpio_init_pin(LCDC_VDD, GPIO_TYPE_AON, GPIO_DIR_OUTPUT, GPIO_PULL_DOWN);
    hal_gpio_set_level(LCDC_VDD, GPIO_LEVEL_LOW);
}

void lcd_set_vdd(bool set)
{
    if (set)
    {
        hal_gpio_set_level(LCDC_VDD, GPIO_LEVEL_HIGH);
    }
    else
    {
        hal_gpio_set_level(LCDC_VDD, GPIO_LEVEL_LOW);
    }
}

void lcd_disp_init(void)
{
    hal_gpio_init();
    hal_gpio_init_pin(LCD_DISP, GPIO_TYPE_AON, GPIO_DIR_OUTPUT, GPIO_PULL_DOWN);
    hal_gpio_set_level(LCD_DISP, GPIO_LEVEL_LOW);
}

void lcd_set_disp(bool set)
{
    if (set)
    {
        hal_gpio_set_level(LCD_DISP, GPIO_LEVEL_HIGH);
    }
    else
    {
        hal_gpio_set_level(LCD_DISP, GPIO_LEVEL_LOW);
    }
}

void lcd_backlight_init(void)
{
    hal_gpio_init();
    hal_gpio_init_pin(LCD_BACKLIGHT, GPIO_TYPE_AON, GPIO_DIR_OUTPUT, GPIO_PULL_DOWN);
    hal_gpio_set_level(LCD_BACKLIGHT, GPIO_LEVEL_LOW);
}

void lcd_set_backlight(bool set)
{
    if (set)
    {
        hal_gpio_set_level(LCD_BACKLIGHT, GPIO_LEVEL_HIGH);
    }
    else
    {
        hal_gpio_set_level(LCD_BACKLIGHT, GPIO_LEVEL_LOW);
    }
}

void rtk_lcd_hal_set_reset(bool reset)
{
    if (reset)
    {
        lcd_set_vdd(false);
    }
    else
    {
        lcd_set_vdd(true);
    }
}

extern void LCDC_DMA_Infinite_Buf_Update(uint8_t *G1_SAR_buf, uint8_t *G2_SAR_buf);
static void st7265_dma_init(uint8_t *init_buffer)
{
    LCDC_DMA_InitTypeDef LCDC_DMA_InitStruct = {0};
    LCDC_DMA_StructInit(&LCDC_DMA_InitStruct);
    LCDC_DMA_InitStruct.LCDC_DMA_ChannelNum          = LCDC_DMA_CHANNEL_NUM;
    LCDC_DMA_InitStruct.LCDC_DMA_DIR                 = LCDC_DMA_DIR_PeripheralToMemory;
    LCDC_DMA_InitStruct.LCDC_DMA_SourceInc           = LCDC_DMA_SourceInc_Inc;
    LCDC_DMA_InitStruct.LCDC_DMA_DestinationInc      = LCDC_DMA_DestinationInc_Fix;
    LCDC_DMA_InitStruct.LCDC_DMA_SourceDataSize      = LCDC_DMA_DataSize_Word;
    LCDC_DMA_InitStruct.LCDC_DMA_DestinationDataSize = LCDC_DMA_DataSize_Word;
    LCDC_DMA_InitStruct.LCDC_DMA_SourceMsize         = LCDC_DMA_Msize_8;
    LCDC_DMA_InitStruct.LCDC_DMA_DestinationMsize    = LCDC_DMA_Msize_8;
    LCDC_DMA_InitStruct.LCDC_DMA_SourceAddr          = 0;

    LCDC_DMA_InitStruct.LCDC_DMA_Multi_Block_Mode   =
        LLI_TRANSFER;
    LCDC_DMA_InitStruct.LCDC_DMA_Multi_Block_En     = 1;
    LCDC_DMA_InitStruct.LCDC_DMA_Multi_Block_Struct  = LCDC_DMA_LINKLIST_REG_BASE + 0x50;
    LCDC_DMA_Init(LCDC_DMA_CHANNEL_INDEX, &LCDC_DMA_InitStruct);

    LCDC_SET_GROUP1_BLOCKSIZE(ST7262_800480_LCD_WIDTH * ST7262_DRV_PIXEL_BITS / 8);
    LCDC_SET_GROUP2_BLOCKSIZE(ST7262_800480_LCD_WIDTH * ST7262_DRV_PIXEL_BITS / 8);

    LCDC_DMALLI_InitTypeDef LCDC_DMA_LLI_Init = {0};

    LCDC_DMA_LLI_Init.g1_source_addr = (uint32_t)init_buffer;
    LCDC_DMA_LLI_Init.g2_source_addr = (uint32_t)((uint32_t)init_buffer + ST7262_800480_LCD_WIDTH *
                                                  ST7262_DRV_PIXEL_BITS / 8);
    LCDC_DMA_LLI_Init.g1_sar_offset = ST7262_800480_LCD_WIDTH * ST7262_DRV_PIXEL_BITS / 8 * 2;
    LCDC_DMA_LLI_Init.g2_sar_offset = ST7262_800480_LCD_WIDTH * ST7262_DRV_PIXEL_BITS / 8 * 2;

    LCDC_DMA_Infinite_Buf_Update((uint8_t *)init_buffer,
                                 (uint8_t *)init_buffer + ST7262_800480_LCD_WIDTH *
                                 ST7262_DRV_PIXEL_BITS / 8);
    LCDC_DMA_LinkList_Init(&LCDC_DMA_LLI_Init,
                           &LCDC_DMA_InitStruct);

    LCDC_ClearDmaFifo();
    LCDC_ClearTxPixelCnt();

    LCDC_SwitchMode(LCDC_AUTO_MODE);
    LCDC_SwitchDirect(LCDC_TX_MODE);

    LCDC_SetTxPixelLen(ST7262_800480_LCD_WIDTH * ST7262_800480_LCD_HEIGHT);
#if LV_USE_GPU_RTK_PPE
    LCDC_ForceBurst(ENABLE);
#endif
    LCDC_ForceBurst(ENABLE);
    LCDC_Cmd(ENABLE);

    LCDC_DMA_SetSourceAddress(LCDC_DMA_CHANNEL_INDEX, (uint32_t)init_buffer);

    LCDC_DMA_MultiBlockCmd(ENABLE);

    LCDC_DMAChannelCmd(LCDC_DMA_CHANNEL_NUM, ENABLE);

    LCDC_DmaCmd(ENABLE);
    LCDC_AutoWriteCmd(ENABLE);
}

static void lcd_pad_and_clk_init(void)
{
    RCC_DisplayClockConfig(DISPLAY_CLOCK_SOURCE_PLL1, DISPLAY_CLOCK_DIV_1);//PLL1:200M
    LCDC_Clock_Cfg(ENABLE);
    RCC_PeriphClockCmd(APBPeriph_DISP, APBPeriph_DISP_CLOCK, ENABLE);

    Pad_Config(LCDC_DATA0, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA1, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA2, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA3, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA4, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA5, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA6, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA7, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA8, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA9, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA10, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA11, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA12, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA13, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA14, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA15, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA16, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA17, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA18, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA19, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA20, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA21, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA22, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_DATA23, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);

    Pad_Config(LCDC_RGB_WRCLK, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE,
               PAD_OUT_HIGH);
    Pad_Config(LCDC_HSYNC, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_VSYNC, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);
    Pad_Config(LCDC_CSN_DE, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_UP, PAD_OUT_DISABLE, PAD_OUT_HIGH);

    Pad_HighSpeedFuncSel(LCDC_DATA0, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA1, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA2, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA3, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA4, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA5, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA6, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA7, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA8, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA9, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA10, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA11, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA12, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA13, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA14, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA15, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA16, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA17, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA18, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA19, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA20, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA21, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA22, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_DATA23, HS_Func0);

    Pad_HighSpeedFuncSel(LCDC_RGB_WRCLK, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_HSYNC, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_VSYNC, HS_Func0);
    Pad_HighSpeedFuncSel(LCDC_CSN_DE, HS_Func0);

    Pad_HighSpeedMuxSel(LCDC_DATA0, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA1, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA2, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA3, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA4, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA5, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA6, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA7, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA8, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA9, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA10, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA11, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA12, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA13, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA14, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA15, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA16, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA17, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA18, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA19, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA20, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA21, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA22, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_DATA23, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_RGB_WRCLK, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_HSYNC, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_VSYNC, FROM_CORE_DOMAIN);
    Pad_HighSpeedMuxSel(LCDC_CSN_DE, FROM_CORE_DOMAIN);

    lcd_vdd_init();
    lcd_disp_init();
    lcd_backlight_init();
    lcd_set_vdd(true);
    platform_delay_ms(10);
    lcd_set_disp(true);

}

void rtk_lcd_hal_init(void)
{
    lcd_pad_and_clk_init();
    LCDC_InitTypeDef lcdc_init = {0};
    lcdc_init.LCDC_Interface = LCDC_IF_DPI;
    lcdc_init.LCDC_PixelInputFormat = LCDC_INPUT_RGB565;
    lcdc_init.LCDC_PixelOutputFormat = LCDC_OUTPUT_RGB888;
    lcdc_init.LCDC_PixelBitSwap = LCDC_SWAP_BYPASS;
    lcdc_init.LCDC_GroupSel = 0;
    lcdc_init.LCDC_DmaThreshold = 112;
    lcdc_init.LCDC_InfiniteModeEn = 1;
    LCDC_Init(&lcdc_init);

    uint32_t HSA = 4, HFP = 8, HBP = 8, HACT = ST7262_800480_LCD_WIDTH;
    uint32_t VSA = 4, VFP = 8, VBP = 8, VACT = ST7262_800480_LCD_HEIGHT;

    LCDC_eDPICfgTypeDef eDPICfg = {0};
    eDPICfg.eDPI_ClockDiv = 8;
    eDPICfg.eDPI_HoriSyncWidth = HSA;
    eDPICfg.eDPI_VeriSyncHeight = VSA;
    eDPICfg.eDPI_AccumulatedHBP = HSA + HBP;
    eDPICfg.eDPI_AccumulatedVBP = VSA + VBP;
    eDPICfg.eDPI_AccumulatedActiveW = HSA + HBP + HACT;
    eDPICfg.eDPI_AccumulatedActiveH = VSA + VBP + VACT;
    eDPICfg.eDPI_TotalWidth = HSA + HBP + HACT + HFP;
    eDPICfg.eDPI_TotalHeight = VSA + VBP + VACT + VFP;
    eDPICfg.eDPI_HoriSyncPolarity = 0;
    eDPICfg.eDPI_VeriSyncPolarity = 0;
    eDPICfg.eDPI_DataEnPolarity = 1;
    eDPICfg.eDPI_LineIntMask = 1;
    eDPICfg.eDPI_ColorMap = EDPI_PIXELFORMAT_RGB888;
    eDPICfg.eDPI_OperateMode = 0;
    eDPICfg.eDPI_LcdArc = 0;
    eDPICfg.eDPI_ShutdnPolarity = 0;
    eDPICfg.eDPI_ColorModePolarity = 0;
    eDPICfg.eDPI_ShutdnEn = 0;
    eDPICfg.eDPI_ColorModeEn = 0;
    eDPICfg.eDPI_UpdateCfgEn = 0;
    eDPICfg.eDPI_TearReq = 0;
    eDPICfg.eDPI_Halt = 0;
    eDPICfg.eDPI_CmdMaxLatency = 0;
    eDPICfg.eDPI_LineBufferPixelThreshold = eDPICfg.eDPI_TotalWidth / 2;

    EDPI_Init(&eDPICfg);

    //*******************************/
    uint8_t *pixel = (uint8_t *)PSRAM_FRAME_BUF1_ADDR;
#if ST7262_DRV_PIXEL_BITS == 24
    for (uint32_t i = 0; i < ST7262_800480_LCD_WIDTH * ST7262_800480_LCD_HEIGHT * 3; i = i + 3)
    {
        pixel[i] = 0xFF;
        pixel[i + 1] = 0;
        pixel[i + 2] = 0;
    }
#endif
#if ST7262_DRV_PIXEL_BITS == 16
    for (uint32_t i = 0; i < ST7262_800480_LCD_WIDTH * ST7262_800480_LCD_HEIGHT * 2; i = i + 2)
    {
        pixel[i] = 0x00;
        pixel[i + 1] = 0x00;
    }
#endif

    rtk_lcd_hal_update_framebuffer((uint8_t *)PSRAM_FRAME_BUF1_ADDR,
                                   ST7262_800480_LCD_WIDTH * ST7262_800480_LCD_HEIGHT);
    platform_delay_ms(250);
    lcd_set_backlight(true);
}
static bool flush_first = true;

void rtk_lcd_hal_update_framebuffer(uint8_t *buf, uint32_t len)
{
    if (flush_first == true)
    {
        st7265_dma_init(buf);
        flush_first = false;
    }
    else
    {
        LCDC_DMA_Infinite_Buf_Update(buf,
                                     (uint8_t *)buf + ST7262_800480_LCD_WIDTH * ST7262_DRV_PIXEL_BITS / 8);
    }
}

void rtk_lcd_hal_start_transfer(uint8_t *buf, uint32_t len)
{
    return;
}

void rtk_lcd_hal_transfer_done(void)
{
    return;
}

void rtk_lcd_hal_set_window(uint16_t xStart, uint16_t yStart, uint16_t w, uint16_t h)
{
    return;
}

uint32_t rtk_lcd_hal_get_width(void)
{
    return ST7262_800480_LCD_WIDTH;
}

uint32_t rtk_lcd_hal_get_height(void)
{
    return ST7262_800480_LCD_HEIGHT;
}

uint32_t rtk_lcd_hal_get_pixel_bits(void)
{
    return ST7262_DRV_PIXEL_BITS;
}

#endif
