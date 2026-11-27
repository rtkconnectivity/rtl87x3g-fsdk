/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

/*============================================================================*
 *                              Header Files
 *============================================================================*/
#include "pin_def.h"
#include "hal_i2c.h"
#include "trace.h"

/** @defgroup  I2C_REPEAT_READ_DEMO  I2C REPEAT READ DEMO
    * @brief  I2C Repeat read data implementation demo code
    * @{
    */

/*============================================================================*
 *                              Macros
 *============================================================================*/
#define PIN_I2C1_SCL                P0_0
#define PIN_I2C1_SDA                P0_1
#define I2C_ID                      HAL_I2C_ID_1

#define ADDR              0x08

/*============================================================================*
 *                              Functions
 *============================================================================*/

/**
  * @brief  Initialize ADC peripheral.
  * @param   No parameter.
  * @return  void
  */
static void driver_i2c_init(void)
{
    T_I2C_MASTER_CONFIG i2c_config;

    hal_i2c_init_pin(I2C_ID, PIN_I2C1_SCL, PIN_I2C1_SDA);

    i2c_config.addr_mode = I2C_ADDR_MODE_7_BITS;
    i2c_config.i2c_speed = 400000;
    i2c_config.lock_type = I2C_LOCK_DISABLE;
    i2c_config.target_slave_addr = ADDR;
    hal_i2c_init_master_mode(I2C_ID, &i2c_config);
}

/**
  * @brief  demo code of operation about I2C.
  * @param   No parameter.
  * @return  void
  */
void i2c_polling_demo(void)
{
    uint8_t I2C_WriteBuf[16] = {0xaa, 0xbb, 0x66, 0x68, 0x77, 0x88};
    uint8_t I2C_ReadBuf[16] = {0, 0, 0, 0};

    driver_i2c_init();

    T_I2C_STATUS ret = hal_i2c_master_write_to_read(I2C_ID, ADDR, I2C_WriteBuf, 2, I2C_ReadBuf, 4);

    if (ret != I2C_STATUS_OK)
    {
        IO_PRINT_ERROR1("i2c_polling_demo: i2c write to read failed %d", ret);
    }
    else
    {
        for (uint8_t i = 0; i < 4; i++)
        {
            IO_PRINT_INFO2("i2c_polling_demo: readbuf i %d buf 0x%x", i, I2C_ReadBuf[i]);
        }
    }
}
/** @} */ /* End of group I2C_REPEAT_READ_DEMO */
