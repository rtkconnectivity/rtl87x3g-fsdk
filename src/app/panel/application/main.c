/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

/*============================================================================*
 *                              Header Files
 *============================================================================*/

#include "trace.h"
#include "os_sched.h"
#include "app_panel_init.h"
#include "app_io_resource_init.h"
#include <string.h>
#include "app_gui.h"

#if (ENABLE_PPE_FUNCTION == 1)
#include "os_heap.h"
#include "mem_config.h"
void shm_data_copy(void)
{
    extern unsigned int Load$$SHARE_RAM_DATA$$RW$$Base;
    extern unsigned int Image$$SHARE_RAM_DATA$$RW$$Base;
    extern unsigned int Image$$SHARE_RAM_DATA$$RW$$Length;
    extern unsigned int Load$$SHARE_RAM_DATA$$ZI$$Base;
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
}

void ram_config(void)
{
    extern void sys_hall_set_dsp_share_memory_80k(bool is_off_ram);
    sys_hall_set_dsp_share_memory_80k(false);
    heap_shm_init(DSP_SHM_HEAP_ADDR, DSP_SHM_HEAP_SIZE);
    heap_shm_set(DSP_SHM_GLOBAL_ADDR, DSP_SHM_TOTAl_SIZE, 0);
    shm_data_copy();
    add_shm_to_continuous_tail();
}
#endif

int main(void)
{
    DBG_DIRECT("Dashboard demo");
    DBG_DIRECT("APP COMPILE TIME: [%s - %s]", __DATE__, __TIME__);
#if (ENABLE_PPE_FUNCTION == 1)
    ram_config();
#endif

    app_io_resource_request_init();

    app_system_clock_init();
    app_components_init();
    app_task_init();

    /* Start scheduler. */
    os_sched_start();
}
/*-----------------------------------------------------------*/
