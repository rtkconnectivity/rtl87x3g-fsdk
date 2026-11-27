/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

/*============================================================================*
 *                              Header Files
 *============================================================================*/
#include <string.h>
#include "dma_channel.h"
#include "pin_def.h"
#include "hal_i2c.h"
#include "trace.h"

/** @defgroup  I2C_MW_WRITE_BYTES_DEMO  I2C MASTER WRITE BYTES DEMO
    * @brief  I2C master write bytes implementation demo code
    * @{
    */

/*============================================================================*
 *                              Macros
 *============================================================================*/
#define PIN_I2C1_SCL                P0_2
#define PIN_I2C1_SDA                P0_3
#define I2C_ID                      HAL_I2C_ID_0

#define ADDR              0x50

static uint8_t i2c_tx_dma_ch_num = 0xa5;

static void i2c_tx_dma_callback(T_I2C_ID i2d_id, T_HAL_I2C_EVENT event)
{
    IO_PRINT_INFO2("i2c_tx_dma_callback: i2d_id %d event %d", i2d_id, event);
}

/**
  * @brief  Initialize I2C peripheral.
  * @param   No parameter.
  * @return  void
  */
static void driver_i2c_init(void)
{
    T_I2C_MASTER_CONFIG i2c_config;
    T_I2C_STATUS ret;

    hal_i2c_init_pin(I2C_ID, PIN_I2C1_SCL, PIN_I2C1_SDA);

    i2c_config.addr_mode = I2C_ADDR_MODE_7_BITS;
    i2c_config.i2c_speed = 100000;
    i2c_config.lock_type = I2C_LOCK_DISABLE;
    i2c_config.target_slave_addr = ADDR;
    hal_i2c_init_master_mode(I2C_ID, &i2c_config);

    if (!GDMA_channel_request(&i2c_tx_dma_ch_num, NULL, false))
    {
        IO_PRINT_ERROR0("i2c_mw_write_bytes_demo: request dma channel failed");
        return;
    }

    ret = hal_i2c_enable_tx_dma_mode(I2C_ID, i2c_tx_dma_ch_num, i2c_tx_dma_callback);

    if (ret != I2C_STATUS_OK)
    {
        IO_PRINT_ERROR1("i2c_mw_write_bytes_demo: enable tx dma failed %d", ret);
    }
}

/**
  * @brief  demo code of operation about I2C.
  * @param   No parameter.
  * @return  void
  */
void i2c_mw_write_bytes_demo(void)
{
    uint8_t I2C_WriteBuf[16] = {0xaa, 0xbb, 0x66, 0x68, 0x77, 0x88};
    uint8_t I2C_WriteBufDMA[16] = {0xaa, 0xbb, 0x66, 0x68, 0x77, 0x88};

    driver_i2c_init();

    T_I2C_STATUS ret;

    /* Use polling mode to write */
    ret = hal_i2c_master_write(I2C_ID, ADDR, I2C_WriteBuf, 6);

    if (ret != I2C_STATUS_OK)
    {
        IO_PRINT_ERROR1("i2c_mw_write_bytes_demo: Polling mode send failed %d", ret);
    }

    /* Use dma mode to write */
    ret = hal_i2c_master_write_bytes_by_dma(I2C_ID, ADDR, I2C_WriteBufDMA, 6);

    if (ret != I2C_STATUS_OK)
    {
        IO_PRINT_ERROR1("i2c_mw_write_bytes_demo: DMA mode send failed %d", ret);
    }
}
/** @} */ /* End of group I2C_MW_DEMO */

