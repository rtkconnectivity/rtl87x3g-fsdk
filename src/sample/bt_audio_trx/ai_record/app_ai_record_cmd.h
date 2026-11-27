/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef _APP_AI_RECORD_CMD_H_
#define _APP_AI_RECORD_CMD_H_

#include <stdint.h>
#include <stdbool.h>
#include "app_report.h"
#include "ring_buffer.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */


/** @defgroup APP_GLASS_CMD App Cmd
  * @brief App glass Cmd
  * @{
  */

#define GLASS_CMD_WIFI_TRANS_DEBUG         0
#define GLASS_CMD_WIFI_FOR_EVB             0

#define GLASS_CMD_TRANS_VER0                0
#define GLASS_CMD_TRANS_VER1                1
#define GLASS_CMD_TRANS_VERSION             GLASS_CMD_TRANS_VER1
/*============================================================================*
 *                              Macros
 *============================================================================*/
/** @defgroup APP_GLASS_CMD_Exported_Macros App glass Cmd Macros
   * @{
   */
#define GLASS_CMD_WIFI_PKT_SIZE             0x3C0 // 0x400 //0x200
#define GLASS_CMD_WIFI_BUF_CHECK_SIZE       (4 * GLASS_CMD_WIFI_PKT_SIZE)
#define GLASS_CMD_TRANS_BUF_SIZE             (1024 * 8 + 1) //(12 * GLASS_CMD_WIFI_PKT_SIZE + 1)

#define GLASS_CMD_WIFI_TRANS_PKT_NUM        5 //6

#define GLASS_CMD_AI_TRANS_PKT_SIZE         0x3C0 // 0x200
#define GLASS_CMD_AI_TRANS_BUF_SIZE         (GLASS_CMD_AI_TRANS_PKT_SIZE + 0x100)

/** End of APP_GLASS_CMD_Exported_Macros
    * @}
    */
/*============================================================================*
 *                              Types
 *============================================================================*/
/** @defgroup APP_GLASS_CMD_Exported_Types App glass Cmd Types
  * @{
  */

#define GLASS_WIFI_MODE_IDLE            0
#define GLASS_WIFI_MODE_AP              1


#define GLASS_WIFI_UPDATE_PARAM_MODE_SNAPSHOT           1
#define GLASS_WIFI_UPDATE_PARAM_MODE_RECORD             2
#define GLASS_WIFI_UPDATE_PARAM_MODE_MAX_RECORD_TM      3

/** @brief  AI glass command length. */
#define GLASS_WIFI_LEN_GET_INFO             32
#define GLASS_WIFI_LEN_POWER_ON_STATE       1
#define GLASS_WIFI_LEN_GET_POWER_STATE      1
#define GLASS_WIFI_LEN_SNAPSHOT_STATE       1
#define GLASS_WIFI_LEN_TRANS_STOP           1
#define GLASS_WIFI_LEN_RECORD_START         1
#define GLASS_WIFI_LEN_RECORD_CONTINUE      1
#define GLASS_WIFI_LEN_SYNC_TIMESTAMP       4
#define GLASS_WIFI_LEN_RECORD_STOP          1
#define GLASS_WIFI_LEN_GET_SD_INFO          8
#define GLASS_WIFI_LEN_UPDATE_PARAM         1
#define GLASS_WIFI_LEN_UPDATE_GPS           0
#define GLASS_WIFI_LEN_GET_FILE_CNT         5
#define GLASS_WIFI_LEN_SET_WIFI_RESQ        112
#define GLASS_WIFI_LEN_GET_DATA_TCP         14

