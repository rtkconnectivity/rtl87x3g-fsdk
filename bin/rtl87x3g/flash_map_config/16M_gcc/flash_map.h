/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef _FLASH_MAP_H_
#define _FLASH_MAP_H_

#define IMG_HDR_SIZE                    0x00000400  //Changable, default 4K, modify in eFuse if needed

#define CFG_FILE_PAYLOAD_LEN            0x00001000  //Fixed


/* ========== High Level Flash Layout Configuration ========== */
#define EQ_FITTING_ADDR                 0x02000000
#define EQ_FITTING_SIZE                 0x00000400  //1K Bytes
#define RSV_ADDR                        0x02000400
#define RSV_SIZE                        0x00001C00  //7K Bytes
#define OEM_CFG_ADDR                    0x02002000
#define OEM_CFG_SIZE                    0x00001400  //5K Bytes
#define BOOT_PATCH0_ADDR                0x02004000
#define BOOT_PATCH0_SIZE                0x00003000  //12K Bytes
#define BOOT_PATCH1_ADDR                0x02007000
#define BOOT_PATCH1_SIZE                0x00003000  //12K Bytes
#define PLATFORM_EXT_ADDR               0x0200A000
#define PLATFORM_EXT_SIZE               0x00005000  //20K Bytes
#define LOWERSTACK_EXT_ADDR             0x0200F000
#define LOWERSTACK_EXT_SIZE             0x00007000  //28K Bytes
#define UPPERSTACK_ADDR                 0x02016000
#define UPPERSTACK_SIZE                 0x0003F000  //252K Bytes
#define OTA_BANK0_ADDR                  0x02055000
#define OTA_BANK0_SIZE                  0x00254400  //2385K Bytes
#define OTA_BANK1_ADDR                  0x022A9400
#define OTA_BANK1_SIZE                  0x00254400  //2385K Bytes
#define VP_DATA_ADDR                    0x024FD800
#define VP_DATA_SIZE                    0x00032000  //200K Bytes
#define BKP_DATA1_ADDR                  0x00000000
#define BKP_DATA1_SIZE                  0x00000000  //0K Bytes
#define BKP_DATA2_ADDR                  0x0252F800
#define BKP_DATA2_SIZE                  0x00002000  //8K Bytes
#define OTA_TMP_ADDR                    0x00000000
#define OTA_TMP_SIZE                    0x00000000  //0K Bytes
#define APP_DEFINED_SECTION_ADDR        0x02531800
#define APP_DEFINED_SECTION_SIZE        0x0000F000  //60K Bytes
#define USER_DATA1_ADDR                 0x02540800
#define USER_DATA1_SIZE                 0x00A91800  //10822K Bytes
#define USER_DATA1_WITH_HEADER          1
#define USER_DATA2_ADDR                 0x02FD2000
#define USER_DATA2_SIZE                 0x00019000  //100K Bytes
#define USER_DATA2_WITH_HEADER          1
#define USER_DATA3_ADDR                 0x00000000
#define USER_DATA3_SIZE                 0x00000000  //0K Bytes
#define USER_DATA3_WITH_HEADER          0
#define USER_DATA4_ADDR                 0x00000000
#define USER_DATA4_SIZE                 0x00000000  //0K Bytes
#define USER_DATA4_WITH_HEADER          0
#define USER_DATA5_ADDR                 0x00000000
#define USER_DATA5_SIZE                 0x00000000  //0K Bytes
#define USER_DATA5_WITH_HEADER          0
#define USER_DATA6_ADDR                 0x00000000
#define USER_DATA6_SIZE                 0x00000000  //0K Bytes
#define USER_DATA6_WITH_HEADER          0
#define USER_DATA7_ADDR                 0x00000000
#define USER_DATA7_SIZE                 0x00000000  //0K Bytes
#define USER_DATA7_WITH_HEADER          0
#define USER_DATA8_ADDR                 0x00000000
#define USER_DATA8_SIZE                 0x00000000  //0K Bytes
#define USER_DATA8_WITH_HEADER          0
#define FTL_ADDR                        0x02FEB000
#define FTL_SIZE                        0x00015000  //84K Bytes

