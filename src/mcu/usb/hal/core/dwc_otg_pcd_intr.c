/* ==========================================================================
 * $File: //dwh/usb_iip/dev/software/otg/linux/drivers/dwc_otg_pcd_intr.c $
 * $Revision: #125 $
 * $Date: 2013/05/20 $
 * $Change: 2234037 $
 *
 * Synopsys HS OTG Linux Software Driver and documentation (hereinafter,
 * "Software") is an Unsupported proprietary work of Synopsys, Inc. unless
 * otherwise expressly agreed to in writing between Synopsys and you.
 *
 * The Software IS NOT an item of Licensed Software or Licensed Product under
 * any End User Software License Agreement or Agreement for Licensed Product
 * with Synopsys or any supplement thereto. You are permitted to use and
 * redistribute this Software in source and binary forms, with or without
 * modification, provided that redistributions of source code must retain this
 * notice. You may not view, use, disclose, copy or distribute this file or
 * any information contained herein except pursuant to this license grant from
 * Synopsys. If you do not agree with this notice, including the disclaimer
 * below, then you are not authorized to use the Software.
 *
 * THIS SOFTWARE IS BEING DISTRIBUTED BY SYNOPSYS SOLELY ON AN "AS IS" BASIS
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE HEREBY DISCLAIMED. IN NO EVENT SHALL SYNOPSYS BE LIABLE FOR ANY DIRECT,
 * INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH
 * DAMAGE.
 * ========================================================================== */

#include <string.h>
#include <os_task.h>
#include "usb_config.h"
#include "dwc_otg_pcd.h"
#include "usb.h"
#include "dwc_os.h"
#include "os_mem.h"
#include "trace.h"
#include "usb_dbg.h"
#include "usb.h"
#include "section.h"
#include "hal_usb.h"
#ifdef OTG_IP_EN
#ifndef DWC_HOST_ONLY
#ifdef DWC_DEVICE_ONLY

#ifdef DWC_UTE_CFI
#include "dwc_otg_cfi.h"
#endif
#include "core_capacity_int.h"

#ifdef DWC_UTE_PER_IO
extern void complete_xiso_ep(dwc_otg_pcd_ep_t *ep);
#endif
#include "trace.h"
#include "dwc_otg_driver.h"
#include "os_sync.h"

extern void dwc_otg_ep_free_desc_chain(dwc_otg_dev_dma_desc_t *desc_addr,
                                       uint32_t dma_desc_addr, uint32_t count);

uint8_t g_otg_is_reset_flow_done; // for illegal host
extern struct gadget_wrapper *gadget_wrapper_temp;
extern USB_OTG_DRV_ADP  g_usb_otg_drv_adp;
uint16_t g_otg_debug_selection = 0;

static int32_t handle_ep0_in_complete_intr(dwc_otg_pcd_ep_t *ep0);

//enum usb_device_speed { USB_SPEED_UNKNOWN = 0,  USB_SPEED_LOW, USB_SPEED_FULL,  USB_SPEED_HIGH, USB_SPEED_VARIABL};

/**
 * This function updates OTG.
 */
void dwc_otg_pcd_update_otg(dwc_otg_pcd_t *pcd, const unsigned reset)
{
    if (reset)
    {
        pcd->b_hnp_enable = 0;
        pcd->a_hnp_support = 0;
        pcd->a_alt_hnp_support = 0;
    }

    if (pcd->fops->hnp_changed)
    {
        pcd->fops->hnp_changed(pcd);
    }
}

/** @file
 * This file contains the implementation of the PCD Interrupt handlers.
 *
 * The PCD handles the device interrupts.  Many conditions can cause a
 * device interrupt. When an interrupt occurs, the device interrupt
 * service routine determines the cause of the interrupt and
 * dispatches handling to the appropriate function. These interrupt
 * handling functions are described below.
 * All interrupt registers are processed from LSB to MSB.
 */

#ifdef DEBUG_EP0

/**
 * This function prints the ep0 state for debug purposes.
 */
void print_ep0_state(dwc_otg_pcd_t *pcd)
{
#if 0
    char str[40];

    switch (pcd->ep0state)
    {
    case EP0_DISCONNECT:
        dwc_strcpy(str, "EP0_DISCONNECT");
        break;
    case EP0_IDLE:
        dwc_strcpy(str, "EP0_IDLE");
        break;
    case EP0_IN_DATA_PHASE:
        dwc_strcpy(str, "EP0_IN_DATA_PHASE");
        break;
    case EP0_OUT_DATA_PHASE:
        dwc_strcpy(str, "EP0_OUT_DATA_PHASE");
        break;
    case EP0_IN_STATUS_PHASE:
        dwc_strcpy(str, "EP0_IN_STATUS_PHASE");
        break;
    case EP0_OUT_STATUS_PHASE:
        dwc_strcpy(str, "EP0_OUT_STATUS_PHASE");
        break;
    case EP0_STALL:
        dwc_strcpy(str, "EP0_STALL");
        break;
    default:
        dwc_strcpy(str, "EP0_INVALID");
    }

    //DWC_DEBUGPL(DBG_ANY, "%s(%d)", str, pcd->ep0state);

#else

    switch (pcd->ep0state)
    {
    case EP0_DISCONNECT:
        USB_PRINT_TRACE0("print_ep0_state:"" EP0_DISCONNECT");
        break;
    case EP0_IDLE:
        USB_PRINT_TRACE0("print_ep0_state:"" EP0_IDLE");
        break;
    case EP0_IN_DATA_PHASE:
        USB_PRINT_TRACE0("print_ep0_state:"" EP0_IN_DATA_PHASE");
        break;
    case EP0_OUT_DATA_PHASE:
        USB_PRINT_TRACE0("print_ep0_state:"" EP0_OUT_DATA_PHASE");
        break;
    case EP0_IN_STATUS_PHASE:
        USB_PRINT_TRACE0("print_ep0_state:"" EP0_IN_STATUS_PHASE");
        break;
    case EP0_OUT_STATUS_PHASE:
        USB_PRINT_TRACE0("print_ep0_state:"" EP0_OUT_STATUS_PHASE");
        break;
    case EP0_STALL:
        USB_PRINT_TRACE0("print_ep0_state:"" EP0_STALL");
        break;
    default:
        USB_PRINT_TRACE0("print_ep0_state:"" EP0_INVALID");
    }

#endif


}
#endif

#ifdef OTGDEBUG

/**
 * This function calculate the size of the payload in the memory
 * for out endpoints and prints size for debug purposes(used in
 * 2.93a DevOutNak feature).
 */
void print_memory_payload(dwc_otg_pcd_t *pcd,  dwc_ep_t *ep)
{

    deptsiz_data_t deptsiz_init = {.d32 = 0 };
    deptsiz_data_t deptsiz_updt = {.d32 = 0 };
    int pack_num;
    unsigned payload;

    deptsiz_init.d32 = pcd->core_if->start_doeptsiz_val[ep->num];
    deptsiz_updt.d32 =
        DWC_READ_REG32(&pcd->core_if->dev_if->out_ep_regs[ep->num]->doeptsiz);
    /* Payload will be */
    payload = deptsiz_init.b.xfersize - deptsiz_updt.b.xfersize;
    /* Packet count is decremented every time a packet
     * is written to the RxFIFO not in to the external memory
     * So, if payload == 0, then it means no packet was sent to ext memory*/
    pack_num = (!payload) ? 0 : (deptsiz_init.b.pktcnt - deptsiz_updt.b.pktcnt);

    USB_PRINT_TRACE4("print_memory_payload:"
                     " Payload for EP%d, DIR = %d, Number of transfered bytes = 0x%08x, Number of transfered packets = %d",
                     ep->num, ep->is_in, payload, pack_num);
}
#endif


#ifdef DWC_UTE_CFI
void print_desc(struct dwc_otg_dma_desc *ddesc,
                const uint8_t *epname, int descnum)
{
    CFI_INFO("%s DMA_DESC(%d) buf=0x%08x bytes=0x%04x; sp=0x%x; l=0x%x; sts=0x%02x; bs=0x%02x",
             epname, descnum, ddesc->buf, ddesc->status.b.bytes,
             ddesc->status.b.sp, ddesc->status.b.l, ddesc->status.b.sts,
             ddesc->status.b.bs);
}
#endif

/**
 * This function returns pointer to in ep struct with number ep_num
 */
USB_USER_SPEC_SECTION
dwc_otg_pcd_ep_t *get_in_ep(dwc_otg_pcd_t *pcd, uint32_t ep_num)
{
    int i;
    int num_in_eps = GET_CORE_IF(pcd)->dev_if->num_in_eps;
    if (ep_num == 0)
    {
        return &pcd->ep0;
    }
    else
    {
        for (i = 0; i < num_in_eps; ++i)
        {
            if (pcd->in_ep[i].dwc_ep.num == ep_num)
            {
                return &pcd->in_ep[i];
            }
        }
        return 0;
    }
}

/**
 * This function returns pointer to out ep struct with number ep_num
 */
dwc_otg_pcd_ep_t *get_out_ep(dwc_otg_pcd_t *pcd, uint32_t ep_num)
{
    int i;
    int num_out_eps = GET_CORE_IF(pcd)->dev_if->num_out_eps;
    if (ep_num == 0)
    {
        return &pcd->ep0;
    }
    else
    {
        for (i = 0; i < num_out_eps; ++i)
        {
            if (pcd->out_ep[i].dwc_ep.num == ep_num)
            {
                return &pcd->out_ep[i];
            }
        }
        return 0;
    }
}

/**
 * This functions gets a pointer to an EP from the wIndex address
 * value of the control request.
 */
dwc_otg_pcd_ep_t *get_ep_by_addr(dwc_otg_pcd_t *pcd, uint16_t wIndex)
{
    dwc_otg_pcd_ep_t *ep;
    uint32_t ep_num = UE_GET_ADDR(wIndex);

    if (ep_num == 0)
    {
        ep = &pcd->ep0;
    }
    else if (UE_GET_DIR(wIndex) == UE_DIR_IN)       /* in ep */
    {
        ep = &pcd->in_ep[ep_num - 1];
    }
    else
    {
        ep = &pcd->out_ep[ep_num - 1];
    }

    return ep;
}

/**
 * This function checks the EP request queue, if the queue is not
 * empty the next request is started.
 */
USB_USER_SPEC_SECTION
void start_next_request(dwc_otg_pcd_ep_t *ep)
{
    dwc_otg_pcd_request_t *req = ep->cur_req;
    uint32_t max_transfer =
        core_capacity_max_xfer_size_get();

#ifdef DWC_UTE_CFI
    struct dwc_otg_pcd *pcd;
    pcd = ep->pcd;
#endif

//    USB_PRINT_TRACE0("start_next_request:"" ++");
    if (req)
    {
#ifdef DWC_UTE_CFI
        if (ep->dwc_ep.buff_mode != BM_STANDARD)
        {
            ep->dwc_ep.cfi_req_len = req->length;
            pcd->cfi->ops.build_descriptors(pcd->cfi, pcd, ep, req);
        }
        else
        {
#endif

            ep->dwc_ep.dma_addr = (dwc_dma_t)req->urb.buf;
            ep->dwc_ep.start_xfer_buff = req->urb.buf;
            ep->dwc_ep.xfer_buff = req->urb.buf;
            ep->dwc_ep.sent_zlp = 0;
            ep->dwc_ep.total_len = req->urb.length;
            ep->dwc_ep.xfer_len = 0;
            ep->dwc_ep.xfer_count = 0;

            ep->dwc_ep.maxxfer = max_transfer;
            if (GET_CORE_IF(ep->pcd)->dma_desc_enable)
            {
                uint32_t out_max_xfer = DDMA_MAX_TRANSFER_SIZE
                                        - (DDMA_MAX_TRANSFER_SIZE % 4);
                if (ep->dwc_ep.is_in)
                {
                    if (ep->dwc_ep.maxxfer >
                        DDMA_MAX_TRANSFER_SIZE)
                    {
                        ep->dwc_ep.maxxfer =
                            DDMA_MAX_TRANSFER_SIZE;
                    }
                }
                else
                {
                    if (ep->dwc_ep.maxxfer > out_max_xfer)
                    {
                        ep->dwc_ep.maxxfer =
                            out_max_xfer;
                    }
                }
            }
            if (ep->dwc_ep.maxxfer < ep->dwc_ep.total_len)
            {
                ep->dwc_ep.maxxfer -=
                    (ep->dwc_ep.maxxfer % ep->dwc_ep.maxpacket);
            }
            if (req->urb.zlp)
            {
                if ((ep->dwc_ep.total_len %
                     ep->dwc_ep.maxpacket == 0)
                    && (ep->dwc_ep.total_len != 0))
                {
                    ep->dwc_ep.sent_zlp = 1;
                }

            }
#ifdef DWC_UTE_CFI
        }
#endif
        dwc_otg_ep_start_transfer(GET_CORE_IF(ep->pcd), &ep->dwc_ep);
    }
    else if (ep->dwc_ep.type == DWC_OTG_EP_TYPE_ISOC)
    {
        diepmsk_data_t intr_mask = {.d32 = 0 };

        intr_mask.b.nak = 1;

        if (GET_CORE_IF(ep->pcd)->multiproc_int_enable)
        {
            DWC_MODIFY_REG32(&GET_CORE_IF(ep->pcd)->dev_if->dev_global_regs->diepeachintmsk[ep->dwc_ep.num],
                             intr_mask.d32, 0);
        }
        else
        {
            DWC_MODIFY_REG32(&GET_CORE_IF(ep->pcd)->dev_if->dev_global_regs->diepmsk,
                             intr_mask.d32, 0);
        }
        USB_PRINT_TRACE0("start_next_request:"" There are no more ISOC requests ");
        ep->dwc_ep.frame_num = 0xFFFFFFFF;
    }
}

/**
 * This function handles the SOF Interrupts. At this time the SOF
 * Interrupt is disabled.
 */
int32_t dwc_otg_pcd_handle_sof_intr(dwc_otg_pcd_t *pcd)
{
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);

    gintsts_data_t gintsts;

    USB_PRINT_TRACE0("dwc_otg_pcd_handle_sof_intr:"" SOF ++");

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.sofintr = 1;
    DWC_WRITE_REG32(&core_if->core_global_regs->gintsts, gintsts.d32);
    //USB_PRINT_TRACE0("dwc_otg_pcd_handle_sof_intr:"" SOF END");

    return 1;
}

/**
 * This function handles the Rx Status Queue Level Interrupt, which
 * indicates that there is a least one packet in the Rx FIFO.  The
 * packets are moved from the FIFO to memory, where they will be
 * processed when the Endpoint Interrupt Register indicates Transfer
 * Complete or SETUP Phase Done.
 *
 * Repeat the following until the Rx Status Queue is empty:
 *   -# Read the Receive Status Pop Register (GRXSTSP) to get Packet
 *      info
 *   -# If Receive FIFO is empty then skip to step Clear the interrupt
 *      and exit
 *   -# If SETUP Packet call dwc_otg_read_setup_packet to copy the
 *      SETUP data to the buffer
 *   -# If OUT Data Packet call dwc_otg_read_packet to copy the data
 *      to the destination buffer
 */
int32_t dwc_otg_pcd_handle_rx_status_q_level_intr(dwc_otg_pcd_t *pcd)
{
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    dwc_otg_core_global_regs_t *global_regs = core_if->core_global_regs;
    gintmsk_data_t gintmask = {.d32 = 0 };
    device_grxsts_data_t status;
    dwc_otg_pcd_ep_t *ep;
    gintsts_data_t gintsts;
#ifdef DEBUG_EP0
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_EO0);
#endif
#ifdef OTGDEBUG
    static char *dpid_str[] = { "D0", "D2", "D1", "MDATA" };
#endif
    //USB_PRINT_TRACE0("dwc_otg_pcd_handle_rx_status_q_level_intr:"" ++");
    /* Disable the Rx Status Queue Level interrupt */
    gintmask.b.rxstsqlvl = 1;
    DWC_MODIFY_REG32(&global_regs->gintmsk, gintmask.d32, 0);

    /* Get the Status from the top of the FIFO */
    status.d32 = DWC_READ_REG32(&global_regs->grxstsp);

#ifdef DEBUG_EP0
    if (dbg)
    {
        USB_PRINT_TRACE5("dwc_otg_pcd_handle_rx_status_q_level_intr:"" EP:%d BCnt:%d ""pktsts:%x Frame:%d(0x%0x)",
                         status.b.epnum,
                         status.b.bcnt,
                         status.b.pktsts, status.b.fn, status.b.fn);
    }
#endif
    /* Get pointer to EP structure */
    ep = get_out_ep(pcd, status.b.epnum);

    switch (status.b.pktsts)
    {
    case DWC_DSTS_GOUT_NAK:
        USB_PRINT_INFO0("dwc_otg_pcd_handle_rx_status_q_level_intr:"" Global OUT NAK");
        break;
    case DWC_STS_DATA_UPDT:
        USB_PRINT_INFO0("dwc_otg_pcd_handle_rx_status_q_level_intr:"" OUT Data Packet");
        if (status.b.bcnt && ep->dwc_ep.xfer_buff)
        {
            /** @todo NGS Check for buffer overflow? */
            dwc_otg_read_packet(core_if,
                                ep->dwc_ep.xfer_buff,
                                status.b.bcnt);
            ep->dwc_ep.xfer_count += status.b.bcnt;
            ep->dwc_ep.xfer_buff += status.b.bcnt;
        }
        break;
    case DWC_STS_XFER_COMP:
        USB_PRINT_INFO0("dwc_otg_pcd_handle_rx_status_q_level_intr:"" OUT Complete");
        break;
    case DWC_DSTS_SETUP_COMP:
#ifdef DEBUG_EP0
        if (dbg)
        {
            USB_PRINT_INFO0("dwc_otg_pcd_handle_rx_status_q_level_intr:"" Setup Complete");
        }

#endif
        break;
    case DWC_DSTS_SETUP_UPDT:
        dwc_otg_read_setup_packet(core_if, pcd->setup_pkt->d32);
#ifdef DEBUG_EP0
        if (dbg)
        {
            USB_PRINT_TRACE5("dwc_otg_pcd_handle_rx_status_q_level_intr:"
                             " SETUP PKT: %02x.%02x v%04x i%04x l%04x",
                             pcd->setup_pkt->req.bmRequestType,
                             pcd->setup_pkt->req.bRequest,
                             UGETW(pcd->setup_pkt->req.wValue),
                             UGETW(pcd->setup_pkt->req.wIndex),
                             UGETW(pcd->setup_pkt->req.wLength));
        }

#endif
        ep->dwc_ep.xfer_count += status.b.bcnt;
        break;
    default:
#ifdef DEBUG_EP0
        if (dbg)
        {
            USB_PRINT_INFO1("dwc_otg_pcd_handle_rx_status_q_level_intr:"
                            " Invalid Packet Status (0x%0x)",
                            status.b.pktsts);
        }
#endif
        break;
    }

    /* Enable the Rx Status Queue Level interrupt */
    DWC_MODIFY_REG32(&global_regs->gintmsk, 0, gintmask.d32);
    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.rxstsqlvl = 1;
    DWC_WRITE_REG32(&global_regs->gintsts, gintsts.d32);

    //USB_PRINT_INFO0("dwc_otg_pcd_handle_rx_status_q_level_intr:"" END");
    return 1;
}

/**
 * This function examines the Device IN Token Learning Queue to
 * determine the EP number of the last IN token received.  This
 * implementation is for the Mass Storage device where there are only
 * 2 IN EPs (Control-IN and BULK-IN).
 *
 * The EP numbers for the first six IN Tokens are in DTKNQR1 and there
 * are 8 EP Numbers in each of the other possible DTKNQ Registers.
 *
 * @param core_if Programming view of DWC_otg controller.
 *
 */
int get_ep_of_last_in_token(dwc_otg_core_if_t *core_if)
{
    dwc_otg_device_global_regs_t *dev_global_regs =
        core_if->dev_if->dev_global_regs;
    const uint32_t TOKEN_Q_DEPTH = core_if->hwcfg2.b.dev_token_q_depth;
    /* Number of Token Queue Registers */
    const int DTKNQ_REG_CNT = (TOKEN_Q_DEPTH + 7) / 8;
    dtknq1_data_t dtknqr1;
    uint32_t in_tkn_epnums[4] = {0,};
    int ndx = 0;
    int i = 0;
    volatile uint32_t *addr = &dev_global_regs->dtknqr1;
    int epnum = 0;

    /* Read the DTKNQ Registers */
    for (i = 0; i < DTKNQ_REG_CNT; i++)
    {
        in_tkn_epnums[i] = DWC_READ_REG32(addr);
        //USB_PRINT_TRACE2("get_ep_of_last_in_token: ""DTKNQR%d=0x%08x",
        //                 i + 1,
        //                 in_tkn_epnums[i]);
        if (addr == &dev_global_regs->dvbusdis)
        {
            addr = &dev_global_regs->dtknqr3_dthrctl;
        }
        else
        {
            ++addr;
        }

    }

    /* Copy the DTKNQR1 data to the bit field. */
    dtknqr1.d32 = in_tkn_epnums[0];
    /* Get the EP numbers */
    in_tkn_epnums[0] = dtknqr1.b.epnums0_5;
    ndx = dtknqr1.b.intknwptr - 1;

    //DWC_DEBUGPL(DBG_PCDV,"ndx=%d",ndx);
    if (ndx == -1)
    {
        /** @todo Find a simpler way to calculate the max
         * queue position.*/
        int cnt = TOKEN_Q_DEPTH;
        if (TOKEN_Q_DEPTH <= 6)
        {
            cnt = TOKEN_Q_DEPTH - 1;
        }
        else if (TOKEN_Q_DEPTH <= 14)
        {
            cnt = TOKEN_Q_DEPTH - 7;
        }
        else if (TOKEN_Q_DEPTH <= 22)
        {
            cnt = TOKEN_Q_DEPTH - 15;
        }
        else
        {
            cnt = TOKEN_Q_DEPTH - 23;
        }
        epnum = (in_tkn_epnums[DTKNQ_REG_CNT - 1] >> (cnt * 4)) & 0xF;
    }
    else
    {
        if (ndx <= 5)
        {
            epnum = (in_tkn_epnums[0] >> (ndx * 4)) & 0xF;
        }
        else if (ndx <= 13)
        {
            ndx -= 6;
            epnum = (in_tkn_epnums[1] >> (ndx * 4)) & 0xF;
        }
        else if (ndx <= 21)
        {
            ndx -= 14;
            epnum = (in_tkn_epnums[2] >> (ndx * 4)) & 0xF;
        }
        else if (ndx <= 29)
        {
            ndx -= 22;
            epnum = (in_tkn_epnums[3] >> (ndx * 4)) & 0xF;
        }
    }
    return epnum;
}

/**
 * This interrupt occurs when the non-periodic Tx FIFO is half-empty.
 * The active request is checked for the next packet to be loaded into
 * the non-periodic Tx FIFO.
 */
int32_t dwc_otg_pcd_handle_np_tx_fifo_empty_intr(dwc_otg_pcd_t *pcd)
{
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    dwc_otg_core_global_regs_t *global_regs = core_if->core_global_regs;
    //dwc_otg_dev_in_ep_regs_t *ep_regs;
    gnptxsts_data_t txstatus = {.d32 = 0 };
    gintsts_data_t gintsts;

    int epnum = 0;
    dwc_otg_pcd_ep_t *ep = 0;
    uint32_t len = 0;
    int dwords;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_PCD_INTR);

    /* Get the epnum from the IN Token Learning Queue. */
    epnum = get_ep_of_last_in_token(core_if);
    ep = get_in_ep(pcd, epnum);

    if (dbg)
    {
        USB_PRINT_INFO1("dwc_otg_pcd_handle_np_tx_fifo_empty_intr:"" NP TxFifo Empty: %d ",
                        epnum);
    }

    //ep_regs = core_if->dev_if->in_ep_regs[epnum];

    len = ep->dwc_ep.xfer_len - ep->dwc_ep.xfer_count;
    if (len > ep->dwc_ep.maxpacket)
    {
        len = ep->dwc_ep.maxpacket;
    }
    dwords = (len + 3) / 4;

    /* While there is space in the queue and space in the FIFO and
     * More data to tranfer, Write packets to the Tx FIFO */
    txstatus.d32 = DWC_READ_REG32(&global_regs->gnptxsts);

    while (txstatus.b.nptxqspcavail > 0 &&
           txstatus.b.nptxfspcavail > dwords &&
           ep->dwc_ep.xfer_count < ep->dwc_ep.xfer_len)
    {
        /* Write the FIFO */
        dwc_otg_ep_write_packet(core_if, &ep->dwc_ep, 0);
        len = ep->dwc_ep.xfer_len - ep->dwc_ep.xfer_count;

        if (len > ep->dwc_ep.maxpacket)
        {
            len = ep->dwc_ep.maxpacket;
        }

        dwords = (len + 3) / 4;
        txstatus.d32 = DWC_READ_REG32(&global_regs->gnptxsts);
    }

    if (dbg)
    {
        USB_PRINT_TRACE1("dwc_otg_pcd_handle_np_tx_fifo_empty_intr:"" GNPTXSTS=0x%08x",
                         DWC_READ_REG32(&global_regs->gnptxsts));
    }

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.nptxfempty = 1;
    DWC_WRITE_REG32(&global_regs->gintsts, gintsts.d32);

    return 1;
}

