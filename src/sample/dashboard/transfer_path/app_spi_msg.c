/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if (F_APP_SPI_ROLE_MASTER || F_APP_SPI_ROLE_SLAVE)
#include "app_spi_msg.h"
#include "app_spi_api.h"

bool app_spi_msg_send(IO_SPI_MSG_TYPE subtype, void *param_buf)
{
    T_IO_MSG msg;

    msg.type = IO_MSG_TYPE_AUDIO_TRANS_SPI;
    msg.subtype = subtype;
    msg.u.buf = param_buf;

    return app_io_msg_send(&msg);
}

void app_spi_msg_handle(T_IO_MSG io_msg)
{
    IO_SPI_MSG_TYPE sub_type = (IO_SPI_MSG_TYPE)io_msg.subtype;

    switch (sub_type)
    {
    case IO_SPI_MASTER_DATA_IN:
        {
#if F_APP_SPI_ROLE_MASTER
            app_spi_master_cmd_set_parser();
#endif
        }
        break;

    case IO_SPI_SLAVE_DATA_IN:
        {
#if F_APP_SPI_ROLE_SLAVE
            app_spi_slave_cmd_set_parser();
#endif
        }
        break;

    default:
        break;
    }
}

#endif
