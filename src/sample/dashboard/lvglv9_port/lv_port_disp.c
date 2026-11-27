/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if 1

/*********************
 *      INCLUDES
 *********************/
#include "lv_port_disp.h"
#include <stdbool.h>
#include "drv_lcd.h"
#include "os_mem.h"
#include "trace.h"

#include "rtl876x_gpio.h"
#include "rtl876x_pinmux.h"
#include "rtl876x_rcc.h"
#include "rtl_lcdc_edpi.h"
#include "rtl876x_gdma.h"



/*********************
 *      DEFINES
 *********************/
#define LVGL_USE_EDPI       1
#define MY_DISP_HOR_RES    800
#define MY_DISP_VER_RES    480

#define DRV_PIXEL_BITS     LV_COLOR_DEPTH
#ifndef MY_DISP_HOR_RES
#warning Please define or replace the macro MY_DISP_HOR_RES with the actual screen width, default value 320 is used for now.
#define MY_DISP_HOR_RES    480
#endif

#ifndef MY_DISP_VER_RES
#warning Please define or replace the macro MY_DISP_HOR_RES with the actual screen height, default value 240 is used for now.
#define MY_DISP_VER_RES    480
#endif

#if DRV_PIXEL_BITS == 32
#define BYTE_PER_PIXEL (LV_COLOR_FORMAT_GET_SIZE(LV_COLOR_FORMAT_ARGB8888)) /*will be 2 for RGB565 */
#elif DRV_PIXEL_BITS == 16
#define BYTE_PER_PIXEL (LV_COLOR_FORMAT_GET_SIZE(LV_COLOR_FORMAT_RGB565)) /*will be 2 for RGB565 */
#elif DRV_PIXEL_BITS == 8
#define BYTE_PER_PIXEL (LV_COLOR_FORMAT_GET_SIZE(LV_COLOR_FORMAT_L8))
#else
#define BYTE_PER_PIXEL (LV_COLOR_FORMAT_GET_SIZE(LV_COLOR_FORMAT_RGB565)) /*will be 2 for RGB565 */
#endif

#define LV_PORT_BUF1        (uint32_t)0x4000000
#define LV_PORT_BUF2        (uint32_t)(0x4000000 + MY_DISP_HOR_RES * MY_DISP_VER_RES * LV_COLOR_DEPTH / 8)


/**********************

 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/
static void disp_init(void);

static void disp_flush(lv_display_t *disp_drv, const lv_area_t *area, uint8_t *px_map);


/**********************
 *      MACROS
 **********************/

/**********************
 *     VARIBALES
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/
//#include "../draw/rtk/ppe/lv_draw_rtk_ppe.h"


void lv_port_disp_init(void)
{
    /*-------------------------
     * Initialize your display
     * -----------------------*/
    disp_init();

    /*------------------------------------
     * Create a display and set a flush_cb
     * -----------------------------------*/
    lv_display_t *disp = lv_display_create(MY_DISP_HOR_RES, MY_DISP_VER_RES);
    lv_display_set_flush_cb(disp, disp_flush);

    /* Example 1
     * One buffer for partial rendering*/
    // LV_ATTRIBUTE_MEM_ALIGN
    // static uint8_t buf_1_1[MY_DISP_HOR_RES * 10 * BYTE_PER_PIXEL];            /*A buffer for 10 rows*/
    // lv_display_set_buffers(disp, buf_1_1, NULL, sizeof(buf_1_1), LV_DISPLAY_RENDER_MODE_PARTIAL);

    /* Example 2
     * Two buffers for partial rendering
     * In flush_cb DMA or similar hardware should be used to update the display in the background.*/
    // LV_ATTRIBUTE_MEM_ALIGN

#if defined(TARGET_RTL8773E)
    lv_display_set_buffers(disp, (uint8_t *)LV_PORT_BUF1, (uint8_t *)LV_PORT_BUF2,
                           MY_DISP_HOR_RES * MY_DISP_VER_RES * BYTE_PER_PIXEL,
                           LV_DISPLAY_RENDER_MODE_FULL);
#else
    lv_display_set_buffers(disp, buf_2_1, buf_2_2, sizeof(buf_2_1), LV_DISPLAY_RENDER_MODE_PARTIAL);
#endif


    /* Example 3
     * Two buffers screen sized buffer for double buffering.
     * Both LV_DISPLAY_RENDER_MODE_DIRECT and LV_DISPLAY_RENDER_MODE_FULL works, see their comments*/
    // LV_ATTRIBUTE_MEM_ALIGN
