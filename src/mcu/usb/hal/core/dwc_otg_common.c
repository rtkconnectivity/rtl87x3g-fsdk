/*
 *  Routines to access hardware
 *
 *  Copyright (c) 2015 Realtek Semiconductor Corp.
 *
 *  This module is a confidential and proprietary property of RealTek and
 *  possession or use of this module requires written permission of RealTek.
 */
#include "usb_config.h"
#include "os_sync.h"
#include "os_timer.h"
#include "usb_platform.h"
#include "dwc_otg_common.h"
#include "dwc_os.h"

#ifdef OTG_IP_EN

#if !defined (__ICCARM__)
//#include "strproc.h"
#endif

extern void timer_callback(unsigned long data);

/* Locking */
dwc_spinlock_t *DWC_SPINLOCK_ALLOC_RAM(void)
{

    dwc_spinlock_t *lock = NULL;
//    if (!os_sem_create((void **)&lock, "usb sem", 1, 1))
//    {
//        return NULL;
//    }
    return  lock;
}

void DWC_SPINLOCK_FREE_RAM(dwc_spinlock_t *lock)
{

//    os_sem_delete(lock);

}

void DWC_SPINLOCK_RAM(dwc_spinlock_t *lock)
{
//    os_sem_take(lock, 0xFFFFFFFFUL);

}

void DWC_SPINUNLOCK_RAM(dwc_spinlock_t *lock)
{
//    os_sem_give(lock);

}

void DWC_SPINLOCK_IRQSAVE_RAM(dwc_spinlock_t *lock, dwc_irqflags_t *flags)
{
    dwc_irqflags_t f = 0;
//    os_sem_take(lock, 0xFFFFFFFFUL);

    *flags = f;
}


void DWC_SPINUNLOCK_IRQRESTORE_RAM(dwc_spinlock_t *lock, dwc_irqflags_t flags)
{
//    os_sem_give(lock);
}

/*timer*/

struct dwc_timer
{
    _timerHandle  pRtlTimer;
    char *name;
    dwc_timer_callback_t cb;
    void *data;
    uint8_t scheduled;
    dwc_spinlock_t *lock;
};


dwc_timer_t *DWC_TIMER_ALLOC_RAM(char *name, dwc_timer_callback_t cb, void *data)
{
    dwc_timer_t *t = (dwc_timer_t *)common_ram_alloc(sizeof(*t));

    if (!t)
    {
        USB_PRINT_ERROR0("USB mem not enough");
        return NULL;
    }

    t->name = DWC_STRDUP(name);
    if (!t->name)
    {
        goto no_name;
    }

    // create a software timer, period = 1ms, non auto load
#ifndef DWC_USING_OS_SYNC
    t->pRtlTimer = (_timerHandle)rtw_timerCreate((const signed char *)t->name, 1, 0, NULL,
                                                 (TIMER_FUN)timer_callback);
#else
    os_timer_create(&t->pRtlTimer, (const char *)t->name, NULL, 1, 0, (TIMER_FUN)timer_callback);

#endif
    if (!t->pRtlTimer)
    {
        goto no_timer;
    }

    t->lock = DWC_SPINLOCK_ALLOC();
    if (!t->lock)
    {
        goto no_lock;
    }

    t->scheduled = 0;
    t->cb = cb;
    t->data = data;

    return t;

no_lock:
#ifndef DWC_USING_OS_SYNC
    rtw_timerDelete(t->pRtlTimer,  TIMER_MAX_DELAY);
#else
    os_timer_delete(&t->pRtlTimer);
#endif

no_timer:
    os_mem_free(t->name);
no_name:
    os_mem_free(t);
    return NULL;
}

void DWC_TIMER_FREE_RAM(dwc_timer_t *timer)
{
    dwc_irqflags_t flags;

    DWC_SPINLOCK_IRQSAVE(timer->lock, &flags);

    if (timer->scheduled)
    {
        if (timer->pRtlTimer)
        {
#ifndef DWC_USING_OS_SYNC
            rtw_timerDelete(timer->pRtlTimer,
                            TIMER_MAX_DELAY);    //RtlTimerDelete(timer->pRtlTimer);//del_timer(timer->t);
#else
            os_timer_delete(&timer->pRtlTimer);
#endif
        }
        timer->scheduled = 0;
    }

    DWC_SPINUNLOCK_IRQRESTORE(timer->lock, flags);
    DWC_SPINLOCK_FREE(timer->lock);
    os_mem_free(timer->name);
    os_mem_free(timer);
}

void DWC_TIMER_SCHEDULE_RAM(dwc_timer_t *timer, uint32_t time_ms)
{
    dwc_irqflags_t flags;
    DWC_SPINLOCK_IRQSAVE(timer->lock, &flags);

    if (timer->scheduled)
    {
#ifndef DWC_USING_OS_SYNC
        rtw_timerStop(timer->pRtlTimer, TIMER_MAX_DELAY);
#else
        os_timer_stop(&timer->pRtlTimer);
#endif
    }
    else
    {
        timer->scheduled = 1;
    }

    // change the timer peroid
#ifndef DWC_USING_OS_SYNC
    rtw_timerChangePeriod(timer->pRtlTimer, rtw_ms_to_systime(time_ms),
                          TIMER_MAX_DELAY);
#else
    {
        os_timer_restart(&timer->pRtlTimer, time_ms);
    }
#endif

    DWC_SPINUNLOCK_IRQRESTORE(timer->lock, flags);
}

void DWC_TIMER_CANCEL_RAM(dwc_timer_t *timer)
{
    if (timer->pRtlTimer)
    {
#ifndef DWC_USING_OS_SYNC
        rtw_timerStop(timer->pRtlTimer, TIMER_MAX_DELAY);
#else
        os_timer_stop(&timer->pRtlTimer);
#endif
    }
}

#endif /* #ifdef OTG_IP_EN */

