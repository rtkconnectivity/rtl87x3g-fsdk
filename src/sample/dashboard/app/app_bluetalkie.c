/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if F_APP_BT_AUDIO_HELMET_DEMO_SUPPORT
#include "app_cfg.h"
#include "app_dsp_cfg.h"
#include "app_main.h"
#include "audio_track.h"
#include "trace.h"
#include "app_report.h"
#include "app_timer.h"
#include "app_audio_policy.h"
#include "bt_types.h"

#define TALKIE_LIST_SIZE 4

typedef enum
{
    BLUETALKIE_NOT_DECIDED,
    BLUETALKIE_HUB,
    BLUETALKIE_NODE,
} BLUETALKIE_ROLE;

static struct
{
    BLUETALKIE_ROLE role;
    uint8_t talkie_list[TALKIE_LIST_SIZE];
    struct
    {
        T_AUDIO_TRACK_HANDLE    handle;
        uint8_t                 volume;
    } record;

    struct
    {
        T_AUDIO_TRACK_HANDLE    handle;
        uint8_t                 volume;
    } play;

} bluetalkie =
{
    .role = BLUETALKIE_NOT_DECIDED,
    .talkie_list = {0},
    .record =
    {
        .handle = NULL,
        .volume = 10,
    },

    .play =
    {
        .handle = NULL,
        .volume = 10,
    },
};

/*============================================================================*
  *                                        Variables
  *============================================================================*/

static bool record_read_cb(T_AUDIO_TRACK_HANDLE  handle,
                           uint32_t             *timestamp,
                           uint16_t             *seq_num,
                           T_AUDIO_STREAM_STATUS *status,
                           uint8_t              *frame_num,
                           void                 *buf,
                           uint16_t              required_len,
                           uint16_t             *actual_len)
{
    if (bluetalkie.record.handle)
    {
        // TODO: Direct send data for 1 to 1, use first valid app_idx;
        for (uint8_t app_idx = 0; app_idx < TALKIE_LIST_SIZE; app_idx++)
        {
            if (bluetalkie.talkie_list[app_idx] == true)
            {
                app_report_event(CMD_PATH_SPP, EVENT_BLUETALKIE_RECORD_DATA, app_idx, buf, required_len);
                break;
            }
        }
    }

    *actual_len = required_len;

    return true;
}

static void app_bluetalkie_handle_data_ind(uint8_t app_idx, uint8_t *buf, uint16_t len)
{
    // TODO: if there are multi-devices, store data in buf and play with timer.
    static uint16_t  seq_num = 0;
    if (len != 40)
    {
        APP_PRINT_ERROR1("app_bluetalkie_handle_data_ind: error length %d", len);
        return;
    }

    uint16_t written_len;

    if (bluetalkie.play.handle == NULL)
    {
        return;
    }

    seq_num++;
    audio_track_write(bluetalkie.play.handle, 0xFFFFFFFF,
                      seq_num,
                      AUDIO_STREAM_STATUS_CORRECT,
                      1, // TODO: for 1 to 1 scenoario, frame number will alway be 1
                      buf,
                      len,
                      &written_len);
}

static bool app_bluetalkie_record_start(void)
{
    APP_PRINT_TRACE0("app_bluetalkie_record_start");
    if (bluetalkie.record.handle != NULL)
    {
        APP_PRINT_ERROR0("app_bluetalkie_record_start: already started");
        return true;
    }

    T_AUDIO_FORMAT_INFO format_info;
    format_info.type = AUDIO_FORMAT_TYPE_LC3;
    format_info.attr.lc3.chann_location = AUDIO_CHANNEL_LOCATION_MONO; // TODO: Use MONO for 1 to 1
    format_info.attr.lc3.frame_duration = AUDIO_LC3_FRAME_DURATION_10_MS;
    format_info.attr.lc3.sample_rate = 16000;
    format_info.attr.lc3.frame_length = 40;
    format_info.attr.lc3.bit_width = 16;
    format_info.attr.lc3.presentation_delay = 20000;

    bluetalkie.record.handle = audio_track_create(AUDIO_STREAM_TYPE_RECORD,
                                                  AUDIO_STREAM_MODE_NORMAL,
                                                  AUDIO_STREAM_USAGE_LOCAL,
                                                  format_info,
                                                  0,
                                                  bluetalkie.record.volume,
                                                  AUDIO_DEVICE_IN_MIC,
                                                  NULL,
                                                  record_read_cb);

    if (bluetalkie.record.handle == NULL)
    {
        APP_PRINT_ERROR0("app_bluetalkie_record_start record_start: handle is NULL");
        return false;
    }
    return audio_track_start(bluetalkie.record.handle);
}

static bool app_bluetalkie_play_start(void)
{
    APP_PRINT_TRACE0("app_bluetalkie_play_start");

    if (bluetalkie.play.handle != NULL)
    {
        APP_PRINT_ERROR0("app_bluetalkie_play_start: already started");
        return true;
    }

    T_AUDIO_FORMAT_INFO format_info;
    format_info.type = AUDIO_FORMAT_TYPE_LC3;
    format_info.attr.lc3.chann_location = AUDIO_CHANNEL_LOCATION_MONO; // TODO: Use MONO for 1 to 1
    format_info.attr.lc3.frame_duration = AUDIO_LC3_FRAME_DURATION_10_MS;
    format_info.attr.lc3.sample_rate = 16000;
    format_info.attr.lc3.frame_length = 40;
    format_info.attr.lc3.bit_width = 16;
    format_info.attr.lc3.presentation_delay = 20000;

    uint32_t device = app_db.playback_device;

    bluetalkie.play.handle = audio_track_create(AUDIO_STREAM_TYPE_PLAYBACK,
                                                AUDIO_STREAM_MODE_NORMAL,
                                                AUDIO_STREAM_USAGE_LOCAL,
                                                format_info,
                                                bluetalkie.play.volume,
                                                0,
                                                device,
                                                NULL,
                                                NULL);

    if (bluetalkie.play.handle == NULL)
    {
        APP_PRINT_ERROR0("app_bluetalkie_play_start: handle is NULL");
        return false;
    }

    return audio_track_start(bluetalkie.play.handle);
}

