/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef _APP_SPI_DATA_PARSER_H_
#define _APP_SPI_DATA_PARSER_H_

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#define TEST_SIZE                        63*1024
#define MULTI_BLOCK_NUM                  15
#define CONSOLE_RX_BUFFER_SIZE           TEST_SIZE* MULTI_BLOCK_NUM
#define MP_CMD_RX_BUFFER_SIZE            PSRAM_RX_DATA_PARSER_SIZE
#define MAX_CMD_LENGTH          4500

#pragma pack(push, 1)
typedef struct t_console
{
    uint8_t           syn_word;
    uint8_t           seqn;
    uint16_t          len;
    uint16_t          cmd_id;
    uint8_t           screen_cast_index;
    uint32_t          total_size;
    uint8_t           packet_index;
    uint8_t           packet_flag;
    uint16_t          crc_value;
    uint8_t           *packet_data_buf;
} T_SCREEN_DATA;

typedef struct t_current_image
{
    uint8_t            screen_cast_index;
    uint8_t            screen_cast_start;
    uint32_t           total_size;
    uint8_t            packet_index;
    uint8_t            is_image_ok;
    //uint8_t            is_crc_ok;
    uint8_t            *packet_begin_buf;
    uint8_t            *packet_op_buf;

} T_CURRENT_IMAGE;

typedef enum
{
    MP_CMD_IDLE                             = 0x0000,
    MP_CMD_BUSY                             = 0x0001,
} MP_CMD_STATUS ;

typedef enum t_evt
{
    EVT_IDLE        = 0,
    EVT_OPENED      = 1,
    EVT_CLOSED      = 2,
    EVT_DATA_IND    = 3,
    EVT_DATA_XMIT   = 4,
    EVT_ERROR       = 5,
} T_EVT;

typedef bool (*P_CALLBACK)(T_EVT  evt,
                           uint8_t       *buf,
                           uint32_t       len);
typedef struct t_op
{
    bool (*init)(P_CALLBACK p_callback);
    bool (*tx_wakeup_enable)(uint8_t pin);
    bool (*rx_wakeup_enable)(uint8_t pin);
    bool (*write)(uint8_t *buf, uint32_t len);
    bool (*wakeup)(void);
} T_OP;
typedef bool (*P_PARSER)(uint8_t *buf,
                         uint32_t len);

typedef struct t_consoledd
{
    uint8_t            *tx_buf_addr;
    uint32_t            tx_buf_size;
    uint32_t            tx_buf_count;
    uint32_t            tx_write_idx;
    uint32_t            tx_read_idx;
    uint8_t            *rx_buf_addr;
    uint32_t            rx_buf_size;
    uint32_t            rx_buf_count;
    uint32_t            rx_write_idx;
    uint32_t            rx_read_idx;
    uint8_t             tx_wakeup_pin;
    uint8_t             rx_wakeup_pin;
    bool                tx_lock;
    uint8_t             state;
    T_OP                op;
    P_PARSER    parser;
    void               *task_handle;
} T_CONSOLE;

typedef struct
{
    uint32_t            rx_count_tobe_parse;
    uint32_t            rx_process_offset;
    uint8_t             *rx_buffer;
    uint32_t            rx_w_idx;
    uint32_t            rx_buf_size;
    uint8_t last_sqn ;
    uint8_t current_sqn ;
    uint8_t  mp_cmd_status;
} T_MP_CMD_MODULE;

void mp_idle_signle_send(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _APP_SPI_DATA_PARSER_H_ */
