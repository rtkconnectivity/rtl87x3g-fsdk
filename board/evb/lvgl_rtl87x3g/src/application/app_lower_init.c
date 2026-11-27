/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#include <os_sched.h>
#include <stdio.h>
#include <trace.h>
#include "fmc_api.h"
#include "os_mem.h"
#include "os_heap.h"
#include "os_msg.h"
#include "dma_channel.h"
#include "fmc_api_ext.h"
#include <rtl876x_rcc.h>
#include <fmc_api.h>
#include "platform_utils.h"
#include "rtl876x_pinmux.h"
#include "wdg.h"
#include "pm.h"
#include "clock_manager.h"   /* get_pllx_rate(): clock rates for the throughput report */
#include "board.h"
#include "system_status_api.h"
#include "os_task.h"
#include "cm55_setting.h"
#include "flash_map.h"
#include "mpu.h"
#include "address_map.h"

static int app_mpu_config(void)
{
    uint32_t mpu_cfg_rbar = SPIC1_MEM_BASE | (1 << 1); // SH:0, AP:1, XN:0
    uint32_t limit_addr = SPIC1_MEM_BASE + 0x400000; // PXN:0, EN:1
    uint8_t region_num = 2;
    uint8_t attribute = 0x44; // Non-Cacheable, as in Zephyr samples/lvgl
    // uint8_t attribute = 0xFF; // Cacheable, write allocate, write back
    // uint8_t attribute = 0xAA; // Cacheable, write no-allocate, write through

    mpu_config_print();
    mpu_set_region(mpu_cfg_rbar, limit_addr, region_num, attribute, true);

    mpu_cfg_rbar = SPIC3_MEM_BASE | (1 << 1); // SH:0, AP:1, XN:0
    limit_addr = SPIC3_MEM_BASE + 0x400000; // PXN:0, EN:1
    region_num = 4;
    attribute = 0x44; // Non-Cacheable, as in Zephyr samples/lvgl
    // attribute = 0xFF; // Cacheable, write allocate, write back
    // attribute = 0xAA; // Cacheable, write no-allocate, write through

    mpu_set_region(mpu_cfg_rbar, limit_addr, region_num, attribute, true);
    mpu_config_print();

    return 0;
}

/* The three sweeps below run back to back, so they share one 4KB buffer. */
#define SPEED_REPORT_SECTION_SIZE 1024
static uint32_t volatile speed_report_buffer[SPEED_REPORT_SECTION_SIZE];

static void spic0_nor_flash_speed_report(void)
{
#define SECTION_SIZE 1024
    uint32_t volatile *test_buffer = speed_report_buffer;

    uint32_t total_time = 0;
    uint32_t checksum = 0;
    for (uint32_t i = 0; i < 256; i++)
    {
        uint32_t old_stamp = sys_timestamp_get_us();
        memcpy((void *)test_buffer, (void *)(USER_DATA1_ADDR + i * SECTION_SIZE * 4),
               sizeof(uint32_t)*SECTION_SIZE);
        uint32_t new_stamp = sys_timestamp_get_us();
        total_time = total_time + new_stamp - old_stamp;
        for (uint32_t j = 0; j < 1024; j++)
        {
            checksum += test_buffer[j];
        }
    }
    DBG_DIRECT("[Checksum] %u", checksum);

    uint32_t time_ms = total_time / 1000;
    uint32_t time_us = total_time % 1000;

    DBG_DIRECT("[Nor Flash Read Speed Report] SystemCpuClock = %dM; Read 1M byte t=%d.%d ms",
               SystemCpuClock / 1000000, time_ms, time_us);
    DBG_DIRECT("[Nor Flash Read Speed Report] SystemCpuClock = %dM; %dMByte/S",
               SystemCpuClock / 1000000, 1000000 / total_time);

}

static void spic1_psram_speed_report(void)
{
#define SECTION_SIZE 1024
    uint32_t volatile *test_buffer = speed_report_buffer;

    uint32_t total_time = 0;
    uint32_t checksum = 0;
    for (uint32_t i = 0; i < 256; i++)
    {
        uint32_t old_stamp = sys_timestamp_get_us();
        memcpy((void *)test_buffer, (void *)(SPIC1_MEM_BASE + i * SECTION_SIZE * 4),
               sizeof(uint32_t)*SECTION_SIZE);
        uint32_t new_stamp = sys_timestamp_get_us();
        total_time = total_time + new_stamp - old_stamp;
        for (uint32_t j = 0; j < 1024; j++)
        {
            checksum += test_buffer[j];
        }
    }
    DBG_DIRECT("[Checksum] %u", checksum);

    uint32_t time_ms = total_time / 1000;
    uint32_t time_us = total_time % 1000;

    DBG_DIRECT("[SPIC1 PSRAM Read Speed Report] SystemCpuClock = %dM; Read 1M byte t=%d.%d ms",
               SystemCpuClock / 1000000, time_ms, time_us);
    DBG_DIRECT("[SPIC1 PSRAM Read Speed Report] SystemCpuClock = %dM; %dMByte/S",
               SystemCpuClock / 1000000, 1000000 / total_time);
}

