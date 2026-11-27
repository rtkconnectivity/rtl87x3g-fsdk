#include "usb_common.h"
#include "rtl876x.h"
#include "vector_table.h"
#include "trace.h"
#include "os_mem.h"
#include "rtl876x_nvic.h"
#include "usb_reg.h"
#include "dwc_otg_regs.h"
#include "os_task.h"
#include "os_msg.h"
#include "os_queue.h"
#include "string.h"
#include "usb_ch9.h"
#include "os_sched.h"
#include "usb_if.h"
#if USB_DMA_MODE == SLAVE_MODE
#include "usb_slave.h"
#elif USB_DMA_MODE == BUFFER_DMA_MODE
#include "usb_bdma.h"
#elif USB_DMA_MODE == SCATTER_GATHER_DMA_MODE
#include "usb_sdma.h"
#endif

#if USE_DBG_DIRECT
#undef USB_PRINT_ERROR1
#define USB_PRINT_ERROR1 DBG_DIRECT
#undef USB_PRINT_INFO0
#define USB_PRINT_INFO0 DBG_DIRECT
#undef USB_PRINT_INFO1
#define USB_PRINT_INFO1 DBG_DIRECT
#undef USB_PRINT_INFO2
#define USB_PRINT_INFO2 DBG_DIRECT
#undef USB_PRINT_INFO3
#define USB_PRINT_INFO3 DBG_DIRECT
#undef USB_PRINT_INFO4
#define USB_PRINT_INFO4 DBG_DIRECT
#undef USB_PRINT_INFO5
#define USB_PRINT_INFO5 DBG_DIRECT
#undef TRACE_BINARY
#define TRACE_BINARY(...) "a"
#endif

__align(4) struct usb_device_descriptor device_descriptor =
{
    .bLength = USB_DT_DEVICE_SIZE,
    .bDescriptorType = USB_DT_DEVICE,

    .bcdUSB = 0x0200,
    .bDeviceClass = 0,
    .bDeviceSubClass = 0,
    .bDeviceProtocol = 0,
    .bMaxPacketSize0 = 64,
    .idVendor = 0x8888,
    .idProduct = 0x1234,
    .bcdDevice = 0x0100,
    .iManufacturer = USB_MANUFACTURE_STRING,
    .iProduct = USB_PRODUCT_STRING,
    .iSerialNumber = USB_SERIAL_NUMBER,
    .bNumConfigurations = 0x01,
};



__align(4) const struct usb_descriptor_set descriptor_set =
{
    .config_descriptor =
    {
        .bLength = USB_DT_CONFIG_SIZE,
        .bDescriptorType = USB_DT_CONFIG,

        /** To be caculated **/
        .wTotalLength = USB_DT_CONFIG_SIZE + USB_DT_INTERFACE_SIZE + USB_DT_ENDPOINT_SIZE * 2,
        .bNumInterfaces = 0x1,
        .bConfigurationValue = 0x1,
        .iConfiguration = 0x00,
        .bmAttributes = 0x80,
        .bMaxPower = 250,
    },

    .interface_descriptor =
    {
        .bLength = USB_DT_INTERFACE_SIZE,
        .bDescriptorType = USB_DT_INTERFACE,

        .bInterfaceNumber = 0x0,
        .bAlternateSetting = 0x0,
        .bNumEndpoints = 0x2,
        .bInterfaceClass = USB_CLASS_MASS_STORAGE,
        .bInterfaceSubClass = 0x06,  // SCSI command set
        .bInterfaceProtocol = 0x50,  // use bulk transfer only
        .iInterface = 0x00,
    },
    .in_ep1_descriptor =
    {
        .bLength = USB_DT_ENDPOINT_SIZE,
        .bDescriptorType = USB_DT_ENDPOINT,

        .bEndpointAddress = 0x81,   // IN EP1
        .bmAttributes = USB_ENDPOINT_XFER_BULK,
#if USE_MPS64_IN_HS
        .wMaxPacketSize = 64,
#else
        .wMaxPacketSize = 512,
#endif
        .bInterval = 0x00,  // ignored for bulk ep
    },
    .out_ep1_descriptor =
    {
        .bLength = USB_DT_ENDPOINT_SIZE,
        .bDescriptorType = USB_DT_ENDPOINT,

        .bEndpointAddress = 0x01,   // OUT EP1
        .bmAttributes = USB_ENDPOINT_XFER_BULK,
#if USE_MPS64_IN_HS
        .wMaxPacketSize = 64,
#else
        .wMaxPacketSize = 512,
#endif
        .bInterval = 0x00,  // ignored for bulk ep
    },
};

