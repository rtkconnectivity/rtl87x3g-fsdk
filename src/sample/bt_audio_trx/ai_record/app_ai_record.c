/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if F_APP_AI_RECORD_SUPPORT
/*============================================================================*
 *                              Header Files
 *============================================================================*/

#include <string.h>
#include <stdlib.h>
#include <bt_types.h>
#include "trace.h"
#include "app_cmd.h"
#include "app_bt_policy_api.h"
#include "app_report.h"
#include "stdlib.h"
#include "patch_header_check.h"
#include "pm.h"
#include "app_dsp_cfg.h"
#include "nrec.h"
#include "ring_buffer.h"
#include "audio_track.h"
#include "app_ai_record.h"
#include "app_mmi.h"
#include "audio.h"

#define RECORD_NUM_OF_PKT_TO_SEND 1 //2
#define RECORD_VOICE_BUFFER_SIZE (40*5)

typedef struct
{
    bool is_start;
    T_AUDIO_TRACK_HANDLE handle;
    T_AUDIO_EFFECT_INSTANCE record_eq_instance;
    T_AUDIO_EFFECT_INSTANCE nrec_instance;
    T_AI_RECORD_AUDIO_FORMAT format;
    uint8_t num_voice_buf;
    uint8_t num_start_send;
    uint8_t *p_buf;
    uint8_t *tmp_pkt_buf;
    T_RING_BUFFER voice_buf;

    uint8_t trans_mode;
    uint8_t app_idx;
} T_APP_AI_RECORD;

/*============================================================================*
  *                                        Variables
  *============================================================================*/
static T_APP_AI_RECORD *ai_record_db = NULL;

static void app_ai_reocrd_audio_cback(T_AUDIO_EVENT event_type, void *event_buf, uint16_t buf_len)
{
    if (ai_record_db == NULL)
    {
        APP_PRINT_ERROR0("app_ai_reocrd_audio_cback: ai_record_db is NULL");
        return;
    }

    T_AUDIO_EVENT_PARAM *param = event_buf;

    switch (event_type)
    {
    case AUDIO_EVENT_TRACK_STATE_CHANGED:
        {
            T_AUDIO_STREAM_TYPE stream_type;

            if (audio_track_stream_type_get(param->track_state_changed.handle, &stream_type) == false)
            {
                break;
            }

            if (stream_type != AUDIO_STREAM_TYPE_RECORD)
            {
                break;
            }

            switch (param->track_state_changed.state)
            {
            case AUDIO_TRACK_STATE_STOPPED:
                {
                    if (ai_record_db->num_voice_buf != 0)
                    {
                        uint16_t data_len = ai_record_db->num_voice_buf * 40 * RECORD_NUM_OF_PKT_TO_SEND;
                        uint16_t param_len = data_len + 2;
                        memset(ai_record_db->tmp_pkt_buf, 0, param_len);
                        memcpy(ai_record_db->tmp_pkt_buf, &data_len, 2);
                        uint32_t actual_len = ring_buffer_read(&ai_record_db->voice_buf,
                                                               ai_record_db->num_voice_buf * 40 * RECORD_NUM_OF_PKT_TO_SEND, ai_record_db->tmp_pkt_buf + 2);
                        app_ai_record_cmd_send(AI_RECORD_SEND_APP_VOICE_DATA, (uint32_t)ai_record_db->tmp_pkt_buf,
                                               param_len);
                        APP_PRINT_INFO1("app_ai_reocrd_audio_cback: actual_len %d", actual_len);

                        ai_record_db->num_start_send = 0;
                        ai_record_db->num_voice_buf = 0;
                    }
                }
                break;

            default:
                break;
            }
        }
    }
}

static T_AUDIO_EFFECT_INSTANCE app_ai_record_nrec_attach(T_AUDIO_TRACK_HANDLE handle,
                                                         bool enable)
{
    T_AUDIO_EFFECT_INSTANCE nrec_instance;

    nrec_instance = nrec_create(NREC_CONTENT_TYPE_RECORD, NREC_MODE_HIGH_SOUND_QUALITY, 0);

    if (nrec_instance != NULL)
    {
        if (enable)
        {
            nrec_enable(nrec_instance);
        }
        else
        {
            nrec_disable(nrec_instance);
        }

        audio_track_effect_attach(handle, nrec_instance);

        return nrec_instance;
    }

    return NULL;
}

