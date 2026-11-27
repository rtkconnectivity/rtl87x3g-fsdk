#include <string.h>
#include "usb_config.h"
#include "usb_dbg.h"
#include "section.h"
//#include "core_capacity_int.h"
#include "usb_dc_xfer.h"
#include "hal_usb.h"
#include "usb_dc.h"
#include "usb_utils.h"
#include "core_capacity_int.h"

#define MAX_PACKET_SIZE 1024
#define MAX_EP0_SIZE    64

extern uint16_t g_otg_debug_selection;

#ifdef DWC_EN_ISOC
int usb_dc_iso_ep_start(T_USB_DC *pcd, T_USB_DC_EP *ep_handle,
                        T_HAL_USB_ISO_REQUEST_BLOCK *req_handle)
{
    T_USB_DC_EP *ep = NULL;
    dwc_ep_t *dwc_ep = NULL;
    dsts_data_t dsts = {.d32 = 0};
    uint8_t *buf0 = req_handle->buf0;
    uint8_t *buf1 = req_handle->buf1;
    uint32_t data_per_frame = req_handle->data_per_frame;
    uint32_t buf_proc_intrvl = req_handle->buf_proc_intrvl;
    uint32_t pkt_cnt = req_handle->pkt_cnt;
    T_USB_DC_ISO_XFER_PARAM *xfer_param = NULL;
    ep = (T_USB_DC_EP *)ep_handle;

    if (!ep || !ep->desc || ep->dwc_ep.num == 0)
    {
        return -DWC_E_NO_DATA;
    }

    dwc_ep = &ep->dwc_ep;

    if (ep->iso_req_handle)
    {
        USB_PRINT_ERROR0("ISO request in progress");
        return -DWC_E_IN_PROGRESS;
    }
    xfer_param = &dwc_ep->xfer_param.iso;
    xfer_param->buf0 = buf0;
    xfer_param->buf1 = buf1;
    xfer_param->data_per_frame = data_per_frame;
    xfer_param->buf_proc_intrvl = buf_proc_intrvl;
    xfer_param->proc_buf_num = 0;
    xfer_param->pkt_per_frm = 1;
    xfer_param->pkt_cnt = pkt_cnt;
    xfer_param->pkt_info = (T_USB_DC_ISO_PKT_INFO *)req_handle->iso_pkt0;
    xfer_param->priv = 0;

    dsts.d32 = DWC_READ_REG32(&REGS_DEV_GLOBAL->dsts);

    dwc_ep->next_frame = dsts.b.soffn + 1;
    if (dwc_ep->bInterval != 1)
    {
        dwc_ep->next_frame = USB_UTILS_ALIGN_ROUNDUP(dwc_ep->next_frame, dwc_ep->bInterval);
    }

    ep->iso_req_handle = req_handle;

    USB_PRINT_INFO3("usb_dc_iso_ep_start:%d-%d-%d",  dwc_ep->xfer_param.iso.data_per_frame,
                    dwc_ep->xfer_param.iso.buf_proc_intrvl, dwc_ep->xfer_param.iso.pkt_cnt);
    usb_dc_xfer_iso_start(dwc_ep);

    return 0;
}

int usb_dc_iso_ep_stop(T_USB_DC *pcd, T_USB_DC_EP *ep_handle,
                       void *req_handle)
{
    T_USB_DC_EP *ep;
    dwc_ep_t *dwc_ep;
    uint32_t fail_line = 0;
    int ret = ESUCCESS;

    ep = (T_USB_DC_EP *)ep_handle;
    if (!ep || !ep->desc || ep->dwc_ep.num == 0)
    {
        fail_line = __LINE__;
        ret = -DWC_E_INVALID;
        goto end;
    }
    dwc_ep = &ep->dwc_ep;

    usb_dc_xfer_iso_stop(dwc_ep);

    if (ep->iso_req_handle != req_handle)
    {
        fail_line = __LINE__;
        ret = -DWC_E_INVALID;
        goto end;
    }

    ep->iso_req_handle = 0;

end:
    USB_PRINT_INFO2("usb_dc_iso_ep_stop, fail line %d, ret %d", fail_line, ret);
    return 0;
}

#endif /* DWC_EN_ISOC */

/**
 * This function sets latest iso packet information(non-PTI mode)
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param ep The EP to start the transfer on.
 *
 */