//const uint8_t language_id_descriptor[4] = {0x04, 0x03, 0x09, 0x04};

T_STRING_DECSCRIPTOR string_descriptor[] =
{
    [0] =  // language id descriptor
    {
        .bLength = 0x04,
        .bDescriptorType = USB_DT_STRING,
        .wData[0] = 0x0409,
    },

    [USB_MANUFACTURE_STRING] =
    {
        .bLength = 30,
        .bDescriptorType = USB_DT_STRING,
        .wData = L"Manufacturer string",
    },

    [USB_PRODUCT_STRING] =
    {
        .bLength = 27,
        .bDescriptorType = USB_DT_STRING,
        .wData = L"Productor string",
    },

    [USB_SERIAL_NUMBER] =
    {
        .bLength = 11,
        .bDescriptorType = USB_DT_STRING,
        .wData = L"2021-12-34",
    },
};

__align(4) const struct usb_qualifier_descriptor qualifier_descriptor =
{
    .bLength = sizeof(struct usb_qualifier_descriptor),
    .bDescriptorType = USB_DT_DEVICE_QUALIFIER,

    .bcdUSB = 0x0200,
    .bDeviceClass = 0,
    .bDeviceSubClass = 0,
    .bDeviceProtocol = 0,
    .bMaxPacketSize0 = 64,
    .bNumConfigurations = 0x01,
    .bRESERVED = 0,
};

__align(4) const uint8_t standard_inquiry_data[36] =
#if 1
{
    0x00,          /* Direct Access Device */
    0x80,          /* RMB = 1: Removable Medium */
    0x00,          /* Version: No conformance claim to standard */
    0x01,

    31,            /* Additional Length */
    0x00,          /* Reserved */
    0x00,
    0x00,
    /* Vendor Identification, 8 Bytes */
    'R', 'e', 'a', 'l', 't', 'e', 'k', ' ',
    /* Product Identification, 16 Bytes */
    'R', 'T', 'L', '8', '7', '6', '3', 'E', 'W',
    ' ', 'D', 'i', 's', 'k', ' ', ' ',
    /* Product Revision Level, 4 Bytes */
    '1', '.', '0', ' '
};
#else
    {
        0x00, // Direct Access Device
        0x80, // RMB = 1: Removable Medium
        0x00, // Version: No conformance claim to standard
        0x01, // Response Data Format

        0x1F, // Additional Length
        0x00, // Reserved
        0x00, // Reserved
        0x00, // Reserved
        0xB5, 0xE7, 0XC4, 0xD4, 0xC8, 0xA6, 0xC8, 0xA6, // Vendor Identification: Dian Nao Quan Quan

        // Product Identification: Wo Zi Ji Zuo De Jia U Pan
        0xD7, 0xD4, 0xBC, 0xBA, 0xD7, 0xF6, 0xB5, 0xC4, 0xBC, 0xD9, 0x55, 0xC5, 0xCC, 0x00, 0x00, 0x00,
        0x31, 0x2E, 0x30, 0x31 // Product Revision Level: 1.01
    };
#endif




void *usb_watch_task_handle = NULL;
void *usb_watch_queue_handle = NULL;

T_MSC_SD_CB msc_sd_cb = {0};

