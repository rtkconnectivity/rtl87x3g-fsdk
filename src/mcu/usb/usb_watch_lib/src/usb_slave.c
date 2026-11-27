#include "usb_reg.h"

#if USB_DMA_MODE == SLAVE_MODE
#include "os_queue.h"
#include "usb_ch9.h"
#include "usb_common.h"
#include "string.h"
#include "usb_slave.h"


static T_OS_QUEUE pkt_to_send_queue[USB_ACTIVE_EP_NUM];

static T_OS_QUEUE pkt_to_rcv_queue[USB_ACTIVE_EP_NUM];
static T_OS_QUEUE pkt_rcved_queue[USB_ACTIVE_EP_NUM];

__align(4) static struct usb_ctrlrequest rx_setup_pkt = {0};
uint8_t *usb_2k_sd_buf = NULL;

static T_MSC_STAGE transport_stage = MSC_COMMAND_STAGE;
static uint32_t residual_blk_num;
static uint32_t start_sector;
static uint32_t pending_dCBWTag;



void malloc_for_slv(void)
{
    if (!usb_2k_sd_buf)
    {
        usb_2k_sd_buf = os_mem_alloc(OS_MEM_TYPE_SHARING, 512 * 4);
    }
    USB_PRINT_INFO1("usb_2k_sd_buf: %p", usb_2k_sd_buf);
}

void slv_queue_init(void)
{
    for (int i = 0; i < USB_ACTIVE_EP_NUM; ++i)
    {
        os_queue_init(&pkt_to_send_queue[i]);
        os_queue_init(&pkt_to_rcv_queue[i]);
        os_queue_init(&pkt_rcved_queue[i]);
    }
}

void slv_queue_reset(void)
{
    for (int i = 0; i < USB_ACTIVE_EP_NUM; ++i)
    {
        while (pkt_to_send_queue[i].count)
        {
            T_SLV_TX_PKT *tx_pkt = os_queue_out(&pkt_to_send_queue[i]);
            if (tx_pkt->need_free)
            {
                os_mem_free(tx_pkt->pbuf);
            }
            os_mem_free(tx_pkt);
        }
        while (pkt_to_rcv_queue[i].count)
        {
            T_SLV_RX_PKT *rx_pkt = os_queue_out(&pkt_to_rcv_queue[i]);
            if (rx_pkt->auto_malloc)
            {
                os_mem_free(rx_pkt->pbuf);
            }
            os_mem_free(rx_pkt);
        }
        while (pkt_rcved_queue[i].count)
        {
            T_SLV_RX_PKT *rx_pkt = os_queue_out(&pkt_rcved_queue[i]);
            if (rx_pkt->auto_malloc)
            {
                os_mem_free(rx_pkt->pbuf);
            }
            os_mem_free(rx_pkt);
        }
    }
}

void slv_reset_all(void)
{
//    usb_core_soft_reset();
//    usb_controller_init();
//    usb_device_init();

    init_on_usb_reset();

    // clear pkt queue
    slv_queue_reset();

    memset(&rx_setup_pkt, 0, sizeof(rx_setup_pkt));
}


// refer to programming guide p224
void slv_packet_read_from_fifo(void)
{
    /** step 1 **/
    device_grxsts_data_t grxstsp;
    grxstsp.d32 = USB->GRXSTSP;

    /** step 2 **/
    // mask USB_GINTSTS_RXFLVL. this is done in USB_Handler()

    /** step 3 **/
    uint32_t *buf;
    switch (grxstsp.b.pktsts)
    {
    case DWC_DSTS_SETUP_UPDT:
        {
            buf = (uint32_t *)&rx_setup_pkt;
            if (grxstsp.b.bcnt != 8)
            {
                USB_PRINT_ERROR0("USB exception! Incorrect setup packet length!");
                break;
            }
            buf[0] = USB_RXFIFO;
            buf[1] = USB_RXFIFO;
            break;
        }

    case DWC_STS_DATA_UPDT:
        {
            if (pkt_to_rcv_queue[grxstsp.b.epnum].count == 0)
            {
                USB_PRINT_INFO0("USB exception! Receive unexpected data packet!");
                break;
            }

            T_SLV_RX_PKT *rx_pkt = os_queue_peek(&pkt_to_rcv_queue[grxstsp.b.epnum], 0);
            if (rx_pkt->rcved_bytes + grxstsp.b.bcnt  <= rx_pkt->expected_bytes)
            {
                buf = (uint32_t *)(rx_pkt->pbuf + rx_pkt->rcved_bytes);
                uint32_t dword_cnt;
                dword_cnt = (grxstsp.b.bcnt % 4) ? (grxstsp.b.bcnt / 4 + 1) : (grxstsp.b.bcnt / 4);
                for (uint32_t i = 0; i < dword_cnt; ++i)
                {
                    buf[i] = USB_RXFIFO;
                }
                rx_pkt->rcved_bytes += grxstsp.b.bcnt;

                /** check if all transfer is complete **/
                if (rx_pkt->rcved_bytes == rx_pkt->expected_bytes ||
                    grxstsp.b.bcnt < get_out_ep_mps(grxstsp.b.epnum))
                {
                    os_queue_out(&pkt_to_rcv_queue[grxstsp.b.epnum]);
                    os_queue_in(&pkt_rcved_queue[grxstsp.b.epnum], rx_pkt);

                    T_USB_WATCH_MSG msg;
                    msg.type = SLV_MSG_RCV_PKT;
                    msg.subtype = grxstsp.b.epnum;
                    usb_watch_send_msg(&msg);
                }
            }
            else
            {
                USB_PRINT_ERROR0("USB exception! Receive more packet bytes than expected!");
            }
            break;
        }

    case DWC_DSTS_GOUT_NAK:
    case DWC_DSTS_SETUP_COMP:
    case DWC_STS_XFER_COMP:
        break;

    default:
        USB_PRINT_ERROR0("USB exception! Undefined packet status!");
        break;
    }

    /** step 6 **/
    gintmsk_data_t gintmsk;
    gintmsk.d32 = USB->GINTMSK;
    gintmsk.b.rxstsqlvl = 0x1;
    USB->GINTMSK = gintmsk.d32;
}