RAM_TEXT_SECTION
void set_current_pkt_info(dwc_ep_t *ep)
{
//    deptsiz_data_t deptsiz = {.d32 = 0 };
//    dma_addr_t dma_addr;
//    uint32_t offset;

//    if (ep->proc_buf_num)
//    {
//        dma_addr = ep->dma_addr1;
//    }
//    else
//    {
//        dma_addr = ep->dma_addr0;
//    }

//    if (ep->is_in)
//    {
//        deptsiz.d32 =
//            DWC_READ_REG32(&REGS_DEV_IN_EPS(ep->num)->dieptsiz);
//        offset = ep->data_per_frame;
//    }
//    else
//    {
//        deptsiz.d32 =
//            DWC_READ_REG32(&REGS_DEV_OUT_EPS(ep->num)->doeptsiz);
//        offset =
//            ep->data_per_frame +
//            (0x4 & (0x4 - (ep->data_per_frame & 0x3)));
//    }

//    if (!deptsiz.b.xfersize)
//    {
//        ep->pkt_info[ep->cur_pkt].length = ep->data_per_frame;
//        ep->pkt_info[ep->cur_pkt].offset =
//            ep->cur_pkt_dma_addr - dma_addr;
//        ep->pkt_info[ep->cur_pkt].status = 0;
//    }
//    else
//    {
//        ep->pkt_info[ep->cur_pkt].length = ep->data_per_frame;
//        ep->pkt_info[ep->cur_pkt].offset =
//            ep->cur_pkt_dma_addr - dma_addr;
//        ep->pkt_info[ep->cur_pkt].status = -DWC_E_NO_DATA;
//    }
//    ep->cur_pkt_addr += offset;
//    ep->cur_pkt_dma_addr += offset;
//    ep->cur_pkt++;
}