/** @brief  AI APP glass command length. */
#define GLASS_APP_LEN_GET_INFO             0
#define GLASS_APP_LEN_POWER_ON_STATE       1
#define GLASS_APP_LEN_GET_POWER_STATE      1
#define GLASS_APP_LEN_SNAPSHOT_STATE       1
#define GLASS_APP_LEN_TRANS_STOP           1
#define GLASS_APP_LEN_GET_SD_INFO          0
#define GLASS_APP_LEN_UPDATE_PARAM         1
#define GLASS_APP_LEN_SET_WIFI_MODE        1
#define GLASS_APP_LEN_FILE_INFO            0
#define GLASS_APP_LEN_FILE_DATA            5
#define GLASS_APP_LEN_FILE_STOP            0
#define GLASS_APP_LEN_SET_GPS              8
#define GLASS_APP_LEN_GET_FILE_CNT         0
#define GLASS_APP_LEN_VOICE_START          0
#define GLASS_APP_LEN_VOICE_STOP           0
#define GLASS_APP_LEN_SNAPSHOT             128
#define GLASS_APP_LEN_GET_DATA_TCP         14

#define GLASS_APP_EVENT_LEN_VOICE_START_INFO    15

#define GLASS_CMD_TRANS_SEQ_END             0xFF
#define GLASS_CMD_TRANS_SEQ_LEN             1
#define GLASS_CMD_TRANS_DATA_LENGTH_LEN     2
#define GLASS_CMD_RETRY_TRANS_CNT           15

typedef union
{
    uint8_t value[32];
    struct
    {
        uint16_t pkt_size;          //byte0-byte1
        uint16_t buf_check_size;    //byte2-byte3
        uint8_t  protocol_ver;      //byte4
        uint8_t  wifi_ic_id;        //byte5
        uint8_t  rsvd[26];          //byte6-byte31
    };
} T_GLASS_WIFI_DEV_INFO;

typedef struct _glass_cmd_sd_info
{
    uint32_t used_pkt_size;
    uint32_t total_size;
} T_GLASS_CMD_SD_INFO;

typedef struct _glass_cmd_update_wifi_param
{
    uint16_t len;
    uint8_t *buf;
} T_GLASS_CMD_UPDATE_WIFI_PARAM;

typedef struct _glass_cmd_file_cnt
{
    uint8_t result;
    uint16_t snapshot_cnt;
    uint16_t video_cnt;
} T_GLASS_CMD_FILE_CNT;

typedef enum
{
    GLASS_SNAPSHOT_LIFE      = 0,
    GLASS_SNAPSHOT_AI       = 1,
} T_GLASS_SNAPSHOT_MODE;

typedef enum
{
    GLASS_CMD_WIFI_POWER_DOWN       = 0,
    GLASS_CMD_WIFI_POWER_ON_DILE    = 1,
    GLASS_CMD_WIFI_INITING          = 2,
    GLASS_CMD_WIFI_SNAPSHOT         = 3,
    GLASS_CMD_WIFI_AI_SNAPSHOT      = 4,
    GLASS_CMD_WIFI_RECORDING        = 5,
    GLASS_CMD_WIFI_AP_MODE          = 6,
} T_GLASS_CMD_WIFI_WORK_STATE;

//glass app
typedef union
{
    uint8_t value[32];
    struct
    {
        uint16_t pkt_size;          //byte0-byte1
        uint16_t buf_check_size;    //byte2-byte3
        uint8_t  bt_protocol_ver;   //byte4
        uint8_t  bt_ic_id;          //byte5
        uint8_t  wifi_protocol_ver; //byte6
        uint8_t  wifi_ic_id;        //byte7
        uint8_t  rsvd[24];          //byte8-byte31
    };
} T_GLASS_APP_DEV_INFO;

/**  @brief  cmd set status to phone
  */
typedef enum
{
    GLASS_CMD_ERR_SUCCESS       = 0x00,
    GLASS_CMD_ERR_SET_WIFI      = 0x01,
    GLASS_CMD_ERR_APP_TRANS     = 0x02,
    GLASS_CMD_ERR_APP_OFFSET    = 0x03,

    GLASS_CMD_ERR_WIFI_TRANS    = 0x10,
    GLASS_CMD_ERR_WIFI_TRANS_SEQ = 0x11,
    GLASS_CMD_ERR_WIFI_PKT_NUM  = 0x12,

} T_GLASS_CMD_ERR;

