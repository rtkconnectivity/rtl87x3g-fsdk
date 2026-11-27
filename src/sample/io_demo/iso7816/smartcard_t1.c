/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

/* Includes ------------------------------------------------------------------*/
#include <string.h>
#include "smartcard_t1.h"
#include "rtl_iso7816.h"
#include "loop_queue.h"
#include "trace.h"

/* Globals ------------------------------------------------------------------*/
SC_T1_Protocol_T SC_T1_Protocol;
T1_TPDU_T g_t1_cb;

/* CRC16 look-up table */
static const uint16_t crctab[256] =
{
    0x0000, 0x1189, 0x2312, 0x329b, 0x4624, 0x57ad, 0x6536, 0x74bf,
    0x8c48, 0x9dc1, 0xaf5a, 0xbed3, 0xca6c, 0xdbe5, 0xe97e, 0xf8f7,
    0x1081, 0x0108, 0x3393, 0x221a, 0x56a5, 0x472c, 0x75b7, 0x643e,
    0x9cc9, 0x8d40, 0xbfdb, 0xae52, 0xdaed, 0xcb64, 0xf9ff, 0xe876,
    0x2102, 0x308b, 0x0210, 0x1399, 0x6726, 0x76af, 0x4434, 0x55bd,
    0xad4a, 0xbcc3, 0x8e58, 0x9fd1, 0xeb6e, 0xfae7, 0xc87c, 0xd9f5,
    0x3183, 0x200a, 0x1291, 0x0318, 0x77a7, 0x662e, 0x54b5, 0x453c,
    0xbdcb, 0xac42, 0x9ed9, 0x8f50, 0xfbef, 0xea66, 0xd8fd, 0xc974,
    0x4204, 0x538d, 0x6116, 0x709f, 0x0420, 0x15a9, 0x2732, 0x36bb,
    0xce4c, 0xdfc5, 0xed5e, 0xfcd7, 0x8868, 0x99e1, 0xab7a, 0xbaf3,
    0x5285, 0x430c, 0x7197, 0x601e, 0x14a1, 0x0528, 0x37b3, 0x263a,
    0xdecd, 0xcf44, 0xfddf, 0xec56, 0x98e9, 0x8960, 0xbbfb, 0xaa72,
    0x6306, 0x728f, 0x4014, 0x519d, 0x2522, 0x34ab, 0x0630, 0x17b9,
    0xef4e, 0xfec7, 0xcc5c, 0xddd5, 0xa96a, 0xb8e3, 0x8a78, 0x9bf1,
    0x7387, 0x620e, 0x5095, 0x411c, 0x35a3, 0x242a, 0x16b1, 0x0738,
    0xffcf, 0xee46, 0xdcdd, 0xcd54, 0xb9eb, 0xa862, 0x9af9, 0x8b70,
    0x8408, 0x9581, 0xa71a, 0xb693, 0xc22c, 0xd3a5, 0xe13e, 0xf0b7,
    0x0840, 0x19c9, 0x2b52, 0x3adb, 0x4e64, 0x5fed, 0x6d76, 0x7cff,
    0x9489, 0x8500, 0xb79b, 0xa612, 0xd2ad, 0xc324, 0xf1bf, 0xe036,
    0x18c1, 0x0948, 0x3bd3, 0x2a5a, 0x5ee5, 0x4f6c, 0x7df7, 0x6c7e,
    0xa50a, 0xb483, 0x8618, 0x9791, 0xe32e, 0xf2a7, 0xc03c, 0xd1b5,
    0x2942, 0x38cb, 0x0a50, 0x1bd9, 0x6f66, 0x7eef, 0x4c74, 0x5dfd,
    0xb58b, 0xa402, 0x9699, 0x8710, 0xf3af, 0xe226, 0xd0bd, 0xc134,
    0x39c3, 0x284a, 0x1ad1, 0x0b58, 0x7fe7, 0x6e6e, 0x5cf5, 0x4d7c,
    0xc60c, 0xd785, 0xe51e, 0xf497, 0x8028, 0x91a1, 0xa33a, 0xb2b3,
    0x4a44, 0x5bcd, 0x6956, 0x78df, 0x0c60, 0x1de9, 0x2f72, 0x3efb,
    0xd68d, 0xc704, 0xf59f, 0xe416, 0x90a9, 0x8120, 0xb3bb, 0xa232,
    0x5ac5, 0x4b4c, 0x79d7, 0x685e, 0x1ce1, 0x0d68, 0x3ff3, 0x2e7a,
    0xe70e, 0xf687, 0xc41c, 0xd595, 0xa12a, 0xb0a3, 0x8238, 0x93b1,
    0x6b46, 0x7acf, 0x4854, 0x59dd, 0x2d62, 0x3ceb, 0x0e70, 0x1ff9,
    0xf78f, 0xe606, 0xd49d, 0xc514, 0xb1ab, 0xa022, 0x92b9, 0x8330,
    0x7bc7, 0x6a4e, 0x58d5, 0x495c, 0x3de3, 0x2c6a, 0x1ef1, 0x0f78
};

