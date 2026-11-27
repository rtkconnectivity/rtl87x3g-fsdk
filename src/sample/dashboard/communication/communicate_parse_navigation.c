/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#include "board.h"
#include "communicate_parse.h"
#include "communicate_task.h"
#include "communicate_parse_navigation.h"
#include "string.h"
#include "trace.h"
#include "app_dashboard_data.h"
#include "bt_types.h"
#include "app_link_util_cs.h"
#include "app_sniff_mode.h"
#include "app_dashboard_connected_display.h"

#include "platform/sha256.h"


uint32_t file_received_len = 0;
uint32_t file_len = 0;
bool is_navigation_active = false;

uint8_t image_current_index = 0xFF;
uint8_t *p_navg_image0 = (uint8_t *)NAVIG_IMAGE0_START_ADDR;
uint8_t *p_navg_image1 = (uint8_t *)NAVIG_IMAGE1_START_ADDR;
uint8_t *p_navg_image2 = (uint8_t *)NAVIG_IMAGE2_START_ADDR;
uint8_t *p_navg_image_current = NULL;
uint8_t *p_navg_image_before  = NULL;

extern void navigation_information_cb(uint32_t len, void *value);
extern void navigation_type_fresh(uint8_t navi_type);

static P_FUNC_NAVI_CB navi_info_cb = NULL;
static P_FUNC_NAVI_TYPE_CB navi_type_cb = NULL;

#if 0
void Navi_register_cb(P_FUNC_NAVI_CB cb)
{
    navi_info_cb = cb;
}

void Navi_type_register_cb(P_FUNC_NAVI_TYPE_CB cb)
{
    navi_type_cb = cb;
}
#endif



#define SHA256_LENGTH 32
#define SHA256_BUFFER_SIZE 128
bool navg_image_check_sha256(uint8_t *buf, uint32_t len, uint8_t *sha256img)
{
    uint8_t sha256sum[SHA256_LENGTH];

    uint16_t i;
    uint16_t loop_cnt, remain_size;

    loop_cnt = len / SHA256_BUFFER_SIZE;
    remain_size = len % SHA256_BUFFER_SIZE;

    SHA256_CTX ctx = {0};
    SHA256_Init(&ctx);

    for (i = 0; i < loop_cnt; ++i)
    {
        SHA256_Update(&ctx, buf, SHA256_BUFFER_SIZE);
        buf += SHA256_BUFFER_SIZE;
    }
    if (remain_size)
    {
        SHA256_Update(&ctx, buf, remain_size);
    }
    SHA256_Final(&ctx, sha256sum);

    APP_PRINT_INFO2("navg_image_check_sha256: sha256sum %b, sha256img %b",
                    TRACE_BINARY(SHA256_LENGTH, sha256sum), TRACE_BINARY(SHA256_LENGTH, sha256img));

    bool ret = (memcmp(sha256img, sha256sum, SHA256_LENGTH) == 0);

    return ret;
}