#ifdef UNREFERENCE_CODE
/**
* This function returns the Device IN EP Interrupt register
*/
RAM_TEXT_SECTION
static inline uint32_t usb_dc_read_dev_in_ep_intr_forisoirq(dwc_ep_t *ep)
{
    uint32_t v, msk, emp;
    v = 0;
    if (!core_capacity_mpi_enable())
    {
        msk = DWC_READ_REG32(&REGS_DEV_GLOBAL->diepmsk);
        emp = DWC_READ_REG32(&REGS_DEV_GLOBAL->InEpTxfEmpMsk);
        msk |= ((emp >> ep->num) & 0x1) << 7;
        v = DWC_READ_REG32(&REGS_DEV_IN_EPS(ep->num)->diepint) & msk;
    }
    else
    {
        msk = DWC_READ_REG32(&REGS_DEV_GLOBAL->diepeachintmsk[ep->num]);
        emp = DWC_READ_REG32(&REGS_DEV_GLOBAL->InEpTxfEmpMsk);
        msk |= ((emp >> ep->num) & 0x1) << 7;
        v = DWC_READ_REG32(&REGS_DEV_IN_EPS(ep->num)->diepint) & msk;
    }

    return v;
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
uint32_t handle_iso_out_pkt_dropped(dwc_ep_t *dwc_ep)
{
//    uint32_t dma_addr;
//    uint32_t drp_pkt;
//    uint32_t drp_pkt_cnt;
//    deptsiz_data_t deptsiz = {.d32 = 0 };
//    depctl_data_t depctl = {.d32 = 0 };
//    int i;

//    deptsiz.d32 =
//        DWC_READ_REG32(&REGS_DEV_OUT_EPS(dwc_ep->num)->doeptsiz);

//    drp_pkt = dwc_ep->pkt_cnt - deptsiz.b.pktcnt;
//    drp_pkt_cnt = dwc_ep->pkt_per_frm - (drp_pkt % dwc_ep->pkt_per_frm);

//    /* Setting dropped packets status */
//    for (i = 0; i < drp_pkt_cnt; ++i)
//    {
//        dwc_ep->pkt_info[drp_pkt].status = -DWC_E_NO_DATA;
//        drp_pkt++;
//        deptsiz.b.pktcnt--;
//    }

//    if (deptsiz.b.pktcnt > 0)
//    {
//        deptsiz.b.xfersize =
//            dwc_ep->xfer_len - (dwc_ep->pkt_cnt -
//                                deptsiz.b.pktcnt) * dwc_ep->maxpacket;
//    }
//    else
//    {
//        deptsiz.b.xfersize = 0;
//        deptsiz.b.pktcnt = 0;
//    }

//    DWC_WRITE_REG32(&REGS_DEV_OUT_EPS(dwc_ep->num)->doeptsiz,
//                    deptsiz.d32);

//    if (deptsiz.b.pktcnt > 0)
//    {
//        if (dwc_ep->proc_buf_num)
//        {
//            dma_addr =
//                dwc_ep->dma_addr1 + dwc_ep->xfer_len -
//                deptsiz.b.xfersize;
//        }
//        else
//        {
//            dma_addr =
//                dwc_ep->dma_addr0 + dwc_ep->xfer_len -
//                deptsiz.b.xfersize;;
//        }

//        DWC_WRITE_REG32(&REGS_DEV_OUT_EPS(dwc_ep->num)->doepdma, dma_addr);

//        /** Re-enable endpoint, clear nak  */
//        depctl.d32 = 0;
//        depctl.b.epena = 1;
//        depctl.b.cnak = 1;

//        DWC_MODIFY_REG32(&REGS_DEV_OUT_EPS(dwc_ep->num)->doepctl, depctl.d32,
//                         depctl.d32);
//        return 0;
//    }
//    else
//    {
//        return 1;
//    }

    return 1;
}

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
int32_t usb_dc_handle_incomplete_isoc_in_intr(T_USB_DC *pcd)
{
    gintsts_data_t gintsts;

//    USB_PRINT_TRACE0("usb_dc_handle_incomplete_isoc_in_intr:"" Incomplete ISO IN");


//#ifdef DWC_EN_ISOC
//    dwc_otg_dev_if_t *dev_if;
//    deptsiz_data_t deptsiz = {.d32 = 0 };
//    depctl_data_t depctl = {.d32 = 0 };
//    dsts_data_t dsts = {.d32 = 0 };
//    dwc_ep_t *dwc_ep;
//    int i;

//    dev_if = GET_CORE_IF(pcd)->dev_if;

//    for (i = 1; i <= dev_if->num_in_eps; ++i)
//    {
//        dwc_ep = &pcd->in_ep[i].dwc_ep;
//        if (dwc_ep->active && dwc_ep->type == DWC_OTG_EP_TYPE_ISOC)
//        {
//            deptsiz.d32 =
//                DWC_READ_REG32(&REGS_DEV_IN_EPS(i)->dieptsiz);
//            depctl.d32 =
//                DWC_READ_REG32(&REGS_DEV_IN_EPS(i)->diepctl);

//            if (depctl.b.epdis && deptsiz.d32)
//            {
//                set_current_pkt_info(GET_CORE_IF(pcd), dwc_ep);
//                if (dwc_ep->cur_pkt >= dwc_ep->pkt_cnt)
//                {
//                    dwc_ep->cur_pkt = 0;
//                    dwc_ep->proc_buf_num =
//                        (dwc_ep->proc_buf_num ^ 1) & 0x1;

//                    if (dwc_ep->proc_buf_num)
//                    {
//                        dwc_ep->cur_pkt_addr =
//                            dwc_ep->xfer_buff1;
//                        dwc_ep->cur_pkt_dma_addr =
//                            dwc_ep->dma_addr1;
//                    }
//                    else
//                    {
//                        dwc_ep->cur_pkt_addr =
//                            dwc_ep->xfer_buff0;
//                        dwc_ep->cur_pkt_dma_addr =
//                            dwc_ep->dma_addr0;
//                    }

//                }

//                dsts.d32 = DWC_READ_REG32(&REGS_DEV_GLOBAL->dsts);
//                dwc_ep->next_frame = dsts.b.soffn;

//                usb_dc_xfer_iso_start(GET_CORE_IF
//                                      (pcd),
//                                      dwc_ep);
//            }
//        }
//    }

//#else
//    depctl_data_t depctl = {.d32 = 0 };
//    dwc_ep_t *dwc_ep;
//    dwc_otg_dev_if_t *dev_if;
//    int i;
//    dev_if = GET_CORE_IF(pcd)->dev_if;



//    for (i = 1; i <= dev_if->num_in_eps; ++i)
//    {
//        dwc_ep = &pcd->in_ep[i - 1].dwc_ep;
//        depctl.d32 =
//            DWC_READ_REG32(&REGS_DEV_IN_EPS(i)->diepctl);
//        if (depctl.b.epena && dwc_ep->type == DWC_OTG_EP_TYPE_ISOC)
//        {
//            if (drop_transfer(dwc_ep->frame_num, GET_CORE_IF(pcd)->frame_num,
//                              dwc_ep->frm_overrun))
//            {
//                depctl.d32 = DWC_READ_REG32(&REGS_DEV_IN_EPS(i)->diepctl);
//                depctl.b.snak = 1;
//                depctl.b.epdis = 1;
//                DWC_MODIFY_REG32(&REGS_DEV_IN_EPS(i)->diepctl, depctl.d32, depctl.d32);
//            }
//        }
//    }

//    /*intr_mask.b.incomplisoin = 1;
//       DWC_MODIFY_REG32(&REGS_CORE_GLOBAL->gintmsk,
//       intr_mask.d32, 0);    */
//#endif //DWC_EN_ISOC

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.incomplisoin = 1;
    DWC_WRITE_REG32(&REGS_CORE_GLOBAL->gintsts,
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
int32_t usb_dc_handle_incomplete_isoc_out_intr(T_USB_DC *pcd)
{

    gintsts_data_t gintsts;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_IMCOMP_ISOOUT_INT);

    deptsiz_data_t deptsiz = {.d32 = 0 };
    depctl_data_t depctl = {.d32 = 0 };
    dsts_data_t dsts = {.d32 = 0 };
    dwc_ep_t *dwc_ep;
    int i;

    for (i = 1; i <= pcd->num_out_eps; ++i)
    {
        dwc_ep = &pcd->out_ep[i].dwc_ep;
        if (dwc_ep->type == DWC_OTG_EP_TYPE_ISOC)
        {
            deptsiz.d32 =
                DWC_READ_REG32(&REGS_DEV_OUT_EPS(i + 1)->doeptsiz);
            depctl.d32 =
                DWC_READ_REG32(&REGS_DEV_OUT_EPS(i + 1)->doepctl);
            if (dbg)
            {
                USB_PRINT_TRACE3("usb_dc_handle_incomplete_isoc_out_intr:"
                                 " ep%d, deptsiz = %x,depctl = %x",
                                 i, deptsiz.d32, depctl.d32);
            }

            if (depctl.b.usbactep && deptsiz.b.xfersize)
            {
//                if (dbg)
//                {

//                    USB_PRINT_TRACE1("usb_dc_handle_incomplete_isoc_out_intr:"
//                                     "iso ep%d is in disable state",
//                                     i);
//                }

//                set_current_pkt_info(GET_CORE_IF(pcd),
//                                     &pcd->out_ep[i].dwc_ep);
//                if (dwc_ep->cur_pkt >= dwc_ep->pkt_cnt)
//                {
//                    dwc_ep->cur_pkt = 0;
//                    dwc_ep->proc_buf_num =
//                        (dwc_ep->proc_buf_num ^ 1) & 0x1;

//                    if (dwc_ep->proc_buf_num)
//                    {
//                        dwc_ep->cur_pkt_addr =
//                            dwc_ep->xfer_buff1;
//                        dwc_ep->cur_pkt_dma_addr =
//                            dwc_ep->dma_addr1;
//                    }
//                    else
//                    {
//                        dwc_ep->cur_pkt_addr =
//                            dwc_ep->xfer_buff0;
//                        dwc_ep->cur_pkt_dma_addr =
//                            dwc_ep->dma_addr0;
//                    }

//                }

                dsts.d32 =
                    DWC_READ_REG32(&REGS_DEV_GLOBAL->dsts);
                dwc_ep->next_frame = USB_UTILS_ALIGN_ROUNDUP(dsts.b.soffn, dwc_ep->bInterval);

                usb_dc_xfer_iso_start(dwc_ep);
            }
        }
    }
//#else
//    /** @todo implement ISR */
//    gintmsk_data_t intr_mask = {.d32 = 0 };
//    dwc_otg_core_if_t *core_if;
//    //deptsiz_data_t deptsiz = {.d32 = 0 };
//    depctl_data_t depctl = {.d32 = 0 };
//    dctl_data_t dctl = {.d32 = 0 };
//    dwc_ep_t *dwc_ep = NULL;
//    int i;
//    core_if = GET_CORE_IF(pcd);

//    for (i = 0; i < core_if->dev_if->num_out_eps; ++i)
//    {
//        dwc_ep = &pcd->out_ep[i].dwc_ep;
//        depctl.d32 =
//            DWC_READ_REG32(&REGS_DEV_OUT_EPS(dwc_ep->num)->doepctl);
//        if (depctl.b.epena && depctl.b.dpid == (core_if->frame_num & 0x1))
//        {
//            core_if->dev_if->isoc_ep = dwc_ep;
//            //deptsiz.d32 =
//            //      DWC_READ_REG32(&REGS_DEV_OUT_EPS(dwc_ep->num)->doeptsiz);
//            break;
//        }
//    }
//    dctl.d32 = DWC_READ_REG32(&REGS_DEV_GLOBAL->dctl);
//    gintsts.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->gintsts);
//    intr_mask.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->gintmsk);

//    if (!intr_mask.b.goutnakeff)
//    {
//        /* Unmask it */
//        intr_mask.b.goutnakeff = 1;
//        DWC_WRITE_REG32(&REGS_CORE_GLOBAL->gintmsk, intr_mask.d32);
//    }
//    if (!gintsts.b.goutnakeff)
//    {
//        dctl.b.sgoutnak = 1;
//    }
//    DWC_WRITE_REG32(&REGS_DEV_GLOBAL->dctl, dctl.d32);

//    depctl.d32 = DWC_READ_REG32(&REGS_DEV_OUT_EPS(dwc_ep->num)->doepctl);
//    if (depctl.b.epena)
//    {
//        depctl.b.epdis = 1;
//        depctl.b.snak = 1;
//    }
//    DWC_WRITE_REG32(&REGS_DEV_OUT_EPS(dwc_ep->num)->doepctl, depctl.d32);

//    intr_mask.d32 = 0;
//    intr_mask.b.incomplisoout = 1;

//#endif /* DWC_EN_ISOC */

    /* Clear interrupt */
    gintsts.d32 = 0;
    gintsts.b.incomplisoout = 1;
    DWC_WRITE_REG32(&REGS_CORE_GLOBAL->gintsts,
                    gintsts.d32);

    USB_PRINT_TRACE0("usb_dc_handle_incomplete_isoc_out_intr:"
                     " END ");
    return 1;
}

#ifdef _BBLITE_DCUT_ENABLE_ISO_IRQ_
/**
 * This function is to handle Iso EP transfer complete interrupt
 * in case Iso out packet was dropped
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param dwc_ep The EP for wihich transfer complete was asserted
 *
 */
RAM_TEXT_SECTION
uint32_t handle_iso_out_pkt_dropped_forisoirq(dwc_ep_t *dwc_ep)
{
    // uint32_t dma_addr;
    // uint32_t drp_pkt;
    // uint32_t drp_pkt_cnt;
    // deptsiz_data_t deptsiz = {.d32 = 0 };
    // depctl_data_t depctl = {.d32 = 0 };
    // int i;


    // deptsiz.d32 =
    //     DWC_READ_REG32(&REGS_DEV_OUT_EPS(dwc_ep->num)->doeptsiz);

    // drp_pkt = dwc_ep->pkt_cnt - deptsiz.b.pktcnt;
    // drp_pkt_cnt = dwc_ep->pkt_per_frm - (drp_pkt % dwc_ep->pkt_per_frm);

    // /* Setting dropped packets status */
    // for (i = 0; i < drp_pkt_cnt; ++i)
    // {
    //     dwc_ep->pkt_info[drp_pkt].status = -DWC_E_NO_DATA;
    //     drp_pkt++;
    //     deptsiz.b.pktcnt--;
    // }

    // if (deptsiz.b.pktcnt > 0)
    // {
    //     deptsiz.b.xfersize =
    //         dwc_ep->xfer_len - (dwc_ep->pkt_cnt -
    //                             deptsiz.b.pktcnt) * dwc_ep->maxpacket;
    // }
    // else
    // {
    //     deptsiz.b.xfersize = 0;
    //     deptsiz.b.pktcnt = 0;
    // }

    // DWC_WRITE_REG32(&REGS_DEV_OUT_EPS(dwc_ep->num)->doeptsiz,
    //                 deptsiz.d32);

    // if (deptsiz.b.pktcnt > 0)
    // {
    //     if (dwc_ep->proc_buf_num)
    //     {
    //         dma_addr =
    //             dwc_ep->dma_addr1 + dwc_ep->xfer_len -
    //             deptsiz.b.xfersize;
    //     }
    //     else
    //     {
    //         dma_addr =
    //             dwc_ep->dma_addr0 + dwc_ep->xfer_len -
    //             deptsiz.b.xfersize;
    //     }

    //     DWC_WRITE_REG32(&REGS_DEV_OUT_EPS(dwc_ep->num)->doepdma, dma_addr);

    //     /** Re-enable endpoint, clear nak  */
    //     depctl.d32 = 0;
    //     depctl.b.epena = 1;
    //     depctl.b.cnak = 1;

    //     DWC_MODIFY_REG32(&REGS_DEV_OUT_EPS(dwc_ep->num)->doepctl, depctl.d32,
    //                         depctl.d32);
    //     return 0;
    // }
    // else
    // {
    //     return 1;
    // }
    return 1;
}

/**
* This function returns pointer to in ep struct with number ep_num
*/
RAM_TEXT_SECTION
T_USB_DC_EP *get_in_ep_forisoirq(T_USB_DC *pcd, uint32_t ep_num)
{
    int num_in_eps = pcd->num_in_eps;

    if (ep_num > num_in_eps)
    {
        return NULL;
    }
    else if (ep_num == 0)
    {
        return &pcd->ep0;
    }
    else
    {
        return &pcd->in_ep[ep_num - 1];
    }
}

RAM_TEXT_SECTION
T_USB_DC_EP *get_out_ep_forisoirq(T_USB_DC *pcd, uint32_t ep_num)
{
    int num_out_eps = pcd->num_out_eps;

    if (ep_num > num_out_eps)
    {
        return NULL;
    }
    else if (ep_num == 0)
    {
        return &pcd->ep0;
    }
    else
    {
        return  &pcd->out_ep[ep_num - 1];
    }
}

//RAM_TEXT_SECTION
//static int usb_dc_iso_urb_complete(T_USB_DC *pcd, void *ep_handle,
//                                   void *req_handle, int proc_buf_num)
//{
//    T_HAL_USB_ISO_REQUEST_BLOCK *urb = (T_HAL_USB_ISO_REQUEST_BLOCK *)req_handle;

//    if (urb->complete)
//    {
//        return urb->complete(urb, proc_buf_num);
//    }

//    return ESUCCESS;
//}

/**
 * This function is used for perodical data exchnage between PCD and gadget drivers.
 * for Isochronous EPs
 *
 *  - Every time a sync period completes this function is called to
 *    perform data exchange between PCD and gadget
 */
RAM_TEXT_SECTION
void usb_dc_iso_buffer_done_forisoirq(T_USB_DC *pcd, T_USB_DC_EP *ep,
                                      void *req_handle)
{
    dwc_ep_t *dwc_ep = &ep->dwc_ep;
    T_USB_DC_ISO_XFER_PARAM *xfer_param = (T_USB_DC_ISO_XFER_PARAM *)&dwc_ep->xfer_param.iso;
    uint8_t cur_proc_buf_num = xfer_param->proc_buf_num ^ 0x1;
    T_HAL_USB_ISO_REQUEST_BLOCK *iso_urb = NULL;

    if (ep == NULL || ep->iso_req_handle == NULL)
    {
        USB_PRINT_WARN2("usb_dc_iso_buffer_done_forisoirq:0x%x-0x%x", ep, ep ? ep->iso_req_handle : 0);
        return ;
    }

    iso_urb = (T_HAL_USB_ISO_REQUEST_BLOCK *)ep->iso_req_handle;
    if (iso_urb->complete)
    {
        iso_urb->complete(iso_urb, cur_proc_buf_num);
    }
    if (!dwc_ep->is_in)
    {
        for (uint8_t i = 0; i < xfer_param->pkt_cnt; ++i)
        {
            xfer_param->pkt_info[i].status = 0;
            xfer_param->pkt_info[i].offset = 0;
            xfer_param->pkt_info[i].length = 0;
        }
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
void complete_iso_ep_forisoirq(T_USB_DC *pcd, T_USB_DC_EP *ep)
{
    dwc_ep_t *dwc_ep = &ep->dwc_ep;
    uint8_t is_last = 0;

    if (ep->dwc_ep.next_frame == 0xffffffff)
    {
        USB_PRINT_WARN0("complete_iso_ep_forisoirq:"" Next frame is not set!");
        return;
    }

    is_last =  usb_dc_xfer_iso_complete(dwc_ep);

    if (is_last)
    {
        usb_dc_iso_buffer_done_forisoirq(pcd, ep, ep->iso_req_handle);
    }

}


RAM_TEXT_SECTION
uint32_t usb_dc_read_dev_out_ep_intr_forisoirq(dwc_ep_t *_ep)
{
    uint32_t v = 0;
    doepmsk_data_t msk = {.d32 = 0 };

    if (!core_capacity_mpi_enable())
    {
        msk.d32 = DWC_READ_REG32(&REGS_DEV_GLOBAL->doepmsk);
        v = DWC_READ_REG32(&REGS_DEV_OUT_EPS(_ep->num)->doepint) & msk.d32;
    }
    else
    {
        msk.d32 = DWC_READ_REG32(&REGS_DEV_GLOBAL->doepeachintmsk[_ep->num]);

        v = DWC_READ_REG32(&REGS_DEV_OUT_EPS(_ep->num)->doepint) & msk.d32;
        USB_PRINT_INFO2("usb_dc_read_dev_out_ep_intr_forisoirq:0x%x-0x%x", msk.d32,
                        DWC_READ_REG32(&REGS_DEV_OUT_EPS(_ep->num)->doepint));
    }

    return v;
}

/**
 * This function reads the Device All Endpoints Interrupt register and
 * returns the OUT endpoint interrupt bits.
 */
RAM_TEXT_SECTION
uint32_t usb_dc_read_dev_all_out_ep_intr_forisoirq(void)
{
    uint32_t v;
    v = 0;
    if (!core_capacity_mpi_enable())
    {
        v = DWC_READ_REG32(&REGS_DEV_GLOBAL->daint) &
            DWC_READ_REG32(&REGS_DEV_GLOBAL->daintmsk);
    }
    else
    {
        v = DWC_READ_REG32(&REGS_DEV_GLOBAL->deachint) &
            DWC_READ_REG32(&REGS_DEV_GLOBAL->deachintmsk);
    }

    return ((v & 0xffff0000) >> 16);
}

/**
 * This function reads the Device All Endpoints Interrupt register and
 * returns the IN endpoint interrupt bits.
 */

RAM_TEXT_SECTION
static inline uint32_t usb_dc_read_dev_all_in_ep_intr_forisoirq(void)
{
    uint32_t v = 0;

    if (!core_capacity_mpi_enable())
    {
        v = DWC_READ_REG32(&REGS_DEV_GLOBAL->daint)
            & DWC_READ_REG32(&REGS_DEV_GLOBAL->daintmsk);
    }
    else
    {
        v = DWC_READ_REG32(&REGS_DEV_GLOBAL->deachint) & DWC_READ_REG32(&REGS_DEV_GLOBAL->deachintmsk);
    }

    return (v & 0xffff);
}

RAM_TEXT_SECTION
int32_t usb_dc_handle_in_epn_intr_forisoirq(T_USB_DC_EP *ep, uint8_t epnum)
{
#define CLEAR_IN_EP_INTR(__epnum,__intr) \
    do { \
        diepint_data_t diepint = {.d32=0}; \
        diepint.b.__intr = 1; \
        DWC_WRITE_REG32(&REGS_DEV_IN_EPS(__epnum)->diepint, \
                        diepint.d32); \
    } while (0)

    diepint_data_t diepint = {.d32 = 0 };
    dwc_ep_t *dwc_ep =  &ep->dwc_ep;;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_IN_INT);

    /** EP type: 0 - Control, 1 - ISOC,  2 - BULK,  3 - INTR */

    diepint.d32 = usb_dc_read_dev_in_ep_intr_forisoirq(dwc_ep);

    if (dbg)
    {
        USB_PRINT_TRACE2("usb_dc_handle_in_ep_intr_forisoirq:"" EP %d Interrupt Register - 0x%x",
                         epnum,
                         diepint.d32);
    }
    /* Transfer complete */
    if (diepint.b.xfercompl)
    {
        //USB_PRINT_INFO0("usb_dc_handle_in_ep_intr:"
        //                " IN: Transfer complete, indicate data mmove "
        //                "from ext mem to internal FIFO");
        /* Disable the NP Tx FIFO Empty
            * Interrupt */
        if (core_capacity_dynamic_fifo_enable())
        {
            /* Disable the Tx FIFO Empty Interrupt for this EP */
            uint32_t fifoemptymsk = 0x1 << dwc_ep->num;
            DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->InEpTxfEmpMsk,
                             fifoemptymsk, 0);
        }

        /* Clear the bit in DIEPINTn for this interrupt */
        CLEAR_IN_EP_INTR(epnum, xfercompl);

        if (!ep->stopped)
        {
            complete_iso_ep_forisoirq(ep->pcd, ep);
        }

        diepint.b.xfercompl = 0;
    }

    /** IN EP BNA Intr */
    if (diepint.b.bna)
    {
        CLEAR_IN_EP_INTR(epnum, bna);
        if (core_capacity_dma_mode_get() == DMA_MODE_SCATTER_GATHER)
        {
            dwc_ep->xfer_exception = USB_DC_XFER_EXCEPTION_BNA;

            usb_dc_handle_isoc_in_xfer_fail_intr(ep->pcd, ep);

            dwc_ep->xfer_exception = USB_DC_XFER_EXCEPTION_NONE;
        }
        diepint.b.bna = 0;
    }

    if (diepint.d32)
    {
        USB_PRINT_WARN2("usb_dc_handle_in_ep_intr_forisoirq, EP%d unexcepted interrupt 0x%x",
                        epnum, diepint.d32);
        DWC_WRITE_REG32(&REGS_DEV_IN_EPS(epnum)->diepint, \
                        diepint.d32);
    }

    return 0;
}
/**
 * This interrupt indicates that an IN EP has a pending Interrupt.
 * The sequence for handling the IN EP interrupt is shown below:
 * -#   Read the Device All Endpoint Interrupt registerRAM_TEXT_SECTION
static inline uint32_t usb_dc_read_dev_all_in_ep_intr_forisoirq(void)
{
    uint32_t v = 0;

    if (!core_capacity_mpi_enable())
    {
        v = DWC_READ_REG32(&REGS_DEV_GLOBAL->daint)
            & DWC_READ_REG32(&REGS_DEV_GLOBAL->daintmsk);
    }

    return (v & 0xffff);
}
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
int32_t usb_dc_handle_in_ep_intr_forisoirq(T_USB_DC *pcd)
{

    uint32_t ep_intr;
    uint32_t epnum = 0;
    uint8_t num_in_eps = pcd->num_in_eps;
    T_USB_DC_EP *ep;

    /* Read in the device interrupt bits */
    ep_intr = usb_dc_read_dev_all_in_ep_intr_forisoirq();

    /* Service the Device IN interrupts for each endpoint */
    for (epnum = 0; epnum <= num_in_eps; epnum++)
    {
        if (ep_intr & (0x1 << epnum))
        {
            /* Get EP pointer */
            ep = get_in_ep_forisoirq(pcd, epnum);

            if (ep->dwc_ep.type != DWC_OTG_EP_TYPE_ISOC)
            {
                continue;
            }

            usb_dc_handle_in_epn_intr_forisoirq(ep, epnum);

        }
    }

    //USB_PRINT_INFO0("usb_dc_handle_in_ep_intr:"" END");
    return 1;
#undef CLEAR_IN_EP_INTR
}

RAM_TEXT_SECTION
int32_t usb_dc_handle_out_epn_intr_forisoirq(T_USB_DC_EP *ep, uint8_t epnum)
{
#define CLEAR_OUT_EP_INTR(__epnum,__intr) \
    do { \
        doepint_data_t doepint = {.d32=0}; \
        doepint.b.__intr = 1; \
        DWC_WRITE_REG32(&REGS_DEV_OUT_EPS(__epnum)->doepint, \
                        doepint.d32); \
    } while (0)

    dwc_ep_t *dwc_ep = &ep->dwc_ep;
    doepint_data_t doepint = {.d32 = 0 };
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_OUT_INT);

    doepint.d32 = usb_dc_read_dev_out_ep_intr_forisoirq(dwc_ep);

    if (dbg)
    {
        USB_PRINT_TRACE1("usb_dc_handle_out_ep_intr_forisoirq:"" doepint = 0x%08x",
                         doepint.d32);
    }
    /* Transfer complete */
    if (doepint.b.xfercompl)
    {
        if (doepint.b.pktdrpsts == 0)
        {
            /* Clear the bit in DOEPINTn for this interrupt */
            CLEAR_OUT_EP_INTR(epnum,
                              xfercompl);
            complete_iso_ep_forisoirq(ep->pcd, ep);
        }
        else
        {
            doepint_data_t doepint = {.d32 = 0 };
            doepint.b.xfercompl = 1;
            doepint.b.pktdrpsts = 1;
            DWC_WRITE_REG32(&REGS_DEV_OUT_EPS(epnum)->doepint, doepint.d32);
            if (handle_iso_out_pkt_dropped_forisoirq(dwc_ep))
            {
                complete_iso_ep_forisoirq(ep->pcd, ep);
            }
        }

        doepint.b.xfercompl = 0;
    }
#if MPI_SUPPORT
    /** OUT EP BNA Intr */
    if (doepint.b.bna)
    {
        USB_PRINT_WARN2("usb_dc_handle_out_ep_intr:"" OUT EP %u type %u BNA Intr ",
                        epnum, dwc_ep->type);
        CLEAR_OUT_EP_INTR(epnum, bna);
//        if (dma_desc_enable)
//        {
        dwc_ep->xfer_exception = USB_DC_XFER_EXCEPTION_BNA;

        usb_dc_handle_isoc_out_xfer_fail_intr(ep->pcd, ep);
        dwc_ep->xfer_exception = USB_DC_XFER_EXCEPTION_NONE;
//        }

        doepint.b.bna = 0;
    }

    if (doepint.b.outtknepdis)
    {
        USB_PRINT_WARN1("usb_dc_handle_out_ep_intr:"
                        " EP%d OUT Token received when EP is disabled",
                        epnum);
        CLEAR_OUT_EP_INTR(epnum, outtknepdis);
        dwc_ep->xfer_exception = USB_DC_XFER_EXCEPTION_TKNEPDIS;

        usb_dc_handle_isoc_out_xfer_fail_intr(ep->pcd, ep);
        doepmsk_data_t doepmsk = {.d32 = 0};
        doepmsk.b.outtknepdis = 1;
        DWC_MODIFY_REG32(&REGS_DEV_GLOBAL->doepmsk,
                         doepmsk.d32, 0);


        dwc_ep->xfer_exception = USB_DC_XFER_EXCEPTION_NONE;
        doepint.b.outtknepdis = 0;
    }
#endif

    return 0;
#undef CLEAR_OUT_EP_INTR
}

