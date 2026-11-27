/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */
#include "os_mem.h"
#include "os_sync.h"
#include "usb_portable.h"
#include "errno.h"
#if defined(CONFIG_SOC_SERIES_RTL87X3G)
#include "rtl876x.h"
#include "pcc_reg.h"
#include "clock.h"
#endif

#if defined(CONFIG_SOC_SERIES_RTL8773D)
#define RAM_TYPE_PKT        (0)
#define RAM_TYPE_COMMON     (0)
#elif defined(CONFIG_SOC_SERIES_RTL8763E)
#define RAM_TYPE_PKT        (2)
#define RAM_TYPE_COMMON     (0)
#elif defined(CONFIG_SOC_SERIES_RTL8762J)
#define RAM_TYPE_PKT        (0)
#define RAM_TYPE_COMMON     (0)
#elif defined(CONFIG_SOC_SERIES_RTL87X3G)
#define RAM_TYPE_PKT        (0)
#define RAM_TYPE_COMMON     (0)
#endif

void *pkt_ram_alloc(size_t size)
{
    return os_mem_zalloc((T_OS_MEM_TYPE)RAM_TYPE_PKT, size);
}

int pkt_ram_free(void *ptr)
{
    os_mem_free(ptr);
    return 0;
}

void *common_ram_alloc(size_t size)
{
    return os_mem_zalloc((T_OS_MEM_TYPE)RAM_TYPE_COMMON, size);
}

int common_ram_free(void *ptr)
{
    os_mem_free(ptr);
    return 0;
}

T_CRITICAL_REGION_HANDLE critical_region_create(void)
{
    return NULL;
}

int critical_region_relase(T_CRITICAL_REGION_HANDLE handle)
{
    return 0;
}

RAM_TEXT_SECTION
int critical_region_enter(T_CRITICAL_REGION_HANDLE handle, void *opt)
{
    *((uint32_t *)opt) = os_lock();

    return 0;
}

RAM_TEXT_SECTION
int critical_region_exit(T_CRITICAL_REGION_HANDLE handle, void *opt)
{
    os_unlock(*((uint32_t *)opt));

    return 0;
}

#if defined(CONFIG_SOC_SERIES_RTL87X3G)
int pm_usb_freq_set(uint32_t freq_mhz, uint32_t *actual_freq_mhz)
{
    uint32_t s = 0;
    uint32_t actual_mhz = 0;
    clk_register_pre_hook(CLOCK_USB, freq_mhz * 2);

    s = os_lock();
    // Set USB clock mux and divider
    SYSBLKCTRL->u_2D4.BITS_2D4.USB_CLK_SEL = 1;    //Set USB clock mux PLL2
    SYSBLKCTRL->u_2D4.BITS_2D4.USB_DIV_SEL1 = 1;   //Set USB clock divider 2
    os_unlock(s);

    clk_register_post_hook(CLOCK_USB, freq_mhz * 2, &actual_mhz);

    *actual_freq_mhz = actual_mhz / 2;

    return 0;
}
#else
int pm_usb_freq_set(uint32_t freq_mhz, uint32_t *actual_freq_mhz)
{
    return -ENOTSUPP;
}
#endif

T_SEMA_HANDLE sema_create(const char *name, uint32_t init_count,
                          uint32_t max_count)
{
    T_SEMA_HANDLE sema = NULL;
    if (os_sem_create(&sema, name, init_count, max_count) != true)
    {
        return NULL;
    }

    return sema;
}

bool sema_delete(T_SEMA_HANDLE sema)
{
    return os_sem_delete(sema);
}

bool sema_take(T_SEMA_HANDLE sema, uint32_t timeout)
{
    return os_sem_take(sema, timeout);
}

bool sema_give(T_SEMA_HANDLE sema)
{
    return os_sem_give(sema);
}

