/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef _SMARTCARD_T1_H_
#define _SMARTCARD_T1_H_

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdbool.h>
#include <stdint.h>

#define SC_T1_BUF_SIZE_MAX  (5 + 254)

#define ISO7816_INIT_CWI            13//0~15
#define ISO7816_INIT_BWI            4//0~9

#define ISO7816_INIT_IFSC           32

#define ISO7816_T1_RETRY_TIMES      (3)
#define ISO7816_T1_RESYNC_TIMES     (3)

#ifdef ISO7816_TX_BUF_SIZE
#undef ISO7816_TX_BUF_SIZE
#define ISO7816_TX_BUF_SIZE              (5 + 256)
#else
#define ISO7816_TX_BUF_SIZE              (5 + 256)
#endif

#ifdef ISO7816_RX_BUF_SIZE
#undef ISO7816_RX_BUF_SIZE
#define ISO7816_RX_BUF_SIZE              (1 + 1 + 256)
#else
#define ISO7816_RX_BUF_SIZE              (1 + 1 + 256)
#endif

#ifdef ISO7816_TX_BUF_SIZE
#undef ISO7816_TX_BUF_SIZE
#define ISO7816_TX_BUF_SIZE              (5 + 256)
#else
#define ISO7816_TX_BUF_SIZE              (5 + 256)
#endif

#ifdef ISO7816_RX_BUF_SIZE
#undef ISO7816_RX_BUF_SIZE
#define ISO7816_RX_BUF_SIZE              (1 + 1 + 256)
#else
#define ISO7816_RX_BUF_SIZE              (1 + 1 + 256)
#endif


#define ISO7816_ETU_DEFAULT_DIV     372

/* WI:Waiting integer CWI: waiting integer N: extra guard integer */
#define ISO7816_INIT_FI             372
#define ISO7816_INIT_WI             10//T=0
#define ISO7816_INIT_CWI            13//0~15, T=1
#define ISO7816_INIT_BWI            4//0~9, T=1

#define SC_INIT_IFSC            32
#define SC_INIT_IFSD            32

#define SC_T1_RETRY_TIMES       (3)
#define SC_T1_RESYNCH_TIMES     (3)

#define NAD     (0)
#define PCB     (1)
#define LEN     (2)
#define INF     (3)

/* T=1 protocol constants */
#define T1_I_BLOCK                  ((uint8_t)0x00)  /* PCB (I-block: b8 = 0)  */
#define T1_R_BLOCK                  ((uint8_t)0x80)  /* PCB (R-block: b8 b7 = 10) */
#define T1_S_BLOCK                  ((uint8_t)0xC0)  /* PCB (S-block: b8 b7 = 11) */
//#define T1_BUFFER_SIZE              ((uint32_t)(4 + 255 + 2)) /* Prologue + Information field + EDC */
/* I block */
#define T1_I_NS_SHIFT               ((uint8_t)6) /* N(S) position (b7) */
#define T1_I_MORE_BLOCKS            ((uint8_t)0x20)  /* PCB (More data bit: b6) */

/* R block */
#define T1_R_NR_SHIFT               ((uint8_t)4) /* N(R) position (b5) */
#define T1_R_EDC_ERROR              ((uint8_t)0x01) /* [b6..b1] = 0-N(R)-0001 */
#define T1_R_OTHER_ERROR            ((uint8_t)0x02) /* [b6..b1] = 0-N(R)-0010 */
#define T1_IS_ERROR(pcb)            ((pcb) & 0x0F)

/* S block  */
#define T1_S_RESYNCH                ((uint8_t)0x00)   /* RESYNCH request: b6->b1: 000000 of PCB S-Block? */
#define T1_S_IFS                    ((uint8_t)0x01)   /* IFS: b6->b1: 000001 of PCB S-Block */
#define T1_S_ABORT                  ((uint8_t)0x02)   /* ABORT: b6->b1: 000010 of PCB S-Block */
#define T1_S_WTX                    ((uint8_t)0x03)   /* WTX: b6->b1: 000011 of PCB S-Block */
#define T1_S_RESPONSE               ((uint8_t)0x20)   /* If response: set bit b6, if request reset b6 in PCB S-Block? */
#define T1_S_MASK                   ((uint8_t)0x0F)   /* S block filtering mask */

