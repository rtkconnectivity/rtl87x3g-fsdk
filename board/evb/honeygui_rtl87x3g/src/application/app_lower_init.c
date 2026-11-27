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
#include "board.h"
#include "system_status_api.h"
#include "os_task.h"
#include "cm55_setting.h"
#include "flash_map.h"

static void spic0_nor_flash_speed_report(void)
{
#define SECTION_SIZE 1024
    static uint32_t volatile test_buffer[SECTION_SIZE];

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
    static uint32_t volatile test_buffer[SECTION_SIZE];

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
    static uint32_t volatile test_buffer[SECTION_SIZE];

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
        DBG_DIRECT("WB OPI psram switch to 280 MHz success!");
    }
    else
    {
        DBG_DIRECT("WB OPI psram switch to 280 MHz fail!");
    }

//    if (fmc_psram_ap_memory_opi_init(FMC_SPIC_ID_3))
//    {
//        DBG_DIRECT("APM OPI psram init success!");
//    }
//    else
//    {
//        DBG_DIRECT("APM OPI psram init fail!");
//    }
    if (fmc_psram_winbond_opi_init(FMC_SPIC_ID_3))
    {
        DBG_DIRECT("WB OPI psram1 init success!");
    }
    else
    {
        DBG_DIRECT("WB OPI psram1 init fail!");
    }

    uint32_t spic3_freq = 0;
    if (fmc_psram_clock_switch(FMC_SPIC_ID_3, 280, &spic1_freq))
    {
        DBG_DIRECT("APM OPI psram switch to %d MHz success! actual %d", 280, spic3_freq);
    }
    else
    {
        DBG_DIRECT("APM OPI psram switch to %dMHz fail! actual %d", 280, spic3_freq);
    }

    return;
}

/* $Sub$$main / $Super$$main are ARM Compiler specific. Under GCC the app entry
 * is the plain main() in main.c, which performs system_lower_init() itself. */
#if defined(__ARMCC_VERSION)
static void main_task(void *pvParameters)
{
//    spic0_nor_flash_speed_report();
//    spic1_psram_speed_report();
//    spic3_psram_speed_report();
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
    DBG_DIRECT("!!!!! remap log pin!!!");
    Pinmux_Config(P2_0, IDLE_MODE);
    Pinmux_Config(P3_1, UART1_TX);
    Pad_Config(P3_1, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_DISABLE, PAD_OUT_LOW);
    DBG_DIRECT("!!!!! remap log pin!!!");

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
#elif defined(__GNUC__)
/* GCC entry: main() in main.c calls this instead of $Sub$$main. */
void app_gcc_preinit(void)
{
    DBG_DIRECT("!!!!! remap log pin!!!");
    Pinmux_Config(P2_0, IDLE_MODE);
    Pinmux_Config(P3_1, UART1_TX);
    Pad_Config(P3_1, PAD_PINMUX_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_DISABLE, PAD_OUT_LOW);
    DBG_DIRECT("!!!!! remap log pin!!!");

    DBG_DIRECT("Do PSRAM and Flash....");
    system_lower_init();
    DBG_DIRECT("Do PSRAM and Flash.... Done");
}
#else
#error "Unsupported compiler: expected armclang/armcc or arm-none-eabi-gcc"
#endif

#if defined(__GNUC__) && !defined(__ARMCC_VERSION)
/* libgui.a is linked with --whole-archive and references open/fstat; these
 * stubs keep newlib's "not implemented" objects (and their warnings) out. */
struct stat;
int _open(const char *name, int flags, int mode)
{
    (void)name; (void)flags; (void)mode;
    return -1;
}
int _fstat(int fd, struct stat *st)
{
    (void)fd; (void)st;
    return -1;
}
#endif