static void app_ai_record_nrec_detach(T_AUDIO_TRACK_HANDLE handle,
                                      T_AUDIO_EFFECT_INSTANCE nrec_instance)
{
    if (nrec_instance != NULL)
    {
        audio_track_effect_detach(handle, nrec_instance);
        nrec_disable(nrec_instance);
        nrec_release(nrec_instance);

        nrec_instance = NULL;
    }
}

bool app_ai_record_process_data(uint8_t *data, uint16_t len)
{
    if (ring_buffer_write(&ai_record_db->voice_buf, data, len))
    {
        ai_record_db->num_voice_buf++;
    }
    else
    {
        APP_PRINT_ERROR0("app_ai_record_process_data:voice_buf full");
    }

    if (ai_record_db->num_voice_buf == 5)
    {
        ai_record_db->num_voice_buf = 0;
        ai_record_db->num_start_send++;
    }

    if (ai_record_db->num_start_send == RECORD_NUM_OF_PKT_TO_SEND)
    {
        uint16_t data_len = RECORD_VOICE_BUFFER_SIZE * RECORD_NUM_OF_PKT_TO_SEND;
        uint16_t param_len = data_len + 2;
        memset(ai_record_db->tmp_pkt_buf, 0, param_len);
        memcpy(ai_record_db->tmp_pkt_buf, &data_len, 2);
        uint32_t actual_len = ring_buffer_read(&ai_record_db->voice_buf,
                                               RECORD_VOICE_BUFFER_SIZE * RECORD_NUM_OF_PKT_TO_SEND, ai_record_db->tmp_pkt_buf + 2);
        app_ai_record_cmd_send(AI_RECORD_SEND_APP_VOICE_DATA, (uint32_t)ai_record_db->tmp_pkt_buf,
                               param_len);
        APP_PRINT_INFO1("app_ai_record_process_data: actual_len %d", actual_len);

        ai_record_db->num_start_send = 0;
    }

    return true;
}

bool app_ai_record_read_cb(T_AUDIO_TRACK_HANDLE   handle,
                           uint32_t              *timestamp,
                           uint16_t              *seq_num,
                           T_AUDIO_STREAM_STATUS *status,
                           uint8_t               *frame_num,
                           void                  *buf,
                           uint16_t               required_len,
                           uint16_t              *actual_len)
{
    APP_PRINT_TRACE1("app_ai_record_read_cb: required_len %d", required_len);

    if (required_len != 40)
    {
        APP_PRINT_ERROR0("app_ai_record_read_cb required_len is incorrect");
    }
    else
    {
        if (false == app_ai_record_process_data((uint8_t *)buf, required_len))
        {
            return false;
        }
    }

    *actual_len = required_len;

    return true;
}

void ai_record_gen_format_info(T_AUDIO_FORMAT_INFO *p_format_info,
                               T_AI_RECORD_AUDIO_FORMAT audio_format)
{
    switch (audio_format)
    {
    case AI_RECORD_OPUS_16KHZ_16KBPS_CBR_0_20MS:
        p_format_info->type = AUDIO_FORMAT_TYPE_OPUS;
        p_format_info->frame_num = 1;
        p_format_info->attr.opus.sample_rate = 16 * 1000;
        p_format_info->attr.opus.chann_num = 1;
        p_format_info->attr.opus.cbr = 1;
        p_format_info->attr.opus.cvbr = 0;
        p_format_info->attr.opus.mode = 3;
        p_format_info->attr.opus.complexity = 3;
        p_format_info->attr.opus.frame_duration = AUDIO_OPUS_FRAME_DURATION_20_MS;
        p_format_info->attr.opus.bitrate = 16 * 1000;
        break;

    default:
        APP_PRINT_ERROR0("gen_format_info: only support AI_RECORD_OPUS_16KHZ_16KBPS_CBR_0_20MS");
        break;
    }
}


/**
    * @brief        This function can stop the voice capture.
    * @return       void
    */
void app_ai_record_stop()
{
    if (ai_record_db->is_start != true)
    {
        APP_PRINT_ERROR0("app_ai_record_stop: already stopped!");
        return;
    }

    APP_PRINT_TRACE0("app_ai_record_stop");
    uint8_t status = 0;
    ai_record_db->is_start = false;
    app_ai_record_nrec_detach(ai_record_db->handle, ai_record_db->nrec_instance);
    audio_track_stop(ai_record_db->handle);
    bt_power_mode_set(BTPOWER_DEEP_SLEEP);
}

