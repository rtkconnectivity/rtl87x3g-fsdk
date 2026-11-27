/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */
#include <string.h>
#include "rtl876x.h"
#include "rtl876x_bitfields.h"
#include "rtl876x_rcc.h"
#include "rtl876x_qdec.h"
#include "section.h"

/**
 * @brief Qdecoder DLPS restore register.
 */
typedef struct
{
    uint32_t qdec_reg[5];
} QDECStoreReg_Typedef;

typedef union
{
    uint32_t d32;
    struct
    {
        uint32_t initial_phase: 2;
        uint32_t manual_set_initial_phase: 1;
        uint32_t cnt_pause: 1;
        uint32_t debounce_cnt: 8;
        uint32_t debounce_en: 1;
        uint32_t cnt_scale: 1;
        uint32_t illegal_int_en: 1;
        uint32_t cnt_int_en: 1;
        const uint32_t reserved_1: 14;
            uint32_t fsm_en: 1;
            uint32_t axis_en: 1;
        } b;
    } QDEC_CR_TypeDef;

    /**
      * @brief Initializes the Qdecoder peripheral according to the specified
      *   parameters in the QDEC_InitStruct
      * @param  QDECx: selected Qdecoder peripheral.
      * @param  QDEC_InitStruct: pointer to a QDEC_InitStruct structure that
      *     contains the configuration information for the specified Qdecoder peripheral
      * @retval None
      */
    void QDEC_Init(QDEC_TypeDef *QDECx, QDEC_InitTypeDef *QDEC_InitStruct)
{
    assert_param(IS_QDEC_PERIPH(QDECx));

    uint16_t scanClockDIV;
    uint16_t scanClock;
    uint16_t debounceClockDIV;

    if (QDEC_InitStruct->ScanClockKHZ >= QDEC_SOURCE_CLOCK)
    {
        scanClock = QDEC_SOURCE_CLOCK;
        scanClockDIV = 0;
    }
    else
    {
        scanClockDIV = QDEC_SOURCE_CLOCK / QDEC_InitStruct->ScanClockKHZ - 1;
        if (scanClockDIV > 0xFFF)
        {
            scanClockDIV = 0xFFF;
            scanClock = QDEC_SOURCE_CLOCK / (scanClockDIV + 1);
        }
        else
        {
            scanClock = QDEC_InitStruct->ScanClockKHZ;
        }
    }

    if (QDEC_InitStruct->DebonceClockKHZ > scanClock)
    {
        debounceClockDIV = 0;
    }
    else
    {
        debounceClockDIV = scanClock / QDEC_InitStruct->DebonceClockKHZ - 1;
        if (debounceClockDIV > 0xF)
        {
            debounceClockDIV = 0xF;
        }
    }

    QDECx->REG_DIV = (scanClockDIV << 4) | (debounceClockDIV);

    /* QDEC configure */
    if (QDEC_InitStruct->axisConfigX == ENABLE)
    {
        QDEC_CR_TypeDef qdec_0x04 = {.d32 = QDECx->REG_CR_X};
        qdec_0x04.b.axis_en = 0x0;
        qdec_0x04.b.fsm_en = 0x1;
        QDECx->REG_CR_X = qdec_0x04.d32;
        qdec_0x04.d32 = QDECx->REG_CR_X;
        /* Set Manual Initial Phase*/
        if (QDEC_InitStruct->autoLoadInitPhase == ENABLE)
        {
            qdec_0x04.b.manual_set_initial_phase = 0x1;
            qdec_0x04.b.initial_phase = QDEC_InitStruct->initPhaseX;
            QDECx->REG_CR_X = qdec_0x04.d32;

            qdec_0x04.b.manual_set_initial_phase = 0x0;
            QDECx->REG_CR_X = qdec_0x04.d32;
        }
        else
        {
            qdec_0x04.b.manual_set_initial_phase = 0x0;
            QDECx->REG_CR_X = qdec_0x04.d32;
        }
        qdec_0x04.b.debounce_cnt = QDEC_InitStruct->debounceTimeX;
        qdec_0x04.b.cnt_scale = QDEC_InitStruct->counterScaleX;
        qdec_0x04.b.debounce_en = QDEC_InitStruct->debounceEnableX;
        qdec_0x04.b.cnt_pause = 0;
        QDECx->REG_CR_X = qdec_0x04.d32;
        QDECx->INT_CLR |= QDEC_CLR_ACC_CT_X;
    }
    if (QDEC_InitStruct->axisConfigY == ENABLE)
    {
        QDEC_CR_TypeDef qdec_0x0C = {.d32 = QDECx->REG_CR_Y};
        qdec_0x0C.b.axis_en = 0x0;
        qdec_0x0C.b.fsm_en = 0x1;
        QDECx->REG_CR_Y = qdec_0x0C.d32;
        qdec_0x0C.d32 = QDECx->REG_CR_Y;
        /* Set Manual Initial Phase*/
        if (QDEC_InitStruct->autoLoadInitPhase == ENABLE)
        {
            qdec_0x0C.b.manual_set_initial_phase = 0x1;
            qdec_0x0C.b.initial_phase = QDEC_InitStruct->initPhaseY;
            QDECx->REG_CR_Y = qdec_0x0C.d32;

            qdec_0x0C.b.manual_set_initial_phase = 0x0;
            QDECx->REG_CR_Y = qdec_0x0C.d32;
        }
        else
        {
            qdec_0x0C.b.manual_set_initial_phase = 0x0;
            QDECx->REG_CR_Y = qdec_0x0C.d32;
        }

        qdec_0x0C.b.debounce_cnt = QDEC_InitStruct->debounceTimeY;
        qdec_0x0C.b.cnt_scale = QDEC_InitStruct->counterScaleY;
        qdec_0x0C.b.debounce_en = QDEC_InitStruct->debounceEnableY;
        qdec_0x0C.b.cnt_pause = 0;
        QDECx->REG_CR_Y = qdec_0x0C.d32;
        QDECx->INT_CLR |= QDEC_CLR_ACC_CT_Y;
    }
    if (QDEC_InitStruct->axisConfigZ == ENABLE)
    {
        QDEC_CR_TypeDef qdec_0x14 = {.d32 = QDECx->REG_CR_Z};
        qdec_0x14.b.axis_en = 0x0;
        qdec_0x14.b.fsm_en = 0x1;
        QDECx->REG_CR_Z = qdec_0x14.d32;
        qdec_0x14.d32 = QDECx->REG_CR_Z;
        /* Set Manual Initial Phase*/
        if (QDEC_InitStruct->autoLoadInitPhase == ENABLE)
        {
            qdec_0x14.b.manual_set_initial_phase = 0x1;
            qdec_0x14.b.initial_phase = QDEC_InitStruct->initPhaseZ;
            QDECx->REG_CR_Z = qdec_0x14.d32;

            qdec_0x14.b.manual_set_initial_phase = 0x0;
            QDECx->REG_CR_Z = qdec_0x14.d32;
        }
        else
        {
            qdec_0x14.b.manual_set_initial_phase = 0x0;
            QDECx->REG_CR_Z = qdec_0x14.d32;
        }
        qdec_0x14.b.debounce_cnt = QDEC_InitStruct->debounceTimeZ;
        qdec_0x14.b.cnt_scale = QDEC_InitStruct->counterScaleZ;
        qdec_0x14.b.debounce_en = QDEC_InitStruct->debounceEnableZ;
        qdec_0x14.b.cnt_pause = 0;
        QDECx->REG_CR_Z = qdec_0x14.d32;
        QDECx->INT_CLR |= QDEC_CLR_ACC_CT_Z;
    }

    return;
}