/**
 * This function is called when dedicated Tx FIFO Empty interrupt occurs.
 * The active request is checked for the next packet to be loaded into
 * apropriate Tx FIFO.
 */
int32_t write_empty_tx_fifo(dwc_otg_pcd_t *pcd, uint32_t epnum)
{
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    dwc_otg_dev_if_t *dev_if = core_if->dev_if;
    //dwc_otg_dev_in_ep_regs_t *ep_regs;
    dtxfsts_data_t txstatus = {.d32 = 0 };
    dwc_otg_pcd_ep_t *ep = 0;
    uint32_t len = 0;
    int dwords;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_PCD_INTR);
    ep = get_in_ep(pcd, epnum);

    USB_PRINT_INFO1("write_empty_tx_fifo:"" ep%d ++", epnum);

    //ep_regs = core_if->dev_if->in_ep_regs[epnum];

    len = ep->dwc_ep.xfer_len - ep->dwc_ep.xfer_count;

    if (len > ep->dwc_ep.maxpacket)
    {
        len = ep->dwc_ep.maxpacket;
    }

    dwords = (len + 3) / 4;

    /* While there is space in the queue and space in the FIFO and
     * More data to tranfer, Write packets to the Tx FIFO */
    txstatus.d32 = DWC_READ_REG32(&dev_if->in_ep_regs[epnum]->dtxfsts);
    if (dbg)
    {
        USB_PRINT_TRACE2("write_empty_tx_fifo:"" b4 dtxfsts[%d]=0x%08x", epnum, txstatus.d32);
    }

    while (txstatus.b.txfspcavail >= dwords &&
           ep->dwc_ep.xfer_count < ep->dwc_ep.xfer_len &&
           ep->dwc_ep.xfer_len != 0)
    {
        /* Write the FIFO */
        dwc_otg_ep_write_packet(core_if, &ep->dwc_ep, 0);

        len = ep->dwc_ep.xfer_len - ep->dwc_ep.xfer_count;
        if (len > ep->dwc_ep.maxpacket)
        {
            len = ep->dwc_ep.maxpacket;
        }

        dwords = (len + 3) / 4;
        txstatus.d32 =
            DWC_READ_REG32(&dev_if->in_ep_regs[epnum]->dtxfsts);
        //USB_PRINT_TRACE2("write_empty_tx_fifo:"" dtxfsts[%d]=0x%08x",
        //             epnum, txstatus.d32);
    }

    if (dbg)
    {
        USB_PRINT_TRACE2("write_empty_tx_fifo:"" b4 dtxfsts[%d]=0x%08x", epnum,
                         DWC_READ_REG32(&dev_if->in_ep_regs[epnum]->dtxfsts));
    }


    return 1;
}

/**
 * This function is called when the Device is disconnected. It stops
 * any active requests and informs the Gadget driver of the
 * disconnect.
 */
void dwc_otg_pcd_stop(dwc_otg_pcd_t *pcd)
{
    int i, num_in_eps, num_out_eps;
    dwc_otg_pcd_ep_t *ep;

    gintmsk_data_t intr_mask = {.d32 = 0 };

    DWC_SPINLOCK(pcd->lock);

    num_in_eps = GET_CORE_IF(pcd)->dev_if->num_in_eps;
    num_out_eps = GET_CORE_IF(pcd)->dev_if->num_out_eps;

    USB_PRINT_WARN0("dwc_otg_pcd_stop:");


    /* don't disconnect drivers more than once */
    if (pcd->ep0state == EP0_DISCONNECT)
    {
        //USB_PRINT_INFO0("dwc_otg_pcd_stop:""Already Disconnected");
        DWC_SPINUNLOCK(pcd->lock);
        return;
    }
    pcd->ep0state = EP0_DISCONNECT;

    /* Reset the OTG state. */
    dwc_otg_pcd_update_otg(pcd, 1);

    /* Disable the NP Tx Fifo Empty Interrupt. */
    intr_mask.b.nptxfempty = 1;
    DWC_MODIFY_REG32(&GET_CORE_IF(pcd)->core_global_regs->gintmsk,
                     intr_mask.d32, 0);

    /* Flush the FIFOs */
    /**@todo NGS Flush Periodic FIFOs */
    dwc_otg_flush_tx_fifo(GET_CORE_IF(pcd), 0x10);
    dwc_otg_flush_rx_fifo(GET_CORE_IF(pcd));

    /* prevent new request submissions, kill any outstanding requests  */
    ep = &pcd->ep0;
    dwc_otg_request_nuke(ep);
    /* prevent new request submissions, kill any outstanding requests  */
    for (i = 0; i < num_in_eps; i++)
    {
        dwc_otg_pcd_ep_t *ep = &pcd->in_ep[i];
        dwc_otg_request_nuke(ep);
        dwc_otg_pcd_ep_free(ep);
    }
    /* prevent new request submissions, kill any outstanding requests  */
    for (i = 0; i < num_out_eps; i++)
    {
        dwc_otg_pcd_ep_t *ep = &pcd->out_ep[i];
        dwc_otg_request_nuke(ep);
        dwc_otg_pcd_ep_free(ep);
    }

    /* report disconnect; the driver is already quiesced */
    if (pcd->fops->disconnect)
    {
        DWC_SPINUNLOCK(pcd->lock);
        pcd->fops->disconnect(pcd);
        DWC_SPINLOCK(pcd->lock);
    }
    DWC_SPINUNLOCK(pcd->lock);
}

/**
 * This interrupt indicates that ...
 */
int32_t dwc_otg_pcd_handle_early_suspend_intr(dwc_otg_pcd_t *pcd)
{
    gintsts_data_t gintsts;
    USB_PRINT_TRACE0("dwc_otg_pcd_handle_early_suspend_intr:"" Early Suspend Detected");
    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.erlysuspend = 1;
    DWC_WRITE_REG32(&GET_CORE_IF(pcd)->core_global_regs->gintsts, gintsts.d32);
    //USB_PRINT_TRACE0("dwc_otg_pcd_handle_early_suspend_intr:"" END");
    return 1;
}

/**
 * This function configures EPO to receive SETUP packets.
 *
 * @todo NGS: Update the comments from the HW FS.
 *
 *  -# Program the following fields in the endpoint specific registers
 *  for Control OUT EP 0, in order to receive a setup packet
 *  - DOEPTSIZ0.Packet Count = 3 (To receive up to 3 back to back
 *    setup packets)
 *  - DOEPTSIZE0.Transfer Size = 24 Bytes (To receive up to 3 back
 *    to back setup packets)
 *      - In DMA mode, DOEPDMA0 Register with a memory address to
 *        store any setup packets received
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param pcd     Programming view of the PCD.
 */
void ep0_out_start(dwc_otg_core_if_t *core_if,
                   dwc_otg_pcd_t *pcd)
{
    dwc_otg_dev_if_t *dev_if = core_if->dev_if;
#if !DMA_DESC_ENABLE
    deptsiz0_data_t doeptsize0 = {.d32 = 0 };
#endif
    dwc_otg_dev_dma_desc_t *dma_desc;
    depctl_data_t doepctl = {.d32 = 0 };
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_EO0);
    //USB_PRINT_TRACE0("ep0_out_start:"" try to config a ep0 to receive a new SETUP packet");

#ifdef VERBOSE
    USB_PRINT_INFO1("ep0_out_start: doepctl0=%0x",
                    DWC_READ_REG32(&dev_if->out_ep_regs[0]->doepctl));
#endif
    if (core_if->snpsid >= OTG_CORE_REV_3_00a)
    {
        doepctl.d32 = DWC_READ_REG32(&dev_if->out_ep_regs[0]->doepctl);
        if (doepctl.b.epena)
        {
            USB_PRINT_INFO0("ep0_out_start:"" return for ep0 already Enable");
            return;
        }
    }
#if !DMA_DESC_ENABLE
#ifdef supcnt_rollback3
    doeptsize0.b.supcnt = 1;
#else
    doeptsize0.b.supcnt = 1;
#endif
    doeptsize0.b.pktcnt = 1;
    doeptsize0.b.xfersize = 8 * 3;
#endif
    //USB_PRINT_TRACE2("ep0_out_start:"" dma_enable %d, dma_desc_enable %d",
    //                 core_if->dma_enable, core_if->dma_desc_enable);

    if (core_if->dma_enable)
    {
#if !DMA_DESC_ENABLE
        if (!core_if->dma_desc_enable)
        {
            /** put here as for Hermes mode deptisz register should not be written */
            DWC_WRITE_REG32(&dev_if->out_ep_regs[0]->doeptsiz,
                            doeptsize0.d32);

            /** @todo dma needs to handle multiple setup packets (up to 3) */
            DWC_WRITE_REG32(&dev_if->out_ep_regs[0]->doepdma,
                            pcd->setup_pkt_dma_handle);
#ifdef VERBOSE
            USB_PRINT_TRACE1("ep0_out_start:"" doepctl0=%0x",
                             DWC_READ_REG32(&dev_if->out_ep_regs[0]->doepctl));
            USB_PRINT_TRACE1("ep0_out_start:"" doepint=%0x",
                             DWC_READ_REG32(&dev_if->out_ep_regs[0]->doepint));
            USB_PRINT_TRACE1("ep0_out_start:"" doeptsiz=%0x",
                             DWC_READ_REG32(&dev_if->out_ep_regs[0]->doeptsiz));
            USB_PRINT_TRACE1("ep0_out_start:"" doepdma=%0x",
                             DWC_READ_REG32(&dev_if->out_ep_regs[0]->doepdma));
            USB_PRINT_TRACE1("ep0_out_start:"" doepdmab=%0x",
                             DWC_READ_REG32(&dev_if->out_ep_regs[0]->doepdmab));
#endif
        }
        else
#endif
        {
            dev_if->setup_desc_index =
                (dev_if->setup_desc_index + 1) & 1;
            dma_desc =
                dev_if->setup_desc_addr[dev_if->setup_desc_index];

            /** DMA Descriptor Setup */
            dma_desc->status.b.bs = BS_HOST_BUSY;
            if (core_if->snpsid >= OTG_CORE_REV_3_00a)
            {
                dma_desc->status.b.sr = 0;
                dma_desc->status.b.mtrf = 0;
            }
            dma_desc->status.b.l = 1;
            dma_desc->status.b.ioc = 1;
            dma_desc->status.b.bytes = pcd->ep0.dwc_ep.maxpacket;
            dma_desc->buf = pcd->setup_pkt_dma_handle;
            dma_desc->status.b.sts = 0;
            dma_desc->status.b.bs = BS_HOST_READY;

            /** DOEPDMA0 Register write */
            DWC_WRITE_REG32(&dev_if->out_ep_regs[0]->doepdma,
                            dev_if->dma_setup_desc_addr
                            [dev_if->setup_desc_index]);
        }

    }
    else
    {
        USB_PRINT_TRACE0("ep0_out_start: error usb parameters");
    }

    /** DOEPCTL0 Register write cnak will be set after setup interrupt */
    doepctl.d32 = 0;
    doepctl.b.epena = 1;
    DWC_MODIFY_REG32(&dev_if->out_ep_regs[0]->doepctl, 0, doepctl.d32);

#ifdef VERBOSE
    USB_PRINT_INFO1("ep0_out_start:"" doepctl0=%0x",
                    DWC_READ_REG32(&dev_if->out_ep_regs[0]->doepctl));
    USB_PRINT_INFO1("ep0_out_start:"" diepctl0=%0x",
                    DWC_READ_REG32(&dev_if->in_ep_regs[0]->diepctl));
#endif
    if (dbg)
    {
        USB_PRINT_TRACE0("ep0_out_start:"
                         " try to config a ep0 to receive a new SETUP packet: success");
    }

}

/**
 * This interrupt occurs when a USB Reset is detected. When the USB
 * Reset Interrupt occurs the device state is set to DEFAULT and the
 * EP0 state is set to IDLE.
 *  -#  Set the NAK bit for all OUT endpoints (DOEPCTLn.SNAK = 1)
 *  -#  Unmask the following interrupt bits
 *      - DAINTMSK.INEP0 = 1 (Control 0 IN endpoint)
 *  - DAINTMSK.OUTEP0 = 1 (Control 0 OUT endpoint)
 *  - DOEPMSK.SETUP = 1
 *  - DOEPMSK.XferCompl = 1
 *  - DIEPMSK.XferCompl = 1
 *  - DIEPMSK.TimeOut = 1
 *  -# Program the following fields in the endpoint specific registers
 *  for Control OUT EP 0, in order to receive a setup packet
 *  - DOEPTSIZ0.Packet Count = 3 (To receive up to 3 back to back
 *    setup packets)
 *  - DOEPTSIZE0.Transfer Size = 24 Bytes (To receive up to 3 back
 *    to back setup packets)
 *      - In DMA mode, DOEPDMA0 Register with a memory address to
 *        store any setup packets received
 * At this point, all the required initialization, except for enabling
 * the control 0 OUT endpoint is done, for receiving SETUP packets.
 */
int32_t dwc_otg_pcd_handle_usb_reset_intr(dwc_otg_pcd_t *pcd)
{

    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    dwc_otg_dev_if_t *dev_if = core_if->dev_if;
    depctl_data_t doepctl = {.d32 = 0 };
    daint_data_t daintmsk = {.d32 = 0 };
    doepmsk_data_t doepmsk = {.d32 = 0 };
    diepmsk_data_t diepmsk = {.d32 = 0 };
    dcfg_data_t dcfg = {.d32 = 0 };
    grstctl_t resetctl = {.d32 = 0 };
    dctl_data_t dctl = {.d32 = 0 };
    int i = 0;
    gintsts_data_t gintsts;
    pcgcctl_data_t power = {.d32 = 0 };


    power.d32 = DWC_READ_REG32(core_if->pcgcctl);
    if (power.b.stoppclk)
    {
        power.d32 = 0;
        power.b.stoppclk = 1;
        DWC_MODIFY_REG32(core_if->pcgcctl, power.d32, 0);

        power.b.pwrclmp = 1;
        DWC_MODIFY_REG32(core_if->pcgcctl, power.d32, 0);

        power.b.rstpdwnmodule = 1;
        DWC_MODIFY_REG32(core_if->pcgcctl, power.d32, 0);
    }

    core_if->lx_state = DWC_OTG_L0;
    core_if->otg_sts = 0;

    USB_PRINT_WARN0("dwc_otg_pcd_handle_usb_reset_intr:"" USB RESET");

#ifdef DWC_EN_ISOC
    for (i = 1; i < MAX_EPS_CHANNELS; ++i)
    {
        dwc_otg_pcd_ep_t *ep;
        dwc_ep_t *dwc_ep;
        ep = get_in_ep(pcd, i);
        if (ep != 0)
        {
            dwc_ep = &ep->dwc_ep;
            dwc_ep->next_frame = 0xffffffff;
        }
    }
#endif /* DWC_EN_ISOC */

    /* reset the HNP settings */
    dwc_otg_pcd_update_otg(pcd, 1);

    /* Clear the Remote Wakeup Signalling */
    dctl.b.rmtwkupsig = 1;
    DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->dctl, dctl.d32, 0);

    /* Set NAK for all OUT EPs */
    doepctl.b.snak = 1;
    for (i = 0; i <= dev_if->num_out_eps; i++)
    {
        DWC_WRITE_REG32(&dev_if->out_ep_regs[i]->doepctl, doepctl.d32);
    }

    /* Flush the NP Tx FIFO */
    dwc_otg_flush_tx_fifo(core_if, 0x10);
    /* Flush the Learning Queue */
    resetctl.b.intknqflsh = 1;
    DWC_WRITE_REG32(&core_if->core_global_regs->grstctl, resetctl.d32);

    if (core_if->multiproc_int_enable)
    {
        daintmsk.b.inep0 = 1;
        daintmsk.b.outep0 = 1;
        DWC_WRITE_REG32(&dev_if->dev_global_regs->deachintmsk,
                        daintmsk.d32);

        doepmsk.b.setup = 1;
        doepmsk.b.xfercompl = 1;
        doepmsk.b.ahberr = 1;
        doepmsk.b.epdisabled = 1;

        if ((core_if->dma_desc_enable) ||
            (core_if->dma_enable
             && core_if->snpsid >= OTG_CORE_REV_3_00a))
        {
            doepmsk.b.stsphsercvd = 1;
        }
        if (core_if->dma_desc_enable)
        {
            doepmsk.b.bna = 1;
        }
        /*
                doepmsk.b.babble = 1;
                doepmsk.b.nyet = 1;

                if (core_if->dma_enable) {
                    doepmsk.b.nak = 1;
                }
        */
        DWC_WRITE_REG32(&dev_if->dev_global_regs->doepeachintmsk[0],
                        doepmsk.d32);

        diepmsk.b.xfercompl = 1;
        diepmsk.b.timeout = 1;
        diepmsk.b.epdisabled = 1;
        diepmsk.b.ahberr = 1;
        diepmsk.b.intknepmis = 1;
        if (!core_if->en_multiple_tx_fifo && core_if->dma_enable)
        {
            diepmsk.b.intknepmis = 0;
        }

        /*      if (core_if->dma_desc_enable) {
                    diepmsk.b.bna = 1;
                }
        */
        /*
                if (core_if->dma_enable) {
                    diepmsk.b.nak = 1;
                }
        */
        DWC_WRITE_REG32(&dev_if->dev_global_regs->diepeachintmsk[0],
                        diepmsk.d32);
    }
    else
    {
        daintmsk.b.inep0 = 1;
        daintmsk.b.outep0 = 1;
        DWC_WRITE_REG32(&dev_if->dev_global_regs->daintmsk,
                        daintmsk.d32);

        doepmsk.b.setup = 1;
        doepmsk.b.xfercompl = 1;
        doepmsk.b.ahberr = 1;
        doepmsk.b.epdisabled = 1;

        if ((core_if->dma_desc_enable) ||
            (core_if->dma_enable
             && core_if->snpsid >= OTG_CORE_REV_3_00a))
        {
            doepmsk.b.stsphsercvd = 1;
        }
        if (core_if->dma_desc_enable)
        {
            doepmsk.b.bna = 1;
        }
        DWC_WRITE_REG32(&dev_if->dev_global_regs->doepmsk, doepmsk.d32);

        diepmsk.b.xfercompl = 1;
        diepmsk.b.timeout = 1;
        diepmsk.b.epdisabled = 1;
        diepmsk.b.ahberr = 1;
        if (!core_if->en_multiple_tx_fifo && core_if->dma_enable)
        {
            diepmsk.b.intknepmis = 0;
        }

        if (core_if->dma_desc_enable)
        {
            diepmsk.b.bna = 1;
        }
        if (core_if->dma_desc_enable)
        {
            diepmsk.b.nak = 1;
        }


        DWC_WRITE_REG32(&dev_if->dev_global_regs->diepmsk, diepmsk.d32);
    }

    /* Reset Device Address */
    dcfg.d32 = DWC_READ_REG32(&dev_if->dev_global_regs->dcfg);
    dcfg.b.devaddr = 0;
    DWC_WRITE_REG32(&dev_if->dev_global_regs->dcfg, dcfg.d32);

    /* setup EP0 to receive SETUP packets */
    if (core_if->snpsid <= OTG_CORE_REV_2_94a)
    {
        ep0_out_start(core_if, pcd);
    }

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.usbreset = 1;
    DWC_WRITE_REG32(&core_if->core_global_regs->gintsts, gintsts.d32);


    g_otg_is_reset_flow_done = 1;
    //USB_PRINT_INFO0("dwc_otg_pcd_handle_usb_reset_intr:"" USB RESET END");

    return 1;
}

/**
 * Get the device speed from the device status register and convert it
 * to USB speed constant.
 *
 * @param core_if Programming view of DWC_otg controller.
 */
int get_device_speed(dwc_otg_core_if_t *core_if)
{
    dsts_data_t dsts;
    int speed = 0;
    dsts.d32 = DWC_READ_REG32(&core_if->dev_if->dev_global_regs->dsts);

    switch (dsts.b.enumspd)
    {
    case DWC_DSTS_ENUMSPD_HS_PHY_30MHZ_OR_60MHZ:
        speed = HAL_USB_SPEED_HIGH;
        break;
    case DWC_DSTS_ENUMSPD_FS_PHY_30MHZ_OR_60MHZ:
    case DWC_DSTS_ENUMSPD_FS_PHY_48MHZ:
        speed = HAL_USB_SPEED_FULL;
        break;

    case DWC_DSTS_ENUMSPD_LS_PHY_6MHZ:
        speed = HAL_USB_SPEED_UNSUPPORTED;
        break;
    }

    return speed;
}

/**
 * Read the device status register and set the device speed in the
 * data structure.
 * Set up EP0 to receive SETUP packets by calling dwc_ep0_activate.
 */
int32_t dwc_otg_pcd_handle_enum_done_intr(dwc_otg_pcd_t *pcd)
{
    dwc_otg_pcd_ep_t *ep0 = &pcd->ep0;
    gintsts_data_t gintsts;
    gusbcfg_data_t gusbcfg;
    dwc_otg_core_global_regs_t *global_regs =
        GET_CORE_IF(pcd)->core_global_regs;
    uint8_t utmi16b, utmi8b;
    int speed;
    dcfg_data_t dcfg;
#ifdef DEBUG_EP0
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_EO0);
#endif
    //USB_PRINT_INFO0("dwc_otg_pcd_handle_enum_done_intr:"" ++");


    /* WA for the case when SW gets SPEED ENUM without first USB RESET case
    * due to USB RESET issued by the host earlier. Anyways USB Reset routine
    * needs to be called to at least program EP 0 OUT - vahrama
    */
    dcfg.d32 = DWC_READ_REG32(&pcd->core_if->dev_if->dev_global_regs->dcfg);
    USB_PRINT_INFO1("dwc_otg_pcd_handle_enum_done_intr:"" dcfg = %x", dcfg.d32);

    //USB_PRINT_INFO3("dwc_otg_pcd_handle_enum_done_intr:"" dcfg = %x,%x,%x",
    //                pcd->core_if->otg_ver, dcfg.b.devaddr, g_otg_is_reset_flow_done);

    if ((pcd->core_if->otg_ver && dcfg.b.devaddr) || (g_otg_is_reset_flow_done == 0))
    {
        USB_PRINT_WARN0("dwc_otg_pcd_handle_enum_done_intr:"" reset flow in enum intr");
        dwc_otg_pcd_handle_usb_reset_intr(pcd);
    }


    utmi16b = 5;    //vahrama old value was 6;
    utmi8b = 9;

//    dwc_otg_ep0_activate(GET_CORE_IF(pcd), &ep0->dwc_ep);

//    ep0_out_start(GET_CORE_IF(pcd), pcd);


#ifdef DEBUG_EP0
    if (dbg)
    {
        print_ep0_state(pcd);
    }
#endif

    pcd->ep0state = EP0_IDLE;
#ifdef DEBUG_EP0
    //print_ep0_state(pcd);
