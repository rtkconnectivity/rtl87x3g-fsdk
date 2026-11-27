#ifndef USB_SDMA_H
#define USB_SDMA_H

#include "usb_reg.h"

#if USB_DMA_MODE == SCATTER_GATHER_DMA_MODE
#include <stdint.h>
#include <stdbool.h>
#include "usb_common.h"

#define QUAD_BS_HOST_READY  0x0
#define QUAD_BS_DMA_BUSY    0x1
#define QUAD_BS_DMA_DONE    0x2     // used to flag Tx desc avail
#define QUAD_BS_HOST_BUSY   0x3     // used to flag Rx desc avail, need to be manually set after handling Rx pkt

#define QUAD_RXSTS_SUCCESS  0x0
#define QUAD_RXSTS_BUFERR   0x3

typedef struct
{
    uint32_t RxBytes    : 16; // AC
    uint32_t SetNak     : 1;  // is this bit exist?
    uint32_t            : 6;
    uint32_t MTRF       : 1; // A
    uint32_t SR         : 1;
    uint32_t IOC        : 1; // A
    uint32_t SP         : 1;
    uint32_t L          : 1; // A
    uint32_t RxSts      : 2;
    uint32_t BS         : 2; // AC
} T_OUT_STS_QUAD;


#define QUAD_TXSTS_SUCCESS  0x0
#define QUAD_TXSTS_BUFFLUSH 0x1
#define QUAD_TXSTS_BUFERR   0x3

typedef struct
{
    uint32_t TxBytes    : 16; // A
    uint32_t            : 7;
    uint32_t PID        : 2;
    uint32_t IOC        : 1; // A
    uint32_t SP         : 1; // A
    uint32_t L          : 1; // A
    uint32_t TxSts      : 2;
    uint32_t BS         : 2; // AC
} T_IN_STS_QUAD;

typedef struct
{
    union
    {
        uint32_t sts_quad_d32;
        T_OUT_STS_QUAD sts_quad;
    };
    volatile uint8_t *buf_addr;
} T_OUT_DESC;

typedef struct
{
    union
    {
        uint32_t sts_quad_d32;
        T_IN_STS_QUAD sts_quad;
    };
    volatile uint8_t *buf_addr;
} T_IN_DESC;


typedef struct t_tx_desc
{
    struct t_tx_desc *p_next;
    volatile T_IN_DESC in_decr; // DWORD aligned
    bool need_free;
    bool dma_done;
} T_SDMA_TX_PKT;

typedef struct t_rx_desc
{
    struct t_rx_desc *p_next;
    volatile T_OUT_DESC out_decr; // DWORD aligned
    uint16_t expected_bytes;
    bool auto_malloc;  // obsoleted
    bool is_setup_pkt;
} T_SDMA_RX_PKT;


#define RSVED_PKT_NUM 8
typedef struct
{
    union
    {
        T_SDMA_TX_PKT tx_pkt;
        T_SDMA_RX_PKT rx_pkt;
    } u;
    bool mem_avail;
} T_PKT_ELEM;

typedef enum
{
    EP0_STATE_INACTIVE = 0,
    EP0_STATE_WAIT_SETUP_STAGE,
    EP0_STATE_WAIT_SETUP_STAGE_DONE,
    EP0_STATE_WAIT_DATA_IN_STAGE_DONE, // 3
    EP0_STATE_WAIT_STATUS_OUT_STAGE_DONE,
    EP0_STATE_WAIT_STATUS_IN_STAGE_DONE,

    EP0_STATE_WAIT_DATA_OUT_STAGE_DONE, // Not used.

    EP0_STATE_COUNT,

    EP0_STATE_INVALID,
} EEp0State;

typedef enum
{
    EP0_EVENT_RESET = 0,
    EP0_EVENT_ENUM_DONE,
    EP0_EVENT_OEPINT_XFERCMPL,
    EP0_EVENT_OEPINT_SETUPDONE, // 3
    EP0_EVENT_OEPINT_XFERCMPL_AND_SETUPDONE,
    EP0_EVENT_IEPINT_XFERCMPL,

    EP0_EVENT_COUNT,
} EEp0Event;