static void spic3_psram_speed_report(void)
{
#define SECTION_SIZE 1024
    uint32_t volatile *test_buffer = speed_report_buffer;

    uint32_t total_time = 0;
    uint32_t checksum = 0;
    for (uint32_t i = 0; i < 256; i++)
    {
        uint32_t old_stamp = sys_timestamp_get_us();
        memcpy((void *)test_buffer, (void *)(SPIC3_MEM_BASE + i * SECTION_SIZE * 4),
               sizeof(uint32_t)*SECTION_SIZE);
        uint32_t new_stamp = sys_timestamp_get_us();
        total_time = total_time + new_stamp - old_stamp;
        for (uint32_t j = 0; j < 1024; j++)
        {
            checksum += test_buffer[j];
        }
    }
    DBG_DIRECT("[Checksum] %u", checksum);

    uint32_t time_ms = total_time / 1000;
    uint32_t time_us = total_time % 1000;

    DBG_DIRECT("[SPIC3 PSRAM Read Speed Report] SystemCpuClock = %dM; Read 1M byte t=%d.%d ms",
               SystemCpuClock / 1000000, time_ms, time_us);
    DBG_DIRECT("[SPIC3 PSRAM Read Speed Report] SystemCpuClock = %dM; %dMByte/S",
               SystemCpuClock / 1000000, 1000000 / total_time);
}


#if (SUPPORT_ACCESS_SHM == 1)
#include "os_heap.h"

void shm_data_copy(void)
{
#if defined(__ARMCC_VERSION)
    extern unsigned int Load$$SHARE_RAM_DATA$$RW$$Base;
    extern unsigned int Image$$SHARE_RAM_DATA$$RW$$Base;
    extern unsigned int Image$$SHARE_RAM_DATA$$RW$$Length;
    extern unsigned int Image$$SHARE_RAM_DATA$$ZI$$Base;
    extern unsigned int Image$$SHARE_RAM_DATA$$ZI$$Length;

    uint32_t load_addr = (uint32_t)&Load$$SHARE_RAM_DATA$$RW$$Base;
    uint32_t dest_addr = (uint32_t)&Image$$SHARE_RAM_DATA$$RW$$Base;
    uint32_t len = (uint32_t)&Image$$SHARE_RAM_DATA$$RW$$Length;
    memcpy((uint8_t *)dest_addr, (uint8_t *)load_addr, len);

    dest_addr = (uint32_t)&Image$$SHARE_RAM_DATA$$ZI$$Base;
    len = (uint32_t)&Image$$SHARE_RAM_DATA$$ZI$$Length;
    memset((uint8_t *)dest_addr, 0, len);

    extern unsigned int Load$$SHARE_RAM_DATA$$RO$$Base;
    extern unsigned int Image$$SHARE_RAM_DATA$$RO$$Base;
    extern unsigned int Image$$SHARE_RAM_DATA$$RO$$Length;

    load_addr = (uint32_t)&Load$$SHARE_RAM_DATA$$RO$$Base;
    dest_addr = (uint32_t)&Image$$SHARE_RAM_DATA$$RO$$Base;
    len = (uint32_t)&Image$$SHARE_RAM_DATA$$RO$$Length;
    memcpy((uint8_t *)dest_addr, (uint8_t *)load_addr, len);
#elif defined (__GNUC__)
    extern unsigned int *__share_ram_load_addr__;
    extern unsigned int *__share_ram_dst_addr__;
    extern unsigned int *__share_ram_code_length__;
    memcpy((uint32_t)&__share_ram_dst_addr__,
           (uint32_t)&__share_ram_load_addr__,
           (uint32_t)&__share_ram_code_length__);
#else
#error "Unsupported compiler"
#endif
}

void ram_config()
{
    extern void sys_hall_set_dsp_share_memory_80k(bool is_off_ram);
    sys_hall_set_dsp_share_memory_80k(false);

    shm_data_copy();
}
#endif

