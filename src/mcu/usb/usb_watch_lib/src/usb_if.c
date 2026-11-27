#include "usb_config.h"
#include "usb_if.h"
#include "usb_common.h"
#include "os_task.h"
#include "os_msg.h"
#include "usb_reg.h"
#include "usb_bc12.h"
#include <string.h>
#if USB_DMA_MODE == SLAVE_MODE
#include "usb_slave.h"
#elif USB_DMA_MODE == BUFFER_DMA_MODE
#include "usb_bdma.h"
#elif USB_DMA_MODE == SCATTER_GATHER_DMA_MODE
#include "usb_sdma.h"
#endif
#include "usb_rtk_power_seq.h"
#include "usb_bc12_api.h"


// defined in "usb_rtk_power_seq.c"
extern void update_usb_phy_parameters(void);

// defined in "usb_bc12.c"
extern uint8_t usb_bc12_det(uint8_t detection_type);

static bool usb_started = false;



void usb_if_register_sd_cb(const T_MSC_SD_CB *sd_cb)
{
    msc_sd_cb = *sd_cb;
}

void usb_set_id_in_descriptor(T_USB_ID_TYPE type, uint16_t id)
{
    switch (type)
    {
    case USB_VENDOR_ID:
        device_descriptor.idVendor = id;
        break;

    case USB_PRODUCT_ID:
        device_descriptor.idProduct = id;
        break;

    default:
        break;
    }
}

void usb_set_string_in_descriptor(T_USB_STRING_TYPE type, const uint16_t *p_string, uint8_t len)
{
    if (len > 66)
    {
        len = 66;
    }

    switch (type)
    {
    case USB_MANUFACTURE_STRING:
    case USB_PRODUCT_STRING:
    case USB_SERIAL_NUMBER:
        string_descriptor[type].bLength = len;
        string_descriptor[type].bDescriptorType = USB_DT_STRING;
        memcpy(string_descriptor[type].wData, p_string, len - 2);
        break;

    default:
        break;
    }
}

T_USB_PORT_TYPE usb_detect_port_type(void)
{
    T_USB_PORT_TYPE type = USB_UNKNOWN_PORT;

#ifdef USB_BC12
    uint8_t bc12_res = usb_bc12_det(DO_HW_DETECT);
    USB_PRINT_INFO1("usb bc1.2 detect result: %d", bc12_res);

    if (bc12_res == BC12_TYPE_ADP_ERROR)
    {
        type = USB_UNKNOWN_PORT;
    }
    else if (bc12_res == BC12_TYPE_SDP_0P5A || bc12_res == BC12_TYPE_CDP_1P5A)
    {
        type = USB_CHARGE_DATA_PORT;
    }
    else
    {
        type = USB_CHARGE_ONLY_PORT;
    }
#endif

    return type;
}

int usb_if_start(void)
{
    int result = 0;

    if (usb_started)
    {
        USB_PRINT_INFO0("usb has already started!");
        return 1;
    }

#ifdef USB_BC12
    uint8_t bc12_res = usb_bc12_det(DO_HW_DETECT);
    USB_PRINT_INFO1("usb bc1.2 detect result: %d", bc12_res);
    if (bc12_res != BC12_TYPE_SDP_0P5A && bc12_res != BC12_TYPE_CDP_1P5A)
    {
        result = -1;
        goto fail1;
    }
#endif

    USB_PRINT_TRACE7("usb_start: data on %d, data off %d, buf on %d, buf off %d DTCM0 %d ITCM1 %d dsps %d",
                     os_mem_peek(OS_MEM_TYPE_DATA), os_mem_peek(OS_MEM_TYPE_DATA),
                     os_mem_peek(OS_MEM_TYPE_BUFFER), os_mem_peek(OS_MEM_TYPE_BUFFER),
                     os_mem_peek(OS_MEM_TYPE_DATA), os_mem_peek(OS_MEM_TYPE_DATA),
                     os_mem_peek(OS_MEM_TYPE_SHARING));

    /* USB Power Sequence */
    if (usb_rtk_enable_power_seq(0) != 0)
    {
        result = -2;
        goto fail2;
    }

    update_usb_phy_parameters();

#if USB_DMA_MODE == SLAVE_MODE
    malloc_for_slv();
    slv_queue_init();

#elif USB_DMA_MODE == SCATTER_GATHER_DMA_MODE
    if (!malloc_for_sdma())
    {
        result = -3;
        goto fail3;
    }
    sdma_queue_init();

#elif USB_DMA_MODE == BUFFER_DMA_MODE
    malloc_for_bdma();

#endif

    if (!os_msg_queue_create(&usb_watch_queue_handle, NULL, 0x10, sizeof(T_USB_WATCH_MSG)))
    {
        result = -4;
        goto fail4;
    }

    if (!os_task_create(&usb_watch_task_handle, "USB_WATCH_TASK", usb_watch_task, NULL,
                        USB_TASK_STACK_SIZE, 1))
    {
        result = -5;
        goto fail5;
    }

    enable_usb_interrupt();
    usb_controller_init();
    usb_device_init();

    sdma_reset_get_configuration();

    usb_started = true;
    return 0;

fail5:
    os_msg_queue_delete(usb_watch_queue_handle);
    usb_watch_queue_handle = NULL;
fail4:
fail3:
    free_for_sdma();
fail2:
    usb_rtk_disable_power_seq();
#ifdef USB_BC12
fail1:
#endif
    usb_started = false;
    return result;
}

int usb_if_stop(void)
{
    if (!usb_started)
    {
        USB_PRINT_INFO0("usb has already stopped!");
        return 1;
    }

    USB_PRINT_INFO0("usb_stop: ++");

    NVIC_DisableIRQ(USB_IRQn);

    dctl_data_t dctl;
    dctl.d32 = USB->DCTL;
    dctl.b.sftdiscon = 1;
    USB->DCTL = dctl.d32;

    os_task_delete(usb_watch_task_handle);
    usb_watch_task_handle = NULL;

    os_msg_queue_delete(usb_watch_queue_handle);
    usb_watch_queue_handle = NULL;

#if USB_DMA_MODE == SLAVE_MODE

#elif USB_DMA_MODE == SCATTER_GATHER_DMA_MODE
    sdma_queue_reset();
    free_for_sdma();
#elif USB_DMA_MODE == BUFFER_DMA_MODE

#endif

    usb_rtk_disable_power_seq();

    sdma_reset_get_configuration();

    usb_started = false;
    return 0;
}


