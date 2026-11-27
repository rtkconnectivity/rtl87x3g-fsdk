/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if F_APP_GUI_SUPPORT
#include "trace.h"
#include "app_main.h"
#include "app_panel_le_msg.h"
#include "app_le_transfer.h"
#include "app_lea_ini_scan.h"
#include "app_lea_ini_cap.h"
#include "app_lea_ini_bap.h"
#include "app_lea_acc_broadcast_audio.h"
#include "app_panel_le_db.h"
#include "app_lea_ini_bap.h"
#if F_GUI_CHARGEBOX_DEMO
#include "app_chargebox.h"
#endif

#if BAP_BROADCAST_ASSISTANT
T_APP_LEA_PA_SYNC_DEV_INFO pa_sync_dev = {0};
T_APP_LEA_GROUP_INFO *p_select_dev_group_info = NULL;
T_APP_LEA_SYNC_INFO *p_select_dev_sync_info = NULL;
bool pa_sync_next_device = false;
uint8_t zero_addr[6] = {0};
bool DUT_PLAY_FLAG = false;
uint8_t waiting_scan_dev_idx = 0xff;

extern T_APP_LEA_BAAS_SCAN_DEV *app_lea_find_baas_scan_dev(uint8_t *bd_addr, uint8_t bd_type);

uint8_t app_panel_le_msg_get_waiting_dev_index(void)
{
    return waiting_scan_dev_idx;
}

void app_panel_le_msg_reset_waiting_dev_index(void)
{
    waiting_scan_dev_idx = 0xff;
}

void app_panel_le_continue_remove(void)
{
    //app_lea_com_bst_reception_remove(p_select_dev_group_info->group_handle,
    //                                    p_select_dev_sync_info->sync_handle);

}

bool app_panel_le_terminate_pa(void)
{
    bool flag = false;
    APP_PRINT_TRACE0("app_panel_le_terminate_pa");
    if (p_select_dev_sync_info)
    {
        flag = ble_audio_pa_terminate(p_select_dev_sync_info->sync_handle);
        if (p_select_dev_group_info)
        {
            app_lea_com_bst_reception_stop(p_select_dev_group_info->group_handle,
                                           p_select_dev_sync_info->sync_handle);
            DUT_PLAY_FLAG = false;
            p_select_dev_group_info = NULL;
        }
        p_select_dev_sync_info = NULL;
        memset(&pa_sync_dev, 0, sizeof(T_APP_LEA_PA_SYNC_DEV_INFO));
    }
    else
    {
        APP_PRINT_TRACE0("app_panel_le_terminate_pa: not active dev");
    }
    return flag;
}

bool app_panel_le_handle_pa_sync(uint16_t idx)
{
    T_APP_GUI_LE_BASS_SCAN_RSP_DATA *bass_scan_res_data = app_panel_le_db_find_scan_info_by_idx(idx);
    T_APP_LEA_BAAS_SCAN_DEV *dev = NULL;
    bool pa_flag = false;
    bool terminate_flag = false;

    if (bass_scan_res_data)
    {
        APP_PRINT_TRACE1("app_panel_le_handle_pa_sync: bd_addr %s",
                         TRACE_BDADDR(bass_scan_res_data->bd_addr));
        dev = app_lea_find_baas_scan_dev(bass_scan_res_data->bd_addr, bass_scan_res_data->bd_addr_type);
    }
    else
    {
        APP_PRINT_ERROR0("app_panel_le_handle_pa_sync: not found baas scan rsp data");
        return false;
    }

    if (dev)
    {
        APP_PRINT_INFO4("app_panel_le_handle_pa_sync: idx %d, dev addr  %s, pa sync addr %s, dev point %p",
                        idx,
                        TRACE_BDADDR(dev->dev_info.bd_addr), TRACE_BDADDR(pa_sync_dev.bd_addr), dev);
        if (memcmp(dev->dev_info.bd_addr,  pa_sync_dev.bd_addr, 6) != 0)  //if new dev need to pa
        {
            if (memcmp(pa_sync_dev.bd_addr, zero_addr,
                       6) != 0)   //if old dev is exist, need to terminate pa firstly
            {
                if (app_panel_le_terminate_pa() == true)
                {
                    pa_sync_next_device = true;
                }
                else
                {
                    pa_flag = true;
                }
            }
            else
            {
                pa_flag = true;
            }
        }
        else
        {
            if (bass_scan_res_data->pa_state !=
                APP_GUI_LE_PA_SYNCED)   //if current dev is not pa successfully, pa same dev again
            {
                APP_PRINT_TRACE0("app_panel_le_handle_pa_sync: dev pa sync not success, continue to pa same dev");
                pa_flag = true;
            }
            else
            {
                APP_PRINT_TRACE0("app_panel_le_handle_pa_sync: dev has pa synced");
            }
        }
    }
    else
    {
        APP_PRINT_ERROR1("app_panel_le_handle_pa_sync: no scan device found, scan queue num %d",
                         app_db.scan_baas_dev_queue.count);
        bass_scan_res_data->pa_state = APP_GUI_LE_PA_SIGNAL_LOST;
#if F_GUI_CHARGEBOX_DEMO
        app_tb_set_scan_dev_pa_state(bass_scan_res_data->index,  bass_scan_res_data->pa_state);
#endif
        app_lea_baas_scan_start();
        waiting_scan_dev_idx = idx;
        return false;
    }

    if (pa_sync_next_device || pa_flag)
    {
        memcpy(pa_sync_dev.bd_addr, dev->dev_info.bd_addr, 6);
        memcpy(pa_sync_dev.broadcast_id, dev->dev_info.broadcast_id, 3);
        pa_sync_dev.bd_type = dev->dev_info.bd_type;
        pa_sync_dev.adv_sid = dev->dev_info.adv_sid;
    }

    if (pa_flag)
    {
        pa_flag = app_lea_pa_sync_by_dev_info(&pa_sync_dev);
        if (pa_flag)
        {
            p_select_dev_sync_info = app_lea_find_sync_handle_by_addr(pa_sync_dev.bd_addr,
                                                                      pa_sync_dev.bd_type, pa_sync_dev.adv_sid, pa_sync_dev.broadcast_id);
        }
    }
    return true;
}

