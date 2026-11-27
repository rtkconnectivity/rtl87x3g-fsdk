#include <string.h>
#include "errno.h"
#include "section.h"
#include "usb_dc_xfer.h"
#include "usb_dbg.h"

extern uint16_t g_otg_debug_selection;

void dwc_otg_ep_write_packet(dwc_ep_t *ep, int dma);
/**
 * This function reads a setup packet from the Rx FIFO into the destination
 * buffer. This function is called from the Rx Status Queue Level (RxStsQLvl)
 * Interrupt routine when a SETUP packet has been received in Slave mode.
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param dest Destination buffer for packet data.
 */
void dwc_otg_read_setup_packet(uint32_t *dest)
{
    device_grxsts_data_t status;
    /* Get the 8 bytes of a setup transaction data */

    USB_PRINT_INFO0("dwc_otg_read_setup_packet:"" ++");

    /* Pop 2 DWORDS off the receive data FIFO into memory */
    dest[0] = DWC_READ_REG32(core_if->data_fifo[0]);
    dest[1] = DWC_READ_REG32(core_if->data_fifo[0]);
    if (core_if->snpsid >= OTG_CORE_REV_3_00a)
    {
        status.d32 =
            DWC_READ_REG32(&REGS_CORE_GLOBAL->grxstsp);
        USB_PRINT_INFO5("dwc_otg_read_setup_packet:"" EP:%d BCnt:%d "
                        "pktsts:%x Frame:%d(0x%0x)",
                        status.b.epnum, status.b.bcnt, status.b.pktsts,
                        status.b.fn, status.b.fn);

    }
}

/**
 * This function is called when to write ISOC data into appropriate dedicated
 * periodic FIFO.
 */
int32_t write_isoc_tx_fifo(dwc_ep_t *dwc_ep)
{
    dwc_otg_dev_if_t *dev_if = core_if->dev_if;
    dtxfsts_data_t txstatus = {.d32 = 0 };
    uint32_t len = 0;
    int epnum = dwc_ep->num;
    int dwords;

    USB_PRINT_INFO1("write_isoc_tx_fifo:"" Dedicated TxFifo Empty: %d ", epnum);

    len = dwc_ep->xfer_len - dwc_ep->xfer_count;

    if (len > dwc_ep->maxpacket)
    {
        len = dwc_ep->maxpacket;
    }

    dwords = (len + 3) / 4;

    /* While there is space in the queue and space in the FIFO and
     * More data to tranfer, Write packets to the Tx FIFO */
    txstatus.d32 = DWC_READ_REG32(&REGS_DEV_IN_EPS(epnum)->dtxfsts);
    USB_PRINT_INFO2("write_isoc_tx_fifo:"" b4 dtxfsts[%d]=0x%08x", epnum, txstatus.d32);

    while (txstatus.b.txfspcavail >= dwords &&
           dwc_ep->xfer_count < dwc_ep->xfer_len && dwc_ep->xfer_len != 0)
    {
        /* Write the FIFO */
        dwc_otg_ep_write_packet(core_if, dwc_ep, 0);

        len = dwc_ep->xfer_len - dwc_ep->xfer_count;
        if (len > dwc_ep->maxpacket)
        {
            len = dwc_ep->maxpacket;
        }

        dwords = (len + 3) / 4;
        txstatus.d32 =
            DWC_READ_REG32(&REGS_DEV_IN_EPS(epnum)->dtxfsts);
        USB_PRINT_INFO2("write_isoc_tx_fifo:"" dtxfsts[%d]=0x%08x", epnum,
                        txstatus.d32);
    }

    USB_PRINT_INFO2("write_isoc_tx_fifo:"" b4 dtxfsts[%d]=0x%08x", epnum,
                    DWC_READ_REG32(&REGS_DEV_IN_EPS(epnum)->dtxfsts));

    return 1;
}


/**
 * This function writes a packet into the Tx FIFO associated with the
 * EP. For non-periodic EPs the non-periodic Tx FIFO is written.  For
 * periodic EPs the periodic Tx FIFO associated with the EP is written
 * with all packets for the next micro-frame.
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param ep The EP to write packet for.
 * @param dma Indicates if DMA is being used.
 */
