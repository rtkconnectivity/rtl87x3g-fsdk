/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if F_APP_HONEY_GUI || F_APP_RVD_FEATURE_SUPPORT
#include "guidef.h"
#include "gui_port.h"
#include "gui_api.h"
#include "string.h"
#include "os_mem.h"
#include "rtl876x_pinmux.h"
#include "rtl_lcdc.h"
#include "guidef.h"

//#include "app_flags.h"
#include "system_status_api.h"
#include "fmc_api_ext.h"
#include "section.h"
#include "rtl_ppe.h"
#include "drv_lcd.h"
#include "app_dlps.h"
#include "app_gui.h"

#if F_APP_GUI_USE_PSRAM
#include "module_psram.h"
#endif

#define LCD_SECTION_HEIGHT                      10

#if F_APP_GUI_RAMLESS
#include "ST77903_400400_RLSPI.h"
#include "module_touch_chsc5432_polling.h"
#else

#endif
bool display_has_installed = false;

#if (F_APP_GUI_USE_PSRAM == 1)
#include <rtl876x_rcc.h>
#include <rtl876x_gdma.h>
#include <dma_channel.h>

static uint32_t current_buffer = PSRAM_FRAME_BUF1_ADDR;
static uint8_t dma_num = 0xa5, copy_num = 0xa5;
static GDMA_LLIDef *GDMA_LLIStruct;
static bool gui_task_work = true;

bool gui_port_dc_lcd_is_work(void)
{
    return gui_task_work;
}

static void rect_copy_by_dma(uint8_t *target, uint8_t *source, uint32_t x,
                             uint32_t y, uint32_t w,
                             uint32_t h, gui_dispdev_t *dc)
{
    uint8_t pixel_size = dc->bit_depth / 8;
    uint32_t dst_start_address = (uint32_t)target;
    uint32_t src_start_address = (uint32_t)source + (x + y * dc->fb_width) * pixel_size;
    uint32_t dma_height = h;
    bool use_LLI = true;

    if ((w == dc->fb_width) || (h == 1))
    {
        use_LLI = false;
    }

    if (use_LLI)
    {
        GDMA_LLIStruct = malloc(h * sizeof(GDMA_LLIDef));
        if (GDMA_LLIStruct == NULL)
        {
            GUI_ASSERT("no ram for LLI");
            return;
        }
        memset(GDMA_LLIStruct, 0, h * sizeof(GDMA_LLIDef));
    }
    RCC_PeriphClockCmd(APBPeriph_GDMA, APBPeriph_GDMA_CLOCK, ENABLE);
    GDMA_ChannelTypeDef *dma_channel = DMA_CH_BASE(copy_num);
    GDMA_InitTypeDef RX_GDMA_InitStruct;
    /*--------------GDMA init-----------------------------*/
    GDMA_StructInit(&RX_GDMA_InitStruct);
    RX_GDMA_InitStruct.GDMA_ChannelNum          = copy_num;
    RX_GDMA_InitStruct.GDMA_BufferSize          = w * h;
    RX_GDMA_InitStruct.GDMA_DIR                 = GDMA_DIR_MemoryToMemory;
    RX_GDMA_InitStruct.GDMA_SourceInc           = DMA_SourceInc_Inc;
    RX_GDMA_InitStruct.GDMA_DestinationInc      = DMA_DestinationInc_Inc;
    RX_GDMA_InitStruct.GDMA_SourceMsize         =
        GDMA_Msize_32;                         // 8 msize for source msize
    RX_GDMA_InitStruct.GDMA_DestinationMsize    =
        GDMA_Msize_32;                         // 8 msize for destiantion msize
    RX_GDMA_InitStruct.GDMA_DestinationDataSize =
        GDMA_DataSize_HalfWord;                   // 32 bit width for destination transaction
    RX_GDMA_InitStruct.GDMA_SourceDataSize      =
        GDMA_DataSize_HalfWord;                   // 32 bit width for source transaction
    RX_GDMA_InitStruct.GDMA_SourceAddr          = (uint32_t)src_start_address;
    RX_GDMA_InitStruct.GDMA_DestinationAddr     = (uint32_t)dst_start_address;

    if (use_LLI)
    {
        RX_GDMA_InitStruct.GDMA_Multi_Block_Mode = LLI_TRANSFER;
        RX_GDMA_InitStruct.GDMA_Multi_Block_En = 1;
        RX_GDMA_InitStruct.GDMA_Multi_Block_Struct = (uint32_t)GDMA_LLIStruct;
    }

    GDMA_Init(dma_channel, &RX_GDMA_InitStruct);
    if (use_LLI)
    {
        for (int i = 0; i < dma_height; i++)
        {
            if (i == dma_height - 1)
            {
                GDMA_LLIStruct[i].SAR = src_start_address + dc->fb_width * i * pixel_size;
                GDMA_LLIStruct[i].DAR = dst_start_address + w * i * pixel_size;
                GDMA_LLIStruct[i].LLP = 0;
                /* configure low 32 bit of CTL register */
                GDMA_LLIStruct[i].CTL_LOW = (BIT(0)
                                             | (RX_GDMA_InitStruct.GDMA_DestinationDataSize << 1)
                                             | (RX_GDMA_InitStruct.GDMA_SourceDataSize << 4)
                                             | (RX_GDMA_InitStruct.GDMA_DestinationInc << 7)
                                             | (RX_GDMA_InitStruct.GDMA_SourceInc << 9)
                                             | (RX_GDMA_InitStruct.GDMA_DestinationMsize << 11)
                                             | (RX_GDMA_InitStruct.GDMA_SourceMsize << 14)
                                             | (RX_GDMA_InitStruct.GDMA_DIR << 20));
                /* configure high 32 bit of CTL register */
                GDMA_LLIStruct[i].CTL_HIGH = w;
            }
            else
            {
                GDMA_LLIStruct[i].SAR = src_start_address + dc->fb_width * i * pixel_size;
                GDMA_LLIStruct[i].DAR = dst_start_address + w * i * pixel_size;
                GDMA_LLIStruct[i].LLP = (uint32_t)&GDMA_LLIStruct[i + 1];
                /* configure low 32 bit of CTL register */
#if CONFIG_SOC_SERIES_RTL87X3G
                GDMA_LLIStruct[i].CTL_LOW = dma_channel->GDMA_CTL_LOWx;
#else
                GDMA_LLIStruct[i].CTL_LOW = dma_channel->CTL_LOW;
#endif
                /* configure high 32 bit of CTL register */
                GDMA_LLIStruct[i].CTL_HIGH = w;
            }
        }
    }

    GDMA_INTConfig(copy_num, GDMA_INT_Transfer, ENABLE);
    GDMA_Cmd(copy_num, ENABLE);
}