#endif

    ep0->stopped = 0;
    speed = get_device_speed(GET_CORE_IF(pcd));
    {
//        switch (speed)
//        {
//        case 0:
//            gadget_wrapper_temp->gadget.speed = USB_SPEED_UNKNOWN;
//            break;
//        case 1:
//            gadget_wrapper_temp->gadget.speed = USB_SPEED_LOW;
//            break;
//        case 2:
//            gadget_wrapper_temp->gadget.speed = USB_SPEED_FULL;
//            break;
//        case 3:
//            gadget_wrapper_temp->gadget.speed = USB_SPEED_HIGH;
//            break;
//        case 4:
//            gadget_wrapper_temp->gadget.speed = USB_SPEED_VARIABL;
//            break;
//        default:
//            gadget_wrapper_temp->gadget.speed = USB_SPEED_UNKNOWN;
//            break;
//        }
    }
    if (pcd->fops && pcd->fops->connect)
    {
        pcd->fops->connect(pcd, speed); // _connect()
    }

    /* Set USB turnaround time based on device speed and PHY interface. */
    gusbcfg.d32 = DWC_READ_REG32(&global_regs->gusbcfg);
    if (speed == HAL_USB_SPEED_HIGH)
    {
        //USB_PRINT_INFO1("dwc_otg_pcd_handle_enum_done_intr(): phy_type = %d",GET_CORE_IF(pcd)->hwcfg2.b.hs_phy_type);
        if (GET_CORE_IF(pcd)->hwcfg2.b.hs_phy_type ==
            DWC_HWCFG2_HS_PHY_TYPE_ULPI)
        {
            /* ULPI interface */
            gusbcfg.b.usbtrdtim = 9;
        }
        if (GET_CORE_IF(pcd)->hwcfg2.b.hs_phy_type ==
            DWC_HWCFG2_HS_PHY_TYPE_UTMI)
        {
            /* UTMI+ interface */
            if (GET_CORE_IF(pcd)->hwcfg4.b.utmi_phy_data_width == 0)
            {
                gusbcfg.b.usbtrdtim = utmi8b;
            }
            else if (GET_CORE_IF(pcd)->hwcfg4.b.utmi_phy_data_width == 1)
            {
                gusbcfg.b.usbtrdtim = utmi16b;
            }
            else if (core_capacity_phy_utmi_width_get() == 8)
            {
                gusbcfg.b.usbtrdtim = utmi8b;
            }
            else
            {
                gusbcfg.b.usbtrdtim = utmi16b;
            }
        }
        if (GET_CORE_IF(pcd)->hwcfg2.b.hs_phy_type ==
            DWC_HWCFG2_HS_PHY_TYPE_UTMI_ULPI)
        {
            /* UTMI+  OR  ULPI interface */
            if (gusbcfg.b.ulpi_utmi_sel == 1)
            {
                /* ULPI interface */
                gusbcfg.b.usbtrdtim = 9;
            }
            else
            {
                /* UTMI+ interface */
                if (core_capacity_phy_utmi_width_get() == 16)
                {
                    gusbcfg.b.usbtrdtim = utmi16b;
                }
                else
                {
                    gusbcfg.b.usbtrdtim = utmi8b;
                }
            }
        }
    }
    else
    {
        /* Full or low speed */
        gusbcfg.b.usbtrdtim = 9;
    }
    DWC_WRITE_REG32(&global_regs->gusbcfg, gusbcfg.d32);

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.enumdone = 1;
    DWC_WRITE_REG32(&GET_CORE_IF(pcd)->core_global_regs->gintsts,
                    gintsts.d32);
    if (speed == HAL_USB_SPEED_FULL)
    {
        USB_PRINT_INFO0("dwc_otg_pcd_handle_enum_done_intr:"" FULL SPEED");
    }
    else
    {
        USB_PRINT_ERROR0("dwc_otg_pcd_handle_enum_done_intr:"" HIGH SPEED");
    }

    return 1;
}

/**
 * This interrupt indicates that the ISO OUT Packet was dropped due to
 * Rx FIFO full or Rx Status Queue Full.  If this interrupt occurs
 * read all the data from the Rx FIFO.
 */
int32_t dwc_otg_pcd_handle_isoc_out_packet_dropped_intr(dwc_otg_pcd_t *pcd)
{
    gintmsk_data_t intr_mask = {.d32 = 0 };
    gintsts_data_t gintsts;

    USB_PRINT_WARN0("dwc_otg_pcd_handle_isoc_out_packet_dropped_intr:"
                    " INTERRUPT Handler not implemented for ISOC Out Dropped");


    intr_mask.b.isooutdrop = 1;
    DWC_MODIFY_REG32(&GET_CORE_IF(pcd)->core_global_regs->gintmsk,
                     intr_mask.d32, 0);

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.isooutdrop = 1;
    DWC_WRITE_REG32(&GET_CORE_IF(pcd)->core_global_regs->gintsts,
                    gintsts.d32);

    USB_PRINT_WARN0("dwc_otg_pcd_handle_isoc_out_packet_dropped_intr:"" END");
    return 1;
}

/**
 * This interrupt indicates the end of the portion of the micro-frame
 * for periodic transactions.  If there is a periodic transaction for
 * the next frame, load the packets into the EP periodic Tx FIFO.
 */
int32_t dwc_otg_pcd_handle_end_periodic_frame_intr(dwc_otg_pcd_t *pcd)
{
    gintmsk_data_t intr_mask = {.d32 = 0 };
    gintsts_data_t gintsts;
    //USB_PRINT_TRACE0("dwc_otg_pcd_handle_end_periodic_frame_intr:"
    //                 " INTERRUPT Handler not implemented for EOP");

    intr_mask.b.eopframe = 1;
    DWC_MODIFY_REG32(&GET_CORE_IF(pcd)->core_global_regs->gintmsk,
                     intr_mask.d32, 0);

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.eopframe = 1;
    DWC_WRITE_REG32(&GET_CORE_IF(pcd)->core_global_regs->gintsts,
                    gintsts.d32);
    //USB_PRINT_TRACE0("dwc_otg_pcd_handle_end_periodic_frame_intr:"
    //                 " END");

    return 1;
}

/**
 * This interrupt indicates that EP of the packet on the top of the
 * non-periodic Tx FIFO does not match EP of the IN Token received.
 *
 * The "Device IN Token Queue" Registers are read to determine the
 * order the IN Tokens have been received. The non-periodic Tx FIFO
 * is flushed, so it can be reloaded in the order seen in the IN Token
 * Queue.
 */
int32_t dwc_otg_pcd_handle_ep_mismatch_intr(dwc_otg_pcd_t *pcd)
{
    gintsts_data_t gintsts;
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    dctl_data_t dctl;
    gintmsk_data_t intr_mask = {.d32 = 0 };
    //USB_PRINT_TRACE0("dwc_otg_pcd_handle_ep_mismatch_intr:"" ++");

    if (!core_if->en_multiple_tx_fifo && core_if->dma_enable)
    {
        core_if->start_predict = 1;
        USB_PRINT_INFO1("dwc_otg_pcd_handle_ep_mismatch_intr:"" core_if (%p)",
                        core_if);
        gintsts.d32 = DWC_READ_REG32(&core_if->core_global_regs->gintsts);
        if (!gintsts.b.ginnakeff)
        {
            /* Disable EP Mismatch interrupt */
            intr_mask.d32 = 0;
            intr_mask.b.epmismatch = 1;
            DWC_MODIFY_REG32(&core_if->core_global_regs->gintmsk, intr_mask.d32, 0);
            /* Enable the Global IN NAK Effective Interrupt */
            intr_mask.d32 = 0;
            intr_mask.b.ginnakeff = 1;
            DWC_MODIFY_REG32(&core_if->core_global_regs->gintmsk, 0, intr_mask.d32);
            /* Set the global non-periodic IN NAK handshake */
            dctl.d32 = DWC_READ_REG32(&core_if->dev_if->dev_global_regs->dctl);
            dctl.b.sgnpinnak = 1;
            DWC_WRITE_REG32(&core_if->dev_if->dev_global_regs->dctl, dctl.d32);
        }
        else
        {
        }
        /* Disabling of all EP's will be done in dwc_otg_pcd_handle_in_nak_effective()
         * handler after Global IN NAK Effective interrupt will be asserted */
    }
    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.epmismatch = 1;
    DWC_WRITE_REG32(&core_if->core_global_regs->gintsts, gintsts.d32);
    //USB_PRINT_TRACE0("dwc_otg_pcd_handle_ep_mismatch_intr:"" END");
    return 1;
}

/**
 * This interrupt is valid only in DMA mode. This interrupt indicates that the
 * core has stopped fetching data for IN endpoints due to the unavailability of
 * TxFIFO space or Request Queue space. This interrupt is used by the
 * application for an endpoint mismatch algorithm.
 *
 * @param pcd The PCD
 */
int32_t dwc_otg_pcd_handle_ep_fetsusp_intr(dwc_otg_pcd_t *pcd)
{
    gintsts_data_t gintsts;
    gintmsk_data_t gintmsk_data;
    dctl_data_t dctl;
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    //USB_PRINT_TRACE0("dwc_otg_pcd_handle_ep_fetsusp_intr:"" ++");

    /* Clear the global non-periodic IN NAK handshake */
    dctl.d32 = 0;
    dctl.b.cgnpinnak = 1;
    DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->dctl, dctl.d32, dctl.d32);

    /* Mask GINTSTS.FETSUSP interrupt */
    gintmsk_data.d32 = DWC_READ_REG32(&core_if->core_global_regs->gintmsk);
    gintmsk_data.b.fetsusp = 0;
    DWC_WRITE_REG32(&core_if->core_global_regs->gintmsk, gintmsk_data.d32);

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.fetsusp = 1;
    DWC_WRITE_REG32(&core_if->core_global_regs->gintsts, gintsts.d32);
    //USB_PRINT_TRACE0("dwc_otg_pcd_handle_ep_fetsusp_intr:""END");

    return 1;
}

/**
 * This funcion stalls EP0.
 */
void ep0_do_stall(dwc_otg_pcd_t *pcd, const int err_val)
{
    dwc_otg_pcd_ep_t *ep0 = &pcd->ep0;
    usb_device_request_t *ctrl = &pcd->setup_pkt->req;
    USB_PRINT_WARN3("ep0_do_stall:"" req %02x.%02x protocol STALL; err %d",
                    ctrl->bmRequestType, ctrl->bRequest, err_val);
    ep0->dwc_ep.is_in = 1;
    dwc_otg_ep_set_stall(GET_CORE_IF(pcd), &ep0->dwc_ep);
    ep0->dwc_ep.is_in = 0;
    dwc_otg_ep_set_stall(GET_CORE_IF(pcd), &ep0->dwc_ep);
    pcd->ep0.stopped = 1;
    pcd->ep0state = EP0_IDLE;
    ep0_out_start(GET_CORE_IF(pcd), pcd);
}

/**
 * This functions delegates the setup command to the gadget driver.
 */
void do_gadget_setup(dwc_otg_pcd_t *pcd,
                     usb_device_request_t *ctrl)
{
    int ret = 0;
    if (pcd->fops && pcd->fops->setup)
    {
        DWC_SPINUNLOCK(pcd->lock);
        ret = pcd->fops->setup(pcd, (uint8_t *) ctrl);  // ==> composite_setup()
        DWC_SPINLOCK(pcd->lock);
        //USB_PRINT_TRACE1("do_gadget_setup:"" status %d", ret);

        if (ret < 0)
        {
            ep0_do_stall(pcd, ret);
        }
    }
    /** @todo This is a g_file_storage gadget driver specific
     * workaround: a DELAYED_STATUS result from the fsg_setup
     * routine will result in the gadget queueing a EP0 IN status
     * phase for a two-stage control transfer. Exactly the same as
     * a SET_CONFIGURATION/SET_INTERFACE except that this is a class
     * specific request.  Need a generic way to know when the gadget
     * driver will queue the status phase. Can we assume when we
     * call the gadget driver setup() function that it will always
     * queue and require the following flag? Need to look into
     * this.
     */

    if (ret == 256 + 999)
    {
        pcd->request_config = 1;
    }
}

#ifdef DWC_UTE_CFI
/**
 * This functions delegates the CFI setup commands to the gadget driver.
 * This function will return a negative value to indicate a failure.
 */
int cfi_gadget_setup(dwc_otg_pcd_t *pcd,
                     struct cfi_usb_ctrlrequest *ctrl_req)
{
    int ret = 0;

    if (pcd->fops && pcd->fops->cfi_setup)
    {
        DWC_SPINUNLOCK(pcd->lock);
        ret = pcd->fops->cfi_setup(pcd, ctrl_req);
        DWC_SPINLOCK(pcd->lock);
        if (ret < 0)
        {
            ep0_do_stall(pcd, ret);
            return ret;
        }
    }

    return ret;
}
#endif

/**
 * This function starts the Zero-Length Packet for the IN status phase
 * of a 2 stage control transfer.
 */
void do_setup_in_status_phase(dwc_otg_pcd_t *pcd)
{
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_EO0);

    dwc_otg_pcd_ep_t *ep0 = &pcd->ep0;
    uint32_t s = 0;
    if (pcd->ep0state == EP0_STALL)
    {
        USB_PRINT_WARN0("do_setup_in_status_phase:"" EP0 STALL");
        return;
    }

    pcd->ep0state = EP0_IN_STATUS_PHASE;
    /* Prepare for more SETUP Packets */
    if (dbg)
    {
        USB_PRINT_TRACE0("do_setup_in_status_phase:"" EP0 IN ZLP");
    }
//    if ((GET_CORE_IF(pcd)->snpsid >= OTG_CORE_REV_3_00a)
//        && (pcd->core_if->dma_desc_enable)
//        && (ep0->dwc_ep.xfer_count < ep0->dwc_ep.total_len))
//    {
//        USB_PRINT_TRACE0("do_setup_in_status_phase:"
//                         " Data terminated wait next packet in out_desc_addr");
//        pcd->data_terminated = 1;
//    }
    ep0->dwc_ep.xfer_len = 0;
    ep0->dwc_ep.xfer_count = 0;
    ep0->dwc_ep.is_in = 1;
    ep0->dwc_ep.dma_addr = pcd->setup_pkt_dma_handle;
    s = os_lock();
    dwc_otg_ep0_start_transfer(GET_CORE_IF(pcd), &ep0->dwc_ep);
    /* Prepare for more SETUP Packets */
    ep0_out_start(GET_CORE_IF(pcd), pcd);
    pcd->ep0state = EP0_IDLE;
    os_unlock(s);
    /* Prepare for more SETUP Packets */
    //ep0_out_start(GET_CORE_IF(pcd), pcd);
}

/**
 * This function starts the Zero-Length Packet for the OUT status phase
 * of a 2 stage control transfer.
 */
void do_setup_out_status_phase(dwc_otg_pcd_t *pcd)
{
    dwc_otg_pcd_ep_t *ep0 = &pcd->ep0;
#if !DMA_DESC_ENABLE
    doepint_data_t doepint;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_OUT_STS);
    //USB_PRINT_TRACE0("do_setup_out_status_phase:"" ++");
    doepint.d32 = DWC_READ_REG32(&pcd->core_if->dev_if->out_ep_regs[0]->doepint);
#endif
    if (pcd->ep0state == EP0_STALL)
    {
        USB_PRINT_WARN0("do_setup_out_status_phase:"" EP0 STALLED");
        return;
    }
    pcd->ep0state = EP0_OUT_STATUS_PHASE;

    //USB_PRINT_INFO0("do_setup_out_status_phase:"" EP0 OUT ZLP");
    ep0->dwc_ep.xfer_len = 0;
    ep0->dwc_ep.xfer_count = 0;
    ep0->dwc_ep.is_in = 0;
    ep0->dwc_ep.dma_addr = pcd->setup_pkt_dma_handle;
    /* If there is xfercomplete on EP0 OUT do not start OUT Status stage.
     * xfercomplete means that ZLP was already received as EP0 OUT is enabled
     * during IN Data stage
     */
#if !DMA_DESC_ENABLE
    if ((doepint.b.xfercompl == 1) && (pcd->core_if->snpsid >= OTG_CORE_REV_3_00a)
        && (pcd->core_if->dma_enable == 1) && (pcd->core_if->dma_desc_enable == 0))
    {
        if (dbg)
        {
            USB_PRINT_TRACE0("do_setup_out_status_phase(for 2 stage control transfer):"" Status stage already completed - "
                             "xfercomplete means that ZLP was already received as EP0 OUT is "
                             "enabled during IN Data stage");
        }
        return;
    }
#endif
    dwc_otg_ep0_start_transfer(GET_CORE_IF(pcd), &ep0->dwc_ep);
#if !DMA_DESC_ENABLE
    /* Prepare for more SETUP Packets */
    if (GET_CORE_IF(pcd)->dma_enable == 0)
    {
        ep0_out_start(GET_CORE_IF(pcd), pcd);
    }
#endif
    //USB_PRINT_TRACE0("do_setup_out_status_phase:"" END");
}

/**
 * Clear the EP halt (STALL) and if pending requests start the
 * transfer.
 */
void pcd_clear_halt(dwc_otg_pcd_t *pcd, dwc_otg_pcd_ep_t *ep)
{
    USB_PRINT_WARN0("pcd_clear_halt:"" ++");

    if (ep->dwc_ep.stall_clear_flag)
    {
        /* Start Control Status Phase */
        do_setup_in_status_phase(pcd);
        return;
    }

    dwc_otg_ep_clear_stall(GET_CORE_IF(pcd), &ep->dwc_ep);

    /* Reactive the EP */
    dwc_otg_ep_activate(GET_CORE_IF(pcd), &ep->dwc_ep);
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
    /* Start Control Status Phase */
    do_setup_in_status_phase(pcd);
    //USB_PRINT_TRACE0("pcd_clear_halt:"" END");
}

/**
 * This function is called when the SET_FEATURE TEST_MODE Setup packet
 * is sent from the host.  The Device Control register is written with
 * the Test Mode bits set to the specified Test Mode.  This is done as
 * a tasklet so that the "Status" phase of the control transfer
 * completes before transmitting the TEST packets.
 *
 * @todo This has not been tested since the tasklet struct was put
 * into the PCD struct!
 *
 */
// test mode commnad is for usb2
void do_test_mode(void *data)
{
    dctl_data_t dctl;
    dwc_otg_pcd_t *pcd = (dwc_otg_pcd_t *) data;
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    int test_mode = pcd->test_mode;

    dctl.d32 = DWC_READ_REG32(&core_if->dev_if->dev_global_regs->dctl);
    switch (test_mode)
    {
    case 1:     // TEST_J
        dctl.b.tstctl = 1;
        break;

    case 2:     // TEST_K
        dctl.b.tstctl = 2;
        break;

    case 3:     // TEST_SE0_NAK
        dctl.b.tstctl = 3;
        break;

    case 4:     // TEST_PACKET
        dctl.b.tstctl = 4;
        break;

    case 5:     // TEST_FORCE_ENABLE
        dctl.b.tstctl = 5;
        break;
    }
    USB_PRINT_INFO1("do_test_mode:"" test mode = %d", test_mode);
    core_if->test_mode = test_mode;
    DWC_WRITE_REG32(&core_if->dev_if->dev_global_regs->dctl, dctl.d32);
}
/**
 * This function process the GET_STATUS Setup Commands.
 */
void do_get_status(dwc_otg_pcd_t *pcd)
{
    usb_device_request_t ctrl = pcd->setup_pkt->req;
    dwc_otg_pcd_ep_t *ep;
    dwc_otg_pcd_ep_t *ep0 = &pcd->ep0;
    uint16_t *status = pcd->status_buf;
    //dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
#ifdef DEBUG_EP0
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_EO0);
    if (dbg)
    {
        USB_PRINT_TRACE5("do_get_status:"" GET_STATUS:%02x.%02x v%04x i%04x l%04x",
                         ctrl.bmRequestType, ctrl.bRequest,
                         UGETW(ctrl.wValue), UGETW(ctrl.wIndex),
                         UGETW(ctrl.wLength));
    }

#endif

    switch (UT_GET_RECIPIENT(ctrl.bmRequestType))
    {
    case UT_DEVICE:
        {
            *status = 0x1;  /* Self powered */
            *status |= pcd->remote_wakeup_enable << 1;
            break;
        }
    case UT_INTERFACE:
        *status = 0;
        break;

    case UT_ENDPOINT:
        ep = get_ep_by_addr(pcd, UGETW(ctrl.wIndex));
        if (ep == 0 || UGETW(ctrl.wLength) > 2)
        {
            ep0_do_stall(pcd, -DWC_E_NOT_SUPPORTED);
            return;
        }
        /** @todo check for EP stall */
        *status = ep->stopped;
        break;
    }
    pcd->ep0_pending = 1;
    ep0->dwc_ep.start_xfer_buff = (uint8_t *) status;
    ep0->dwc_ep.xfer_buff = (uint8_t *) status;
    ep0->dwc_ep.dma_addr = pcd->status_buf_dma_handle;
    ep0->dwc_ep.xfer_len = 2;
    ep0->dwc_ep.xfer_count = 0;
    ep0->dwc_ep.total_len = ep0->dwc_ep.xfer_len;
    dwc_otg_ep0_start_transfer(GET_CORE_IF(pcd), &ep0->dwc_ep);
}

/**
 * This function process the SET_FEATURE Setup Commands.
 */
void do_set_feature(dwc_otg_pcd_t *pcd)
{
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    usb_device_request_t ctrl = pcd->setup_pkt->req;
    dwc_otg_pcd_ep_t *ep = 0;

    USB_PRINT_INFO5("do_set_feature: SET_FEATURE:%02x.%02x v%04x i%04x l%04x",
                    ctrl.bmRequestType, ctrl.bRequest,
                    UGETW(ctrl.wValue), UGETW(ctrl.wIndex),
                    UGETW(ctrl.wLength));



    switch (UT_GET_RECIPIENT(ctrl.bmRequestType))
    {
    case UT_DEVICE:
        switch (UGETW(ctrl.wValue))
        {
        case UF_DEVICE_REMOTE_WAKEUP:
            pcd->remote_wakeup_enable = 1;
            break;


        case UF_TEST_MODE:
            /* Setup the Test Mode tasklet to do the Test
             * Packet generation after the SETUP Status
             * phase has completed. */

            /** @todo This has not been tested since the
             * tasklet struct was put into the PCD
             * struct! */
            pcd->test_mode = UGETW(ctrl.wIndex) >> 8;
            //DWC_TASK_SCHEDULE(pcd->test_mode_tasklet);
#ifndef _FIX_USB20_TESTMODE_CMD_
            do_test_mode((void *)pcd);
#else
//            extern int do_test_mode_cmd_already_done_and_do_it;
//            do_test_mode_cmd_already_done_and_do_it = 1;
#endif
            break;

        default:
            ep0_do_stall(pcd, -DWC_E_NOT_SUPPORTED);
            return;

        }
        do_setup_in_status_phase(pcd);
        break;

    case UT_INTERFACE:
        do_gadget_setup(pcd, &ctrl);
        break;

    case UT_ENDPOINT:
        if (UGETW(ctrl.wValue) == UF_ENDPOINT_HALT)
        {
            ep = get_ep_by_addr(pcd, UGETW(ctrl.wIndex));
            if (ep == 0)
            {
                ep0_do_stall(pcd, -DWC_E_NOT_SUPPORTED);
                return;
            }
            ep->stopped = 1;
            dwc_otg_ep_set_stall(core_if, &ep->dwc_ep);
        }
        do_setup_in_status_phase(pcd);
        break;
    }
}

/**
 * This function process the CLEAR_FEATURE Setup Commands.
 */
void do_clear_feature(dwc_otg_pcd_t *pcd)
{
    usb_device_request_t ctrl = pcd->setup_pkt->req;
    dwc_otg_pcd_ep_t *ep = 0;

    USB_PRINT_INFO5("do_clear_feature:""CLEAR_FEATURE:%02x.%02x v%04x i%04x l%04x",
                    ctrl.bmRequestType, ctrl.bRequest,
                    UGETW(ctrl.wValue), UGETW(ctrl.wIndex),
                    UGETW(ctrl.wLength));


    switch (UT_GET_RECIPIENT(ctrl.bmRequestType))
    {
    case UT_DEVICE:
        switch (UGETW(ctrl.wValue))
        {
        case UF_DEVICE_REMOTE_WAKEUP:
            pcd->remote_wakeup_enable = 0;
            break;
        case UF_TEST_MODE:
            /** @todo Add CLEAR_FEATURE for TEST modes. */
            break;
        default:
            ep0_do_stall(pcd, -DWC_E_NOT_SUPPORTED);
            return;
        }
        do_setup_in_status_phase(pcd);
        break;

    case UT_ENDPOINT:
        ep = get_ep_by_addr(pcd, UGETW(ctrl.wIndex));
        if (ep == 0)
        {
            ep0_do_stall(pcd, -DWC_E_NOT_SUPPORTED);
            return;
        }

        pcd_clear_halt(pcd, ep);

        break;
    }
}