/* Functions ------------------------------------------------------------------*/
/**
  * @brief  Compute the LRC of a data buffer.
  * @param  data: a pointer to the data buffer.
  * @param  len: the length of the data buffer.
  * @param  rc: a pointer that will contain the LRC value.
  * @retval uint8_t the length of LRC field (= 1).
  */
uint8_t csum_lrc_compute(uint8_t *rc, uint8_t *data, uint32_t len)
{
    uint8_t lrc = 0;

    while (len--)
    {
        lrc ^= *data++;
    }

    if (rc)
    {
        *rc = lrc;
    }

    /* 1 byte */
    return 1;
}

/**
  * @brief  Compute the CRC16 of a data buffer.
  * @param  data: a pointer to the data buffer.
  * @param  len: the length of the data buffer.
  * @param  rc: a pointer that will contain the CRC value.
  * @retval uint8_t the length of LRC field (= 2).
  */
uint8_t csum_crc_compute(uint8_t *rc, uint8_t *data, uint32_t len)
{
    uint16_t crc = 0xFFFF;

    while (len--)
    {
        crc = ((crc >> 8) & (uint32_t)0xFF) ^ crctab[(crc ^ *data++) & (uint32_t)0xFF];
    }

    if (rc)
    {
        rc[0] = (crc >> 8) & (uint32_t)0xFF;
        rc[1] = crc & 0xFF;
    }

    /* 2 bytes */
    return 2;
}

/**
  * @brief  Determine the type of a block.
  * @param  pcb: the PCB field of the block (the 2nd byte of the prologue field).
  * @return int8_t the type of the block.
  * @retval The returned value can be one of the following:
  *         - T1_I_BLOCK : in case of I-Block.
  *         - T1_R_BLOCK : in case of R-Block.
  *         - T1_S_BLOCK : in case of S-Block.
  */
uint8_t SC_T1_GetBlockType(uint8_t pcb)
{
    uint8_t block_type = T1_I_BLOCK;

    switch (pcb & 0xC0)
    {
    case T1_R_BLOCK:
        block_type =  T1_R_BLOCK;
        break;

    case T1_S_BLOCK:
        block_type =  T1_S_BLOCK;
        break;

    default:
        break;
    }

    return block_type;
}

uint8_t SC_T1_GetSBlockType(uint8_t pcb)
{
    uint8_t s_block_type = T1_S_RESYNCH;

    switch (pcb & T1_S_MASK)
    {
    case T1_S_RESYNCH:
        s_block_type =  T1_S_RESYNCH;
        break;

    case T1_S_IFS:
        s_block_type =  T1_S_IFS;
        break;

    case T1_S_ABORT:
        s_block_type =  T1_S_ABORT;
        break;

    case T1_S_WTX:
        s_block_type =  T1_S_WTX;
        break;

    default:
        break;
    }

    return s_block_type;
}

/**
  * @brief  Build a Block.
  * @param  p_t1: pointer to context structure of T=1 protocol.
  * @param  p_tx_block: a pointer to the buffer of the block to be sent.
  * @param  nad: the value of the node address.
  * @param  pcb: the PCB byte to be sent in the prologue field.
  * @param  p_tx_buff: a pointer to the structure of the buffer to be sent.
  * @param  p_tx_inf_len: a pointer to a variable that contains the length of
  *         the information field (INF).
  * @return The length of the whole block (NAD+PCB+LEN+INF+EDC).
  */