void app_panel_le_continue_pa_sync(void)
{
    bool pa_flag = false;
    APP_PRINT_INFO1("app_panel_le_continue_pa_sync: bd_addr %s",
                    TRACE_BDADDR(pa_sync_dev.bd_addr));
    if (pa_sync_next_device)
    {
        pa_flag = app_lea_pa_sync_by_dev_info(&pa_sync_dev);
        if (pa_flag)
        {
            p_select_dev_sync_info = app_lea_find_sync_handle_by_addr(pa_sync_dev.bd_addr,
                                                                      pa_sync_dev.bd_type, pa_sync_dev.adv_sid, pa_sync_dev.broadcast_id);
        }
        pa_sync_next_device = false;
    }
}

void app_panel_le_handle_bst_start(void)
{
    int8_t error_code = 0;

    if (app_db.group_handle_queue.count == 0)
    {
        p_select_dev_group_info = NULL;
        error_code = -1;
        goto FAILED;
    }

    p_select_dev_group_info = (T_APP_LEA_GROUP_INFO *)os_queue_peek(&app_db.group_handle_queue,
                                                                    0);
    APP_PRINT_INFO4("app_panel_le_handle_bst_start: group count %d, group_handle %p, pa_sync_handle %p, pa_sync_dev addr %s",
                    app_db.group_handle_queue.count, p_select_dev_group_info->group_handle, p_select_dev_sync_info,
                    TRACE_BDADDR(pa_sync_dev.bd_addr));
    if (p_select_dev_sync_info != NULL)
    {
        if (p_select_dev_sync_info->pa_state != GAP_PA_SYNC_STATE_SYNCHRONIZED)
        {
            error_code = -2;
            goto FAILED;
        }

        if (DUT_PLAY_FLAG == false)
        {
            app_lea_com_bst_reception_start(p_select_dev_group_info->group_handle,
                                            p_select_dev_sync_info->sync_handle);
            DUT_PLAY_FLAG = true;
        }
        else
        {
            APP_PRINT_INFO1("app_panel_le_handle_bst_start: dev(%s) has start play, not send cmd",
                            TRACE_BDADDR(p_select_dev_sync_info->dev_info.bd_addr));
        }
    }
    else
    {
        error_code = -3;
        goto FAILED;
    }
    return;
FAILED:
    APP_PRINT_ERROR1("app_panel_le_handle_bst_start: error code %d", error_code);
}

void app_panel_le_handle_bst_stop(void)
{
    if (p_select_dev_group_info && p_select_dev_sync_info)
    {
        DUT_PLAY_FLAG = false;
        app_lea_com_bst_reception_stop(p_select_dev_group_info->group_handle,
                                       p_select_dev_sync_info->sync_handle);
        p_select_dev_group_info = NULL;
    }
    else
    {
        APP_PRINT_ERROR2("app_panel_le_handle_bst_stop: p_select_dev_group_info %p, p_select_dev_sync_info %p",
                         p_select_dev_group_info, p_select_dev_sync_info);
    }
}
#endif

void app_panel_le_msg_handle(T_APP_GUI_MSG *data)
{
    APP_PRINT_INFO2("app_panel_le_msg_handle: subtype %d, param %x", data->subtype, data->u.param);
    switch (data->subtype)
    {
    case GUI_LE_SUBEVENT_ADJUST_VOLUME:
        if (data->u.param == GUI_ADJUST_VOLUME_UP)
        {
#if TRANSMIT_CLIENT_SUPPORT
            app_le_transfer_volume_control(LE_TRANSFER_CONTROL_VOLUME_UP);
#endif
        }
        else
        {
#if TRANSMIT_CLIENT_SUPPORT
            app_le_transfer_volume_control(LE_TRANSFER_CONTROL_VOLUME_DOWN);
#endif
        }
        break;
#if BAP_BROADCAST_ASSISTANT
    case GUI_LE_SUBEVENT_BASS_SCAN:
        if (data->u.param == GUI_BASS_SCAN_START)
        {
            app_lea_baas_scan_start();
        }
        else
        {
            app_panel_le_terminate_pa();
            app_lea_baas_scan_stop();
            app_lea_clear_baas_scan_dev();
            app_panel_le_clear_scan_dev_list();
            memset(&pa_sync_dev, 0, sizeof(T_APP_LEA_PA_SYNC_DEV_INFO));
        }
        break;
    case GUI_LE_SUBEVENT_PA_SYNC:
        app_panel_le_handle_pa_sync((uint16_t)data->u.param);
        break;
    case GUI_LE_SUBEVENT_BST_RECEPTION:
        if (data->u.param == GUI_LE_BST_RECEPTION_START)
        {
            app_panel_le_handle_bst_start();
        }
        else
        {
            app_panel_le_handle_bst_stop();
        }
        break;
#endif
    default:
        break;
    }
}

#endif


/*-----------------------------------------------------------*/