static void wait_rect_copy_dma_done(void)
{
    while (GDMA_GetTransferINTStatus(copy_num) != SET);
    GDMA_ClearINTPendingBit(copy_num, GDMA_INT_Transfer);
    if (GDMA_LLIStruct)
    {
        os_mem_free(GDMA_LLIStruct);
        GDMA_LLIStruct = NULL;
    }
}

static void gdma_start_transfer(uint8_t *dst, uint8_t *buf, uint32_t len)
{
    //fmc_flash_set_seq_trans(FMC_FLASH_NOR_IDX0, true);
    RCC_PeriphClockCmd(APBPeriph_GDMA, APBPeriph_GDMA_CLOCK, ENABLE);
    GDMA_ChannelTypeDef *dma_channel = DMA_CH_BASE(dma_num);
//    GDMA_ChannelTypeDef *support_channel = DMA_CH_BASE(support_dma_num);
//    GDMA_InitTypeDef SP_GDMA_InitStruct;
    GDMA_InitTypeDef RX_GDMA_InitStruct;
    /*--------------GDMA init-----------------------------*/
    GDMA_StructInit(&RX_GDMA_InitStruct);
    RX_GDMA_InitStruct.GDMA_ChannelNum          = dma_num;
    RX_GDMA_InitStruct.GDMA_BufferSize          = len / 2;
    RX_GDMA_InitStruct.GDMA_DIR                 = GDMA_DIR_MemoryToMemory;
    RX_GDMA_InitStruct.GDMA_SourceInc           = DMA_SourceInc_Inc;
    RX_GDMA_InitStruct.GDMA_DestinationInc      = DMA_DestinationInc_Inc;
    RX_GDMA_InitStruct.GDMA_SourceMsize         =
        GDMA_Msize_8;                         // 8 msize for source msize
    RX_GDMA_InitStruct.GDMA_DestinationMsize    =
        GDMA_Msize_8;                         // 8 msize for destiantion msize
    RX_GDMA_InitStruct.GDMA_DestinationDataSize =
        GDMA_DataSize_Word;                   // 32 bit width for destination transaction
    RX_GDMA_InitStruct.GDMA_SourceDataSize      =
        GDMA_DataSize_Word;                   // 32 bit width for source transaction
    RX_GDMA_InitStruct.GDMA_SourceAddr          = (uint32_t)buf;
    RX_GDMA_InitStruct.GDMA_DestinationAddr     = (uint32_t)dst;

    GDMA_Init(dma_channel, &RX_GDMA_InitStruct);
    GDMA_INTConfig(dma_num, GDMA_INT_Transfer, ENABLE);
    GDMA_Cmd(dma_num, ENABLE);
}