static void USB_Handler(void)
{
    uint32_t gintsts, gintmsk, act_intr;
    gintsts = USB->GINTSTS;
    gintmsk = USB->GINTMSK;
    act_intr = gintsts & gintmsk;
    USB_PRINT_INFO3("GINTSTS: 0x%x. GINTMSK: 0x%x. GINTSTS & GINTMSK: 0x%x", gintsts, gintmsk,
                    act_intr);

    // write 1 to clear the interrupt status bits
    USB->GINTSTS = act_intr;

#if USB_DMA_MODE == SLAVE_MODE
    if (act_intr & USB_GINTSTS_RXFLVL)
    {
        gintmsk &= ~USB_GINTSTS_RXFLVL;
    }
#endif
    if (act_intr & USB_GINTSTS_OEPINT)
    {
        gintmsk &= ~USB_GINTSTS_OEPINT;
    }
    if (act_intr & USB_GINTSTS_IEPINT)
    {
        gintmsk &= ~USB_GINTSTS_IEPINT;
    }
    if (act_intr & USB_GINTSTS_GOUTNAKEFF)
    {
        gintmsk &= ~USB_GINTSTS_GOUTNAKEFF;
    }
    USB->GINTMSK = gintmsk;

    T_USB_WATCH_MSG usb_watch_msg;
    usb_watch_msg.type = USB_MSG_GINT;
    usb_watch_msg.msg = act_intr;
    usb_watch_send_msg(&usb_watch_msg);
}

void *usb_pbuf_malloc(size_t size)
{
    if (size & 0x3)
    {
        // size should round up to dword aligned
        size &= ~0x3;
        size += 0x4;
    }
    return os_mem_alloc(OS_MEM_TYPE_SHARING, size);
}

void usb_watch_send_msg(T_USB_WATCH_MSG *p_msg)
{
    if (!os_msg_send(usb_watch_queue_handle, p_msg, 0))
    {
        USB_PRINT_ERROR1("usb watch send message failed. Line: %d", __LINE__);
    }
}

void enable_usb_interrupt(void)
{
    RamVectorTableUpdate(USB_VECTORn, (IRQ_Fun)USB_Handler);

    NVIC_InitTypeDef nvic_init_struct;
    nvic_init_struct.NVIC_IRQChannel         = USB_IRQn;
    nvic_init_struct.NVIC_IRQChannelCmd      = (FunctionalState)ENABLE;
    nvic_init_struct.NVIC_IRQChannelPriority = 4;
    NVIC_Init(&nvic_init_struct);
}

// refer to databook p353
void usb_core_soft_reset(void)
{
    USB_PRINT_INFO0("usb_core_soft_reset start");

    // wait until AHB Master is IDLE
    while (!(USB->GRSTCTL & USB_GRSTCTL_AHBIDLE));

    // CSftRst is W/R. other bit is R or R/W1S
    USB->GRSTCTL = USB_GRSTCTL_CSFTRST;

    // check whether reset is done
    // USB_GRSTCTL_CSFTRSTDONE is not support by this IP version?
//    while(!(USB->GRSTCTL & USB_GRSTCTL_CSFTRSTDONE));
    while (USB->GRSTCTL & USB_GRSTCTL_CSFTRST);

    os_delay(1);

    USB_PRINT_INFO0("usb_core_soft_reset end");
}