void slv_handle_oepint(void)
{
    uint32_t act_oepint;
    uint32_t act_daint = USB->DAINT & USB->DAINTMSK;
    uint32_t doepmsk = USB->DOEPMSK;

    for (uint8_t i = 0; i < USB_ACTIVE_EP_NUM; ++i)
    {
        if (act_daint & USB_DAINT_OEP(i))
        {
            act_oepint = USB->DOEP[i].DOEPINT & doepmsk;
            USB_PRINT_INFO2("usb_handle_oepint, epn: %d, act_oepint: 0x%x", i, act_oepint);

            // write 1 to clear pending intr
            USB->DOEP[i].DOEPINT = act_oepint;

            if (act_oepint & USB_DOEPINT_SETUP) // setup phase done
            {
                USB_PRINT_INFO0("setup phase done");

                // refer to programming guiede p200
                deptsiz0_data_t doeptsiz0;
                doeptsiz0.d32 = USB->DOEP[0].DOEPTSIZ;
                doeptsiz0.b.supcnt = 3;
                USB->DOEP[0].DOEPTSIZ = doeptsiz0.d32;

                // process setup pkt
                T_USB_WATCH_MSG msg;
                msg.type = SLV_MSG_RCV_SETUP_PKT;
                usb_watch_send_msg(&msg);
            }
            if (act_oepint & USB_DOEPINT_XFERCOMPL)
            {
                USB_PRINT_INFO0("USB_DOEPINT_XFERCOMPL");

                depctl_data_t doepctln;
                doepctln.d32 = USB->DOEP[i].DOEPCTL;
                if (pkt_to_rcv_queue[i].count > 0 && !doepctln.b.epena)  // epn is idle
                {
                    slv_now_rcv_pkt(i);
                }
            }
            // TD: process other intr
        }
    }

    gintmsk_data_t gintmsk;
    gintmsk.d32 = USB->GINTMSK;
    gintmsk.b.outepintr = 0x1;
    USB->GINTMSK = gintmsk.d32;
}

void slv_handle_iepint(void)
{
    uint32_t act_iepint;
    uint32_t act_daint = USB->DAINT & USB->DAINTMSK;
    uint32_t diepmsk = USB->DIEPMSK;
    USB_PRINT_INFO1("usb_handle_iepint, act_daint: 0x%x", act_daint);

    for (uint8_t i = 0; i < USB_ACTIVE_EP_NUM; ++i)
    {
        if (act_daint & USB_DAINT_IEP(i))
        {
            act_iepint = USB->DIEP[i].DIEPINT & diepmsk;
            USB_PRINT_INFO2("usb_handle_iepint, ep: %d, act_iepint: 0x%x", i, act_iepint);

            // write 1 to clear pending intr
            USB->DIEP[i].DIEPINT = act_iepint;

            if (act_iepint & USB_DIEPINT_XFERCOMPL)
            {
                USB_PRINT_INFO0("USB_DIEPINT_XFERCOMPL");

                depctl_data_t diepctln;
                diepctln.d32 = USB->DIEP[i].DIEPCTL;
                if (pkt_to_send_queue[i].count > 0 && !diepctln.b.epena) // epn is idle
                {
                    slv_now_send_pkt(i);
                }
            }
            // TD: process other intr

            // remember to process TxFEmp intr
            if ((USB->DIEP[i].DIEPINT & USB_DIEPINT_TXFEMP) && (USB->DTKNQR4_FIFOEMPTYMSK & BIT(i)))
            {
            }
        }
    }

    gintmsk_data_t gintmsk;
    gintmsk.d32 = USB->GINTMSK;
    gintmsk.b.inepintr = 0x1;
    USB->GINTMSK = gintmsk.d32;
}

void slv_handle_ep0_rx_pkt(void)
{
    T_SLV_RX_PKT *rx_pkt = os_queue_out(&pkt_rcved_queue[0]);

    if (rx_pkt->rcved_bytes > 0)
    {
        USB_PRINT_INFO0("USB exception! Received unexpected packet on ep0!");
    }

    if (rx_pkt->auto_malloc)
    {
        os_mem_free(rx_pkt->pbuf);
    }
    os_mem_free(rx_pkt);
}

