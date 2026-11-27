/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef __GDMA_CHANNEL_MANAGER_H
#define __GDMA_CHANNEL_MANAGER_H



#ifdef __cplusplus
extern "C" {
#endif
/* Includes ------------------------------------------------------------------*/
#include "rtl876x.h"
#include "vector_table.h"
#include <stdbool.h>
/** @addtogroup 87x3g_PLATFORM_GDMA DMA Channel
  * @brief DMA channel driver module.
  * @{
  */

/*============================================================================*
 *                         Types
 *============================================================================*/
/** @defgroup 87x3g_PLATFORM_GDMA_Exported_Types DMA Channel Exported Types
  * @{
  */
/**
  * @brief  DMA channel LR info.
  */
typedef struct
{
    uint32_t lr;    //!< Record the function address that successfully applied for a DMA channel.
} GDMA_ChInfoTypeDef;

/** End of Group 87x3g_PLATFORM_GDMA_Exported_Types
  * @}
  */

/*============================================================================*
 *                         Constants
 *============================================================================*/
/** @defgroup 87x3g_PLATFORM_GDMA_Exported_Constants DMA Channel Exported Constants
  * @{
  */

#define DMA_CHANNEL_DSP_RESERVED (BIT2|BIT3|BIT4|BIT5) //!< Indicates the default dma channel for dsp. APP do not modify it.
#define DMA_CHANNEL_LOG_RESERVED (BIT8) //!< Indicates the default dma channel for log. APP do not modify it.

#define DMA_CH_IRQ(ChNum) ((IRQn_Type)((ChNum >= 9) ? ((ChNum >= 12) ? (GDMA0_Channel12_IRQn + ChNum - 12) : (GDMA0_Channel9_IRQn + ChNum - 9)) : (GDMA0_Channel0_IRQn + ChNum))) //!< DMA channel IRQ.
#define DMA_MAX_VECTORN   IRQn_TO_VECTORn(GDMA0_Channel15_IRQn)   //!< DMA channel max vector.
#define DMA_CH_VECTOR(ChNum)   IRQn_TO_VECTORn((ChNum >= 9) ? ((ChNum >= 12) ? (GDMA0_Channel12_IRQn + ChNum - 12) : (GDMA0_Channel9_IRQn + ChNum - 9)) : (GDMA0_Channel0_IRQn + ChNum))  //!< DMA channel vector.
#define DMA_VECTOR_TO_CH_NUM(vector) (dma_get_channel_number_by_vetorn(vector)) //!< DMA channel vector to DMA channell number.
#define GDMA_TOTAL_CH_COUNT (16)  //!< DMA channell number.

/** End of Group 87x3g_PLATFORM_GDMA_Exported_Constants
  * @}
  */

/*============================================================================*
 *                         Functions
 *============================================================================*/
/** @defgroup 87x3g_PLATFORM_GDMA_Exported_Functions DMA Channel Exported Functions
  * @{
  */

/**
  * @brief  Request an unused DMA channel.
  * @param  ch: Requested channel number. If there's no unused channel, ch is set to 0xa5.
  * @param  isr: Requested channel's isr. If isr is NULL, ignore ram vector table update.
  * @param  is_hp_ch: 1: request high performance channel, 0: normal DMA channel.
  * @retval   true  Status successful.
  * @retval   false Status fail.
  */
extern bool (*GDMA_channel_request)(uint8_t *ch, void *isr, bool is_hp_ch);

/**
  * @brief  Release an used DMA channel.
  * @param  ch: Released channel number.
  */
void GDMA_channel_release(uint8_t ch);

/**
  * @brief  Get assigned DMA channel mask.
  * @return Mask of assigned DMA channel.
  */
uint16_t GDMA_channel_get_active_mask(void);

/**
  * @brief  Config mandatory allocation dma channel.
  * @param  dma_fixed_mask: Mask of assigned DMA channel.
  */
void dma_channel_cfg(uint16_t dma_fixed_mask);

/**
  * @brief  Config mandatory DSP allocation DMA channel.
  * @param  dsp_dma_channel_mask: Mask of assigned DSP DMA channel.
  * @note   Rom default set DSP DMA channel 2\3\4\5, use it will
              reconfig DSP fixed channel, unused DMA channel will release.
  */
void dma_dsp_channel_set(uint32_t dsp_dma_channel_mask);

/**
  * @brief  Config mandatory MCU allocation DMA channel.
  * @param  fixed_channel_mask: Mask of assigned DMA channel.
  * @note   Could called repeatedly.
  * @return Refer to errno.h.
  */
int32_t dma_fixed_channel_set(uint32_t fixed_channel_mask);

/**
  * @brief  Get gdma channel number by vector number.
  * @param  v_num: Vector number.
  * @retval 0xff: wrong vector number.
  * @retval num: gdma channel number.
  */
uint8_t dma_get_channel_number_by_vetorn(uint32_t v_num);

#ifdef __cplusplus
}
#endif

#endif /*__GDMA_CHANNEL_MANAGER_H*/

/** @} */ /* End of group 87x3g_PLATFORM_GDMA_Exported_Functions */
/** @} */ /* End of group 87x3g_PLATFORM_GDMA */