// refer to programming guide p31
void usb_controller_init(void)
{
    /** step 2 **/
    gahbcfg_data_t gahbcgf;
    gahbcgf.d32 = USB->GAHBCFG;
#if USB_DMA_MODE == SLAVE_MODE
    gahbcgf.b.dmaenable = 0x0;
#elif USB_DMA_MODE == BUFFER_DMA_MODE || USB_DMA_MODE == SCATTER_GATHER_DMA_MODE
    gahbcgf.b.dmaenable = 0x1;
#endif
    gahbcgf.b.hburstlen = DWC_GAHBCFG_INT_DMA_BURST_INCR4;
    gahbcgf.b.ahbsingle = 0;

    gahbcgf.b.glblintrmsk = 1;
    USB->GAHBCFG = gahbcgf.d32;

    /** step 3 **/
    gintmsk_data_t gintmsk;
    gintmsk.d32 = USB->GINTMSK;
    gintmsk.b.rxstsqlvl = 0;
    USB->GINTMSK = gintmsk.d32;

    /** step 5 **/
    gusbcfg_data_t gusbcfg;
    gusbcfg.d32 = USB->GUSBCFG;
    // interpacket interval timeout calibaration, refer to data book p345
    gusbcfg.b.toutcal = 0x0;
    // USB Turnaround Time, refer to data book p341
    gusbcfg.b.usbtrdtim = 0x5;
    USB->GUSBCFG = gusbcfg.d32;

    /** step 6 **/
    gintmsk.d32 = USB->GINTMSK;
    gintmsk.b.otgintr = 0x1;
    gintmsk.b.modemismatch = 0x1;
    USB->GINTMSK = gintmsk.d32;

    /** step Note **/
    gintsts_data_t gintsts;
    gintsts.d32 = USB->GINTSTS;
    // w1c
    gintsts.b.sofintr = 0x1;
    USB->GINTSTS = gintsts.d32;
}

// refer to programming guide p168
void usb_device_init(void)
{
    /** prerequisites **/
    gintmsk_data_t gintmsk;
    gintmsk.d32 = USB->GINTMSK;
#if USB_DMA_MODE == SLAVE_MODE
//    gintmsk.b.nptxfempty = 0x1;
    gintmsk.b.rxstsqlvl = 0x1;
#elif USB_DMA_MODE == BUFFER_DMA_MODE || USB_DMA_MODE == SCATTER_GATHER_DMA_MODE
    gintmsk.b.nptxfempty = 0x0;
    gintmsk.b.rxstsqlvl = 0x0;
#endif
    USB->GINTMSK = gintmsk.d32;

    /** step 1 **/
    dcfg_data_t dcfg;
    dcfg.d32 = USB->DCFG;
#if USB_DMA_MODE == SLAVE_MODE || USB_DMA_MODE == BUFFER_DMA_MODE
    // used together with gahbcgf.b.dmaenable to select slave mode or buffer dma mode
    dcfg.b.descdma = 0x0;
#elif USB_DMA_MODE == SCATTER_GATHER_DMA_MODE
    dcfg.b.descdma = 0x1;
#endif
    // High speed USB 2.0 PHY clock is 30 MHz or 60 MHz
    dcfg.b.devspd = 0x0;
    // Non-Zero-Length Status OUT Handshake
    dcfg.b.nzstsouthshk = 0x0;
    // TD: add periodic transfer support
    // but OTG_NUM_PERIO_EPS == 0, not support periodic IN transfer? how about periodic OUT transfer?
    USB->DCFG = dcfg.d32;

    /** step 3 **/
    dctl_data_t dctl;
    dctl.d32 = USB->DCTL;
    dctl.b.sftdiscon = 0x0;
    USB->DCTL = dctl.d32;

    /** step 5 **/
    gintmsk.d32 = USB->GINTMSK;
    gintmsk.b.usbreset = 0x1;
    gintmsk.b.enumdone = 0x1;
    gintmsk.b.erlysuspend = 0x1;
    gintmsk.b.usbsuspend = 0x1;
//    gintmsk.b.sofintr = 0x1;
    USB->GINTMSK = gintmsk.d32;
}