static void gdma_wait_transfer_done(void)
{
    while (GDMA_GetTransferINTStatus(dma_num) != SET);
    GDMA_ClearINTPendingBit(dma_num, GDMA_INT_Transfer);
}
#endif

void port_gui_lcd_power_on(void)
{
    gui_task_work = true;
#if F_APP_GUI_USE_PSRAM
    app_psram_exit_dlps();
#endif
    drv_lcd_power_on();
}

void port_gui_lcd_power_off(void)
{
    gui_task_work = false;
    drv_lcd_power_off();
}

void port_gui_lcd_update(struct gui_dispdev *dc)
{
#if (ENABLE_TE_FOR_LCD == 1)
    static bool first_frame_read_te_type = true;
    static T_LCDC_TE_TYPE te_type;
#endif

    uint32_t i = dc->section_count;
    uint32_t total_section_cnt = (drv_lcd_get_screen_height() / LCD_SECTION_HEIGHT + ((
                                      drv_lcd_get_screen_height() % LCD_SECTION_HEIGHT) ? 1 : 0));

    void *dst = (void *)(current_buffer + i * dc->fb_width * dc->fb_height * 2);
//    DBG_DIRECT("section:%d",i);
    if (i == 0)
    {
#if (ENABLE_TE_FOR_LCD == 1)
        /*set TE type at each first section*/
        if (first_frame_read_te_type)
        {
            te_type = drv_lcd_get_TE_type();
            first_frame_read_te_type = false;
        }
        drv_lcd_set_TE_type(te_type);
#endif
        gdma_start_transfer(dst, dc->frame_buf,
                            dc->fb_width * dc->fb_height);
    }
    else if (i == total_section_cnt - 1)
    {
        uint32_t last_height = dc->screen_height - dc->section_count * dc->fb_height;
        gdma_wait_transfer_done();
        gdma_start_transfer(dst, dc->frame_buf, dc->fb_width * last_height);
        gdma_wait_transfer_done();

#if (ENABLE_TE_FOR_LCD == 1)
        if (te_type == LCDC_TE_TYPE_SW_TE)
        {
            drv_lcd_te_enable();
            while (!drv_lcd_get_te_trigger_state());
            drv_lcd_set_te_trigger_state(false);
            drv_lcd_te_disable();
        }
#endif

#if (TARGET_LCD_DEVICE == LCD_DEVICE_SH8601Z)
        drv_lcd_transfer_done();
        drv_lcd_set_window(0, 0, dc->screen_width, dc->screen_height);
        drv_lcd_start_transfer((uint8_t *)current_buffer, dc->screen_width * dc->screen_height);
#else
        rtk_lcd_hal_update_framebuffer((uint8_t *)current_buffer, 0);
#endif

        if (current_buffer == PSRAM_FRAME_BUF1_ADDR)
        {
            current_buffer = PSRAM_FRAME_BUF2_ADDR;
        }
        else if (current_buffer == PSRAM_FRAME_BUF2_ADDR)
        {
            current_buffer = PSRAM_FRAME_BUF1_ADDR;
        }
        else
        {
            current_buffer = PSRAM_FRAME_BUF1_ADDR;
        }
    }
    else
    {
        gdma_wait_transfer_done();
        gdma_start_transfer(dst, dc->frame_buf,
                            dc->fb_width * dc->fb_height);
    }
}
static void port_lcd_section_reset(gui_dispdev_t *dc)
{
//to do
}
static void port_virtual_dc_update(gui_dispdev_t *dc)
{
    /*Fix scale value. Should be equal with the value set in function gui_tree_convert_to_img()*/
    float scale = 0.7f;
    uint16_t w = dc->fb_width * scale;
    uint16_t h = dc->fb_height * scale;
    uint16_t byte = dc->bit_depth / 8;

    uint32_t total_section_cnt = (drv_lcd_get_screen_height() / LCD_SECTION_HEIGHT + ((
                                      drv_lcd_get_screen_height() % LCD_SECTION_HEIGHT) ? 1 : 0));
    uint8_t head_offset = sizeof(gui_rgb_data_head_t);
    uint32_t lcd_byte_offset = w * dc->fb_height * dc->section_count * byte;

    if (dc->section_count == 0)
    {
        uint8_t *dst =  dc->shot_buf + head_offset + lcd_byte_offset;
        rect_copy_by_dma(dst, dc->frame_buf, 0, 0, w, dc->fb_height, dc);
    }
    else if (dc->section_count == total_section_cnt - 1)
    {
        uint32_t last_height = dc->screen_height - dc->section_count * dc->fb_height;
        uint8_t *dst = dc->shot_buf + head_offset + lcd_byte_offset;
        wait_rect_copy_dma_done();
        rect_copy_by_dma(dst, dc->frame_buf, 0, 0, w, last_height, dc);

    }
    else
    {
        uint8_t *dst = dc->shot_buf + head_offset + lcd_byte_offset;
        wait_rect_copy_dma_done();
        rect_copy_by_dma(dst, dc->frame_buf, 0, 0, w, dc->fb_height, dc);
    }
}

