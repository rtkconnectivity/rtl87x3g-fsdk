/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

/*============================================================================*
 *                              Header Files
 *============================================================================*/
#include "rtl876x_pinmux.h"
#include "rtl876x_lppwm.h"

/** @defgroup  LPPWM_DEMO  LPPWM DEMO
    * @brief
    * @{
    */

/*============================================================================*
 *                              Macros
 *============================================================================*/
/** @defgroup LPPWM_Demo_Exported_Macros LPPWM Demo Exported Macros
  * @brief
  * @{
  */

#define LPPWM_OUT_PIN            P2_2
#define LPPWM_LOW_LEVEL_CNT      64    //LOW LEVEL count ,count frequnce is 32KHz
#define LPPWM_HIGH_LEVEL_CNT     64    //High LEVEL count ,count frequnce is 32KHz

/** @} */ /* End of group LPPWM_Demo_Exported_Macros */

/*============================================================================*
 *                              Functions
 *============================================================================*/
/** @defgroup LPPWM_Demo_Exported_Functions LPPWM Demo Exported Functions
  * @brief
  * @{
  */

/**
  * @brief  initialization of pinmux settings and pad settings.
  * @param   No parameter.
  * @return  void
  */
static void board_lppwm_init(void)
{
    Pad_Config(LPPWM_OUT_PIN, PAD_SW_MODE, PAD_IS_PWRON, PAD_PULL_NONE, PAD_OUT_DISABLE, PAD_OUT_LOW);
    Pad_FunctionConfig(LPPWM_OUT_PIN, LP_PWM);
}

/**
  * @brief  Initialize LPPWM peripheral.
  * @param   No parameter.
  * @return  void
  */
static void driver_lppwm_init(void)
{
    LPPWM_Reset(LPPWM);

    LPPWM_InitTypeDef LPPWM_InitStruct;
    LPPWM_StructInit(&LPPWM_InitStruct);

    LPPWM_InitStruct.LPPWM_Polarity = LPPWM_POLARITY_NORMAL;
    LPPWM_InitStruct.LPPWM_PeriodHigh = LPPWM_HIGH_LEVEL_CNT;
    LPPWM_InitStruct.LPPWM_PeriodLow = LPPWM_LOW_LEVEL_CNT;
    LPPWM_Init(LPPWM, &LPPWM_InitStruct);

    LPPWM_Cmd(LPPWM, ENABLE);
}

/**
  * @brief  demo code of operation about LPPWM.
  * @param   No parameter.
  * @return  void
  */
void lppwm_demo(void)
{
    /* Configure PAD firstly! */
    board_lppwm_init();

    /* Initialize LPPWM peripheral */
    driver_lppwm_init();
}

/** @} */ /* End of group LPPWM_Demo_Exported_Functions */
/** @} */ /* End of group LPPWM_DEMO */
