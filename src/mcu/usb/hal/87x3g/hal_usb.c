#include <string.h>
#include "errno.h"
#include "hal_usb.h"
#include "core_capacity.h"
#include "usb_rtk_power_seq.h"
#include "section.h"
#include "vector_table.h"
#include "usb_utils.h"
#include "usb_dc.h"
#include "core_capacity_int.h"
#ifdef CONFIG_SOC_SERIES_RTL87X3G
#include "usb_rtk_power_seq.h"
#include "rtl876x_aon_reg.h"
#include "indirect_access.h"
#endif

extern T_USB_DC_EP *get_ep_by_addr(T_USB_DC *pcd, uint16_t wIndex);
extern void do_setup_in_status_phase(T_USB_DC *pcd);

#define HAL_USB_EP_UNDEFINED        0xFF

static T_HAL_USB_ISR_HOOKS *hal_usb_suspendn_isr_hooks = NULL;

static void hal_usb_isr_handler(void);

T_USB_DC *hal_usb_pcd = NULL;

T_HAL_USB_REQUEST_BLOCK *hal_usb_urb_alloc(uint32_t buf_len)
{
    T_USB_DC_REQUEST *dc_req = common_ram_alloc(sizeof(T_USB_DC_REQUEST));
    T_HAL_USB_REQUEST_BLOCK *urb = NULL;
    if (dc_req)
    {
        dc_req->buf_len = buf_len;
        urb = &dc_req->urb;
        if (buf_len)
        {
            dc_req->buf_allocated = 1;
            urb->buf = pkt_ram_alloc(buf_len);
            if (urb->buf == NULL)
            {
                common_ram_free(urb);
                urb = NULL;
            }
        }
        else
        {
            dc_req->buf_allocated = 0;
            urb->buf = NULL;
        }

    }

    return urb;
}

int hal_usb_urb_free(T_HAL_USB_REQUEST_BLOCK *urb)
{
    T_USB_DC_REQUEST *dc_req = NULL;
    if (urb)
    {
        dc_req = USB_UTILS_CONTAINER_OF(urb, T_USB_DC_REQUEST, urb);
        if (dc_req->buf_allocated)
        {
            pkt_ram_free(urb->buf);
            urb->buf = NULL;
        }

        common_ram_free(dc_req);
    }

    return ESUCCESS;
}


void *hal_usb_ep_handle_get(uint8_t addr)
{
    T_USB_DC *pcd = hal_usb_pcd;
    void *ep_handle = get_ep_by_addr(pcd, addr);

    return ep_handle;
}

int hal_usb_ep_enable(void *ep_handle, void *desc)
{
    int ret = ESUCCESS;
    T_USB_DC *pcd = hal_usb_pcd;

    USB_ASSERT(HAL_USB_EP_HANDLE_VALIDITY_CHECK(ep_handle));

    ret = usb_dc_ep_enable(pcd, desc, ep_handle);

    return ret;
}

int hal_usb_ep_disable(void *ep_handle)
{
    USB_ASSERT(HAL_USB_EP_HANDLE_VALIDITY_CHECK(ep_handle));

    return usb_dc_ep_disable(hal_usb_pcd, ep_handle);
}

int hal_usb_ep0_trx(void *ep_handle, T_HAL_USB_REQUEST_BLOCK *urb)
{
    T_USB_DC *pcd = hal_usb_pcd;
    T_USB_DC_REQUEST *dc_req = USB_UTILS_CONTAINER_OF(urb, T_USB_DC_REQUEST, urb);
    int ret = ESUCCESS;

    __DSB();
    USB_ASSERT(HAL_USB_EP_HANDLE_VALIDITY_CHECK(ep_handle));
    if (pcd->ep0state == EP0_IN_STATUS_PHASE)
    {
        do_setup_in_status_phase(pcd);
    }
    else
    {
        if (dc_req->buf_allocated && dc_req->buf_len < urb->length)
        {
            ret = -ENOMEM;
            goto end;
        }

        ret = usb_dc_ep_xfer(pcd, ep_handle,  dc_req);

    }

end:
    if (ret < 0)
    {
        USB_PRINT_ERROR1("hal_usb_ep0_trx, error %d", ret);
    }
    return ret;
}

