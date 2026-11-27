#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "usb_spec20.h"
#include "hal_usbh.h"
#include "usb_hc.h"

#include "usb_portable.h"

#include "usb_rtk_power_seq.h"

#include "vector_table.h"
#ifdef CONFIG_SOC_SERIES_RTL87X3G
#include "rtl876x_aon_reg.h"
#include "indirect_access.h"
#endif

static T_USB_HC g_hcd;

static T_HAL_USBH_ISR_HOOKS *hal_usbh_suspendn_isr_hooks = NULL;

T_USBH_CHANNEL_HANDLE hal_usbh_channel_alloc(void)
{

    return (T_USBH_CHANNEL_HANDLE)usb_hc_channel_alloc(&g_hcd);
}

int hal_usbh_channel_free(T_USBH_CHANNEL_HANDLE _chnl)
{

    return usb_hc_channel_free(_chnl);
}

int hal_usbh_channel_init(T_USBH_CHANNEL_HANDLE chnl, uint8_t dev_addr, T_USB_ENDPOINT_DESC *desc)
{
    T_USB_HC_CHANNEL *_chnl = (T_USB_HC_CHANNEL *)chnl;
    USB_PRINT_INFO5("hal_usbh_channel_init:0x%x-0x%x-0x%x-0x%x-0x%x", _chnl, desc->bEndpointAddress,
                    desc->bDescriptorType, desc->wMaxPacketSize, desc->bmAttributes);
    _chnl->info.dev_addr = dev_addr;
    _chnl->info.ep.b.num = UE_GET_ADDR(desc->bEndpointAddress);
    _chnl->info.ep.b.is_in = (UE_GET_DIR(desc->bEndpointAddress) == USB_DIR_IN);
    _chnl->info.ep.b.type = desc->bmAttributes & USB_EP_TYPE_MASK;
    _chnl->info.ep.b.mps = desc->wMaxPacketSize;
    _chnl->info.ep.b.polling = g_hcd.dev_spd == HAL_USBH_SPEED_FULL ?  desc->bInterval : (1 <<
                               (desc->bInterval - 1));
    usb_hc_channel_init(_chnl);

    return 0;
}

int hal_usbh_channel_halt(T_USBH_CHANNEL_HANDLE chnl)
{
    return 0;
}

int hal_usbh_channel_tx(T_USBH_CHANNEL_HANDLE chnl, T_HAL_USBH_REQUEST_BLOCK *urb)
{
    T_USB_HC_REQUEST *req = USB_UTILS_CONTAINER_OF(urb, T_USB_HC_REQUEST, urb);
    usb_hc_xfer_start(chnl, req);

    return 0;
}

int hal_usbh_channel_rx(T_USBH_CHANNEL_HANDLE chnl, T_HAL_USBH_REQUEST_BLOCK *urb)
{
    T_USB_HC_REQUEST *req = USB_UTILS_CONTAINER_OF(urb, T_USB_HC_REQUEST, urb);
    usb_hc_xfer_start(chnl, req);

    return 0;
}


T_HAL_USBH_REQUEST_BLOCK *hal_usbh_urb_alloc(uint32_t size)
{
    T_HAL_USBH_REQUEST_BLOCK *urb;

    urb = (T_HAL_USBH_REQUEST_BLOCK *)pkt_ram_alloc(sizeof(T_HAL_USBH_REQUEST_BLOCK));
    if (urb == NULL)
    {
        USB_PRINT_ERROR1("hal_usbh_urb_alloc: failed to allocate urb, size(%d)",
                         sizeof(T_HAL_USBH_REQUEST_BLOCK));
        return NULL;
    }
    memset(urb, 0, sizeof(T_HAL_USBH_REQUEST_BLOCK));

    urb->buf = (uint8_t *)pkt_ram_alloc(size);
    if (urb->buf == NULL)
    {
        USB_PRINT_ERROR1("hal_usbh_urb_alloc: failed to allocate buffer, size(%d)", size);
        pkt_ram_free(urb);
        return NULL;
    }

    return urb;
}

int hal_usbh_urb_free(T_HAL_USBH_REQUEST_BLOCK *urb)
{
    if (urb)
    {
        if (urb->buf)
        {
            pkt_ram_free(urb->buf);
        }
        pkt_ram_free(urb);
    }
    return 0;
}

int hal_usbh_init(void)
{

    return 0;
}



int hal_usbh_deinit(void)
{
    /* Mirror of hal_usbh_init(). Drop the suspend-n hook so a stale callback
     * cannot run after teardown; the SYS/CHANNELS hooks are cleared by the
     * ISR layer (usbh_isr_disable). */
    hal_usbh_suspendn_isr_hooks = NULL;
    return 0;
}