/* enum for smartcard err code */
typedef enum
{
    TASK_ERR_NOERR        = 0x00,  // SIM work finished successfully
    TASK_ERR_HW,
    TASK_ERR_TIMEOUT      = 0x0C,  // The timer is out before the end of the service
    TASK_ERR_PARITY,
    TASK_ERR_EDC          = 0x11,  /* T=1 LRC error in the read data */
    TASK_ERR_NAD          = 0x12,  /* T=1 NAD is not 0 */
    TASK_ERR_LEN          = 0x13,  /* T=1 LEN is 0xff */
    TASK_ERR_SYNC,
    TASK_ERR_VAL_CHECK_FAIL,       // VAL check failure
    TASK_ERR_OVERRUN,
    TASK_ERR_RESET,
} SC_TASK_ERR_E;

typedef enum
{
    T1_STATE_ACTIVE,
    T1_STATE_INACTIVE,
    T1_STATE_SENDING,
    T1_STATE_RECEIVING,
    T1_STATE_RESYNCH,
    T1_STATE_ABORT,
} SC_T1_STATE_E;

/* Smartcard communication protocol context ----------------------------------*/
typedef struct
{
    uint8_t     ifsc;   /*!< Maximum length of information field which can be received by the card. */
    uint8_t
    ifsd;   /*!< Maximum length of information field which can be received by the interface device. */
    uint8_t     cwi;
    uint8_t     bwi;
    uint32_t    cwt; /*!< Character waiting time. */
    uint32_t    bwt; /*!< Block waiting time. */
    uint8_t     rc_len;   /*!< Length of EDC(redundancy code). */
    uint8_t (* checksum)(uint8_t *rc, uint8_t *data,
                         uint32_t len);     /* Pointer to the function that computes EDC */
} SC_T1_Protocol_T;

typedef struct
{
    uint8_t nad;
    uint8_t pcb;
    uint8_t len;
} Prologue_Field_T;

/* T1 TPDU structure ---------------------------------------------*/
typedef struct
{
    SC_T1_Protocol_T t1;
    SC_T1_STATE_E       state;
    uint32_t    frequency; /* Smart card frequency */
    bool        ns;     /*!< reader side: N(S): the send-sequence number of the block  */
    uint8_t     more;   /*!< More data bit. */
    bool        nr;     /*!< card side: N(R): the number of the expected l-block */
    uint8_t     wtx;    /*!< Waiting time extension value (extension of BWT: Block Waiting Time) */
    uint8_t     resynchs;
    uint8_t     retries;    /*!< Number of retries */
    Prologue_Field_T prologue;
    uint8_t          inf[254];
    uint8_t          tx_buf[SC_T1_BUF_SIZE_MAX];
    uint16_t         tx_data_len;
    uint8_t          rx_buf[SC_T1_BUF_SIZE_MAX];
    uint16_t         rx_data_len;
    uint8_t         previous_block[5];
    bool start_flag;
} T1_TPDU_T;

extern SC_T1_Protocol_T SC_T1_Protocol;
extern T1_TPDU_T g_t1_cb;
uint8_t csum_lrc_compute(uint8_t *rc, uint8_t *data, uint32_t len);
uint8_t csum_crc_compute(uint8_t *rc, uint8_t *data, uint32_t len);

void SC_T1_ProtocolInit(SC_T1_Protocol_T *pT1);
SC_TASK_ERR_E SC_T1_AdjustIFSD(uint8_t ifsd);
uint32_t SC_T1_BuildBlock(uint8_t pcb, uint8_t *pBuf, uint16_t *vLastSendLen);
SC_TASK_ERR_E SC_T1_ExchangeAPDU(uint8_t *pTxDataBuf, uint16_t vTxDatalen,
                                 uint16_t *pRxDataLen, uint16_t MaxDataBufLen);

#ifdef __cplusplus
}
#endif

#endif /* _SMARTCARD_T1_H_ */

