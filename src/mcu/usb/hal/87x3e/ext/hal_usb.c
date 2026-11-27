#include <string.h>
#include "dwc_otg_pcd_if.h"
#include "dwc_otg_pcd.h"
#include "dwc_otg_driver.h"
#include "errno.h"
#include "hal_usb.h"
#include "core_capacity.h"
#include "usb_rtk_power_seq.h"
#include "section.h"
#include "vector_table.h"

dwc_otg_device_t    g_otg_device;

extern void ep0_out_start(dwc_otg_core_if_t *core_if,
                          dwc_otg_pcd_t *pcd);
extern dwc_otg_device_t    g_otg_device;

extern dwc_otg_pcd_ep_t *get_ep_by_addr(dwc_otg_pcd_t *pcd, uint16_t wIndex);
extern void do_setup_in_status_phase(dwc_otg_pcd_t *pcd);
extern void _hal_usb_isoc_isr_handler(void);

#define CONTAINER_OF(ptr, type, member)   \
    ((type *)((char *)(ptr)-(size_t)(&((type *)0)->member)))

#define EP0_BACKUP_RX_BUFFER_SIZE   (512)
typedef struct
{
    uint32_t addr;
    uint32_t size;
    bool is_connect;
} T_SHM_HEAP_INFO;
extern T_SHM_HEAP_INFO shm_heap_info;
uint8_t usb_dma_ram_type = OS_MEM_TYPE_BUFFER;
//static bool hal_usb_inited = false;

#define HAL_USB_EP_UNDEFINED        0xFF

typedef struct _usb_ep_handle
{
    void *desc;
} T_USB_EP_HANDLE;

typedef struct _usb_ep_table
{
    uint8_t addr;
    T_USB_EP_HANDLE handle;

    T_HAL_USB_ISR_HOOKS *hooks;
} T_USB_EP_TABLE;

static T_USB_EP_TABLE usb_ep_table[] =
{
    {0x00, },

    {0x01, },
    {0x81, },

    {0x02, },
    {0x82, },

    {0x03, },
    {0x83, },

    {0x04, },
    {0x84, },

    {0x05, },
    {0x85, },
};

#define USB_ISR_HANDLER_HOOKS(hooks, irq, param)  do          \
    {           \
        /*        USB_PRINT_INFO3("USB_DC_ISR_HANDLER_HOOKS:0x%x-0x%x-0x%x", hooks, (hooks)->handler, irq); */\
        if((hooks) && (hooks)->handler) \
        {                           \
            (hooks)->handler(irq, param);  \
        }                           \
    }while(0)

//static T_HAL_USB_ISOC_ISR_CB *hal_usb_isoc_isr_cb = NULL;
static T_HAL_USB_ISR_HOOKS *hal_usb_suspendn_isr_hooks = NULL;
static T_HAL_USB_ISR_HOOKS *hal_usb_sys_isr_hooks = NULL;

static uint8_t hal_usb_ep_addr_get(void *handle)
{
    uint8_t ep_num = sizeof(usb_ep_table) / sizeof(T_USB_EP_TABLE);
    uint8_t addr = HAL_USB_EP_UNDEFINED;

    for (uint8_t i = 0; i < ep_num; i++)
    {
        if (&usb_ep_table[i].handle == handle)
        {
            addr = usb_ep_table[i].addr;
        }
    }

    return addr;
}

static T_HAL_USB_ISR_HOOKS *hal_usb_ep_hooks_get(void *handle)
{
    T_USB_EP_TABLE *ep_item = CONTAINER_OF(handle, T_USB_EP_TABLE, handle);

    return ep_item->hooks;
}


static void hal_usb_ep_hooks_set(void *handle, T_HAL_USB_ISR_HOOKS *hooks)
{
    T_USB_EP_TABLE *ep_item = CONTAINER_OF(handle, T_USB_EP_TABLE, handle);

    ep_item->hooks = hooks;
}