/**
 * This function process the SET_ADDRESS Setup Commands.
 */
void do_set_address(dwc_otg_pcd_t *pcd)
{
    dwc_otg_dev_if_t *dev_if = GET_CORE_IF(pcd)->dev_if;
    usb_device_request_t ctrl = pcd->setup_pkt->req;

    if (ctrl.bmRequestType == UT_DEVICE)
    {
        dcfg_data_t dcfg = {.d32 = 0 };

#ifdef DEBUG_EP0
        DWC_DEBUGPL(DBG_PCDV, "SET_ADDRESS:%d", ctrl.wValue);
#endif
        dcfg.b.devaddr = UGETW(ctrl.wValue);
        DWC_MODIFY_REG32(&dev_if->dev_global_regs->dcfg, 0, dcfg.d32);
        do_setup_in_status_phase(pcd);
    }
}

/**
 *  This function processes SETUP commands. In Linux, the USB Command
 *  processing is done in two places - the first being the PCD and the
 *  second in the Gadget Driver (for example, the File-Backed Storage
 *  Gadget Driver).
 *
 * <table>
 * <tr><td>Command  </td><td>Driver </td><td>Description</td></tr>
 *
 * <tr><td>GET_STATUS </td><td>PCD </td><td>Command is processed as
 * defined in chapter 9 of the USB 2.0 Specification chapter 9
 * </td></tr>
 *
 * <tr><td>CLEAR_FEATURE </td><td>PCD </td><td>The Device and Endpoint
 * requests are the ENDPOINT_HALT feature is procesed, all others the
 * interface requests are ignored.</td></tr>
 *
 * <tr><td>SET_FEATURE </td><td>PCD </td><td>The Device and Endpoint
 * requests are processed by the PCD.  Interface requests are passed
 * to the Gadget Driver.</td></tr>
 *
 * <tr><td>SET_ADDRESS </td><td>PCD </td><td>Program the DCFG reg,
 * with device address received </td></tr>
 *
 * <tr><td>GET_DESCRIPTOR </td><td>Gadget Driver </td><td>Return the
 * requested descriptor</td></tr>
 *
 * <tr><td>SET_DESCRIPTOR </td><td>Gadget Driver </td><td>Optional -
 * not implemented by any of the existing Gadget Drivers.</td></tr>
 *
 * <tr><td>SET_CONFIGURATION </td><td>Gadget Driver </td><td>Disable
 * all EPs and enable EPs for new configuration.</td></tr>
 *
 * <tr><td>GET_CONFIGURATION </td><td>Gadget Driver </td><td>Return
 * the current configuration</td></tr>
 *
 * <tr><td>SET_INTERFACE </td><td>Gadget Driver </td><td>Disable all
 * EPs and enable EPs for new configuration.</td></tr>
 *
 * <tr><td>GET_INTERFACE </td><td>Gadget Driver </td><td>Return the
 * current interface.</td></tr>
 *
 * <tr><td>SYNC_FRAME </td><td>PCD </td><td>Display debug
 * message.</td></tr>
 * </table>
 *
 * When the SETUP Phase Done interrupt occurs, the PCD SETUP commands are
 * processed by pcd_setup. Calling the Function Driver's setup function from
 * pcd_setup processes the gadget SETUP commands.
 */
void pcd_setup(dwc_otg_pcd_t *pcd)
{
    usb_device_request_t ctrl = pcd->setup_pkt->req;
    dwc_otg_pcd_ep_t *ep0 = &pcd->ep0;
#if !DMA_DESC_ENABLE
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    if ((core_if->snpsid >= OTG_CORE_REV_3_00a)
        && (core_if->dma_enable == 1) && (core_if->dma_desc_enable == 0))
    {
        /* if (doeptsize0.b.supcnt == 3 && ep0->dwc_ep.stp_rollover == 0)
         * {
         *     USB_PRINT_ERROR0("pcd_setup:"" Setup packet count was not updated by the core");
         *     return;
         * }
         */
        /* TODO: It's different if supcnt is set to 3 at the beginning of
         * transfer start
         */
        ctrl = (pcd->setup_pkt)->req;
        /* ctrl = (pcd->setup_pkt +
         *         (3 - doeptsize0.b.supcnt - 1 +
         *          ep0->dwc_ep.stp_rollover))->req;
         */
    }
#endif
#ifdef DEBUG_EP0
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_PCD);
    if (dbg)
    {
        USB_PRINT_TRACE5("pcd_setup:"" SETUP %02x.%02x v%04x i%04x l%04x",
                         ctrl.bmRequestType, ctrl.bRequest,
                         UGETW(ctrl.wValue), UGETW(ctrl.wIndex),
                         UGETW(ctrl.wLength));
    }
#endif
    USB_PRINT_TRACE5("pcd_setup:"" SETUP %02x.%02x v%04x i%04x l%04x",
                     ctrl.bmRequestType, ctrl.bRequest,
                     UGETW(ctrl.wValue), UGETW(ctrl.wIndex),
                     UGETW(ctrl.wLength));
    /* Clean up the request queue */
    dwc_otg_request_nuke(ep0);
    ep0->stopped = 0;

    if (ctrl.bmRequestType & UE_DIR_IN)
    {
        ep0->dwc_ep.is_in = 1;
        pcd->ep0state = EP0_IN_DATA_PHASE;
        //USB_PRINT_TRACE0("pcd_setup:"" change pcd->ep0state to EP0_IN_DATA_PHASE");
    }
    else
    {
        ep0->dwc_ep.is_in = 0;
        pcd->ep0state = EP0_OUT_DATA_PHASE;
        //USB_PRINT_TRACE0("pcd_setup:"" change pcd->ep0state to EP0_OUT_DATA_PHASE");

    }

    if (UGETW(ctrl.wLength) == 0)
    {
        ep0->dwc_ep.is_in = 1;
        pcd->ep0state = EP0_IN_STATUS_PHASE;
        //USB_PRINT_TRACE0("pcd_setup:"" change pcd->ep0state to EP0_IN_STATUS_PHASE");
    }
    else
    {

    }

    if (pcd->fops && pcd->fops->setup)
    {
        DWC_SPINUNLOCK(pcd->lock);
        pcd->fops->setup(pcd, (uint8_t *) &ctrl);  // ==> composite_setup()
        DWC_SPINLOCK(pcd->lock);
        //USB_PRINT_TRACE1("do_gadget_setup:"" status %d", ret);
    }
#if 0
    if (UT_GET_TYPE(ctrl.bmRequestType) != UT_STANDARD)
    {
        USB_PRINT_INFO0("pcd_setup:""USB CLASS or VENDOR Command");

        /* handle non-standard (class/vendor) requests in the gadget driver */
        do_gadget_setup(pcd, &ctrl);

        return;
    }

    /** @todo NGS: Handle bad setup packet? */

    ///////////////////////////////////////////
    //// --- Standard Request handling --- ////
    //USB_PRINT_INFO1("pcd_setup:"" USB standard Command %d", ctrl.bRequest);
    switch (ctrl.bRequest)
    {
    case UR_GET_STATUS:// 0
//        USB_PRINT_INFO0("pcd_setup:"" UR_GET_STATUS");
        do_get_status(pcd);
        break;

    case UR_CLEAR_FEATURE:// 1
//        USB_PRINT_INFO0("pcd_setup:"" UR_CLEAR_FEATURE");
        do_clear_feature(pcd);
        break;

    case UR_SET_FEATURE: // 3
//        USB_PRINT_INFO0("pcd_setup:"" UR_SET_FEATURE");
        do_set_feature(pcd);
        break;

    case UR_SET_ADDRESS: //5
//        USB_PRINT_INFO0("pcd_setup:"" UR_SET_ADDRESS");
        do_set_address(pcd);
        break;

    case UR_SET_INTERFACE:// b
//        USB_PRINT_INFO0("pcd_setup:"" UR_SET_INTERFACE,UR_SET_CONFIG");
        do_gadget_setup(pcd, &ctrl);
        break;
    case UR_SET_CONFIG: //9
//        USB_PRINT_INFO0("pcd_setup:"" UR_SET_INTERFACE,UR_SET_CONFIG");
        do_gadget_setup(pcd, &ctrl);
        break;

    case UR_SYNCH_FRAME: // c
//        USB_PRINT_INFO0("pcd_setup:"" UR_SYNCH_FRAME");
        do_gadget_setup(pcd, &ctrl);
        break;

    default:
        //USB_PRINT_INFO1("pcd_setup:"" bRequest = %d", ctrl.bRequest);
        /* Call the Gadget Driver's setup functions */
        do_gadget_setup(pcd, &ctrl);
        break;
    }
#endif
#ifdef  _FIX_USB20_TESTMODE_CMD_
//    PUSB_OTG_DRV_ADP pUsbOtgDrvAdp = &g_usb_otg_drv_adp;
//    extern int do_test_mode_cmd_already_done_and_do_it;
//    if (do_test_mode_cmd_already_done_and_do_it == 1)
//    {
//        os_task_resume(pUsbOtgDrvAdp->OTGTestModeTask);
//    }
#endif
}

/**
 * This function completes the ep0 control transfer.
 */
int32_t ep0_complete_request(dwc_otg_pcd_ep_t *ep)
{
    dwc_otg_core_if_t *core_if = GET_CORE_IF(ep->pcd);
    dwc_otg_dev_if_t *dev_if = core_if->dev_if;
    dwc_otg_dev_in_ep_regs_t *in_ep_regs =
        dev_if->in_ep_regs[ep->dwc_ep.num];
#ifdef DEBUG_EP0
    dwc_otg_dev_out_ep_regs_t *out_ep_regs =
        dev_if->out_ep_regs[ep->dwc_ep.num];
#endif
    deptsiz0_data_t deptsiz;
    dev_dma_desc_sts_t desc_sts = {.d32 = 0 };
    dwc_otg_pcd_request_t *req = ep->cur_req;
    dwc_otg_pcd_t *pcd = ep->pcd;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_EO0);

    //USB_PRINT_TRACE1("ep0_complete_request:"" ++ ep0 pending %d",
    //                 pcd->ep0_pending);
#ifdef DWC_UTE_CFI
    struct cfi_usb_ctrlrequest *ctrlreq;
    int retval = -DWC_E_NOT_SUPPORTED;
#endif

    if (pcd->ep0_pending)
    {
        if (ep->dwc_ep.is_in)
        {
            do_setup_out_status_phase(pcd);
        }
        else
        {
            do_setup_in_status_phase(pcd);
        }
        pcd->ep0_pending = 0;
        return 1;
    }

    if (req == NULL)
    {
        USB_PRINT_INFO0("ep0_complete_request:"" no pending req in ep queue, exit");
        return 0;
    }

    if (ep->dwc_ep.is_in)
    {
        //USB_PRINT_TRACE1("ep0_complete_request:"" IN: ep0 state %d", pcd->ep0state);
        deptsiz.d32 = DWC_READ_REG32(&in_ep_regs->dieptsiz);
        if (core_if->dma_desc_enable != 0)
        {
            desc_sts = dev_if->in_desc_addr->status;
        }
#ifdef DEBUG_EP0
        if (dbg)
        {
            USB_PRINT_TRACE4("ep0_complete_request:"" IN: ep%d, xfer len=%d, xfersize=%d pktcnt=%d",
                             ep->dwc_ep.num, ep->dwc_ep.xfer_len,
                             deptsiz.b.xfersize, deptsiz.b.pktcnt);
        }
#endif

        if (((core_if->dma_desc_enable == 0)
             && (deptsiz.b.xfersize == 0))
            || ((core_if->dma_desc_enable != 0)
                && (desc_sts.b.bytes == 0)))
        {
            req->urb.actual = ep->dwc_ep.xfer_count;
            /* Is a Zero Len Packet needed? */
            if (req->urb.zlp)
            {
#ifdef DEBUG_EP0
                if (dbg)
                {

                    USB_PRINT_TRACE0("ep0_complete_request:"" Setup Rx ZLP");
                }

#endif
                req->urb.zlp = 0;
            }
            do_setup_out_status_phase(pcd);
        }
    }
    else
    {
        /* ep0-OUT */
        //USB_PRINT_TRACE1("ep0_complete_request:"" OUT: ep0 state %d", pcd->ep0state);
#ifdef DEBUG_EP0
        deptsiz.d32 = DWC_READ_REG32(&out_ep_regs->doeptsiz);
        if (dbg)
        {

            USB_PRINT_TRACE4("ep0_complete_request:"" OUT: ep%d, xfer len=%d, xfersize=%d, pktcnt=%d",
                             ep->dwc_ep.num, ep->dwc_ep.xfer_len,
                             deptsiz.b.xfersize, deptsiz.b.pktcnt);
        }
#endif
        req->urb.actual = ep->dwc_ep.xfer_count;
        /* Is a Zero Len Packet needed? */
        if (req->urb.zlp)
        {
#ifdef DEBUG_EP0
            if (dbg)
            {

                USB_PRINT_TRACE0("ep0_complete_request:"" Setup Tx ZLP");
            }
#endif
            req->urb.zlp = 0;
        }

        /* For older cores do setup in status phase in Slave/BDMA modes,
        * starting from 3.00 do that only in slave, and for DMA modes
        * just re-enable ep 0 OUT here*/
#if !DMA_DESC_ENABLE
        if (core_if->dma_enable == 0
            || (core_if->dma_desc_enable == 0
                && core_if->snpsid <= OTG_CORE_REV_2_94a))
        {

        }
        else if (core_if->snpsid >= OTG_CORE_REV_3_00a)
#endif
        {
            //            USB_PRINT_TRACE0("ep0_complete_request:"
            //                             " Enable out ep before in status phase");
            do_setup_in_status_phase(pcd);
            // ep0_out_start(core_if, pcd);
            // pcd->ep0state = EP0_IDLE;
        }
    }

    /* Complete the request */

    if (dbg)
    {
        USB_PRINT_TRACE0("ep0_complete_request:"
                         " is_last is TRUE and Complete the request");
    }

    dwc_otg_request_done(ep, req, 0);

    ep->dwc_ep.start_xfer_buff = 0;
    ep->dwc_ep.xfer_buff = 0;
    ep->dwc_ep.xfer_len = 0;
    return 1;

}

#ifdef DWC_UTE_CFI
/**
 * This function calculates traverses all the CFI DMA descriptors and
 * and accumulates the bytes that are left to be transfered.
 *
 * @return The total bytes left to transfered, or a negative value as failure
 */
int cfi_calc_desc_residue(dwc_otg_pcd_ep_t *ep)
{
    int32_t ret = 0;
    int i;
    struct dwc_otg_dma_desc *ddesc = NULL;
    struct cfi_ep *cfiep;

    /* See if the pcd_ep has its respective cfi_ep mapped */
    cfiep = get_cfi_ep_by_pcd_ep(ep->pcd->cfi, ep);
    if (!cfiep)
    {
        CFI_INFO("cfi_calc_desc_residue: Failed to find ep");
        return -1;
    }

    ddesc = ep->dwc_ep.descs;

    for (i = 0; (i < cfiep->desc_count) && (i < MAX_DMA_DESCS_PER_EP); i++)
    {

#if defined(PRINT_CFI_DMA_DESCS)
        print_desc(ddesc, ep->ep.name, i);
#endif
        ret += ddesc->status.b.bytes;
        ddesc++;
    }

    if (ret)
    {
        CFI_INFO("!!!!!!!!!! WARNING (cfi_calc_desc_residue) - residue=%d", ret);
    }

    return ret;
}
#endif

/**
 * This function completes the request for the EP. If there are
 * additional requests for the EP in the queue they will be started.
 */
USB_USER_SPEC_SECTION
void complete_ep(dwc_otg_pcd_ep_t *ep)
{
    dwc_otg_core_if_t *core_if = GET_CORE_IF(ep->pcd);
    dwc_otg_dev_if_t *dev_if = core_if->dev_if;
    dwc_ep_t *dwc_ep = &ep->dwc_ep;
#if !DMA_DESC_ENABLE
    dwc_otg_dev_in_ep_regs_t *in_ep_regs =
        dev_if->in_ep_regs[dwc_ep->num];
#endif
    deptsiz_data_t deptsiz = { 0 };
    dev_dma_desc_sts_t desc_sts = { 0 };
    dwc_otg_dev_dma_desc_t *dma_desc;
    int i;
    dwc_otg_pcd_request_t *req = ep->cur_req;
    uint32_t byte_count = 0;
    int is_last = 0;

    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_PCD_INTR);
    //USB_PRINT_TRACE2("complete_ep:"" ep%d, DIR = %d",
    //                 ep->dwc_ep.num, ep->dwc_ep.is_in);

    if (req == NULL)
    {
        USB_PRINT_ERROR0("complete_ep, cur_req is NULL");
        return;
    }
    /* Get any pending requests */

    if (dwc_ep->is_in)
    {
        // IN
        if (core_if->dma_enable)
        {
#if !DMA_DESC_ENABLE
            if (core_if->dma_desc_enable == 0)
            {
                deptsiz.d32 = DWC_READ_REG32(&in_ep_regs->dieptsiz);
                if (deptsiz.b.xfersize == 0
                    && deptsiz.b.pktcnt == 0)
                {
                    byte_count =
                        ep->dwc_ep.xfer_len -
                        ep->dwc_ep.xfer_count;

                    ep->dwc_ep.xfer_buff += byte_count;
                    ep->dwc_ep.dma_addr += byte_count;
                    ep->dwc_ep.xfer_count += byte_count;
                    if (dbg)
                    {
                        USB_PRINT_TRACE5("complete_ep:"
                                         " EP%d DIR = %d, len=%d,  xfersize=%d, pktcnt=%d",
                                         ep->dwc_ep.num,
                                         (ep->dwc_ep.is_in),
                                         ep->dwc_ep.xfer_len,
                                         deptsiz.b.xfersize,
                                         deptsiz.b.pktcnt);
                    }

                    if (ep->dwc_ep.xfer_len < ep->dwc_ep.total_len)
                    {
                        dwc_otg_ep_start_transfer(core_if, &ep->dwc_ep);
                    }
                    else if (ep->dwc_ep.sent_zlp)
                    {
                        /*
                         * This fragment of code should initiate 0
                         * length transfer in case if it is queued
                         * a transfer with size divisible to EPs max
                         * packet size and with usb_request zero field
                         * is set, which means that after data is transfered,
                         * it is also should be transfered
                         * a 0 length packet at the end. For Slave and
                         * Buffer DMA modes in this case SW has
                         * to initiate 2 transfers one with transfer size,
                         * and the second with 0 size. For Descriptor
                         * DMA mode SW is able to initiate a transfer,
                         * which will handle all the packets including
                         * the last  0 length.
                         */
                        ep->dwc_ep.sent_zlp = 0;
                        dwc_otg_ep_start_zl_transfer(core_if, &ep->dwc_ep);
                    }
                    else
                    {
                        is_last = 1;
                    }
                }
                else
                {
                    if (ep->dwc_ep.type == DWC_OTG_EP_TYPE_ISOC)
                    {
                        req->actual = 0;
                        dwc_otg_request_done(ep, req, 0);

                        ep->dwc_ep.start_xfer_buff = 0;
                        ep->dwc_ep.xfer_buff = 0;
                        ep->dwc_ep.xfer_len = 0;

                        /* If there is a request in the queue start it. */
                        start_next_request(ep);
                    }
                    else
                    {
                        //USB_PRINT_WARN4("complete_ep:"
                        //                " Incomplete transfer (EP%d - %d [siz=%d pkt=%d])",
                        //                ep->dwc_ep.num,
                        //                ep->dwc_ep.is_in,
                        //                deptsiz.b.xfersize,
                        //                deptsiz.b.pktcnt);
                    }


                }
            }
            else
#endif
            {

                dma_desc = dwc_ep->desc_addr;
                byte_count = 0;
                dwc_ep->sent_zlp = 0;

#ifdef DWC_UTE_CFI
                CFI_INFO("complete_ep: BUFFER_MODE=%d",
                         ep->dwc_ep.buff_mode);
                if (ep->dwc_ep.buff_mode != BM_STANDARD)
                {
                    int residue;

                    residue = cfi_calc_desc_residue(ep);
                    if (residue < 0)
                    {
                        return;
                    }

                    byte_count = residue;
                }
                else
                {
#endif
                    for (i = 0; i < dwc_ep->desc_cnt;
                         ++i)
                    {
                        desc_sts = dma_desc->status;
                        byte_count += desc_sts.b.bytes;
                        dma_desc++;
                    }
#ifdef DWC_UTE_CFI
                }
#endif
                if (byte_count == 0)
                {
                    dwc_ep->xfer_count = dwc_ep->total_len;
                    is_last = 1;
                }
                else
                {
                    USB_PRINT_WARN0("complete_ep:"" Incomplete transfer");
                }
            }
        }
        else
        {

        }
    }
    else
    {
        // out
        //USB_PRINT_TRACE0("complete_ep:"" Out request");

        dwc_otg_dev_out_ep_regs_t *out_ep_regs = dev_if->out_ep_regs[dwc_ep->num];
        desc_sts.d32 = 0;
        if (core_if->dma_enable)
        {
            //USB_PRINT_TRACE0("complete_ep:"" dma_enable");
            if (core_if->dma_desc_enable)
            {
                //USB_PRINT_TRACE0("complete_ep:"" DMA descriptor is enabled");
                dma_desc = dwc_ep->desc_addr;
                byte_count = 0;
                dwc_ep->sent_zlp = 0;

#ifdef DWC_UTE_CFI
                CFI_INFO("complete_ep: BUFFER_MODE=%d", ep->dwc_ep.buff_mode);
                if (ep->dwc_ep.buff_mode != BM_STANDARD)
                {
                    int residue;
                    residue = cfi_calc_desc_residue(ep);
                    if (residue < 0)
                    {
                        return;
                    }
                    byte_count = residue;
                }
                else
                {
#endif

                    for (i = 0; i < dwc_ep->desc_cnt; ++i)
                    {
                        desc_sts = dma_desc->status;
                        if (dwc_ep->type == DWC_OTG_EP_TYPE_INTR && (dwc_ep->maxpacket % 4))
                        {
                            if (desc_sts.b.sp)
                            {
                                byte_count += (desc_sts.b.bytes - (4 - (dwc_ep->maxpacket & 0x3)));
                            }
                        }
                        else
                        {
                            byte_count += desc_sts.b.bytes;
                        }
                        dma_desc++;
                    }
//                    if (dbg)
//                    {
//                        USB_PRINT_TRACE1("complete_ep:"" dma data count %d", byte_count);
//                    }
#ifdef DWC_UTE_CFI
                }
#endif
                /* Checking for interrupt Out transfers with not
                 * dword aligned mps sizes
                 */
                if (dwc_ep->type == DWC_OTG_EP_TYPE_INTR
                    && (dwc_ep->maxpacket % 4))
                {
                    dwc_ep->xfer_count = dwc_ep->total_len - byte_count;
//                    USB_PRINT_TRACE4("complete_ep:"" total_len %d, byte_count %d, xfer_len %d, maxpacket %d",
//                                     dwc_ep->total_len, byte_count, dwc_ep->xfer_len, dwc_ep->maxpacket);

                    if ((dwc_ep->xfer_len % dwc_ep->maxpacket)
                        && (dwc_ep->xfer_len / dwc_ep->maxpacket < MAX_DMA_DESC_CNT))
                        dwc_ep->xfer_len -=
                            (dwc_ep->desc_cnt -
                             1) * dwc_ep->maxpacket +
                            dwc_ep->xfer_len %
                            dwc_ep->maxpacket;
                    else
                        dwc_ep->xfer_len -=
                            dwc_ep->desc_cnt *
                            dwc_ep->maxpacket;
//                    USB_PRINT_TRACE3("complete_ep:"" xfer_len %d, desc_cnt %d, maxpacket %d",
//                                     dwc_ep->xfer_len, dwc_ep->desc_cnt, dwc_ep->maxpacket);

                    if (dwc_ep->xfer_len > 0)
                    {
                        dwc_otg_ep_start_transfer(core_if, dwc_ep);
                    }
                    else
                    {
                        is_last = 1;
                    }
                }
                else
                {
                    dwc_ep->xfer_count =
                        dwc_ep->total_len - byte_count +
                        ((4 - (dwc_ep->total_len & 0x3)) & 0x3);
                    is_last = 1;
                    if (dbg)
                    {
                        USB_PRINT_TRACE1("complete_ep:"" xfer count %d", dwc_ep->xfer_count);
                    }
                }
            }
#if !DMA_DESC_ENABLE
            else
            {
                //USB_PRINT_TRACE0("complete_ep:"" DMA descriptor is disabled");
                deptsiz.d32 = 0;
                deptsiz.d32 = DWC_READ_REG32(&out_ep_regs->doeptsiz);

                byte_count = (ep->dwc_ep.xfer_len -
                              ep->dwc_ep.xfer_count -
                              deptsiz.b.xfersize);
                ep->dwc_ep.xfer_buff += byte_count;/** pointer to the transfer buffer */
                ep->dwc_ep.dma_addr +=
                    byte_count;  /** Pointer to the beginning of the transfer buffer -- do not modify during transfer.*/
                ep->dwc_ep.xfer_count += byte_count; /** Number of bytes transferred. */
                //USB_PRINT_TRACE4("complete_ep:"
                //                 " xfer_count %d, xfer_len %d, total_len %d, sent_zlp %d",
                //                 ep->dwc_ep.xfer_count, ep->dwc_ep.xfer_len, ep->dwc_ep.total_len,
                //                 ep->dwc_ep.sent_zlp);

                /*      Check if the whole transfer was completed,
                 *      if no, setup transfer for next portion of data
                 */
                if (ep->dwc_ep.xfer_len < ep->dwc_ep.total_len)
                {
                    dwc_otg_ep_start_transfer(core_if, &ep->dwc_ep);
                }
                else if (ep->dwc_ep.sent_zlp)
                {
                    /*
                     * This fragment of code should initiate 0
                     * length trasfer in case if it is queued
                     * a trasfer with size divisible to EPs max
                     * packet size and with usb_request zero field
                     * is set, which means that after data is transfered,
                     * it is also should be transfered
                     * a 0 length packet at the end. For Slave and
                     * Buffer DMA modes in this case SW has
                     * to initiate 2 transfers one with transfer size,
                     * and the second with 0 size. For Desriptor
                     * DMA mode SW is able to initiate a transfer,
                     * which will handle all the packets including
                     * the last  0 legth.
                     */
                    ep->dwc_ep.sent_zlp = 0;
                    dwc_otg_ep_start_zl_transfer(core_if, &ep->dwc_ep);
                }
                else
                {
                    is_last = 1;
                }
            }
#endif
        }
        else
        {

        }
        if (dbg)
        {
            USB_PRINT_WARN7("complete_ep:"
                            " addr %p,EP%d-%d, xfer_len=%d, xfer_count=%d, xsize=%d pktcnt=%d",
                            &out_ep_regs->doeptsiz, dwc_ep->num,
                            dwc_ep->is_in,
                            dwc_ep->xfer_len, dwc_ep->xfer_count,
                            deptsiz.b.xfersize, deptsiz.b.pktcnt);
        }

    }

    /* Complete the request */
    if (is_last)
    {
        if (dbg)
        {
            USB_PRINT_TRACE0("complete_ep:"" Complete the request");
        }
#ifdef DWC_UTE_CFI
        if (ep->dwc_ep.buff_mode != BM_STANDARD)
        {
            req->actual = ep->dwc_ep.cfi_req_len - byte_count;
        }
        else
        {
#endif
            req->urb.actual = dwc_ep->xfer_count;
#ifdef DWC_UTE_CFI
        }
#endif
        dwc_ep->start_xfer_buff = 0;
        dwc_ep->xfer_buff = 0;
        dwc_ep->xfer_len = 0;
        dwc_otg_request_done(ep, req, 0);
    }
    //USB_PRINT_TRACE0("complete_ep:"" complete_ep(): END");
}