/**
  * @brief  Deinitializes the Qdecoder peripheral registers to their default reset values(turn off Qdecoder clock).
  * @param  QDECx: selected Qdecoder peripheral.
  * @retval None
  */
void QDEC_DeInit(QDEC_TypeDef *QDECx)
{
    RCC_PeriphClockCmd(APBPeriph_QDEC, APBPeriph_QDEC_CLOCK, DISABLE);
}


/**
  * @brief  Fills each QDEC_InitStruct member with its default value.
  * @param  QDEC_InitStruct: pointer to an QDEC_InitStruct structure which will be initialized.
  * @retval None
  */
void QDEC_StructInit(QDEC_InitTypeDef *QDEC_InitStruct)
{
    QDEC_InitStruct->ScanClockKHZ         = 50; /*!< 50KHz */
    QDEC_InitStruct->DebonceClockKHZ     = 5;  /*!< 5KHz */

    QDEC_InitStruct->axisConfigX       = DISABLE;
    QDEC_InitStruct->debounceTimeX     = 5 * 5; /*!< 5ms */
    QDEC_InitStruct->counterScaleX     = counterScaleDisable;
    QDEC_InitStruct->debounceEnableX   = Debounce_Enable;
    QDEC_InitStruct->initPhaseX        = phaseMode0;

    QDEC_InitStruct->axisConfigY       = DISABLE;
    QDEC_InitStruct->debounceTimeY     = 5 * 5; /*!< 5ms */
    QDEC_InitStruct->counterScaleY     = counterScaleDisable;
    QDEC_InitStruct->debounceEnableY   = Debounce_Enable;
    QDEC_InitStruct->initPhaseY        = phaseMode0;

    QDEC_InitStruct->axisConfigZ       = DISABLE;
    QDEC_InitStruct->debounceTimeZ     = 5 * 5; /*!< 5ms */
    QDEC_InitStruct->counterScaleZ     = counterScaleDisable;
    QDEC_InitStruct->debounceEnableZ   = Debounce_Enable;
    QDEC_InitStruct->initPhaseZ        = phaseMode0;

    return;
}


