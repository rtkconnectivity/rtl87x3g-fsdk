/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */
#ifndef _USB_PORTABLE_H_
#define _USB_PORTABLE_H_
#include <stddef.h>
#include "section.h"

#include "os_sync.h"

#if defined (CONFIG_SOC_SERIES_RTL87X3D)
#include "log.h"
#include "pcc_reg.h"
#include "bitops.h"
#include "utils.h"
#include "access.h"
#include "core_cm4.h"
#include "rtl_nvic.h"
#include "rtl_errno.h"
#endif
#if defined(CONFIG_SOC_SERIES_RTL8762J)
#include "rtl_errno.h"
#include "trace.h"
#endif
#if defined(CONFIG_SOC_SERIES_RTL87X3G)
//#include "access.h"
#include "bitops.h"
#include "errno.h"
#include "trace.h"
#include "io.h"
#include "platform_utils.h"
#endif

#define USB_UTMI_SUSPEND_N_IRQn   SUSPEND_N_INT_IRQn

#define USER_IMPLEMENT

typedef void *T_CRITICAL_REGION_HANDLE;
typedef void *T_SEMA_HANDLE;

void *pkt_ram_alloc(size_t size)USER_IMPLEMENT;
int pkt_ram_free(void *ptr)USER_IMPLEMENT;

void *common_ram_alloc(size_t size)USER_IMPLEMENT;
int common_ram_free(void *ptr)USER_IMPLEMENT;

T_CRITICAL_REGION_HANDLE critical_region_create(void) USER_IMPLEMENT;
int critical_region_relase(T_CRITICAL_REGION_HANDLE handle) USER_IMPLEMENT;
int critical_region_enter(T_CRITICAL_REGION_HANDLE handle,
                          void *opt) RAM_TEXT_SECTION USER_IMPLEMENT;
int critical_region_exit(T_CRITICAL_REGION_HANDLE handle,
                         void *opt) RAM_TEXT_SECTION USER_IMPLEMENT;

int pm_usb_freq_set(uint32_t freq_mhz, uint32_t *actual_freq_mhz);

T_SEMA_HANDLE sema_create(const char *name, uint32_t init_count,
                          uint32_t max_count);

bool sema_take(T_SEMA_HANDLE sema, uint32_t timeout);
bool sema_give(T_SEMA_HANDLE sema);
bool sema_delete(T_SEMA_HANDLE sema);

#if defined (CONFIG_SOC_SERIES_RTL87X3D)
#define USB_PRINT_ERROR(...)    LOG_ERROR(MODULE_USB, ##__VA_ARGS__)
#define USB_PRINT_WARN( ...)    LOG_WARN(MODULE_USB, ##__VA_ARGS__)
#define USB_PRINT_INFO(...)     LOG_INFO(MODULE_USB, ##__VA_ARGS__)
#define USB_PRINT_TRACE( ...)   LOG_TRACE(MODULE_USB, ##__VA_ARGS__)
#endif

#if !defined (CONFIG_SOC_SERIES_RTL87X3G)
//#define USB_PRINT_INFO0     USB_PRINT_INFO
//#define USB_PRINT_INFO1     USB_PRINT_INFO
//#define USB_PRINT_INFO2     USB_PRINT_INFO
//#define USB_PRINT_INFO3     USB_PRINT_INFO
//#define USB_PRINT_INFO4     USB_PRINT_INFO
//#define USB_PRINT_INFO5     USB_PRINT_INFO
//#define USB_PRINT_INFO6     USB_PRINT_INFO
//#define USB_PRINT_INFO7     USB_PRINT_INFO
//#define USB_PRINT_INFO8     USB_PRINT_INFO

//#define USB_PRINT_ERROR0     USB_PRINT_ERROR
//#define USB_PRINT_ERROR1     USB_PRINT_ERROR
//#define USB_PRINT_ERROR2     USB_PRINT_ERROR
//#define USB_PRINT_ERROR3     USB_PRINT_ERROR
//#define USB_PRINT_ERROR4     USB_PRINT_ERROR
//#define USB_PRINT_ERROR5     USB_PRINT_ERROR
//#define USB_PRINT_ERROR6     USB_PRINT_ERROR
//#define USB_PRINT_ERROR7     USB_PRINT_ERROR
//#define USB_PRINT_ERROR8     USB_PRINT_ERROR