uint32_t slv_now_send_pkt(uint8_t epn)
{
    uint32_t sent_bytes, pkt_cnt;

    uint32_t avail_fifo_bytes, max_xfersize, max_pktcnt;
    switch (epn)
    {
    case 0:
        avail_fifo_bytes = USB_TXFIFO0_DEPTH  << 2;
        max_xfersize = USB_EP0_MAX_IN_XFERSIZE;
        max_pktcnt = USB_EP0_MAX_IN_PKTCNT;
        break;

    case 1:
//    case 2:
        avail_fifo_bytes = USB_TXFIFO1_DEPTH  << 2;
//        avail_fifo_bytes = 128;
        max_xfersize = USB_EPN_MAX_IN_XFERSIZE;
        max_pktcnt = USB_EPN_MAX_IN_PKTCNT;
        break;

    default:
        USB_PRINT_INFO0("USB exception! Use reserved ep to send packet!");
        avail_fifo_bytes = USB_TXFIFO1_DEPTH  << 2;
//        avail_fifo_bytes = 128;
        max_xfersize = USB_EPN_MAX_IN_XFERSIZE;
        max_pktcnt = USB_EPN_MAX_IN_PKTCNT;
        break;
    }

    uint32_t mps = get_in_ep_mps(epn);
    USB_PRINT_INFO2("epn: %d, mps: %d", epn, mps);
    uint32_t avail_xfersize = MIN3(avail_fifo_bytes, max_xfersize, max_pktcnt * mps);

    T_SLV_TX_PKT *tx_pkt = os_queue_peek(&pkt_to_send_queue[epn], 0);
    uint32_t len = tx_pkt->len - tx_pkt->sent_bytes;
    uint8_t *pbuf = tx_pkt->pbuf + tx_pkt->sent_bytes;

    depctl_data_t diepctln;
    diepctln.d32 = USB->DIEP[epn].DIEPCTL;
    USB_PRINT_INFO5("now_send_pkt. len: %d. avail_xfersize: %d, avail_fifo_bytes: %d, ep: %d, DIEPCTLn: 0x%x",
                    len, avail_xfersize, avail_fifo_bytes, epn, diepctln.d32);

    if (len <= avail_xfersize)
    {
        if (len > 0)
        {
            pkt_cnt = (len % mps) ? (len / mps + 1) : (len / mps);
        }
        else
        {
            pkt_cnt = 1;
        }
        sent_bytes = len;
    }
    else if (avail_xfersize == avail_fifo_bytes)
    {
        pkt_cnt = avail_xfersize / mps;
        sent_bytes = pkt_cnt * mps;
    }
    else if (avail_xfersize == max_xfersize)
    {
        pkt_cnt = max_xfersize / mps;
        sent_bytes = pkt_cnt * mps;
    }
    else
    {
        pkt_cnt = max_pktcnt;
        sent_bytes = pkt_cnt * mps;
    }

    /** p212, step 1 **/
    deptsiz_data_t dieptsizn = {.d32 = 0};
    dieptsizn.b.pktcnt = pkt_cnt;
    dieptsizn.b.xfersize = sent_bytes;
    USB->DIEP[epn].DIEPTSIZ = dieptsizn.d32;
    DBG_DIRECT("USB->DIEP[epn].DIEPTSIZ: 0x%x", USB->DIEP[epn].DIEPTSIZ);

    /** p212, step 3 **/
    diepctln.b.epena = 0x1;
    diepctln.b.cnak = 0x1;
    USB->DIEP[epn].DIEPCTL = diepctln.d32;
    DBG_DIRECT("USB->DIEP[epn].DIEPCTL: 0x%x", USB->DIEP[epn].DIEPCTL);

    /** write data to tx fifo **/
    DBG_DIRECT("pkt_cnt: %d, sent_bytes: %d", pkt_cnt, sent_bytes);
    if (sent_bytes > 0)
    {
        uint32_t wr_len = (sent_bytes % 4) ? (sent_bytes / 4 + 1) : (sent_bytes / 4);
        uint32_t *wr_ptr = (uint32_t *)pbuf;
        uint32_t *wr_ptr_end = wr_ptr + wr_len;
        volatile uint32_t *fifo_addr = &USB_TXFIFO(epn);
        while (wr_ptr < wr_ptr_end)
        {
//            USB_PRINT_INFO1("wr_ptr: %p", wr_ptr);
            *fifo_addr = *(wr_ptr++);
//            DBG_DIRECT("USB->DIEP[epn].DIEPTSIZ: 0x%x", USB->DIEP[epn].DIEPTSIZ);
            USB_PRINT_INFO4("DTXFSTS0/1/2/3: 0x%x, 0x%x, 0x%x, 0x%x", USB->DIEP[0].DTXFSTS,
                            USB->DIEP[1].DTXFSTS, USB->DIEP[2].DTXFSTS, USB->DIEP[3].DTXFSTS);
        }
    }

    /** if complete, free space **/
    tx_pkt->sent_bytes += sent_bytes;
    USB_PRINT_INFO2("sent_bytes: %d, len: %d", tx_pkt->sent_bytes, tx_pkt->len);
    if (tx_pkt->sent_bytes >= tx_pkt->len)
    {
        os_queue_out(&pkt_to_send_queue[epn]);
        if (tx_pkt->need_free)
        {
            os_mem_free(tx_pkt->pbuf);
        }
        os_mem_free(tx_pkt);

        T_USB_WATCH_MSG msg;
        msg.type = SLV_MSG_SEND_PKT;
        msg.subtype = epn;
        usb_watch_send_msg(&msg);
    }
    USB_PRINT_INFO2("pkt_to_send_queue[%d].count: %d", epn, pkt_to_send_queue[epn].count);

    return sent_bytes;
}