RAM_TEXT_SECTION
int32_t usb_dc_handle_out_ep_intr_forisoirq(T_USB_DC *pcd)
{
    uint32_t ep_intr;
    uint32_t epnum = 0;
    T_USB_DC_EP *ep;

    uint8_t num_out_eps = pcd->num_out_eps;
    //dctl_data_t dctl = {.d32 = 0 };
    //gintmsk_data_t gintmsk = {.d32 = 0 };

    /* Read in the device interrupt bits */
    ep_intr = usb_dc_read_dev_all_out_ep_intr_forisoirq();
    for (epnum = 0; epnum <= num_out_eps; epnum++)
    {
        if (ep_intr & (0x1 << epnum))
        {
            /* Get EP pointer */
            ep = get_out_ep_forisoirq(pcd, epnum);
            if (ep->dwc_ep.type != DWC_OTG_EP_TYPE_ISOC)
            {
                continue;
            }
            if (ep->isr_handler)
            {
                ep->isr_handler(ep, epnum);
            }
            //usb_dc_handle_out_epn_intr_forisoirq(ep, epnum);
        }

    }
    return 0;

}

RAM_TEXT_SECTION
int32_t usb_dc_handle_intr_forisoirq(T_USB_DC *pcd)
{
    gintsts_data_t gintr_status;
    int32_t retval = 0;

    gintr_status.d32 = DWC_READ_REG32(&REGS_CORE_GLOBAL->gintsts) &
                       DWC_READ_REG32(&REGS_CORE_GLOBAL->gintmsk);

    if (gintr_status.b.inepint)
    {
        retval |= usb_dc_handle_in_ep_intr_forisoirq(pcd);
    }

    if (gintr_status.b.outepintr)
    {
        retval |= usb_dc_handle_out_ep_intr_forisoirq(pcd);
    }

    return retval;
}