//    static uint8_t buf_3_1[MY_DISP_HOR_RES * MY_DISP_VER_RES * BYTE_PER_PIXEL];

    // LV_ATTRIBUTE_MEM_ALIGN
//    static uint8_t buf_3_2[MY_DISP_HOR_RES * MY_DISP_VER_RES * BYTE_PER_PIXEL];
//    lv_display_set_buffers(disp, buf_3_1, buf_3_2, sizeof(buf_3_1), LV_DISPLAY_RENDER_MODE_FULL);

}

/**********************
 *   STATIC FUNCTIONS
 **********************/

/*Initialize your display and the required peripherals.*/
static void disp_init(void)
{
    /*You code here*/
}

volatile bool disp_flush_enabled = true;

/* Enable updating the screen (the flushing process) when disp_flush() is called by LVGL
 */
void disp_enable_update(void)
{
    disp_flush_enabled = true;
}

/* Disable updating the screen (the flushing process) when disp_flush() is called by LVGL
 */
void disp_disable_update(void)
{
    disp_flush_enabled = false;
}

/*Flush the content of the internal buffer the specific area on the display
 *You can use DMA or any hardware acceleration to do this operation in the background but
 *'lv_disp_flush_ready()' has to be called when finished.*/


#if LVGL_USE_EDPI
#include "rtl_lcdc.h"

//extern void SCB_InvalidateDCache(void);


static void disp_flush(lv_display_t *disp_drv, const lv_area_t *area, uint8_t *px_map)
{
    // Check if the current area is the last in a series of flushes
    if (lv_disp_flush_is_last(disp_drv))
    {

        // Update the display with the active buffer content
        drv_lcd_update((uint8_t *)px_map, 0, 0, MY_DISP_HOR_RES, MY_DISP_VER_RES);
//        DBG_DIRECT("px_map:%x",px_map);
        // Address buffer synchronization logic, crucial for double buffering setups
        uint32_t reg_value = LCDC_DMA_Channel0->LCDC_DMA_SARx;
        if ((uint32_t)px_map == LV_PORT_BUF1)
        {
            // Wait while DMA points to Buffer 2
            while (reg_value >= LV_PORT_BUF2)
            {
                reg_value = LCDC_DMA_Channel0->LCDC_DMA_SARx;
            }
        }
        else
        {
            // Wait while DMA points to Buffer 1
            while (reg_value < LV_PORT_BUF2)
            {
                reg_value = LCDC_DMA_Channel0->LCDC_DMA_SARx;
            }
        }

        // Optional Cache Management: Consider possible new methods for cache handling in v9 environment
        // SCB_InvalidateDCache();
    }

    // Notify LVGL that the flushing process is complete
    lv_disp_flush_ready(disp_drv);
}
#else
bool first_frame = true;
#include "trace.h"
static void disp_flush(lv_display_t *disp_drv, const lv_area_t *area, lv_color_t *color_p)
{
    if (lv_disp_flush_is_last(disp_drv))
    {
        uint32_t x = area->x1;
        uint32_t y = area->y1;
        uint32_t w = area->x2 - area->x1 + 1;
        uint32_t h = area->y2 - area->y1 + 1;
        if (first_frame)
        {
            first_frame = false;
        }
        else
        {
            rtk_lcd_hal_transfer_done();
        }
        rtk_lcd_hal_set_window(x, y, w, h);
        rtk_lcd_hal_start_transfer((uint8_t *)color_p, w * h);
    }
    /*IMPORTANT!!!
     *Inform the graphics library that you are ready with the flushing*/
    lv_disp_flush_ready(disp_drv);
}
#endif

/*OPTIONAL: GPU INTERFACE*/

/*If your MCU has hardware accelerator (GPU) then you can use it to fill a memory with a color*/
//static void gpu_fill(lv_display_t * disp_drv, lv_color_t * dest_buf, lv_coord_t dest_width,
//                    const lv_area_t * fill_area, lv_color_t color)
//{
//    /*It's an example code which should be done by your GPU*/
//    int32_t x, y;
//    dest_buf += dest_width * fill_area->y1; /*Go to the first line*/
//
//    for(y = fill_area->y1; y <= fill_area->y2; y++) {
//        for(x = fill_area->x1; x <= fill_area->x2; x++) {
//            dest_buf[x] = color;
//        }
//        dest_buf+=dest_width;    /*Go to the next line*/
//    }
//}


#else /*Enable this file at the top*/

/*This dummy typedef exists purely to silence -Wpedantic.*/
typedef int keep_pedantic_happy;
#endif