// refer to programming guide p172
void init_on_usb_reset(void)
{
    USB_PRINT_INFO4("GHWCFG1/2/3/4: 0x%x, 0x%x, 0x%x, 0x%x", USB->GHWCFG1, USB->GHWCFG2, USB->GHWCFG3,
                    USB->GHWCFG4);

    /** step 1 **/
    depctl_data_t doepctl;
    for (int i = 0; i < USB_EP_NUM; ++i)
    {
        doepctl.d32 = USB->DOEP[i].DOEPCTL;
        doepctl.b.snak = 0x1;
        USB->DOEP[i].DOEPCTL = doepctl.d32;
    }

    /** unmask NPTxFEmp, RxFLvl and I/OEPINT? **/
    gintmsk_data_t gintmsk;
    gintmsk.d32 = USB->GINTMSK;
//    gintmsk.b.rxstsqlvl = 0x1;
//    gintmsk.b.nptxfempty = 0x1;
    gintmsk.b.inepintr = 0x1;
    gintmsk.b.outepintr = 0x1;
    USB->GINTMSK = gintmsk.d32;

    /** step 2 **/
    // not unmask GINTMSK.I/OEPIntMsk yet. is it necessary?
    // EP interrupt level:
    // GINTMSK.I/OEPIntMsk: system level mask (GINTSTS)
    // DAINTMSK: mask all interrupt of each ep (DAINT)
    // DI/OEPMSK: mask each interrupt of all ep
    // DIEPEMPMSK: mask each (fifo empty) interrupt of each ep (DI/OEPINTn)

    daint_data_t daintmsk;
    daintmsk.d32 = USB->DAINTMSK;
    daintmsk.b.inep0 = 0x1;
    daintmsk.b.outep0 = 0x1;
    USB->DAINTMSK = daintmsk.d32;

#if USB_DMA_MODE == SLAVE_MODE
    doepmsk_data_t doepmsk;
    doepmsk.d32 = USB->DOEPMSK;
    doepmsk.b.setup = 0x1;  // setup phase done
    doepmsk.b.xfercompl = 0x1;  // used with dma?
    USB->DOEPMSK = doepmsk.d32;

    diepmsk_data_t diepmsk;
    diepmsk.d32 = USB->DIEPMSK;
    diepmsk.b.xfercompl = 0x1;
    diepmsk.b.timeout = 0x1;  // used with dma
    USB->DIEPMSK = diepmsk.d32;

#elif USB_DMA_MODE == SCATTER_GATHER_DMA_MODE || USB_DMA_MODE == BUFFER_DMA_MODE
    // refer to programming guide p298
    diepmsk_data_t diepmsk;
    diepmsk.d32 = USB->DIEPMSK;
    diepmsk.b.xfercompl = 0x1;
//    diepmsk.b.intktxfemp = 0x1;
    diepmsk.b.bna = 0x1;
    diepmsk.b.ahberr = 0x1;
//    diepmsk.b.timeout = 0x1;
    USB->DIEPMSK = diepmsk.d32;

    doepmsk_data_t doepmsk;
    doepmsk.d32 = USB->DOEPMSK;
    doepmsk.b.setup = 0x1;  // setup phase done
    doepmsk.b.xfercompl = 0x1;
    doepmsk.b.stsphsercvd = 0x1;
    doepmsk.b.bna = 0x1;
    doepmsk.b.ahberr = 0x1;
    USB->DOEPMSK = doepmsk.d32;
#endif

    /** step 4, refer to programming guide p37 **/
#if USE_TXFIFO_RESIZING > 0
    USB_PRINT_INFO4("DTXFSTS0/1/2/3: 0x%x, 0x%x, 0x%x, 0x%x", USB->DIEP[0].DTXFSTS,
                    USB->DIEP[1].DTXFSTS, USB->DIEP[2].DTXFSTS, USB->DIEP[3].DTXFSTS);
    USB_PRINT_INFO2("GRXFSIZ: 0x%x, GNPTXFSIZ: 0x%x", USB->GRXFSIZ, USB->GNPTXFSIZ);
    USB_PRINT_INFO5("DIEPTXF1~4: 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, ", USB->DIEPTXF[0], USB->DIEPTXF[1],
                    USB->DIEPTXF[2], USB->DIEPTXF[3], USB->DIEPTXF[4]);

    USB->GRXFSIZ = USB_RXFIFO_DEPTH;

    fifosize_data_t fifosize;
    fifosize.b.startaddr = USB_TXFIFO0_ADDR;
    fifosize.b.depth = USB_TXFIFO0_DEPTH;
    USB->GNPTXFSIZ = fifosize.d32;

    fifosize.b.startaddr = USB_TXFIFO1_ADDR;
    fifosize.b.depth = USB_TXFIFO1_DEPTH;
    USB->DIEPTXF[0] = fifosize.d32;

    fifosize.b.startaddr = USB_TXFIFO2_ADDR;
    fifosize.b.depth = USB_TXFIFO2_DEPTH;
    USB->DIEPTXF[1] = fifosize.d32;

    fifosize.b.startaddr = USB_TXFIFO3_ADDR;
    fifosize.b.depth = USB_TXFIFO3_DEPTH;
    USB->DIEPTXF[2] = fifosize.d32;

    fifosize.b.startaddr = USB_TXFIFO4_ADDR;
    fifosize.b.depth = USB_TXFIFO4_DEPTH;
    USB->DIEPTXF[3] = fifosize.d32;

    fifosize.b.startaddr = USB_TXFIFO5_ADDR;
    fifosize.b.depth = USB_TXFIFO5_DEPTH;
    USB->DIEPTXF[4] = fifosize.d32;
#endif

    for (uint8_t i = 0; i < 8; ++i)
    {
        depctl_data_t diepctl = {.d32 = USB->DIEP[i].DIEPCTL};
        diepctl.b.txfnum = i;
        USB->DIEP[i].DIEPCTL = diepctl.d32;
    }

    grstctl_t grstctl;
    grstctl.d32 = 0;
    grstctl.b.txfnum = 0x10;
    grstctl.b.txfflsh = 0x01;
    grstctl.b.rxfflsh = 0x01;
    USB->GRSTCTL = grstctl.d32;
    do
    {
        grstctl.d32 = USB->GRSTCTL;
    }
    while (grstctl.b.txfflsh || grstctl.b.rxfflsh);

    USB_PRINT_INFO4("DTXFSTS0/1/2/3: 0x%x, 0x%x, 0x%x, 0x%x", USB->DIEP[0].DTXFSTS,
                    USB->DIEP[1].DTXFSTS, USB->DIEP[2].DTXFSTS, USB->DIEP[3].DTXFSTS);
    USB_PRINT_INFO2("GRXFSIZ: 0x%x, GNPTXFSIZ: 0x%x", USB->GRXFSIZ, USB->GNPTXFSIZ);
    USB_PRINT_INFO5("DIEPTXF1~4: 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, ", USB->DIEPTXF[0], USB->DIEPTXF[1],
                    USB->DIEPTXF[2], USB->DIEPTXF[3], USB->DIEPTXF[4]);

    /** step 5 **/
    dcfg_data_t dcfg;
    dcfg.d32 = USB->DCFG;
    dcfg.b.devaddr = 0x0;
    USB->DCFG = dcfg.d32;

    /** step 6 **/
#if USB_DMA_MODE == SLAVE_MODE
    deptsiz0_data_t doeptsiz0;
    doeptsiz0.d32 = USB->DOEP[0].DOEPTSIZ;
    doeptsiz0.b.supcnt = 3;
    USB->DOEP[0].DOEPTSIZ = doeptsiz0.d32;

#elif USB_DMA_MODE == BUFFER_DMA_MODE
    deptsiz0_data_t doeptsiz0;
    doeptsiz0.d32 = USB->DOEP[0].DOEPTSIZ;
    doeptsiz0.b.supcnt = 3;
    USB->DOEP[0].DOEPTSIZ = doeptsiz0.d32;

    USB->DOEP[0].DOEPDMA = (uint32_t)&rx_setup_pkt;
#endif
}