//#define USB_PRINT_TRACE0     USB_PRINT_TRACE
//#define USB_PRINT_TRACE1     USB_PRINT_TRACE
//#define USB_PRINT_TRACE2     USB_PRINT_TRACE
//#define USB_PRINT_TRACE3     USB_PRINT_TRACE
//#define USB_PRINT_TRACE4     USB_PRINT_TRACE
//#define USB_PRINT_TRACE5     USB_PRINT_TRACE
//#define USB_PRINT_TRACE6     USB_PRINT_TRACE
//#define USB_PRINT_TRACE7     USB_PRINT_TRACE
//#define USB_PRINT_TRACE7     USB_PRINT_TRACE

//#define USB_PRINT_WARN0     USB_PRINT_WARN
//#define USB_PRINT_WARN1     USB_PRINT_WARN
//#define USB_PRINT_WARN2     USB_PRINT_WARN
//#define USB_PRINT_WARN3     USB_PRINT_WARN
//#define USB_PRINT_WARN4     USB_PRINT_WARN
//#define USB_PRINT_WARN5     USB_PRINT_WARN
//#define USB_PRINT_WARN6     USB_PRINT_WARN
//#define USB_PRINT_WARN7     USB_PRINT_WARN
//#define USB_PRINT_WARN8     USB_PRINT_WARN

#else

#if 0

#undef USB_PRINT_ERROR0
#define USB_PRINT_ERROR0(fmt)   \
    DIRECT_LOG("!!!"fmt, 0)
#undef USB_PRINT_ERROR1
#define USB_PRINT_ERROR1(fmt, arg0)   \
    DIRECT_LOG("!!!"fmt, 1, arg0)
#undef USB_PRINT_ERROR2
#define USB_PRINT_ERROR2(fmt, arg0, arg1)   \
    DIRECT_LOG("!!!"fmt, 2, arg0, arg1)
#undef USB_PRINT_ERROR3
#define USB_PRINT_ERROR3(fmt, arg0, arg1, arg2)   \
    DIRECT_LOG("!!!"fmt, 3, arg0, arg1, arg2)
#undef USB_PRINT_ERROR4
#define USB_PRINT_ERROR4(fmt, arg0, arg1, arg2, arg3)   \
    DIRECT_LOG( "!!!"fmt, 4, arg0, arg1, arg2, arg3)
#undef USB_PRINT_ERROR5
#define USB_PRINT_ERROR5(fmt, arg0, arg1, arg2, arg3, arg4)   \
    DIRECT_LOG( "!!!"fmt, 5, arg0, arg1, arg2, arg3, arg4)
#undef USB_PRINT_ERROR6
#define USB_PRINT_ERROR6(fmt, arg0, arg1, arg2, arg3, arg4, arg5)   \
    DIRECT_LOG("!!!"fmt, 6, arg0, arg1, arg2, arg3, arg4, arg5)
#undef USB_PRINT_ERROR7
#define USB_PRINT_ERROR7(fmt, arg0, arg1, arg2, arg3, arg4, arg5, arg6)   \
    DIRECT_LOG("!!!"fmt, 7, arg0, arg1, arg2, arg3, arg4, arg5, arg6)
#undef USB_PRINT_ERROR8
#define USB_PRINT_ERROR8(fmt, arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7)   \
    DIRECT_LOG( "!!!"fmt, 8, arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7)
#undef USB_PRINT_WARN0
#define USB_PRINT_WARN0(fmt)   \
    DIRECT_LOG("!!*"fmt, 0)
#undef USB_PRINT_WARN1
#define USB_PRINT_WARN1(fmt, arg0)   \
    DIRECT_LOG("!!*"fmt, 1, arg0)
#undef USB_PRINT_WARN2
#define USB_PRINT_WARN2(fmt, arg0, arg1)   \
    DIRECT_LOG("!!*"fmt, 2, arg0, arg1)
#undef USB_PRINT_WARN3
#define USB_PRINT_WARN3(fmt, arg0, arg1, arg2)   \
    DIRECT_LOG("!!*"fmt, 3, arg0, arg1, arg2)
#undef USB_PRINT_WARN4
#define USB_PRINT_WARN4(fmt, arg0, arg1, arg2, arg3)   \
    DIRECT_LOG("!!*"fmt, 4, arg0, arg1, arg2, arg3)
#undef USB_PRINT_WARN5
#define USB_PRINT_WARN5(fmt, arg0, arg1, arg2, arg3, arg4)   \
    DIRECT_LOG("!!*"fmt, 5, arg0, arg1, arg2, arg3, arg4)
