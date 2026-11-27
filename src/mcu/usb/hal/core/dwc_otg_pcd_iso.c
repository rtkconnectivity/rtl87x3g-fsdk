#include <string.h>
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
#include "core_capacity_int.h"

#include "trace.h"
#include "dwc_otg_driver.h"
#include "os_sync.h"

extern uint16_t g_otg_debug_selection;
extern dwc_otg_device_t    g_otg_device;

extern dwc_otg_pcd_ep_t *get_ep_from_handle(dwc_otg_pcd_t *pcd, void *handle);
/**
 * This function sets latest iso packet information(DDMA mode)
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param dwc_ep The EP to start the transfer on.
 *
 */
RAM_TEXT_SECTION
void set_ddma_iso_pkts_info(dwc_otg_core_if_t *core_if,
                            dwc_ep_t *dwc_ep)
{
    dwc_otg_dev_dma_desc_t *dma_desc;
    dev_dma_desc_sts_t sts = {.d32 = 0 };
    iso_pkt_info_t *iso_packet;
    uint32_t data_per_desc;
    uint32_t offset;
    int i, j;

    iso_packet = dwc_ep->pkt_info;

    /** Reinit closed DMA Descriptors*/
    /** ISO OUT EP */
    if (dwc_ep->is_in == 0)
    {
        dma_desc =
            dwc_ep->iso_desc_addr +
            dwc_ep->desc_cnt * dwc_ep->proc_buf_num;
        offset = 0;

        for (i = 0; i < dwc_ep->desc_cnt - dwc_ep->pkt_per_frm;
             i += dwc_ep->pkt_per_frm)
        {
            for (j = 0; j < dwc_ep->pkt_per_frm; ++j)
            {
                data_per_desc =
                    ((j + 1) * dwc_ep->maxpacket > dwc_ep->data_per_frame) ? dwc_ep->data_per_frame -
                    j * dwc_ep->maxpacket : dwc_ep->maxpacket;
                data_per_desc +=
                    (data_per_desc % 4) ? (4 -
                                           data_per_desc %
                                           4) : 0;

                sts.d32 = dma_desc->status.d32;

                /* Write status in iso_packet_decsriptor  */
                iso_packet->status =
                    sts.b_iso_out.rxsts +
                    (sts.b_iso_out.bs ^ BS_DMA_DONE);
                if (iso_packet->status)
                {
                    iso_packet->status = -DWC_E_NO_DATA;
                }

                /* Received data length */
                if (!sts.b_iso_out.rxbytes)
                {
                    iso_packet->length =
                        data_per_desc -
                        sts.b_iso_out.rxbytes;
                }
                else
                {
//                    iso_packet->length =
//                        data_per_desc -
//                        sts.b_iso_out.rxbytes + (4 -
//                                                 dwc_ep->data_per_frame
//                                                 % 4);
                    iso_packet->length =
                        data_per_desc -
                        sts.b_iso_out.rxbytes;
                }

                iso_packet->offset = offset;

                offset += data_per_desc;
                dma_desc++;
                iso_packet++;
            }
//            USB_PRINT_INFO4("set_ddma_iso_pkts_info, dma idx:%d, sts:%x %d, data_per_desc:%d", i, sts.d32,
//                            sts.b_iso_out.rxbytes, data_per_desc);
        }

        for (j = 0; j < dwc_ep->pkt_per_frm - 1; ++j)
        {
            data_per_desc =
                ((j + 1) * dwc_ep->maxpacket >
                 dwc_ep->data_per_frame) ? dwc_ep->data_per_frame -
                j * dwc_ep->maxpacket : dwc_ep->maxpacket;
            data_per_desc +=
                (data_per_desc % 4) ? (4 - data_per_desc % 4) : 0;

            sts.d32 = dma_desc->status.d32;

            /* Write status in iso_packet_decsriptor  */
            iso_packet->status =
                sts.b_iso_out.rxsts +
                (sts.b_iso_out.bs ^ BS_DMA_DONE);
            if (iso_packet->status)
            {
                iso_packet->status = -DWC_E_NO_DATA;
            }

            /* Received data length */
            iso_packet->length =
                dwc_ep->data_per_frame - sts.b_iso_out.rxbytes;

            iso_packet->offset = offset;

            offset += data_per_desc;
            iso_packet++;
            dma_desc++;

        }

        sts.d32 = dma_desc->status.d32;

        /* Write status in iso_packet_decsriptor  */
        iso_packet->status =
            sts.b_iso_out.rxsts + (sts.b_iso_out.bs ^ BS_DMA_DONE);
        if (iso_packet->status)
        {
            iso_packet->status = -DWC_E_NO_DATA;
        }
        /* Received data length */
        if (!sts.b_iso_out.rxbytes)
        {
            iso_packet->length =
                dwc_ep->data_per_frame - sts.b_iso_out.rxbytes;
        }
        else
        {
//            iso_packet->length =
//                dwc_ep->data_per_frame - sts.b_iso_out.rxbytes +
//                (4 - dwc_ep->data_per_frame % 4);
            data_per_desc =
                ((j + 1) * dwc_ep->maxpacket > dwc_ep->data_per_frame) ? dwc_ep->data_per_frame -
                j * dwc_ep->maxpacket : dwc_ep->maxpacket;
            data_per_desc +=
                (data_per_desc % 4) ? (4 -
                                       data_per_desc %
                                       4) : 0;
            iso_packet->length =
                data_per_desc - sts.b_iso_out.rxbytes;
        }

        iso_packet->offset = offset;
    }
    else
    {
        /** ISO IN EP */

        dma_desc =
            dwc_ep->iso_desc_addr +
            dwc_ep->desc_cnt * dwc_ep->proc_buf_num;

        for (i = 0; i < dwc_ep->desc_cnt - 1; i++)
        {
            sts.d32 = dma_desc->status.d32;

            /* Write status in iso packet descriptor */
            iso_packet->status =
                sts.b_iso_in.txsts +
                (sts.b_iso_in.bs ^ BS_DMA_DONE);
            if (iso_packet->status != 0)
            {
                iso_packet->status = -DWC_E_NO_DATA;

            }
            /* Bytes has been transfered */
            iso_packet->length =
                dwc_ep->data_per_frame - sts.b_iso_in.txbytes;

            dma_desc++;
            iso_packet++;
        }

        sts.d32 = dma_desc->status.d32;
        while (sts.b_iso_in.bs == BS_DMA_BUSY)
        {
            sts.d32 = dma_desc->status.d32;
        }

        /* Write status in iso packet descriptor ??? do be done with ERROR codes */
        iso_packet->status =
            sts.b_iso_in.txsts + (sts.b_iso_in.bs ^ BS_DMA_DONE);
        if (iso_packet->status != 0)
        {
            iso_packet->status = -DWC_E_NO_DATA;
        }

        /* Bytes has been transfered */
        iso_packet->length =
            dwc_ep->data_per_frame - sts.b_iso_in.txbytes;
    }
}


