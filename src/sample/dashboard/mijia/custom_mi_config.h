/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef CUSTOM_MI_CONFIG_H
#define CUSTOM_MI_CONFIG_H

#include "flash_map.h"
/**
 * @note Device firmware version. It'll be filled in Version character appended to
 * mijia ble libs version.
 */
#define DEVELOPER_VERSION      0065

/**
 * @note Product identification got from xiaomi IoT developer platform.
 */

/**
 *  NOTE: Only one demo support flags shall be set 1
 */
#define MI_PID_156      1 //for stand auth target
#define MI_PID_4611     0 //for stand auth target
#define MI_PID_25792    0 //for stand auth target with pairing
#define MI_PID_463      0 //for secure auth target
#define MI_PID_7676     0 //for secure auth target
#define MI_PID_13996    0 //for secure auth target with pairing

#if MI_PID_156
#define PRODUCT_ID             156//4611//156
#define MODEL_NAME             "xiaomi.dev.ble"
#endif

#if MI_PID_4611
#define PRODUCT_ID             4611//4611//156
#define MODEL_NAME             "miaomiaoce.sensor_ht.t6"
#endif

#if MI_PID_25792
#define PRODUCT_ID             25792
#define MODEL_NAME             "xiaomi.nlight.v001"
#endif

#if MI_PID_463
#define PRODUCT_ID             463
#define MODEL_NAME             "xiaomi.bledemo.v2"
#endif

#if MI_PID_7676
#define PRODUCT_ID             7676
#define MODEL_NAME             "miot.lock.1546"
#endif

#if MI_PID_13996
#define PRODUCT_ID             13996
#define MODEL_NAME             "miot.lock.bgn32"
#endif

/**
 * @note Device access method : BLE or Mesh.
 */
#define MI_BLE_ENABLED
#define USE_MIBLE_OTA          1

/* select Mudule type: MHCB05P/MHCB06P */
#define MHCB06P                1
#define MHCB05P                0
#define MI_MODULE_TYPE         MHCB05P

/* enable manufacture test or user command module */
#define MI_USER_CMD_ENABLE     0
#define MI_MANU_TEST_ENABLE    0
#if MI_MANU_TEST_ENABLE && MI_USER_CMD_ENABLE
#error must NOT enable both of MANU_TEST and USER_CMD
#endif

#define MI_MCU_CMD_ENABLE      0

#if (MI_PID_7676 || MI_PID_463 || MI_PID_13996)
/* enable lock spec demo */
#define MI_LOCK_CMD_ENABLE     1
#endif

/**
 * @note Device side has RESET button or not.
 */
#define HAVE_RESET_BUTTON      1

/**
 * @note Device side has bind confirm button.
 */
#define HAVE_CONFIRM_BUTTON    0


/**
 * @note To support Secure Auth procedure MUST have mijia secure chip (MSC).
 * If device use Standard auth or Mesh Auth, it should be 0.
 *      NONE   : 0
 *      MJSC   : 1
 *      MJA1   : 2
 */

#if MI_BLE_MSC_ENABLE

#define HAVE_MSC               2
/**
 * @note Which OOB methods device used in authentication procedure.
 *       OOB_USE_NUMPAD_INPUT  : device has a numeric keypad to enter the pairing code.
 *       OOB_USE_QR_CODE_OUT   : device provided with a QR code label.
 *       OOB_USE_DISPLAT_OUT   : device displayed a six digit number.
 */
#define OOB_USE_NUMPAD_INPUT   1
#define OOB_USE_QR_CODE_OUT    1
#define OOB_USE_DISPLAT_OUT    0

#else
#define HAVE_MSC               0
#endif




/**
 * @note Process mi scheduler in main loop (non-interrupt context).
 */
#define MI_SCHD_PROCESS_IN_MAIN_LOOP    1


/* DEBUG */
#ifndef DEBUG_MIBLE
#define DEBUG_MIBLE            1
#define TIME_PROFILE           0
#endif

#define DFU_NVM_START          OTA_TMP_ADDR // OTA_TMP_ADDR
#define DFU_NVM_SIZE           OTA_TMP_SIZE //OTA_TMP_SIZE
#define MAX_IMAGE_NUM          16 // TODO: To be confirmed

#define POTP_BASE              ((uint8_t *)(BKP_DATA1_ADDR))
#define POTP_FULL_SIZE         4096

#define MAX_ATT_MTU            247


#endif
