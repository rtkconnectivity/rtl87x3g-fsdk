#include "usb_reg.h"

#if USB_DMA_MODE == SCATTER_GATHER_DMA_MODE
#include "os_queue.h"
#include "usb_ch9.h"
#include "usb_common.h"
#include "string.h"
#include "usb_sdma.h"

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

#define ASSERT(e) \
    do \
    { \
        if(!(e)) \
        { \
            DBG_DIRECT("(" #e ") assert failed! Func: %s. Line: %d.", __func__, __LINE__); \
            DBG_DIRECT("(" #e ") assert failed! Func: %s. Line: %d.", __func__, __LINE__); \
            for(;;); \
        } \
    } while(0)

static T_OS_QUEUE sdma_pkt_to_send_queue[USB_ACTIVE_EP_NUM];

static T_OS_QUEUE sdma_pkt_to_rcv_queue[USB_ACTIVE_EP_NUM];
static T_OS_QUEUE sdma_pkt_rcved_queue[USB_ACTIVE_EP_NUM];

static volatile uint8_t *ep0_tx_buf = NULL;   // malloc 64 bytes
static volatile uint8_t *ep0_rx_buf = NULL;   // used for both SETUP pkt and OUT pkt
static volatile uint8_t *ep1_cbw_buf = NULL;   // malloc 31 bytes
static volatile uint8_t *ep1_csw_buf = NULL;   // malloc 13 bytes
static volatile uint8_t *ep1_tx_buf = NULL;   // malloc 64 B, ep1 general tx buf
static volatile uint8_t *ep1_sd_buf = NULL;   // malloc 2 KB, used for sd read and write
static T_PKT_ELEM *rsved_pkt_mem[RSVED_PKT_NUM] = {0};

static T_SDMA_RX_PKT *gpzEpReceivingPacket[USB_ACTIVE_EP_NUM] = {0};

static T_MSC_STAGE transport_stage = MSC_COMMAND_STAGE;
static uint32_t residual_blk_num;
static uint32_t start_sector;
static uint32_t pending_dCBWTag;

static bool disk_ejected = false;
static bool usb_read_only = false;
static bool is_configuration_set = false;

int usb_if_start_read_write(void)
{
    usb_read_only = false;
    return usb_if_start();
}

int usb_if_start_read_only(void)
{
    usb_read_only = true;
    return usb_if_start();
}

void sdma_reset_get_configuration(void)
{
    is_configuration_set = false;
    extern uint8_t guTestModeSelector;
    guTestModeSelector = 0;
}

bool malloc_for_sdma(void)
{
    transport_stage = MSC_COMMAND_STAGE;
    disk_ejected = false;

    ep0_tx_buf = usb_pbuf_malloc(64);
    ep0_rx_buf = usb_pbuf_malloc(64);
    USB_PRINT_INFO2("ep0_tx_buf: %p, ep0_rx_buf: %p", ep0_tx_buf, ep0_rx_buf);

    ep1_cbw_buf = usb_pbuf_malloc(64);
    ep1_csw_buf =  usb_pbuf_malloc(64);
    ep1_tx_buf = usb_pbuf_malloc(64);
    ep1_sd_buf = usb_pbuf_malloc(512 * SD_BUF_SIZE);
    USB_PRINT_INFO4("ep1_cbw_buf: %p, ep1_csw_buf: %p, ep1_tx_buf: %p, ep1_sd_buf: %p",
                    ep1_cbw_buf, ep1_csw_buf, ep1_tx_buf, ep1_sd_buf);

    if (!(ep0_tx_buf && ep0_rx_buf && ep1_cbw_buf && ep1_csw_buf && ep1_tx_buf && ep1_sd_buf))
    {
        return false;
    }

    for (int i = 0; i < RSVED_PKT_NUM; ++i)
    {
        rsved_pkt_mem[i] = usb_pbuf_malloc(sizeof(T_PKT_ELEM));
        if (!rsved_pkt_mem[i])
        {
            return false;
        }
        rsved_pkt_mem[i]->mem_avail = true;
    }

    return true;
}

void free_for_sdma(void)
{
    os_mem_free((void *)ep0_tx_buf);
    ep0_tx_buf = NULL;
    os_mem_free((void *)ep0_rx_buf);
    ep0_rx_buf = NULL;
    os_mem_free((void *)ep1_cbw_buf);
    ep1_cbw_buf = NULL;
    os_mem_free((void *)ep1_csw_buf);
    ep1_csw_buf = NULL;
    os_mem_free((void *)ep1_tx_buf);
    ep1_tx_buf = NULL;
    os_mem_free((void *)ep1_sd_buf);
    ep1_sd_buf = NULL;

    for (int i = 0; i < RSVED_PKT_NUM; ++i)
    {
        os_mem_free(rsved_pkt_mem[i]);
        rsved_pkt_mem[i] = NULL;
    }
}

void *sdma_alloc_pkt_mem(void)
{
    for (int i = 0; i < RSVED_PKT_NUM; ++i)
    {
        if (rsved_pkt_mem[i]->mem_avail)
        {
            rsved_pkt_mem[i]->mem_avail = false;
            return &rsved_pkt_mem[i]->u;
        }
    }
    return NULL;
}

void sdma_free_pkt_mem(void *pkt_mem)
{
    if (pkt_mem == NULL)
    {
        return;
    }
    for (int i = 0; i < RSVED_PKT_NUM; ++i)
    {
        if (&rsved_pkt_mem[i]->u == pkt_mem)
        {
            rsved_pkt_mem[i]->mem_avail = true;
            break;
        }
    }
}

void sdma_queue_init(void)
{
    for (int i = 0; i < USB_ACTIVE_EP_NUM; ++i)
    {
        os_queue_init(&sdma_pkt_to_send_queue[i]);
        os_queue_init(&sdma_pkt_to_rcv_queue[i]);
        os_queue_init(&sdma_pkt_rcved_queue[i]);
    }
}

void sdma_queue_reset(void)
{
    for (int i = 0; i < USB_ACTIVE_EP_NUM; ++i)
    {
        while (sdma_pkt_to_send_queue[i].count)
        {
            T_SDMA_TX_PKT *tx_pkt = os_queue_out(&sdma_pkt_to_send_queue[i]);
            sdma_free_tx_pkt(tx_pkt);
        }
        while (sdma_pkt_to_rcv_queue[i].count)
        {
            T_SDMA_RX_PKT *rx_pkt = os_queue_out(&sdma_pkt_to_rcv_queue[i]);
            sdma_free_rx_pkt(rx_pkt);
        }
        while (sdma_pkt_rcved_queue[i].count)
        {
            T_SDMA_RX_PKT *rx_pkt = os_queue_out(&sdma_pkt_rcved_queue[i]);
            sdma_free_rx_pkt(rx_pkt);
        }
        if (gpzEpReceivingPacket[i] != NULL)
        {
            sdma_free_rx_pkt(gpzEpReceivingPacket[i]);
            gpzEpReceivingPacket[i] = NULL;
        }
    }
}

void sdma_reset_all(void)
{
    usb_core_soft_reset();
    usb_controller_init();
    usb_device_init();

    init_on_usb_reset();

    sdma_queue_reset();

    sdma_reset_get_configuration();

    sdma_ep0_sm(EP0_EVENT_RESET, NULL);
}

void sdma_free_rx_pkt(T_SDMA_RX_PKT *rx_pkt)
{
    if (rx_pkt->auto_malloc)
    {
        os_mem_free((void *)rx_pkt->out_decr.buf_addr);
    }
    sdma_free_pkt_mem(rx_pkt);
}

void sdma_free_tx_pkt(T_SDMA_TX_PKT *tx_pkt)
{
    if (tx_pkt->need_free)
    {
        os_mem_free((void *)tx_pkt->in_decr.buf_addr);
    }
    sdma_free_pkt_mem(tx_pkt);
}

void sdma_handle_oepint(void)
{
    uint32_t act_oepint;
    uint32_t act_daint = USB->DAINT & USB->DAINTMSK;
    uint32_t doepmsk = USB->DOEPMSK;
    USB_PRINT_INFO1("usb_handle_oepint, act_daint: 0x%x", act_daint);

    if (act_daint & USB_DAINT_OEP(0))
    {
        act_oepint = USB->DOEP[0].DOEPINT & doepmsk;
        USB_PRINT_INFO2("usb_handle_oepint, epn: %d, act_oepint: 0x%x", 0, act_oepint);
//        USB_PRINT_INFO2("raw oepint: 0x%x, doepmsk: 0x%x", USB->DOEP[0].DOEPINT, doepmsk);

        USB->DOEP[0].DOEPINT = act_oepint;

        if (act_oepint & USB_DOEPINT_XFERCOMPL)
        {
            USB_PRINT_INFO0("USB_DOEPINT_XFERCOMPL");
        }
        uint32_t act_case_int = act_oepint & USB_DOEPINT_SGDMA_COMB;
        if ((act_case_int & USB_DOEPINT_XFERCOMPL) && (act_case_int & USB_DOEPINT_SETUP))
        {
            sdma_ep0_sm(EP0_EVENT_OEPINT_XFERCMPL_AND_SETUPDONE, NULL);
        }
        else if (act_case_int & USB_DOEPINT_XFERCOMPL)
        {
            sdma_ep0_sm(EP0_EVENT_OEPINT_XFERCMPL, NULL);
        }
        else if (act_case_int & USB_DOEPINT_SETUP)
        {
            sdma_ep0_sm(EP0_EVENT_OEPINT_SETUPDONE, NULL);
        }

        // handle other intr
        if (act_oepint & USB_DOEPINT_AHBERR)
        {
            USB_PRINT_INFO0("USB_DOEPINT_AHBERR");
            sdma_reset_all();
        }
        if (act_oepint & USB_DOEPINT_BNAINTR)
        {
            USB_PRINT_INFO0("USB_DOEPINT_BNAINTR");
            sdma_reset_all();
        }
        if (act_oepint & USB_DOEPINT_STSPHSERCVD)
        {
            USB_PRINT_INFO0("USB_DOEPINT_STSPHSERCVD");
        }
    }

    if (act_daint & USB_DAINT_OEP(1))
    {
        act_oepint = USB->DOEP[1].DOEPINT & doepmsk;
        USB_PRINT_INFO2("usb_handle_oepint, epn: %d, act_oepint: 0x%x", 1, act_oepint);

        USB->DOEP[1].DOEPINT = act_oepint;

        if (act_oepint & USB_DOEPINT_XFERCOMPL)
        {
            USB_PRINT_INFO0("USB_DOEPINT_XFERCOMPL");
            sdma_handle_ep1_rx_pkt();
        }

        // handle other intr
        if (act_oepint & USB_DOEPINT_AHBERR)
        {
            USB_PRINT_INFO0("USB_DOEPINT_AHBERR");
            sdma_reset_all();
        }
        if (act_oepint & USB_DOEPINT_BNAINTR)
        {
            USB_PRINT_INFO0("USB_DOEPINT_BNAINTR");
            sdma_reset_all();
        }
    }

    gintmsk_data_t gintmsk;
    gintmsk.d32 = USB->GINTMSK;
    gintmsk.b.outepintr = 0x1;
    USB->GINTMSK = gintmsk.d32;
}

void sdma_handle_iepint(void)
{
    uint32_t act_iepint;
    uint32_t act_daint = USB->DAINT & USB->DAINTMSK;
    uint32_t diepmsk = USB->DIEPMSK;
//    USB_PRINT_INFO1("usb_handle_iepint, act_daint: 0x%x", act_daint);

    if (act_daint & USB_DAINT_IEP(0))
    {
        act_iepint = USB->DIEP[0].DIEPINT & diepmsk;
        USB_PRINT_INFO2("usb_handle_iepint, ep: %d, act_iepint: 0x%x", 0, act_iepint);
        USB->DIEP[0].DIEPINT = act_iepint;

        if (act_iepint & USB_DIEPINT_XFERCOMPL)
        {
            USB_PRINT_INFO0("USB_DIEPINT_XFERCOMPL");

            T_SDMA_TX_PKT *tx_pkt = os_queue_out(&sdma_pkt_to_send_queue[0]);
            sdma_free_tx_pkt(tx_pkt);

            sdma_ep0_sm(EP0_EVENT_IEPINT_XFERCMPL, NULL);

            sdma_now_send_pkt(0);
        }

    }
    if (act_daint & USB_DAINT_IEP(1))
    {
        act_iepint = USB->DIEP[1].DIEPINT & diepmsk;
        USB_PRINT_INFO2("usb_handle_iepint, ep: %d, act_iepint: 0x%x", 1, act_iepint);
        // write 1 to clear pending intr
        USB->DIEP[1].DIEPINT = act_iepint;

        if (act_iepint & USB_DIEPINT_XFERCOMPL)
        {
            USB_PRINT_INFO0("USB_DIEPINT_XFERCOMPL");

            T_SDMA_TX_PKT *tx_pkt = os_queue_out(&sdma_pkt_to_send_queue[1]);
//            USB_PRINT_INFO3("ep1 free_tx_pkt, tx_pkt: %p, sts_quad_d32: 0x%x, buf_addr: %p", tx_pkt, tx_pkt->in_decr.sts_quad_d32, tx_pkt->in_decr.buf_addr);
            sdma_free_tx_pkt(tx_pkt);

            sdma_now_send_pkt(1);

            if (transport_stage == MSC_DATA_STAGE_READ)
            {
                USB_PRINT_INFO2("ep1 read sd, start_sector: 0x%x, residual_blk_num: %d", start_sector,
                                residual_blk_num);

                if (residual_blk_num > SD_BUF_SIZE)
                {
                    msc_sd_cb.app_usb_read_sd(start_sector, (uint32_t)ep1_sd_buf, 512, SD_BUF_SIZE);
                    sdma_try_send_pkt(1, (uint8_t *)ep1_sd_buf, 512 * SD_BUF_SIZE, false);

                    residual_blk_num -= SD_BUF_SIZE;
                    start_sector += SD_BUF_SIZE;

//                    pending_dCBWTag = p_cbw->dCBWTag;

                    transport_stage = MSC_DATA_STAGE_READ;
                }
                else
                {
                    msc_sd_cb.app_usb_read_sd(start_sector, (uint32_t)ep1_sd_buf, 512, residual_blk_num);
                    sdma_try_send_pkt(1, (uint8_t *)ep1_sd_buf, 512 * residual_blk_num, false);

                    residual_blk_num = 0;
                    start_sector += residual_blk_num;

                    T_MSC_CSW *p_csw = (T_MSC_CSW *)ep1_csw_buf;
                    p_csw->dCSWSignature = CSW_SIGNATURE;
                    p_csw->dCSWTag = pending_dCBWTag;
                    p_csw->dCSWDataResidue = 0;
                    p_csw->bCSWStatus = 0;
                    sdma_try_send_pkt(1, (uint8_t *)ep1_csw_buf, sizeof(T_MSC_CSW), false);

                    transport_stage = MSC_COMMAND_STAGE;
                    sdma_try_rcv_pkt(1, (uint8_t *)ep1_cbw_buf, 31);
                }
            }
        }
        // TD: process other intr
    }

    gintmsk_data_t gintmsk;
    gintmsk.d32 = USB->GINTMSK;
    gintmsk.b.inepintr = 0x1;
//    gintmsk.b.outepintr = 0x1;
    USB->GINTMSK = gintmsk.d32;
}

// refer to programming guide p313
bool sdma_now_send_pkt(uint8_t epn)
{
    depctl_data_t diepctln = {.d32 = USB->DIEP[epn].DIEPCTL};

    if (sdma_pkt_to_send_queue[epn].count == 0 || diepctln.b.epena)
    {
        return false;
    }

    T_SDMA_TX_PKT *tx_pkt = os_queue_peek(&sdma_pkt_to_send_queue[epn], 0);
    if (tx_pkt->dma_done)
    {
        return false;
    }

    USB_PRINT_INFO3("now_send_pkt, tx_pkt: %p, sts_quad_d32: 0x%x. buf_addr: %p", tx_pkt,
                    tx_pkt->in_decr.sts_quad_d32, tx_pkt->in_decr.buf_addr);

    /** step 2 **/
//    grstctl_t grstctl;
//    grstctl.d32 = 0;
//    grstctl.b.txfnum = epn;
//    grstctl.b.txfflsh = 0x01;
//    USB->GRSTCTL = grstctl.d32;
//    do
//    {
//        grstctl.d32 = USB->GRSTCTL;
//    } while(grstctl.b.txfflsh);

    /** step 3 **/
    USB->DIEP[epn].DIEPDMA = (uint32_t) & (tx_pkt->in_decr);

    /** step 4 **/
    diepctln.b.epena = 0x1;
    diepctln.b.cnak = 0x1;
    diepctln.b.usbactep = 0x1;
    USB->DIEP[epn].DIEPCTL = diepctln.d32;
//    USB_PRINT_INFO1("after wr USB->DIEP[epn].DIEPCTL: 0x%x", USB->DIEP[epn].DIEPCTL);

    tx_pkt->dma_done = true;

//    USB_PRINT_INFO1("USB->GUSBCFG: 0x%x", USB->GUSBCFG);

    return true;
}

// pbuf should be allocated in DSPSHARE RAM
// refer to programming guide p313
void sdma_try_send_pkt(uint8_t epn, uint8_t *pbuf, uint16_t len, bool need_free)
{
    uint32_t mps = get_in_ep_mps(epn);

    /** step 1 **/
    T_SDMA_TX_PKT *tx_pkt = sdma_alloc_pkt_mem();
    // TD: NULL check

    tx_pkt->in_decr.sts_quad_d32 = 0;
    tx_pkt->in_decr.sts_quad.TxBytes = len;
    tx_pkt->in_decr.sts_quad.IOC = 0x1;
    if (len == 0 || len % mps > 0)
    {
        tx_pkt->in_decr.sts_quad.SP = 0x1;
    }
    else
    {
        tx_pkt->in_decr.sts_quad.SP = 0x0;
    }
    tx_pkt->in_decr.sts_quad.L = 0x1;
    tx_pkt->in_decr.sts_quad.BS = QUAD_BS_HOST_READY;
    tx_pkt->in_decr.buf_addr = pbuf;

    tx_pkt->need_free = need_free;
    tx_pkt->dma_done = false;

//    USB_PRINT_INFO3("try_send_pkt, tx_pkt: %p, sts_quad_d32: 0x%x. buf_addr: %p", tx_pkt, tx_pkt->in_decr.sts_quad_d32, tx_pkt->in_decr.buf_addr);
    os_queue_in(&sdma_pkt_to_send_queue[epn], tx_pkt);

    sdma_now_send_pkt(epn);
}

// len should be multiple of mps(epn)
// refer to programming guide p313
bool sdma_try_rcv_pkt(uint8_t epn, uint8_t *pbuf, uint16_t len)
{
    if (gpzEpReceivingPacket[epn] != NULL && epn != 0)
    {
        ASSERT(0);
    }
    depctl_data_t doepctln = {.d32 = USB->DOEP[epn].DOEPCTL};
    USB_PRINT_INFO3("original, DOEPCTL[%d]: 0x%x, DOEPDMA: 0x%x",
                    epn, doepctln.d32, USB->DOEP[epn].DOEPDMA);
    if (doepctln.b.epena  && epn != 0)
    {
        ASSERT(0);
    }

    if (gpzEpReceivingPacket[epn] == NULL)
    {
        gpzEpReceivingPacket[epn] = sdma_alloc_pkt_mem();
    }

    uint32_t mps = get_out_ep_mps(epn);
    gpzEpReceivingPacket[epn]->out_decr.sts_quad.RxBytes = (len + mps - 1) / mps * mps; // round up
    gpzEpReceivingPacket[epn]->out_decr.sts_quad.IOC = 0x1;
    gpzEpReceivingPacket[epn]->out_decr.sts_quad.MTRF = 0x0;
    gpzEpReceivingPacket[epn]->out_decr.sts_quad.L = 0x1;
    gpzEpReceivingPacket[epn]->out_decr.sts_quad.BS = QUAD_BS_HOST_READY;
    gpzEpReceivingPacket[epn]->out_decr.buf_addr = pbuf;

    gpzEpReceivingPacket[epn]->auto_malloc = false;
    gpzEpReceivingPacket[epn]->expected_bytes = len;
    gpzEpReceivingPacket[epn]->is_setup_pkt = (epn == 0 && len == 8);

    USB->DOEP[epn].DOEPDMA = (uint32_t) & (gpzEpReceivingPacket[epn]->out_decr);

    doepctln.b.epena = 1;
    if (!gpzEpReceivingPacket[epn]->is_setup_pkt)
    {
        doepctln.b.cnak = 0x1;
        doepctln.b.usbactep = 1;
    }
    USB_PRINT_INFO3("now rcv pkt. DOEPCTL[%d]: 0x%x, DOEPDMA: 0x%x",
                    epn, doepctln.d32, (uint32_t) & (gpzEpReceivingPacket[epn]->out_decr));
    USB->DOEP[epn].DOEPCTL = doepctln.d32;

    return true;
}

static EEp0State SmActionWhenInactive(EEp0Event eEvent, void *pvArg)
{
    EEp0State eNextState = EP0_STATE_INVALID;
    switch (eEvent)
    {
    case EP0_EVENT_RESET:
        eNextState = EP0_STATE_INACTIVE;
        break;
    case EP0_EVENT_ENUM_DONE:
        sdma_try_rcv_pkt(0, (uint8_t *)ep0_rx_buf, 8);
        eNextState = EP0_STATE_WAIT_SETUP_STAGE;
        break;
    default:
        ASSERT(0);
    }
    return eNextState;
}

static EEp0State SmActionWhenWaitSetup(EEp0Event eEvent, void *pvArg)
{
    EEp0State eNextState = EP0_STATE_INVALID;
    switch (eEvent)
    {
    case EP0_EVENT_RESET:
        {
            eNextState = EP0_STATE_INACTIVE;
            break;
        }
    case EP0_EVENT_OEPINT_XFERCMPL:
        {
            sdma_try_rcv_pkt(0, (uint8_t *)ep0_rx_buf, 8);
            eNextState = EP0_STATE_WAIT_SETUP_STAGE_DONE;
            break;
        }
    case EP0_EVENT_OEPINT_SETUPDONE:
    case EP0_EVENT_OEPINT_XFERCMPL_AND_SETUPDONE:
        {
            struct usb_ctrlrequest *setup_pkt = (struct usb_ctrlrequest *)ep0_rx_buf;
            eNextState = sdma_process_setup_pkt(setup_pkt);
            if (eNextState == EP0_STATE_WAIT_STATUS_IN_STAGE_DONE)
            {
                sdma_try_send_pkt(0, (uint8_t *)ep0_tx_buf, 0, false);
                sdma_try_rcv_pkt(0, (uint8_t *)ep0_rx_buf, 8);
            }
            break;
        }
    default:
        {
            ASSERT(0);
        }
    }
    return eNextState;
}

static EEp0State SmActionWhenWaitSetupDone(EEp0Event eEvent, void *pvArg)
{
    EEp0State eNextState = EP0_STATE_INVALID;
    switch (eEvent)
    {
    case EP0_EVENT_RESET:
        {
            eNextState = EP0_STATE_INACTIVE;
            break;
        }
    case EP0_EVENT_OEPINT_XFERCMPL:
        {
            sdma_try_rcv_pkt(0, (uint8_t *)ep0_rx_buf, 8);
            eNextState = EP0_STATE_WAIT_SETUP_STAGE_DONE;
            break;
        }
    case EP0_EVENT_OEPINT_SETUPDONE:
    case EP0_EVENT_OEPINT_XFERCMPL_AND_SETUPDONE:
        {
            struct usb_ctrlrequest *setup_pkt = (struct usb_ctrlrequest *)ep0_rx_buf;
            eNextState = sdma_process_setup_pkt(setup_pkt);
            if (eNextState == EP0_STATE_WAIT_STATUS_IN_STAGE_DONE)
            {
                sdma_try_send_pkt(0, (uint8_t *)ep0_tx_buf, 0, false);
                sdma_try_rcv_pkt(0, (uint8_t *)ep0_rx_buf, 8);
            }
            break;
        }
    default:
        {
            ASSERT(0);
        }
    }
    return eNextState;
}

static EEp0State SmActionWhenWaitDataInDone(EEp0Event eEvent, void *pvArg)
{
    EEp0State eNextState = EP0_STATE_INVALID;
    switch (eEvent)
    {
    case EP0_EVENT_RESET:
        {
            eNextState = EP0_STATE_INACTIVE;
            break;
        }

    case EP0_EVENT_IEPINT_XFERCMPL:
        {
            eNextState = EP0_STATE_WAIT_STATUS_OUT_STAGE_DONE;
            sdma_try_rcv_pkt(0, (uint8_t *)ep0_rx_buf, 0);
            break;
        }
    case EP0_EVENT_OEPINT_XFERCMPL:
        {
            sdma_try_rcv_pkt(0, (uint8_t *)ep0_rx_buf, 8);
            eNextState = EP0_STATE_WAIT_SETUP_STAGE_DONE;
            break;
        }
    case EP0_EVENT_OEPINT_SETUPDONE:
    case EP0_EVENT_OEPINT_XFERCMPL_AND_SETUPDONE:
        {
            struct usb_ctrlrequest *setup_pkt = (struct usb_ctrlrequest *)ep0_rx_buf;
            eNextState = sdma_process_setup_pkt(setup_pkt);
            if (eNextState == EP0_STATE_WAIT_STATUS_IN_STAGE_DONE)
            {
                sdma_try_send_pkt(0, (uint8_t *)ep0_tx_buf, 0, false);
                sdma_try_rcv_pkt(0, (uint8_t *)ep0_rx_buf, 8);
            }
            break;
        }
    default:
        {
            ASSERT(0);
        }
    }
    return eNextState;
}

static EEp0State SmActionWhenWaitSatusOutDone(EEp0Event eEvent, void *pvArg)
{
    EEp0State eNextState = EP0_STATE_INVALID;
    switch (eEvent)
    {
    case EP0_EVENT_RESET:
        {
            eNextState = EP0_STATE_INACTIVE;
            break;
        }
    case EP0_EVENT_OEPINT_XFERCMPL:
        {
            sdma_try_rcv_pkt(0, (uint8_t *)ep0_rx_buf, 8);
            eNextState = EP0_STATE_WAIT_SETUP_STAGE;
            break;
        }
    case EP0_EVENT_OEPINT_SETUPDONE:
    case EP0_EVENT_OEPINT_XFERCMPL_AND_SETUPDONE:
        {
            struct usb_ctrlrequest *setup_pkt = (struct usb_ctrlrequest *)ep0_rx_buf;
            eNextState = sdma_process_setup_pkt(setup_pkt);
            if (eNextState == EP0_STATE_WAIT_STATUS_IN_STAGE_DONE)
            {
                sdma_try_send_pkt(0, (uint8_t *)ep0_tx_buf, 0, false);
                sdma_try_rcv_pkt(0, (uint8_t *)ep0_rx_buf, 8);
            }
            break;
        }
    default:
        {
            ASSERT(0);
        }
    }
    return eNextState;
}

static EEp0State SmActionWhenWaitStatusInDone(EEp0Event eEvent, void *pvArg)
{
    EEp0State eNextState = EP0_STATE_INVALID;
    switch (eEvent)
    {
    case EP0_EVENT_RESET:
        {
            eNextState = EP0_STATE_INACTIVE;
            break;
        }
    case EP0_EVENT_IEPINT_XFERCMPL:
        {
            extern uint8_t guTestModeSelector;
            if (guTestModeSelector != 0)
            {
                NVIC_DisableIRQ(USB_IRQn);
                dctl_data_t dctl = {.d32 = USB->DCTL};
                dctl.b.tstctl = guTestModeSelector;
                USB->DCTL = dctl.d32;

                guTestModeSelector = 0;
            }
            sdma_try_rcv_pkt(0, (uint8_t *)ep0_rx_buf, 8);
            eNextState = EP0_STATE_WAIT_SETUP_STAGE;
            break;
        }
    case EP0_EVENT_OEPINT_XFERCMPL:
        {
            sdma_try_rcv_pkt(0, (uint8_t *)ep0_rx_buf, 8);
            eNextState = EP0_STATE_WAIT_SETUP_STAGE_DONE;
            break;
        }
    case EP0_EVENT_OEPINT_SETUPDONE:
    case EP0_EVENT_OEPINT_XFERCMPL_AND_SETUPDONE:
        {
            struct usb_ctrlrequest *setup_pkt = (struct usb_ctrlrequest *)ep0_rx_buf;
            eNextState = sdma_process_setup_pkt(setup_pkt);
            if (eNextState == EP0_STATE_WAIT_STATUS_IN_STAGE_DONE)
            {
                sdma_try_send_pkt(0, (uint8_t *)ep0_tx_buf, 0, false);
                sdma_try_rcv_pkt(0, (uint8_t *)ep0_rx_buf, 8);
            }
            break;
        }
    default:
        {
            ASSERT(0);
        }
    }
    return eNextState;
}

void sdma_ep0_sm(EEp0Event eEvent, void *pvArg)
{
    static EEp0State(*const apfnSmAction[EP0_STATE_COUNT])(EEp0Event eEvent, void *pvArg) =
    {
        [EP0_STATE_INACTIVE] = SmActionWhenInactive,
        [EP0_STATE_WAIT_SETUP_STAGE] = SmActionWhenWaitSetup,
        [EP0_STATE_WAIT_SETUP_STAGE_DONE] = SmActionWhenWaitSetupDone,
        [EP0_STATE_WAIT_DATA_IN_STAGE_DONE] = SmActionWhenWaitDataInDone,
        [EP0_STATE_WAIT_STATUS_OUT_STAGE_DONE] = SmActionWhenWaitSatusOutDone,
        [EP0_STATE_WAIT_STATUS_IN_STAGE_DONE] = SmActionWhenWaitStatusInDone,
        [EP0_STATE_WAIT_DATA_OUT_STAGE_DONE] = NULL,
    };
    static EEp0State jeEp0State = EP0_STATE_INACTIVE;
    USB_PRINT_INFO2("ep0 sm. state: %d, event: %d", jeEp0State, eEvent);
    jeEp0State = apfnSmAction[jeEp0State](eEvent, pvArg);
}


void sdma_task_handle_msg(const T_USB_WATCH_MSG *p_msg)
{
    switch (p_msg->type)
    {
    case USB_MSG_GINT:
        {
            uint32_t act_int = p_msg->msg;
            USB_PRINT_INFO1("usb_watch_task_handle_msg, act_int: 0x%x", act_int);
            if (act_int & USB_GINTSTS_IEPINT)
            {
                sdma_handle_iepint();
            }
            if (act_int & USB_GINTSTS_OEPINT)
            {
                sdma_handle_oepint();
            }
            if (act_int & USB_GINTSTS_USBRST)
            {
                sdma_reset_all();
            }
            if (act_int & USB_GINTSTS_ENUMDONE)
            {
                init_on_enum_cmpl();
            }
            if (act_int & USB_GINTSTS_GOUTNAKEFF)
            {
                stall_pending_out_ep();
                clear_global_out_nak();
            }
//        if(act_int & USB_GINTSTS_USBSUSP)
//        {
//        }
//        if(act_int & USB_GINTSTS_ERLYSUSP)
//        {
//        }
//        if(act_int & USB_GINTSTS_NPTXFEMP)
//        {
//        }
//        if(act_int & USB_GINTSTS_RXFLVL)
//        {
//        }
//        if(act_int & USB_GINTSTS_SOF)
//        {
//        }
            break;
        }

    default:
        break;
    }
}



void sdma_handle_ufi_inquiry(const T_MSC_CBW *p_cbw)
{
    memcpy((void *)ep1_tx_buf, standard_inquiry_data, sizeof(standard_inquiry_data));
    sdma_try_send_pkt(1, (uint8_t *)ep1_tx_buf, sizeof(standard_inquiry_data), false);

    T_MSC_CSW *p_csw = (T_MSC_CSW *)ep1_csw_buf;
    p_csw->dCSWSignature = CSW_SIGNATURE;
    p_csw->dCSWTag = p_cbw->dCBWTag;
    p_csw->dCSWDataResidue = 0;
    p_csw->bCSWStatus = 0;
    sdma_try_send_pkt(1, (uint8_t *)ep1_csw_buf, sizeof(T_MSC_CSW), false);

    transport_stage = MSC_COMMAND_STAGE;
    sdma_try_rcv_pkt(1, (uint8_t *)ep1_cbw_buf, 31);
}

void sdma_handle_read_format_capacities(const T_MSC_CBW *p_cbw)
{
    T_MSC_CAP_LIST *p_data = (T_MSC_CAP_LIST *)ep1_tx_buf;
    memset(p_data, 0, sizeof(T_MSC_CAP_LIST));
    p_data->CapacityListLength = 8;
    p_data->NumberOfBlocks[0] = 0x80;   // big endian 0x80000000
    p_data->NumberOfBlocks[1] = 0x00;
    p_data->NumberOfBlocks[2] = 0x00;
    p_data->NumberOfBlocks[3] = 0x00;
    p_data->DescriptorCode = 3;
    p_data->BlockLength[0] = 0x00;  // big endian 0x200
    p_data->BlockLength[1] = 0x02;
    p_data->BlockLength[2] = 0x00;
    sdma_try_send_pkt(1, (uint8_t *)ep1_tx_buf, sizeof(T_MSC_CAP_LIST), false);

    T_MSC_CSW *p_csw = (T_MSC_CSW *)ep1_csw_buf;
    p_csw->dCSWSignature = CSW_SIGNATURE;
    p_csw->dCSWTag = p_cbw->dCBWTag;
    p_csw->dCSWDataResidue = 0;
    p_csw->bCSWStatus = 0;
    sdma_try_send_pkt(1, (uint8_t *)ep1_csw_buf, sizeof(T_MSC_CSW), false);

    transport_stage = MSC_COMMAND_STAGE;
    sdma_try_rcv_pkt(1, (uint8_t *)ep1_cbw_buf, 31);
}

void sdma_handle_read_capacity(const T_MSC_CBW *p_cbw)
{
    T_MSC_READ_CAP_DATA *p_data = (T_MSC_READ_CAP_DATA *)ep1_tx_buf;

    uint32_t last_block_addr;
    if (msc_sd_cb.usb_get_sd_block_num)
    {
        last_block_addr = msc_sd_cb.usb_get_sd_block_num() - 1;
    }
    else
    {
        USB_PRINT_INFO0("USB exception! Not registed usb callback yet! ");
        last_block_addr = 512 - 1;
    }
    p_data->LastLogicalBlockAddress[0] = (last_block_addr >> 24) & 0xff;
    p_data->LastLogicalBlockAddress[1] = (last_block_addr >> 16) & 0xff;
    p_data->LastLogicalBlockAddress[2] = (last_block_addr >> 8) & 0xff;
    p_data->LastLogicalBlockAddress[3] = last_block_addr & 0xff;
    p_data->BlockLengthInBytes[0] = 0x00;  // big endian 0x200
    p_data->BlockLengthInBytes[1] = 0x00;
    p_data->BlockLengthInBytes[2] = 0x02;
    p_data->BlockLengthInBytes[3] = 0x00;
    sdma_try_send_pkt(1, (uint8_t *)ep1_tx_buf, sizeof(T_MSC_READ_CAP_DATA), false);

    T_MSC_CSW *p_csw = (T_MSC_CSW *)ep1_csw_buf;
    p_csw->dCSWSignature = CSW_SIGNATURE;
    p_csw->dCSWTag = p_cbw->dCBWTag;
    p_csw->dCSWDataResidue = 0;
    p_csw->bCSWStatus = 0;
    sdma_try_send_pkt(1, (uint8_t *)ep1_csw_buf, sizeof(T_MSC_CSW), false);

    transport_stage = MSC_COMMAND_STAGE;
    sdma_try_rcv_pkt(1, (uint8_t *)ep1_cbw_buf, 31);
}

void sdma_handle_request_sense(const T_MSC_CBW *p_cbw)
{
    if (!disk_ejected)
    {
        T_MSC_REQ_SENSE_DATA *p_data = (T_MSC_REQ_SENSE_DATA *)ep1_tx_buf;
        memset(p_data, 0, sizeof(T_MSC_REQ_SENSE_DATA));
        p_data->ErrorCode = 0x70;
        p_data->Valid = 0x1;
        p_data->SenseKey = 0x05;
        //    p_data->Information[?] = ?;
        p_data->AdditionalSenseLength = 10;
        p_data->AdditionalSenseCode = 0x20;
        p_data->AdditionalSenseCodeQualifier = 0x00;
    }
    else
    {
        memset((void *)ep1_tx_buf, 0, sizeof(T_MSC_REQ_SENSE_DATA));
        ep1_tx_buf[0] = 0x70;
        ep1_tx_buf[2] = 0x02;
        ep1_tx_buf[7] = 0x0a;
        ep1_tx_buf[12] = 0x3a;
    }
    sdma_try_send_pkt(1, (uint8_t *)ep1_tx_buf, sizeof(T_MSC_REQ_SENSE_DATA), false);

    T_MSC_CSW *p_csw = (T_MSC_CSW *)ep1_csw_buf;
    p_csw->dCSWSignature = CSW_SIGNATURE;
    p_csw->dCSWTag = p_cbw->dCBWTag;
    p_csw->dCSWDataResidue = 0;
    p_csw->bCSWStatus = 0;
    sdma_try_send_pkt(1, (uint8_t *)ep1_csw_buf, sizeof(T_MSC_CSW), false);

    transport_stage = MSC_COMMAND_STAGE;
    sdma_try_rcv_pkt(1, (uint8_t *)ep1_cbw_buf, 31);
}

void sdma_handle_test_unit_ready(const T_MSC_CBW *p_cbw)
{
    T_MSC_CSW *p_csw = (T_MSC_CSW *)ep1_csw_buf;
    p_csw->dCSWSignature = CSW_SIGNATURE;
    p_csw->dCSWTag = p_cbw->dCBWTag;
    p_csw->dCSWDataResidue = 0;
    p_csw->bCSWStatus = disk_ejected ? 1 : 0;

    sdma_try_send_pkt(1, (uint8_t *)ep1_csw_buf, sizeof(T_MSC_CSW), false);

    transport_stage = MSC_COMMAND_STAGE;
    sdma_try_rcv_pkt(1, (uint8_t *)ep1_cbw_buf, 31);
}

void sdma_handle_prevent_allow_medium_removal(const T_MSC_CBW *p_cbw)
{
    T_MSC_CSW *p_csw = (T_MSC_CSW *)ep1_csw_buf;
    p_csw->dCSWSignature = CSW_SIGNATURE;
    p_csw->dCSWTag = p_cbw->dCBWTag;
    p_csw->dCSWDataResidue = 0;
    p_csw->bCSWStatus = 0;
    sdma_try_send_pkt(1, (uint8_t *)ep1_csw_buf, sizeof(T_MSC_CSW), false);

    transport_stage = MSC_COMMAND_STAGE;
    sdma_try_rcv_pkt(1, (uint8_t *)ep1_cbw_buf, 31);
}

void sdma_handle_mode_sense6(const T_MSC_CBW *p_cbw)
{
    T_MSC_MODE_PARAM_HEADER *p_data = (T_MSC_MODE_PARAM_HEADER *)ep1_tx_buf;
    memset(p_data, 0, sizeof(T_MSC_MODE_PARAM_HEADER));
    p_data->ModeDataLength = 0x03;
    p_data->MdeiumType = 0x00;
    p_data->DeviceSpecificParameter = usb_read_only ? 0x80 : 0x00;
    p_data->BlockDescriptorLength = 0x00;
    sdma_try_send_pkt(1, (uint8_t *)ep1_tx_buf, sizeof(T_MSC_MODE_PARAM_HEADER), false);

    T_MSC_CSW *p_csw = (T_MSC_CSW *)ep1_csw_buf;
    p_csw->dCSWSignature = CSW_SIGNATURE;
    p_csw->dCSWTag = p_cbw->dCBWTag;
    p_csw->dCSWDataResidue = 0;
    p_csw->bCSWStatus = 0;
    sdma_try_send_pkt(1, (uint8_t *)ep1_csw_buf, sizeof(T_MSC_CSW), false);

    transport_stage = MSC_COMMAND_STAGE;
    sdma_try_rcv_pkt(1, (uint8_t *)ep1_cbw_buf, 31);
}

void sdma_handle_start_stop_unit(const T_MSC_CBW *p_cbw)
{
    if (p_cbw->CBWCB[4] & BIT1)
    {
        disk_ejected = true;
    }
    else
    {
        disk_ejected = false;
    }

    T_MSC_CSW *p_csw = (T_MSC_CSW *)ep1_csw_buf;
    p_csw->dCSWSignature = CSW_SIGNATURE;
    p_csw->dCSWTag = p_cbw->dCBWTag;
    p_csw->dCSWDataResidue = 0;
    p_csw->bCSWStatus = 0;
    sdma_try_send_pkt(1, (uint8_t *)ep1_csw_buf, sizeof(T_MSC_CSW), false);

    transport_stage = MSC_COMMAND_STAGE;
    sdma_try_rcv_pkt(1, (uint8_t *)ep1_cbw_buf, 31);
}

void sdma_handle_undefined_ufi_cmd(const T_MSC_CBW *p_cbw)
{
    // TD: it is better to use STALL handshake instead
    if (p_cbw->bmCBWFlags & 0x80)   // IN
    {
        sdma_try_send_pkt(1, (uint8_t *)ep1_tx_buf, 4, false);

        T_MSC_CSW *p_csw = (T_MSC_CSW *)ep1_csw_buf;
        p_csw->dCSWSignature = CSW_SIGNATURE;
        p_csw->dCSWTag = p_cbw->dCBWTag;
        p_csw->dCSWDataResidue = p_cbw->dCBWDataTransferLength;
        p_csw->bCSWStatus = 0x01;   // failed
        sdma_try_send_pkt(1, (uint8_t *)ep1_csw_buf, sizeof(T_MSC_CSW), false);

        transport_stage = MSC_COMMAND_STAGE;
        sdma_try_rcv_pkt(1, (uint8_t *)ep1_cbw_buf, 31);
    }
    else    // OUT
    {
        USB_PRINT_INFO0("USB exception! Undefined UFI OUT command!");
        try_stall_out_ep(1);
    }
}

void sdma_handle_read10_read12(const T_MSC_CBW *p_cbw)
{
    if (p_cbw->CBWCB[0] == UFI_OP_READ10)
    {
        residual_blk_num = (p_cbw->CBWCB[7] << 8) + p_cbw->CBWCB[8];
    }
    else
    {
        residual_blk_num = (p_cbw->CBWCB[6] << 24) + (p_cbw->CBWCB[7] << 16)
                           + (p_cbw->CBWCB[9] << 8) + p_cbw->CBWCB[9];
    }
    start_sector = (p_cbw->CBWCB[2] << 24) + (p_cbw->CBWCB[3] << 16)
                   + (p_cbw->CBWCB[4] << 8) + p_cbw->CBWCB[5];

    USB_PRINT_INFO2("read10, start_sector: 0x%x, residual_blk_num: %d", start_sector, residual_blk_num);

    if (residual_blk_num > SD_BUF_SIZE)
    {
        msc_sd_cb.app_usb_read_sd(start_sector, (uint32_t)ep1_sd_buf, 512, SD_BUF_SIZE);
        sdma_try_send_pkt(1, (uint8_t *)ep1_sd_buf, 512 * SD_BUF_SIZE, false);

        residual_blk_num -= SD_BUF_SIZE;
        start_sector += SD_BUF_SIZE;

        pending_dCBWTag = p_cbw->dCBWTag;

        transport_stage = MSC_DATA_STAGE_READ;
    }
    else
    {
        msc_sd_cb.app_usb_read_sd(start_sector, (uint32_t)ep1_sd_buf, 512, residual_blk_num);
        sdma_try_send_pkt(1, (uint8_t *)ep1_sd_buf, 512 * residual_blk_num, false);

        residual_blk_num = 0;
        start_sector += residual_blk_num;

        T_MSC_CSW *p_csw = (T_MSC_CSW *)ep1_csw_buf;
        p_csw->dCSWSignature = CSW_SIGNATURE;
        p_csw->dCSWTag = p_cbw->dCBWTag;
        p_csw->dCSWDataResidue = 0;
        p_csw->bCSWStatus = 0;
        sdma_try_send_pkt(1, (uint8_t *)p_csw, sizeof(T_MSC_CSW), false);

        transport_stage = MSC_COMMAND_STAGE;
        sdma_try_rcv_pkt(1, (uint8_t *)ep1_cbw_buf, 31);
    }
}

void sdma_handle_write10_write12(const T_MSC_CBW *p_cbw)
{
    if (p_cbw->CBWCB[0] == UFI_OP_WRITE10)
    {
        residual_blk_num = (p_cbw->CBWCB[7] << 8) + p_cbw->CBWCB[8];
    }
    else
    {
        residual_blk_num = (p_cbw->CBWCB[6] << 24) + (p_cbw->CBWCB[7] << 16)
                           + (p_cbw->CBWCB[8] << 8) + p_cbw->CBWCB[9];
    }
    start_sector = (p_cbw->CBWCB[2] << 24) + (p_cbw->CBWCB[3] << 16)
                   + (p_cbw->CBWCB[4] << 8) + p_cbw->CBWCB[5];

    USB_PRINT_INFO2("write10, start_sector: 0x%x, residual_blk_num: %d", start_sector,
                    residual_blk_num);

    if (residual_blk_num > SD_BUF_SIZE)
    {
        sdma_try_rcv_pkt(1, (uint8_t *)ep1_sd_buf, 512 * SD_BUF_SIZE);
        residual_blk_num -= SD_BUF_SIZE;
    }
    else
    {
        sdma_try_rcv_pkt(1, (uint8_t *)ep1_sd_buf, 512 * residual_blk_num);
        residual_blk_num = 0;
    }

    pending_dCBWTag = p_cbw->dCBWTag;
    transport_stage = MSC_DATA_STAGE_WRITE;
}


void sdma_handle_cbw(const T_MSC_CBW *p_cbw)
{
    switch (p_cbw->CBWCB[0])
    {
    case UFI_OP_INQUIRY:
        sdma_handle_ufi_inquiry(p_cbw);
        break;

    case UFI_OP_READ_FORMAT_CAPACITIES:
        sdma_handle_read_format_capacities(p_cbw);
        break;

    case UFI_OP_READ_CAPACITIY:
        sdma_handle_read_capacity(p_cbw);
        break;

    case UFI_OP_READ10:
    case UFI_OP_READ12:
        sdma_handle_read10_read12(p_cbw);
        break;

    case UFI_OP_WRITE10:
    case UFI_OP_WRITE12:
        sdma_handle_write10_write12(p_cbw);
        break;

    case UFI_OP_REQUEST_SENSE:
        sdma_handle_request_sense(p_cbw);
        break;

    case UFI_OP_TEST_UNIT_READY:
        sdma_handle_test_unit_ready(p_cbw);
        break;

    case UFI_OP_PREVENT_ALLOW_MEDIUM_REMOVAL:
        sdma_handle_prevent_allow_medium_removal(p_cbw);
        break;

    case UFI_OP_MODE_SENSE6:
        sdma_handle_mode_sense6(p_cbw);
        break;

    case UFI_OP_START_STOP_UNIT:
        sdma_handle_start_stop_unit(p_cbw);
        break;

    default:
        USB_PRINT_INFO0("USB exception! Undefined UFI command!");
        sdma_handle_undefined_ufi_cmd(p_cbw);
        break;
    }
}

void sdma_handle_ep1_rx_pkt(void)
{
    T_SDMA_RX_PKT *rx_pkt = gpzEpReceivingPacket[1];
    ASSERT(rx_pkt != NULL);
    gpzEpReceivingPacket[1] = NULL;

    switch (transport_stage)
    {
    case MSC_COMMAND_STAGE:
        {
            USB_PRINT_INFO2("handle_ep1_rx_pkt: %s, len: %d",
                            TRACE_BINARY(31, rx_pkt->out_decr.buf_addr), 0xffff);

            sdma_handle_cbw((T_MSC_CBW *)rx_pkt->out_decr.buf_addr);
            break;
        }

    case MSC_DATA_STAGE_READ:
        {
            break;
        }

    case MSC_DATA_STAGE_WRITE:
        {
            USB_PRINT_INFO2("ep1 write sd, start_sector: 0x%x, residual_blk_num: %d", start_sector,
                            residual_blk_num);
            uint32_t blk_num = rx_pkt->expected_bytes / 512;  // expected =?= received
            if (!usb_read_only)
            {
                msc_sd_cb.app_usb_write_sd(start_sector, (uint32_t)rx_pkt->out_decr.buf_addr, 512, blk_num);
            }

            start_sector += blk_num;

            if (residual_blk_num > SD_BUF_SIZE)
            {
                sdma_try_rcv_pkt(1, (uint8_t *)ep1_sd_buf, 512 * SD_BUF_SIZE);
                residual_blk_num -= SD_BUF_SIZE;

                transport_stage = MSC_DATA_STAGE_WRITE;
            }
            else if (residual_blk_num > 0)
            {
                sdma_try_rcv_pkt(1, (uint8_t *)ep1_sd_buf, 512 * residual_blk_num);
                residual_blk_num = 0;

                transport_stage = MSC_DATA_STAGE_WRITE;
            }
            else
            {
                T_MSC_CSW *p_csw = (T_MSC_CSW *)ep1_csw_buf;
                p_csw->dCSWSignature = CSW_SIGNATURE;
                p_csw->dCSWTag = pending_dCBWTag;
                p_csw->dCSWDataResidue = 0;
                p_csw->bCSWStatus = 0;
                sdma_try_send_pkt(1, (uint8_t *)ep1_csw_buf, sizeof(T_MSC_CSW), false);

                transport_stage = MSC_COMMAND_STAGE;
                sdma_try_rcv_pkt(1, (uint8_t *)ep1_cbw_buf, 31);
            }
            break;
        }

    case MSC_STATUS_STAGE:
        {
            break;
        }

    default:
        {
            break;
        }

    }

    sdma_free_rx_pkt(rx_pkt);
}



void sdma_handle_get_descriptor(const struct usb_ctrlrequest *p_setup_pkt)
{
    // Descriptor type
    switch ((p_setup_pkt->wValue >> 8) & 0xff)
    {
    case USB_DT_DEVICE:
        {
            uint16_t len = MIN2(p_setup_pkt->wLength, sizeof(device_descriptor));
            memcpy((void *)ep0_tx_buf, &device_descriptor, len);
            sdma_try_send_pkt(0, (uint8_t *)ep0_tx_buf, len, false);
            break;
        }

    case USB_DT_CONFIG:
        {
            uint16_t len = MIN2(p_setup_pkt->wLength, sizeof(descriptor_set));
            memcpy((void *)ep0_tx_buf, &descriptor_set, len);
            sdma_try_send_pkt(0, (uint8_t *)ep0_tx_buf, len, false);
            break;
        }

    case USB_DT_STRING:
        {
            uint16_t len;
            uint16_t string_idx = p_setup_pkt->wValue & 0xff;
            switch (string_idx)
            {
            case 0: // language id descriptor
            case USB_MANUFACTURE_STRING:
            case USB_PRODUCT_STRING:
            case USB_SERIAL_NUMBER:
                len = MIN2(p_setup_pkt->wLength, string_descriptor[string_idx].bLength);
                memcpy((void *)ep0_tx_buf, &string_descriptor[string_idx], len);
                break;

            default:
                len = 0;
                memset((uint8_t *)ep0_tx_buf, 0, 2);
                break;
            }

            sdma_try_send_pkt(0, (uint8_t *)ep0_tx_buf, len, false);
            break;
        }

    case USB_DT_DEVICE_QUALIFIER:
        {
            uint16_t len = MIN2(p_setup_pkt->wLength, sizeof(qualifier_descriptor));
            memcpy((void *)ep0_tx_buf, &qualifier_descriptor, len);
            sdma_try_send_pkt(0, (uint8_t *)ep0_tx_buf, len, false);
            break;
        }

    case USB_DT_OTHER_SPEED_CONFIG:
        {
            // use the same configuration in other speed
            uint16_t len = MIN2(p_setup_pkt->wLength, sizeof(descriptor_set));
            memcpy((void *)ep0_tx_buf, &descriptor_set, len);
            ep0_tx_buf[1] = USB_DT_OTHER_SPEED_CONFIG;
            sdma_try_send_pkt(0, (uint8_t *)ep0_tx_buf, len, false);
            break;
        }

    default:
        break;
    }
}

void sdma_handle_get_status_device(const struct usb_ctrlrequest *p_setup_pkt)
{
    ep0_tx_buf[0] = 0x00; // Not self powered and not support remote wakeup.
    ep0_tx_buf[1] = 0x00; // Reserved.
    sdma_try_send_pkt(0, (uint8_t *)ep0_tx_buf, 2, false);
}

void sdma_handle_get_status_interface(const struct usb_ctrlrequest *p_setup_pkt)
{
    ep0_tx_buf[0] = 0x00; // Reserved.
    ep0_tx_buf[1] = 0x00; // Reserved.
    sdma_try_send_pkt(0, (uint8_t *)ep0_tx_buf, 2, false);
}

void sdma_handle_get_configuration(const struct usb_ctrlrequest *p_setup_pkt)
{
    ep0_tx_buf[0] = is_configuration_set ? 1 : 0;
    sdma_try_send_pkt(0, (uint8_t *)ep0_tx_buf, 1, false);
}

// refer to programming guide p173
void sdma_handle_set_address(const struct usb_ctrlrequest *p_setup_pkt)
{
    // for this IP, addr can be set before status stage finish

    /** step 1 **/
    dcfg_data_t dcfg;
    dcfg.d32 = USB->DCFG;
    dcfg.b.devaddr = p_setup_pkt->wValue & 0x7f;
    USB->DCFG = dcfg.d32;
}

uint8_t guTestModeSelector = 0;
void sdma_handle_set_featrue_device(const struct usb_ctrlrequest *p_setup_pkt)
{
    guTestModeSelector = p_setup_pkt->wIndex >> 8;
}

void sdma_handle_set_featrue_interface(const struct usb_ctrlrequest *p_setup_pkt)
{
}

void sdma_handle_clear_featrue_device(const struct usb_ctrlrequest *p_setup_pkt)
{
}

void sdma_handle_clear_featrue_interface(const struct usb_ctrlrequest *p_setup_pkt)
{
}

void sdma_handle_get_interface(const struct usb_ctrlrequest *p_setup_pkt)
{
    ep0_tx_buf[0] = 0x00; // Only 1 interface is available.
    sdma_try_send_pkt(0, (uint8_t *)ep0_tx_buf, 1, false);
}

void sdma_handle_set_interface(const struct usb_ctrlrequest *p_setup_pkt)
{
}

void sdma_handle_synch_frame(const struct usb_ctrlrequest *p_setup_pkt)
{
    ep0_tx_buf[0] = 0x00;
    ep0_tx_buf[1] = 0x00;
    sdma_try_send_pkt(0, (uint8_t *)ep0_tx_buf, 2, false);
}

// refer to programming guide p174
void sdma_handle_set_configuration(const struct usb_ctrlrequest *p_setup_pkt)
{
    /** step 1 ~ 4 **/
    depctl_data_t diepctl1, doepctl1;
    diepctl1.d32 = USB->DIEP[1].DIEPCTL;
    doepctl1.d32 = USB->DOEP[1].DOEPCTL;

    dsts_data_t dsts;
    dsts.d32 = USB->DSTS;
    switch (dsts.b.enumspd)
    {
    case DWC_DSTS_ENUMSPD_HS_PHY_30MHZ_OR_60MHZ:
#if !USE_MPS64_IN_HS
        diepctl1.b.mps = 512;
        doepctl1.b.mps = 512;
        break;
#endif

    case DWC_DSTS_ENUMSPD_FS_PHY_30MHZ_OR_60MHZ:
    case DWC_DSTS_ENUMSPD_FS_PHY_48MHZ:
    case DWC_DSTS_ENUMSPD_LS_PHY_6MHZ:  // not support bulk ep
    default:
        diepctl1.b.mps = 64;
        doepctl1.b.mps = 64;
        break;
    }

    diepctl1.b.eptype = 0x2;    // bulk
    doepctl1.b.eptype = 0x2;

    diepctl1.b.usbactep = 0x1;
    doepctl1.b.usbactep = 0x1;


    USB->DIEP[1].DIEPCTL = diepctl1.d32;
    USB->DOEP[1].DOEPCTL = doepctl1.d32;

    /** step 5 **/
    daint_data_t daintmsk;
    daintmsk.d32 = USB->DAINTMSK;
    daintmsk.b.inep1 = 0x1;
    daintmsk.b.outep1 = 0x1;
    USB->DAINTMSK = daintmsk.d32;

    /** try to receive 31 bytes UFI/SCSI command **/
    sdma_try_rcv_pkt(1, (uint8_t *)ep1_cbw_buf, 31);

    transport_stage = MSC_COMMAND_STAGE;

    /** step 7 **/

    is_configuration_set = true;

    USB_PRINT_INFO0("SET_CONFIGRATION DONE!");
}

void sdma_handle_get_max_lun(const struct usb_ctrlrequest *p_setup_pkt)
{
    uint8_t max_lun[1] = {0};

    uint16_t len = MIN2(p_setup_pkt->wLength, sizeof(max_lun));
    memcpy((void *)ep0_tx_buf, max_lun, len);

    sdma_try_send_pkt(0, (uint8_t *)ep0_tx_buf, len, false);
}

void sdma_handle_mass_storage_reset(const struct usb_ctrlrequest *p_setup_pkt)
{
    transport_stage = MSC_COMMAND_STAGE;
}

void sdma_handle_get_status_ep(const struct usb_ctrlrequest *p_setup_pkt)
{
    uint8_t epn = p_setup_pkt->wIndex & 0xf;

    if (p_setup_pkt->wIndex & BIT7) // in ep
    {
        depctl_data_t diepctl;
        diepctl.d32 = USB->DIEP[epn].DIEPCTL;
        ep0_tx_buf[0] = diepctl.b.stall ? 1 : 0;
    }
    else
    {
        depctl_data_t doepctl;
        doepctl.d32 = USB->DOEP[epn].DOEPCTL;
        ep0_tx_buf[0] = doepctl.b.stall ? 1 : 0;
    }
    ep0_tx_buf[1] = 0x0;

    sdma_try_send_pkt(0, (uint8_t *)ep0_tx_buf, 2, false);
}

void sdma_handle_set_featrue_ep(const struct usb_ctrlrequest *p_setup_pkt)
{
    // to be done
}

void sdma_handle_clear_featrue_ep(const struct usb_ctrlrequest *p_setup_pkt)
{
    uint8_t epn = p_setup_pkt->wIndex & 0xf;

    if (p_setup_pkt->wIndex & BIT7) // in ep
    {
        clear_stall_on_in_ep(epn);
    }
    else
    {
        clear_stall_on_out_ep(epn);
    }
}

EEp0State sdma_process_setup_pkt(const struct usb_ctrlrequest *p_setup_pkt)
{
    EEp0State new_state = EP0_STATE_INVALID;

    USB_PRINT_INFO1("sdma_process_setup_pkt: %s",
                    TRACE_BINARY(sizeof(struct usb_ctrlrequest), p_setup_pkt));

    bool pkt_has_processed = true;

    // Type
    switch (p_setup_pkt->bRequestType & USB_TYPE_MASK)
    {
    case USB_TYPE_STANDARD:
        // Recipient
        switch (p_setup_pkt->bRequestType & USB_RECIP_MASK)
        {
        case USB_RECIP_DEVICE:
            // bRequest
            switch (p_setup_pkt->bRequest)
            {
            case USB_REQ_GET_STATUS:
                sdma_handle_get_status_device(p_setup_pkt);
                new_state = EP0_STATE_WAIT_DATA_IN_STAGE_DONE;
                break;

            case USB_REQ_CLEAR_FEATURE:
                sdma_handle_clear_featrue_device(p_setup_pkt);
                new_state = EP0_STATE_WAIT_STATUS_IN_STAGE_DONE;
                break;

            case USB_REQ_SET_FEATURE:
                sdma_handle_set_featrue_device(p_setup_pkt);
                new_state = EP0_STATE_WAIT_STATUS_IN_STAGE_DONE;
                break;

            case USB_REQ_SET_ADDRESS:
                sdma_handle_set_address(p_setup_pkt);
                new_state = EP0_STATE_WAIT_STATUS_IN_STAGE_DONE;
                break;

            case USB_REQ_GET_DESCRIPTOR:
                sdma_handle_get_descriptor(p_setup_pkt);
                new_state = EP0_STATE_WAIT_DATA_IN_STAGE_DONE;
                break;

//            case USB_REQ_SET_DESCRIPTOR:
//                break;

            case USB_REQ_GET_CONFIGURATION:
                sdma_handle_get_configuration(p_setup_pkt);
                new_state = EP0_STATE_WAIT_DATA_IN_STAGE_DONE;
                break;

            case USB_REQ_SET_CONFIGURATION:
                sdma_handle_set_configuration(p_setup_pkt);
                new_state = EP0_STATE_WAIT_STATUS_IN_STAGE_DONE;
                break;

            default:
                pkt_has_processed = false;
                break;
            }
            break;

        case USB_RECIP_INTERFACE:
            switch (p_setup_pkt->bRequest)
            {
            case USB_REQ_GET_STATUS:
                sdma_handle_get_status_interface(p_setup_pkt);
                new_state = EP0_STATE_WAIT_DATA_IN_STAGE_DONE;
                break;

            case USB_REQ_CLEAR_FEATURE:
                sdma_handle_clear_featrue_interface(p_setup_pkt);
                new_state = EP0_STATE_WAIT_STATUS_IN_STAGE_DONE;
                break;

            case USB_REQ_SET_FEATURE:
                sdma_handle_set_featrue_interface(p_setup_pkt);
                new_state = EP0_STATE_WAIT_STATUS_IN_STAGE_DONE;
                break;

            case USB_REQ_GET_INTERFACE:
                sdma_handle_get_interface(p_setup_pkt);
                new_state = EP0_STATE_WAIT_DATA_IN_STAGE_DONE;
                break;

            case USB_REQ_SET_INTERFACE:
                sdma_handle_set_interface(p_setup_pkt);
                new_state = EP0_STATE_WAIT_STATUS_IN_STAGE_DONE;
                break;

            default:
                pkt_has_processed = false;
                break;
            }
            break;

        case USB_RECIP_ENDPOINT:
            switch (p_setup_pkt->bRequest)
            {
            case USB_REQ_GET_STATUS:
                sdma_handle_get_status_ep(p_setup_pkt);
                new_state = EP0_STATE_WAIT_DATA_IN_STAGE_DONE;
                break;
            case USB_REQ_CLEAR_FEATURE:
                sdma_handle_clear_featrue_ep(p_setup_pkt);
                new_state = EP0_STATE_WAIT_STATUS_IN_STAGE_DONE;
                break;
//            case USB_REQ_SET_FEATURE:
//                break;
            case USB_REQ_SYNCH_FRAME:
                sdma_handle_synch_frame(p_setup_pkt);
                new_state = EP0_STATE_WAIT_DATA_IN_STAGE_DONE;
                break;
            default:
                pkt_has_processed = false;
                break;
            }
            break;

//        case USB_RECIP_OTHER:
//            break;
        default:
            pkt_has_processed = false;
            break;
        }
        break;

    case USB_TYPE_CLASS:
        // Recipient
        switch (p_setup_pkt->bRequestType & USB_RECIP_MASK)
        {
        case USB_RECIP_DEVICE:
            break;

        case USB_RECIP_INTERFACE:
            // bRequest
            switch (p_setup_pkt->bRequest)
            {
            case USB_REQ_GET_MAX_LUN:
                sdma_handle_get_max_lun(p_setup_pkt);
                new_state = EP0_STATE_WAIT_DATA_IN_STAGE_DONE;
                break;

            case USB_REQ_BULK_ONLY_MASS_STORAGE_RESET:
                sdma_handle_mass_storage_reset(p_setup_pkt);
                new_state = EP0_STATE_WAIT_STATUS_IN_STAGE_DONE;
                break;

            default:
                break;
            }
            break;

//        case USB_RECIP_ENDPOINT:
//            break;

//        case USB_RECIP_OTHER:
//            break;
        default:
            pkt_has_processed = false;
            break;
        }
        break;

//    case USB_TYPE_VENDOR:
//        break;

//    case USB_TYPE_RESERVED:
//        break;

    default:
        pkt_has_processed = false;
        break;
    }

    if (!pkt_has_processed)
    {
        if (p_setup_pkt->bRequestType & BIT7) // data phase is in
        {
            stall_non_iso_in_ep(0);
        }
        else
        {
            try_stall_out_ep(0);
        }
        new_state = EP0_STATE_WAIT_SETUP_STAGE;
    }

    return new_state;
}

#endif  // USB_DMA_MODE == SCATTER_GATHER_DMA_MODE
