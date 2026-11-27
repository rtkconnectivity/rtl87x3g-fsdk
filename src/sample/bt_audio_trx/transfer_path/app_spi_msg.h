/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef APP_TRANSFER_PATH_MSG_H
#define APP_TRANSFER_PATH_MSG_H

#include <stdbool.h>
#include "app_io_msg.h"
#include "os_msg.h"

typedef enum
{
    IO_SPI_MASTER_DATA_IN,
    IO_SPI_SLAVE_DATA_IN,
} IO_SPI_MSG_TYPE;

bool app_spi_msg_send(IO_SPI_MSG_TYPE subtype, void *param_buf);
void app_spi_msg_handle(T_IO_MSG io_msg);

#endif