int hal_usb_ep_rx(void *ep_handle, T_HAL_USB_REQUEST_BLOCK *urb)
{
    T_USB_DC *pcd = hal_usb_pcd;
    T_USB_DC_REQUEST *dc_req = USB_UTILS_CONTAINER_OF(urb, T_USB_DC_REQUEST, urb);
    int ret = ESUCCESS;

    USB_ASSERT(HAL_USB_EP_HANDLE_VALIDITY_CHECK(ep_handle));

    if (dc_req->buf_allocated && dc_req->buf_len < urb->length)
    {
        ret = -ENOMEM;
        goto end;
    }

    ret = usb_dc_ep_xfer(pcd, ep_handle,  dc_req);
end:
    if (ret < 0)
    {
        USB_PRINT_ERROR1("hal_usb_ep_rx, error %d", ret);
    }
    return ret;
}

USB_USER_SPEC_SECTION
int hal_usb_ep_tx(void *ep_handle, T_HAL_USB_REQUEST_BLOCK *urb)
{
    T_USB_DC *pcd = hal_usb_pcd;
    T_USB_DC_REQUEST *dc_req = USB_UTILS_CONTAINER_OF(urb, T_USB_DC_REQUEST, urb);
    int ret = ESUCCESS;
    __DSB();
    USB_ASSERT(HAL_USB_EP_HANDLE_VALIDITY_CHECK(ep_handle));

    if (dc_req->buf_allocated && dc_req->buf_len < urb->length)
    {
        ret = -ENOMEM;
        goto end;
    }

    ret = usb_dc_ep_xfer(pcd, ep_handle,  dc_req);
end:
    if (ret < 0)
    {
        USB_PRINT_ERROR1("hal_usb_ep_tx, error %d", ret);
    }
    return ret;
}

int hal_usb_ep_stall_set(void *ep_handle, int err)
{
    int ret = ESUCCESS;
    T_USB_DC *pcd = hal_usb_pcd;

    USB_ASSERT(HAL_USB_EP_HANDLE_VALIDITY_CHECK(ep_handle));

    usb_dc_ep_set_stall(pcd, ep_handle);

    return ret;
}

int hal_usb_ep_stall_clear(void *ep_handle)
{
    int ret = ESUCCESS;
    T_USB_DC *pcd = hal_usb_pcd;
    T_USB_DC_EP *ep = (T_USB_DC_EP *)ep_handle;

    USB_ASSERT(HAL_USB_EP_HANDLE_VALIDITY_CHECK(ep));

    usb_dc_ep_clear_stall(pcd, ep);

    return ret;
}

uint16_t hal_usb_ep_stall_status_get(void *ep_handle)
{
    T_USB_DC_EP *ep = (T_USB_DC_EP *)ep_handle;

    USB_ASSERT(HAL_USB_EP_HANDLE_VALIDITY_CHECK(ep_handle));

    return (ep->stall);
}

int hal_usb_set_address(uint8_t addr)
{
    dcfg_data_t dcfg = {.d32 = 0 };

    dcfg.b.devaddr = addr;
    DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->dcfg, 0, dcfg.d32);

    return 0;
}

#ifdef IC_RTL87X3E_C
static bool shm_heap_available(void)
{
    return (shm_heap_info.addr != 0 && shm_heap_info.size != 0);
}
#endif

