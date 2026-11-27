/**
 * @copyright Copyright (C) 2023 Realtek Semiconductor Corporation.
 *
 * @file core_capacity.h
 * @version 1.0
 * @brief
 *
 * @note:
 */

#ifndef __CORE_CAPACITY__
#define __CORE_CAPACITY__
#include <stdint.h>
#include "dwc_otg_core_if.h"

int core_capacity_init(dwc_otg_core_if_t *core_if);
void core_capacity_speed_set(uint8_t speed);
#endif
