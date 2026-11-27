/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

/*============================================================================*
 *                              Header Files
 *============================================================================*/
#include "sw_keyscan.h"
#include "pin_def.h"
#include "trace.h"
#include "io_dlps.h"
#include "pm.h"

/** @defgroup  SW_KEYSCAN_DEMO_KEYSCAN  SW KEYSCAN DEMO
    * @brief  Software keyscan implementation demo code
    * @{
    */

/*============================================================================*
 *                              Macros
 *============================================================================*/
/** @defgroup SW_Keyscan_Demo_Exported_Macros SW Keyscan Demo Exported Macros
  * @brief
  * @{
  */

#define KEYSCAN_ROW_SIZE                4
#define KEYSCAN_COLUMN_SIZE             4

static uint8_t keyscan_row_pin[KEYSCAN_ROW_SIZE] = {P2_2, P2_3, P2_4, P2_5};
static uint8_t keyscan_column_pin[KEYSCAN_COLUMN_SIZE] = {P0_0, P0_1, P0_2, P0_3};

/** @} */ /* End of group SW_Keyscan_Demo_Exported_Macros */

/*============================================================================*
 *                              Functions
 *============================================================================*/
/** @defgroup SW_Keyscan_Demo_Exported_Functions SW Keyscan Demo Exported Functions
  * @brief
  * @{
  */

/**
  * @brief  Keyscan release callback function.
  * @param   No parameter.
  * @return  void
  */
static void sw_keyscan_release_cb(void)
{
    IO_PRINT_INFO0("sw_keyscan_release_cb: All key release");
}

/**
  * @brief  Keyscan scan end callback function.
  * @param   keyscan_data: keyscan data.
  * @return  void
  */
static void sw_keyscan_scan_end_cb(T_KEYSCAN_DATA keyscan_data)
{
    for (uint16_t i = 0; i < keyscan_data.length; i++)
    {
        IO_PRINT_INFO4("key_data[%d] 0x%x, row at %d, column at %d", i, keyscan_data.key_data[i],
                       (uint8_t)(keyscan_data.key_data[i] >> 8), (uint8_t)(keyscan_data.key_data[i]));
    }
}

static void power_keyscan_init(void)
{
    io_dlps_register();

    /*set btmac to dsm mode*/
    bt_power_mode_set(BTPOWER_DEEP_SLEEP);
    /*set platfrom as dlps mode*/
    power_mode_set(POWER_DLPS_MODE);
}

/**
  * @brief  demo code of operation about software keyscan.
  * @param   No parameter.
  * @return  void
  */
void sw_keyscan_demo(void)
{
    T_KEYSCAN_INIT_PARA keyscan_init_para;
    keyscan_init_para.row_size = KEYSCAN_ROW_SIZE;
    keyscan_init_para.column_size = KEYSCAN_COLUMN_SIZE;
    keyscan_init_para.keyscan_row_pins = keyscan_row_pin;
    keyscan_init_para.keyscan_column_pins = keyscan_column_pin;
    keyscan_init_para.keyscan_scan_end_cb = sw_keyscan_scan_end_cb;
    keyscan_init_para.keyscan_release_cb = sw_keyscan_release_cb;

    sw_keyscan_init(&keyscan_init_para);

    sw_keyscan_filter_data_config(0x101, true);
    sw_keyscan_filter_data_config(0x0, true);

    power_keyscan_init();
}

/** @} */ /* End of group SW_Keyscan_Demo_Exported_Functions */
/** @} */ /* End of group SW_KEYSCAN_DEMO_KEYSCAN */