int hal_usb_init(void)
{
    int retval = 0;
    /*
    * Allocate PCD structure
    */
    hal_usb_pcd = common_ram_alloc(sizeof(T_USB_DC));
    if (hal_usb_pcd == NULL)
    {
        retval = __LINE__;
        goto FREE_ALL;
    }

    if (core_capacity_dma_mode_get() == DMA_MODE_SCATTER_GATHER)
    {
        dwc_otg_dev_dma_desc_t *setup_desc_addr =  pkt_ram_alloc(sizeof(dwc_otg_dev_dma_desc_t) * 2);
        if (setup_desc_addr == NULL)
        {
            retval = __LINE__;
            goto FREE_ALL;
        }
        hal_usb_pcd->setup_desc_addr[0] = setup_desc_addr;
        hal_usb_pcd->setup_desc_addr[1] = setup_desc_addr + 1;

        hal_usb_pcd->in_desc_addr =  pkt_ram_alloc(sizeof(dwc_otg_dev_dma_desc_t));
        if (hal_usb_pcd->in_desc_addr == NULL)
        {
            retval = __LINE__;
            goto FREE_ALL;
        }

        hal_usb_pcd->out_desc_addr = pkt_ram_alloc(sizeof(dwc_otg_dev_dma_desc_t));
        if (hal_usb_pcd->out_desc_addr == NULL)
        {
            retval = __LINE__;
            goto FREE_ALL;
        }
    }

    hal_usb_pcd->setup_pkt = pkt_ram_alloc(sizeof(*hal_usb_pcd->setup_pkt) * 5);
    if (hal_usb_pcd->setup_pkt == NULL)
    {
        retval = __LINE__;
        goto FREE_ALL;
    }

    return 0;

FREE_ALL:

    if (hal_usb_pcd)
    {
        if (hal_usb_pcd->setup_desc_addr[0])
        {
            pkt_ram_free(hal_usb_pcd->setup_desc_addr[0]);
        }
        if (hal_usb_pcd->in_desc_addr)
        {
            pkt_ram_free(hal_usb_pcd->in_desc_addr);
        }
        if (hal_usb_pcd->out_desc_addr)
        {
            pkt_ram_free(hal_usb_pcd->out_desc_addr);
        }
        if (hal_usb_pcd->setup_pkt)
        {
            pkt_ram_free(hal_usb_pcd->setup_pkt);
        }

        common_ram_free(hal_usb_pcd);
        hal_usb_pcd = NULL;
    }

    USB_PRINT_ERROR1("dwc_otg_driver_init: Error Line = %d", retval);
    return -ENOMEM;
}

int hal_usb_deinit(void)
{
    int retval = 0;
    T_USB_DC *pcd = hal_usb_pcd;

    if (pcd)
    {

        if (pcd->setup_pkt)
        {
            pkt_ram_free(pcd->setup_pkt);
        }

        if (pcd->setup_desc_addr[0])
        {
            pkt_ram_free(pcd->setup_desc_addr[0]);
        }
        if (pcd->in_desc_addr)
        {
            pkt_ram_free(pcd->in_desc_addr);
        }
        if (pcd->out_desc_addr)
        {
            pkt_ram_free(pcd->out_desc_addr);
        }

        common_ram_free(pcd);
        hal_usb_pcd = NULL;
    }

    return retval;
}

void hal_usb_suspendn_isr_handler(void)
{
    T_HAL_USB_IRQ irq =  HAL_USB_SUSPENDN_IRQ;
#ifdef CONFIG_SOC_SERIES_RTL87X3G
    AON_FAST_REG1X_USB_TYPE reg0x_usb;
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG1X_USB);
    reg0x_usb.suspend2resume_clr = 1;
    btaon_fast_write(AON_FAST_REG1X_USB, reg0x_usb.d16);
#endif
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
#ifdef CONFIG_SOC_SERIES_RTL87X3G
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG1X_USB);
    reg0x_usb.suspend2resume_clr = 0;
    btaon_fast_write(AON_FAST_REG1X_USB, reg0x_usb.d16);
#endif
}

#if MPI_SUPPORT
RAM_TEXT_SECTION
static void hal_usb_iepn_mpi_isr_handler(uint8_t epnum)
{
    T_USB_DC_EP *ep = hal_usb_ep_handle_get(USB_DIR_IN | epnum);
    USB_PRINT_INFO1("hal_usb_iepn_mpi_isr_handler:%d", epnum);
    if (epnum == 0)
    {
        usb_dc_handle_in_epn_intr(ep, 0);
    }
    else
    {
        if (ep->isr_handler)
        {
            ep->isr_handler(ep, epnum);
        }
    }
}

RAM_TEXT_SECTION
static void hal_usb_oepn_mpi_isr_handler(uint8_t epnum)
{
    T_USB_DC_EP *ep = hal_usb_ep_handle_get(USB_DIR_OUT | epnum);
    USB_PRINT_INFO1("hal_usb_oepn_mpi_isr_handler:%d", epnum);
    if (epnum == 0)
    {
        usb_dc_handle_out_epn_intr(ep, 0);
    }
    else
    {
        if (ep->isr_handler)
        {
            ep->isr_handler(ep, epnum);
        }
    }
}

static void hal_usb_iep0_isr_handler(void)
{
    hal_usb_iepn_mpi_isr_handler(0);
}

static void hal_usb_oep0_isr_handler(void)
{
    hal_usb_oepn_mpi_isr_handler(0);
}