/**
  * @brief  Enables or disables the specified Qdecoder interrupts.
  * @param  QDECx: selected Qdecoder peripheral.
  * @param  QDEC_IT: specifies the QDECODER interrupts sources to be enabled or disabled.
  *   This parameter can be one of the following values:
  *     @arg QDEC_X_INT_NEW_DATA:
  *     @arg QDEC_X_INT_ILLEAGE:
  *     @arg QDEC_Y_INT_NEW_DATA:
  *     @arg QDEC_Y_INT_ILLEAGE:
  *     @arg QDEC_Z_INT_NEW_DATA:
  *     @arg QDEC_Z_INT_ILLEAGE:
  * @param  NewState: new state of the specified QDECODER interrupts.
  *   This parameter can be: ENABLE or DISABLE.
  * @retval None
  */
void QDEC_INTConfig(QDEC_TypeDef *QDECx, uint32_t QDEC_IT, FunctionalState newState)
{
    /* Check the parameters */
    assert_param(IS_QDEC_PERIPH(QDECx));
    assert_param(IS_FUNCTIONAL_STATE(newState));
    assert_param(IS_QDEC_INT_CONFIG(QDEC_IT));

    if (newState == ENABLE)
    {
        /* Enable the selected QDECODER interrupts */
        if (QDEC_IT & QDEC_X_INT_NEW_DATA)
        {
            QDECx->REG_CR_X |= BIT15;
        }
        if (QDEC_IT & QDEC_Y_INT_NEW_DATA)
        {
            QDECx->REG_CR_Y |= BIT15;
        }
        if (QDEC_IT & QDEC_Z_INT_NEW_DATA)
        {
            QDECx->REG_CR_Z |= BIT15;
        }
        if (QDEC_IT & QDEC_X_INT_ILLEAGE)
        {
            QDECx->REG_CR_X |= BIT14;
        }
        if (QDEC_IT & QDEC_Y_INT_ILLEAGE)
        {
            QDECx->REG_CR_Y |= BIT14;
        }
        if (QDEC_IT & QDEC_Z_INT_ILLEAGE)
        {
            QDECx->REG_CR_Z |= BIT14;
        }
    }
    else
    {
        /* Disable the selected QDECODER interrupts */
        if (QDEC_IT & QDEC_X_INT_NEW_DATA)
        {
            QDECx->REG_CR_X &= ~BIT15;
        }
        if (QDEC_IT & QDEC_Y_INT_NEW_DATA)
        {
            QDECx->REG_CR_Y &= ~BIT15;
        }
        if (QDEC_IT & QDEC_Z_INT_NEW_DATA)
        {
            QDECx->REG_CR_Z &= ~BIT15;
        }
        if (QDEC_IT & QDEC_X_INT_ILLEAGE)
        {
            QDECx->REG_CR_X &= ~BIT14;
        }
        if (QDEC_IT & QDEC_Y_INT_ILLEAGE)
        {
            QDECx->REG_CR_Y &= ~BIT14;
        }
        if (QDEC_IT & QDEC_Z_INT_ILLEAGE)
        {
            QDECx->REG_CR_Z &= ~BIT14;
        }
    }

    return;
}