int hal_usbh_mac_init(void)
{
    usb_hc_init(&g_hcd);

    return 0;
}

int hal_usbh_mac_deinit(void)
{
    usb_hc_deinit(&g_hcd);

    return 0;
}

int hal_usbh_phy_power_on(void)
{

    if (usb_rtk_enable_power_seq)
    {
        usb_rtk_enable_power_seq(PHY_MODE_HOST);
        if (update_usb_phy_parameters)
        {
            update_usb_phy_parameters();
        }
    }
    return 0;
}

void usbh_handler(void)
{
    usb_hc_intr_handle(&g_hcd);
}


int hal_usbh_phy_power_down(void)
{
    usb_rtk_disable_power_seq();
    return 0;
}

int hal_usbh_wakeup_status_clear(void)
{
    return usb_rtk_wakeup_status_clear();
}

bool hal_usbh_wakeup_status_get(void)
{
    return (usb_rtk_wakeup_status_get() != 0);
}

void hal_usbh_suspendn_isr_handler(void)
{
    T_HAL_USBH_IRQ irq =  HAL_USBH_SUSPENDN_IRQ;
#ifdef CONFIG_SOC_SERIES_RTL87X3G
    AON_FAST_REG1X_USB_TYPE reg0x_usb;
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG1X_USB);
    reg0x_usb.suspend2resume_clr = 1;
    btaon_fast_write(AON_FAST_REG1X_USB, reg0x_usb.d16);
#endif
    if (hal_usbh_suspendn_isr_hooks)
    {
        if (hal_usbh_suspendn_isr_hooks->enter)
        {
            hal_usbh_suspendn_isr_hooks->enter();
        }
        if (hal_usbh_suspendn_isr_hooks->handler)
        {
            hal_usbh_suspendn_isr_hooks->handler(irq, NULL);
        }
        if (hal_usbh_suspendn_isr_hooks->exit)
        {
            hal_usbh_suspendn_isr_hooks->exit();
        }
    }
#ifdef CONFIG_SOC_SERIES_RTL87X3G
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG1X_USB);
    reg0x_usb.suspend2resume_clr = 0;
    btaon_fast_write(AON_FAST_REG1X_USB, reg0x_usb.d16);
#endif
}

int hal_usbh_isr_update(uint32_t irq_group, T_HAL_USBH_ISR_HOOKS *hooks)
{
    switch (irq_group)
    {
    case HAL_USBH_IRQ_GROUP_SYS:
        {
            usb_hc_port_isr_hook_register(&g_hcd, hooks);
            RamVectorTableUpdate(USB_VECTORn, usbh_handler);
        }
        /* code */
        break;

    case HAL_USBH_IRQ_GROUP_CHANNELS:
        {
            usb_hc_channel_isr_hook_register(&g_hcd, hooks);
        }
        break;

    case HAL_USBH_IRQ_GROUP_SUSPENDN:
        {
            hal_usbh_suspendn_isr_hooks = hooks;
            RamVectorTableUpdate(SUSPEND_N_INT_VECTORn, hal_usbh_suspendn_isr_handler);
        }
    default:
        break;
    }
    return 0;
}


int hal_usbh_global_intr_enable(void)
{
    usb_hc_global_intr_enable();

    return 0;
}

int hal_usbh_global_intr_disable(void)
{
    usb_hc_global_intr_disable();

    return 0;
}

int hal_usbh_port_suspend(void)
{
    int ret = 0;
    ret = usb_hc_port_suspend(&g_hcd);
    // if(ret == 0)
    {
        if (usb_rtk_suspend_sequence)
        {
            usb_rtk_suspend_sequence();
        }
        else
        {
            USB_PRINT_ERROR0("usb_rtk_suspend_sequence is NULL");
        }
    }
    return ret;
}

int hal_usbh_port_resume(bool drive_signaling)
{
    if (usb_rtk_resume_sequence)
    {
        usb_rtk_resume_sequence();
    }
    else
    {
        USB_PRINT_ERROR0("usb_rtk_resume_sequence is NULL");
    }

    if (drive_signaling)
    {
        usb_hc_port_resume(&g_hcd);
    }

    return 0;
}

int hal_usbh_test_control(T_USBH_TEST_MODE mode)
{
    usb_hc_port_test_control(&g_hcd, mode);
    return 0;
}


int hal_usbh_port_reset(void)
{
    return usb_hc_port_reset(&g_hcd);
}

