/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

/*============================================================================*
 *                      Define to prevent recursive inclusion
 *============================================================================*/
#ifndef SECTION_H
#define SECTION_H


/** @defgroup SECTION
  * @brief memory section definition for user application.
  * @{
  */

/*============================================================================*
 *                              Macro
*============================================================================*/
/** @defgroup SECTION_Exported_Macros Section Exported Macros
    * @{
    */
#define FLASH_HEADER     __attribute__((section(".flash.header")))     __attribute__((used))
#define FLASH_HEADER_EXT __attribute__((section(".flash.header_ext"))) __attribute__((used))
#define RAM_TEXT_SECTION __attribute__((section(".ram_text")))
#define SHM_DATA_SECTION __attribute__((section(".shm.data"))) __attribute__((used))
/* Alias used by the RTL8773G LVGL PPE backend. Token-identical to the board
 * mem_config.h definition so the later redefinition does not warn. */
#ifndef DSP_RAM_DATA_SECTION
#define DSP_RAM_DATA_SECTION __attribute__((section(".shm.data"))) __attribute__((used))
#endif
#define SHM_TEXT_SECTION __attribute__((section(".shm.text")))
#define ISR_TEXT_SECTION __attribute__((section(".isr.text"))) /*not very urgent isr*/
#define BUFFER_RAM_DATA_SECTION __attribute__((section(".buffer_ram_data")))

/** @} */
/** @} */ /* End of group SECTION */



#endif // SECTION_H