uint32_t SC_T1_BuildBlock(uint8_t pcb, uint8_t *pBuf, uint16_t *pLastSendLen)
{
    uint8_t *data_addr = pBuf;
    uint16_t len = 0;
    uint8_t more = 0;
    uint8_t rc_len = 0;

    switch (SC_T1_GetBlockType(pcb))
    {
    case T1_I_BLOCK:
        len = g_t1_cb.tx_data_len;
        if (len > g_t1_cb.t1.ifsc)
        {
            pcb |= T1_I_MORE_BLOCKS;
            len = g_t1_cb.t1.ifsc;
            more = 1;
        }

        pcb |= g_t1_cb.ns << T1_I_NS_SHIFT;
        g_t1_cb.more = more;
        break;

    case T1_R_BLOCK:
        pcb |= g_t1_cb.nr << T1_R_NR_SHIFT;
        break;

    case T1_S_BLOCK:
        if (((pcb & 0x0F) == T1_S_IFS)
            || ((pcb & 0x0F) == T1_S_WTX))
        {
            len = 1;
        }
    default:
        break;
    }

    /* Build the Prologue field */
    g_t1_cb.tx_buf[0] = g_t1_cb.prologue.nad; /* NAD field */
    g_t1_cb.tx_buf[1] = pcb; /* PCB field */
    g_t1_cb.tx_buf[2] = (uint8_t)len; /* The length of the data field (INF field) */

    if (len)
    {
        memcpy(&g_t1_cb.tx_buf[3], data_addr, len);
    }

    /* Compute the checksum of the buffer (from NAD to INF) and
       return the value of the length of the whole buffer NAD -> CRC */
    rc_len = g_t1_cb.t1.checksum(&g_t1_cb.tx_buf[len + 3], g_t1_cb.tx_buf, len + 3);

    /* memorize the last sent block */
    /* only 4 bytes since we are only interested in R-blocks */
    memcpy(g_t1_cb.previous_block, g_t1_cb.tx_buf, 3 + rc_len);

    if (pLastSendLen)
    {
        *pLastSendLen = len;
    }

    /* Return the length of the whole buffer(NAD+PCB+LEN+INF+EDC). */
    return (3 + len + rc_len);
}

/**
  * @brief  rebuild the last sent R-Block.
  * @param  p_t1: pointer to p_t1 structure of T=1 protocol.
  * @param  pblock: a pointer to a buffer to send.
  * @retval the length of the block. The returned value can
  *   be one of the following:
  *     - =!0 : the length of the R-Block.
  *     - 0 : if the previous block wasn't a R-Block.
  */
static uint16_t SC_T1_RebuildBlock(void)
{
    uint8_t pcb = g_t1_cb.previous_block[1];

    /* Copy the last sent block. */
    if (T1_R_BLOCK == SC_T1_GetBlockType(pcb))
    {
        memcpy(g_t1_cb.tx_buf, g_t1_cb.previous_block, 3 + g_t1_cb.t1.rc_len);
    }
    else
    {
        /* ---previous block was not R-Block: PCB = pcb--- */
        return 0;
    }

    /* 3 bytes of prologue field + EDC length */
    return (3 + g_t1_cb.t1.rc_len);
}
static SC_TASK_ERR_E SC_T1_TransmitBlock(uint16_t slen)
{
    extern uint8_t TX_Done_Flag;
    TX_Done_Flag = 0;
    ISO7816_SendData(g_t1_cb.tx_buf, slen);
    for (uint16_t i = 0; i < slen; i++)
    {
        IO_PRINT_INFO2("SC_T1_TransmitBlock: data%d = 0x%X \r\n", i, g_t1_cb.tx_buf[i]);
    }
    while (!TX_Done_Flag);
    return TASK_ERR_NOERR;
}

static SC_TASK_ERR_E SC_T1_ReceiveBlock(uint16_t *slen, uint32_t bwt)
{
    uint16_t data_len = 0;
    uint8_t data[256] = {0};
    if (ISO7816_RX_Queue.data_size > 0)
    {
//        ISO7816_DelayCycle(10000);
        uint8_t ret = loop_queue_data_out(data, &data_len);
        IO_PRINT_INFO1("SC_T1_ReceiveBlock: data_length= %d \r\n", data_len);

        for (uint32_t i = 0; i < data_len; i++)
        {
            IO_PRINT_INFO2("SC_T1_ReceiveBlock: data%d = 0x%X \r\n", i, data[i]);
        }
        memcpy(g_t1_cb.rx_buf, data, data_len);
    }
    return TASK_ERR_NOERR;
}