int32_t usb_dc_handle_isoc_out_xfer_fail_intr(T_USB_DC *pcd, T_USB_DC_EP *ep)
{
    dwc_ep_t *dwc_ep = &ep->dwc_ep;
    T_USB_DC_XFER_EXCEPTION xfer_exception = dwc_ep->xfer_exception;

    if (xfer_exception == USB_DC_XFER_EXCEPTION_BNA)
    {
        /*
        * This checking is performed to prevent first "false" BNA
        * handling occuring right after reconnect
        */
        if (dwc_ep->next_frame != 0xffffffff)
        {
            usb_dc_xfer_iso_exception_handle(dwc_ep);
        }
    }
    else if (xfer_exception == USB_DC_XFER_EXCEPTION_TKNEPDIS)
    {
        usb_dc_xfer_iso_exception_handle(dwc_ep);
    }

    return 0;
}

int32_t usb_dc_handle_isoc_in_xfer_fail_intr(T_USB_DC *pcd, T_USB_DC_EP *ep)
{
    dwc_ep_t *dwc_ep = &ep->dwc_ep;
    T_USB_DC_XFER_EXCEPTION xfer_exception = dwc_ep->xfer_exception;

    if (xfer_exception == USB_DC_XFER_EXCEPTION_BNA)
    {
        /*
        * This checking is performed to prevent first "false" BNA
        * handling occuring right after reconnect
        */
        dwc_ep = &ep->dwc_ep;
        if (dwc_ep->next_frame != 0xffffffff)
        {
            usb_dc_xfer_iso_exception_handle(dwc_ep);
        }
    }

    return 0;
}
#endif



