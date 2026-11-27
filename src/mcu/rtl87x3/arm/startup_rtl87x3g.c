/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#include <string.h>
#include "mem_config.h"
#include "trace.h"
#include "vector_table.h"

#define IMG_HEADER_SECTION      __attribute__((used, section(".image_entry")))

__attribute__((naked)) void __user_setup_stackheap(void)
{
    __asm volatile(
        "BX      lr                        \n"
    );

}

extern void system_init(void);
extern int main(void);

static void early_memcpy(uint8_t *dst, const uint8_t *src, uint32_t len)
{
    while (len--)
    {
        *dst++ = *src++;
    }
}

static void early_memset(uint8_t *dst, uint8_t val, uint32_t len)
{
    while (len--)
    {
        *dst++ = val;
    }
}

IMG_HEADER_SECTION void Reset_Handler(void)
{
//    DBG_DIRECT("123");
#if defined ( __CC_ARM   ) || (defined(__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050))
    /* copy data on rw*/
    extern uint32_t Load$$RAM_GLOBAL$$RW$$Base;
    extern uint32_t Image$$RAM_GLOBAL$$RW$$Base;
    extern uint32_t Image$$RAM_GLOBAL$$RW$$Length;
    memcpy((void *) &Image$$RAM_GLOBAL$$RW$$Base, (void *) &Load$$RAM_GLOBAL$$RW$$Base,
           (uint32_t)&Image$$RAM_GLOBAL$$RW$$Length);

    /* clear data on zi */
    extern uint32_t Image$$RAM_GLOBAL$$ZI$$Base;
    extern uint32_t Image$$RAM_GLOBAL$$ZI$$Length;
    memset((uint8_t *)&Image$$RAM_GLOBAL$$ZI$$Base, 0, (uint32_t)&Image$$RAM_GLOBAL$$ZI$$Length);

    /* copy buffer on rw */
    extern uint32_t Load$$RAM_TEXT$$RW$$Base;
    extern uint32_t Image$$RAM_TEXT$$RW$$Base;
    extern uint32_t Image$$RAM_TEXT$$RW$$Length;
    memcpy((void *) &Image$$RAM_TEXT$$RW$$Base, (void *) &Load$$RAM_TEXT$$RW$$Base,
           (uint32_t)&Image$$RAM_TEXT$$RW$$Length);

    /* copy buffer on ro (for ram function) */
    extern uint32_t Load$$RAM_TEXT$$RO$$Base;
    extern uint32_t Image$$RAM_TEXT$$RO$$Base;
    extern uint32_t Image$$RAM_TEXT$$RO$$Length;
    memcpy((void *) &Image$$RAM_TEXT$$RO$$Base, (void *) &Load$$RAM_TEXT$$RO$$Base,
           (uint32_t)&Image$$RAM_TEXT$$RO$$Length);

    /* clear buffer on zi */
    extern uint32_t Image$$RAM_TEXT$$ZI$$Base;
    extern uint32_t Image$$RAM_TEXT$$ZI$$Length;
    memset((uint8_t *)&Image$$RAM_TEXT$$ZI$$Base, 0, (uint32_t)&Image$$RAM_TEXT$$ZI$$Length);
#else
    extern unsigned char __ram_code_load_addr__[];
    extern unsigned char __ram_code_exe_addr__[];
    extern unsigned int __ram_code_length__[];

    extern unsigned char __ram_rw_load_addr__[];
    extern unsigned char __ram_rw_dst_addr__[];
    extern unsigned int __ram_dataon_rw_length__[];
    extern unsigned int __ram_dataon_zi_length__[];
    extern unsigned int __ram_global_data_length__[];

    //copy ram text
    early_memcpy(__ram_code_exe_addr__, __ram_code_load_addr__, __ram_code_length__);
    early_memcpy(__ram_rw_dst_addr__, __ram_rw_load_addr__, __ram_global_data_length__);
    if (__ram_dataon_zi_length__ > 0)
    {
        early_memset(__ram_rw_dst_addr__ + (uint32_t)__ram_dataon_rw_length__, 0, __ram_dataon_zi_length__);
    }
#endif

    system_init();
    main();
}
