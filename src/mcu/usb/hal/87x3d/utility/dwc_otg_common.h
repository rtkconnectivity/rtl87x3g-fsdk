/*
 *  Routines to access hardware
 *
 *  Copyright (c) 2013 Realtek Semiconductor Corp.
 *
 *  This module is a confidential and proprietary property of RealTek and
 *  possession or use of this module requires written permission of RealTek.
 */
//#ifdef OTG_IP_EN
#include <stdarg.h>

#define DWC_USING_OS_SYNC

#ifdef DWC_USING_OS_SYNC
typedef void   *_timerHandle;
typedef void   *_sema;
typedef void   *_mutex;
typedef void   *_lock;
typedef void   *_xqueue;
typedef struct timer_list   _timer;

#define container_of(ptr, type, member) \
    ((type *)((char *)(ptr)-(size_t)(&((type *)0)->member)))

#define TIMER_MAX_DELAY    0xFFFFFFFF

typedef void (*TIMER_FUN)(void *context);

#define GFP_KERNEL          1
#define GFP_ATOMIC          1

#endif

//#endif //#ifdef OTG_IP_EN