void system_lower_init(void)
{
    sys_hall_auto_sleep_in_idle(false);
    ram_config();

    uint32_t cpu_freq;
    int32_t ret = pm_cpu_freq_set(200, &cpu_freq);
    if (ret != 0)
    {
        DBG_DIRECT("cpu freq config CLK_100MHZ fail ret %x real freq %dMHz", ret, cpu_freq);
    }
    else
    {
        DBG_DIRECT("cpu freq %dMHz ", cpu_freq);
    }

    uint32_t spic0_freq = 0;

    if (fmc_flash_try_high_speed_mode(FMC_SPIC_ID_0, FMC_FLASH_NOR_4_BIT_MODE))
    {
        DBG_DIRECT("flash switch 4bit success");
    }
    else
    {
        DBG_DIRECT("flash switch 4bit fail");
    }
    if (fmc_flash_nor_clock_switch(FMC_SPIC_ID_0, 200, &spic0_freq))
    {
        DBG_DIRECT("set flash clock 200M success");
    }
    else
    {
        DBG_DIRECT("set flash clock 200M fail");
    }


    if (fmc_psram_winbond_opi_init(FMC_SPIC_ID_1))
    {
        DBG_DIRECT("WB OPI psram init success!");
    }
    else
    {
        DBG_DIRECT("WB OPI psram init fail!");
    }

    extern bool fmc_psram_clock_switch(FMC_SPIC_ID spic_id, uint32_t required_mhz,
                                       uint32_t *actual_mhz);

    uint32_t spic1_freq = 0;
    if (fmc_psram_clock_switch(FMC_SPIC_ID_1, 280, &spic1_freq))
    {
        DBG_DIRECT("WB OPI psram switch to 280MHz success!");
    }
    else
    {
        DBG_DIRECT("WB OPI psram switch to 280MHz fail!");
    }

    /* SPIC3 carries a Winbond OPI part on this board; the APM (AP Memory) init
     * sequence used to sit here and never brought it up, which then made the
     * 280MHz switch / the PSRAM speed report below fault. Matches the
     * honeygui_rtl87x3g board, which is the one known to run. */
    if (fmc_psram_winbond_opi_init(FMC_SPIC_ID_3))
    {
        DBG_DIRECT("WB OPI psram1 init success!");
    }
    else
    {
        DBG_DIRECT("WB OPI psram1 init fail!");
    }

    uint32_t spic3_freq = 0;
    if (fmc_psram_clock_switch(FMC_SPIC_ID_3, 280, &spic3_freq))
    {
        DBG_DIRECT("WB OPI psram1 switch to 280MHz success! actual %d", spic3_freq);
    }
    else
    {
        DBG_DIRECT("WB OPI psram1 switch to 280MHz fail! actual %d", spic3_freq);
    }

    /* Clock rates for reading the bandwidth numbers below. */
    uint32_t pll1_clk = 0, pll2_clk = 0, pll3_clk = 0;
    if (get_pllx_rate != NULL)   /* ROM-patched hook; stays NULL if the patch predates it */
    {
        get_pllx_rate(CLK_SRC_PLL1, &pll1_clk);
        get_pllx_rate(CLK_SRC_PLL2, &pll2_clk);
        get_pllx_rate(CLK_SRC_PLL3, &pll3_clk);
    }
    DBG_DIRECT("pll1 %dMHz, pll2 %dMHz, pll3 %dMHz", pll1_clk, pll2_clk, pll3_clk);

    /* Sweep before app_mpu_config(), as the Zephyr samples/lvgl reference does. */
    spic1_psram_speed_report();
    spic3_psram_speed_report();
    spic0_nor_flash_speed_report();

    /* Non-cacheable PSRAM keeps the LCDC DMA coherent without flush cost. */
    app_mpu_config();

    return;
}

/* $Sub$$main / $Super$$main are ARM Compiler specific. Under GCC the app entry
 * is the plain main() in main.c, which already performs system_lower_init()
 * and os_sched_start(). */
#if defined(__ARMCC_VERSION)
static void main_task(void *pvParameters)
{
    /* app_mpu_config() is not repeated here: it clears MPU->CTRL, and the
     * scheduler is already live; system_lower_init() applied it earlier. */
    os_delay(100);
    extern int $Super$$main(void);
    $Super$$main(); /* for ARMCC. */
    while (true)
    {
        os_delay(100000);
        DBG_DIRECT("main task while loop!");
    }
}
void main_task_init(void)
{
    static void *main_task_handle;
    os_task_create(&main_task_handle, "main task", main_task, 0,
                   1024 * 8, 2);

}

/* re-define main function */
int $Sub$$main(void)
{
    DBG_DIRECT("Sub main in HoneyGUI app Start");
    DBG_DIRECT("Do PSRAM and Flash....");
    system_lower_init();
    DBG_DIRECT("Sub main in HoneyGUI app Done");
    /* invoke system main function */

    main_task_init();

    /* Start scheduler. */
    os_sched_start();
    return 0;
}
#endif



