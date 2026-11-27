/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _IMAGE_EXT_HEADER_H_
#define _IMAGE_EXT_HEADER_H_
#include <stdbool.h>    //for bool
#include <stdint.h>   //for uint* type
/** @addtogroup  FLASH_DEVICE    Flash Device
    * @{
    */
/*============================================================================*
  *                                   Constants
  *============================================================================*/

typedef void (*APP_PRE_INIT)(void);

typedef union
{
    struct
    {
        APP_PRE_INIT app_pre_init;
    } app_ext_info;
    struct
    {
        uint8_t comiple_stamp[16];
    } upper_ext_info;
} T_EXTRA_INFO_FORMAT;


#endif // _IMAGE_EXT_HEADER_H_