// if pbuf is malloced, set need_free, then it will be freed after being sent
// refer to programming guide p206, p210, p212
void slv_try_send_pkt(uint8_t epn, uint8_t *pbuf, uint32_t len, bool need_free)
{
    T_SLV_TX_PKT *pkt_to_send = os_mem_alloc(USB_RAM_TYPE, sizeof(T_SLV_TX_PKT));
    // TD: NULL check
    pkt_to_send->sent_bytes = 0;
    pkt_to_send->len = len;
    pkt_to_send->pbuf = pbuf;
    pkt_to_send->need_free = need_free;
    os_queue_in(&pkt_to_send_queue[epn], pkt_to_send);

    depctl_data_t diepctln;
    diepctln.d32 = USB->DIEP[epn].DIEPCTL;

    USB_PRINT_INFO2("pkt_to_send_queue[%d].count: %d", epn, pkt_to_send_queue[epn].count);
    if (pkt_to_send_queue[epn].count > 0 && !diepctln.b.epena) // epn is idle
    {
        slv_now_send_pkt(epn);
    }
}

uint32_t slv_now_rcv_pkt(uint8_t epn)
{
    uint32_t mps = get_out_ep_mps(epn);

    uint32_t max_xfersize, max_pktcnt;
    switch (epn)
    {
    case 0:
        max_xfersize = USB_EP0_MAX_OUT_XFERSIZE;
        max_pktcnt = USB_EP0_MAX_OUT_PKTCNT;
        break;

    case 1:
//    case 2:
        max_xfersize = USB_EPN_MAX_OUT_XFERSIZE;
        max_pktcnt = USB_EPN_MAX_OUT_PKTCNT;
        break;

    default:
        USB_PRINT_INFO0("USB exception! Use reserved ep to receive packet!");
        max_xfersize = USB_EPN_MAX_OUT_XFERSIZE;
        max_pktcnt = USB_EPN_MAX_OUT_PKTCNT;
        break;
    }
    uint32_t real_max_xfersize = MIN2(mps * max_pktcnt, max_xfersize);

    T_SLV_RX_PKT *rx_pkt = os_queue_peek(&pkt_to_rcv_queue[epn], 0);
    uint32_t residual_bytes = rx_pkt->expected_bytes - rx_pkt->rcved_bytes;

    uint32_t pkt_cnt, xfersize;
    if (residual_bytes > 0)
    {
        if (residual_bytes <= real_max_xfersize)
        {
            pkt_cnt = (residual_bytes % mps) ? (residual_bytes / mps + 1) : (residual_bytes / mps);
        }
        else
        {
            pkt_cnt = real_max_xfersize / mps;
        }
    }
    else    // residual_bytes == 0
    {
        pkt_cnt = 1;
    }
    xfersize = pkt_cnt * mps;

    /** p227, step 1 **/
    if (epn == 0)
    {
        deptsiz0_data_t doeptsiz0;
        doeptsiz0.d32 = USB->DOEP[epn].DOEPTSIZ;
        doeptsiz0.b.pktcnt = pkt_cnt;
        doeptsiz0.b.xfersize = xfersize;
        USB->DOEP[epn].DOEPTSIZ = doeptsiz0.d32;

    }
    else
    {
        deptsiz_data_t doeptsizn;
        doeptsizn.d32 = USB->DOEP[epn].DOEPTSIZ;
        doeptsizn.b.pktcnt = pkt_cnt;
        doeptsizn.b.xfersize = xfersize;
        USB->DOEP[epn].DOEPTSIZ = doeptsizn.d32;
    }

    /** p227, step 2 **/
    depctl_data_t doepctln;
    doepctln.d32 = USB->DOEP[epn].DOEPCTL;
    doepctln.b.cnak = 0x1;
    doepctln.b.epena = 0x1;
    USB->DOEP[epn].DOEPCTL = doepctln.d32;

    return xfersize;
}


// if not use auto malloc, size of pbuf must be mutiple of dword
// set pbuf to NULL to use auto malloc
void slv_try_rcv_pkt(uint8_t epn, uint8_t *pbuf, uint32_t expected_bytes)
{
    bool auto_malloc;
    if (pbuf == NULL && expected_bytes > 0)
    {
        pbuf = usb_pbuf_malloc(expected_bytes);
        // TD: NULL check
        auto_malloc = true;
    }
    else
    {
        auto_malloc = false;
    }

    T_SLV_RX_PKT *rx_pkt = os_mem_alloc(USB_RAM_TYPE, sizeof(T_SLV_RX_PKT));
    // TD: NULL check
    rx_pkt->expected_bytes = expected_bytes;
    rx_pkt->rcved_bytes = 0;
    rx_pkt->pbuf = pbuf;
    rx_pkt->auto_malloc = auto_malloc;
    os_queue_in(&pkt_to_rcv_queue[epn], rx_pkt);

    depctl_data_t doepctln;
    doepctln.d32 = USB->DOEP[epn].DOEPCTL;
    if (pkt_to_rcv_queue[epn].count > 0 && !doepctln.b.epena)  // epn is idle
    {
        slv_now_rcv_pkt(epn);
    }
}