// refer to programming guide p173
void init_on_enum_cmpl(void)
{
    // intr EnumDone means speed enumeration is complete

    /** step 1 **/
    dsts_data_t dsts;
    dsts.d32 = USB->DSTS;

    /** step 2 **/
    depctl_data_t diepctl0, doepctl0;
    diepctl0.d32 = USB->DIEP[0].DIEPCTL;
    doepctl0.d32 = USB->DOEP[0].DOEPCTL;
    // `define OTG_TX_DINEP_DFIFO_DEPTH_0 32 (DWORD)
    switch (dsts.b.enumspd)
    {
    case DWC_DSTS_ENUMSPD_LS_PHY_6MHZ:
        USB_PRINT_INFO0("DWC_DSTS_ENUMSPD_LS_PHY_6MHZ");
        diepctl0.b.mps = DWC_DEP0CTL_MPS_8;
        doepctl0.b.mps = DWC_DEP0CTL_MPS_8;
        break;
    case DWC_DSTS_ENUMSPD_HS_PHY_30MHZ_OR_60MHZ:
        USB_PRINT_INFO0("DWC_DSTS_ENUMSPD_HS_PHY_30MHZ_OR_60MHZ");
        diepctl0.b.mps = DWC_DEP0CTL_MPS_64;
        doepctl0.b.mps = DWC_DEP0CTL_MPS_64;
        break;
    case DWC_DSTS_ENUMSPD_FS_PHY_30MHZ_OR_60MHZ:
        USB_PRINT_INFO0("DWC_DSTS_ENUMSPD_FS_PHY_30MHZ_OR_60MHZ");
        diepctl0.b.mps = DWC_DEP0CTL_MPS_64;
        doepctl0.b.mps = DWC_DEP0CTL_MPS_64;
        break;
    case DWC_DSTS_ENUMSPD_FS_PHY_48MHZ:
        USB_PRINT_INFO0("DWC_DSTS_ENUMSPD_FS_PHY_48MHZ");
        diepctl0.b.mps = DWC_DEP0CTL_MPS_64;
        doepctl0.b.mps = DWC_DEP0CTL_MPS_64;
        break;
    default:
        USB_PRINT_INFO0("DWC_DSTS_ENUMSPD_??_PHY_??MHZ");
        diepctl0.b.mps = DWC_DEP0CTL_MPS_64;
        doepctl0.b.mps = DWC_DEP0CTL_MPS_64;
        break;
    }
    USB->DIEP[0].DIEPCTL = diepctl0.d32;
    USB->DOEP[0].DOEPCTL = doepctl0.d32;

    /** step 3 **/
#if USB_DMA_MODE == BUFFER_DMA_MODE
    extern void bufdma_ctrl_setup_stage(void);
    bufdma_ctrl_setup_stage();

#elif USB_DMA_MODE == SCATTER_GATHER_DMA_MODE
    sdma_ep0_sm(EP0_EVENT_ENUM_DONE, NULL);

#endif

    /** step 4 **/
//    gintmsk_data_t gintmsk;
//    gintmsk.d32 = USB->GINTMSK;
//    gintmsk.b.sofintr = 0x1;
//    USB->GINTMSK = gintmsk.d32;
}

