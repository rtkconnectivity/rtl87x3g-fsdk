/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __SMARTCARD_DRIVER_H
#define __SMARTCARD_DRIVER_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>

/* Defines ------------------------------------------------------------------*/
#define ISO7816_IO_PIN              P0_3
#define ISO7816_CLK_PIN             P0_2
#define ISO7816_RST_PIN             P0_1
#define ISO7816_VCC_PIN             P0_0

#define ISO7816_RXAF_TRIGGER_LEVEL    5
// #define ISO7816_RX_TRIGGER_LEVEL    5

/* Globals ------------------------------------------------------------------*/
extern volatile uint8_t TX_Done_Flag;

/* Functions ------------------------------------------------------------------*/

void board_iso7816_init(void);
void driver_iso7816_init(void);

#ifdef __cplusplus
}
#endif

#endif /* __SMARTCARD_DRIVER_H */