void slv_task_handle_msg(const T_USB_WATCH_MSG *p_msg)
{
    switch (p_msg->type)
    {
    case USB_MSG_GINT:
        {
            uint32_t act_int = p_msg->msg;
            USB_PRINT_INFO1("usb_watch_task_handle_msg, act_int: 0x%x", act_int);
            if (act_int & USB_GINTSTS_OEPINT)
            {
                slv_handle_oepint();
            }
            if (act_int & USB_GINTSTS_IEPINT)
            {
                slv_handle_iepint();
            }
            if (act_int & USB_GINTSTS_USBRST)
            {
//            init_on_usb_reset();
                slv_reset_all();
            }
            if (act_int & USB_GINTSTS_ENUMDONE)
            {
                init_on_enum_cmpl();
            }
            if (act_int & USB_GINTSTS_USBSUSP)
            {
            }
            if (act_int & USB_GINTSTS_ERLYSUSP)
            {
            }
            if (act_int & USB_GINTSTS_NPTXFEMP)
            {
            }
            if (act_int & USB_GINTSTS_RXFLVL)
            {
                slv_packet_read_from_fifo();
            }
            if (act_int & USB_GINTSTS_SOF)
            {
            }
            break;
        }

    case SLV_MSG_RCV_PKT:
        {
            USB_PRINT_INFO0("USB_WATCH_MSG_RCV_PKT");
            uint8_t epn = p_msg->subtype;
            switch (epn)
            {
            case 0:
                slv_handle_ep0_rx_pkt();
                break;

            case 1:
//        case 2:
                slv_handle_ep1_rx_pkt();
                break;

            default:

                break;
            }
            break;
        }

    case SLV_MSG_RCV_SETUP_PKT:
        {
            USB_PRINT_INFO0("USB_WATCH_MSG_RCV_SETUP_PKT");
            slv_process_setup_pkt(&rx_setup_pkt);
            break;
        }

    case SLV_MSG_SEND_PKT:
        {
            USB_PRINT_INFO0("USB_WATCH_MSG_SEND_PKT");
            if (p_msg->subtype == 1 && transport_stage == MSC_DATA_STAGE_READ)
            {
                if (residual_blk_num > 4)
                {
                    msc_sd_cb.app_usb_read_sd(start_sector, (uint32_t)usb_2k_sd_buf, 512, 4);
                    slv_try_send_pkt(1, usb_2k_sd_buf, 512 * 4, false);
                    residual_blk_num -= 4;
                    transport_stage = MSC_DATA_STAGE_READ;
                }
                else
                {
                    msc_sd_cb.app_usb_read_sd(start_sector, (uint32_t)usb_2k_sd_buf, 512, residual_blk_num);
                    slv_try_send_pkt(1, usb_2k_sd_buf, 512 * residual_blk_num, false);

                    T_MSC_CSW *p_csw = os_mem_alloc(USB_RAM_TYPE, sizeof(T_MSC_CSW));
                    // TD: NULL check
                    p_csw->dCSWSignature = CSW_SIGNATURE;
                    p_csw->dCSWTag = pending_dCBWTag;
                    p_csw->dCSWDataResidue = 0;
                    p_csw->bCSWStatus = 0;   // failed
                    slv_try_send_pkt(1, (uint8_t *)p_csw, sizeof(T_MSC_CSW), true);

                    transport_stage = MSC_COMMAND_STAGE;
                }
            }

        }
        break;

    default:
        break;
    }
}

void slv_handle_ufi_inquiry(const T_MSC_CBW *p_cbw)
{
    uint8_t *p_data = os_mem_alloc(USB_RAM_TYPE, sizeof(standard_inquiry_data));
    // TD: NULL check
    memcpy(p_data, standard_inquiry_data, sizeof(standard_inquiry_data));
    slv_try_send_pkt(1, (uint8_t *)standard_inquiry_data, sizeof(standard_inquiry_data), false);

    T_MSC_CSW *p_csw = os_mem_alloc(USB_RAM_TYPE, sizeof(T_MSC_CSW));
    // TD: NULL check
    p_csw->dCSWSignature = CSW_SIGNATURE;
    p_csw->dCSWTag = p_cbw->dCBWTag;
    p_csw->dCSWDataResidue = 0;
    p_csw->bCSWStatus = 0;
    slv_try_send_pkt(1, (uint8_t *)p_csw, sizeof(T_MSC_CSW), true);

    transport_stage = MSC_COMMAND_STAGE;
    slv_try_rcv_pkt(1, NULL, 31);
}

void slv_handle_read_format_capacities(const T_MSC_CBW *p_cbw)
{
    T_MSC_CAP_LIST *p_data = os_mem_alloc(USB_RAM_TYPE, sizeof(T_MSC_CAP_LIST));
    // TD: NULL check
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
    slv_try_send_pkt(1, (uint8_t *)p_data, sizeof(T_MSC_CAP_LIST), true);

    T_MSC_CSW *p_csw = os_mem_alloc(USB_RAM_TYPE, sizeof(T_MSC_CSW));
    // TD: NULL check
    p_csw->dCSWSignature = CSW_SIGNATURE;
    p_csw->dCSWTag = p_cbw->dCBWTag;
    p_csw->dCSWDataResidue = 0;
    p_csw->bCSWStatus = 0;
    slv_try_send_pkt(1, (uint8_t *)p_csw, sizeof(T_MSC_CSW), true);

    transport_stage = MSC_COMMAND_STAGE;
    slv_try_rcv_pkt(1, NULL, 31);
}

void slv_handle_read_capacity(const T_MSC_CBW *p_cbw)
{
    T_MSC_READ_CAP_DATA *p_data = os_mem_alloc(USB_RAM_TYPE, sizeof(T_MSC_READ_CAP_DATA));
    // TD: NULL check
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
    slv_try_send_pkt(1, (uint8_t *)p_data, sizeof(T_MSC_READ_CAP_DATA), true);

    T_MSC_CSW *p_csw = os_mem_alloc(USB_RAM_TYPE, sizeof(T_MSC_CSW));
    // TD: NULL check
    p_csw->dCSWSignature = CSW_SIGNATURE;
    p_csw->dCSWTag = p_cbw->dCBWTag;
    p_csw->dCSWDataResidue = 0;
    p_csw->bCSWStatus = 0;
    slv_try_send_pkt(1, (uint8_t *)p_csw, sizeof(T_MSC_CSW), true);

    transport_stage = MSC_COMMAND_STAGE;
    slv_try_rcv_pkt(1, NULL, 31);
}