#ifdef DWC_EN_ISOC
/**
 * This function BNA interrupt for Isochronous EPs
 *
 */
//For non Scatter/Gather DMA mode, this bit is reserved.
// BNA interrupt is not generated for Isochronous channels.
void dwc_otg_pcd_handle_iso_bna(dwc_otg_pcd_ep_t *ep)
#ifdef _FIX_USB_OTG_BNA_
{
    dwc_ep_t *dwc_ep = &ep->dwc_ep;
    volatile uint32_t *addr;
    volatile uint32_t *dma_reg;
    depctl_data_t depctl = {.d32 = 0 };
    dwc_otg_pcd_t *pcd = ep->pcd;
    dwc_otg_dev_dma_desc_t *dma_desc;
    dev_dma_desc_sts_t sts = {.d32 = 0 };
    int i;

    sts.d32 = 0;
    if (dwc_ep->is_in)
    {
        dma_desc =
            dwc_ep->iso_desc_addr +
            dwc_ep->desc_cnt * dwc_ep->proc_buf_num;
        /* TODO: Currently there are only two groups of dma desc */
        for (i = 0; i < dwc_ep->desc_cnt; ++i, ++dma_desc)
        {
            sts.d32 = dma_desc->status.d32;
//            USB_PRINT_INFO3("dwc_otg_pcd_handle_iso_bna: %d, in idx %d, %08x",
//                            dwc_ep->proc_buf_num, i, sts.d32);
            sts.b_iso_in.bs = BS_HOST_READY;
            dma_desc->status.d32 = sts.d32;
        }
    }
    else
    {
        dma_desc = dwc_ep->iso_desc_addr;
        /* TODO: Currently there are only two groups of dma desc */
        for (i = 0; i < dwc_ep->desc_cnt * 2; ++i, ++dma_desc)
        {
            sts.d32 = dma_desc->status.d32;
            USB_PRINT_INFO2("dwc_otg_pcd_handle_iso_bna: out idx %d, %08x",
                            i, sts.d32);
            sts.b_iso_out.bs = BS_HOST_READY;
            dma_desc->status.d32 = sts.d32;
        }
    }

    if (dwc_ep->is_in == 0)
    {
        addr    = &GET_CORE_IF(pcd)->dev_if->out_ep_regs[dwc_ep->num]->doepctl;
        dma_reg = &GET_CORE_IF(pcd)->dev_if->out_ep_regs[dwc_ep->num]->doepdma;
        DWC_WRITE_REG32(dma_reg, (uint32_t)dwc_ep->iso_dma_desc_addr);
    }
    else
    {
        addr    = &GET_CORE_IF(pcd)->dev_if->in_ep_regs[dwc_ep->num]->diepctl;
        dma_reg = &GET_CORE_IF(pcd)->dev_if->in_ep_regs[dwc_ep->num]->diepdma;
        DWC_WRITE_REG32(dma_reg, (uint32_t)(dwc_ep->iso_desc_addr + dwc_ep->desc_cnt *
                                            dwc_ep->proc_buf_num));
    }

    /* FIXME: Seems that the diepdma/doepdma is cleared by hardware */
//    DWC_WRITE_REG32(dma_reg, (uint32_t)dwc_ep->iso_dma_desc_addr);
    depctl.b.cnak = 1;
    depctl.b.epena = 1;
    DWC_MODIFY_REG32(addr, depctl.d32, depctl.d32);
}
#else
{
//error flow
    dwc_ep_t *dwc_ep = &ep->dwc_ep;
    volatile uint32_t *addr;
    depctl_data_t depctl = {.d32 = 0 };
    dwc_otg_pcd_t *pcd = ep->pcd;
    dwc_otg_dev_dma_desc_t *dma_desc;
    int i;

    dma_desc =
        dwc_ep->iso_desc_addr + dwc_ep->desc_cnt * (dwc_ep->proc_buf_num);

    if (dwc_ep->is_in)
    {
        dev_dma_desc_sts_t sts = {.d32 = 0 };
        for (i = 0; i < dwc_ep->desc_cnt; ++i, ++dma_desc)
        {
            sts.d32 = dma_desc->status.d32;
            sts.b_iso_in.bs = BS_HOST_READY;
            dma_desc->status.d32 = sts.d32;
        }
    }
    else
    {
        dev_dma_desc_sts_t sts = {.d32 = 0 };
        for (i = 0; i < dwc_ep->desc_cnt; ++i, ++dma_desc)
        {
            sts.d32 = dma_desc->status.d32;
            sts.b_iso_out.bs = BS_HOST_READY;
            dma_desc->status.d32 = sts.d32;
        }
    }

    if (dwc_ep->is_in == 0)
    {
        addr =
            &GET_CORE_IF(pcd)->dev_if->out_ep_regs[dwc_ep->num]->doepctl;
    }
    else
    {
        addr =
            &GET_CORE_IF(pcd)->dev_if->in_ep_regs[dwc_ep->num]->diepctl;
    }
    depctl.b.epena = 1;
    DWC_MODIFY_REG32(addr, depctl.d32, depctl.d32);
}
#endif
//#endif

#if !DMA_DESC_ENABLE
/**
 * This function sets latest iso packet information(non-PTI mode)
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param ep The EP to start the transfer on.
 *
 */
RAM_TEXT_SECTION
void set_current_pkt_info(dwc_otg_core_if_t *core_if, dwc_ep_t *ep)
{
    deptsiz_data_t deptsiz = {.d32 = 0 };
    dma_addr_t dma_addr;
    uint32_t offset;

    if (ep->proc_buf_num)
    {
        dma_addr = ep->dma_addr1;
    }
    else
    {
        dma_addr = ep->dma_addr0;
    }

    if (ep->is_in)
    {
        deptsiz.d32 =
            DWC_READ_REG32(&core_if->dev_if->in_ep_regs[ep->num]->dieptsiz);
        offset = ep->data_per_frame;
    }
    else
    {
        deptsiz.d32 =
            DWC_READ_REG32(&core_if->dev_if->out_ep_regs[ep->num]->doeptsiz);
        offset =
            ep->data_per_frame +
            (0x4 & (0x4 - (ep->data_per_frame & 0x3)));
    }

    if (!deptsiz.b.xfersize)
    {
        ep->pkt_info[ep->cur_pkt].length = ep->data_per_frame;
        ep->pkt_info[ep->cur_pkt].offset =
            ep->cur_pkt_dma_addr - dma_addr;
        ep->pkt_info[ep->cur_pkt].status = 0;
    }
    else
    {
        ep->pkt_info[ep->cur_pkt].length = ep->data_per_frame;
        ep->pkt_info[ep->cur_pkt].offset =
            ep->cur_pkt_dma_addr - dma_addr;
        ep->pkt_info[ep->cur_pkt].status = -DWC_E_NO_DATA;
    }
    ep->cur_pkt_addr += offset;
    ep->cur_pkt_dma_addr += offset;
    ep->cur_pkt++;
}
#endif

/**
 * This function is to handle Iso EP transfer complete interrupt
 * in case Iso out packet was dropped
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param dwc_ep The EP for wihich transfer complete was asserted
 *
 */
uint32_t handle_iso_out_pkt_dropped(dwc_otg_core_if_t *core_if,
                                    dwc_ep_t *dwc_ep)
{
    uint32_t dma_addr;
    uint32_t drp_pkt;
    uint32_t drp_pkt_cnt;
    deptsiz_data_t deptsiz = {.d32 = 0 };
    depctl_data_t depctl = {.d32 = 0 };
    int i;

    deptsiz.d32 =
        DWC_READ_REG32(&core_if->dev_if->out_ep_regs[dwc_ep->num]->doeptsiz);

    drp_pkt = dwc_ep->pkt_cnt - deptsiz.b.pktcnt;
    drp_pkt_cnt = dwc_ep->pkt_per_frm - (drp_pkt % dwc_ep->pkt_per_frm);

    /* Setting dropped packets status */
    for (i = 0; i < drp_pkt_cnt; ++i)
    {
        dwc_ep->pkt_info[drp_pkt].status = -DWC_E_NO_DATA;
        drp_pkt++;
        deptsiz.b.pktcnt--;
    }

    if (deptsiz.b.pktcnt > 0)
    {
        deptsiz.b.xfersize =
            dwc_ep->xfer_len - (dwc_ep->pkt_cnt -
                                deptsiz.b.pktcnt) * dwc_ep->maxpacket;
    }
    else
    {
        deptsiz.b.xfersize = 0;
        deptsiz.b.pktcnt = 0;
    }

    DWC_WRITE_REG32(&core_if->dev_if->out_ep_regs[dwc_ep->num]->doeptsiz,
                    deptsiz.d32);

    if (deptsiz.b.pktcnt > 0)
    {
        if (dwc_ep->proc_buf_num)
        {
            dma_addr =
                dwc_ep->dma_addr1 + dwc_ep->xfer_len -
                deptsiz.b.xfersize;
        }
        else
        {
            dma_addr =
                dwc_ep->dma_addr0 + dwc_ep->xfer_len -
                deptsiz.b.xfersize;;
        }

        DWC_WRITE_REG32(&core_if->dev_if->out_ep_regs[dwc_ep->num]->doepdma, dma_addr);

        /** Re-enable endpoint, clear nak  */
        depctl.d32 = 0;
        depctl.b.epena = 1;
        depctl.b.cnak = 1;

        DWC_MODIFY_REG32(&core_if->dev_if->out_ep_regs[dwc_ep->num]->doepctl, depctl.d32,
                         depctl.d32);
        return 0;
    }
    else
    {
        return 1;
    }
}


#ifdef UNREFERENCE_CODE
/**
 * This function sets iso packets information(PTI mode)
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param ep The EP to start the transfer on.
 *
 */
uint32_t set_iso_pkts_info(dwc_otg_core_if_t *core_if, dwc_ep_t *ep)
{
    int i, j;
//    dma_addr_t dma_ad;
    iso_pkt_info_t *packet_info = ep->pkt_info;
    uint32_t offset;
    uint32_t frame_data;
    deptsiz_data_t deptsiz;


    if (ep->is_in)
    {
        deptsiz.d32 =
            DWC_READ_REG32(&core_if->dev_if->in_ep_regs[ep->num]->dieptsiz);
    }
    else
    {
        deptsiz.d32 =
            DWC_READ_REG32(&core_if->dev_if->out_ep_regs[ep->num]->doeptsiz);
    }

    if (!deptsiz.b.xfersize)
    {
        offset = 0;
        for (i = 0; i < ep->pkt_cnt; i += ep->pkt_per_frm)
        {
            frame_data = ep->data_per_frame;
            for (j = 0; j < ep->pkt_per_frm; ++j)
            {

                /* Packet status - is not set as initially
                 * it is set to 0 and if packet was sent
                 successfully, status field will remain 0*/

                /* Bytes has been transfered */
                packet_info->length =
                    (ep->maxpacket <
                     frame_data) ? ep->maxpacket : frame_data;

                /* Received packet offset */
                packet_info->offset = offset;
                offset += packet_info->length;
                frame_data -= packet_info->length;

                packet_info++;
            }
        }
        return 1;
    }
    else
    {
        /* This is a workaround for in case of Transfer Complete with
         * PktDrpSts interrupts merging - in this case Transfer complete
         * interrupt for Isoc Out Endpoint is asserted without PktDrpSts
         * set and with DOEPTSIZ register non zero. Investigations showed,
         * that this happens when Out packet is dropped, but because of
         * interrupts merging during first interrupt handling PktDrpSts
         * bit is cleared and for next merged interrupts it is not reset.
         * In this case SW hadles the interrupt as if PktDrpSts bit is set.
         */
        if (ep->is_in)
        {
            return 1;
        }
        else
        {
            return handle_iso_out_pkt_dropped(core_if, ep);
        }
    }
}
#endif

#endif /* DWC_EN_ISOC */

/**
 * This function handle BNA interrupt for Non Isochronous EPs
 *
 */
void dwc_otg_pcd_handle_noniso_bna(dwc_otg_pcd_ep_t *ep)
{
    dwc_ep_t *dwc_ep = &ep->dwc_ep;
    volatile uint32_t *addr;
    depctl_data_t depctl = {.d32 = 0 };
    dwc_otg_pcd_t *pcd = ep->pcd;
    dwc_otg_dev_dma_desc_t *dma_desc;
    dev_dma_desc_sts_t sts = {.d32 = 0 };
    dwc_otg_core_if_t *core_if = ep->pcd->core_if;
    int i, start;

    if (!dwc_ep->desc_cnt)
        USB_PRINT_WARN3("dwc_otg_pcd_handle_noniso_bna:"" Ep%d-%d Descriptor count = %d ",
                        dwc_ep->num,
                        dwc_ep->is_in, dwc_ep->desc_cnt);
    if (core_capacity_cont_on_bna() && !dwc_ep->is_in
        && dwc_ep->type != DWC_OTG_EP_TYPE_CONTROL)
    {
        uint32_t doepdma;
        dwc_otg_dev_out_ep_regs_t *out_regs =
            core_if->dev_if->out_ep_regs[dwc_ep->num];
        doepdma = DWC_READ_REG32(&(out_regs->doepdma));
        start = (doepdma - dwc_ep->dma_desc_addr) / sizeof(dwc_otg_dev_dma_desc_t);
        dma_desc = &(dwc_ep->desc_addr[start]);
    }
    else
    {
        start = 0;
        dma_desc = dwc_ep->desc_addr;
    }


    for (i = start; i < dwc_ep->desc_cnt; ++i, ++dma_desc)
    {
        sts.d32 = dma_desc->status.d32;
        sts.b.bs = BS_HOST_READY;
        dma_desc->status.d32 = sts.d32;
    }

    if (dwc_ep->is_in == 0)
    {
        addr =
            &GET_CORE_IF(pcd)->dev_if->out_ep_regs[dwc_ep->num]->doepctl;
    }
    else
    {
        addr =
            &GET_CORE_IF(pcd)->dev_if->in_ep_regs[dwc_ep->num]->diepctl;
    }
    depctl.b.epena = 1;
    depctl.b.cnak = 1;
    DWC_MODIFY_REG32(addr, 0, depctl.d32);
}
/**
 * This function handles EP0 Control transfers.
 *
 * The state of the control transfers are tracked in
 * <code>ep0state</code>.
 */
#if 0
void handle_ep0(dwc_otg_pcd_t *pcd)
{
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    dwc_otg_pcd_ep_t *ep0 = &pcd->ep0;
    dev_dma_desc_sts_t desc_sts;
#if !DMA_DESC_ENABLE
    deptsiz0_data_t deptsiz;
#endif
    uint32_t byte_count = 0;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_EO0);

#ifdef DEBUG_EP0
    //USB_PRINT_TRACE0("handle_ep0:"" link to class driver");
    //print_ep0_state(pcd);
#endif
    switch (pcd->ep0state)
    {
    case EP0_DISCONNECT:
        if (dbg)
        {
            USB_PRINT_TRACE0("handle_ep0:"" ep0 disconnect");
        }
        break;

    case EP0_IDLE:
        pcd->request_config = 0;
        if (dbg)
        {
            USB_PRINT_TRACE0("handle_ep0:"" ep0 idle, call pcd_setup");
        }
        pcd_setup(pcd);
        break;

    case EP0_IN_DATA_PHASE:
#ifdef DEBUG_EP0
        if (dbg)
        {
            USB_PRINT_TRACE4("handle_ep0:"" DATA_IN EP%d-%d: type=%d, mps=%d",
                             ep0->dwc_ep.num, ep0->dwc_ep.is_in,
                             ep0->dwc_ep.type, ep0->dwc_ep.maxpacket);
        }

#endif
        if (core_if->dma_enable != 0)
        {
            /*
             * For EP0 we can only program 1 packet at a time so we
             * need to do the make calculations after each complete.
             * Call write_packet to make the calculations, as in
             * slave mode, and use those values to determine if we
             * can complete.
             */
#if !DMA_DESC_ENABLE
            if (core_if->dma_desc_enable == 0)
            {
                deptsiz.d32 = DWC_READ_REG32(&core_if->dev_if->in_ep_regs[0]->dieptsiz);
                byte_count = ep0->dwc_ep.xfer_len - deptsiz.b.xfersize;
            }
            else
#endif
            {
                desc_sts =
                    core_if->dev_if->in_desc_addr->status;
                byte_count =
                    ep0->dwc_ep.xfer_len - desc_sts.b.bytes;
            }
            ep0->dwc_ep.xfer_count += byte_count;
            ep0->dwc_ep.xfer_buff += byte_count;
            ep0->dwc_ep.dma_addr += byte_count;

        }

        if (ep0->dwc_ep.xfer_count < ep0->dwc_ep.total_len)
        {
            dwc_otg_ep0_continue_transfer(GET_CORE_IF(pcd),
                                          &ep0->dwc_ep);
            if (dbg)
            {
                USB_PRINT_TRACE0("handle_ep0:"" CONTINUE TRANSFER");
            }
        }
        else if (ep0->dwc_ep.sent_zlp)
        {
            dwc_otg_ep0_continue_transfer(GET_CORE_IF(pcd),
                                          &ep0->dwc_ep);
            ep0->dwc_ep.sent_zlp = 0;
            //USB_PRINT_TRACE0("handle_ep0:"" CONTINUE TRANSFER sent zlp");
        }
        else
        {
            ep0_complete_request(ep0);
            //USB_PRINT_TRACE0("%s:"" TRANSFER COMPLETE");
        }
        break;
    case EP0_OUT_DATA_PHASE:
#ifdef DEBUG_EP0
        if (dbg)
        {
            USB_PRINT_TRACE4("handle_ep0:"" DATA_OUT EP%d-%d: type=%d, mps=%d",
                             ep0->dwc_ep.num, (ep0->dwc_ep.is_in),
                             ep0->dwc_ep.type, ep0->dwc_ep.maxpacket);
        }
#endif
        if (core_if->dma_enable != 0)
        {
#if !DMA_DESC_ENABLE
            if (core_if->dma_desc_enable == 0)
            {
                deptsiz.d32 =
                    DWC_READ_REG32(&core_if->dev_if->out_ep_regs[0]->doeptsiz);
                byte_count =
                    ep0->dwc_ep.maxpacket - deptsiz.b.xfersize;
            }
            else
#endif
            {
                desc_sts =
                    core_if->dev_if->out_desc_addr->status;
                byte_count =
                    ep0->dwc_ep.maxpacket - desc_sts.b.bytes;
            }
            ep0->dwc_ep.xfer_count += byte_count;
            ep0->dwc_ep.xfer_buff += byte_count;
            ep0->dwc_ep.dma_addr += byte_count;
        }
        if (ep0->dwc_ep.xfer_count < ep0->dwc_ep.total_len)
        {
            dwc_otg_ep0_continue_transfer(GET_CORE_IF(pcd),
                                          &ep0->dwc_ep);
            if (dbg)
            {
                USB_PRINT_TRACE0("handle_ep0:"" CONTINUE TRANSFER");
            }
        }
        else if (ep0->dwc_ep.sent_zlp)
        {
            dwc_otg_ep0_continue_transfer(GET_CORE_IF(pcd),
                                          &ep0->dwc_ep);
            ep0->dwc_ep.sent_zlp = 0;
            if (dbg)
            {
                USB_PRINT_TRACE0("handle_ep0:"" CONTINUE TRANSFER sent zlp");
            }
        }
        else
        {
            ep0_complete_request(ep0);
            if (dbg)
            {
                USB_PRINT_TRACE0("handle_ep0:"" COMPLETE TRANSFER");
            }
        }
        break;

    case EP0_IN_STATUS_PHASE:
    case EP0_OUT_STATUS_PHASE:
        if (dbg)
        {
            USB_PRINT_TRACE0("handle_ep0:"" EP0_STATUS PHASE");
        }
        ep0_complete_request(ep0);
        pcd->ep0state = EP0_IDLE;
        ep0->stopped = 1;
        ep0->dwc_ep.is_in = 0;  /* OUT for next SETUP */

        /* Prepare for more SETUP Packets */
        if (core_if->dma_enable)
        {
            ep0_out_start(core_if, pcd);
        }
        break;

    case EP0_STALL:
        USB_PRINT_ERROR0("handle_ep0:"" EP0 STALLed, should not get here pcd_setup()");
        break;
    }