static struct gui_dispdev dc =
{
    .type = DC_RAMLESS,
    .section = {0, 0, 0, 0},
    .section_count = 0,

    .lcd_update = port_gui_lcd_update,
    .virtual_lcd_update = port_virtual_dc_update,
    .lcd_power_on = port_gui_lcd_power_on,
    .lcd_power_off = port_gui_lcd_power_off,

    .flash_seq_trans_disable = NULL,
    .flash_seq_trans_enable = NULL,
    .reset_lcd_timer = NULL,
    .get_lcd_us = NULL,

    .lcd_te_wait = NULL,
    .lcd_draw_sync = NULL,

};


SHM_DATA_SECTION static uint8_t __attribute__((aligned(4))) disp_write_buff1_port[800 *
            LCD_SECTION_HEIGHT * 2];
SHM_DATA_SECTION static uint8_t __attribute__((aligned(4))) disp_write_buff2_port[800 *
            LCD_SECTION_HEIGHT * 2];

void gui_port_dc_init(void)
{
#if (LCD_INTERFACE == LCD_INTERFACE_LCDC_QSPI)
    lcd_set_dma_ch_num(0);
#endif
#if (F_APP_GUI_USE_PSRAM == 1)
    if (!GDMA_channel_request(&dma_num, NULL, true))
    {
        GUI_ASSERT("no dma for psram");
        return;
    }
    if (!GDMA_channel_request(&copy_num, NULL, false))
    {
        GUI_ASSERT("no dma for rect copy");
        return;
    }
#endif

    dc.frame_buf = NULL;
    dc.fb_height = LCD_SECTION_HEIGHT;
    dc.fb_width = drv_lcd_get_screen_width();
    dc.disp_buf_1 = disp_write_buff1_port;
    dc.disp_buf_2 = disp_write_buff2_port;
    dc.bit_depth = drv_lcd_get_pixel_bits();

    dc.screen_width =  drv_lcd_get_screen_width();
    dc.screen_height = drv_lcd_get_screen_height();


    gui_dc_info_register(&dc);
    gui_log("gui_port_dc_init ");
    gui_log("dc addr is 0x%p,line is %d", &dc, __LINE__);
    gui_log("psram dma num %d, rect copy dma num %d", dma_num, copy_num);

    display_has_installed = true;
    app_dlps_disable(APP_DLPS_ENTER_CHECK_DISPLAY);
    sys_hall_auto_sleep_in_idle(false);
}
#endif
