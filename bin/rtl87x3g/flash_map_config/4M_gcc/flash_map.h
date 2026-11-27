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
#define OTA_BANK0_SIZE                  0x001B1000  //1732K Bytes
#define OTA_BANK1_ADDR                  0x02206000
#define OTA_BANK1_SIZE                  0x001B1000  //1732K Bytes
#define VP_DATA_ADDR                    0x023B7000
#define VP_DATA_SIZE                    0x00032000  //200K Bytes
#define FTL_ADDR                        0x023E9000
#define FTL_SIZE                        0x00015000  //84K Bytes
#define BKP_DATA1_ADDR                  0x00000000
#define BKP_DATA1_SIZE                  0x00000000  //0K Bytes
#define BKP_DATA2_ADDR                  0x023FE000
#define BKP_DATA2_SIZE                  0x00002000  //8K Bytes
#define OTA_TMP_ADDR                    0x00000000
#define OTA_TMP_SIZE                    0x00000000  //0K Bytes


/* ========== OTA Bank0 Flash Layout Configuration ========== */
#define BANK0_OTA_HDR_ADDR              0x02055000
#define BANK0_OTA_HDR_SIZE              0x00000400  //1K Bytes
#define BANK0_STACK_PATCH_ADDR          0x02055400
#define BANK0_STACK_PATCH_SIZE          0x00028C00  //163K Bytes
#define BANK0_SYS_PATCH_ADDR            0x0207E000
#define BANK0_SYS_PATCH_SIZE            0x0001A000  //104K Bytes
#define BANK0_APP_ADDR                  0x02098000
#define BANK0_APP_SIZE                  0x00115000  //1108K Bytes
#define BANK0_DSP_SYS_ADDR              0x021AD000
#define BANK0_DSP_SYS_SIZE              0x00020000  //128K Bytes
#define BANK0_DSP_APP_ADDR              0x021CD000
#define BANK0_DSP_APP_SIZE              0x00032000  //200K Bytes
#define BANK0_DSP_CFG_ADDR              0x021FF000
#define BANK0_DSP_CFG_SIZE              0x00005000  //20K Bytes
#define BANK0_APP_CFG_ADDR              0x02204000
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
#define BANK1_OTA_HDR_ADDR              0x02206000
#define BANK1_OTA_HDR_SIZE              0x00000400  //1K Bytes
#define BANK1_STACK_PATCH_ADDR          0x02206400
#define BANK1_STACK_PATCH_SIZE          0x00028C00  //163K Bytes
#define BANK1_SYS_PATCH_ADDR            0x0222F000
#define BANK1_SYS_PATCH_SIZE            0x0001A000  //104K Bytes
#define BANK1_APP_ADDR                  0x02249000
#define BANK1_APP_SIZE                  0x00115000  //1108K Bytes
#define BANK1_DSP_SYS_ADDR              0x0235E000
#define BANK1_DSP_SYS_SIZE              0x00020000  //128K Bytes
#define BANK1_DSP_APP_ADDR              0x0237E000
#define BANK1_DSP_APP_SIZE              0x00032000  //200K Bytes
#define BANK1_DSP_CFG_ADDR              0x023B0000
#define BANK1_DSP_CFG_SIZE              0x00005000  //20K Bytes
#define BANK1_APP_CFG_ADDR              0x023B5000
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
