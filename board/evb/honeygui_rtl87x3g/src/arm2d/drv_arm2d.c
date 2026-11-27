/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#include <string.h>
#include "drv_tim.h"
#include "trace.h"
#include "os_sync.h"
#include "rtl876x_tim.h"
#include "rtl876x_nvic.h"
#include "rtl876x_rcc.h"
#include "lcd_sh8601z_410_502_qspi.h"


uint32_t SystemCoreClock = 40000000;
void (*tim5_indicate)(void) = NULL;
void (*tim6_indicate)(void) = NULL;



void drv_tim5_start(void)
{
    TIM_Cmd(TIM1_CH5, ENABLE);
}

void drv_tim5_stop(void)
{
    TIM_Cmd(TIM1_CH5, DISABLE);
    TIM_INTConfig(TIM1_CH5, DISABLE);
}

void drv_tim5_reset(void)
{

}

void drv_tim5_init(void)
{
    RCC_PeriphClockCmd(APBPeriph_TIMER, APBPeriph_TIMER_CLOCK, ENABLE);

    TIM_TimeBaseInitTypeDef TIM_InitStruct;
    TIM_StructInit(&TIM_InitStruct);

    TIM_InitStruct.TIM_Mode = TIM_Mode_FreeRun;
    TIM_InitStruct.TIM_ClockDiv = TIM_CLOCK_DIVIDER_40;
    TIM_InitStruct.TIM_Period = 0xffffffff ;
    TIM_TimeBaseInit(TIM1_CH5, &TIM_InitStruct);

    /*  Enable TIMER IRQ  */
    NVIC_InitTypeDef NVIC_InitStruct;
    NVIC_InitStruct.NVIC_IRQChannel = TIMER1_CH5_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPriority = 3;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);

    TIM_ClearINT(TIM1_CH5);
    TIM_INTConfig(TIM1_CH5, ENABLE);
}



uint32_t drv_tim5_read(void)// unit: 1us
{
    //return TIM_GetCurrentValue(TIM1_CH5);
    return (~TIM_GetCurrentValue(TIM1_CH5));
}



void drv_tim5_set_indicate(void (*tim_ind)(void))
{
    tim5_indicate = tim_ind;
}


static uint64_t arm2d_count = 0;
void TIMER1_CH5_ISR(void)
{
    arm2d_count++;
    TIM_ClearINT(TIM1_CH5);
    TIM_Cmd(TIM1_CH5, DISABLE);
    TIM_Cmd(TIM1_CH5, ENABLE);
    DBG_DIRECT("Timer5_Handler line = %d", __LINE__);
}


void hw_tim_init(void)
{
    DBG_DIRECT("hw_tim_init");
    drv_tim5_init();
    drv_tim5_start();
}

int32_t Disp0_DrawBitmap(int16_t x,
                         int16_t y,
                         int16_t width,
                         int16_t height,
                         const uint8_t *bitmap)
{
    rtk_lcd_hal_set_window(x, y, width, height);
    rtk_lcd_hal_start_transfer((uint8_t *)bitmap, width * height);
    rtk_lcd_hal_transfer_done();
    return 0;
}

uint32_t arm_2d_helper_get_reference_clock_frequency(void)
{
    return 1000000;
}
int64_t arm_2d_helper_get_system_timestamp(void)
{
    //DBG_DIRECT("low = %d, total = %d", drv_tim5_read(), (uint64_t)drv_tim5_read() + (arm2d_count<<32));
    return (uint64_t)drv_tim5_read() + (arm2d_count << 32);
}

/************** end of file ********************/