void slv_handle_request_sense(const T_MSC_CBW *p_cbw)
{
    T_MSC_REQ_SENSE_DATA *p_data = os_mem_alloc(USB_RAM_TYPE, sizeof(T_MSC_REQ_SENSE_DATA));
    // TD: NULL check
    memset(p_data, 0, sizeof(T_MSC_REQ_SENSE_DATA));
    p_data->ErrorCode = 0x70;
    p_data->Valid = 0x1;
    p_data->SenseKey = 0x05;
//    p_data->Information[?] = ?;
    p_data->AdditionalSenseLength = 10;
    p_data->AdditionalSenseCode = 0x20;
    p_data->AdditionalSenseCodeQualifier = 0x00;
    slv_try_send_pkt(1, (uint8_t *)p_data, sizeof(T_MSC_REQ_SENSE_DATA), true);

    T_MSC_CSW *p_csw = os_mem_alloc(USB_RAM_TYPE, sizeof(T_MSC_CSW));
    // TD: NULL check
    p_csw->dCSWSignature = CSW_SIGNATURE;
    p_csw->dCSWTag = p_cbw->dCBWTag;
    p_csw->dCSWDataResidue = 0;
    p_csw->bCSWStatus = 0;
    slv_try_send_pkt(1, (uint8_t *)p_csw, sizeof(T_MSC_CSW), true);

    transport_stage = MSC_COMMAND_STAGE;
    slv_try_rcv_pkt(1, NULL, 31);
}

void slv_handle_test_unit_ready(const T_MSC_CBW *p_cbw)
{
    T_MSC_CSW *p_csw = os_mem_alloc(USB_RAM_TYPE, sizeof(T_MSC_CSW));
    // TD: NULL check
    p_csw->dCSWSignature = CSW_SIGNATURE;
    p_csw->dCSWTag = p_cbw->dCBWTag;
    p_csw->dCSWDataResidue = 0;
    p_csw->bCSWStatus = 0;
    slv_try_send_pkt(1, (uint8_t *)p_csw, sizeof(T_MSC_CSW), true);

    transport_stage = MSC_COMMAND_STAGE;
    slv_try_rcv_pkt(1, NULL, 31);
}

void slv_handle_undefined_ufi_cmd(const T_MSC_CBW *p_cbw)
{
    if (p_cbw->bmCBWFlags & 0x80)   // IN
    {
        uint8_t *p_data = os_mem_alloc(USB_RAM_TYPE, 4);
        // TD: NULL check
        slv_try_send_pkt(1, (uint8_t *)p_data, 4, true);

        T_MSC_CSW *p_csw = os_mem_alloc(USB_RAM_TYPE, sizeof(T_MSC_CSW));
        // TD: NULL check
        p_csw->dCSWSignature = CSW_SIGNATURE;
        p_csw->dCSWTag = p_cbw->dCBWTag;
        p_csw->dCSWDataResidue = p_cbw->dCBWDataTransferLength;
        p_csw->bCSWStatus = 0x01;   // failed
        slv_try_send_pkt(1, (uint8_t *)p_csw, sizeof(T_MSC_CSW), true);

        transport_stage = MSC_COMMAND_STAGE;
        slv_try_rcv_pkt(1, NULL, 31);
    }
    else    // OUT
    {
        USB_PRINT_INFO0("USB exception! Undefined UFI OUT command!");
    }
}

void slv_handle_read10_read12(const T_MSC_CBW *p_cbw)
{
    DBG_DIRECT("111");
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
    DBG_DIRECT("222");
    if (residual_blk_num > 4)
    {
        DBG_DIRECT("333");
        msc_sd_cb.app_usb_read_sd(start_sector, (uint32_t)usb_2k_sd_buf, 512, 4);
        slv_try_send_pkt(1, usb_2k_sd_buf, 512 * 4, false);
        residual_blk_num -= 4;
        start_sector += 4;

        pending_dCBWTag = p_cbw->dCBWTag;

        transport_stage = MSC_DATA_STAGE_READ;
    }
    else
    {
        DBG_DIRECT("444, app_usb_read_sd: %p, start_sector, start_sector: %d, residual_blk_num: %d",
                   msc_sd_cb.app_usb_read_sd, start_sector, residual_blk_num);
        msc_sd_cb.app_usb_read_sd(start_sector, (uint32_t)usb_2k_sd_buf, 512, residual_blk_num);
        DBG_DIRECT("555");
//        slv_try_send_pkt(1, usb_2k_sd_buf, 512 * residual_blk_num, false);
        for (int i = 0; i < 256; ++i)
        {
            usb_2k_sd_buf[i] = i;
        }
        for (int i = 256; i < 512; ++i)
        {
            usb_2k_sd_buf[i] = 511 - i;
        }
        slv_try_send_pkt(1, usb_2k_sd_buf, 128, false);
//        for(int i = 0; i < 8; ++i)
//        {
//            slv_try_send_pkt(1, usb_2k_sd_buf, 64, false);
//        }
        residual_blk_num = 0;
        start_sector += residual_blk_num;
        DBG_DIRECT("777");

        T_MSC_CSW *p_csw = os_mem_alloc(USB_RAM_TYPE, sizeof(T_MSC_CSW));
        // TD: NULL check
        p_csw->dCSWSignature = CSW_SIGNATURE;
        p_csw->dCSWTag = p_cbw->dCBWTag;
        p_csw->dCSWDataResidue = 0;
        p_csw->bCSWStatus = 0;
        slv_try_send_pkt(1, (uint8_t *)p_csw, sizeof(T_MSC_CSW), true);

        transport_stage = MSC_COMMAND_STAGE;
        slv_try_rcv_pkt(1, NULL, 31);
    }
    DBG_DIRECT("666");
}