static SC_TASK_ERR_E SC_T1_ExchangeBlock(uint16_t slen, uint16_t *rlen)
{
    SC_TASK_ERR_E status;
    uint32_t newBWT = g_t1_cb.t1.bwt;

    status = SC_T1_TransmitBlock(slen);
    //TOKEN_LOG(LOG_MOD_SIMC, RT_LOG_LEVEL_INFO, 4134, "Transmit block status: %x\n",status);
    if (status != TASK_ERR_NOERR)
    {
        //TOKEN_LOG(LOG_MOD_SIMC, RT_LOG_LEVEL_FATAL, 4135, "Error: Transmit block fail\n");
        return TASK_ERR_HW;
    }

    newBWT *= g_t1_cb.wtx;
    status = SC_T1_ReceiveBlock(rlen, newBWT);
    //TOKEN_LOG(LOG_MOD_SIMC, RT_LOG_LEVEL_INFO, 4136, "Receive block status: %x\n",status);
    if (TASK_ERR_NOERR != status)
    {
        //TOKEN_LOG(LOG_MOD_SIMC, RT_LOG_LEVEL_FATAL, 4137, "Error: Receive block fail\n");
        if (TASK_ERR_OVERRUN == status)
        {
            return TASK_ERR_HW;
        }

    }
    /* reset wtx */
    g_t1_cb.wtx = 0;

    return status;
}

void SC_T1_ProtocolInit(SC_T1_Protocol_T *pT1)
{
    g_t1_cb.t1.ifsc = 32;
    g_t1_cb.t1.ifsd = 32;
    /* Set parameter: LRC is selected for EDC. */
    g_t1_cb.t1.rc_len = 1;
    g_t1_cb.t1.checksum = csum_lrc_compute;
    g_t1_cb.retries = 3;
    g_t1_cb.nr = 0;
    g_t1_cb.ns = 0;
}

/*
 *@param    ifsd: the new ifsd terminal indicates
*/
SC_TASK_ERR_E SC_T1_AdjustIFSD(uint8_t ifsd)
{
    SC_TASK_ERR_E status;
    uint16_t send_len = 0;
    uint16_t receive_len = 0;
    uint8_t sblk = ifsd;

    while (1)
    {
        send_len = SC_T1_BuildBlock(T1_S_BLOCK | T1_S_IFS, &sblk, 0);

        /* Send the block. */
        status = SC_T1_ExchangeBlock(send_len, &receive_len);

        g_t1_cb.retries--;

        if (g_t1_cb.retries <= 0)
        {
            g_t1_cb.state = T1_STATE_INACTIVE;
            return TASK_ERR_RESET;
        }

        if (status == TASK_ERR_HW)
        {
            g_t1_cb.state = T1_STATE_INACTIVE;
            return TASK_ERR_RESET;
        }

        if ((status == TASK_ERR_TIMEOUT)
            || (status == TASK_ERR_PARITY)
            || (status == TASK_ERR_EDC)
            || (g_t1_cb.rx_buf[NAD] != 0)
            || (g_t1_cb.rx_buf[LEN] != 1)
            || (g_t1_cb.rx_buf[PCB] != (T1_S_BLOCK | T1_S_RESPONSE | T1_S_IFS))
            || (g_t1_cb.rx_buf[INF] != ifsd))
        {
            continue;
        }

        /* no more error */
        g_t1_cb.t1.ifsd = ifsd;
        g_t1_cb.t1.ifsc = ifsd;
        return TASK_ERR_NOERR;
    }
}

static uint8_t SC_T1_GetSeqNum(uint8_t pcb)
{
    switch (pcb & 0xC0)
    {
    case T1_R_BLOCK:
        return (pcb >> T1_R_NR_SHIFT) & 1;
    case T1_S_BLOCK:
        return 0;
    default:
        return (pcb >> T1_I_NS_SHIFT) & 1;
    }
}

