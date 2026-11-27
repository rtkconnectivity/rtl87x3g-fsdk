/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef _MALLEUS_SECP_H_
#define _MALLEUS_SECP_H_

#include <stdint.h>
#include <string.h>
#include "ftl.h"
#include "trace.h"
#include "audio_vse.h"

#define MALLEUS_MAX_FLASH_SIZE           (32)
#define MALLEUS_MAX_BIN_SIZE             (20480)    // Assume SECP bin maximun is 20kB
#define MALLEUS_SAMPLE_RATE_LEN          (9)
#define MALLEUS_SECP_MAX_SE_SIZE         (12)

#define MALLEUS_VER_INFO_LEN             (6)
#define MALLEUS_LTV_VALUE_SECP_OCTETS    (244)

enum
{
    MALLEUS_SECP_READ_SUC                 = 0x00,
    MALLEUS_SECP_READ_ERR                 = -1,
} ;

enum
{
    MALLEUS_SECP_SUC                      = 0x00,
    MALLEUS_SECP_HEAD_ID_ERR              = 0x01,
    MALLEUS_SECP_HEAD_LEN_ERR             = 0x02,
    MALLEUS_SECP_HEAD_VER_ERR             = 0x03,
    MALLEUS_SECP_HEAD_SERIAL_ERR          = 0x04,
    MALLEUS_SECP_EFFECT_NUM_ERR           = 0x05,
    MALLEUS_SECP_EFFECT_IDX_ERR           = 0x06,
    MALLEUS_SECP_SAMPLE_RATE_ERR          = 0x07,
};

typedef struct
{
    uint16_t *num_effect;
    uint16_t *effect_type;

    void (*load_effect)(void);
    uint8_t (*get_channel)(void);
    uint8_t *(*get_bd_addr)(void);
    void (*vse_disable)(void);
    void (*load_ver_info)(uint8_t *, uint16_t);
    bool (*vse_secp_data_req)(uint16_t);
    bool (*vse_secp_end)(void);
    bool (*get_tune_offset)(void);
    void (*bypass_set)(bool);
    bool (*efuse_read)(void);
} T_MALLEUS_SECP_DB;

bool malleus_secp_instance_check(void);
void malleus_secp_effect_data_send(uint8_t *data, uint16_t len);
void malleus_secp_spatial_data_send(uint8_t *data, uint16_t len);
void malleus_secp_key_val_send(uint8_t *data, uint16_t len);
void malleus_secp_bypass_set(bool enable);
void malleus_secp_audio_vse_cback(T_AUDIO_EFFECT_INSTANCE  instance, T_AUDIO_VSE_EVENT event_type,
                                  uint16_t seq_num, void *event_buf, uint16_t buf_len);
uint8_t malleus_secp_effect_num_get(uint16_t *num_effect);
void malleus_secp_init(T_MALLEUS_SECP_DB *secp_db);
#endif