void slv_handle_write10_write12(const T_MSC_CBW *p_cbw)
{
    if (p_cbw->CBWCB[0] == UFI_OP_WRITE10)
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

    if (residual_blk_num > 4)
    {
        slv_try_rcv_pkt(1, usb_2k_sd_buf, 512 * 4);
        residual_blk_num -= 4;
    }
    else
    {
        slv_try_rcv_pkt(1, usb_2k_sd_buf, 512 * residual_blk_num);
        residual_blk_num = 0;
    }

    pending_dCBWTag = p_cbw->dCBWTag;
    transport_stage = MSC_DATA_STAGE_WRITE;
}

void slv_handle_cbw(const T_MSC_CBW *p_cbw)
{
    switch (p_cbw->CBWCB[0])
    {
    case UFI_OP_INQUIRY:
        slv_handle_ufi_inquiry(p_cbw);
        break;

    case UFI_OP_READ_FORMAT_CAPACITIES:
        slv_handle_read_format_capacities(p_cbw);
        break;

    case UFI_OP_READ_CAPACITIY:
        slv_handle_read_capacity(p_cbw);
        break;

    case UFI_OP_READ10:
    case UFI_OP_READ12:
        slv_handle_read10_read12(p_cbw);
        break;

    case UFI_OP_WRITE10:
    case UFI_OP_WRITE12:
        slv_handle_write10_write12(p_cbw);
        break;

    case UFI_OP_REQUEST_SENSE:
        slv_handle_request_sense(p_cbw);
        break;

    case UFI_OP_TEST_UNIT_READY:
        slv_handle_test_unit_ready(p_cbw);
        break;

    default:
        USB_PRINT_INFO0("USB exception! Undefined UFI command!");
        slv_handle_undefined_ufi_cmd(p_cbw);
        break;
    }
}