#undef USB_PRINT_WARN6
#define USB_PRINT_WARN6(fmt, arg0, arg1, arg2, arg3, arg4, arg5)   \
    DIRECT_LOG("!!*"fmt, 6, arg0, arg1, arg2, arg3, arg4, arg5)
#undef USB_PRINT_WARN7
#define USB_PRINT_WARN7(fmt, arg0, arg1, arg2, arg3, arg4, arg5, arg6)   \
    DIRECT_LOG("!!*"fmt, 7, arg0, arg1, arg2, arg3, arg4, arg5, arg6)
#undef USB_PRINT_WARN8
#define USB_PRINT_WARN8(fmt, arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7)   \
    DIRECT_LOG("!!*"fmt, 8, arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7)
#undef USB_PRINT_INFO0
#define USB_PRINT_INFO0(fmt)   \
    DIRECT_LOG("!**"fmt, 0)
#undef USB_PRINT_INFO1
#define USB_PRINT_INFO1(fmt, arg0)   \
    DIRECT_LOG("!**"fmt, 1, arg0)
#undef USB_PRINT_INFO2
#define USB_PRINT_INFO2(fmt, arg0, arg1)   \
    DIRECT_LOG("!**"fmt, 2, arg0, arg1)
#undef USB_PRINT_INFO3
#define USB_PRINT_INFO3(fmt, arg0, arg1, arg2)   \
    DIRECT_LOG("!**"fmt, 3, arg0, arg1, arg2)
#undef USB_PRINT_INFO4
#define USB_PRINT_INFO4(fmt, arg0, arg1, arg2, arg3)   \
    DIRECT_LOG("!**"fmt, 4, arg0, arg1, arg2, arg3)
#undef USB_PRINT_INFO5
#define USB_PRINT_INFO5(fmt, arg0, arg1, arg2, arg3, arg4)   \
    DIRECT_LOG("!**"fmt, 5, arg0, arg1, arg2, arg3, arg4)
#undef USB_PRINT_INFO6
#define USB_PRINT_INFO6(fmt, arg0, arg1, arg2, arg3, arg4, arg5)   \
    DIRECT_LOG("!**"fmt, 6, arg0, arg1, arg2, arg3, arg4, arg5)
#undef USB_PRINT_INFO7
#define USB_PRINT_INFO7(fmt, arg0, arg1, arg2, arg3, arg4, arg5, arg6)   \
    DIRECT_LOG("!**"fmt, 7, arg0, arg1, arg2, arg3, arg4, arg5, arg6)
#undef USB_PRINT_INFO8
#define USB_PRINT_INFO8(fmt, arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7)   \
    DIRECT_LOG("!**"fmt, 8, arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7)
#undef USB_PRINT_TRACE0
#define USB_PRINT_TRACE0(fmt)   \
    DIRECT_LOG( fmt, 0)
#undef USB_PRINT_TRACE1
#define USB_PRINT_TRACE1(fmt, arg0)   \
    DIRECT_LOG(fmt, 1, arg0)
#undef USB_PRINT_TRACE2
#define USB_PRINT_TRACE2(fmt, arg0, arg1)   \
    DIRECT_LOG(fmt, 2, arg0, arg1)
#undef USB_PRINT_TRACE3
#define USB_PRINT_TRACE3(fmt, arg0, arg1, arg2)   \
    DIRECT_LOG(fmt, 3, arg0, arg1, arg2)
#undef USB_PRINT_TRACE4
#define USB_PRINT_TRACE4(fmt, arg0, arg1, arg2, arg3)   \
    DIRECT_LOG(fmt, 4, arg0, arg1, arg2, arg3)
#undef USB_PRINT_TRACE5
#define USB_PRINT_TRACE5(fmt, arg0, arg1, arg2, arg3, arg4)   \
    DIRECT_LOG(fmt, 5, arg0, arg1, arg2, arg3, arg4)
#undef USB_PRINT_TRACE6
#define USB_PRINT_TRACE6(fmt, arg0, arg1, arg2, arg3, arg4, arg5)   \
    DIRECT_LOG(fmt, 6, arg0, arg1, arg2, arg3, arg4, arg5)
#undef USB_PRINT_TRACE7
#define USB_PRINT_TRACE7(fmt, arg0, arg1, arg2, arg3, arg4, arg5, arg6)   \
    DIRECT_LOG(fmt, 7, arg0, arg1, arg2, arg3, arg4, arg5, arg6)
#undef USB_PRINT_TRACE8
#define USB_PRINT_TRACE8(fmt, arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7)   \
    DIRECT_LOG(fmt, 8, arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7)
#endif

#endif

#endif