static void hal_usb_iep1_isr_handler(void)
{
    hal_usb_iepn_mpi_isr_handler(1);
}

static void hal_usb_oep1_isr_handler(void)
{
    hal_usb_oepn_mpi_isr_handler(1);
}

static void hal_usb_iep2_isr_handler(void)
{
    hal_usb_iepn_mpi_isr_handler(2);
}

static void hal_usb_oep2_isr_handler(void)
{
    hal_usb_oepn_mpi_isr_handler(2);
}

static void hal_usb_iep3_isr_handler(void)
{
    hal_usb_iepn_mpi_isr_handler(3);
}

static void hal_usb_oep3_isr_handler(void)
{
    hal_usb_oepn_mpi_isr_handler(3);
}

static void hal_usb_iep4_isr_handler(void)
{
    hal_usb_iepn_mpi_isr_handler(4);
}

static void hal_usb_oep4_isr_handler(void)
{
    hal_usb_oepn_mpi_isr_handler(4);
}

static void hal_usb_iep5_isr_handler(void)
{
    hal_usb_iepn_mpi_isr_handler(5);
}

static void hal_usb_oep5_isr_handler(void)
{
    hal_usb_oepn_mpi_isr_handler(5);
}

static void hal_usb_iep6_isr_handler(void)
{
    hal_usb_iepn_mpi_isr_handler(6);
}

static void hal_usb_oep6_isr_handler(void)
{
    hal_usb_oepn_mpi_isr_handler(6);
}
#define HAL_USB_IEPn_ISR_HANDLER(num)   hal_usb_iep##num##_isr_handler
#define HAL_USB_OEPn_ISR_HANDLER(num)   hal_usb_oep##num##_isr_handler

#endif

int hal_usb_isr_update(uint32_t irq_group, T_HAL_USB_ISR_HOOKS *hooks)
{
    T_USB_DC_EP *ep = NULL;
    T_USB_DC *pcd = hal_usb_pcd;

    switch (irq_group)
    {
    case HAL_USB_IRQ_GROUP_SYS:
        {
            pcd->priv = hooks;
        }
        break;

    case HAL_USB_IRQ_GROUP_IEP0:
        {
            ep = hal_usb_ep_handle_get(USB_DIR_IN | 0);
            ep->priv = hooks;
            ep->isr_handler = NULL;
            RamVectorTableUpdate(USB_IN_EP_INT_0_VECTORn, hal_usb_iep0_isr_handler);
        }
        break;

    case HAL_USB_IRQ_GROUP_OEP0:
        {
            ep = hal_usb_ep_handle_get(USB_DIR_OUT | 0);
            ep->priv = hooks;
            ep->isr_handler = NULL;
            RamVectorTableUpdate(USB_OUT_EP_INT_0_VECTORn, hal_usb_oep0_isr_handler);
        }
        break;

    case HAL_USB_IRQ_GROUP_IEPn:
        {
            uint8_t num_in_eps = pcd->num_in_eps;
            for (uint8_t epnum = 1; epnum <= num_in_eps; epnum++)
            {
                ep = hal_usb_ep_handle_get(USB_DIR_IN | epnum);
                ep->priv = hooks;
                ep->isr_handler = usb_dc_handle_in_epn_intr;
            }

            RamVectorTableUpdate(USB_IN_EP_INT_1_VECTORn, hal_usb_iep1_isr_handler);
            RamVectorTableUpdate(USB_IN_EP_INT_2_VECTORn, hal_usb_iep2_isr_handler);
            RamVectorTableUpdate(USB_IN_EP_INT_3_VECTORn, hal_usb_iep3_isr_handler);
            RamVectorTableUpdate(USB_IN_EP_INT_4_VECTORn, hal_usb_iep4_isr_handler);
            RamVectorTableUpdate(USB_IN_EP_INT_5_VECTORn, hal_usb_iep5_isr_handler);
            RamVectorTableUpdate(USB_IN_EP_INT_6_VECTORn, hal_usb_iep6_isr_handler);
        }
        break;

    case HAL_USB_IRQ_GROUP_OEPn:
        {
            uint8_t num_out_eps = pcd->num_out_eps;
            for (uint8_t epnum = 1; epnum <= num_out_eps; epnum++)
            {
                ep = hal_usb_ep_handle_get(USB_DIR_OUT | epnum);
                ep->priv = hooks;
                ep->isr_handler = usb_dc_handle_out_epn_intr;
            }
            RamVectorTableUpdate(USB_OUT_EP_INT_1_VECTORn, hal_usb_oep1_isr_handler);
            RamVectorTableUpdate(USB_OUT_EP_INT_2_VECTORn, hal_usb_oep2_isr_handler);
            RamVectorTableUpdate(USB_OUT_EP_INT_3_VECTORn, hal_usb_oep3_isr_handler);
            RamVectorTableUpdate(USB_OUT_EP_INT_4_VECTORn, hal_usb_oep4_isr_handler);
            RamVectorTableUpdate(USB_OUT_EP_INT_5_VECTORn, hal_usb_oep5_isr_handler);
            RamVectorTableUpdate(USB_OUT_EP_INT_6_VECTORn, hal_usb_oep6_isr_handler);
        }
        break;

    case HAL_USB_IRQ_GROUP_SUSPENDN:
        {
            hal_usb_suspendn_isr_hooks = hooks;
#if defined(CONFIG_SOC_SERIES_RTL87X3D) || defined(IC_RTL87X3E_C)
            RamVectorTableUpdate(USB_UTMI_SUSPEND_N_IRQn, hal_usb_suspendn_isr_handler);
#elif defined(IC_RTL87X2J)
            RamVectorTableUpdate(USB_SUSPEND_N_INT_IRQn, hal_usb_suspendn_isr_handler);
#elif defined(CONFIG_SOC_SERIES_RTL87X3G)
            RamVectorTableUpdate(SUSPEND_N_INT_VECTORn, hal_usb_suspendn_isr_handler);
#endif
        }
        break;

    default:
        break;
    }
    return 0;
}