/**
* @brief   resolve health data command received from remote APP
* @param   key: L2 key
* @param   pValue: received value pointer
* @param   length: value length
* @retval  error code
*/
uint8_t resolve_Navigation_command(uint8_t key, const uint8_t *pValue, uint16_t length)
{
    uint8_t ret = 1;

    switch (key)
    {
    case KEY_NAVIGTOR_DATA:
        {
            APP_PRINT_INFO1("KEY_NAVIGTOR_DATA,length is %d", length);
            APP_PRINT_INFO1("navigator data info is  %s", TRACE_STRING(pValue + 3));
            APP_PRINT_INFO1("navigator data info is  %b", TRACE_BINARY(length, pValue));
#if F_APP_HONEY_GUI
            app_dashboard_data_update_navi_status((void *)pValue, length);
#endif
            DBG_DIRECT("navigation_data %d", __LINE__);
        }
        break;
    case KEY_NAVIGTOR_STATE:
        {
            APP_PRINT_INFO1("KEY_NAVIGTOR_STATE,length is %d", length);
            APP_PRINT_INFO1("navigator state info is  %s", TRACE_STRING(pValue + 3));
            APP_PRINT_INFO1("navigator state info is  %b", TRACE_BINARY(length, pValue));
#if F_APP_HONEY_GUI
            app_dashboard_data_set_show_main_display(pValue[0], BP_UPDATE_VALUE_EVENT);
#endif
            DBG_DIRECT("navigation_start %d", __LINE__);
        }
        break;
    case KEY_NAVIGTOR_IMAGE_TRANSFER:
        {
            uint8_t header_type = 0;
            LE_STREAM_TO_UINT8(header_type, pValue);
            APP_PRINT_INFO2("KEY_NAVIGTOR_IMAGE_TRANSFER, length %d, header_type %d", length, header_type);
            switch (header_type)
            {
            case MESSGAE_IMAGE_TRANSFER_HEADER_TYPE_CTL:
                {
                    uint8_t sub_type = 0;
                    LE_STREAM_TO_UINT8(sub_type, pValue);
                    APP_PRINT_INFO1("KEY_NAVIGTOR_IMAGE_TRANSFER, sub_type %d", sub_type);
                    if (sub_type == MESSGAE_IMAGE_TRANSFER_CTL_SUBTYPE_INITIALIZE)
                    {
                        uint8_t file_index = 0;
                        uint8_t image_format = 0;
                        uint8_t rtlzip_type = 0;
                        LE_STREAM_TO_UINT8(file_index, pValue);
                        BE_STREAM_TO_UINT32(file_len, pValue);
                        LE_STREAM_TO_UINT8(image_format, pValue);
                        LE_STREAM_TO_UINT8(rtlzip_type, pValue);
                        APP_PRINT_INFO4("KEY_NAVIGTOR_IMAGE_TRANSFER, file_index %d, file_len %d, image_format %d, rtlzip_type %d",
                                        file_index, file_len, image_format, rtlzip_type);

                        file_received_len = 0;
                        if ((image_current_index == 0xFF) || (image_current_index == 2))
                        {
                            image_current_index = 0;
                            p_navg_image_current = p_navg_image0;
                        }
                        else if (image_current_index == 0)
                        {
                            image_current_index = 1;
                            p_navg_image_current = p_navg_image1;
                        }
                        else if (image_current_index == 1)
                        {
                            image_current_index = 2;
                            p_navg_image_current = p_navg_image2;
                        }
                        p_navg_image_before = p_navg_image_current;
                        uint16_t conn_handle = communicate_get_conn_handle();

                        T_APP_BR_LINK *p_br_link = app_link_find_br_link_by_conn_handle(conn_handle);
                        if (p_br_link)
                        {
                            APP_PRINT_INFO1("app_sniff_mode_b2s_disable bd_addr %s", TRACE_BDADDR(p_br_link->bd_addr));
                            app_sniff_mode_b2s_disable(p_br_link->bd_addr, SNIFF_DISABLE_MASK_TRANS);
                        }
#if F_APP_HONEY_GUI
                        app_dashboard_data_send_itp_ack();
#endif
                    }
                    else if (sub_type == MESSGAE_IMAGE_TRANSFER_CTL_SUBTYPE_COMPLETE)
                    {
                        uint8_t file_index = 0;
                        uint8_t end_code = 0;
                        uint8_t checksum_type = 0;
                        LE_STREAM_TO_UINT8(file_index, pValue);
                        LE_STREAM_TO_UINT8(end_code, pValue);
                        LE_STREAM_TO_UINT8(checksum_type, pValue);

                        uint16_t conn_handle = communicate_get_conn_handle();
                        T_APP_BR_LINK *p_br_link = app_link_find_br_link_by_conn_handle(conn_handle);
                        if (p_br_link)
                        {
                            APP_PRINT_INFO1("app_sniff_mode_b2s_disable bd_addr %s", TRACE_BDADDR(p_br_link->bd_addr));
                            app_sniff_mode_b2s_enable(p_br_link->bd_addr, SNIFF_DISABLE_MASK_TRANS);
                        }

                        uint8_t checksum_result = 0;
                        if (checksum_type == 2)
                        {
                            uint8_t sha256img[SHA256_LENGTH];

                            uint8_t *p_image = NULL;
                            memcpy(sha256img, pValue, SHA256_LENGTH);

                            if (image_current_index == 0)
                            {
                                p_image = p_navg_image0;

                            }
                            else if (image_current_index == 1)
                            {
                                p_image = p_navg_image1;
                            }
                            else if (image_current_index == 2)
                            {
                                p_image = p_navg_image2;
                            }

                            if (navg_image_check_sha256(p_image, file_received_len, sha256img))
                            {
                                checksum_result = 1;
                            }
                        }

                        APP_PRINT_INFO8("KEY_NAVIGTOR_IMAGE_TRANSFER, file_index %d, end_code %d, checksum_type %d, checksum_result %d, file_len %d,file_received_len %d, image_current_index %d, p_navg_image_current %p",
                                        file_index, end_code, checksum_type, checksum_result, file_len, file_received_len,
                                        image_current_index,
                                        p_navg_image_current);

                        APP_PRINT_INFO3("KEY_NAVIGTOR_IMAGE_TRANSFER, p_navg_image0 %p, p_navg_image1 %p, p_navg_image2 %p,",
                                        p_navg_image0, p_navg_image1, p_navg_image2);
#if F_APP_HONEY_GUI
                        app_dashboard_data_send_itp_ack();
#endif

                        if ((file_len == file_received_len) && is_navigation_active)
                        {
#if F_APP_HONEY_GUI
                            switch (image_current_index)
                            {
                            case 0:
                                APP_PRINT_INFO2("KEY_NAVIGTOR_IMAGE_TRANSFER, UI display image_current_index %d, p_navg_image0 %p",
                                                image_current_index, p_navg_image0);
                                map_update_buffers_display(p_navg_image_before);
                                break;
                            case 1:
                                APP_PRINT_INFO2("KEY_NAVIGTOR_IMAGE_TRANSFER, UI display image_current_index %d, p_navg_image1 %p",
                                                image_current_index, p_navg_image1);

                                map_update_buffers_display(p_navg_image_before);
                                break;
                            case 2:
                                APP_PRINT_INFO2("KEY_NAVIGTOR_IMAGE_TRANSFER, UI display image_current_index %d, p_navg_image2 %p",
                                                image_current_index, p_navg_image2);
                                map_update_buffers_display(p_navg_image_before);
                                break;
                            default:
                                APP_PRINT_ERROR1("KEY_NAVIGTOR_IMAGE_TRANSFER, UI display image_current_index %d",
                                                 image_current_index);
                                break;
                            }
#endif
                        }
                    }
                    else if (sub_type == MESSGAE_IMAGE_TRANSFER_CTL_SUBTYPE_NAVIGATION_STATUS_CTL)
                    {
                        uint8_t opcode = 0;
                        LE_STREAM_TO_UINT8(opcode, pValue);
                        APP_PRINT_INFO1("KEY_NAVIGTOR_IMAGE_TRANSFER: nav status ctl: opcode %d", opcode);
                        switch (opcode)
                        {
                        case NAVI_CTL_OP_STOP:
                            {
#if F_APP_HONEY_GUI
                                app_dashboard_data_set_show_main_display(opcode, BP_UPDATE_VALUE_EVENT);
#endif
                                memset(p_navg_image_before, 0, NAVIG_IMAGE_MAX_SIZE);
#if F_APP_HONEY_GUI
                                map_display_buffer_stop();
#endif
                                is_navigation_active = false;
                            }
                            break;

                        case NAVI_CTL_OP_START:
                            {
                                image_current_index = 0xFF;
                                is_navigation_active = true;
#if F_APP_HONEY_GUI
                                map_display_normal_navi_stop();
                                app_dashboard_data_set_show_main_display(opcode, BP_UPDATE_VALUE_EVENT);
#endif
                            }
                            break;

                        case NAVI_CTL_OP_PAUSE:
                            {

                            }
                            break;

                        default:
                            break;
                        }

                    }


                }

                break;

            case MESSGAE_IMAGE_TRANSFER_HEADER_TYPE_DATA:
                {
                    uint8_t file_index = 0;
                    uint8_t packet_index = 0;
                    LE_STREAM_TO_UINT8(file_index, pValue);
                    LE_STREAM_TO_UINT8(packet_index, pValue);
                    file_received_len += length - 3;
                    APP_PRINT_INFO3("KEY_NAVIGTOR_IMAGE_TRANSFER, file_index %d,packet_index %d, file_received_len %d",
                                    file_index, packet_index, file_received_len);
                    if (p_navg_image_current != NULL)
                    {
                        memcpy(p_navg_image_current, pValue, length - 3);
                        p_navg_image_current += length - 3;
                    }

                }
                break;

            case MESSGAE_IMAGE_TRANSFER_HEADER_TYPE_ACK:

                break;

            }
            ret = 2;
        }

        break;

    default:
        break;
    }
    return ret;
}
