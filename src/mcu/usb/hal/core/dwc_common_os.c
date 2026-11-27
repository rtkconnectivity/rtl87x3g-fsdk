#include <string.h>
#include "os_mem.h"
#include "os_timer.h"
#include "usb_config.h"
#include "dwc_otg_common.h"
#include "dwc_os.h"
#include "trace.h"
#include "usb.h"
#include "platform_utils.h"
#include "usb_platform.h"

#ifdef OTG_IP_EN

extern char *_strcpy(char *dest, const char *src);

extern void DWC_SPINLOCK_RAM(dwc_spinlock_t *lock);
extern void DWC_SPINLOCK_FREE_RAM(dwc_spinlock_t *lock);
extern void DWC_SPINUNLOCK_RAM(dwc_spinlock_t *lock);
extern void DWC_SPINLOCK_IRQSAVE_RAM(dwc_spinlock_t *lock, dwc_irqflags_t *flags);
extern dwc_spinlock_t *DWC_SPINLOCK_ALLOC_RAM(void);

extern void DWC_SPINUNLOCK_IRQRESTORE_RAM(dwc_spinlock_t *lock, dwc_irqflags_t flags);

extern dwc_timer_t *DWC_TIMER_ALLOC_RAM(char *name, dwc_timer_callback_t cb, void *data);
extern void DWC_TIMER_FREE_RAM(dwc_timer_t *timer);
extern void DWC_TIMER_SCHEDULE_RAM(dwc_timer_t *timer, uint32_t time_ms);
extern void DWC_TIMER_CANCEL_RAM(dwc_timer_t *timer);


char *DWC_STRDUP(char const *str)
{
    int len = strlen(str) + 1;

    char *new = common_ram_alloc(len);
    if (!new)
    {
        USB_PRINT_ERROR0("USB mem not enough");
        return NULL;
    }
    memcpy(new, str, len);

    return new;
}

/* Spin Locking */
dwc_spinlock_t *DWC_SPINLOCK_ALLOC(void)
{
    return DWC_SPINLOCK_ALLOC_RAM();
}


void DWC_SPINLOCK_FREE(dwc_spinlock_t *lock)
{
    DWC_SPINLOCK_FREE_RAM((dwc_spinlock_t *)lock);
}

void DWC_SPINLOCK(dwc_spinlock_t *lock)
{
    DWC_SPINLOCK_RAM((dwc_spinlock_t *)lock);
}


void DWC_SPINUNLOCK(dwc_spinlock_t *lock)
{
    DWC_SPINUNLOCK_RAM((dwc_spinlock_t *)lock);
}

void DWC_SPINLOCK_IRQSAVE(dwc_spinlock_t *lock, dwc_irqflags_t *flags)
{
    DWC_SPINLOCK_IRQSAVE_RAM((dwc_spinlock_t *)lock, (dwc_irqflags_t *)flags);
}


void DWC_SPINUNLOCK_IRQRESTORE(dwc_spinlock_t *lock, dwc_irqflags_t flags)
{
    DWC_SPINUNLOCK_IRQRESTORE_RAM((dwc_spinlock_t *)lock,  flags);
}

/* Timing */
void DWC_UDELAY(uint32_t usecs)
{
    platform_delay_us(usecs);
}

void DWC_MDELAY(uint32_t msecs)
{
    platform_delay_ms(msecs);
}

typedef void *_timerHandle;
/* Timers */
struct dwc_timer
{
    _timerHandle  pRtlTimer;//struct timer_list *t;
    char *name;
    dwc_timer_callback_t cb;
    void *data;
    uint8_t scheduled;
    dwc_spinlock_t *lock;
};


void timer_callback(unsigned long data)
{
//2 TOOD:
    USB_PRINT_ERROR0("timer_callback is NULL\n");

}

dwc_timer_t *DWC_TIMER_ALLOC(char *name, dwc_timer_callback_t cb, void *data)
{
    return DWC_TIMER_ALLOC_RAM((char *)name, (dwc_timer_callback_t) cb, (void *)data);
}


void DWC_TIMER_FREE(dwc_timer_t *timer)
{
    DWC_TIMER_FREE_RAM((dwc_timer_t *)timer);
}


void DWC_TIMER_SCHEDULE(dwc_timer_t *timer, uint32_t time_ms)
{
    DWC_TIMER_SCHEDULE_RAM((dwc_timer_t *)timer, (uint32_t) time_ms);
}


void DWC_TIMER_CANCEL(dwc_timer_t *timer)
{
    DWC_TIMER_CANCEL_RAM((dwc_timer_t *)timer);
}


#endif//#ifdef OTG_IP_EN