void hal_usb_global_isr_disable(void)
{
    usb_dc_disable_global_interrupts();
}

void hal_usb_global_isr_enable(void)
{
    usb_dc_enable_global_interrupts();
}

void hal_usb_ep0_isr_enable(void)
{
    usb_dc_ep_interrupt_enable(hal_usb_ep_handle_get(0));
}

void hal_usb_ep0_isr_disable(void)
{
    usb_dc_ep_interrupt_disable(hal_usb_ep_handle_get(0));
}

void hal_usb_in_ep_isr_enable(uint8_t num)
{
    usb_dc_ep_interrupt_enable(hal_usb_ep_handle_get(USB_DIR_IN | num));
}

void hal_usb_in_ep_isr_disable(uint8_t num)
{
    usb_dc_ep_interrupt_disable(hal_usb_ep_handle_get(USB_DIR_IN | num));
}

void hal_usb_out_ep_isr_enable(uint8_t num)
{
    usb_dc_ep_interrupt_enable(hal_usb_ep_handle_get(USB_DIR_OUT | num));
}

void hal_usb_out_ep_isr_disable(uint8_t num)
{
    usb_dc_ep_interrupt_disable(hal_usb_ep_handle_get(USB_DIR_OUT | num));
}

int hal_usb_mac_init(void)
{
    int retval = 0;
    /*
     * Disable the global interrupt until all the interrupt
     * handlers are installed.
     */
    usb_dc_disable_global_interrupts();

    retval = usb_dc_init(hal_usb_pcd);
    if (retval != 0)
    {
        goto end;
    }

#if defined(IC_RTL87X3E_C)
    RamVectorTableUpdate(USB_VECTORn, hal_usb_isr_handler);
#elif defined(CONFIG_SOC_SERIES_RTL87X3D)
    RamVectorTableUpdate(USB_IP_IRQn, hal_usb_isr_handler);
#elif defined(IC_RTL87X2J)
    RamVectorTableUpdate(USB_IRQn, hal_usb_isr_handler);
#elif defined(CONFIG_SOC_SERIES_RTL87X3G)
    RamVectorTableUpdate(USB_VECTORn, hal_usb_isr_handler);
#endif

    usb_dc_enable_global_interrupts();

end:
    USB_PRINT_INFO1("hal_usb_mac_init, usb low level init, ret %d", retval);

    return retval;

}

int hal_usb_mac_deinit(void)
{
    int retval = ESUCCESS;
    usb_dc_disable_global_interrupts();
    usb_dc_deinit(hal_usb_pcd);
    return retval;
}