uint32_t get_in_ep_mps(uint8_t epn)
{
    uint32_t mps;
    if (epn == 0)
    {
        depctl_data_t diepctl0;
        diepctl0.d32 = USB->DIEP[0].DIEPCTL;
        switch (diepctl0.b.mps)
        {
        case 0x0:
            mps = 64;
            break;
        case 0x1:
            mps = 32;
            break;
        case 0x2:
            mps = 16;
            break;
        case 0x3:
            mps = 8;
            break;
        default:
            mps = 64;
            USB_PRINT_ERROR0("get mps error in get_in_ep_mps()");
            break;
        }
    }
    else
    {
        depctl_data_t diepctln;
        diepctln.d32 = USB->DIEP[epn].DIEPCTL;
        mps = diepctln.b.mps;
    }

    return mps;
}

uint32_t get_out_ep_mps(uint8_t epn)
{
    uint32_t mps;
    if (epn == 0)
    {
        depctl_data_t doepctl0;
        doepctl0.d32 = USB->DOEP[0].DOEPCTL;
        switch (doepctl0.b.mps)
        {
        case 0x0:
            mps = 64;
            break;
        case 0x1:
            mps = 32;
            break;
        case 0x2:
            mps = 16;
            break;
        case 0x3:
            mps = 8;
            break;
        default:
            mps = 64;
            USB_PRINT_ERROR0("get mps error in get_out_ep_mps()");
            break;
        }
    }
    else
    {
        depctl_data_t doepctln;
        doepctln.d32 = USB->DOEP[epn].DOEPCTL;
        mps = doepctln.b.mps;
    }

    return mps;
}


