/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

/*============================================================================*
 *               Define to prevent recursive inclusion
 *============================================================================*/
#ifndef __MEM_CONFIG__
#define __MEM_CONFIG__

#ifdef __cplusplus
extern "C" {
#endif

#include "../../../../../inc/rtl87x3g/platform/address_map.h"


#define PSRAM_TEXT_SECTION __attribute__((section(".psram.text")))
#define PSRAM_DATA_SECTION __attribute__((section(".psram.data")))
#define PSRAM_BSS_SECTION __attribute__((section(".psram.bss")))

/** @defgroup MEM_CONFIG Memory Configure
  * @brief Memory configuration for user application
  * @{
  */
#define ITCM_ADDR        0xB8000
#define ITCM_SIZE        (128*1024)
#define DATA_SRAM0_ADDR  DATA_SRAM0_BASE
#define DATA_SRAM0_SIZE  (160*1024)
#define DATA_RAM_SIZE    DATA_SRAM0_SIZE
#define DSP_SHM_ADDR     DATA_SRAM1_BASE
#define DSP_SHM_SIZE     (448 * 1024)

#define CODE_RAM_SIZE    ITCM_SIZE

/*============================================================================*
 *                        Constants
 *============================================================================*/
/** @defgroup MEM_CONFIG_Exported_Constant Memory Configure Exported Constants
  * @{
  */
/* --------------------CONFIG BY USER------------------------- */

/** @brief  following is for application define
    @note  SUM OF APP_GLOBAL_SIZE PLUS HEAP_DATA_OFF_SIZE SHOULD BE SMALLER THAN DTCM1_SIZE.
    APP_RAM_TEXT_SIZE SHOULD BE SMALLER THAN (ITCM1_END_ADDR - APP_RAM_TEXT_ADDR).
    */
#if F_APP_BT_AUDIO_RECEIVER_DEMO_SUPPORT
#define APP_RAM_TEXT_SIZE           (10*1024)
#elif (F_APP_CHARGE_CASE_DEMO_SUPPORT || F_APP_AI_RECORD_PEN_DEMO_SUPPORT)
#define APP_RAM_TEXT_SIZE           (13*1024)
#else
#define APP_RAM_TEXT_SIZE           (11*1024)
#endif
#define APP_GLOBAL_SIZE             (90*1024)
#define HEAP_DATA_OFF_SIZE          (65 * 1024)

/* --------------------CONFIG BY USER -------------------------*/

/* --------------------The following macros should not be modified!------------------------- */

#define DATA_SIZE_FOR_RANDOM_SEED   16

/** @brief  data ram layout */
#define HEAP_DATA_ON_SIZE           (DATA_RAM_SIZE - APP_GLOBAL_SIZE - HEAP_DATA_OFF_SIZE)


#define APP_GLOBAL_ADDR             DATA_SRAM0_ADDR
#define HEAP_DATA_ON_ADDR           (APP_GLOBAL_ADDR + APP_GLOBAL_SIZE)
#define HEAP_DATA_OFF_ADDR          (HEAP_DATA_ON_ADDR + HEAP_DATA_ON_SIZE)

/* Instruction RAM(CM33_RAM):    Patch used only
example:
    1) platform ext           320 bytes
    2) syspatch               (14K-320) bytes
    3) lowerstack ext         256 bytes
    4) stackpatch             (20K-256) bytes
    5) app                    8K bytes
    6) HEAP_CM33_RAM          86k bytes
*/

#define MPLOADER_RAM_PATCH_START_ADDR   ITCM_ADDR
#define PLATFORM_EXT_RAM_START_ADDR     ITCM_ADDR
#define PLATFORM_EXT_IMAGE_RAM_SIZE     (320)  /*aligned by 16 bytes*/
#define TOTAL_SYS_PATCH_RAM_SIZE        (14*1024)
#define SYS_PATCH_RAM_START_ADDR        (PLATFORM_EXT_RAM_START_ADDR + PLATFORM_EXT_IMAGE_RAM_SIZE)
#define SYS_PATCH_RAM_SIZE              (TOTAL_SYS_PATCH_RAM_SIZE - PLATFORM_EXT_IMAGE_RAM_SIZE)
#define STACK_EXT_RAM_START_ADDR        (SYS_PATCH_RAM_START_ADDR + SYS_PATCH_RAM_SIZE)
#define STACK_EXT_IMAGE_RAM_SIZE        (256)  /*aligned by 16 bytes*/
#define TOTAL_STACK_PATCH_RAM_SIZE      (20*1024)
#define STACK_PATCH_RAM_START_ADDR      (STACK_EXT_RAM_START_ADDR + STACK_EXT_IMAGE_RAM_SIZE)
#define STACK_PATCH_RAM_SIZE            (TOTAL_STACK_PATCH_RAM_SIZE - STACK_EXT_IMAGE_RAM_SIZE)
#define APP_RAM_TEXT_ADDR               (STACK_PATCH_RAM_START_ADDR + STACK_PATCH_RAM_SIZE)
#define HEAP_ITCM_ADDR                  (APP_RAM_TEXT_ADDR + APP_RAM_TEXT_SIZE)

#define BOOT_PATCH0_RAM_START_ADDR      (HEAP_ITCM_ADDR)
#define BOOT_PATCH_RAM_SIZE             (BOOTPATCH_NAND_DEFAULT_SIZE)
#define BOOT_PATCH1_RAM_START_ADDR      (BOOT_PATCH0_RAM_START_ADDR + BOOT_PATCH_RAM_SIZE)

/** @brief  boundary check */

#if(( APP_GLOBAL_SIZE + HEAP_DATA_OFF_SIZE) > DATA_RAM_SIZE)
#error " SUM OF APP_GLOBAL_SIZE PLUSHEAP_DATA_OFF_SIZE SHOULD BE SMALLER THAN DTCM1_SIZE"
#endif

#if(( APP_RAM_TEXT_SIZE) > (PLATFORM_EXT_RAM_START_ADDR + CODE_RAM_SIZE - APP_RAM_TEXT_ADDR))
#error "APP_RAM_TEXT_SIZE SHOULD BE SMALLER THAN (ITCM1_END_ADDR - APP_RAM_TEXT_ADDR)"
#endif
/** @} */ /* End of group MEM_CONFIG_Exported_Constents */

#define DSP_SHM_GLOBAL_ADDR    DSP_SHM_ADDR
#define DSP_SHM_TOTAl_SIZE     80 * 1024
#if F_APP_CHARGE_CASE_DEMO_SUPPORT
#define DSP_SHM_GLOBAL_SIZE    80 * 1024
#else
#define DSP_SHM_GLOBAL_SIZE    10 * 1024
#endif
#define DSP_SHM_HEAP_ADDR      DSP_SHM_GLOBAL_ADDR + DSP_SHM_GLOBAL_SIZE
#define DSP_SHM_HEAP_SIZE      (DSP_SHM_TOTAl_SIZE - DSP_SHM_GLOBAL_SIZE)


//PSRAM config
#define PSRAM_START_ADDR  0x4000000
#define PSRAM_TOTAL_SIZE  0x400000

#define PSRAM_DATA_ADDR   PSRAM_START_ADDR
#define PSRAM_DATA_SIZE   0x100000

#define PSRAM_BSS_ADDR    (PSRAM_DATA_ADDR +  PSRAM_DATA_SIZE)
#define PSRAM_BSS_SIZE    0x100000

#define PSRAM_TEXT_ADDR   (PSRAM_BSS_ADDR +  PSRAM_BSS_SIZE)
#define PSRAM_TEXT_SIZE   0x100000

#define PSRAM_HEAP_ADDR   (PSRAM_TEXT_ADDR +  PSRAM_TEXT_SIZE)
#define PSRAM_HEAP_SIZE   0x100000

#if((PSRAM_DATA_SIZE + PSRAM_BSS_SIZE + PSRAM_TEXT_SIZE + PSRAM_HEAP_SIZE) > PSRAM_TOTAL_SIZE)
#error "APP_RAM_TEXT_SIZE SHOULD BE SMALLER THAN (ITCM1_END_ADDR - APP_RAM_TEXT_ADDR)"
#endif

#ifdef __cplusplus
}
#endif


/** @} */ /* End of group MEM_CONFIG */

#endif