typedef enum
{
    GLASS_SEND_NULL             = 0x00,
    GLASS_SEND_INIT_WIFI_INFO   = 0x01,
    GLASS_SEND_QUERY_INFO       = 0x02,
    GLASS_SEND_PWOER_DOWN       = 0x03,
    GLASS_SEND_GET_POWER_STATE  = 0x04,
    GLASS_SEND_SET_GPS          = 0x05,
    GLASS_SEND_SNAPSHOT         = 0x06,
    GLASS_SEND_GET_FILE_NAME    = 0x07,
    GLASS_SEND_GET_FILE_DATA,
    GLASS_SEND_TRANS_STOP,

    GLASS_SEND_RECORD_START,
    GLASS_SEND_RECORD_STOP,
    GLASS_SEND_GET_SD_INFO,
    GLASS_SEND_GET_FILE_CNT,

    GLASS_SEND_UPDATE_PARAM,
    GLASS_SEND_SET_WIFI_MODE,
    GLASS_SEND_APP_SET_WIFI_INFO    = 0x60,
    GLASS_SEND_APP_SNAPSHOT_STATUS,
    GLASS_SEND_APP_TRANS_FILE_DATA,
    GLASS_SEND_APP_VOICE_START,
    GLASS_SEND_APP_VOICE_DATA,
    GLASS_SEND_APP_VOICE_LOCAL_COMPLETE,

    GLASS_SEND_TOTAL
} T_GLASS_SEND;

typedef enum
{
    GLASS_CMD_UPDATE_WIFI_IDLE          = 0x00,
    GLASS_CMD_UPDATE_WIFI_SNAPSHOT      = 0x01,
    GLASS_CMD_UPDATE_WIFI_RECORD        = 0x02,
    GLASS_CMD_UPDATE_WIFI_RECORD_MAX_TM = 0x03,
} T_GLASS_CMD_UPDATE_WIFI_INFO;

#define GLASS_CMD_PARAM_SNAPSHOT_BIT    0x01
#define GLASS_CMD_PARAM_RECORD_BIT      0x02
#define GLASS_CMD_PARAM_REC_MAX_TM_BIT  0x04


typedef enum
{
    GLASS_CMD_AI_STATE_DISCONN          = 0x00,
    GLASS_CMD_AI_STATE_CONN             = 0x01,
} T_GLASS_CMD_AI_CONN_STATE;

typedef enum
{
    GLASS_CMD_AI_TRANS_STATE_IDLE       = 0x00,
    GLASS_CMD_AI_TRANS_STATE_START      = 0x01,
    GLASS_CMD_AI_TRANS_STATE_RUNNING    = 0x02,
    GLASS_CMD_AI_TRANS_STATE_STOP       = 0x03,
} T_GLASS_CMD_AI_TRANS_STATE;



/** End of APP_GLASS_CMD_Exported_Types
    * @}
    */
/*============================================================================*
 *                              Functions
 *============================================================================*/
/** @defgroup APP_GLASS_CMD_Exported_Functions App Cmd Functions
    * @{
    */
/**
    * @brief  App process uart or embedded spp vendor command.
    * @param  cmd_ptr command type
    * @param  cmd_len command length
    * @param  cmd_path command path is used to distinguish from uart, le, spp or iap channel.
    * @param  rx_seqn recieved command sequence
    * @param  app_idx received rx command device index
    * @return void
    */
void app_glass_cmd_handle(uint8_t path, uint16_t length, uint8_t *p_value, uint8_t app_idx);

uint8_t app_glass_cmd_send(uint8_t send_cmd, uint32_t param, uint16_t length);

uint8_t app_glass_cmd_get_wifi_state(void);

uint8_t app_glass_cmd_get_ai_conn_state(void);

/* @brief  app cmd init
*
* @param  void
* @return none
*/
void app_glass_cmd_init(void);


/** @} */ /* End of group APP_GLASS_CMD_Exported_Functions */
/** End of APP_GLASS_CMD
* @}
*/

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _APP_GLASS_CMD_H_ */