void dwc_otg_ep_write_packet(dwc_ep_t *ep,
                             int dma)
{
    /**
     * The buffer is padded to DWORD on a per packet basis in
     * slave/dma mode if the MPS is not DWORD aligned. The last
     * packet, if short, is also padded to a multiple of DWORD.
     *
     * ep->xfer_buff always starts DWORD aligned in memory and is a
     * multiple of DWORD in length
     *
     * ep->xfer_len can be any number of bytes
     *
     * ep->xfer_count is a multiple of ep->maxpacket until the last
     *  packet
     *
     * FIFO access is DWORD */

    uint32_t i;
    uint32_t byte_count;
    uint32_t dword_count;
    uint32_t *fifo;
    uint32_t *data_buff = (uint32_t *) ep->xfer_buff;
    uint16_t dbg = (g_otg_debug_selection & OTG_DBG_CIL);

    if (ep->xfer_count >= ep->xfer_len)
    {
        if (dbg)
        {
            USB_PRINT_WARN1("dwc_otg_ep_write_packet:"" No data for EP%d!!!", ep->num);
        }
        return;
    }

    /* Find the byte length of the packet either short packet or MPS */
    if ((ep->xfer_len - ep->xfer_count) < ep->maxpacket)
    {
        byte_count = ep->xfer_len - ep->xfer_count;
    }
    else
    {
        byte_count = ep->maxpacket;
    }

    /* Find the DWORD length, padded by extra bytes as neccessary if MPS
     * is not a multiple of DWORD */
    dword_count = (byte_count + 3) / 4;

#ifdef VERBOSE
#ifdef OTGDEBUG
    dump_msg(ep->xfer_buff, byte_count);
#endif
#endif

    /**@todo NGS Where are the Periodic Tx FIFO addresses
     * intialized?  What should this be? */

    fifo = core_if->data_fifo[ep->num];

    if (dbg)
    {
        USB_PRINT_TRACE4("dwc_otg_ep_write_packet:"" fifo=%p buff=%p *p=%08x bc=%d",
                         fifo, data_buff, *data_buff, byte_count);
    }


    if (!dma)
    {
        for (i = 0; i < dword_count; i++, data_buff++)
        {
            DWC_WRITE_REG32(fifo, *data_buff);
        }
    }

    ep->xfer_count += byte_count;
    ep->xfer_buff += byte_count;
    ep->dma_addr += byte_count;
}


/**
 * This function reads a packet from the Rx FIFO into the destination
 * buffer. To read SETUP data use dwc_otg_read_setup_packet.
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param dest    Destination buffer for the packet.
 * @param bytes  Number of bytes to copy to the destination.
 */
void dwc_otg_read_packet(uint8_t *dest, uint16_t bytes)
{
    int i;
    int word_count = (bytes + 3) / 4;

    volatile uint32_t *fifo = core_if->data_fifo[0];
    uint32_t *data_buff = (uint32_t *) dest;

    /**
     * @todo Account for the case where _dest is not dword aligned. This
     * requires reading data from the FIFO into a uint32_t temp buffer,
     * then moving it into the data buffer.
     */

    USB_PRINT_INFO3("dwc_otg_read_packet:"" (%p,%p,%d)", core_if, dest, bytes);

    for (i = 0; i < word_count; i++, data_buff++)
    {
        *data_buff = DWC_READ_REG32(fifo);
    }

    return;
}

#ifdef DWC_EN_ISOC

/**
 * This function writes isoc data per 1 (micro)frame into tx fifo
 *
 * @param core_if Programming view of DWC_otg controller.
 * @param ep The EP to start the transfer on.
 *
 */
void write_isoc_frame_data(dwc_ep_t *ep)
{
    dtxfsts_data_t txstatus = {.d32 = 0 };
    uint32_t len = 0;
    uint32_t dwords;

    ep->xfer_len = ep->data_per_frame;
    ep->xfer_count = 0;

    len = ep->xfer_len - ep->xfer_count;

    if (len > ep->maxpacket)
    {
        len = ep->maxpacket;
    }

    dwords = (len + 3) / 4;

    /* While there is space in the queue and space in the FIFO and
     * More data to tranfer, Write packets to the Tx FIFO */
    txstatus.d32 =
        DWC_READ_REG32(&REGS_DEV_IN_EPS(ep->num)->dtxfsts);
    DWC_DEBUGPL(DBG_PCDV, "b4 dtxfsts[%d]=0x%08x", ep->num, txstatus.d32);

    while (txstatus.b.txfspcavail > dwords &&
           ep->xfer_count < ep->xfer_len && ep->xfer_len != 0)
    {
        /* Write the FIFO */
        dwc_otg_ep_write_packet(core_if, ep, 0);

        len = ep->xfer_len - ep->xfer_count;
        if (len > ep->maxpacket)
        {
            len = ep->maxpacket;
        }

        dwords = (len + 3) / 4;
        txstatus.d32 =
            DWC_READ_REG32(&REGS_DEV_IN_EPS(ep->num)->dtxfsts);
        DWC_DEBUGPL(DBG_PCDV, "dtxfsts[%d]=0x%08x", ep->num,
                    txstatus.d32);
    }
}

#endif /* DWC_EN_ISOC */
