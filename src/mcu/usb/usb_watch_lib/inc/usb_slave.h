#ifndef USB_SLAVE_H
#define USB_SLAVE_H

#include "usb_reg.h"

#if USB_DMA_MODE == SLAVE_MODE
#include <stdint.h>
#include <stdbool.h>
#include "usb_common.h"

typedef struct slv_rx_pkt
{
    struct slv_rx_pkt *p_next;  // just to meet the requirement of os_queue.h
    uint32_t expected_bytes;
    uint32_t rcved_bytes;
    uint8_t *pbuf;
//    bool rcv_done;    // if use 2 queues, do not need it any more
    bool auto_malloc;
} T_SLV_RX_PKT;

typedef struct slv_tx_pkt
{
    struct usb_pkt_to_send *p_next;  // just to meet the requirement of os_queue.h
    uint32_t sent_bytes;
    uint32_t len;
    uint8_t *pbuf;
    bool need_free;
} T_SLV_TX_PKT;


/********** related to IP operation **********/
void malloc_for_slv(void);
void slv_queue_init(void);
void slv_queue_reset(void);
void slv_packet_read_from_fifo(void);
void slv_handle_oepint(void);
void slv_handle_iepint(void);
void slv_reset_all(void);
void slv_handle_ep0_rx_pkt(void);
uint32_t slv_now_send_pkt(uint8_t epn);
void slv_try_send_pkt(uint8_t epn, uint8_t *pbuf, uint32_t len, bool need_free);
uint32_t slv_now_rcv_pkt(uint8_t epn);
void slv_try_rcv_pkt(uint8_t epn, uint8_t *pbuf, uint32_t expected_bytes);
void slv_task_handle_msg(const T_USB_WATCH_MSG *p_msg);


/********** related to MSC **********/
void slv_handle_ufi_inquiry(const T_MSC_CBW *p_cbw);
void slv_handle_read_format_capacities(const T_MSC_CBW *p_cbw);
void slv_handle_read_capacity(const T_MSC_CBW *p_cbw);
void slv_handle_request_sense(const T_MSC_CBW *p_cbw);
void slv_handle_test_unit_ready(const T_MSC_CBW *p_cbw);
void slv_handle_undefined_ufi_cmd(const T_MSC_CBW *p_cbw);
void slv_handle_read10_read12(const T_MSC_CBW *p_cbw);
void slv_handle_write10_write12(const T_MSC_CBW *p_cbw);
void slv_handle_cbw(const T_MSC_CBW *p_cbw);
void slv_handle_ep1_rx_pkt(void);


/********** related to usb chapter 9 **********/
void slv_handle_get_descriptor(const struct usb_ctrlrequest *p_setup_pkt);
void slv_handle_set_address(const struct usb_ctrlrequest *p_setup_pkt);
void slv_handle_set_configuration(const struct usb_ctrlrequest *p_setup_pkt);
void slv_handle_get_max_lun(const struct usb_ctrlrequest *p_setup_pkt);
void slv_handle_mass_storage_reset(const struct usb_ctrlrequest *p_setup_pkt);
void slv_process_setup_pkt(const struct usb_ctrlrequest *p_setup_pkt);




#endif  // USB_DMA_MODE == SLAVE_MODE
#endif  // USB_SLAVE_H