/* return S(resync request) block size*/
static SC_TASK_ERR_E SC_T1_ResynchHandler(uint16_t *pTxLen)
{
    if (g_t1_cb.resynchs == 0)
    {
        return TASK_ERR_RESET;
    }

    /* ISO 7816-3 Rule 6 */
    g_t1_cb.resynchs--;
    g_t1_cb.state = T1_STATE_RESYNCH;
    g_t1_cb.ns = 0;
    g_t1_cb.nr = 0;
    g_t1_cb.more = 0;
    g_t1_cb.retries = 1;

    *pTxLen = SC_T1_BuildBlock(T1_S_BLOCK | T1_S_RESYNCH, NULL, NULL);

    return TASK_ERR_NOERR;
}

SC_TASK_ERR_E SC_T1_ExchangeAPDU(uint8_t *pTxDataBuf, uint16_t vTxDatalen,
                                 uint16_t *pRxDataLen, uint16_t MaxDataBufLen)
{
    SC_TASK_ERR_E status;
    uint16_t tx_len = 0;
    uint16_t rx_len = 0;

    uint8_t  pcb;
    uint8_t  sblk[5] = {0};
    uint8_t *p_send_data_addr = pTxDataBuf;
    uint8_t *p_rev_data_addr = pTxDataBuf;//SIMC_ExchangeT1_Buf;
    uint16_t last_send_len = 0;

    /* init g_t1_cb */
    g_t1_cb.state = T1_STATE_SENDING;
    g_t1_cb.retries = SC_T1_RETRY_TIMES;
    g_t1_cb.resynchs = SC_T1_RESYNCH_TIMES;
    g_t1_cb.tx_data_len = vTxDatalen;
    g_t1_cb.rx_data_len = 0;

    tx_len = SC_T1_BuildBlock(T1_I_BLOCK, p_send_data_addr, &last_send_len);

    while (1)
    {
        g_t1_cb.retries--;

        status = SC_T1_ExchangeBlock(tx_len, &rx_len);

        if (status == TASK_ERR_HW)
        {
            g_t1_cb.state = T1_STATE_INACTIVE;
            return TASK_ERR_RESET;
        }

        if (status == TASK_ERR_TIMEOUT)
        {
            if (g_t1_cb.state == T1_STATE_RESYNCH)
            {
                if (SC_T1_ResynchHandler(&tx_len) == TASK_ERR_NOERR)
                {
                    continue;
                }
                else
                {
                    g_t1_cb.state = T1_STATE_INACTIVE;
                    return TASK_ERR_RESET;
                }
            }
            if (g_t1_cb.retries <= 0)
            {
                if (g_t1_cb.start_flag != 1)
                {
                    if (SC_T1_ResynchHandler(&tx_len) == TASK_ERR_NOERR)
                    {
                        continue;
                    }
                }

                g_t1_cb.state = T1_STATE_INACTIVE;
                return TASK_ERR_RESET;
            }


            if (T1_R_BLOCK == SC_T1_GetBlockType(g_t1_cb.previous_block[PCB]))
            {
                tx_len = SC_T1_RebuildBlock();
                continue;
            }

            if (g_t1_cb.state == T1_STATE_ABORT)
            {
                tx_len = SC_T1_BuildBlock(T1_S_BLOCK | T1_S_ABORT, NULL, NULL);
                continue;
            }

            tx_len = SC_T1_BuildBlock(T1_R_BLOCK | T1_R_OTHER_ERROR, NULL, NULL);
            continue;
        }

        if ((status == TASK_ERR_PARITY) || (status == TASK_ERR_EDC))
        {
            //TOKEN_LOG(LOG_MOD_SIMC, RT_LOG_LEVEL_FATAL, 4139, "parity error\n");
            if (g_t1_cb.retries <= 0)
            {
                if (g_t1_cb.start_flag != 1)
                {
                    if (SC_T1_ResynchHandler(&tx_len) == TASK_ERR_NOERR)
                    {
                        continue;
                    }
                }
                g_t1_cb.state = T1_STATE_INACTIVE;
                return TASK_ERR_RESET;
            }

            if (T1_R_BLOCK == SC_T1_GetBlockType(g_t1_cb.previous_block[PCB]))
            {
                tx_len = SC_T1_RebuildBlock();
                continue;
            }

            if (g_t1_cb.state == T1_STATE_ABORT)
            {
                tx_len = SC_T1_BuildBlock(T1_S_BLOCK | T1_S_ABORT, NULL, NULL);
                continue;
            }

            tx_len = SC_T1_BuildBlock(T1_R_BLOCK | T1_R_EDC_ERROR, NULL, NULL);
            continue;
        }

        if ((status == TASK_ERR_NAD) || (status == TASK_ERR_LEN) || (status == TASK_ERR_SYNC))
        {
            //TOKEN_LOG(LOG_MOD_SIMC, RT_LOG_LEVEL_FATAL, 4140, "Block error\n");
            if (g_t1_cb.retries <= 0)
            {
                if (g_t1_cb.start_flag != 1)
                {
                    if (SC_T1_ResynchHandler(&tx_len) == TASK_ERR_NOERR)
                    {
                        continue;
                    }
                }
                g_t1_cb.state = T1_STATE_INACTIVE;
                return TASK_ERR_RESET;
            }

            if (T1_R_BLOCK == SC_T1_GetBlockType(g_t1_cb.previous_block[PCB]))
            {
                tx_len = SC_T1_RebuildBlock();
                continue;
            }

            if (g_t1_cb.state == T1_STATE_ABORT)
            {
                tx_len = SC_T1_BuildBlock(T1_S_BLOCK | T1_S_ABORT, NULL, NULL);
                continue;
            }

            tx_len = SC_T1_BuildBlock(T1_R_BLOCK | T1_R_OTHER_ERROR, NULL, NULL);
            continue;
        }

        pcb = g_t1_cb.rx_buf[PCB];
        switch (SC_T1_GetBlockType(pcb))
        {
        case T1_I_BLOCK:
            {
                /* The first I-block sent by the ICC indicates
                   the last block we sent was received successfully. */
                if (g_t1_cb.state == T1_STATE_SENDING)
                {
                    p_send_data_addr += last_send_len;
                    last_send_len = 0;
                    g_t1_cb.ns ^= 1;
                }

                g_t1_cb.state = T1_STATE_RECEIVING;

                /** If the received I block sent doesn't match
                  * what we expected it to send, reply with an R block. */
                if (SC_T1_GetSeqNum(pcb) != g_t1_cb.nr)
                {
                    if (g_t1_cb.retries <= 0)
                    {
                        if (g_t1_cb.start_flag != 1)
                        {
                            if (SC_T1_ResynchHandler(&tx_len) == TASK_ERR_NOERR)
                            {
                                continue;
                            }
                        }
                        g_t1_cb.state = T1_STATE_INACTIVE;
                        return TASK_ERR_RESET;
                    }
                    tx_len = SC_T1_BuildBlock(T1_R_BLOCK | T1_R_OTHER_ERROR, NULL, NULL);
                    continue;
                }

                /* Receive I block successfully, change expected sequence number */
                g_t1_cb.nr ^= 1;

                /* Read Received INF data from driver to UAI Rx datalen is the block size - 4*/
                for (uint16_t i = 0; i < rx_len; i++)
                {
                    *p_rev_data_addr = g_t1_cb.rx_buf[i + INF];
                    p_rev_data_addr++ ;
                }

                /* Change data length has been received*/
                g_t1_cb.rx_data_len += rx_len;
                *pRxDataLen = g_t1_cb.rx_data_len;

                /** RxDataLen is data lenth has been received
                  * vTxDatalen is max expected data lenth from UAI*/
                if (*pRxDataLen > MaxDataBufLen)
                {
                    g_t1_cb.state = T1_STATE_INACTIVE;
                    return TASK_ERR_OVERRUN;
                }

                /* If received an I block, clear start_flag */
                if (g_t1_cb.start_flag == 1)
                {
                    g_t1_cb.start_flag = 0;
                }

                /* If received no chain, the session done */
                if ((pcb & T1_I_MORE_BLOCKS) == 0)
                {
                    return TASK_ERR_NOERR;
                }

                /** If received no chain,
                  * transmit R block with expected sequence number */
                tx_len = SC_T1_BuildBlock(T1_R_BLOCK, NULL, NULL);

                break;
            }
        case T1_R_BLOCK:
            {
                if ((g_t1_cb.rx_buf[LEN] != 0x00) /* length != 0x00 (illegal) */
                    || (pcb & 0x20)               /* b6 of pcb is set */
                    || ((SC_T1_GetSeqNum(pcb) != g_t1_cb.ns) && (!g_t1_cb.more)))
                {
                    if (g_t1_cb.retries <= 0)
                    {
                        if (g_t1_cb.start_flag != 1)
                        {
                            if (SC_T1_ResynchHandler(&tx_len) == TASK_ERR_NOERR)
                            {
                                continue;
                            }
                        }
                        g_t1_cb.state = T1_STATE_INACTIVE;
                        return TASK_ERR_RESET;
                    }

                    if (T1_R_BLOCK == SC_T1_GetBlockType(g_t1_cb.previous_block[PCB]))
                    {
                        tx_len = SC_T1_RebuildBlock();
                        continue;
                    }

                    tx_len = SC_T1_BuildBlock(T1_R_BLOCK | T1_R_OTHER_ERROR, NULL, NULL);
                    continue;
                }

                if (g_t1_cb.state == T1_STATE_RECEIVING)
                {
                    /* If terminal is at RECEVING state,
                                    it means terminal is receiving a chain*/
                    if (T1_R_BLOCK == SC_T1_GetBlockType(g_t1_cb.previous_block[PCB]))
                    {
                        if (g_t1_cb.retries <= 0)
                        {
                            if (SC_T1_ResynchHandler(&tx_len) == TASK_ERR_NOERR)
                            {
                                continue;
                            }
                            else
                            {
                                g_t1_cb.state = T1_STATE_INACTIVE;
                                return TASK_ERR_RESET;
                            }
                        }

                        tx_len = SC_T1_RebuildBlock();
                        continue;
                    }

                    /* Scenario 27 in 7816-3 */
                    tx_len = SC_T1_BuildBlock(T1_R_BLOCK, NULL, NULL);
                    break;
                }

                /* If termina is at resynch state, retransmit the request or reset */
                if (g_t1_cb.state == T1_STATE_RESYNCH)
                {
                    if (SC_T1_ResynchHandler(&tx_len) == TASK_ERR_NOERR)
                    {
                        continue;
                    }
                    else
                    {
                        g_t1_cb.state = T1_STATE_INACTIVE;
                        return TASK_ERR_RESET;
                    }
                }
                /* If terminal at Abort state, or terminal indicades abort request
                 * retransmit or reset */
                if (g_t1_cb.state == T1_STATE_ABORT)
                {
                    if (g_t1_cb.retries <= 0)
                    {
                        if (SC_T1_ResynchHandler(&tx_len) == TASK_ERR_NOERR)
                        {
                            continue;
                        }
                        else
                        {
                            g_t1_cb.state = T1_STATE_INACTIVE;
                            return TASK_ERR_RESET;
                        }
                    }

                    SC_T1_BuildBlock(T1_S_BLOCK | T1_S_ABORT, NULL, NULL);
                    continue;
                }

                /* If the card expects next block
                            * it means the last I block is received successfully
                            * change writedatepos to transmit next block
                            * change current sequence number and TxDataLen
                            */
                if (SC_T1_GetSeqNum(pcb) != g_t1_cb.ns)
                {
                    p_send_data_addr += last_send_len;
                    g_t1_cb.tx_data_len -= last_send_len;
                    last_send_len = 0;
                    g_t1_cb.ns ^= 1;
                }

                /* If there's no data available,
                 * the card shouldn't be asking for more */
                if ((uint16_t)(p_send_data_addr - pTxDataBuf) == vTxDatalen)
                {
                    if (SC_T1_ResynchHandler(&tx_len) == TASK_ERR_NOERR)
                    {
                        continue;
                    }
                    else
                    {
                        g_t1_cb.state = T1_STATE_INACTIVE;
                        return TASK_ERR_RESET;
                    }
                }

                tx_len = SC_T1_BuildBlock(T1_I_BLOCK, p_send_data_addr, &last_send_len);

                break;
            }
        case T1_S_BLOCK:
            {
                /* If receive resynch response, init protocol*/
                if ((pcb & 0x20) && (g_t1_cb.state == T1_STATE_RESYNCH))
                {
                    g_t1_cb.state = T1_STATE_SENDING;
                    g_t1_cb.resynchs = SC_T1_RESYNCH_TIMES;
                    g_t1_cb.retries = SC_T1_RETRY_TIMES;
                    g_t1_cb.tx_data_len = vTxDatalen;
                    g_t1_cb.rx_data_len = 0;
                    p_rev_data_addr  = NULL;//SIMC_ExchangeT1_Buf;
                    p_send_data_addr = pTxDataBuf;
                    last_send_len = 0;

                    tx_len = SC_T1_BuildBlock(T1_I_BLOCK, p_send_data_addr, &last_send_len);
                    continue;
                }

                /* If receive abort response and need continue. */
                if ((pcb & 0x20) && g_t1_cb.state == T1_STATE_ABORT)
                {
                    g_t1_cb.state = T1_STATE_INACTIVE;
                    return TASK_ERR_VAL_CHECK_FAIL;
                }

                /* If other S response, invalid block */
                if ((pcb & 0x20))
                {
                    if (g_t1_cb.retries <= 0)
                    {
                        if (SC_T1_ResynchHandler(&tx_len) == TASK_ERR_NOERR)
                        {
                            continue;
                        }
                        else
                        {
                            g_t1_cb.state = T1_STATE_INACTIVE;
                            return TASK_ERR_RESET;
                        }
                    }

                    if (T1_R_BLOCK == SC_T1_GetBlockType(g_t1_cb.previous_block[PCB]))
                    {
                        tx_len = SC_T1_RebuildBlock();
                        continue;
                    }

                    tx_len = SC_T1_BuildBlock(T1_R_BLOCK | T1_R_OTHER_ERROR, NULL, NULL);
                    continue;
                }

                /* Received S request from card. */
                switch (pcb & T1_S_MASK)
                {
                case T1_S_RESYNCH:
                    if (g_t1_cb.rx_buf[LEN] != 0)
                    {
                        tx_len = SC_T1_BuildBlock(T1_R_BLOCK | T1_R_OTHER_ERROR, NULL, NULL);
                        continue;
                    }

                    /* The card is not allowed to send a resynch. */
                    if (SC_T1_ResynchHandler(&tx_len) == TASK_ERR_NOERR)
                    {
                        continue;
                    }
                    else
                    {
                        g_t1_cb.state = T1_STATE_INACTIVE;
                        return TASK_ERR_RESET;
                    }

                case T1_S_IFS:
                    if (g_t1_cb.rx_buf[LEN] != 1)
                    {
                        tx_len = SC_T1_BuildBlock(T1_R_BLOCK | T1_R_OTHER_ERROR, NULL, NULL);
                        continue;
                    }

                    if (g_t1_cb.rx_buf[INF] == 0)
                    {
                        if (SC_T1_ResynchHandler(&tx_len) == TASK_ERR_NOERR)
                        {
                            continue;
                        }
                        else
                        {
                            g_t1_cb.state = T1_STATE_INACTIVE;
                            return TASK_ERR_RESET;
                        }
                    }
                    g_t1_cb.t1.ifsc = g_t1_cb.rx_buf[INF];
                    sblk[0] = g_t1_cb.rx_buf[INF];
                    break;

                case T1_S_ABORT:
                    if (g_t1_cb.rx_buf[LEN] != 0)
                    {
                        tx_len = SC_T1_BuildBlock(T1_R_BLOCK | T1_R_OTHER_ERROR, NULL, NULL);
                        continue;
                    }
                    break;

                case T1_S_WTX:
                    if (g_t1_cb.rx_buf[LEN] != 1)
                    {

                        tx_len = SC_T1_BuildBlock(T1_R_BLOCK | T1_R_OTHER_ERROR, NULL, NULL);
                        continue;
                    }

                    g_t1_cb.wtx = g_t1_cb.rx_buf[INF];
                    sblk[0] = g_t1_cb.rx_buf[INF];

                    break;

                default:
                    if (SC_T1_ResynchHandler(&tx_len) == TASK_ERR_NOERR)
                    {
                        continue;
                    }
                    else
                    {
                        g_t1_cb.state = T1_STATE_INACTIVE;
                        return TASK_ERR_RESET;
                    }
                }/* End switch (T1_S_GET_TYPE(pcb))  */

                tx_len = SC_T1_BuildBlock(T1_S_BLOCK | T1_S_RESPONSE | SC_T1_GetSBlockType(pcb), sblk, NULL);
            }/* End case T1_S_BLOCK  */

        }/* End switch (SC_T1_GetBlockType(pcb)) */

        /* Everything went just splendid. */
        g_t1_cb.retries = SC_T1_RETRY_TIMES;
        continue;
    }/* End while(1) */
}