/**
    * @brief        This function can start the voice capture.
    * @return       void
    */
void app_ai_record_start(void)
{
    if (ai_record_db->is_start != false)
    {
        APP_PRINT_ERROR0("app_ai_record_start: already started");
        return;
    }

    APP_PRINT_INFO0("app_ai_record_start");

    uint8_t data[AI_RECORD_APP_EVENT_LEN_VOICE_START_INFO] = {0};
    T_AUDIO_FORMAT_INFO format_info = {};
    ai_record_gen_format_info(&format_info, AI_RECORD_OPUS_16KHZ_16KBPS_CBR_0_20MS);
    LE_UINT8_TO_ARRAY(data, format_info.type);
    LE_UINT32_TO_ARRAY(data + 1, format_info.attr.opus.sample_rate);
    LE_UINT8_TO_ARRAY(data + 5, format_info.attr.opus.chann_num);
    LE_UINT8_TO_ARRAY(data + 6, format_info.attr.opus.cbr);
    LE_UINT8_TO_ARRAY(data + 7, format_info.attr.opus.cvbr);
    LE_UINT8_TO_ARRAY(data + 8, format_info.attr.opus.mode);
    LE_UINT8_TO_ARRAY(data + 9, format_info.attr.opus.complexity);
    LE_UINT8_TO_ARRAY(data + 10, format_info.attr.opus.frame_duration);
    LE_UINT32_TO_ARRAY(data + 11, format_info.attr.opus.bitrate);
    app_ai_record_cmd_send(AI_RECORD_SEND_APP_VOICE_START, (uint32_t)data, sizeof(data));

    bt_power_mode_set(BTPOWER_ACTIVE);

#if CONFIG_SOC_SERIES_RTL8773D
    extern uint32_t BB_read_native_clock(void);
    BB_read_native_clock();
#endif

    ai_record_db->is_start = true;
    audio_track_start(ai_record_db->handle);
    ai_record_db->nrec_instance = app_ai_record_nrec_attach(ai_record_db->handle, true);

    ai_record_db->num_voice_buf = 0;
    ai_record_db->num_start_send = 0;
    memset(ai_record_db->tmp_pkt_buf, 0, RECORD_VOICE_BUFFER_SIZE * RECORD_NUM_OF_PKT_TO_SEND);
    ring_buffer_clear(&ai_record_db->voice_buf);
}

bool app_ai_record_is_recording(void)
{
    return ai_record_db->is_start;
}

void app_ai_record_mmi_action(uint8_t action)
{
    APP_PRINT_INFO1("app_ai_record_mmi_action: action 0x%02x", action);

    switch (action)
    {
    case MMI_AI_RECORD_START:
        {
            APP_PRINT_INFO1("app_ai_record_mmi_action: ai_record_db->is_start %d", ai_record_db->is_start);

            if (app_ai_record_is_recording() == false)
            {
                app_ai_record_start();
            }

        }
        break;

    case MMI_AI_RECORD_STOP:
        {
            app_ai_record_stop();
        }
        break;

    default:
        break;
    }
}

void app_ai_record_handle_cmd_set(uint8_t app_idx, uint8_t cmd_path, uint8_t *cmd_ptr,
                                  uint16_t cmd_len, uint8_t *ack_pkt)
{
    bool ack_flag = false;
    if (cmd_len < 2)
    {
        ack_pkt[2] = CMD_SET_STATUS_PARAMETER_ERROR;
        app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);
        APP_PRINT_ERROR0("app_ai_record_handle_cmd_set: error length");
        return;
    }

    ai_record_db->app_idx = app_idx;
    ai_record_db->trans_mode = cmd_path;

    uint16_t cmd_id = (uint16_t)(cmd_ptr[0] | (cmd_ptr[1] << 8));
    uint16_t length = cmd_len - 2;
    uint8_t *p = cmd_ptr + 2;

    APP_PRINT_TRACE3("===>app_ai_record_handle_cmd_set, cmd_id 0x%04x, cmd_len 0x%04x, cmd_path %u",
                     cmd_id, cmd_len, cmd_path);
    switch (cmd_id)
    {
    case CMD_AI_RECORD_START:
        {
            if (length == AI_APP_LEN_VOICE_START)
            {
                app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);
                if (app_ai_record_is_recording() == false)
                {
                    app_ai_record_start();
                }
            }
            else
            {
                ack_flag = true;
            }
        }
        break;
    case CMD_AI_RECORD_STOP:
        {
            if (length == AI_APP_LEN_VOICE_STOP)
            {
                app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);
                app_ai_record_stop();
                uint8_t results = 0;
                app_report_event(cmd_path, EVENT_AI_RECORD_STOP, app_idx, (uint8_t *)&results, sizeof(results));
            }
            else
            {
                ack_flag = true;
            }
        }
        break;

    default:
        break;
    }

    if (ack_flag == true)
    {
        APP_PRINT_TRACE0("app_ai_record_handle_cmd_set: invalid length");
        ack_pkt[2] = CMD_SET_STATUS_PARAMETER_ERROR;
        app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);
    }
}