int hal_usb_phy_power_on(void)
{
#if defined(CONFIG_SOC_SERIES_RTL87X3D) || defined(IC_RTL87X3E_C)
    extern int usb_rtk_enable_power_seq(unsigned char speed);
    usb_rtk_enable_power_seq(0);
    extern void update_usb_phy_parameters(void);
#elif defined(IC_RTL87X2J)
    extern int usb_rtk_enable_power_seq(void);
    usb_rtk_enable_power_seq();
    extern void (*update_usb_phy_parameters)(void);
#elif defined(CONFIG_SOC_SERIES_RTL87X3G)
    usb_rtk_enable_power_seq(PHY_MODE_DEVICE);
#endif
    update_usb_phy_parameters();

    return ESUCCESS;
}

int hal_usb_phy_power_down(void)
{
    usb_rtk_disable_power_seq();
#ifdef CONFIG_SOC_SERIES_RTL87X3G
    AON_FAST_REG1X_USB_TYPE reg0x_usb;
    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG1X_USB);
    reg0x_usb.suspend2resume_clr = 1;
    btaon_fast_write(AON_FAST_REG1X_USB, reg0x_usb.d16);

    platform_delay_ms(5);

    reg0x_usb.d16 = btaon_fast_read(AON_FAST_REG1X_USB);
    reg0x_usb.suspend2resume_clr = 0;
    btaon_fast_write(AON_FAST_REG1X_USB, reg0x_usb.d16);
#endif

    return ESUCCESS;
}

USB_USER_SPEC_SECTION
static void _hal_usb_isr_handler(void)
{
    uint32_t gintsts;
    T_HAL_USB_ISR_HOOKS *hooks = (T_HAL_USB_ISR_HOOKS *)hal_usb_pcd->priv;
    if (hooks && hooks->enter)
    {
        hooks->enter();
    }

    gintsts = DWC_READ_REG32(&REGS_CORE_GLOBAL->gintsts);
#define OTG_COMMON_INTR_MASK    0xF1010806UL
    if ((gintsts & OTG_COMMON_INTR_MASK) != 0)
    {
        usb_dc_handle_common_intr(hal_usb_pcd);
    }

    usb_dc_handle_intr(hal_usb_pcd);

    if (hooks && hooks->exit)
    {
        hooks->exit();
    }
}

static void hal_usb_isr_handler(void)
{
    _hal_usb_isr_handler();
}

int hal_usb_soft_attach(void)
{
    usb_dc_soft_connect(hal_usb_pcd);
    return ESUCCESS;
}

int hal_usb_soft_detach(void)
{
    usb_dc_soft_disconnect(hal_usb_pcd);
    return ESUCCESS;
}


int hal_usb_speed_set(T_HAL_USB_SPEED speed)
{
    core_capacity_speed_set(speed);

    return 0;
}

int hal_usb_remote_wakeup(void)
{
    int retval = 0;

    T_USB_DC *pcd = hal_usb_pcd;
    //usb_rtk_resume_sequence();
    usb_dc_remote_wakeup(pcd);

    return retval;
}

int hal_usb_suspend_enter(void)
{
    int ret = ESUCCESS;

    dsts_data_t dsts;
    dsts.d32 = DWC_READ_REG32(&REGS_DEV_GLOBAL->dsts);

    USB_PRINT_INFO1("hal_usb_suspend_enter, suspsts %d", dsts.b.suspsts);
    if (dsts.b.suspsts == 0)
    {
        ret = -EPERM;
    }
    else
    {
        usb_rtk_suspend_sequence();
    }

    return ret;
}

RAM_TEXT_SECTION
int hal_usb_suspend_exit(void)
{
    return usb_rtk_resume_sequence();
}

#if defined(CONFIG_SOC_SERIES_RTL87X3D) || defined(CONFIG_SOC_SERIES_RTL87X3G)
int hal_usb_wakeup_status_clear(void)
{
    return usb_rtk_wakeup_status_clear();
}

int hal_usb_wakeup_status_get(void)
{
    return usb_rtk_wakeup_status_get();
}
#else
int hal_usb_wakeup_status_clear(void)
{
    return -ENOTSUPP;
}

int hal_usb_wakeup_status_get(void)
{
    return -ENOTSUPP;
}
#endif

int hal_usb_do_test_mode(uint8_t sel)
{
    T_USB_DC *pcd = hal_usb_pcd;

    pcd->test_mode = sel;
    usb_dc_do_test_mode((void *)pcd);

    return 0;
}