void slv_handle_ep1_rx_pkt(void)
{
    T_SLV_RX_PKT *rx_pkt = os_queue_out(&pkt_rcved_queue[1]);
    USB_PRINT_INFO2("handle_ep1_rx_pkt: %s, len: %d",
                    TRACE_BINARY(MIN2(rx_pkt->rcved_bytes, 31), rx_pkt->pbuf), rx_pkt->rcved_bytes);
    switch (transport_stage)
    {
    case MSC_COMMAND_STAGE:
        {
            slv_handle_cbw((T_MSC_CBW *)rx_pkt->pbuf);
            break;
        }

    case MSC_DATA_STAGE_READ:
        {
            break;
        }

    case MSC_DATA_STAGE_WRITE:
        {
            uint32_t blk_num = rx_pkt->rcved_bytes / 512;
            msc_sd_cb.app_usb_write_sd(start_sector, (uint32_t)rx_pkt->pbuf, 512, blk_num);
            // note: rx_pkt->pbuf == usb_2k_sd_buf
            start_sector += blk_num;

            if (residual_blk_num > 4)
            {
                slv_try_rcv_pkt(1, usb_2k_sd_buf, 512 * 4);
                residual_blk_num -= 4;

                transport_stage = MSC_DATA_STAGE_WRITE;
            }
            else if (residual_blk_num > 0)
            {
                slv_try_rcv_pkt(1, usb_2k_sd_buf, 512 * residual_blk_num);
                residual_blk_num = 0;

                transport_stage = MSC_DATA_STAGE_WRITE;
            }
            else
            {
                T_MSC_CSW *p_csw = os_mem_alloc(USB_RAM_TYPE, sizeof(T_MSC_CSW));
                // TD: NULL check
                p_csw->dCSWSignature = CSW_SIGNATURE;
                p_csw->dCSWTag = pending_dCBWTag;
                p_csw->dCSWDataResidue = 0;
                p_csw->bCSWStatus = 0;
                slv_try_send_pkt(1, (uint8_t *)p_csw, sizeof(T_MSC_CSW), true);

                transport_stage = MSC_COMMAND_STAGE;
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
    if (rx_pkt->auto_malloc)
    {
        os_mem_free(rx_pkt->pbuf);
    }
    os_mem_free(rx_pkt);
}



void slv_handle_get_descriptor(const struct usb_ctrlrequest *p_setup_pkt)
{
    // Descriptor type
    switch ((p_setup_pkt->wValue >> 8) & 0xff)
    {
    case USB_DT_DEVICE:
        {
            uint32_t len = MIN2(p_setup_pkt->wLength, sizeof(device_descriptor));
            slv_try_send_pkt(0, (uint8_t *)&device_descriptor, len, false);
            slv_try_rcv_pkt(0, NULL, 0);

            break;
        }

    case USB_DT_CONFIG:
        {
            uint32_t len = MIN2(p_setup_pkt->wLength, sizeof(descriptor_set));
            slv_try_send_pkt(0, (uint8_t *)&descriptor_set, len, false);
            slv_try_rcv_pkt(0, NULL, 0);

            break;
        }

    case USB_DT_STRING:
        {
            uint32_t len;
            uint8_t *p_data;
            switch (p_setup_pkt->wValue & 0xff)
            {
            case 0:
                len = MIN2(p_setup_pkt->wLength, sizeof(language_id_descriptor));
                p_data = os_mem_alloc(USB_RAM_TYPE, len);
                // TD: NULL check
                memcpy(p_data, language_id_descriptor, len);
                break;

            case 1:
                len = MIN2(p_setup_pkt->wLength, sizeof(string1));
                p_data = os_mem_alloc(USB_RAM_TYPE, len);
                // TD: NULL check
                p_data[0] = sizeof(string1);
                p_data[1] = USB_DT_STRING;
                memcpy(p_data + 2, string1, sizeof(string1) - 2);

                break;

            case 2:
                len = MIN2(p_setup_pkt->wLength, sizeof(string2));
                p_data = os_mem_alloc(USB_RAM_TYPE, len);
                // TD: NULL check
                p_data[0] = sizeof(string2);
                p_data[1] = USB_DT_STRING;
                memcpy(p_data + 2, string2, sizeof(string2) - 2);

                break;

            case 3:
                len = MIN2(p_setup_pkt->wLength, sizeof(string3));
                p_data = os_mem_alloc(USB_RAM_TYPE, len);
                // TD: NULL check
                p_data[0] = sizeof(string3);
                p_data[1] = USB_DT_STRING;
                memcpy(p_data + 2, string3, sizeof(string3) - 2);

                break;

            default:
                break;
            }

            slv_try_send_pkt(0, p_data, len, true);
            slv_try_rcv_pkt(0, NULL, 0);
            break;
        }

    default:
        break;
    }
}

// refer to programming guide p173
void slv_handle_set_address(const struct usb_ctrlrequest *p_setup_pkt)
{
    /** step 1 **/
    dcfg_data_t dcfg;
    dcfg.d32 = USB->DCFG;
    dcfg.b.devaddr = p_setup_pkt->wValue & 0x7f;
    USB->DCFG = dcfg.d32;

    /** step 2 **/
    slv_try_send_pkt(0, NULL, 0, false);
}

// refer to programming guide p174
void slv_handle_set_configuration(const struct usb_ctrlrequest *p_setup_pkt)
{
    /** step 1 ~ 4 **/
    depctl_data_t diepctl1, doepctl1;
    diepctl1.d32 = 0;
    doepctl1.d32 = 0;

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
    slv_try_rcv_pkt(1, NULL, 31);

    transport_stage = MSC_COMMAND_STAGE;

    /** step 7 **/
    slv_try_send_pkt(0, NULL, 0, false);

    USB_PRINT_INFO0("SET_CONFIGRATION DONE!");
}

void slv_handle_get_max_lun(const struct usb_ctrlrequest *p_setup_pkt)
{
    uint8_t max_lun[1] = {0};

    uint32_t len = MIN2(p_setup_pkt->wLength, sizeof(max_lun));
    uint8_t *p_data = os_mem_alloc(USB_RAM_TYPE, len);
    // TD: NULL check
    memcpy(p_data, max_lun, len);

    slv_try_send_pkt(0, (uint8_t *)p_data, len, true);
    slv_try_rcv_pkt(0, NULL, 0);
}

void slv_handle_mass_storage_reset(const struct usb_ctrlrequest *p_setup_pkt)
{
    transport_stage = MSC_COMMAND_STAGE;

    slv_try_send_pkt(0, NULL, 0, false);
}


void slv_process_setup_pkt(const struct usb_ctrlrequest *p_setup_pkt)
{
    USB_PRINT_INFO1("process_setup_pkt: %s", TRACE_BINARY(sizeof(struct usb_ctrlrequest), p_setup_pkt));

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
                break;

            case USB_REQ_CLEAR_FEATURE:
                break;

            case USB_REQ_SET_FEATURE:
                break;

            case USB_REQ_SET_ADDRESS:
                slv_handle_set_address(p_setup_pkt);
                break;

            case USB_REQ_GET_DESCRIPTOR:
                slv_handle_get_descriptor(p_setup_pkt);
                break;

            case USB_REQ_SET_DESCRIPTOR:
                break;

            case USB_REQ_GET_CONFIGURATION:
                break;

            case USB_REQ_SET_CONFIGURATION:
                slv_handle_set_configuration(p_setup_pkt);
                break;

            default:
                break;
            }
            break;

        case USB_RECIP_INTERFACE:
            switch (p_setup_pkt->bRequest)
            {
            case USB_REQ_GET_STATUS:
                break;
            case USB_REQ_CLEAR_FEATURE:
                break;
            case USB_REQ_SET_FEATURE:
                break;
            case USB_REQ_GET_INTERFACE:
                break;
            case USB_REQ_SET_INTERFACE:
                break;
            default:
                break;
            }
            break;

        case USB_RECIP_ENDPOINT:
            switch (p_setup_pkt->bRequest)
            {
            case USB_REQ_GET_STATUS:
                break;
            case USB_REQ_CLEAR_FEATURE:
                break;
            case USB_REQ_SET_FEATURE:
                break;
            case USB_REQ_SYNCH_FRAME:
                break;
            default:
                break;
            }
            break;

        case USB_RECIP_OTHER:
            break;
        default:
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
                slv_handle_get_max_lun(p_setup_pkt);
                break;

            case USB_REQ_BULK_ONLY_MASS_STORAGE_RESET:
                slv_handle_mass_storage_reset(p_setup_pkt);
                break;

            default:
                break;
            }
            break;

        case USB_RECIP_ENDPOINT:
            break;

        case USB_RECIP_OTHER:
            break;
        default:
            break;
        }
        break;

    case USB_TYPE_VENDOR:
        break;

    case USB_TYPE_RESERVED:
        break;

    default:
        break;
    }
}




#endif