/********** related to IP operation **********/
bool malloc_for_sdma(void);
void free_for_sdma(void);
void *sdma_alloc_pkt_mem(void);
void sdma_free_pkt_mem(void *pkt_mem);
void sdma_queue_init(void);
void sdma_queue_reset(void);
void sdma_reset_all(void);
void sdma_free_rx_pkt(T_SDMA_RX_PKT *rx_pkt);
void sdma_free_tx_pkt(T_SDMA_TX_PKT *tx_pkt);
void sdma_enter_setup_stage(void);
void sdma_disable_ep0(void);
void sdma_handle_oepint(void);
void sdma_handle_iepint(void);
bool sdma_now_send_pkt(uint8_t epn);
void sdma_try_send_pkt(uint8_t epn, uint8_t *pbuf, uint16_t len, bool need_free);
bool sdma_try_rcv_pkt(uint8_t epn, uint8_t *pbuf, uint16_t len);
void sdma_ep0_sm(EEp0Event eEvent, void *pvArg);
void sdma_task_handle_msg(const T_USB_WATCH_MSG *p_msg);

/********** related to MSC **********/
void sdma_handle_ufi_inquiry(const T_MSC_CBW *p_cbw);
void sdma_handle_read_format_capacities(const T_MSC_CBW *p_cbw);
void sdma_handle_read_capacity(const T_MSC_CBW *p_cbw);
void sdma_handle_request_sense(const T_MSC_CBW *p_cbw);
void sdma_handle_test_unit_ready(const T_MSC_CBW *p_cbw);
void sdma_handle_prevent_allow_medium_removal(const T_MSC_CBW *p_cbw);
void sdma_handle_mode_sense6(const T_MSC_CBW *p_cbw);
void sdma_handle_start_stop_unit(const T_MSC_CBW *p_cbw);
void sdma_handle_undefined_ufi_cmd(const T_MSC_CBW *p_cbw);
void sdma_handle_read10_read12(const T_MSC_CBW *p_cbw);
void sdma_handle_write10_write12(const T_MSC_CBW *p_cbw);
void sdma_handle_cbw(const T_MSC_CBW *p_cbw);
void sdma_handle_ep1_rx_pkt(void);


/********** related to usb chapter 9 **********/
void sdma_handle_get_descriptor(const struct usb_ctrlrequest *p_setup_pkt);
void sdma_handle_set_address(const struct usb_ctrlrequest *p_setup_pkt);
void sdma_handle_set_configuration(const struct usb_ctrlrequest *p_setup_pkt);
void sdma_handle_get_configuration(const struct usb_ctrlrequest *p_setup_pkt);
void sdma_handle_get_max_lun(const struct usb_ctrlrequest *p_setup_pkt);
void sdma_handle_mass_storage_reset(const struct usb_ctrlrequest *p_setup_pkt);

void sdma_handle_get_status_device(const struct usb_ctrlrequest *p_setup_pkt);
void sdma_handle_set_featrue_device(const struct usb_ctrlrequest *p_setup_pkt);
void sdma_handle_clear_featrue_device(const struct usb_ctrlrequest *p_setup_pkt);

void sdma_handle_get_status_interface(const struct usb_ctrlrequest *p_setup_pkt);
void sdma_handle_set_featrue_interface(const struct usb_ctrlrequest *p_setup_pkt);
void sdma_handle_clear_featrue_interface(const struct usb_ctrlrequest *p_setup_pkt);
void sdma_handle_get_interface(const struct usb_ctrlrequest *p_setup_pkt);
void sdma_handle_set_interface(const struct usb_ctrlrequest *p_setup_pkt);

void sdma_handle_get_status_ep(const struct usb_ctrlrequest *p_setup_pkt);
void sdma_handle_set_featrue_ep(const struct usb_ctrlrequest *p_setup_pkt);
void sdma_handle_clear_featrue_ep(const struct usb_ctrlrequest *p_setup_pkt);
void sdma_handle_synch_frame(const struct usb_ctrlrequest *p_setup_pkt);

EEp0State sdma_process_setup_pkt(const struct usb_ctrlrequest *p_setup_pkt);

/********** misc **********/
void sdma_reset_get_configuration(void);

#endif  // USB_DMA_MODE == SCATTER_GATHER_DMA_MODE
#endif  // USB_SDMA_H

