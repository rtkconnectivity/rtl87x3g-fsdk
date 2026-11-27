/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */
#if CONFIG_REALTEK_USB_AUDIO_ENABLE
#include <string.h>
#include <stdlib.h>
#include "trace.h"
#include "app_dsp_cfg.h"
#include "app_audio_route.h"

bool app_audio_route_dac_gain_set(T_AUDIO_CATEGORY category, uint8_t level, uint16_t gain)
{
    switch (category)
    {
    case AUDIO_CATEGORY_AUDIO:
        {
            if (level <= app_dsp_cfg_vol.playback_volume_max)
            {
                app_dsp_cfg_data->audio_dac_gain_table[level] = gain;
            }
            else
            {
                return false;
            }
        }
        break;

    case AUDIO_CATEGORY_LINE:
        {
            if (level <= app_dsp_cfg_vol.line_in_volume_out_max)
            {
                app_dsp_cfg_data->aux_dac_gain_table[level] = gain;
            }
            else
            {
                return false;
            }
        }
        break;

    case AUDIO_CATEGORY_TONE:
        {
            if (level <= app_dsp_cfg_vol.ringtone_volume_max)
            {
                app_dsp_cfg_data->ringtone_dac_gain_table[level] = gain;
            }
            else
            {
                return false;
            }
        }
        break;

    case AUDIO_CATEGORY_VP:
        {
            if (level <= app_dsp_cfg_vol.voice_prompt_volume_max)
            {
                app_dsp_cfg_data->vp_dac_gain_table[level] = gain;
            }
            else
            {
                return false;
            }
        }
        break;

    default:
        return false;
    }

    return true;
}

bool app_audio_route_adc_gain_set(T_AUDIO_CATEGORY category, uint8_t level, uint16_t gain)
{
    switch (category)
    {

    case AUDIO_CATEGORY_RECORD:
        {
            if (level <= app_dsp_cfg_vol.record_volume_max)
            {
                app_dsp_cfg_data->record_adc_gain_table[level] = gain;
            }
            else
            {
                return false;
            }
        }
        break;

    default:
        return false;
    }

    return true;
}

static bool app_audio_route_dac_gain_get_cback(T_AUDIO_CATEGORY category, uint32_t level,
                                               T_AUDIO_ROUTE_DAC_GAIN *gain)
{
    switch (category)
    {
    case AUDIO_CATEGORY_AUDIO:
        {

            if (level <= app_dsp_cfg_vol.playback_volume_max)
            {
                gain->left_gain = app_dsp_cfg_data->audio_dac_gain_table[level];
                gain->right_gain = app_dsp_cfg_data->audio_dac_gain_table[level];
            }
            else
            {
                return false;
            }
        }
        break;

    default:
        return false;
    }
    return true;
}

static bool app_audio_route_adc_gain_get_cback(T_AUDIO_CATEGORY category, uint32_t level,
                                               T_AUDIO_ROUTE_ADC_GAIN *gain)
{
    switch (category)
    {

    case AUDIO_CATEGORY_RECORD:
        {
            if (level <= app_dsp_cfg_vol.record_volume_max)
            {
                gain->left_gain = app_dsp_cfg_data->record_adc_gain_table[level];
                gain->right_gain = app_dsp_cfg_data->record_adc_gain_table[level];
            }
            else
            {
                return false;
            }
        }
        break;

    case AUDIO_CATEGORY_LINE:
        {
            if (level <= app_dsp_cfg_vol.line_in_volume_in_max)
            {
                gain->left_gain = app_dsp_cfg_data->aux_adc_gain_table[level];
                gain->right_gain = app_dsp_cfg_data->aux_adc_gain_table[level];
            }
            else
            {
                return false;
            }
        }
        break;

    default:
        return false;
    }

    return true;
}

void app_audio_route_gain_init(void)
{
    uint8_t index;

    for (index = 0; index < AUDIO_CATEGORY_NUM; index++)
    {
        audio_route_gain_register((T_AUDIO_CATEGORY)index, app_audio_route_dac_gain_get_cback,
                                  app_audio_route_adc_gain_get_cback);
    }
}
#endif

