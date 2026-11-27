/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if F_APP_WIFI_SPI_MAP_SUPPORT
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "stdlib.h"
#include "os_mem.h"
#include "os_msg.h"
#include "os_sched.h"
#include "app_io_msg.h"
#include "console.h"
#include "app_cmd.h"
#include "app_util.h"
#include "app_main.h"
#include "trace.h"
#include "app_spi_data_parser.h"
#include "app_timer.h"
#include "dfu_api.h"


static uint8_t app_uart_cmd_parse_timer_id = 0;
static uint8_t timer_idx_uart_cmd_protect = 0;
static T_MP_CMD_MODULE mp_cmd_module;
bool mp_cmd_dump_timer = false;
extern uint8_t *start_read_buf ;
extern T_CURRENT_IMAGE current_image;
extern T_SCREEN_DATA screen_data;
extern T_CONSOLE spi_console;

bool crc_check(uint8_t *buf, uint32_t cmd_len, uint32_t crc_value)
{
    static uint8_t cnt_tst = 0;

    uint16_t data_len;
    if (cmd_len - 11 > 0)
    {
        data_len = cmd_len - 11;
    }
    if (dfu_checkbufcrc(buf, data_len,  crc_value))
    {
        APP_PRINT_ERROR4("crc_check error pData =0x%x length=0x%x crc_value =0x%x spi_console.rx_read_idx =%d\n",
                         buf, cmd_len, crc_value, spi_console.rx_read_idx);
        return false;
    }
    else
    {
//                          APP_PRINT_INFO2("crc_check_test right cmd_len =%d crc_value = 0x%x \r\n ",cmd_len,crc_value);
    }
    return true;
}