/**
 * This function reinitialize DMA Descriptors for Isochronous transfer
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param dwc_ep The EP to start the transfer on.
 *
 */
RAM_TEXT_SECTION
void reinit_ddma_iso_xfer(dwc_otg_core_if_t *core_if, dwc_ep_t *dwc_ep)
{
    int i, j;
    dwc_otg_dev_dma_desc_t *dma_desc;
    dma_addr_t dma_ad;
    dev_dma_desc_sts_t sts = {.d32 = 0 };
    uint32_t data_per_desc;

    /** Reinit closed DMA Descriptors*/
    /** ISO OUT EP */
    if (dwc_ep->is_in == 0)
    {
        if (dwc_ep->proc_buf_num == 0)
        {
            /** Buffer 0 descriptors setup */
            dma_ad = dwc_ep->dma_addr0; // dma_ad = dwc_ep->dma_addr0 = isoreq->buf0
        }
        else
        {
            /** Buffer 1 descriptors setup */
            dma_ad = dwc_ep->dma_addr1;
        }
        dma_desc =
            dwc_ep->iso_desc_addr +
            dwc_ep->desc_cnt * dwc_ep->proc_buf_num;

        sts.b_iso_out.bs = BS_HOST_READY;
        sts.b_iso_out.rxsts = 0;
        sts.b_iso_out.l = 0;
        sts.b_iso_out.sp = 0;
        sts.b_iso_out.ioc = 0;
        sts.b_iso_out.pid = 0;
        sts.b_iso_out.framenum = 0;

        for (i = 0; i < dwc_ep->desc_cnt - dwc_ep->pkt_per_frm;
             i += dwc_ep->pkt_per_frm)
        {
            for (j = 0; j < dwc_ep->pkt_per_frm; ++j)
            {
                data_per_desc =
                    ((j + 1) * dwc_ep->maxpacket > dwc_ep->data_per_frame) ? dwc_ep->data_per_frame -
                    j * dwc_ep->maxpacket : dwc_ep->maxpacket;
                data_per_desc +=
                    (data_per_desc % 4) ? (4 -
                                           data_per_desc %
                                           4) : 0;
                sts.b_iso_out.rxbytes = data_per_desc;
                dma_desc->buf = dma_ad;
                dma_desc->status.d32 = sts.d32;

                dma_ad += data_per_desc;
                dma_desc++;
            }
        }

        for (j = 0; j < dwc_ep->pkt_per_frm - 1; ++j)
        {

            data_per_desc =
                ((j + 1) * dwc_ep->maxpacket >
                 dwc_ep->data_per_frame) ? dwc_ep->data_per_frame -
                j * dwc_ep->maxpacket : dwc_ep->maxpacket;
            data_per_desc +=
                (data_per_desc % 4) ? (4 - data_per_desc % 4) : 0;
            sts.b_iso_out.rxbytes = data_per_desc;

            dma_desc->buf = dma_ad;
            dma_desc->status.d32 = sts.d32;

            dma_desc++;
            dma_ad += data_per_desc;
        }

        sts.b_iso_out.ioc = 1;
        sts.b_iso_out.l = dwc_ep->proc_buf_num;

        data_per_desc =
            ((j + 1) * dwc_ep->maxpacket >
             dwc_ep->data_per_frame) ? dwc_ep->data_per_frame -
            j * dwc_ep->maxpacket : dwc_ep->maxpacket;
        data_per_desc +=
            (data_per_desc % 4) ? (4 - data_per_desc % 4) : 0;
        sts.b_iso_out.rxbytes = data_per_desc;

        dma_desc->buf = dma_ad;
        dma_desc->status.d32 = sts.d32;
        dwc_ep->proc_buf_num = (dwc_ep->proc_buf_num ^ 1) & 0x1;
    }
    else
    {
        /** ISO IN EP */
        dwc_ep->proc_buf_num = (dwc_ep->proc_buf_num ^ 1) & 0x1;
        if (dwc_ep->proc_buf_num == 0)
        {
            /** Buffer 0 descriptors setup */
            dma_ad = dwc_ep->dma_addr0; // dma_ad = dwc_ep->dma_addr0 = isoreq->buf0
        }
        else
        {
            /** Buffer 1 descriptors setup */
            dma_ad = dwc_ep->dma_addr1;
        }
        dma_desc =
            dwc_ep->iso_desc_addr +
            dwc_ep->desc_cnt * dwc_ep->proc_buf_num;
        sts.b_iso_in.bs = BS_HOST_READY;
        sts.b_iso_in.txsts = 0;
        sts.b_iso_in.sp =
            (dwc_ep->data_per_frame % dwc_ep->maxpacket) ? 1 : 0;
        sts.b_iso_in.ioc = 0;
        sts.b_iso_in.pid = dwc_ep->pkt_per_frm;
        sts.b_iso_in.framenum = dwc_ep->next_frame;
        sts.b_iso_in.txbytes = dwc_ep->data_per_frame;
        sts.b_iso_in.l = 0;

        for (i = 0; i < dwc_ep->desc_cnt - 1; i++)
        {
            dma_desc->buf = dma_ad;
            dma_desc->status.d32 = sts.d32;

            sts.b_iso_in.framenum += dwc_ep->bInterval;
            dma_ad += dwc_ep->data_per_frame;
            dma_desc++;
        }

        sts.b_iso_in.ioc = 1;
        sts.b_iso_in.l = dwc_ep->proc_buf_num;

        dma_desc->buf = dma_ad;
        dma_desc->status.d32 = sts.d32;

        dwc_ep->next_frame =
            sts.b_iso_in.framenum + dwc_ep->bInterval * 1;
    }
//    dwc_ep->proc_buf_num = (dwc_ep->proc_buf_num ^ 1) & 0x1;
}