T_HAL_USB_REQUEST_BLOCK *hal_usb_urb_alloc(uint32_t buf_len)
{
    dwc_otg_pcd_request_t *pcd_req = common_ram_alloc(sizeof(dwc_otg_pcd_request_t));
    T_HAL_USB_REQUEST_BLOCK *urb = NULL;
    if (pcd_req)
    {
        urb = &pcd_req->urb;
        if (buf_len)
        {
            pcd_req->buf_allocated = 1;
            urb->buf = dma_ram_alloc(buf_len);
            if (urb->buf == NULL)
            {
                os_mem_free(pcd_req);
                pcd_req = NULL;
                urb = NULL;
            }
        }
        else
        {
            pcd_req->buf_allocated = 0;
            urb->buf = NULL;
        }
    }

    return urb;
}

int hal_usb_urb_free(T_HAL_USB_REQUEST_BLOCK *urb)
{
    if (urb)
    {
        dwc_otg_pcd_request_t *pcd_req  = CONTAINER_OF(urb, dwc_otg_pcd_request_t, urb);
        if (pcd_req->buf_allocated)
        {
            os_mem_free(urb->buf);
            urb->buf = NULL;
        }
        os_mem_free(pcd_req);
    }

    return ESUCCESS;
}

T_HAL_USB_ISO_REQUEST_BLOCK *hal_usb_iso_urb_alloc(uint32_t buf_len)
{
    T_HAL_USB_ISO_REQUEST_BLOCK *iso_urb = common_ram_alloc(sizeof(T_HAL_USB_ISO_REQUEST_BLOCK));
    uint32_t actual = (buf_len + 3) & (~3);
    if (iso_urb)
    {
        uint8_t *buf = dma_ram_alloc(actual * 2);
        if (buf == NULL)
        {
            os_mem_free(iso_urb);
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
    os_mem_free(iso_urb->buf0);
    os_mem_free(iso_urb);
    return ESUCCESS;
}

void *hal_usb_ep_handle_get(uint8_t addr)
{
    uint8_t ep_num = sizeof(usb_ep_table) / sizeof(T_USB_EP_TABLE);
    void *ep_handle = NULL;

    for (uint8_t i = 0; i < ep_num; i++)
    {
        if (usb_ep_table[i].addr == addr)
        {
            ep_handle = (void *)&usb_ep_table[i].handle;
        }
    }

    return ep_handle;
}

int hal_usb_ep_enable(void *ep_handle, void *desc)
{
    int ret = ESUCCESS;
    struct dwc_otg_pcd *pcd = g_otg_device.pcd;
    ret = dwc_otg_pcd_ep_enable(pcd, desc, ep_handle);
    if (ret == ESUCCESS)
    {
        if (hal_usb_ep_addr_get(ep_handle) == 0)
        {
            dwc_otg_ep0_activate(GET_CORE_IF(pcd), &(pcd->ep0.dwc_ep));

            ep0_out_start(GET_CORE_IF(pcd), pcd);
        }
    }

    return ret;
}

int hal_usb_ep_disable(void *ep_handle)
{
    return dwc_otg_pcd_ep_disable(g_otg_device.pcd, ep_handle);
}

int hal_usb_ep0_trx(void *ep_handle, T_HAL_USB_REQUEST_BLOCK *urb)
{
    int ret = ESUCCESS;
    dwc_otg_pcd_request_t *pcd_req  = CONTAINER_OF(urb, dwc_otg_pcd_request_t, urb);
    struct dwc_otg_pcd *pcd = g_otg_device.pcd;
    if (pcd->ep0state == EP0_IN_STATUS_PHASE)
    {
        do_setup_in_status_phase(pcd);
    }
    else
    {
        ret = dwc_otg_pcd_ep_queue(pcd, ep_handle, urb->buf, (dwc_dma_t)urb->buf,
                                   urb->length, urb->zlp, pcd_req, 1);
    }

    return ret;
}

int hal_usb_ep_rx(void *ep_handle, T_HAL_USB_REQUEST_BLOCK *urb)
{
    int ret = ESUCCESS;
    dwc_otg_pcd_request_t *pcd_req  = CONTAINER_OF(urb, dwc_otg_pcd_request_t, urb);
    ret = dwc_otg_pcd_ep_queue(g_otg_device.pcd, ep_handle, urb->buf, (dwc_dma_t)urb->buf,
                               urb->length, urb->zlp, pcd_req, 1);

    return ret;
}

USB_USER_SPEC_SECTION
int hal_usb_ep_tx(void *ep_handle, T_HAL_USB_REQUEST_BLOCK *urb)
{
    int ret = ESUCCESS;
    dwc_otg_pcd_request_t *pcd_req  = CONTAINER_OF(urb, dwc_otg_pcd_request_t, urb);
    ret = dwc_otg_pcd_ep_queue(g_otg_device.pcd, ep_handle, urb->buf, (dwc_dma_t)urb->buf,
                               urb->length, urb->zlp, pcd_req, 1);

    return ret;
}

int hal_usb_ep0_rx(void *ep_handle, T_HAL_USB_REQUEST_BLOCK *urb)
{
    int ret = ESUCCESS;
    dwc_otg_pcd_request_t *pcd_req  = CONTAINER_OF(urb, dwc_otg_pcd_request_t, urb);
    ret = dwc_otg_pcd_ep_queue(g_otg_device.pcd, ep_handle, urb->buf, (dwc_dma_t)urb->buf,
                               urb->length, urb->zlp, pcd_req, 1);

    return ret;
}

// int hal_usb_ep_dequeue(void *ep_handle, T_HAL_USB_REQUEST_BLOCK *urb)
// {
//     int ret = ESUCCESS;
//     ret = dwc_otg_pcd_ep_dequeue(g_otg_device.pcd, ep_handle, urb);

//     return ret;
// }

int hal_usb_ep_stall_set(void *ep_handle, int err)
{
    int ret = ESUCCESS;
    struct dwc_otg_pcd *pcd = g_otg_device.pcd;
    uint8_t addr = hal_usb_ep_addr_get(ep_handle);
    if (addr == 0)
    {
        dwc_otg_pcd_ep_t *ep0 = &pcd->ep0;
        usb_device_request_t *ctrl = &pcd->setup_pkt->req;
        USB_PRINT_WARN3("hal_usb_ep_stall_set:"" req %02x.%02x protocol STALL; err %d",
                        ctrl->bmRequestType, ctrl->bRequest, err);

        ep0->dwc_ep.is_in = 1;
        dwc_otg_ep_set_stall(GET_CORE_IF(pcd), &ep0->dwc_ep);
        ep0->dwc_ep.is_in = 0;
        dwc_otg_ep_set_stall(GET_CORE_IF(pcd), &ep0->dwc_ep);
        ep0->stopped = 1;
        pcd->ep0state = EP0_IDLE;
        ep0_out_start(GET_CORE_IF(pcd), pcd);
    }
    else if (addr != HAL_USB_EP_UNDEFINED)
    {
        dwc_otg_pcd_ep_t *ep = get_ep_by_addr(pcd, addr);
        dwc_otg_ep_set_stall(GET_CORE_IF(pcd), &ep->dwc_ep);
        ep->stopped = 1;
        ep->stall = 1;
    }
    else
    {
        USB_PRINT_ERROR1("hal_usb_ep_stall_set error, addr:0x%x", addr);
    }

    return ret;
}

int hal_usb_ep_stall_clear(void *ep_handle)
{
    int ret = ESUCCESS;
    struct dwc_otg_pcd *pcd = g_otg_device.pcd;
    uint8_t addr = hal_usb_ep_addr_get(ep_handle);
    dwc_otg_pcd_ep_t *ep = get_ep_by_addr(pcd, addr);

    USB_PRINT_TRACE0("hal_usb_ep_stall_clear");

    dwc_otg_ep_clear_stall(GET_CORE_IF(pcd), &ep->dwc_ep);

    /* Reactive the EP */
    dwc_otg_ep_activate(GET_CORE_IF(pcd), &ep->dwc_ep);
    ep->stall = 0;
    if (ep->stopped)
    {
        ep->stopped = 0;
        /* If there is a request in the EP queue start it */

        /** @todo FIXME: this causes an EP mismatch in DMA mode.
         * epmismatch not yet implemented. */

        /*
         * Above fixme is solved by implmenting a tasklet to call the
         * start_next_request(), outside of interrupt context at some
         * time after the current time, after a clear-halt setup packet.
         * Still need to implement ep mismatch in the future if a gadget
         * ever uses more than one endpoint at once
         */
        ep->queue_sof = 1;
        //DWC_TASK_SCHEDULE(pcd->start_xfer_tasklet);
    }

    return ret;
}

uint16_t hal_usb_ep_stall_status_get(void *ep_handle)
{
    struct dwc_otg_pcd *pcd = g_otg_device.pcd;
    uint8_t addr = hal_usb_ep_addr_get(ep_handle);
    dwc_otg_pcd_ep_t *ep = get_ep_by_addr(pcd, addr);
    //USB_PRINT_TRACE2("hal_usb_ep_stall_status_get, addr %x, ep->stall %x", addr, ep->stall);

    return (ep->stall);
}

int hal_usb_iso_ep_start(void *ep_handle, T_HAL_USB_ISO_REQUEST_BLOCK *iso_urb)
{
    T_HAL_USB_ISO_REQUEST_BLOCK *urb = iso_urb;
    struct dwc_otg_pcd *pcd = g_otg_device.pcd;

    return dwc_otg_pcd_iso_ep_start(pcd, ep_handle, urb->buf0,
                                    urb->buf1, (uint32_t)urb->buf0, (uint32_t)urb->buf1,
                                    0, 0,
                                    urb->data_per_frame, -1,
                                    urb->buf_proc_intrvl, urb,
                                    1);
}

int hal_usb_iso_ep_stop(void *ep_handle, T_HAL_USB_ISO_REQUEST_BLOCK *iso_urb)
{
    T_HAL_USB_ISO_REQUEST_BLOCK *urb = iso_urb;
    struct dwc_otg_pcd *pcd = g_otg_device.pcd;

    return dwc_otg_pcd_iso_ep_stop(pcd, ep_handle, urb);
}

int hal_usb_set_address(uint8_t addr)
{
    struct dwc_otg_pcd *pcd = g_otg_device.pcd;
    dwc_otg_dev_if_t *dev_if = GET_CORE_IF(pcd)->dev_if;
    dcfg_data_t dcfg = {.d32 = 0 };

    dcfg.b.devaddr = addr;
    DWC_MODIFY_REG32(&dev_if->dev_global_regs->dcfg, 0, dcfg.d32);

    return 0;
}

//T_HAL_USB_DRIVER *composite_drv = NULL;
static int hal_usb_connect(dwc_otg_pcd_t *pcd, int speed)
{
    T_HAL_USB_IRQ irq = HAL_USB_SYS_IRQ_ENUM_DONE;
    T_HAL_USB_ISR_PARAM param = {.enum_done.speed = (T_HAL_USB_SPEED)speed};
    USB_ISR_HANDLER_HOOKS(hal_usb_sys_isr_hooks, irq, &param);
    return ESUCCESS;
}

static int hal_usb_reset(dwc_otg_pcd_t *pcd)
{
    T_HAL_USB_IRQ irq = HAL_USB_SYS_IRQ_RESET;
    USB_ISR_HANDLER_HOOKS(hal_usb_sys_isr_hooks, irq, NULL);

    return ESUCCESS;
}

static int hal_usb_setup(dwc_otg_pcd_t *pcd, uint8_t *bytes)
{
    T_HAL_USB_IRQ irq = HAL_USB_OEP0_IRQ_SETUP;
    T_HAL_USB_ISR_PARAM isr_param = {.setup.setup_pkt = (uint8_t *) bytes};
    USB_ISR_HANDLER_HOOKS(hal_usb_ep_hooks_get(pcd->ep0.priv), irq, &isr_param);

    return ESUCCESS;
}

static int hal_usb_suspend(dwc_otg_pcd_t *pcd)
{
    T_HAL_USB_IRQ irq = HAL_USB_SYS_IRQ_SUSPEND;
    USB_ISR_HANDLER_HOOKS(hal_usb_sys_isr_hooks, irq, NULL);

    return ESUCCESS;
}

static int hal_usb_resume(dwc_otg_pcd_t *pcd)
{
    T_HAL_USB_IRQ irq = HAL_USB_SYS_IRQ_RESUME;
    USB_ISR_HANDLER_HOOKS(hal_usb_sys_isr_hooks, irq, NULL);
    return ESUCCESS;
}

USB_USER_SPEC_SECTION
static int hal_usb_complete(dwc_otg_pcd_t *pcd, void *ep_handle,
                            void *req_handle, int32_t status,
                            uint32_t actual)
{
    T_HAL_USB_REQUEST_BLOCK *urb = (T_HAL_USB_REQUEST_BLOCK *)req_handle;

    urb->actual = actual;
    urb->status = status;

    if (urb->complete_in_isr)
    {
        if (urb->complete)
        {
            urb->complete(urb);
        }
    }
    else
    {
        T_HAL_USB_IRQ irq;
        uint8_t ep_addr = hal_usb_ep_addr_get(ep_handle);
        if (UE_GET_DIR(ep_addr) == USB_DIR_IN)
        {
            if (UE_GET_ADDR(ep_addr) == 0)
            {
                irq = HAL_USB_IEP0_IRQ_XFER_DONE;
            }
            else
            {
                irq = HAL_USB_IEPn_IRQ_XFER_DONE;
            }
        }
        else
        {
            if (UE_GET_ADDR(ep_addr) == 0)
            {
                irq = HAL_USB_OEP0_IRQ_XFER_DONE;
            }
            else
            {
                irq = HAL_USB_OEPn_IRQ_XFER_DONE;
            }
        }
        T_HAL_USB_ISR_PARAM isr_param = {.xfer_done.is_iso = 0, .xfer_done.urb = urb};
        USB_ISR_HANDLER_HOOKS(hal_usb_ep_hooks_get(ep_handle), irq, &isr_param);
    }

    return ESUCCESS;
}

static int hal_usb_in_nak(dwc_otg_pcd_t *pcd, uint8_t ep_num)
{
    T_HAL_USB_IRQ irq = HAL_USB_IEPn_IRQ_NAK;
    T_HAL_USB_ISR_PARAM isr_param = {.nak.ep_addr = ep_num};
    USB_ISR_HANDLER_HOOKS(hal_usb_ep_hooks_get(pcd->in_ep[ep_num - 1].priv), irq, &isr_param);

    return ESUCCESS;
}

static struct dwc_otg_pcd_function_ops pcd_function_ops =
{
    .connect = hal_usb_connect,
    .disconnect = NULL,
    .setup = hal_usb_setup,
    .complete = hal_usb_complete,
    // .isoc_complete = hal_usb_iso_complete,
    .suspend = hal_usb_suspend,
    .sleep = NULL,
    .resume = hal_usb_resume,
    .reset = hal_usb_reset,
    .hnp_changed = NULL,
    .cfi_setup = NULL,
    .in_nak = hal_usb_in_nak,
#ifdef DWC_UTE_PER_IO
    .xisoc_complete;
#endif
};

static bool shm_heap_available(void)
{
    return (shm_heap_info.addr != 0 && shm_heap_info.size != 0);
}

int hal_usb_init(void)
{
    int retval = 0;
    dwc_otg_device_t *dwc_otg_device = &g_otg_device;
    dwc_otg_core_if_t *core_if = NULL;
    dwc_otg_dev_if_t *dev_if = NULL;
    dwc_otg_pcd_t *pcd = NULL;

    if (shm_heap_available())
    {
        usb_dma_ram_type = OS_MEM_TYPE_SHARING;
    }
    else
    {
        usb_dma_ram_type = OS_MEM_TYPE_BUFFER;
    }
    memset(dwc_otg_device, 0, sizeof(dwc_otg_device_t));
    core_if = common_ram_alloc(sizeof(dwc_otg_core_if_t));
    if (core_if == NULL)
    {
        retval = __LINE__;
        goto FREE_ALL;
    }
    dwc_otg_device->core_if = core_if;

    /*
     * Allocate the Device Mode structures.
     */
    dev_if = common_ram_alloc(sizeof(dwc_otg_dev_if_t));

    if (!dev_if)
    {
        retval = __LINE__;
        goto FREE_ALL;
    }
    core_if->dev_if = dev_if;
    dev_if->num_in_eps = 16;
    dev_if->num_out_eps = 16;

    /*
    * Allocate PCD structure
    */
    pcd = common_ram_alloc(sizeof(dwc_otg_pcd_t));
    if (pcd == NULL)
    {
        retval = __LINE__;
        goto FREE_ALL;
    }

    pcd->setup_pkt = dma_ram_alloc(sizeof(*pcd->setup_pkt) * 5);
    pcd->setup_pkt_dma_handle = (dwc_dma_t)pcd->setup_pkt;
    if (pcd->setup_pkt == NULL)
    {
        retval = __LINE__;
        goto FREE_ALL;
    }

    pcd->status_buf = dma_ram_alloc(sizeof(uint16_t));
    pcd->status_buf_dma_handle = (dwc_dma_t)pcd->status_buf;
    if (pcd->status_buf == NULL)
    {
        retval = __LINE__;
        goto FREE_ALL;
    }

    dwc_otg_device->pcd = pcd;
    pcd->core_if = core_if;
    core_if->lock = pcd->lock;

    pcd->fops = (struct dwc_otg_pcd_function_ops *)&pcd_function_ops;
    return 0;

FREE_ALL:


    if (dev_if)
    {
        os_mem_free(dev_if);
    }

    if (pcd)
    {
        if (pcd->setup_pkt)
        {
            os_mem_free(pcd->setup_pkt);
        }
        if (pcd->status_buf)
        {
            os_mem_free(pcd->status_buf);
        }

        os_mem_free(pcd);
    }


    USB_PRINT_ERROR1("dwc_otg_driver_init: Error Line = %d", retval);
    return -ENOMEM;
}

int hal_usb_deinit(void)
{
    int retval = 0;
    dwc_otg_device_t *dwc_otg_device = &g_otg_device;
    dwc_otg_core_if_t *core_if = dwc_otg_device->core_if;
    dwc_otg_dev_if_t *dev_if = NULL;
    dwc_otg_pcd_t *pcd = dwc_otg_device->pcd;

    if (pcd)
    {
        pcd->fops = (struct dwc_otg_pcd_function_ops *)NULL;

        if (pcd->setup_pkt)
        {
            os_mem_free(pcd->setup_pkt);
        }
        if (pcd->status_buf)
        {
            os_mem_free(pcd->status_buf);
        }
        os_mem_free(pcd);
    }

    if (core_if)
    {
        dev_if = core_if->dev_if;
        if (dev_if)
        {
            os_mem_free(dev_if);
        }

        os_mem_free(core_if);
    }

    memset(dwc_otg_device, 0, sizeof(dwc_otg_device_t));

    return retval;
}

void hal_usb_global_isr_disable(void)
{
    dwc_otg_device_t *dwc_otg_device;
    dwc_otg_device          = &g_otg_device;
    dwc_otg_disable_global_interrupts(dwc_otg_device->core_if);
}

void hal_usb_global_isr_enable(void)
{
    dwc_otg_device_t *dwc_otg_device;
    dwc_otg_device          = &g_otg_device;
    dwc_otg_enable_global_interrupts(dwc_otg_device->core_if);
}

int hal_usb_mac_init(void)
{
    int retval = 0;
    dwc_otg_device_t *dwc_otg_device;
    dwc_otg_device          = &g_otg_device;

    //4 Initialize the register offset addr
//    memset(dwc_otg_device, 0, sizeof(*dwc_otg_device));
    dwc_otg_device->base = (uint32_t *)(0);
    if (!dwc_otg_device->core_if)
    {
        USB_PRINT_ERROR0("dwc_otg_driver_probe:"" CIL initialization failed!");
        retval = -ENOMEM;
        goto fail;
    }

    if (!dwc_otg_cil_init(dwc_otg_device->core_if, dwc_otg_device->base))
    {
        retval = -EFAULT;
        goto fail;
    }

    /*
     * Disable the global interrupt until all the interrupt
     * handlers are installed.
     */
    dwc_otg_disable_global_interrupts(dwc_otg_device->core_if);

    /*
     * Initialize the DWC_otg core.
     */
    dwc_otg_core_init(dwc_otg_device->core_if);

    retval = dwc_otg_pcd_init(dwc_otg_device->pcd, dwc_otg_device->core_if);
    if (retval != 0)
    {
        USB_PRINT_ERROR0("dwc_otg_driver_probe:"" pcd_init failed");
        dwc_otg_device->pcd = NULL;
        goto fail;
    }

    dwc_otg_enable_global_interrupts(dwc_otg_device->core_if);

    USB_PRINT_INFO0("dwc_otg_driver_probe:"" usb low level init scuuess");
    return 0;

fail:
    USB_PRINT_ERROR0("dwc_otg_driver_probe:"" usb low level init fail");

//    dwc_otg_driver_remove();
    return retval;

}

int hal_usb_mac_deinit(void)
{
    int retval = ESUCCESS;
    dwc_otg_disable_global_interrupts(g_otg_device.core_if);
    g_otg_device.core_if->phy_init_done = 0;
    extern void dwc_otg_pcd_stop(dwc_otg_pcd_t *pcd);
    dwc_otg_pcd_stop(g_otg_device.pcd);
    return retval;
}

int hal_usb_phy_power_on(void)
{
    extern int usb_rtk_enable_power_seq(unsigned char speed);
    usb_rtk_enable_power_seq(0);
    extern void update_usb_phy_parameters(void);
    update_usb_phy_parameters();

    return ESUCCESS;
}

int hal_usb_phy_power_down(void)
{
    usb_rtk_disable_power_seq();

    return ESUCCESS;
}

USB_USER_SPEC_SECTION
static void _hal_usb_common_isr_handler(void)
{
    dwc_otg_device_t *pDwcOtgDev = (dwc_otg_device_t *)&g_otg_device;
    uint32_t gintsts;

    if (hal_usb_sys_isr_hooks && hal_usb_sys_isr_hooks->enter)
    {
        hal_usb_sys_isr_hooks->enter();
    }

    gintsts = DWC_READ_REG32(&pDwcOtgDev->core_if->core_global_regs->gintsts);
#define OTG_COMMON_INTR_MASK    0xF1010806UL
    if ((gintsts & OTG_COMMON_INTR_MASK) != 0)
    {
        dwc_otg_handle_common_intr(pDwcOtgDev);
    }

    dwc_otg_pcd_handle_intr(pDwcOtgDev->pcd);

    if (hal_usb_sys_isr_hooks && hal_usb_sys_isr_hooks->exit)
    {
        hal_usb_sys_isr_hooks->exit();
    }
}

static void hal_usb_common_isr_handler(void)
{
    _hal_usb_common_isr_handler();
}

void hal_usb_suspendn_isr_handler(void)
{
    T_HAL_USB_IRQ irq =  HAL_USB_SUSPENDN_IRQ;
    if (hal_usb_suspendn_isr_hooks)
    {
        if (hal_usb_suspendn_isr_hooks->enter)
        {
            hal_usb_suspendn_isr_hooks->enter();
        }
        if (hal_usb_suspendn_isr_hooks->handler)
        {
            hal_usb_suspendn_isr_hooks->handler(irq, NULL);
        }
        if (hal_usb_suspendn_isr_hooks->exit)
        {
            hal_usb_suspendn_isr_hooks->exit();
        }
    }
}

int hal_usb_soft_attach(void)
{
    dwc_otg_pcd_soft_connect(g_otg_device.pcd);
    return ESUCCESS;
}

int hal_usb_soft_detach(void)
{
    dwc_otg_pcd_soft_disconnect(g_otg_device.pcd);
    return ESUCCESS;
}

static void hal_usb_isoc_isr_handler(void)
{
    _hal_usb_isoc_isr_handler();
}

__attribute__((section(".text.usb.isoc_isr_enable")))
void hal_usb_isoc_interrupt_enable(void)
{
    RamVectorTableUpdate(USB_ISOC_VECTORn, hal_usb_isoc_isr_handler);
    SYSBLKCTRL->u_340.BITS_340.iso_int_out_en = 1;
}

void hal_usb_isoc_interrupt_disable(void)
{
    SYSBLKCTRL->u_340.BITS_340.iso_int_out_en = 0;
}

int hal_usb_speed_set(T_HAL_USB_SPEED speed)
{
    core_capacity_speed_set(speed);

    return 0;
}

int hal_usb_remote_wakeup(void)
{
    int retval = 0;
    dwc_otg_device_t *dwc_otg_device = &g_otg_device;
    dwc_otg_pcd_t *pcd = dwc_otg_device->pcd;
    //usb_rtk_resume_sequence();
    dwc_otg_pcd_wakeup(pcd);

    return retval;
}

int hal_usb_suspend_enter(void)
{
    usb_rtk_suspend_sequence();

    return 0;
}

RAM_TEXT_SECTION
int hal_usb_suspend_exit(void)
{
    return usb_rtk_resume_sequence();
}

int hal_usb_isr_update(uint32_t irq_group, T_HAL_USB_ISR_HOOKS *hooks)
{
    dwc_otg_pcd_ep_t *ep = NULL;
    dwc_otg_device_t *dwc_otg_device = &g_otg_device;
    dwc_otg_pcd_t *pcd = dwc_otg_device->pcd;

    switch (irq_group)
    {
    case HAL_USB_IRQ_GROUP_SYS:
        {
            hal_usb_sys_isr_hooks = hooks;
            RamVectorTableUpdate(USB_VECTORn, hal_usb_common_isr_handler);
        }
        break;

    case HAL_USB_IRQ_GROUP_IEP0:
        {
            hal_usb_ep_hooks_set(hal_usb_ep_handle_get(0), hooks);
            ep = &pcd->ep0;
            ep->isr_handler = NULL;
        }
        break;

    case HAL_USB_IRQ_GROUP_OEP0:
        {
            hal_usb_ep_hooks_set(hal_usb_ep_handle_get(0), hooks);
            ep = &pcd->ep0;
            ep->isr_handler = NULL;
        }
        break;

    case HAL_USB_IRQ_GROUP_IEPn:
        {
            uint8_t num_in_eps = pcd->core_if->dev_if->num_in_eps;
            for (uint8_t epnum = 1; epnum <= num_in_eps; epnum++)
            {
                hal_usb_ep_hooks_set(hal_usb_ep_handle_get(USB_DIR_IN | epnum), hooks);
                ep = get_ep_by_addr(pcd, USB_DIR_IN | epnum);
                ep->isr_handler = dwc_otg_pcd_handle_in_epn_intr;
            }
        }
        break;

    case HAL_USB_IRQ_GROUP_OEPn:
        {
            uint8_t num_out_eps = pcd->core_if->dev_if->num_in_eps;
            for (uint8_t epnum = 1; epnum <= num_out_eps; epnum++)
            {
                hal_usb_ep_hooks_set(hal_usb_ep_handle_get(USB_DIR_OUT | epnum), hooks);
                ep = get_ep_by_addr(pcd, USB_DIR_OUT | epnum);
                ep->isr_handler = dwc_otg_pcd_handle_out_epn_intr;
            }
        }
        break;

    case HAL_USB_IRQ_GROUP_SUSPENDN:
        {
            hal_usb_suspendn_isr_hooks = hooks;

            RamVectorTableUpdate(USB_UTMI_SUSPEND_N_VECTORn, hal_usb_suspendn_isr_handler);

        }
        break;

    default:
        break;
    }
    return 0;
}

int hal_usb_do_test_mode(uint8_t sel)
{
    dwc_otg_device_t *dwc_otg_device = &g_otg_device;
    dwc_otg_pcd_t *pcd = dwc_otg_device->pcd;

    pcd->test_mode = sel;
    do_test_mode((void *)pcd);

    return 0;
}