#ifdef DEBUG_EP0
    //print_ep0_state(pcd);
    //USB_PRINT_TRACE0("handle_ep0:"" END");
#endif
}
#endif
/**
 * Restart transfer
 */
void restart_transfer(dwc_otg_pcd_t *pcd, const uint32_t epnum)
{
    dwc_otg_core_if_t *core_if;
    dwc_otg_dev_if_t *dev_if;
    deptsiz_data_t dieptsiz = {.d32 = 0 };
    dwc_otg_pcd_ep_t *ep;

    USB_PRINT_INFO0("restart_transfer:"" ++");

    ep = get_in_ep(pcd, epnum);

#ifdef DWC_EN_ISOC
    if (ep->dwc_ep.type == DWC_OTG_EP_TYPE_ISOC)
    {
        return;
    }
#endif /* DWC_EN_ISOC  */

    core_if = GET_CORE_IF(pcd);
    dev_if = core_if->dev_if;

    dieptsiz.d32 = DWC_READ_REG32(&dev_if->in_ep_regs[epnum]->dieptsiz);

    USB_PRINT_INFO6("restart_transfer: start_xfer_buff = 0x%x, xfer_buff=0x%x,  xfer_len(to transfer)=0x%0x,  xfer_count(transfered)=0x%0x, dieptsiz.b.pktcnt = %x, dieptsiz.b.xfersize = %x",
                    ep->dwc_ep.start_xfer_buff, ep->dwc_ep.xfer_buff, ep->dwc_ep.xfer_len, ep->dwc_ep.xfer_count,
                    dieptsiz.b.pktcnt, dieptsiz.b.xfersize);
    /*
     * If xfersize is 0 and pktcnt in not 0, resend the last packet.
     */
    if (dieptsiz.b.pktcnt && dieptsiz.b.xfersize == 0 &&
        ep->dwc_ep.start_xfer_buff != 0)
    {
        if (ep->dwc_ep.total_len <= ep->dwc_ep.maxpacket)
        {
            ep->dwc_ep.xfer_count = 0;
            ep->dwc_ep.xfer_buff = ep->dwc_ep.start_xfer_buff;
            ep->dwc_ep.xfer_len = ep->dwc_ep.xfer_count;
        }
        else
        {
            ep->dwc_ep.xfer_count -= ep->dwc_ep.maxpacket;
            /* convert packet size to dwords. */
            ep->dwc_ep.xfer_buff -= ep->dwc_ep.maxpacket;
            ep->dwc_ep.xfer_len = ep->dwc_ep.xfer_count;
        }
        ep->stopped = 0;

        USB_PRINT_INFO4("restart_transfer: xfer_buff=%x, xfer_len=%0x, xfer_count=%0x, stopped=%d",
                        ep->dwc_ep.xfer_buff,
                        ep->dwc_ep.xfer_len,
                        ep->dwc_ep.xfer_count,
                        ep->stopped);


        if (epnum == 0)
        {
            dwc_otg_ep0_start_transfer(core_if, &ep->dwc_ep);
        }
        else
        {
            dwc_otg_ep_start_transfer(core_if, &ep->dwc_ep);
        }
    }
}

/*
 * This function create new nextep sequnce based on Learn Queue.
 *
 * @param core_if Programming view of DWC_otg controller
 */
void predict_nextep_seq(dwc_otg_core_if_t *core_if)
{
    dwc_otg_device_global_regs_t *dev_global_regs =
        core_if->dev_if->dev_global_regs;
    const uint32_t TOKEN_Q_DEPTH = core_if->hwcfg2.b.dev_token_q_depth;
    /* Number of Token Queue Registers */
    const int DTKNQ_REG_CNT = (TOKEN_Q_DEPTH + 7) / 8;
    dtknq1_data_t dtknqr1;
    uint32_t in_tkn_epnums[4];
    uint8_t seqnum[MAX_EPS_CHANNELS];
    uint8_t *intkn_seq = NULL;

    intkn_seq = common_ram_alloc(TOKEN_Q_DEPTH * sizeof(uint8_t));
    if (intkn_seq == NULL)
    {
        USB_PRINT_ERROR0("USB mem not enough");
        USB_PRINT_ERROR0("predict_nextep_seq, intkn_seq malloc fail");
        return;
    }

    grstctl_t resetctl = {.d32 = 0 };
    uint8_t temp;
    int ndx = 0;
    int start = 0;
    int end = 0;
    int sort_done = 0;
    int i = 0;
    volatile uint32_t *addr = &dev_global_regs->dtknqr1;

    //USB_PRINT_INFO0("predict_nextep_seq:"" ++");


    /* Read the DTKNQ Registers */
    for (i = 0; i < DTKNQ_REG_CNT; i++)
    {
        in_tkn_epnums[i] = DWC_READ_REG32(addr);
        if (addr == &dev_global_regs->dvbusdis)
        {
            addr = &dev_global_regs->dtknqr3_dthrctl;
        }
        else
        {
            ++addr;
        }

    }

    /* Copy the DTKNQR1 data to the bit field. */
    dtknqr1.d32 = in_tkn_epnums[0];
    if (dtknqr1.b.wrap_bit)
    {
        ndx = dtknqr1.b.intknwptr;
        end = ndx - 1;
        if (end < 0)
        {
            end = TOKEN_Q_DEPTH - 1;
        }
    }
    else
    {
        ndx = 0;
        end = dtknqr1.b.intknwptr - 1;
        if (end < 0)
        {
            end = 0;
        }
    }
    start = ndx;

    /* Fill seqnum[] by initial values: EP number + 31 */
    for (i = 0; i <= core_if->dev_if->num_in_eps; i++)
    {
        seqnum[i] = i + 31;
    }

    /* Fill intkn_seq[] from in_tkn_epnums[0] */
    for (i = 0; i < 6; i++)
    {
        intkn_seq[i] = (in_tkn_epnums[0] >> ((7 - i) * 4)) & 0xf;
    }

    if (TOKEN_Q_DEPTH > 6)
    {
        /* Fill intkn_seq[] from in_tkn_epnums[1] */
        for (i = 6; i < 14; i++)
            intkn_seq[i] =
                (in_tkn_epnums[1] >> ((7 - (i - 6)) * 4)) & 0xf;
    }

    if (TOKEN_Q_DEPTH > 14)
    {
        /* Fill intkn_seq[] from in_tkn_epnums[1] */
        for (i = 14; i < 22; i++)
            intkn_seq[i] =
                (in_tkn_epnums[2] >> ((7 - (i - 14)) * 4)) & 0xf;
    }

    if (TOKEN_Q_DEPTH > 22)
    {
        /* Fill intkn_seq[] from in_tkn_epnums[1] */
        for (i = 22; i < 30; i++)
            intkn_seq[i] =
                (in_tkn_epnums[3] >> ((7 - (i - 22)) * 4)) & 0xf;
    }

    for (i = 0; i < TOKEN_Q_DEPTH; i++)
    {
        //DWC_DEBUGPL(DBG_PCDV, "%d", intkn_seq[i]);
    }

    /* Update seqnum based on intkn_seq[] */
    i = 0;
    do
    {
        seqnum[intkn_seq[ndx]] = i;
        ndx++;
        i++;
        if (ndx == TOKEN_Q_DEPTH)
        {
            ndx = 0;
        }
    }
    while (i < TOKEN_Q_DEPTH);

    /* Mark non active EP's in seqnum[] by 0xff */
    for (i = 0; i <= core_if->dev_if->num_in_eps; i++)
    {
        if (core_if->nextep_seq[i] == 0xff)
        {
            seqnum[i] = 0xff;
        }
    }

    /* Sort seqnum[] */
    sort_done = 0;
    while (!sort_done)
    {
        sort_done = 1;
        for (i = 0; i < core_if->dev_if->num_in_eps; i++)
        {
            if (seqnum[i] > seqnum[i + 1])
            {
                temp = seqnum[i];
                seqnum[i] = seqnum[i + 1];
                seqnum[i + 1] = temp;
                sort_done = 0;
            }
        }
    }

    ndx = start + seqnum[0];
    if (ndx >= TOKEN_Q_DEPTH)
    {
        ndx = ndx % TOKEN_Q_DEPTH;
    }
    core_if->first_in_nextep_seq = intkn_seq[ndx];

    /* Update seqnum[] by EP numbers  */
    for (i = 0; i <= core_if->dev_if->num_in_eps; i++)
    {
        ndx = start + i;
        if (seqnum[i] < 31)
        {
            ndx = start + seqnum[i];
            if (ndx >= TOKEN_Q_DEPTH)
            {
                ndx = ndx % TOKEN_Q_DEPTH;
            }
            seqnum[i] = intkn_seq[ndx];
        }
        else
        {
            if (seqnum[i] < 0xff)
            {
                seqnum[i] = seqnum[i] - 31;
            }
            else
            {
                break;
            }
        }
    }

    /* Update nextep_seq[] based on seqnum[] */
    for (i = 0; i < core_if->dev_if->num_in_eps; i++)
    {
        if (seqnum[i] != 0xff)
        {
            if (seqnum[i + 1] != 0xff)
            {
                core_if->nextep_seq[seqnum[i]] = seqnum[i + 1];
            }
            else
            {
                core_if->nextep_seq[seqnum[i]] = core_if->first_in_nextep_seq;
                break;
            }
        }
        else
        {
            break;
        }
    }

    //DWC_DEBUGPL(DBG_PCDV, "predict_nextep_seq first_in_nextep_seq= %2d; nextep_seq[]:",
    //      core_if->first_in_nextep_seq);
    for (i = 0; i <= core_if->dev_if->num_in_eps; i++)
    {
        //DWC_DEBUGPL(DBG_PCDV, "%2d", core_if->nextep_seq[i]);
    }

    /* Flush the Learning Queue */
    resetctl.d32 = DWC_READ_REG32(&core_if->core_global_regs->grstctl);
    resetctl.b.intknqflsh = 1;
    DWC_WRITE_REG32(&core_if->core_global_regs->grstctl, resetctl.d32);
    //RtlKfree(intkn_seq);
//    os_mem_free(intkn_seq);
    os_mem_free(intkn_seq);
}

/**
 * handle the IN EP disable interrupt.
 */
void handle_in_ep_disable_intr(dwc_otg_pcd_t *pcd,
                               const uint32_t epnum)
{
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    dwc_otg_dev_if_t *dev_if = core_if->dev_if;
    deptsiz_data_t dieptsiz = {.d32 = 0 };
    dctl_data_t dctl = {.d32 = 0 };
    dwc_otg_pcd_ep_t *ep;
    dwc_ep_t *dwc_ep;
    gintmsk_data_t gintmsk_data;
    depctl_data_t depctl;
    uint32_t diepdma;
    uint32_t remain_to_transfer = 0;
    uint8_t i;
    uint32_t xfer_size;

    ep = get_in_ep(pcd, epnum);
    dwc_ep = &ep->dwc_ep;

    if (dwc_ep->type == DWC_OTG_EP_TYPE_ISOC)
    {
        ///TODO: Why???  For ISO IN using FIFO3, should not flush TX FIFO
        //dwc_otg_flush_tx_fifo(core_if, dwc_ep->tx_fifo_num);
        complete_ep(ep);
        return;
    }

    USB_PRINT_INFO2("handle_in_ep_disable_intr: diepctl%d = %0x", epnum,
                    DWC_READ_REG32(&dev_if->in_ep_regs[epnum]->diepctl));

    dieptsiz.d32 = DWC_READ_REG32(&dev_if->in_ep_regs[epnum]->dieptsiz);
    depctl.d32 = DWC_READ_REG32(&dev_if->in_ep_regs[epnum]->diepctl);

    USB_PRINT_INFO2("handle_in_ep_disable_intr: pktcnt=%d size=%d",
                    dieptsiz.b.pktcnt, dieptsiz.b.xfersize);

    if ((core_if->start_predict == 0) || (depctl.b.eptype & 1))
    {
        if (ep->stopped)
        {
            if (core_if->en_multiple_tx_fifo)
                /* Flush the Tx FIFO */
            {
                dwc_otg_flush_tx_fifo(core_if, dwc_ep->tx_fifo_num);
            }
            /* Clear the Global IN NP NAK */
            dctl.d32 = 0;
            dctl.b.cgnpinnak = 1;
            DWC_MODIFY_REG32(&dev_if->dev_global_regs->dctl, dctl.d32, dctl.d32);
            /* Restart the transaction */
            if (dieptsiz.b.pktcnt != 0 || dieptsiz.b.xfersize != 0)
            {
                restart_transfer(pcd, epnum);
            }
        }
        else
        {
            /* Restart the transaction */
            if (dieptsiz.b.pktcnt != 0 || dieptsiz.b.xfersize != 0)
            {
                restart_transfer(pcd, epnum);
            }
            USB_PRINT_INFO0("handle_in_ep_disable_intr:"" STOPPED!!!");
        }
        return;
    }

    if (core_if->start_predict > 2)     // NP IN EP
    {
        core_if->start_predict--;
        return;
    }

    core_if->start_predict--;

    if (core_if->start_predict == 1)    // All NP IN Ep's disabled now
    {

        predict_nextep_seq(core_if);

        /* Update all active IN EP's NextEP field based of nextep_seq[] */
        for (i = 0; i <= core_if->dev_if->num_in_eps; i++)
        {
            depctl.d32 =
                DWC_READ_REG32(&dev_if->in_ep_regs[i]->diepctl);
            if (core_if->nextep_seq[i] != 0xff)     // Active NP IN EP
            {
                depctl.b.nextep = core_if->nextep_seq[i];
                DWC_WRITE_REG32(&dev_if->in_ep_regs[i]->diepctl, depctl.d32);
            }
        }
        /* Flush Shared NP TxFIFO */
        dwc_otg_flush_tx_fifo(core_if, 0);
        /* Rewind buffers */
        if (!core_if->dma_desc_enable)
        {
            i = core_if->first_in_nextep_seq;
            do
            {
                ep = get_in_ep(pcd, i);
                dieptsiz.d32 = DWC_READ_REG32(&dev_if->in_ep_regs[i]->dieptsiz);
                xfer_size = ep->dwc_ep.total_len - ep->dwc_ep.xfer_count;
                if (xfer_size > ep->dwc_ep.maxxfer)
                {
                    xfer_size = ep->dwc_ep.maxxfer;
                }
                depctl.d32 = DWC_READ_REG32(&dev_if->in_ep_regs[i]->diepctl);
                if (dieptsiz.b.pktcnt != 0)
                {
                    if (xfer_size == 0)
                    {
                        remain_to_transfer = 0;
                    }
                    else
                    {
                        if ((xfer_size % ep->dwc_ep.maxpacket) == 0)
                        {
                            remain_to_transfer =
                                dieptsiz.b.pktcnt * ep->dwc_ep.maxpacket;
                        }
                        else
                        {
                            remain_to_transfer = ((dieptsiz.b.pktcnt - 1) * ep->dwc_ep.maxpacket)
                                                 + (xfer_size % ep->dwc_ep.maxpacket);
                        }
                    }
                    diepdma = DWC_READ_REG32(&dev_if->in_ep_regs[i]->diepdma);
                    dieptsiz.b.xfersize = remain_to_transfer;
                    DWC_WRITE_REG32(&dev_if->in_ep_regs[i]->dieptsiz, dieptsiz.d32);
                    diepdma = ep->dwc_ep.dma_addr + (xfer_size - remain_to_transfer);
                    DWC_WRITE_REG32(&dev_if->in_ep_regs[i]->diepdma, diepdma);
                }
                i = core_if->nextep_seq[i];
            }
            while (i != core_if->first_in_nextep_seq);
        }
        else     // dma_desc_enable
        {
            USB_PRINT_INFO0("handle_in_ep_disable_intr:"" Learning Queue not supported in DDMA");
        }
        /* Restart transfers in predicted sequences */
        i = core_if->first_in_nextep_seq;
        do
        {
            dieptsiz.d32 = DWC_READ_REG32(&dev_if->in_ep_regs[i]->dieptsiz);
            depctl.d32 = DWC_READ_REG32(&dev_if->in_ep_regs[i]->diepctl);
            if (dieptsiz.b.pktcnt != 0)
            {
                depctl.d32 = DWC_READ_REG32(&dev_if->in_ep_regs[i]->diepctl);
                depctl.b.epena = 1;
                depctl.b.cnak = 1;
                DWC_WRITE_REG32(&dev_if->in_ep_regs[i]->diepctl, depctl.d32);
            }
            i = core_if->nextep_seq[i];
        }
        while (i != core_if->first_in_nextep_seq);

        /* Clear the global non-periodic IN NAK handshake */
        dctl.d32 = 0;
        dctl.b.cgnpinnak = 1;
        DWC_MODIFY_REG32(&dev_if->dev_global_regs->dctl, dctl.d32, dctl.d32);

        /* Unmask EP Mismatch interrupt */
        gintmsk_data.d32 = 0;
        gintmsk_data.b.epmismatch = 1;
        DWC_MODIFY_REG32(&core_if->core_global_regs->gintmsk, 0, gintmsk_data.d32);

        core_if->start_predict = 0;

    }
}

/**
 * Handler for the IN EP timeout handshake interrupt.
 */
void handle_in_ep_timeout_intr(dwc_otg_pcd_t *pcd,
                               const uint32_t epnum)
{
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    dwc_otg_dev_if_t *dev_if = core_if->dev_if;
#ifdef OTGDEBUG
    deptsiz_data_t dieptsiz = {.d32 = 0 };
    uint32_t num = 0;
#endif
    dctl_data_t dctl = {.d32 = 0 };
    dwc_otg_pcd_ep_t *ep;
    gintmsk_data_t intr_mask = {.d32 = 0 };

    USB_PRINT_WARN1("handle_in_ep_timeout_intr:"" EP%d IN Time-out", epnum);

    ep = get_in_ep(pcd, epnum);

    /* Disable the NP Tx Fifo Empty Interrrupt */
#if !DMA_ENABLE
    if (!core_if->dma_enable)
    {
        intr_mask.b.nptxfempty = 1;
        DWC_MODIFY_REG32(&core_if->core_global_regs->gintmsk,
                         intr_mask.d32, 0);
    }
#endif
    /** @todo NGS Check EP type.
     * Implement for Periodic EPs */
    /*
     * Non-periodic EP
     */
    /* Enable the Global IN NAK Effective Interrupt */
    intr_mask.b.ginnakeff = 1;
    DWC_MODIFY_REG32(&core_if->core_global_regs->gintmsk, 0, intr_mask.d32);

    /* Set Global IN NAK */
    dctl.b.sgnpinnak = 1;
    DWC_MODIFY_REG32(&dev_if->dev_global_regs->dctl, dctl.d32, dctl.d32);

    ep->stopped = 1;

#ifdef OTGDEBUG
    dieptsiz.d32 = DWC_READ_REG32(&dev_if->in_ep_regs[num]->dieptsiz);
    USB_PRINT_INFO2("handle_in_ep_timeout_intr: pktcnt=%d, size=%d",
                    dieptsiz.b.pktcnt, dieptsiz.b.xfersize);
#endif

#ifdef DISABLE_PERIODIC_EP
    /*
     * Set the NAK bit for this EP to
     * start the disable process.
     */
    diepctl.d32 = 0;
    diepctl.b.snak = 1;
    DWC_MODIFY_REG32(&dev_if->in_ep_regs[num]->diepctl, diepctl.d32,
                     diepctl.d32);
    ep->disabling = 1;
    ep->stopped = 1;
#endif
}

void handle_in_ep_intktxfemp_intr(dwc_otg_pcd_t *pcd,
                                  const uint32_t epnum)
{
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    dwc_otg_dev_if_t *dev_if = core_if->dev_if;
    dwc_otg_pcd_ep_t *ep;
    depctl_data_t depctl;

    USB_PRINT_INFO1("handle_in_ep_intktxfemp_intr:"" EP%d IN TKN TxFifo Empty",
                    epnum);

    ep = get_in_ep(pcd, epnum);
    if (!ep->stopped && epnum != 0)
    {

        diepmsk_data_t diepmsk = {.d32 = 0 };
        diepmsk.b.intktxfemp = 1;

        if (core_if->multiproc_int_enable)
        {
            DWC_MODIFY_REG32
            (&dev_if->dev_global_regs->diepeachintmsk
             [epnum], diepmsk.d32, 0);
        }
        else
        {
            DWC_MODIFY_REG32
            (&dev_if->dev_global_regs->diepmsk,
             diepmsk.d32, 0);
        }
    }
    else if (core_if->dma_desc_enable
             && epnum == 0
             && pcd->ep0state == EP0_OUT_STATUS_PHASE
            )
    {
        // EP0 IN set STALL
        depctl.d32 = DWC_READ_REG32(&dev_if->in_ep_regs[epnum]->diepctl);

        /* set the disable and stall bits */
        if (depctl.b.epena)
        {
            depctl.b.epdis = 1;
        }
        depctl.b.stall = 1;
        DWC_WRITE_REG32(&dev_if->in_ep_regs[epnum]->diepctl, depctl.d32);
    }
}

void handle_in_ep_inepnakeff_intr(dwc_otg_pcd_t *pcd,
                                  const uint32_t epnum)
{
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    dwc_otg_dev_if_t *dev_if = core_if->dev_if;
    dwc_otg_pcd_ep_t *ep;
    depctl_data_t depctl;

    USB_PRINT_WARN1("handle_in_ep_inepnakeff_intr:"" EP%d IN EP NAK Effective",
                    epnum);

    ep = get_in_ep(pcd, epnum);
    /* Periodic EP */
    if (ep->disabling)
    {
        depctl.d32 = 0;
        depctl.b.snak = 1;
        depctl.b.epdis = 1;
        DWC_MODIFY_REG32(&dev_if->in_ep_regs[epnum]->diepctl,
                         depctl.d32,
                         depctl.d32);
    }
}

#ifdef UNREFERENCE_CODE
/**
 * Handler for the IN EP NAK interrupt.
 */
int32_t handle_in_ep_nak_intr(dwc_otg_pcd_t *pcd,
                              const uint32_t epnum)
{
    /** @todo implement ISR */
    dwc_otg_core_if_t *core_if;
    diepmsk_data_t intr_mask = {.d32 = 0 };

    //USB_PRINT_TRACE0("handle_in_ep_nak_intr:"" INTERRUPT Handler not implemented for IN EP NAK");
    core_if = GET_CORE_IF(pcd);
    intr_mask.b.nak = 1;

    if (epnum != 0)
    {
        USB_PRINT_TRACE1("handle_in_ep_nak_intr: ep_num %d", epnum);
        pcd->fops->in_nak(pcd, epnum);
        if (core_if->multiproc_int_enable)
        {
            DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->diepeachintmsk[epnum],
                             intr_mask.d32, 0);
        }
        else
        {
            DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->diepmsk,
                             intr_mask.d32, 0);
        }
    }

    return 1;
}
#endif
/**
 * Handler for the OUT EP Babble interrupt.
 */
int32_t handle_out_ep_babble_intr(dwc_otg_pcd_t *pcd,
                                  const uint32_t epnum)
{
    /** @todo implement ISR */
    dwc_otg_core_if_t *core_if;
    doepmsk_data_t intr_mask = {.d32 = 0 };
    USB_PRINT_INFO1("handle_out_ep_babble_intr:"" INTERRUPT Handler not implemented for %s",
                    "OUT EP Babble");

    core_if = GET_CORE_IF(pcd);
    intr_mask.b.babble = 1;

    if (core_if->multiproc_int_enable)
    {
        DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->doepeachintmsk[epnum],
                         intr_mask.d32, 0);
    }
    else
    {
        DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->doepmsk,
                         intr_mask.d32, 0);
    }

    return 1;
}

/**
 * Handler for the OUT EP NAK interrupt.
 */
int32_t handle_out_ep_nak_intr(dwc_otg_pcd_t *pcd,
                               const uint32_t epnum)
{
    /** @todo implement ISR */
    dwc_otg_core_if_t *core_if;
    doepmsk_data_t intr_mask = {.d32 = 0 };

    //USB_PRINT_INFO0("handle_out_ep_nak_intr:"" INTERRUPT Handler not implemented for OUT EP NAK");
    core_if = GET_CORE_IF(pcd);
    intr_mask.b.nak = 1;

    if (core_if->multiproc_int_enable)
    {
        DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->doepeachintmsk[epnum],
                         intr_mask.d32, 0);
    }
    else
    {
        DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->doepmsk,
                         intr_mask.d32, 0);
    }

    return 1;
}