/* ========== OTA Bank0 Flash Layout Configuration ========== */
#define BANK0_OTA_HDR_ADDR              0x02055000
#define BANK0_OTA_HDR_SIZE              0x00000400  //1K Bytes
#define BANK0_STACK_PATCH_ADDR          0x02055400
#define BANK0_STACK_PATCH_SIZE          0x00028C00  //163K Bytes
#define BANK0_SYS_PATCH_ADDR            0x0207E000
#define BANK0_SYS_PATCH_SIZE            0x0001A000  //104K Bytes
#define BANK0_APP_ADDR                  0x02098000
#define BANK0_APP_SIZE                  0x001B8400  //1761K Bytes
#define BANK0_DSP_SYS_ADDR              0x02250400
#define BANK0_DSP_SYS_SIZE              0x00020000  //128K Bytes
#define BANK0_DSP_APP_ADDR              0x02270400
#define BANK0_DSP_APP_SIZE              0x00032000  //200K Bytes
#define BANK0_DSP_CFG_ADDR              0x022A2400
#define BANK0_DSP_CFG_SIZE              0x00005000  //20K Bytes
#define BANK0_APP_CFG_ADDR              0x022A7400
#define BANK0_APP_CFG_SIZE              0x00002000  //8K Bytes
#define BANK0_EXT_IMG0_ADDR             0x00000000
#define BANK0_EXT_IMG0_SIZE             0x00000000  //0K Bytes
#define BANK0_EXT_IMG1_ADDR             0x00000000
#define BANK0_EXT_IMG1_SIZE             0x00000000  //0K Bytes
#define BANK0_EXT_IMG2_ADDR             0x00000000
#define BANK0_EXT_IMG2_SIZE             0x00000000  //0K Bytes
#define BANK0_EXT_IMG3_ADDR             0x00000000
#define BANK0_EXT_IMG3_SIZE             0x00000000  //0K Bytes

/* ========== OTA Bank1 Flash Layout Configuration ========== */
#define BANK1_OTA_HDR_ADDR              0x022A9400
#define BANK1_OTA_HDR_SIZE              0x00000400  //1K Bytes
#define BANK1_STACK_PATCH_ADDR          0x022A9800
#define BANK1_STACK_PATCH_SIZE          0x00028C00  //163K Bytes
#define BANK1_SYS_PATCH_ADDR            0x022D2400
#define BANK1_SYS_PATCH_SIZE            0x0001A000  //104K Bytes
#define BANK1_APP_ADDR                  0x022EC400
#define BANK1_APP_SIZE                  0x001B8400  //1761K Bytes
#define BANK1_DSP_SYS_ADDR              0x024A4800
#define BANK1_DSP_SYS_SIZE              0x00020000  //128K Bytes
#define BANK1_DSP_APP_ADDR              0x024C4800
#define BANK1_DSP_APP_SIZE              0x00032000  //200K Bytes
#define BANK1_DSP_CFG_ADDR              0x024F6800
#define BANK1_DSP_CFG_SIZE              0x00005000  //20K Bytes
#define BANK1_APP_CFG_ADDR              0x024FB800
#define BANK1_APP_CFG_SIZE              0x00002000  //8K Bytes
#define BANK1_EXT_IMG0_ADDR             0x00000000
#define BANK1_EXT_IMG0_SIZE             0x00000000  //0K Bytes
#define BANK1_EXT_IMG1_ADDR             0x00000000
#define BANK1_EXT_IMG1_SIZE             0x00000000  //0K Bytes
#define BANK1_EXT_IMG2_ADDR             0x00000000
#define BANK1_EXT_IMG2_SIZE             0x00000000  //0K Bytes
#define BANK1_EXT_IMG3_ADDR             0x00000000
#define BANK1_EXT_IMG3_SIZE             0x00000000  //0K Bytes

#endif /* _FLASH_MAP_H_ */
