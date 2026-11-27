/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef _APP_AI_RECORD_H_
#define _APP_AI_RECORD_H_

#include <stdint.h>
#include <stdbool.h>
#include "app_report.h"


#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */


/** @defgroup APP_GLASS_CMD App Cmd
  * @brief App glass Cmd
  * @{
  */


/*============================================================================*
 *                              Macros
 *============================================================================*/
/** @defgroup APP_GLASS_CMD_Exported_Macros App glass Cmd Macros
   * @{
   */
#define AI_RECORD_APP_EVENT_LEN_VOICE_START_INFO    15

#define AI_APP_LEN_VOICE_START          0
#define AI_APP_LEN_VOICE_STOP           0
/** End of APP_GLASS_CMD_Exported_Macros
    * @}
    */
/*============================================================================*
 *                              Types
 *============================================================================*/
/** @defgroup APP_GLASS_CMD_Exported_Types App glass Cmd Types
  * @{
  */

typedef enum _T_AI_RECORD_AUDIO_FORMAT
{
    AI_RECORD_OPUS_16KHZ_16KBPS_CBR_0_20MS,

} T_AI_RECORD_AUDIO_FORMAT;

typedef enum
{
    AI_CONN_STATE_DISCONN          = 0x00,
    AI_CONN_STATE_CONN             = 0x01,
} T_AI_CONN_STATE;

typedef enum
{
    AI_RECORD_SEND_NULL             = 0x00,
    AI_RECORD_SEND_APP_VOICE_START,
    AI_RECORD_SEND_APP_VOICE_DATA,
    AI_RECORD_SEND_APP_VOICE_LOCAL_COMPLETE,

    AI_RECORD_SEND_TOTAL
} T_AI_RECORD_SEND;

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
void app_ai_record_handle_cmd_set(uint8_t app_idx, uint8_t cmd_path, uint8_t *cmd_ptr,
                                  uint16_t cmd_len, uint8_t *ack_pkt);
uint8_t app_ai_record_cmd_send(uint8_t send_cmd, uint32_t param, uint16_t length);

void app_ai_record_mmi_action(uint8_t action);

void app_ai_record_set_transport(uint8_t trans_mode, uint8_t app_idx);

/* @brief  app cmd init
*
* @param  void
* @return none
*/
void app_ai_record_init(void);


/** @} */ /* End of group APP_GLASS_CMD_Exported_Functions */
/** End of APP_GLASS_CMD
* @}
*/

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _APP_GLASS_CMD_H_ */

