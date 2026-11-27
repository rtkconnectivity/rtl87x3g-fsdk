#include <string.h>
#include "errno.h"
#include "hal_usb.h"
#include "core_capacity.h"
#include "usb_rtk_power_seq.h"
#include "section.h"
#include "vector_table.h"
#include "usb_utils.h"
#include "usb_dc.h"

extern T_USB_DC *hal_usb_pcd;

T_HAL_USB_ISO_REQUEST_BLOCK *hal_usb_iso_urb_alloc(uint32_t buf_len)
{
    T_HAL_USB_ISO_REQUEST_BLOCK *iso_urb = common_ram_alloc(sizeof(T_HAL_USB_ISO_REQUEST_BLOCK));
    uint32_t actual = USB_UTILS_ALIGN_ROUNDUP(buf_len, 4);
    if (iso_urb)
    {
        uint8_t *buf = pkt_ram_alloc(actual * 2);
        if (buf == NULL)
        {
            common_ram_free(iso_urb);
            iso_urb = NULL;
            return iso_urb;
        }
        iso_urb->buf0 = buf;
        iso_urb->buf1 = buf + actual;
    }

    return iso_urb;
}

int hal_usb_iso_urb_free(T_HAL_USB_ISO_REQUEST_BLOCK *iso_urb)
{
    pkt_ram_free(iso_urb->buf0);
    common_ram_free(iso_urb);
    return ESUCCESS;
}

int hal_usb_iso_ep_start(void *ep_handle, T_HAL_USB_ISO_REQUEST_BLOCK *iso_urb)
{
    T_HAL_USB_ISO_REQUEST_BLOCK *urb = iso_urb;
    T_USB_DC *pcd = hal_usb_pcd;

    USB_ASSERT(HAL_USB_EP_HANDLE_VALIDITY_CHECK(ep_handle));

    return usb_dc_iso_ep_start(pcd, ep_handle, urb);
}

int hal_usb_iso_ep_stop(void *ep_handle, T_HAL_USB_ISO_REQUEST_BLOCK *iso_urb)
{
    T_HAL_USB_ISO_REQUEST_BLOCK *urb = iso_urb;
    T_USB_DC *pcd = hal_usb_pcd;

    USB_ASSERT(HAL_USB_EP_HANDLE_VALIDITY_CHECK(ep_handle));

    return usb_dc_iso_ep_stop(pcd, ep_handle, urb);
}

#if !MPI_SUPPORT
RAM_TEXT_SECTION
static void hal_usb_isoc_isr_handler(void)
{
    extern int32_t usb_dc_handle_intr_forisoirq(T_USB_DC * pcd);
    usb_dc_handle_intr_forisoirq(hal_usb_pcd);
}
#endif

void hal_usb_isoc_interrupt_enable(void)
{
    hal_usb_pcd->iso_iep_isr_handler = usb_dc_handle_in_epn_intr_forisoirq;
    hal_usb_pcd->iso_oep_isr_handler = usb_dc_handle_out_epn_intr_forisoirq;

#if !MPI_SUPPORT
    usb_dc_iso_xfer_fail_handler_init(usb_dc_handle_isoc_in_xfer_fail_intr,
                                      usb_dc_handle_isoc_out_xfer_fail_intr);
    USB_ISOC_ISR_ENABLE();
#endif
}

void hal_usb_isoc_interrupt_disable(void)
{
    hal_usb_pcd->iso_iep_isr_handler = NULL;
    hal_usb_pcd->iso_oep_isr_handler = NULL;
#if !MPI_SUPPORT
    usb_dc_iso_xfer_fail_handler_init(NULL, NULL);
    USB_ISOC_ISR_DISABLE();
#endif
}