/**
 * This function is to handle Iso EP transfer complete interrupt
 * in case Iso out packet was dropped
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param dwc_ep The EP for wihich transfer complete was asserted
 *
 */
RAM_TEXT_SECTION
uint32_t handle_iso_out_pkt_dropped_forisoirq(dwc_otg_core_if_t *core_if,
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
                deptsiz.b.xfersize;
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

/**
* This function returns pointer to in ep struct with number ep_num
*/
RAM_TEXT_SECTION
dwc_otg_pcd_ep_t *get_in_ep_forisoirq(dwc_otg_pcd_t *pcd, uint32_t ep_num)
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

RAM_TEXT_SECTION
dwc_otg_pcd_ep_t *get_out_ep_forisoirq(dwc_otg_pcd_t *pcd, uint32_t ep_num)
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

RAM_TEXT_SECTION
void dwc_otg_pcd_get_iso_packet_params(dwc_otg_pcd_t *pcd, void *ep_handle,
                                       void *iso_req_handle, int packet,
                                       int *status, int *actual, int *offset)
{
    dwc_otg_pcd_ep_t *ep;
    dwc_ep_t *dwc_ep;

    ep = get_ep_from_handle(pcd, ep_handle);
    if (!ep)
    {
        USB_PRINT_ERROR1("dwc_otg_pcd_get_iso_packet_params:""bad ep: ep_handle(%p)", ep_handle);
    }
    else
    {
        dwc_ep = &ep->dwc_ep;
        if (dwc_ep)
        {
            *status = dwc_ep->pkt_info[packet].status;
            *actual = dwc_ep->pkt_info[packet].length;
            *offset = dwc_ep->pkt_info[packet].offset;
        }
        else
        {
            USB_PRINT_ERROR1("dwc_otg_pcd_get_iso_packet_params:bad dwc_ep: ep(%p)", ep);
        }
    }
}

RAM_TEXT_SECTION
static int dwc_otg_pcd_iso_complete(dwc_otg_pcd_t *pcd, void *ep_handle,
                                    void *req_handle, int proc_buf_num)
{
    T_HAL_USB_ISO_REQUEST_BLOCK *urb = (T_HAL_USB_ISO_REQUEST_BLOCK *)req_handle;
    uint8_t pkt_cnt = urb->pkt_cnt;
    T_HAL_USB_ISO_PKT_INFO *iso_pkt = (proc_buf_num == 0) ? urb->iso_pkt0 : urb->iso_pkt1;

    for (uint8_t idx = 0; idx < pkt_cnt; idx++)
    {
        int status;
        int actual;
        int offset;
        dwc_otg_pcd_get_iso_packet_params(pcd, ep_handle, req_handle,
                                          idx, &status, &actual, &offset);


        iso_pkt[idx].status = status;
        iso_pkt[idx].offset = offset;
        iso_pkt[idx].actual = actual;
    }
    if (urb->complete)
    {
        return urb->complete(urb, proc_buf_num);
    }

    return ESUCCESS;
}

/**
 * This function is used for perodical data exchnage between PCD and gadget drivers.
 * for Isochronous EPs
 *
 *  - Every time a sync period completes this function is called to
 *    perform data exchange between PCD and gadget
 */
RAM_TEXT_SECTION
void dwc_otg_iso_buffer_done_forisoirq(dwc_otg_pcd_t *pcd, dwc_otg_pcd_ep_t *ep,
                                       void *req_handle)
{
    int i;
    dwc_ep_t *dwc_ep;
    dwc_ep = &ep->dwc_ep;

    if (ep == NULL || ep->iso_req_handle == NULL)
    {
        USB_PRINT_WARN2("dwc_otg_iso_buffer_done_forisoirq:0x%x-0x%x", ep, ep ? ep->iso_req_handle : 0);
        return ;
    }

    dwc_otg_pcd_iso_complete(pcd, ep->priv, ep->iso_req_handle,     //_isoc_complete()
                             dwc_ep->proc_buf_num ^ 0x1);

    for (i = 0; i < dwc_ep->pkt_cnt; ++i)
    {
        dwc_ep->pkt_info[i].status = 0;
        dwc_ep->pkt_info[i].offset = 0;
        dwc_ep->pkt_info[i].length = 0;
    }
}

/**
* This function is to handle Iso EP transfer complete interrupt
*
* @param pcd The PCD
* @param ep The EP for which transfer complete was asserted
*
*/
RAM_TEXT_SECTION
void complete_iso_ep_forisoirq(dwc_otg_pcd_t *pcd, dwc_otg_pcd_ep_t *ep)
{
    dwc_otg_core_if_t *core_if = GET_CORE_IF(ep->pcd);
    dwc_ep_t *dwc_ep = &ep->dwc_ep;
    uint8_t is_last = 0;

    if (ep->dwc_ep.next_frame == 0xffffffff)
    {
        USB_PRINT_WARN0("complete_iso_ep:"" Next frame is not set!");
        return;
    }

    if (core_if->dma_enable)
    {
        if (core_if->dma_desc_enable)
        {
            //PATCH_PRINT_ERROR2(USB_LOG_DEBUG_STEP, 0x00000004, 0);
            //USB_PRINT_TRACE2("complete_iso_ep_forisoirq: EP %d, is_in %x",
            //                 dwc_ep->num, dwc_ep->is_in);
            set_ddma_iso_pkts_info(core_if, dwc_ep);// only used here
            reinit_ddma_iso_xfer(core_if, dwc_ep);// only used here
            is_last = 1; // always last
        }
#if !DMA_DESC_ENABLE
        else
        {
            if (!core_if->pti_enh_enable)
            {
                //extern void (*set_current_pkt_info_forisoirq)(dwc_otg_core_if_t *core_if, dwc_ep_t *ep);
                //set_current_pkt_info_forisoirq(core_if, dwc_ep);
                set_current_pkt_info(core_if, dwc_ep);// set_current_pkt_info_forisoirq  is equal set_current_pkt
                if (dwc_ep->cur_pkt >= dwc_ep->pkt_cnt)
                {
                    is_last = 1;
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
                dwc_otg_iso_ep_start_frm_transfer(core_if, dwc_ep);
            }
        }
#endif
    }

    if (is_last)
    {
        dwc_otg_iso_buffer_done_forisoirq(pcd, ep, ep->iso_req_handle);
    }

}


RAM_TEXT_SECTION
uint32_t dwc_otg_read_dev_out_ep_intr_forisoirq(dwc_otg_core_if_t *
                                                _core_if, dwc_ep_t *_ep)
{
    dwc_otg_dev_if_t *dev_if = _core_if->dev_if;
    uint32_t v = 0;
    doepmsk_data_t msk = {.d32 = 0 };

    if (!_core_if->multiproc_int_enable)
    {
        msk.d32 = DWC_READ_REG32(&dev_if->dev_global_regs->doepmsk);
        if (_core_if->pti_enh_enable)
        {
            msk.b.pktdrpsts = 1;
        }
        v = DWC_READ_REG32(&dev_if->out_ep_regs[_ep->num]->doepint) & msk.d32;
    }

    return v;
}

/**
 * This function reads the Device All Endpoints Interrupt register and
 * returns the OUT endpoint interrupt bits.
 */
RAM_TEXT_SECTION
uint32_t dwc_otg_read_dev_all_out_ep_intr_forisoirq(dwc_otg_core_if_t *
                                                    core_if)
{
    uint32_t v;
    v = 0;
    if (!core_if->multiproc_int_enable)
    {
        v = DWC_READ_REG32(&core_if->dev_if->dev_global_regs->daint) &
            DWC_READ_REG32(&core_if->dev_if->dev_global_regs->daintmsk);
    }

    return ((v & 0xffff0000) >> 16);
}


/**
 * This function reads the Device All Endpoints Interrupt register and
 * returns the IN endpoint interrupt bits.
 */
RAM_TEXT_SECTION
static inline uint32_t dwc_otg_read_dev_all_in_ep_intr_forisoirq(dwc_otg_core_if_t *core_if)
{
    uint32_t v = 0;

    if (!core_if->multiproc_int_enable)
    {
        v = DWC_READ_REG32(&core_if->dev_if->dev_global_regs->daint)
            & DWC_READ_REG32(&core_if->dev_if->dev_global_regs->daintmsk);
    }

    return (v & 0xffff);
}

/**
* This function returns the Device IN EP Interrupt register
*/
RAM_TEXT_SECTION
static inline uint32_t dwc_otg_read_dev_in_ep_intr_forisoirq(dwc_otg_core_if_t *core_if,
                                                             dwc_ep_t *ep)
{
    dwc_otg_dev_if_t *dev_if = core_if->dev_if;
    uint32_t v, msk, emp;
    v = 0;
    if (!core_if->multiproc_int_enable)
    {
        msk = DWC_READ_REG32(&dev_if->dev_global_regs->diepmsk);
        emp = DWC_READ_REG32(&dev_if->dev_global_regs->InEpTxfEmpMsk);
        msk |= ((emp >> ep->num) & 0x1) << 7;
        v = DWC_READ_REG32(&dev_if->in_ep_regs[ep->num]->diepint) & msk;
    }

    return v;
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
RAM_TEXT_SECTION
int32_t dwc_otg_pcd_handle_in_ep_intr_forisoirq(dwc_otg_pcd_t *pcd)
{
#define CLEAR_IN_EP_INTR(__core_if,__epnum,__intr) \
    do { \
        diepint_data_t diepint = {.d32=0}; \
        diepint.b.__intr = 1; \
        DWC_WRITE_REG32(&__core_if->dev_if->in_ep_regs[__epnum]->diepint, \
                        diepint.d32); \
    } while (0)

    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    dwc_otg_dev_if_t *dev_if = core_if->dev_if;
    diepint_data_t diepint = {.d32 = 0 };
    depctl_data_t depctl = {.d32 = 0 };
    uint32_t ep_intr;
    uint32_t epnum = 0;
    dwc_otg_pcd_ep_t *ep;
    dwc_ep_t *dwc_ep;

    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_IN_INT);

    /* Read in the device interrupt bits */
    ep_intr = dwc_otg_read_dev_all_in_ep_intr_forisoirq(core_if);

    ep_intr &= (BIT3 | BIT4); // only EP3 and EP4 are used for isochronous transfers
    /* Service the Device IN interrupts for each endpoint */
    while (ep_intr)
    {
        if (ep_intr & 0x1)
        {
            /* Get EP pointer */
            ep = get_in_ep_forisoirq(pcd, epnum);
            dwc_ep = &ep->dwc_ep;
//            if ((dwc_ep->type != DWC_OTG_EP_TYPE_ISOC))
//            {
//                epnum++;
//                ep_intr >>= 1;
//                continue;
//            }
            depctl.d32 =
                DWC_READ_REG32(&dev_if->in_ep_regs[epnum]->diepctl);

            if (dbg)
            {
                USB_PRINT_TRACE5("dwc_otg_pcd_handle_in_ep_intr_xxxxxxxx:"
                                 " IN EP%d-%d ,  diepctl = %n, type=%d, mps=%d",
                                 dwc_ep->num, (dwc_ep->is_in),  depctl.d32,
                                 dwc_ep->type, dwc_ep->maxpacket);
            }
            /** EP type: 0 - Control, 1 - ISOC,  2 - BULK,  3 - INTR */

            diepint.d32 = dwc_otg_read_dev_in_ep_intr_forisoirq(core_if, dwc_ep);

            if (dbg)
            {
                USB_PRINT_TRACE2("dwc_otg_pcd_handle_in_ep_intr_forisoirq:"" EP %d Interrupt Register - 0x%x",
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
                if (core_if->en_multiple_tx_fifo != 0)
                {
                    /* Disable the Tx FIFO Empty Interrupt for this EP */
                    uint32_t fifoemptymsk = 0x1 << dwc_ep->num;
                    DWC_MODIFY_REG32(&core_if->
                                     dev_if->dev_global_regs->InEpTxfEmpMsk,
                                     fifoemptymsk, 0);
                }

                /* Clear the bit in DIEPINTn for this interrupt */
                CLEAR_IN_EP_INTR(core_if, epnum, xfercompl);

                if ((dwc_ep->type != DWC_OTG_EP_TYPE_ISOC))
                {
                    extern void complete_ep(dwc_otg_pcd_ep_t *ep);
                    complete_ep(ep);

                    if (diepint.b.nak)
                    {
                        CLEAR_IN_EP_INTR(core_if, epnum, nak);
                    }
                }
                else
                {
#ifdef DWC_EN_ISOC
                    if (!ep->stopped)
                    {
                        complete_iso_ep_forisoirq(pcd, ep);
                    }
#endif /* DWC_EN_ISOC */
                }
            }
        }
        epnum++;
        ep_intr >>= 1;
    }

    //USB_PRINT_INFO0("dwc_otg_pcd_handle_in_ep_intr:"" END");
    return 1;
#undef CLEAR_IN_EP_INTR
}

RAM_TEXT_SECTION
int32_t dwc_otg_pcd_handle_out_ep_intr_forisoirq(dwc_otg_pcd_t *pcd)
{
#define CLEAR_OUT_EP_INTR(__core_if,__epnum,__intr) \
    do { \
        doepint_data_t doepint = {.d32=0}; \
        doepint.b.__intr = 1; \
        DWC_WRITE_REG32(&__core_if->dev_if->out_ep_regs[__epnum]->doepint, \
                        doepint.d32); \
    } while (0)

    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    uint32_t ep_intr;
    doepint_data_t doepint = {.d32 = 0 };
    uint32_t epnum = 0;
    dwc_otg_pcd_ep_t *ep;
    dwc_ep_t *dwc_ep;
    //dctl_data_t dctl = {.d32 = 0 };
    //gintmsk_data_t gintmsk = {.d32 = 0 };
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_OUT_INT);

    //PUSB_OTG_DRV_ADP pUsbOtgDrvAdp = &g_usb_otg_drv_adp;

    /* Read in the device interrupt bits */
    ep_intr = dwc_otg_read_dev_all_out_ep_intr_forisoirq(core_if);
    while (ep_intr)
    {
        if (ep_intr & 0x1)
        {
            /* Get EP pointer */
            ep = get_out_ep_forisoirq(pcd, epnum);
            dwc_ep = &ep->dwc_ep;

            if ((dwc_ep->type != DWC_OTG_EP_TYPE_ISOC))
            {
                epnum++;
                ep_intr >>= 1;
                continue;
            }
#ifdef VERBOSE
            USB_PRINT_INFO5("dwc_otg_pcd_handle_out_ep_intr_xxxxxxxx:""ep_intr = 0x%x,  EP%d-%d: type=%d,maxpacket =%d",
                            ep_intr,
                            dwc_ep->num, (dwc_ep->is_in),
                            dwc_ep->type, dwc_ep->maxpacket);
#endif
            doepint.d32 = dwc_otg_read_dev_out_ep_intr_forisoirq(core_if, dwc_ep);

            if (dbg)
            {
                USB_PRINT_TRACE1("dwc_otg_pcd_handle_out_ep_intr_forisoirq:"" doepint = 0x%08x",
                                 doepint.d32);
            }
            /* Transfer complete */
            if (doepint.b.xfercompl)
            {
                //USB_PRINT_TRACE1("dwc_otg_pcd_handle_out_ep_intr:"
                //                 " detect transfer complete at EP%d,"
                //                 "data was move to ext mem from FIFO", epnum);
#ifdef DWC_EN_ISOC
                //USB_PRINT_TRACE0("dwc_otg_pcd_handle_out_ep_intr:"
                //                 " ISO OUT happen");
                if (doepint.b.pktdrpsts == 0)
                {
                    /* Clear the bit in DOEPINTn for this interrupt */
                    CLEAR_OUT_EP_INTR(core_if,
                                      epnum,
                                      xfercompl);
                    complete_iso_ep_forisoirq(pcd, ep);
                }
                else
                {
                    doepint_data_t doepint = {.d32 = 0 };
                    doepint.b.xfercompl = 1;
                    doepint.b.pktdrpsts = 1;
                    DWC_WRITE_REG32(&core_if->dev_if->out_ep_regs[epnum]->doepint, doepint.d32);
                    if (handle_iso_out_pkt_dropped_forisoirq(core_if, dwc_ep))
                    {
                        complete_iso_ep_forisoirq(pcd, ep);
                    }
                }
#endif /* DWC_EN_ISOC */
            }
        }

        epnum++;
        ep_intr >>= 1;
    }
    //USB_PRINT_INFO0("dwc_otg_pcd_handle_out_ep_intr:"" END");
    return 1;
#undef CLEAR_OUT_EP_INTR
}

RAM_TEXT_SECTION
int32_t dwc_otg_pcd_handle_intr_forisoirq(dwc_otg_pcd_t *pcd)
{
    //uint32_t gintsts, gintmsk;
    dwc_otg_core_if_t *core_if = GET_CORE_IF(pcd);
    gintsts_data_t gintr_status;
    int32_t retval = 0;

#ifdef VERBOSE
    uint32_t gintsts, gintmsk;
    gintsts = DWC_READ_REG32(&global_regs->gintsts);
    gintmsk = DWC_READ_REG32(&global_regs->gintmsk);
    USB_PRINT_TRACE4("%x, dwc_otg_pcd_handle_intr:"
                     " gintsts=%08x,  gintmsk=%08x, gintsts&gintmsk = %08x",
                     test_cnt, gintsts, gintmsk, gintsts & gintmsk);
    test_cnt++;
#endif
    gintr_status.d32 = dwc_otg_read_core_intr(core_if);

    if (gintr_status.b.inepint)
    {
        retval |= dwc_otg_pcd_handle_in_ep_intr_forisoirq(pcd);
    }

    if (gintr_status.b.outepintr)
    {
        retval |= dwc_otg_pcd_handle_out_ep_intr_forisoirq(pcd);
    }

//    USB_PRINT_TRACE1("dwc_otg_pcd_handle_intr:"" gintsts=%0x",
//                     DWC_READ_REG32(&global_regs->gintsts));

    return retval;
}

RAM_TEXT_SECTION
void _hal_usb_isoc_isr_handler(void)
{
    dwc_otg_device_t *pDwcOtgDev = (dwc_otg_device_t *)&g_otg_device;
    extern int32_t dwc_otg_pcd_handle_intr_forisoirq(dwc_otg_pcd_t *pcd);
    dwc_otg_pcd_handle_intr_forisoirq(pDwcOtgDev->pcd);
}