/**
  * @brief  Checks whether the specified Qdecoder flag is set or not.
  * @param  QDECx: selected Qdecoder peripheral.
  * @param  QDEC_FLAG: specifies the flag to check.
  *   This parameter can be one of the following values:
  *     @arg QDEC_FLAG_OVERFLOW_X:
  *     @arg QDEC_FLAG_OVERFLOW_Y:
  *     @arg QDEC_FLAG_OVERFLOW_Z:
  *     @arg QDEC_FLAG_UNDERFLOW_X:
  *     @arg QDEC_FLAG_UNDERFLOW_Y:
  *     @arg QDEC_FLAG_UNDERFLOW_Z:
  *     @arg QDEC_FLAG_AUTO_STATUS_X:
  *     @arg QDEC_FLAG_AUTO_STATUS_Y:
  *     @arg QDEC_FLAG_AUTO_STATUS_Z:
  *     @arg QDEC_FLAG_ILLEGAL_STATUS_X:
  *     @arg QDEC_FLAG_ILLEGAL_STATUS_Y:
  *     @arg QDEC_FLAG_ILLEGAL_STATUS_Z:
  *     @arg QDEC_FLAG_NEW_STATUS_X:
  *     @arg QDEC_FLAG_NEW_STATUS_Y:
  *     @arg QDEC_FLAG_NEW_STATUS_Z:
  * @retval The new state of QDEC_FLAG (SET or RESET).
  */
RAM_TEXT_SECTION FlagStatus QDEC_GetFlagState(QDEC_TypeDef *QDECx, uint32_t QDEC_FLAG)
{
    FlagStatus bitstatus = RESET;

    /* Check the parameters */
    assert_param(IS_QDEC_PERIPH(QDECx));
    assert_param(IS_QDEC_STATUS_FLAG(QDEC_FLAG));

    if (((QDEC_FLAG & 0x7) | (QDEC_FLAG & (0x7 << 12))))
    {
        if (QDECx->INT_SR & QDEC_FLAG)
        {
            bitstatus = SET;
        }
    }
    else if (QDEC_FLAG == QDEC_FLAG_OVERFLOW_X)
    {
        if (QDECx->REG_SR_X & (BIT18))
        {
            bitstatus = SET;
        }
    }
    else if (QDEC_FLAG == QDEC_FLAG_OVERFLOW_Y)
    {
        if (QDECx->REG_SR_Y & (BIT18))
        {
            bitstatus = SET;
        }
    }
    else if (QDEC_FLAG == QDEC_FLAG_OVERFLOW_Z)
    {
        if (QDECx->REG_SR_Z & (BIT18))
        {
            bitstatus = SET;
        }
    }
    else if (QDEC_FLAG == QDEC_FLAG_UNDERFLOW_X)
    {
        if (QDECx->REG_SR_X & (BIT19))
        {
            bitstatus = SET;
        }
    }
    else if (QDEC_FLAG == QDEC_FLAG_UNDERFLOW_Y)
    {
        if (QDECx->REG_SR_Y & (BIT19))
        {
            bitstatus = SET;
        }
    }
    else if (QDEC_FLAG == QDEC_FLAG_UNDERFLOW_Z)
    {
        if (QDECx->REG_SR_Z & (BIT19))
        {
            bitstatus = SET;
        }
    }

    return bitstatus;
}

/**
  * @brief  Enables or disables mask the specified Qdecoder axis interrupts.
  * @param  QDECx: selected Qdecoder peripheral.
  * @param  QDEC_AXIS: specifies the Qdecoder axis.
  *   This parameter can be one or logical OR of the following values:
  *     @arg QDEC_X_CT_INT_MASK: The qdecoder X axis.
  *     @arg QDEC_X_ILLEAGE_INT_MASK: The qdecoder Y axis.
  *     @arg QDEC_Y_CT_INT_MASK: The qdecoder Z axis.
  *     @arg QDEC_Y_ILLEAGE_INT_MASK: The qdecoder X axis.
  *     @arg QDEC_Z_CNT_INT_MASK: The qdecoder Y axis.
  *     @arg QDEC_AXIS_ILLEAGE_Z: The qdecoder Z axis.
  * @param  NewState: new state of the specified Qdecoder interrupts mask.
  *   This parameter can be: ENABLE or DISABLE.
  * @retval None
  */