/**
 * Handler for the OUT EP NYET interrupt.
 */
int32_t handle_out_ep_nyet_intr(dwc_otg_pcd_t *pcd,
                                const uint32_t epnum)
{
    /** @todo implement ISR */
    dwc_otg_core_if_t *core_if;
    doepmsk_data_t intr_mask = {.d32 = 0 };

    core_if = GET_CORE_IF(pcd);
    intr_mask.b.nyet = 1;

    if (core_if->multiproc_int_enable)
    {
        DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->doepeachintmsk[epnum],
                         intr_mask.d32, 0);
    }
    else
    {
        DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->doepmsk,
                         intr_mask.d32, 0);
    }

    return 1;
}

USB_USER_SPEC_SECTION
int32_t dwc_otg_pcd_handle_in_epn_intr(dwc_otg_pcd_ep_t *ep, uint8_t epnum)
{
#define CLEAR_IN_EP_INTR(__core_if,__epnum,__intr) \
    do { \
        diepint_data_t diepint = {.d32=0}; \
        diepint.b.__intr = 1; \
        DWC_WRITE_REG32(&__core_if->dev_if->in_ep_regs[__epnum]->diepint, \
                        diepint.d32); \
    } while (0)
    dwc_otg_pcd_t *pcd = ep->pcd;
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    dwc_otg_dev_if_t *dev_if = core_if->dev_if;
    dwc_ep_t *dwc_ep = &ep->dwc_ep;
    gintmsk_data_t intr_mask = {.d32 = 0 };
    diepint_data_t diepint = {.d32 = dwc_otg_read_dev_in_ep_intr(core_if, dwc_ep)};
    depctl_data_t depctl = {.d32 = DWC_READ_REG32(&dev_if->in_ep_regs[epnum]->diepctl)};
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_IN_INT);
    int32_t ret = 0;

    if (dbg)
    {

        USB_PRINT_TRACE2("dwc_otg_pcd_handle_in_ep_intr:"" EP %d Interrupt Register - 0x%x",
                         epnum,
                         diepint.d32);
    }
    /* Transfer complete */
    if (diepint.b.xfercompl)
    {
        //USB_PRINT_INFO0("dwc_otg_pcd_handle_in_ep_intr:"
        //                " IN: Transfer complete, indicate data mmove "
        //                "from ext mem to internal FIFO");
        /* Disable the NP Tx FIFO Empty
         * Interrupt */
        if (core_if->en_multiple_tx_fifo == 0)
        {
            intr_mask.b.nptxfempty = 1;
            DWC_MODIFY_REG32(&core_if->core_global_regs->gintmsk,
                             intr_mask.d32, 0);

        }
        else
        {
            /* Disable the Tx FIFO Empty Interrupt for this EP */
            uint32_t fifoemptymsk = 0x1 << dwc_ep->num;
            DWC_MODIFY_REG32(&core_if->
                             dev_if->dev_global_regs->InEpTxfEmpMsk,
                             fifoemptymsk, 0);
        }
        /* Clear the bit in DIEPINTn for this interrupt */
        CLEAR_IN_EP_INTR(core_if, epnum, xfercompl);

        /* Complete the transfer */
        if (epnum == 0)
        {
            handle_ep0_in_complete_intr(ep);
//                    handle_ep0(pcd);
        }
        else
        {

            //USB_PRINT_INFO0("dwc_otg_pcd_handle_in_ep_intr:"" in ep complete");
            complete_ep(ep);
            if (diepint.b.nak)
            {
                CLEAR_IN_EP_INTR(core_if, epnum, nak);
            }
        }
    }
    /* Endpoint disable      */
    if (diepint.b.epdisabled)
    {
        handle_in_ep_disable_intr(pcd, epnum);

        /* Clear the bit in DIEPINTn for this interrupt */
        CLEAR_IN_EP_INTR(core_if, epnum, epdisabled);
    }
    /* AHB Error */
    if (diepint.b.ahberr)
    {
        //USB_PRINT_ERROR1("dwc_otg_pcd_handle_in_ep_intr:"" EP%d IN AHB Error", epnum);
        /* Clear the bit in DIEPINTn for this interrupt */
        CLEAR_IN_EP_INTR(core_if, epnum, ahberr);
    }
    /* TimeOUT Handshake (non-ISOC IN EPs) */
    if (diepint.b.timeout)
    {
        handle_in_ep_timeout_intr(pcd, epnum);

        CLEAR_IN_EP_INTR(core_if, epnum, timeout);
    }
    /** IN Token received with TxF Empty */
    if (diepint.b.intktxfemp)
    {
        handle_in_ep_intktxfemp_intr(pcd, epnum);

        CLEAR_IN_EP_INTR(core_if, epnum, intktxfemp);
    }
    /** IN Token Received with EP mismatch */
    if (diepint.b.intknepmis)
    {
//                USB_PRINT_WARN1("dwc_otg_pcd_handle_in_ep_intr:"" EP%d IN TKN EP Mismatch",
//                                epnum);
        CLEAR_IN_EP_INTR(core_if, epnum, intknepmis);
    }
    /** IN Endpoint NAK Effective */
    if (diepint.b.inepnakeff)
    {
        handle_in_ep_inepnakeff_intr(pcd, epnum);

        CLEAR_IN_EP_INTR(core_if, epnum, inepnakeff);

    }

    /** IN EP Tx FIFO Empty Intr */
    if (diepint.b.emptyintr)
    {
        write_empty_tx_fifo(pcd, epnum);

        CLEAR_IN_EP_INTR(core_if, epnum, emptyintr);

    }

    /** IN EP BNA Intr */
    if (diepint.b.bna)
    {
        CLEAR_IN_EP_INTR(core_if, epnum, bna);
        if (core_if->dma_desc_enable)
        {
            if (dwc_ep->type == DWC_OTG_EP_TYPE_ISOC)
            {
                if (dwc_ep->next_frame != 0xffffffff)
                {
                    dwc_otg_pcd_handle_iso_bna(ep);
                }
            }
            else
            {
                dwc_otg_pcd_handle_noniso_bna(ep);
            }
        }
    }
    /* NAK Interrupt */
    if (diepint.b.nak)
    {
//                USB_PRINT_INFO1("dwc_otg_pcd_handle_in_ep_intr:"" EP%d IN NAK Interrupt",
//                                epnum);
        handle_in_ep_nak_intr(pcd, epnum);
        CLEAR_IN_EP_INTR(core_if, epnum, nak);
    }

    return ret;
}

/**
 * This interrupt indicates that an IN EP has a pending Interrupt.
 * The sequence for handling the IN EP interrupt is shown below:
 * -#   Read the Device All Endpoint Interrupt register
 * -#   Repeat the following for each IN EP interrupt bit set (from
 *      LSB to MSB).
 * -#   Read the Device Endpoint Interrupt (DIEPINTn) register
 * -#   If "Transfer Complete" call the request complete function
 * -#   If "Endpoint Disabled" complete the EP disable procedure.
 * -#   If "AHB Error Interrupt" log error
 * -#   If "Time-out Handshake" log error
 * -#   If "IN Token Received when TxFIFO Empty" write packet to Tx
 *      FIFO.
 * -#   If "IN Token EP Mismatch" (disable, this is handled by EP
 *      Mismatch Interrupt)
 */
USB_USER_SPEC_SECTION
int32_t dwc_otg_pcd_handle_in_ep_intr(dwc_otg_pcd_t *pcd)
{


    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    dwc_otg_dev_if_t *dev_if = core_if->dev_if;
    uint32_t ep_intr;
    uint32_t epnum = 0;

    //USB_PRINT_INFO0("dwc_otg_pcd_handle_in_ep_intr:"" ++");
    /* Read in the device interrupt bits */
    ep_intr = dwc_otg_read_dev_all_in_ep_intr(core_if);

    for (; epnum <= dev_if->num_in_eps; epnum++)
    {
        if (ep_intr & (1 << epnum))
        {
            dwc_otg_pcd_ep_t *ep = get_in_ep(pcd, epnum);
            if (epnum == 0)
            {
                dwc_otg_pcd_handle_in_epn_intr(ep, 0);
            }
            else
            {
                if (ep->isr_handler)
                {
                    ep->isr_handler(ep, epnum);
                }
            }
        }
    }

    //USB_PRINT_INFO0("dwc_otg_pcd_handle_in_ep_intr:"" END");
    return 0;
#undef CLEAR_IN_EP_INTR
}

//refer to Table 10-7 OF programming guide
//priority OUT_EP0_INTR_XFERCOMPL > OUT_EP0_INTR_SI > OUT_EP0_INTR_SPD
#define OUT_EP0_INTR_XFERCOMPL      (1 << 0)
#define OUT_EP0_INTR_SPD            (1 << 3)
#define OUT_EP0_INTR_SI             (1 << 5)
#define OUT_EP0_INTR_ALL            (OUT_EP0_INTR_XFERCOMPL | OUT_EP0_INTR_SPD | OUT_EP0_INTR_SI)
#define OUT_EP0_INTRS_CASE_A        (OUT_EP0_INTR_XFERCOMPL)
#define OUT_EP0_INTRS_CASE_B        (OUT_EP0_INTR_SPD)
#define OUT_EP0_INTRS_CASE_C        (OUT_EP0_INTR_XFERCOMPL|OUT_EP0_INTR_SPD)
#define OUT_EP0_INTRS_CASE_D        (OUT_EP0_INTR_SI)
#define OUT_EP0_INTRS_CASE_E        (OUT_EP0_INTR_XFERCOMPL|OUT_EP0_INTR_SI)

static int32_t do_setup_data_phase(dwc_otg_pcd_t *pcd)
{
    dev_dma_desc_sts_t desc_sts = {.d32 = 0};
    dwc_otg_pcd_ep_t *ep0 = &pcd->ep0;
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    uint32_t byte_count = 0;

    if (pcd->ep0state == EP0_OUT_DATA_PHASE || pcd->ep0state == EP0_IN_DATA_PHASE)
    {
        if (pcd->ep0state == EP0_OUT_DATA_PHASE)
        {
            desc_sts =
                core_if->dev_if->out_desc_addr->status;
            byte_count =
                ep0->dwc_ep.maxpacket - desc_sts.b.bytes;
        }
        else
        {
            desc_sts =
                core_if->dev_if->in_desc_addr->status;
            byte_count =
                ep0->dwc_ep.xfer_len - desc_sts.b.bytes;
        }

        ep0->dwc_ep.xfer_count += byte_count;
        ep0->dwc_ep.xfer_buff += byte_count;
        ep0->dwc_ep.dma_addr += byte_count;

        USB_PRINT_INFO6("do_setup_data_phase:%d-%d-%d-%d-%d-%d", ep0->dwc_ep.xfer_len, desc_sts.b.bytes,
                        byte_count, ep0->dwc_ep.xfer_count, core_if->dev_if->out_desc_addr->status.b.bytes,
                        core_if->dev_if->in_desc_addr->status.b.bytes);
        if (ep0->dwc_ep.xfer_count < ep0->dwc_ep.total_len)
        {
            dwc_otg_ep0_continue_transfer(GET_CORE_IF(pcd),
                                          &ep0->dwc_ep);
        }
        else if (ep0->dwc_ep.sent_zlp)
        {
            dwc_otg_ep0_continue_transfer(GET_CORE_IF(pcd),
                                          &ep0->dwc_ep);
            ep0->dwc_ep.sent_zlp = 0;
            //USB_PRINT_TRACE0("handle_ep0:"" CONTINUE TRANSFER sent zlp");
        }
        else
        {
            ep0_complete_request(ep0);
        }
    }

    return 0;
}

static int32_t do_setup_phase(dwc_otg_pcd_t *pcd, doepint_data_t doepint)
{
    dwc_otg_pcd_ep_t *ep0 = &pcd->ep0;
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    dwc_otg_pcd_request_t *req = ep0->cur_req;

    if (pcd->ep0state != EP0_IDLE)
    {
        if (req)
        {
            if (ep0->dwc_ep.xfer_count != ep0->dwc_ep.total_len &&
                pcd->ep0state == EP0_OUT_DATA_PHASE)
            {
                if (ep0->cur_req)
                {
                    memcpy((uint8_t *)&pcd->setup_pkt->req,
                           (uint8_t *)ep0->cur_req->urb.buf + ep0->dwc_ep.xfer_count, 8);
                }
            }
            req->urb.actual = ep0->dwc_ep.xfer_count;
            dwc_otg_request_done(ep0, req, -ECONNRESET);
            ep0->dwc_ep.start_xfer_buff = 0;
            ep0->dwc_ep.xfer_buff = 0;
            ep0->dwc_ep.xfer_len = 0;
        }
        pcd->ep0state = EP0_IDLE;
    }

    pcd->request_config = 0;
    pcd_setup(pcd);

    if (pcd->ep0state == EP0_IN_DATA_PHASE)
    {
        if (core_if->dma_desc_enable)
        {
            depctl_data_t depctl = {.d32 = 0 };
            depctl.b.snak = 1;
            DWC_MODIFY_REG32(&core_if->dev_if->out_ep_regs[0]->doepctl, 0, depctl.d32);
        }
        // ep0_out_start(core_if, pcd);
    }

    return 0;
}

static int32_t handle_ep0_in_complete_intr(dwc_otg_pcd_ep_t *ep0)
{
    dwc_otg_pcd_t *pcd = ep0->pcd;
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    USB_PRINT_INFO1("handle_ep0_in_complete_intr:%d", pcd->ep0state);
    if (pcd->ep0state == EP0_IN_DATA_PHASE)
    {
        do_setup_data_phase(pcd);
    }
    else if (pcd->ep0state == EP0_IN_STATUS_PHASE)
    {
//      ep0_complete_request(ep0);

        pcd->ep0state = EP0_IDLE;
        ep0->stopped = 1;
        ep0->dwc_ep.is_in = 0;  /* OUT for next SETUP */
        ep0_out_start(core_if, pcd);
    }

    return 0;
}

static int32_t handle_ep0_out_intrs(dwc_otg_pcd_ep_t *ep0)
{
    dwc_otg_pcd_t *pcd = ep0->pcd;
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    doepint_data_t doepint = {.d32 = 0};
    dwc_otg_dev_in_ep_regs_t *in_regs = core_if->dev_if->in_ep_regs[0];
//    dwc_otg_dev_out_ep_regs_t *out_regs = core_if->dev_if->out_ep_regs[0];
    depctl_data_t depctl = {.d32 = 0};
    doepint.d32 = dwc_otg_read_dev_out_ep_intr(core_if, &ep0->dwc_ep) & OUT_EP0_INTR_ALL;
    static bool steup_received = false;

    /* In case of DDMA look at SR bit to go to the Data Stage */
    USB_PRINT_INFO2("handle_ep0_out_intrs:0x%x, %d", doepint.d32, pcd->ep0state);
    if (core_if->dma_desc_enable)
    {
        dev_dma_desc_sts_t status = {.d32 = core_if->dev_if->setup_desc_addr[core_if->dev_if->setup_desc_index]->status.d32};
        if ((pcd->ep0state == EP0_OUT_STATUS_PHASE) ||
            (ep0->dwc_ep.xfer_count != ep0->dwc_ep.total_len
             && pcd->ep0state == EP0_OUT_DATA_PHASE))
        {
            status.d32 = core_if->dev_if->out_desc_addr->status.d32;
        }

        DWC_WRITE_REG32(&core_if->dev_if->out_ep_regs[0]->doepint, doepint.d32);

        switch (doepint.d32 & OUT_EP0_INTR_ALL)
        {
        case OUT_EP0_INTRS_CASE_A:
        case OUT_EP0_INTRS_CASE_E:
            {
                if (!status.b.sr) /*out data/status phase*/
                {
                    if (pcd->ep0state == EP0_OUT_DATA_PHASE)
                    {
                        do_setup_data_phase(pcd);
                    }
                    else if (pcd->ep0state == EP0_IN_DATA_PHASE) /*out status pahse*/
                    {
                        diepint_data_t diepint0 = {.d32 = 0};
                        diepint0.d32 = DWC_READ_REG32(&core_if->dev_if->
                                                      in_ep_regs[0]->diepint);

                        /* Clear IN xfercompl if set */
                        if (diepint0.b.xfercompl)
                        {
                            diepint0.d32 = 0;
                            diepint0.b.xfercompl = 1;
                            handle_ep0_in_complete_intr(ep0);
                            DWC_WRITE_REG32(&core_if->dev_if->
                                            in_ep_regs[0]->diepint, diepint0.d32);
                        }
                    }
                    else if (pcd->ep0state == EP0_OUT_STATUS_PHASE) /*out status phase done*/
                    {
                        pcd->ep0state = EP0_IDLE;
                        ep0_out_start(core_if, pcd);
                    }
                }
                else
                {
                    //For back-to-back setup
                    ep0_out_start(core_if, pcd);
                    steup_received = true;
                }
            }
            break;

        case OUT_EP0_INTRS_CASE_B:
        case OUT_EP0_INTRS_CASE_C:
            if (doepint.b.xfercompl)
            {
                if (status.b.sr)
                {
                    steup_received = true;
                }
            }

            if (steup_received)
            {
                do_setup_phase(pcd, doepint);
                steup_received = false;
            }
            break;

        case OUT_EP0_INTRS_CASE_D:
            {
                depctl.d32 = DWC_READ_REG32(&in_regs->diepctl);
                depctl.b.cnak = 1;
                DWC_WRITE_REG32(&in_regs->diepctl, depctl.d32);
            }
            break;

        default:
            return  -EOPNOTSUPP;
        }
    }
    return 0;
}


int32_t dwc_otg_pcd_handle_out_epn_intr(dwc_otg_pcd_ep_t *ep, uint8_t epnum)
{
#define CLEAR_OUT_EP_INTR(__core_if,__epnum,__intr) \
    do { \
        doepint_data_t doepint = {.d32=0}; \
        doepint.b.__intr = 1; \
        DWC_WRITE_REG32(&__core_if->dev_if->out_ep_regs[__epnum]->doepint, \
                        doepint.d32); \
    } while (0)
    dwc_otg_pcd_t *pcd = ep->pcd;
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    dwc_ep_t *dwc_ep = &ep->dwc_ep;
    doepint_data_t doepint = {.d32 = dwc_otg_read_dev_out_ep_intr(core_if, dwc_ep)};

    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_OUT_INT);

    int32_t ret = 0;

    if (dbg)
    {
        USB_PRINT_INFO1("dwc_otg_pcd_handle_out_ep_intr:"" doepint = 0x%08x",
                        doepint.d32);
    }


    if (epnum == 0 && (doepint.d32 & OUT_EP0_INTR_ALL))
    {
        handle_ep0_out_intrs(ep);
        doepint.d32 &= (~OUT_EP0_INTR_ALL);
    }
    /* Transfer complete */
    if (doepint.b.xfercompl)
    {
        CLEAR_OUT_EP_INTR(core_if, epnum, xfercompl);
        //USB_PRINT_TRACE1("dwc_otg_pcd_handle_out_ep_intr:"
        //                 " detect transfer complete at EP%d,"
        //                 "data was move to ext mem from FIFO", epnum);
        if (dwc_ep->type == DWC_OTG_EP_TYPE_ISOC)
        {
            USB_PRINT_WARN0("dwc_otg_pcd_handle_out_ep_intr: ISO Should be handle in irq");
        }
        else
        {
            // bulk or intrrupt
            /* bulk/interrupt out donot NAK automatically even when ep is disabled in ddma mode
            set nak firstly in  xfercompl interrupt, nak will be cleared when ep is enabled again
            This is only a workaround
            */
            if (core_if->dma_desc_enable)
            {
                depctl_data_t depctl = {.d32 = 0 };
                depctl.b.snak = 1;
                DWC_MODIFY_REG32(&core_if->dev_if->out_ep_regs[dwc_ep->num]->doepctl, 0, depctl.d32);
            }
            complete_ep(ep);
        }
    }


//            if (doepint.b.stsphsercvd)
//            {
//                //USB_PRINT_TRACE0("dwc_otg_pcd_handle_out_ep_intr:"" stsphsercvd = 1");
//                //deptsiz0_data_t deptsiz;
//                CLEAR_OUT_EP_INTR(core_if, epnum, stsphsercvd);
//                //deptsiz.d32 =
//                //  DWC_READ_REG32(&core_if->dev_if->
//                //  out_ep_regs[0]->doeptsiz);

//                if ((core_if->dma_desc_enable)
//                    || (core_if->dma_enable && core_if->snpsid >= OTG_CORE_REV_3_00a))
//                {
//                    do_setup_in_status_phase(pcd);
//                }
//            }

    /* Endpoint disable      */
    if (doepint.b.epdisabled)
    {
        USB_PRINT_WARN0("dwc_otg_pcd_handle_out_ep_intr:"" Endpoint disable ");
        /* Clear the bit in DOEPINTn for this interrupt */
        CLEAR_OUT_EP_INTR(core_if, epnum, epdisabled);

        if (ep->dwc_ep.type == DWC_OTG_EP_TYPE_ISOC)
        {
            dctl_data_t dctl;
            //gintmsk_data_t intr_mask = {.d32 = 0};
//                    dwc_otg_pcd_request_t *req = 0;

            dctl.d32 = DWC_READ_REG32(&core_if->dev_if->dev_global_regs->dctl);
            dctl.b.cgoutnak = 1;
            DWC_WRITE_REG32(&core_if->dev_if->dev_global_regs->dctl,
                            dctl.d32);

            //intr_mask.d32 = 0;
            //intr_mask.b.incomplisoout = 1;

            /* Get any pending requests */
//                    if (!DWC_CIRCLEQ_EMPTY(&ep->queue))
//                    {
//                        req = DWC_CIRCLEQ_FIRST(&ep->queue);
//                        if (!req)
//                        {
//                            if (dbg)
//                            {
//                                USB_PRINT_TRACE1("dwc_otg_pcd_handle_out_ep_intr:"
//                                                 " complete_ep 0x%p, req = NULL!", ep);
//                            }
//                        }
//                        else
//                        {
//                            dwc_otg_request_done(ep, req, 0);
//                            start_next_request(ep);
//                        }
//                    }
//                    else
//                    {
//                        if (dbg)
//                        {
//                            USB_PRINT_TRACE1("dwc_otg_pcd_handle_out_ep_intr:"
//                                             " complete_ep 0x%p, ep->queue empty!", ep);
//                        }
//                    }
        }
    }

    /* AHB Error */
    if (doepint.b.ahberr)
    {
        USB_PRINT_ERROR2("dwc_otg_pcd_handle_out_ep_intr:"" EP%d OUT AHB Error, DEPDMA=0x%08x",
                         epnum, core_if->dev_if->out_ep_regs[epnum]->doepdma);
        CLEAR_OUT_EP_INTR(core_if, epnum, ahberr);
    }

//            /* Setup Phase Done (contorl EPs) */
//            if (doepint.b.setup)
//            {
//#ifdef DEBUG_EP0
//                USB_PRINT_TRACE1("dwc_otg_pcd_handle_out_ep_intr:"" EP%d SETUP Done", epnum);