static bool is_talkie_list_empty(void)
{
    for (uint8_t i = 0; i < TALKIE_LIST_SIZE; ++i)
    {
        if (bluetalkie.talkie_list[i] != 0)
        {
            return false;
        }
    }
    return true;
}

void app_bluetalkie_release(uint8_t link_id)
{
    bluetalkie.talkie_list[link_id] = false;

    if (is_talkie_list_empty())
    {
        if (bluetalkie.record.handle)
        {
            audio_track_release(bluetalkie.record.handle);
            bluetalkie.record.handle = NULL;
        }

        if (bluetalkie.play.handle)
        {
            audio_track_release(bluetalkie.play.handle);
            bluetalkie.play.handle = NULL;
        }
        bluetalkie.role = BLUETALKIE_NOT_DECIDED;
    }
}

static bool app_bluetalkie_establish(BLUETALKIE_ROLE role)
{
    APP_PRINT_INFO2("app_bluetalkie_establish: current role %d, new role %d", bluetalkie.role, role);
    if (bluetalkie.role == BLUETALKIE_NOT_DECIDED)
    {
        bluetalkie.role = role;
        app_bluetalkie_record_start();
        app_bluetalkie_play_start();
    }
    else
    {
        if (bluetalkie.role != role)
        {
            return false;
        }
    }
    return true;
}

bool app_bluetalkie_is_internal_event(uint16_t event_id)
{
    if (event_id == EVENT_BLUETALKIE_NODE_JOIN_REQ ||
        event_id == EVENT_BLUETALKIE_NODE_JOIN_RSP ||
        event_id == EVENT_BLUETALKIE_NODE_EXIT ||
        event_id == EVENT_BLUETALKIE_RECORD_DATA)
    {
        return true;
    }
    return false;
}

void app_bluetalkie_handle_cmd(uint8_t app_idx, uint8_t cmd_path, uint8_t *cmd_ptr,
                               uint16_t cmd_len, uint8_t *ack_pkt)
{
    uint16_t cmd_id = (uint16_t)(cmd_ptr[0] | (cmd_ptr[1] << 8));

    APP_PRINT_TRACE1("app_bluetalkie_handle_cmd: cmd_id 0x%04x", cmd_id);

    switch (cmd_id)
    {
    case CMD_BLUETALKIE_JOIN_GROUP:
        {
            uint8_t link_id = cmd_ptr[2];
            T_APP_BR_LINK *p_link = &app_db.br_link[link_id];
            if (p_link)
            {
                if (bluetalkie.role == BLUETALKIE_NOT_DECIDED)
                {
                    app_report_event(CMD_PATH_SPP, EVENT_BLUETALKIE_NODE_JOIN_REQ, link_id, NULL, 0);
                }
                else
                {
                    ack_pkt[2] = CMD_SET_STATUS_DISALLOW;
                }
            }
            else
            {
                ack_pkt[2] = CMD_SET_STATUS_SCENARIO_ERROR;
            }
            app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);
        }
        break;
    case CMD_BLUETALKIE_EXIT_GROUP:
        {
            uint8_t link_id = cmd_ptr[2];
            T_APP_BR_LINK *p_link = &app_db.br_link[link_id];
            if (p_link && bluetalkie.role == BLUETALKIE_NODE)
            {
                app_report_event(CMD_PATH_SPP, EVENT_BLUETALKIE_NODE_EXIT, link_id, NULL, 0);
                app_bluetalkie_release(link_id);
            }
            else
            {
                ack_pkt[2] = CMD_SET_STATUS_DISALLOW;
            }
            app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);
        }
        break;
    case CMD_BLUETALKIE_NODE_EXIT: // EVENT_BLUETALKIE_NODE_EXIT
        {
            app_bluetalkie_release(app_idx);
        }
        break;
    case CMD_BLUETALKIE_RECORD_DATA:
        {
            // No need to ack for record data
            uint8_t *record_data = &cmd_ptr[2];
            uint16_t record_data_len = cmd_len - 2;
            app_bluetalkie_handle_data_ind(app_idx, record_data, record_data_len);
        }
        break;
    case CMD_BLUETALKIE_NODE_JOIN_REQ: // EVENT_BLUETALKIE_NODE_JOIN_REQ
        {
            // TODO: always be true currently
            bool accept = true;
            if (app_bluetalkie_establish(BLUETALKIE_HUB))
            {
                bluetalkie.talkie_list[app_idx] = true;
            }
            else
            {
                accept = false;
            }
            app_report_event(CMD_PATH_SPP, EVENT_BLUETALKIE_NODE_JOIN_RSP, app_idx, (uint8_t *)&accept, 1);
        }
        break;
    case CMD_BLUETALKIE_NODE_JOIN_RSP: // EVENT_BLUETALKIE_NODE_JOIN_RSP
        {
            bool result = cmd_ptr[2];
            if (result)
            {
                if (app_bluetalkie_establish(BLUETALKIE_NODE))
                {
                    bluetalkie.talkie_list[app_idx] = true;
                }
            }
        }
        break;
    default:
        break;
    }
}
#endif