// refer to programming guide p177
bool set_global_out_nak(void)
{
    // to be tested
    gintsts_data_t gintsts;
    gintsts.d32 = USB->GINTSTS;
    if (gintsts.b.goutnakeff)
    {
        return false;
    }

    dctl_data_t dctl;
    dctl.d32 = USB->DCTL;
    if (dctl.b.goutnaksts == 0x1)
    {
        return false;
    }

    dctl.b.sgoutnak = 0x1;
    USB->DCTL = dctl.d32;

    gintmsk_data_t gintmsk;
    gintmsk.d32 = USB->GINTMSK;
    gintmsk.b.goutnakeff = 0x1;
    USB->GINTMSK = gintmsk.d32;

    return true;
}

static uint8_t ep_to_stall = 0;  // used as a bitmap

bool try_stall_out_ep(uint8_t epn)
{
    if (set_global_out_nak() == false)
    {
        return false;
    }

    ep_to_stall |= (1 << epn);

    return true;
}

void stall_pending_out_ep(void)
{
    for (uint8_t i = 0; i < 8 * sizeof(ep_to_stall); ++i)
    {
        if (ep_to_stall & BIT(i))
        {
            depctl_data_t doepctl;
            doepctl.d32 = USB->DOEP[i].DOEPCTL;
            doepctl.b.epdis = 0x1;
            doepctl.b.stall = 0x1;
            USB->DOEP[i].DOEPCTL = doepctl.d32;
        }
    }
    ep_to_stall = 0;
}

bool clear_global_out_nak(void)
{
    dctl_data_t dctl;
    dctl.d32 = USB->DCTL;
    dctl.b.cgoutnak = 0x1;
    dctl.b.sgoutnak = 0x0;
    USB->DCTL = dctl.d32;

    return true;
}

void stall_non_iso_in_ep(uint8_t epn)
{
    depctl_data_t diepctl;
    diepctl.d32 = USB->DIEP[epn].DIEPCTL;
    if (diepctl.b.epena)
    {
        diepctl.b.epdis = 0x1;
    }
    diepctl.b.stall = 0x1;
    USB->DIEP[epn].DIEPCTL = diepctl.d32;

    // TD: txfifo flushing, waiting for ep disable intr
}

void clear_stall_on_in_ep(uint8_t epn)
{
    if (epn == 0)
    {
        return;    // ep0's stall is cleared by hardward
    }

    depctl_data_t diepctl;
    diepctl.d32 = USB->DIEP[epn].DIEPCTL;
    diepctl.b.stall = 0x0;
    USB->DIEP[epn].DIEPCTL = diepctl.d32;
}

void clear_stall_on_out_ep(uint8_t epn)
{
    if (epn == 0)
    {
        return;    // ep0's stall is cleared by hardward
    }

    depctl_data_t doepctl;
    doepctl.d32 = USB->DOEP[epn].DOEPCTL;
    doepctl.b.stall = 0x0;
    USB->DOEP[epn].DOEPCTL = doepctl.d32;
}

void usb_watch_task(void *arg)
{
    T_USB_WATCH_MSG usb_watch_msg;

    for (;;)
    {
        if (os_msg_recv(usb_watch_queue_handle, &usb_watch_msg, 0xFFFFFFFF))
        {
#if USB_DMA_MODE == SLAVE_MODE
            slv_task_handle_msg(&usb_watch_msg);
#elif USB_DMA_MODE == BUFFER_DMA_MODE

#elif USB_DMA_MODE == SCATTER_GATHER_DMA_MODE
            sdma_task_handle_msg(&usb_watch_msg);
#endif
        }
    }
}