uint8_t app_ai_record_cmd_send(uint8_t send_cmd, uint32_t param, uint16_t length)
{
    uint8_t ret = 0;
    uint8_t app_idx = ai_record_db->app_idx;
    uint8_t cmd_path = ai_record_db->trans_mode;

    APP_PRINT_TRACE3("app_ai_record_cmd_send, send_cmd 0x%x, param 0x%x, length 0x%x", send_cmd, param,
                     length);
    switch (send_cmd)
    {
    case AI_RECORD_SEND_APP_VOICE_START:
        {
            app_report_event(cmd_path, EVENT_AI_RECORD_START, app_idx, (uint8_t *)param, length);
        }
        break;

    case AI_RECORD_SEND_APP_VOICE_DATA:
        {
            app_report_event(cmd_path, EVENT_AI_RECORD_DATA, app_idx, (uint8_t *)param, length);
        }
        break;

    default:
        break;
    }

    return ret;
}

void app_ai_record_set_transport(uint8_t trans_mode, uint8_t app_idx)
{
    if (ai_record_db)
    {
        ai_record_db->trans_mode = trans_mode;
        ai_record_db->app_idx = app_idx;
    }
}

void app_ai_record_init(void)
{
    ai_record_db = calloc(1, sizeof(T_APP_AI_RECORD));

    T_AUDIO_FORMAT_INFO format_info = {};
    if (ai_record_db)
    {
        ai_record_db->is_start = false;
        ai_record_db->format = AI_RECORD_OPUS_16KHZ_16KBPS_CBR_0_20MS;

        ai_record_gen_format_info(&format_info, ai_record_db->format);
        ai_record_db->handle = audio_track_create(AUDIO_STREAM_TYPE_RECORD,
                                                  AUDIO_STREAM_MODE_NORMAL,
                                                  AUDIO_STREAM_USAGE_LOCAL,
                                                  format_info,
                                                  0,
                                                  app_dsp_cfg_vol.record_volume_default,
                                                  AUDIO_DEVICE_IN_MIC,
                                                  NULL,
                                                  app_ai_record_read_cb);
        ai_record_db->record_eq_instance = app_eq_create(EQ_CONTENT_TYPE_RECORD, EQ_STREAM_TYPE_RECORD,
                                                         MIC_SW_EQ,
                                                         VOICE_MIC_MODE, 0);

        if (ai_record_db->handle != NULL)
        {
            if (ai_record_db->record_eq_instance)
            {
                eq_enable(ai_record_db->record_eq_instance);
                audio_track_effect_attach(ai_record_db->handle, ai_record_db->record_eq_instance);
            }
        }
        ai_record_db->p_buf = calloc(1, RECORD_VOICE_BUFFER_SIZE * RECORD_NUM_OF_PKT_TO_SEND + 1);
        ai_record_db->num_voice_buf = 0;
        ring_buffer_init(&ai_record_db->voice_buf, ai_record_db->p_buf,
                         RECORD_VOICE_BUFFER_SIZE * RECORD_NUM_OF_PKT_TO_SEND + 1);
        ai_record_db->tmp_pkt_buf = calloc(1, RECORD_VOICE_BUFFER_SIZE * RECORD_NUM_OF_PKT_TO_SEND);
        audio_mgr_cback_register(app_ai_reocrd_audio_cback);
    }
}

#endif