RAM_TEXT_SECTION void QDEC_INTMask(QDEC_TypeDef *QDECx, uint32_t QDEC_AXIS,
                                   FunctionalState newState)
{
    /* Check the parameters */
    assert_param(IS_QDEC_PERIPH(QDECx));
    assert_param(IS_QDEC_INT_MASK_CONFIG(QDEC_AXIS));
    assert_param(IS_FUNCTIONAL_STATE(newState));

    if (newState == ENABLE)
    {
        /* mask the selected QDEC interrupts */
        QDECx->INT_MASK |= (QDEC_AXIS);
    }
    else
    {
        /* unmask the selected QDEC interrupts */
        QDEC->INT_MASK &= (~(QDEC_AXIS));
    }

    return;
}

/**
  * @brief  Get Qdecoder Axis(x/y/z) direction.
  * @param  QDECx: selected Qdecoder peripheral.
  * @param  QDEC_AXIS: specifies the Qdecoder axis.
  *   This parameter can be one of the following values:
  *     @arg QDEC_AXIS_X: The qdecoder X axis.
  *     @arg QDEC_AXIS_Y: The qdecoder Y axis.
  *     @arg QDEC_AXIS_Z: The qdecoder Z axis.
  * @param  newState
  *   This parameter can be one of the following values:
  *     @arg ENABLE: Pause.
  *     @arg DISABLE: Resume.
  * @retval The count of the axis.
  */
void QDEC_Cmd(QDEC_TypeDef *QDECx, uint32_t QDEC_AXIS,
              FunctionalState newState)
{
    /* Check the parameters */
    assert_param(IS_QDEC_PERIPH(QDECx));
    assert_param(IS_QDEC_AXIS_DIR(QDEC_AXIS));

    if (newState == ENABLE)
    {
        *((volatile uint32_t *)(&QDECx->REG_CR_X) + QDEC_AXIS / 2) |= (BIT31);
    }
    else
    {
        *((volatile uint32_t *)(&QDECx->REG_CR_X) + QDEC_AXIS / 2) &= ~(BIT31);
    }
}

uint32_t QDEC_GetDLPSBufferLen(void)
{
    return sizeof(QDECStoreReg_Typedef);
}

/**
  * @brief  QDEC enter dlps callback function(Save QDEC register values when system enter DLPS)
  * @param  None
  * @retval None
  */
void QDEC_DLPSEnter(void *peri_reg, void *p_store_buf)
{
    QDECStoreReg_Typedef *store_buf = (QDECStoreReg_Typedef *)p_store_buf;
    QDEC_TypeDef *QDECx = (QDEC_TypeDef *)peri_reg;

    store_buf->qdec_reg[0] = QDECx->REG_DIV;
    store_buf->qdec_reg[1] = QDECx->REG_CR_X;
    store_buf->qdec_reg[2] = QDECx->REG_CR_Y;
    store_buf->qdec_reg[3] = QDECx->REG_CR_Z;
    store_buf->qdec_reg[4] = QDECx->INT_MASK;

    return;
}

/**
  * @brief  QDEC exit dlps callback function(Resume QDEC register values when system exit DLPS)
  * @param  None
  * @retval None
  */
void QDEC_DLPSExit(void *peri_reg, void *p_store_buf)
{
    QDECStoreReg_Typedef *store_buf = (QDECStoreReg_Typedef *)p_store_buf;
    QDEC_TypeDef *QDECx = (QDEC_TypeDef *)peri_reg;

    //clear flags
    QDECx->REG_DIV  = store_buf->qdec_reg[0];
    QDECx->REG_CR_X = store_buf->qdec_reg[1];
    QDECx->REG_CR_Y = store_buf->qdec_reg[2];
    QDECx->REG_CR_Z = store_buf->qdec_reg[3];
    QDECx->INT_MASK = store_buf->qdec_reg[4];

    return;
}