//#endif
//                CLEAR_OUT_EP_INTR(core_if, epnum, setup);
//                handle_ep0(pcd);
//            }

    /** OUT EP BNA Intr */
    if (doepint.b.bna)
    {
        USB_PRINT_WARN2("dwc_otg_pcd_handle_out_ep_intr:"" OUT EP %u type %u BNA Intr ",
                        epnum, dwc_ep->type);
        CLEAR_OUT_EP_INTR(core_if, epnum, bna);
        if (core_if->dma_desc_enable)
        {
#ifdef DWC_EN_ISOC
            if (dwc_ep->type == DWC_OTG_EP_TYPE_ISOC)
            {
                /*
                 * This checking is performed to prevent first "false" BNA
                 * handling occuring right after reconnect
                 */
                if (dwc_ep->next_frame != 0xffffffff)
                {
                    dwc_otg_pcd_handle_iso_bna(ep);
                }
            }
            else
#endif              /* DWC_EN_ISOC */
            {
                dwc_otg_pcd_handle_noniso_bna(ep);
            }
        }
    }

    /* Babble Interrupt */
    if (doepint.b.babble)
    {
        USB_PRINT_ERROR1("dwc_otg_pcd_handle_out_ep_intr:"" EP%d OUT Babble", epnum);
        handle_out_ep_babble_intr(pcd, epnum);
        CLEAR_OUT_EP_INTR(core_if, epnum, babble);
    }

    if (doepint.b.outtknepdis)
    {
        USB_PRINT_WARN1("dwc_otg_pcd_handle_out_ep_intr:"
                        " EP%d OUT Token received when EP is disabled",
                        epnum);
        if (ep->dwc_ep.type == DWC_OTG_EP_TYPE_ISOC)
        {
            if (core_if->dma_desc_enable)
            {
                if (!ep->dwc_ep.iso_transfer_started)
                {
                    ep->dwc_ep.frame_num = core_if->frame_num;
                    dwc_otg_pcd_start_iso_ddma(core_if, ep);

                }
            }
            else
            {
                doepmsk_data_t doepmsk = {.d32 = 0};
                ep->dwc_ep.frame_num = core_if->frame_num;
                if (ep->dwc_ep.bInterval > 1)
                {
                    depctl_data_t depctl;
                    depctl.d32 = DWC_READ_REG32(&core_if->dev_if->out_ep_regs[epnum]->doepctl);
                    if (ep->dwc_ep.frame_num & 0x1)
                    {
                        depctl.b.setd1pid = 1;
                        depctl.b.setd0pid = 0;
                    }
                    else
                    {
                        depctl.b.setd0pid = 1;
                        depctl.b.setd1pid = 0;
                    }
                    DWC_WRITE_REG32(&core_if->dev_if->out_ep_regs[epnum]->doepctl, depctl.d32);
                }

                start_next_request(ep);
                doepmsk.b.outtknepdis = 1;
                DWC_MODIFY_REG32(&core_if->dev_if->dev_global_regs->doepmsk,
                                 doepmsk.d32, 0);
            }
        }
        CLEAR_OUT_EP_INTR(core_if, epnum, outtknepdis);
    }

    /* NAK Interrutp */
    if (doepint.b.nak)
    {
        if (dbg)
        {
            USB_PRINT_TRACE1("dwc_otg_pcd_handle_out_ep_intr:"" EP%d OUT NAK", epnum);
        }
        handle_out_ep_nak_intr(pcd, epnum);
        CLEAR_OUT_EP_INTR(core_if, epnum, nak);
    }
    /* NYET Interrutp */
    if (doepint.b.nyet)
    {
        if (dbg)
        {
            USB_PRINT_TRACE1("dwc_otg_pcd_handle_out_ep_intr:"" EP%d OUT NYET", epnum);
        }
        handle_out_ep_nyet_intr(pcd, epnum);
        CLEAR_OUT_EP_INTR(core_if, epnum, nyet);
    }

    return ret;
}

/**
 * This interrupt indicates that an OUT EP has a pending Interrupt.
 * The sequence for handling the OUT EP interrupt is shown below:
 * -#   Read the Device All Endpoint Interrupt register
 * -#   Repeat the following for each OUT EP interrupt bit set (from
 *      LSB to MSB).
 * -#   Read the Device Endpoint Interrupt (DOEPINTn) register
 * -#   If "Transfer Complete" call the request complete function
 * -#   If "Endpoint Disabled" complete the EP disable procedure.
 * -#   If "AHB Error Interrupt" log error
 * -#   If "Setup Phase Done" process Setup Packet (See Standard USB
 *      Command Processing)
 */
int32_t dwc_otg_pcd_handle_out_ep_intr(dwc_otg_pcd_t *pcd)
{
    uint32_t ep_intr;
    uint32_t epnum = 0;
    dwc_otg_pcd_ep_t *ep;
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    dwc_otg_dev_if_t *dev_if = core_if->dev_if;

    ep_intr = dwc_otg_read_dev_all_out_ep_intr(core_if);
    for (; epnum <= dev_if->num_out_eps; epnum++)
    {
        if (ep_intr & (1 << epnum))
        {
            ep = get_out_ep(pcd, epnum);
            if (epnum == 0)
            {
                dwc_otg_pcd_handle_out_epn_intr(ep, 0);
            }
            else
            {
                if (ep->isr_handler)
                {
                    ep->isr_handler(ep, epnum);
                }
            }
        }
    }

    return 0;

#undef CLEAR_OUT_EP_INTR
}

#ifdef UNREFERENCE_CODE
int drop_transfer(uint32_t trgt_fr, uint32_t curr_fr, uint8_t frm_overrun)
{
    int retval = 0;
    if (!frm_overrun && curr_fr >= trgt_fr)
    {
        retval = 1;
    }
    else if (frm_overrun
             && (curr_fr >= trgt_fr && ((curr_fr - trgt_fr) < 0x3FFF / 2)))
    {
        retval = 1;
    }
    return retval;
}
#endif

#if !DMA_DESC_ENABLE
/**
 * Incomplete ISO IN Transfer Interrupt.
 * This interrupt indicates one of the following conditions occurred
 * while transmitting an ISOC transaction.
 * - Corrupted IN Token for ISOC EP.
 * - Packet not complete in FIFO.
 * The follow actions will be taken:
 *  -#  Determine the EP
 *  -#  Set incomplete flag in dwc_ep structure
 *  -#  Disable EP; when "Endpoint Disabled" interrupt is received
 *      Flush FIFO
 */
int32_t dwc_otg_pcd_handle_incomplete_isoc_in_intr(dwc_otg_pcd_t *pcd)
{
    gintsts_data_t gintsts;

    USB_PRINT_TRACE0("dwc_otg_pcd_handle_incomplete_isoc_in_intr:"" Incomplete ISO IN");


#ifdef DWC_EN_ISOC
    dwc_otg_dev_if_t *dev_if;
    deptsiz_data_t deptsiz = {.d32 = 0 };
    depctl_data_t depctl = {.d32 = 0 };
    dsts_data_t dsts = {.d32 = 0 };
    dwc_ep_t *dwc_ep;
    int i;

    dev_if = GET_CORE_IF(pcd)->dev_if;

    for (i = 1; i <= dev_if->num_in_eps; ++i)
    {
        dwc_ep = &pcd->in_ep[i].dwc_ep;
        if (dwc_ep->active && dwc_ep->type == DWC_OTG_EP_TYPE_ISOC)
        {
            deptsiz.d32 =
                DWC_READ_REG32(&dev_if->in_ep_regs[i]->dieptsiz);
            depctl.d32 =
                DWC_READ_REG32(&dev_if->in_ep_regs[i]->diepctl);

            if (depctl.b.epdis && deptsiz.d32)
            {
                set_current_pkt_info(GET_CORE_IF(pcd), dwc_ep);
                if (dwc_ep->cur_pkt >= dwc_ep->pkt_cnt)
                {
                    dwc_ep->cur_pkt = 0;
                    dwc_ep->proc_buf_num =
                        (dwc_ep->proc_buf_num ^ 1) & 0x1;

                    if (dwc_ep->proc_buf_num)
                    {
                        dwc_ep->cur_pkt_addr =
                            dwc_ep->xfer_buff1;
                        dwc_ep->cur_pkt_dma_addr =
                            dwc_ep->dma_addr1;
                    }
                    else
                    {
                        dwc_ep->cur_pkt_addr =
                            dwc_ep->xfer_buff0;
                        dwc_ep->cur_pkt_dma_addr =
                            dwc_ep->dma_addr0;
                    }

                }

                dsts.d32 = DWC_READ_REG32(&GET_CORE_IF(pcd)->dev_if->dev_global_regs->dsts);
                dwc_ep->next_frame = dsts.b.soffn;

                dwc_otg_iso_ep_start_frm_transfer(GET_CORE_IF
                                                  (pcd),
                                                  dwc_ep);
            }
        }
    }

#else
    depctl_data_t depctl = {.d32 = 0 };
    dwc_ep_t *dwc_ep;
    dwc_otg_dev_if_t *dev_if;
    int i;
    dev_if = GET_CORE_IF(pcd)->dev_if;



    for (i = 1; i <= dev_if->num_in_eps; ++i)
    {
        dwc_ep = &pcd->in_ep[i - 1].dwc_ep;
        depctl.d32 =
            DWC_READ_REG32(&dev_if->in_ep_regs[i]->diepctl);
        if (depctl.b.epena && dwc_ep->type == DWC_OTG_EP_TYPE_ISOC)
        {
            if (drop_transfer(dwc_ep->frame_num, GET_CORE_IF(pcd)->frame_num,
                              dwc_ep->frm_overrun))
            {
                depctl.d32 = DWC_READ_REG32(&dev_if->in_ep_regs[i]->diepctl);
                depctl.b.snak = 1;
                depctl.b.epdis = 1;
                DWC_MODIFY_REG32(&dev_if->in_ep_regs[i]->diepctl, depctl.d32, depctl.d32);
            }
        }
    }

    /*intr_mask.b.incomplisoin = 1;
       DWC_MODIFY_REG32(&GET_CORE_IF(pcd)->core_global_regs->gintmsk,
       intr_mask.d32, 0);    */
#endif //DWC_EN_ISOC

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.incomplisoin = 1;
    DWC_WRITE_REG32(&GET_CORE_IF(pcd)->core_global_regs->gintsts,
                    gintsts.d32);

    return 1;
}

/**
 * Incomplete ISO OUT Transfer Interrupt.
 *
 * This interrupt indicates that the core has dropped an ISO OUT
 * packet. The following conditions can be the cause:
 * - FIFO Full, the entire packet would not fit in the FIFO.
 * - CRC Error
 * - Corrupted Token
 * The follow actions will be taken:
 *  -#  Determine the EP
 *  -#  Set incomplete flag in dwc_ep structure
 *  -#  Read any data from the FIFO
 *  -#  Disable EP. When "Endpoint Disabled" interrupt is received
 *      re-enable EP.
 */
int32_t dwc_otg_pcd_handle_incomplete_isoc_out_intr(dwc_otg_pcd_t *pcd)
{

    gintsts_data_t gintsts;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_IMCOMP_ISOOUT_INT);

    //USB_PRINT_TRACE0("dwc_otg_pcd_handle_incomplete_isoc_out_intr:"" ++");

#ifdef DWC_EN_ISOC
    dwc_otg_dev_if_t *dev_if;
    deptsiz_data_t deptsiz = {.d32 = 0 };
    depctl_data_t depctl = {.d32 = 0 };
    dsts_data_t dsts = {.d32 = 0 };
    dwc_ep_t *dwc_ep;
    int i;

    dev_if = GET_CORE_IF(pcd)->dev_if;

    for (i = 1; i <= dev_if->num_out_eps; ++i)
    {
        dwc_ep = &pcd->in_ep[i].dwc_ep;
        if (pcd->out_ep[i].dwc_ep.active &&
            pcd->out_ep[i].dwc_ep.type == DWC_OTG_EP_TYPE_ISOC)
        {
            deptsiz.d32 =
                DWC_READ_REG32(&dev_if->out_ep_regs[i]->doeptsiz);
            depctl.d32 =
                DWC_READ_REG32(&dev_if->out_ep_regs[i]->doepctl);
            if (dbg)
            {
                USB_PRINT_TRACE3("dwc_otg_pcd_handle_incomplete_isoc_out_intr:"
                                 " ep%d, deptsiz = %x,depctl = %x",
                                 i, deptsiz.d32, depctl.d32);
            }

            if (depctl.b.epdis && deptsiz.d32)
            {
                if (dbg)
                {

                    USB_PRINT_TRACE1("dwc_otg_pcd_handle_incomplete_isoc_out_intr:"
                                     "iso ep%d is in disable state",
                                     i);
                }

                set_current_pkt_info(GET_CORE_IF(pcd),
                                     &pcd->out_ep[i].dwc_ep);
                if (dwc_ep->cur_pkt >= dwc_ep->pkt_cnt)
                {
                    dwc_ep->cur_pkt = 0;
                    dwc_ep->proc_buf_num =
                        (dwc_ep->proc_buf_num ^ 1) & 0x1;

                    if (dwc_ep->proc_buf_num)
                    {
                        dwc_ep->cur_pkt_addr =
                            dwc_ep->xfer_buff1;
                        dwc_ep->cur_pkt_dma_addr =
                            dwc_ep->dma_addr1;
                    }
                    else
                    {
                        dwc_ep->cur_pkt_addr =
                            dwc_ep->xfer_buff0;
                        dwc_ep->cur_pkt_dma_addr =
                            dwc_ep->dma_addr0;
                    }

                }

                dsts.d32 =
                    DWC_READ_REG32(&GET_CORE_IF(pcd)->dev_if->dev_global_regs->dsts);
                dwc_ep->next_frame = dsts.b.soffn;

                dwc_otg_iso_ep_start_frm_transfer(GET_CORE_IF
                                                  (pcd),
                                                  dwc_ep);
            }
        }
    }
#else
    /** @todo implement ISR */
    gintmsk_data_t intr_mask = {.d32 = 0 };
    dwc_otg_core_if_t *core_if;
    //deptsiz_data_t deptsiz = {.d32 = 0 };
    depctl_data_t depctl = {.d32 = 0 };
    dctl_data_t dctl = {.d32 = 0 };
    dwc_ep_t *dwc_ep = NULL;
    int i;
    core_if = GET_CORE_IF(pcd);

    for (i = 0; i < core_if->dev_if->num_out_eps; ++i)
    {
        dwc_ep = &pcd->out_ep[i].dwc_ep;
        depctl.d32 =
            DWC_READ_REG32(&core_if->dev_if->out_ep_regs[dwc_ep->num]->doepctl);
        if (depctl.b.epena && depctl.b.dpid == (core_if->frame_num & 0x1))
        {
            core_if->dev_if->isoc_ep = dwc_ep;
            //deptsiz.d32 =
            //      DWC_READ_REG32(&core_if->dev_if->out_ep_regs[dwc_ep->num]->doeptsiz);
            break;
        }
    }
    dctl.d32 = DWC_READ_REG32(&core_if->dev_if->dev_global_regs->dctl);
    gintsts.d32 = DWC_READ_REG32(&core_if->core_global_regs->gintsts);
    intr_mask.d32 = DWC_READ_REG32(&core_if->core_global_regs->gintmsk);

    if (!intr_mask.b.goutnakeff)
    {
        /* Unmask it */
        intr_mask.b.goutnakeff = 1;
        DWC_WRITE_REG32(&core_if->core_global_regs->gintmsk, intr_mask.d32);
    }
    if (!gintsts.b.goutnakeff)
    {
        dctl.b.sgoutnak = 1;
    }
    DWC_WRITE_REG32(&core_if->dev_if->dev_global_regs->dctl, dctl.d32);

    depctl.d32 = DWC_READ_REG32(&core_if->dev_if->out_ep_regs[dwc_ep->num]->doepctl);
    if (depctl.b.epena)
    {
        depctl.b.epdis = 1;
        depctl.b.snak = 1;
    }
    DWC_WRITE_REG32(&core_if->dev_if->out_ep_regs[dwc_ep->num]->doepctl, depctl.d32);

    intr_mask.d32 = 0;
    intr_mask.b.incomplisoout = 1;

#endif /* DWC_EN_ISOC */

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.incomplisoout = 1;
    DWC_WRITE_REG32(&GET_CORE_IF(pcd)->core_global_regs->gintsts,
                    gintsts.d32);

    //USB_PRINT_TRACE0("dwc_otg_pcd_handle_incomplete_isoc_out_intr:"
    //                 " END ");
    return 1;
}
#endif // !1
/**
 * This function handles the Global IN NAK Effective interrupt.
 *
 */
int32_t dwc_otg_pcd_handle_in_nak_effective(dwc_otg_pcd_t *pcd)
{
    dwc_otg_dev_if_t *dev_if = GET_CORE_IF(pcd)->dev_if;
    depctl_data_t diepctl = {.d32 = 0 };
    gintmsk_data_t intr_mask = {.d32 = 0 };
    gintsts_data_t gintsts;
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    int i;

    /* Disable all active IN EPs */
    for (i = 0; i <= dev_if->num_in_eps; i++)
    {
        diepctl.d32 = DWC_READ_REG32(&dev_if->in_ep_regs[i]->diepctl);
        if (!(diepctl.b.eptype & 1) && diepctl.b.epena)
        {
            if (core_if->start_predict > 0)
            {
                core_if->start_predict++;
            }
            diepctl.b.epdis = 1;
            diepctl.b.snak = 1;
            DWC_WRITE_REG32(&dev_if->in_ep_regs[i]->diepctl, diepctl.d32);
        }
    }


    /* Disable the Global IN NAK Effective Interrupt */
    intr_mask.b.ginnakeff = 1;
    DWC_MODIFY_REG32(&GET_CORE_IF(pcd)->core_global_regs->gintmsk,
                     intr_mask.d32, 0);

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.ginnakeff = 1;
    DWC_WRITE_REG32(&GET_CORE_IF(pcd)->core_global_regs->gintsts,
                    gintsts.d32);
    //SB_PRINT_TRACE0("dwc_otg_pcd_handle_in_nak_effective:""  END");
    return 1;
}

/**
 * OUT NAK Effective.
 *
 */
int32_t dwc_otg_pcd_handle_out_nak_effective(dwc_otg_pcd_t *pcd)
{
    dwc_otg_dev_if_t *dev_if = GET_CORE_IF(pcd)->dev_if;
    gintmsk_data_t intr_mask = {.d32 = 0 };
    gintsts_data_t gintsts;
    depctl_data_t doepctl;

    /* Disable the Global OUT NAK Effective Interrupt */
    intr_mask.b.goutnakeff = 1;
    DWC_MODIFY_REG32(&GET_CORE_IF(pcd)->core_global_regs->gintmsk,
                     intr_mask.d32, 0);


    /* We come here from Incomplete ISO OUT handler */
    if (dev_if->isoc_ep)
    {
        dwc_ep_t *dwc_ep = (dwc_ep_t *) dev_if->isoc_ep;
        uint32_t epnum = dwc_ep->num;
        //doepint_data_t doepint;
        //doepint.d32 =
        //    DWC_READ_REG32(&dev_if->out_ep_regs[dwc_ep->num]->doepint);
        dev_if->isoc_ep = NULL;

        doepctl.d32 = DWC_READ_REG32(&dev_if->out_ep_regs[epnum]->doepctl);
        USB_PRINT_TRACE1("dwc_otg_pcd_handle_out_nak_effective:""Before disable DOEPCTL = %08x",
                         doepctl.d32);

        if (doepctl.b.epena)
        {
            doepctl.b.epdis = 1;
            doepctl.b.snak = 1;
        }
        DWC_WRITE_REG32(&dev_if->out_ep_regs[epnum]->doepctl,
                        doepctl.d32);
        return 1;
    }
    else
    {
        //DWC_PRINTF("INTERRUPT Handler not implemented for Global OUT NAK Effective");

    }

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.goutnakeff = 1;
    DWC_WRITE_REG32(&GET_CORE_IF(pcd)->core_global_regs->gintsts,
                    gintsts.d32);
    //USB_PRINT_TRACE0("dwc_otg_pcd_handle_out_nak_effective:"" END");

    return 1;
}


/**
 * Dwc_otg_pcd_intrerrupt handler.
 *
 * The PCD handles the device interrupts.  Many conditions can cause a
 * device interrupt. When an interrupt occurs, the device interrupt
 * service routine determines the cause of the interrupt and
 * dispatches handling to the appropriate function. These interrupt
 * handling functions are described below.
 *
 * All interrupt registers are processed from LSB to MSB.
 *
 */
USB_USER_SPEC_SECTION
int32_t dwc_otg_pcd_handle_intr(dwc_otg_pcd_t *pcd)
{
    //uint32_t gintsts, gintmsk;
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
#ifdef VERBOSE
    dwc_otg_core_global_regs_t *global_regs = core_if->core_global_regs;
#endif
    gintsts_data_t gintr_status;
    int32_t retval = 0;
#ifndef _BBLITE_DCUT_ENABLE_ISO_IRQ_
    PUSB_OTG_DRV_ADP pUsbOtgDrvAdp = &g_usb_otg_drv_adp;

    g_intr_type = (T_USB_INTR_TYPE)os_task_signal_recv(pUsbOtgDrvAdp->OTGTask, 0xFFFFFFFFUL);
    //USB_PRINT_TRACE0("dwc_otg_pcd_handle_intr:"" ++");
#endif

#ifdef VERBOSE
    uint32_t gintsts, gintmsk;
    gintsts = DWC_READ_REG32(&global_regs->gintsts);
    gintmsk = DWC_READ_REG32(&global_regs->gintmsk);
    USB_PRINT_TRACE3("dwc_otg_pcd_handle_intr:"
                     " gintsts=%08x,  gintmsk=%08x, gintsts&gintmsk = %08x",
                     gintsts, gintmsk, gintsts & gintmsk);
#endif
    if (dwc_otg_is_device_mode(core_if))
    {
        gintr_status.d32 = dwc_otg_read_core_intr(core_if);

        if (gintr_status.b.sofintr)
        {
            retval |= dwc_otg_pcd_handle_sof_intr(pcd);
        }
        if (gintr_status.b.rxstsqlvl)
        {
            retval |=
                dwc_otg_pcd_handle_rx_status_q_level_intr(pcd);
        }
        if (gintr_status.b.nptxfempty)
        {
            retval |= dwc_otg_pcd_handle_np_tx_fifo_empty_intr(pcd);
        }
        if (gintr_status.b.goutnakeff)
        {
            retval |= dwc_otg_pcd_handle_out_nak_effective(pcd);
        }
        if (gintr_status.b.i2cintr)
        {
            USB_PRINT_ERROR0("dwc_otg_pcd_handle_intr:"" call dwc_otg_pcd_handle_i2c_intr");
        }
        if (gintr_status.b.erlysuspend)
        {
            retval |= dwc_otg_pcd_handle_early_suspend_intr(pcd);
        }


        if (gintr_status.b.usbreset)
        {
            retval |= dwc_otg_pcd_handle_usb_reset_intr(pcd);
        }
        if (gintr_status.b.enumdone)
        {
            retval |= dwc_otg_pcd_handle_enum_done_intr(pcd);
        }
        if (gintr_status.b.isooutdrop)
        {
            retval |=
                dwc_otg_pcd_handle_isoc_out_packet_dropped_intr(pcd);
        }
        if (gintr_status.b.eopframe)
        {
            retval |=
                dwc_otg_pcd_handle_end_periodic_frame_intr(pcd);
        }
        if (gintr_status.b.inepint)
        {
            if (!core_if->multiproc_int_enable)
            {
                retval |= dwc_otg_pcd_handle_in_ep_intr(pcd);
            }
        }
        if (gintr_status.b.outepintr)
        {
            if (!core_if->multiproc_int_enable)
            {
                retval |= dwc_otg_pcd_handle_out_ep_intr(pcd);
            }
        }

        if (gintr_status.b.epmismatch)
        {
            retval |= dwc_otg_pcd_handle_ep_mismatch_intr(pcd);
        }
        if (gintr_status.b.fetsusp)
        {
            retval |= dwc_otg_pcd_handle_ep_fetsusp_intr(pcd);
        }
        if (gintr_status.b.ginnakeff)
        {
            retval |= dwc_otg_pcd_handle_in_nak_effective(pcd);
        }

#if !DMA_DESC_ENABLE
        if (gintr_status.b.incomplisoin)
        {
            retval |=
                dwc_otg_pcd_handle_incomplete_isoc_in_intr(pcd);
        }
        if (gintr_status.b.incomplisoout)
        {
            retval |=
                dwc_otg_pcd_handle_incomplete_isoc_out_intr(pcd);
        }
#endif
        /* In MPI mode Device Endpoints interrupts are asserted
         * without setting outepintr and inepint bits set, so these
         * Interrupt handlers are called without checking these bit-fields
         */
        if (core_if->multiproc_int_enable)
        {

        }
#ifdef VERBOSE
        USB_PRINT_TRACE1("dwc_otg_pcd_handle_intr: end gintsts=%0x",
                         DWC_READ_REG32(&global_regs->gintsts));
#endif
    }
    //USB_PRINT_TRACE1("dwc_otg_pcd_handle_intr:"" END, retval = %d", retval);
    return retval;
}

#endif
#endif /* DWC_HOST_ONLY */

#endif //#ifdef OTG_IP_EN