bool mp_cmd_set_parser(uint8_t *buf, uint32_t len)
{
    uint16_t cmd_len;
    uint32_t temp_index;
    if (mp_cmd_module.mp_cmd_status == MP_CMD_BUSY)
    {
        APP_PRINT_ERROR0("mp_cmd_set_parser MP_CMD_BUSY return");
        return 0;
    }
    APP_PRINT_INFO5("mp_cmd_set_parser: enter   rx_w_idx= %d  mp_cmd_module.rx_count_tobe_parse= %d rx_process_offset= %d current_sqn = 0x%x len = %d  ",
                    mp_cmd_module.rx_w_idx,
                    mp_cmd_module.rx_count_tobe_parse, mp_cmd_module.rx_process_offset, mp_cmd_module.current_sqn, len);
    if (len > MP_CMD_RX_BUFFER_SIZE)
    {
        mp_cmd_module.rx_count_tobe_parse = 0;
        mp_cmd_module.rx_process_offset = 0;
        mp_cmd_module.rx_w_idx = 0;

        APP_PRINT_ERROR1("mp_cmd_set_parser len from console buf is error .rx_count_tobe_parse = 0; len = %d",
                         len);
        return true;
    }
    if (mp_cmd_module.rx_w_idx + len <= mp_cmd_module.rx_buf_size)
    {
        memcpy(&mp_cmd_module.rx_buffer[mp_cmd_module.rx_w_idx], buf, len);
        mp_cmd_module.rx_count_tobe_parse += len;
        mp_cmd_module.rx_w_idx += len;
        if (mp_cmd_module.rx_w_idx == mp_cmd_module.rx_buf_size)
        {
            mp_cmd_module.rx_w_idx = 0;
        }
        APP_PRINT_ERROR0("mp_cmd_module.rx_w_idx + len <= mp_cmd_module.rx_buf_size)");
    }
    else
    {
        uint32_t temp;

        temp = mp_cmd_module.rx_buf_size - mp_cmd_module.rx_w_idx;
        APP_PRINT_ERROR0("mp_cmd_module.rx_w_idx + len >= mp_cmd_module.rx_buf_size)");
        memcpy(&mp_cmd_module.rx_buffer[mp_cmd_module.rx_w_idx], buf, temp);
        memcpy(&mp_cmd_module.rx_buffer[0], &buf[temp], len - temp);
        mp_cmd_module.rx_count_tobe_parse += len;
        mp_cmd_module.rx_w_idx  = len - temp;
    }
    APP_PRINT_INFO4("mp_cmd_set_parser: enter while  rx_w_idx= %d  mp_cmd_module.rx_count_tobe_parse= %d rx_process_offset= %d current_sqn = 0x%x ",
                    mp_cmd_module.rx_w_idx,
                    mp_cmd_module.rx_count_tobe_parse, mp_cmd_module.rx_process_offset, mp_cmd_module.current_sqn);
    mp_cmd_module.mp_cmd_status = MP_CMD_BUSY;
    while (mp_cmd_module.rx_count_tobe_parse)
    {

        if (mp_cmd_module.rx_buffer[mp_cmd_module.rx_process_offset] == CMD_SYNC_BYTE)
        {
            // APP_PRINT_INFO1("mp_cmd_set_parser:  == CMD_SYNC_BYTE  rx_process_offset= %d  ", mp_cmd_module.rx_process_offset);
            memcpy(&screen_data, &(mp_cmd_module.rx_buffer[mp_cmd_module.rx_process_offset]),
                   sizeof(T_SCREEN_DATA));
            screen_data.packet_data_buf = &(mp_cmd_module.rx_buffer[mp_cmd_module.rx_process_offset + 15]);
            temp_index = mp_cmd_module.rx_process_offset;
            if (mp_cmd_module.rx_count_tobe_parse >= 7)
            {
                temp_index++;
                if (temp_index >= MP_CMD_RX_BUFFER_SIZE)
                {
                    temp_index = 0;
                }
                mp_cmd_module.current_sqn = mp_cmd_module.rx_buffer[temp_index];
                temp_index++;
                if (temp_index >= MP_CMD_RX_BUFFER_SIZE)
                {
                    temp_index = 0;
                }
                cmd_len = mp_cmd_module.rx_buffer[temp_index];

                temp_index++;
                if (temp_index >= MP_CMD_RX_BUFFER_SIZE)
                {
                    temp_index = 0;
                }
                cmd_len |= ((mp_cmd_module.rx_buffer[temp_index] & 0xff) << 8);

                if (cmd_len + 4 > MAX_CMD_LENGTH)
                {

                    APP_PRINT_ERROR3("mp_cmd_set_parser: cmd length error  length = 0x%x current_sqn = 0x%x rx_count_tobe_parse = 0x%x",
                                     cmd_len,
                                     mp_cmd_module.current_sqn, mp_cmd_module.rx_count_tobe_parse);
                    APP_PRINT_ERROR2("mp_cmd_set_parser: &(mp_cmd_module.rx_buffer[mp_cmd_module.rx_process_offset])= 0x%x mp_cmd_module.rx_process_offset = %d ",
                                     &(mp_cmd_module.rx_buffer[mp_cmd_module.rx_process_offset]), mp_cmd_module.rx_process_offset);
                    goto NEXT_BYTE;
                }
                APP_PRINT_INFO6("mp_cmd_set_parser:  syn_word = 0x%x seqn = 0x%x len = 0x%x cmd_id = 0x%x screen_cast_index = 0x%x total_size = 0x%x ",
                                \
                                screen_data.syn_word,
                                screen_data.seqn,
                                screen_data.len,
                                screen_data.cmd_id,
                                screen_data.screen_cast_index,
                                screen_data.total_size
                               );

                APP_PRINT_INFO4("mp_cmd_set_parser: packet_index = 0x%x packet_flag = 0x%x crc_value = 0x%x is_image_ok = 0x%x",
                                \
                                screen_data.packet_index,
                                screen_data.packet_flag,
                                screen_data.crc_value,
                                current_image.is_image_ok
                               );
                //only process when received whole command
                if (mp_cmd_module.rx_count_tobe_parse >= (cmd_len + 4))
                {
                    uint8_t     *temp_ptr;
                    uint8_t     check_sum;
                    temp_ptr = os_mem_alloc(OS_MEM_TYPE_DATA, (cmd_len + 4));
                    //  APP_PRINT_INFO2("mp_cmd_set_parser:  cmd_len= 0x%x  temp_ptr= 0x%x ", cmd_len, temp_ptr);

                    if (temp_ptr != NULL)
                    {
                        if ((mp_cmd_module.rx_process_offset + cmd_len + 4) > MP_CMD_RX_BUFFER_SIZE)
                        {
                            uint16_t    temp_len;

                            temp_len = MP_CMD_RX_BUFFER_SIZE - mp_cmd_module.rx_process_offset;
                            memcpy(temp_ptr, &mp_cmd_module.rx_buffer[mp_cmd_module.rx_process_offset], temp_len);
                            temp_index = temp_len;
                            temp_len = (cmd_len + 4) - (MP_CMD_RX_BUFFER_SIZE - mp_cmd_module.rx_process_offset);
                            memcpy(&temp_ptr[temp_index], &mp_cmd_module.rx_buffer[0], temp_len);
                        }
                        else
                        {
                            memcpy(temp_ptr, &mp_cmd_module.rx_buffer[mp_cmd_module.rx_process_offset],
                                   (cmd_len + 4));
                        }

                        APP_PRINT_INFO3("mp_cmd_set_parser :  cmd_len= 0x%x  .rx_process_offse= %d current_sqn = 0x%x ",
                                        cmd_len, mp_cmd_module.rx_process_offset, mp_cmd_module.current_sqn);

                        if (cmd_len > 3)
                        {
                            screen_data.packet_data_buf = (temp_ptr + 15);
                            if (false == crc_check(screen_data.packet_data_buf, cmd_len, screen_data.crc_value))
                            {
                                current_image.is_image_ok = 0;
                                free(temp_ptr);
                                goto NEXT_BYTE;
                            }
                            if (screen_data.packet_flag == 1) // next picture first pkt
                            {
                                current_image.is_image_ok = true;
                            }
                        }
                        else if (cmd_len == 3 && screen_data.cmd_id == CMD_SCREEN_CAST_CMD)
                        {
                            app_handle_cmd_set(temp_ptr + 4, cmd_len, CMD_PATH_SPI, mp_cmd_module.current_sqn, 0);
                        }
                        if (current_image.is_image_ok && screen_data.cmd_id == CMD_SCREEN_CAST_DATA)
                        {
                            app_handle_cmd_set(temp_ptr + 4, cmd_len, CMD_PATH_SPI, mp_cmd_module.current_sqn, 0);
                        }
                        free(temp_ptr);
                    }
                    else
                    {
                        APP_PRINT_WARN0("mp_cmd_set_parser temp_ptr = NULL: ");
                    }

                    if (mp_cmd_module.rx_count_tobe_parse != 0)
                    {
                        mp_cmd_module.rx_count_tobe_parse -= (cmd_len + 4);
                        mp_cmd_module.rx_process_offset += (cmd_len + 4);
                        if (mp_cmd_module.rx_process_offset >= MP_CMD_RX_BUFFER_SIZE)
                        {
                            mp_cmd_module.rx_process_offset -= MP_CMD_RX_BUFFER_SIZE;
                        }
                    }
                }
                else
                {
                    APP_PRINT_INFO4("mp_cmd_set_parser:  rx_count_tobe_parse <(cmd_len + 4) cmd_len= 0x%x  mp_cmd_module.rx_count_tobe_parse= %d rx_process_offset = %d current_sqn = 0x%x ",
                                    cmd_len,
                                    mp_cmd_module.rx_count_tobe_parse, mp_cmd_module.rx_process_offset, mp_cmd_module.current_sqn);

                    memcpy(mp_cmd_module.rx_buffer, &(mp_cmd_module.rx_buffer[mp_cmd_module.rx_process_offset]),
                           mp_cmd_module.rx_count_tobe_parse);
                    mp_cmd_module.rx_w_idx = mp_cmd_module.rx_count_tobe_parse;
                    mp_cmd_module.rx_process_offset = 0;
                    mp_cmd_module.mp_cmd_status = MP_CMD_IDLE;
                    mp_idle_signle_send();
                    break;
                }
            }
            else
            {
                break;
            }
        }
        else
        {
NEXT_BYTE:
            mp_cmd_module.rx_count_tobe_parse--;
            mp_cmd_module.rx_process_offset++;
            if (mp_cmd_module.rx_process_offset >= MP_CMD_RX_BUFFER_SIZE)
            {
                mp_cmd_module.rx_process_offset = 0;
            }
        }
    }
    mp_cmd_module.mp_cmd_status = MP_CMD_IDLE;
    APP_PRINT_INFO4("mp_cmd_set_parser: return  rx_w_idx = %d  mp_cmd_module.rx_count_tobe_parse = %d mp_cmd_module.rx_process_offset= %d, current_sqn = 0x%x ",
                    mp_cmd_module.rx_w_idx,
                    mp_cmd_module.rx_count_tobe_parse, mp_cmd_module.rx_process_offset, mp_cmd_module.current_sqn);
    return true;
}


void mp_cmd_module_init(void)
{
    mp_cmd_module.rx_buffer = (uint8_t *)
                              PSRAM_RX_DATA_PARSER_ADDR;
    mp_cmd_module.rx_buf_size = PSRAM_RX_DATA_PARSER_SIZE;
    mp_cmd_module.rx_count_tobe_parse = 0;
    mp_cmd_module.rx_process_offset = 0;
    mp_cmd_module.rx_w_idx = 0;
    mp_cmd_module.mp_cmd_status = 0;

}

extern bool spi_console_register_parser(P_CONSOLE_PARSER parser);

bool app_cmd_parser_register(void)
{
    mp_cmd_module_init();
    return spi_console_register_parser(&mp_cmd_set_parser);
}
#endif
