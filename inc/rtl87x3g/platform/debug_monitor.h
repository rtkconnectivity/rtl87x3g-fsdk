/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*============================================================================*
 *               Define to prevent recursive inclusion
 *============================================================================*/
#ifndef __DEBUG_MONITOR_H
#define __DEBUG_MONITOR_H

/*============================================================================*
 *                               Header Files
 *============================================================================*/
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup 87x3g_DEBUG_MONITOR Debug Monitor
 *
 * @brief Manage DWT watchpoints and related feature configuration.
 * @details This module provides definitions and configuration APIs for DWT watchpoints.
 * It supports triggers on instruction address, data address, data value, range limits,
 * and combined address+value conditions. Action type can be trigger-only or generate
 * a debug event.
 * @{
 */

/*============================================================================*
 *                               Constents
*============================================================================*/
/** @defgroup 87x3g_DEBUG_MONITOR_Exported_Types Debug Monitor Exported Types
  * @{
  */

/**
 * @def WATCH_POINT0_FUNCTION
 * @brief Supported function bitmask set for WATCH_POINT0.
 */
#define WATCH_POINT0_FUNCTION (FUNCTION_CYCLE_COUNTER       | FUNCTION_INSTR_ADDR          | FUNCTION_DADDR_RW            | \
                               FUNCTION_DADDR_W             | FUNCTION_DADDR_R             | FUNCTION_DADDR_WITH_VALUE_RW | \
                               FUNCTION_DADDR_WITH_VALUE_W  | FUNCTION_DADDR_WITH_VALUE_R  | FUNCTION_DISABLED)

/**
 * @def WATCH_POINT1_FUNCTION
 * @brief Supported function bitmask set for WATCH_POINT1.
 */
#define WATCH_POINT1_FUNCTION (FUNCTION_INSTR_ADDR          | FUNCTION_INSTR_ADDR_LIM      |  FUNCTION_DADDR_RW           | \
                               FUNCTION_DADDR_W             | FUNCTION_DADDR_R             |  FUNCTION_DADDR_LIM          | \
                               FUNCTION_DVAL_RW             | FUNCTION_DVAL_W              |  FUNCTION_DVAL_R             | \
                               FUNCTION_DVAL_LINK           | FUNCTION_DADDR_WITH_VALUE_RW | FUNCTION_DADDR_WITH_VALUE_W  | \
                               FUNCTION_DADDR_WITH_VALUE_R  | FUNCTION_DISABLED)

/**
 * @def WATCH_POINT2_FUNCTION
 * @brief Supported function bitmask set for WATCH_POINT2.
 */
#define WATCH_POINT2_FUNCTION (FUNCTION_INSTR_ADDR          | FUNCTION_DADDR_RW            |  FUNCTION_DADDR_W            | \
                               FUNCTION_DADDR_R             | FUNCTION_DADDR_WITH_VALUE_RW | FUNCTION_DADDR_WITH_VALUE_W  | \
                               FUNCTION_DADDR_WITH_VALUE_R  | FUNCTION_DISABLED)

/**
 * @def WATCH_POINT3_FUNCTION
 * @brief Supported function bitmask set for WATCH_POINT3.
 */
#define WATCH_POINT3_FUNCTION (FUNCTION_INSTR_ADDR          | FUNCTION_INSTR_ADDR_LIM      |  FUNCTION_DADDR_RW           | \
                               FUNCTION_DADDR_W             | FUNCTION_DADDR_R             |  FUNCTION_DADDR_LIM          | \
                               FUNCTION_DVAL_RW             | FUNCTION_DVAL_W              |  FUNCTION_DVAL_R             | \
                               FUNCTION_DVAL_LINK           | FUNCTION_DADDR_WITH_VALUE_RW | FUNCTION_DADDR_WITH_VALUE_W  | \
                               FUNCTION_DADDR_WITH_VALUE_R  | FUNCTION_DISABLED)

/**
 * @def WATCH_POINT4_FUNCTION
 * @brief Supported function bitmask set for WATCH_POINT4.
 */
#define WATCH_POINT4_FUNCTION (FUNCTION_INSTR_ADDR          | FUNCTION_DADDR_RW            |  FUNCTION_DADDR_W            | \
                               FUNCTION_DADDR_R             | FUNCTION_DADDR_WITH_VALUE_RW | FUNCTION_DADDR_WITH_VALUE_W  | \
                               FUNCTION_DADDR_WITH_VALUE_R  | FUNCTION_DISABLED)

/**
 * @def WATCH_POINT5_FUNCTION
 * @brief Supported function bitmask set for WATCH_POINT5.
 */
#define WATCH_POINT5_FUNCTION (FUNCTION_INSTR_ADDR          | FUNCTION_INSTR_ADDR_LIM      | FUNCTION_DADDR_RW            | \
                               FUNCTION_DADDR_W             | FUNCTION_DADDR_R             | FUNCTION_DADDR_LIM           | \
                               FUNCTION_DADDR_WITH_VALUE_RW | FUNCTION_DADDR_WITH_VALUE_W  | FUNCTION_DADDR_WITH_VALUE_R  | \
                               FUNCTION_DISABLED)

/**
 * @def WATCH_POINT6_FUNCTION
 * @brief Supported function bitmask set for WATCH_POINT6.
 */
#define WATCH_POINT6_FUNCTION (FUNCTION_INSTR_ADDR          | FUNCTION_DADDR_RW            |  FUNCTION_DADDR_W            | \
                               FUNCTION_DADDR_R             | FUNCTION_DADDR_WITH_VALUE_RW | FUNCTION_DADDR_WITH_VALUE_W  | \
                               FUNCTION_DADDR_WITH_VALUE_R  | FUNCTION_DISABLED)

/**
 * @def WATCH_POINT7_FUNCTION
 * @brief Supported function bitmask set for WATCH_POINT7.
 */
#define WATCH_POINT7_FUNCTION (FUNCTION_INSTR_ADDR          | FUNCTION_INSTR_ADDR_LIM      | FUNCTION_DADDR_RW            | \
                               FUNCTION_DADDR_W             | FUNCTION_DADDR_R             | FUNCTION_DADDR_LIM           | \
                               FUNCTION_DADDR_WITH_VALUE_RW | FUNCTION_DADDR_WITH_VALUE_W  | FUNCTION_DADDR_WITH_VALUE_R  | \
                               FUNCTION_DISABLED)

/**
 * @def GET_WATCH_POINT_OFFSET
 * @brief Get the register offset (in bytes) for the specified watchpoint (16 bytes per WP).
 * @param[in] watch_point Watchpoint enum value @ref WATCH_POINT_TYPE.
 */
#define GET_WATCH_POINT_OFFSET(watch_point) (((watch_point) - WATCH_POINT0)*16)

/**
 * @def GET_REG_FUNCTION
 * @brief Derive register function index from the function bitmask.
 * @param[in] function Function bitmask @ref DWT_FUNCTION_TYPE.
 */
#define GET_REG_FUNCTION(function) (31 - __builtin_clz((function)))

/**
 * @brief Watchpoint index enumeration.
 */
typedef enum
{
    WATCH_POINT0 = 0,  /**< Watchpoint 0 */
    WATCH_POINT1 = 1,  /**< Watchpoint 1 */
    WATCH_POINT2 = 2,  /**< Watchpoint 2 */
    WATCH_POINT3 = 3,  /**< Watchpoint 3 */
    WATCH_POINT4 = 4,  /**< Watchpoint 4 */
    WATCH_POINT5 = 5,  /**< Watchpoint 5 */
    WATCH_POINT6 = 6,  /**< Watchpoint 6 */
    WATCH_POINT7 = 7,  /**< Watchpoint 7 */
    WATCH_POINT_MAX
} WATCH_POINT_TYPE;

/**
 * @brief DWT watch size selection.
 */
typedef enum
{
    BYTE        = 0,   /**< 1 byte */
    HALFWORD    = 1,   /**< 2 bytes */
    WORD        = 2,   /**< 4 bytes */
    WATCH_SIZE_MAX
} DWT_WATCH_SIZE;

/**
 * @brief DWT action type on trigger.
 */
typedef enum
{
    TRIGGER_ONLY = 0,  /**< Only trigger (no debug event) */
    DEBUG_EVENT  = 1,  /**< Generate a debug event (e.g., DebugMonitor) */
    ACTION_MAX
} DWT_ACTION_TYPE;

/**
 * @brief DWT function type bitmask.
 * @details Bitmask describing the supported monitoring conditions (can be OR-combined).
 * See WATCH_POINTx_FUNCTION for the specific set supported by each watchpoint.
 */
typedef enum
{
    FUNCTION_DISABLED             = 0x1,      /**< Disable function */
    FUNCTION_CYCLE_COUNTER        = 0x2,      /**< Cycle counter */
    FUNCTION_INSTR_ADDR           = 0x4,      /**< Match instruction address */
    FUNCTION_INSTR_ADDR_LIM       = 0x8,      /**< Instruction address range (lower/upper) */
    FUNCTION_DADDR_RW             = 0x10,     /**< Data address read/write */
    FUNCTION_DADDR_W              = 0x20,     /**< Data address write */
    FUNCTION_DADDR_R              = 0x40,     /**< Data address read */
    FUNCTION_DADDR_LIM            = 0x80,     /**< Data address range (lower/upper) */
    FUNCTION_DVAL_RW              = 0x100,    /**< Data value read/write */
    FUNCTION_DVAL_W               = 0x200,    /**< Data value write */
    FUNCTION_DVAL_R               = 0x400,    /**< Data value read */
    FUNCTION_DVAL_LINK            = 0x800,    /**< Linked data value condition */
    FUNCTION_DADDR_WITH_VALUE_RW  = 0x1000,   /**< Address+value (read/write) match */
    FUNCTION_DADDR_WITH_VALUE_W   = 0x2000,   /**< Address+value (write) match */
    FUNCTION_DADDR_WITH_VALUE_R   = 0x4000,   /**< Address+value (read) match */
} DWT_FUNCTION_TYPE;

/**
 * @brief Watchpoint configuration structure.
 * @details Configuration for a single watchpoint, including address, size, action,
 * and function conditions.
 */
typedef struct
{
    WATCH_POINT_TYPE   watch_point;   /**< Selected watchpoint @ref WATCH_POINT_TYPE */
    uint32_t
    watch_address; /**< Monitored instruction or data address (depends on access_func) */
    DWT_WATCH_SIZE     watch_size;    /**< Monitored size (BYTE/HALFWORD/WORD) */
    DWT_ACTION_TYPE    action_type;   /**< Trigger action (TRIGGER_ONLY/DEBUG_EVENT) */
    DWT_FUNCTION_TYPE  access_func;   /**< Function condition (bitmask) @ref DWT_FUNCTION_TYPE */
} WATCH_POINT_CONFIG_TYPE;

/** @} */ /* End of group 87x3g_DEBUG_MONITOR_Exported_Types */

/*============================================================================*
 *                               Functions
*============================================================================*/
/** @defgroup 87x3g_DEBUG_MONITOR_Exported_Functions Debug Monitor Exported Functions
  * @{
  */

/**
 * @brief Enable CPU Debug Monitor.
 * @details Enables the debug monitor so that a debug event can be generated when a
 * watchpoint is triggered, if \ref DWT_ACTION_TYPE is set to DEBUG_EVENT.
 */
void enable_debug_monitor(void);

/**
 * @brief Configure and apply a watchpoint.
 * @details Apply the configuration of the specified watchpoint, including address, size,
 * and trigger conditions.
 *
 * @param[in] watch_point_cfg Watchpoint configuration instance.
 */
void watch_point_setting(WATCH_POINT_CONFIG_TYPE watch_point_cfg);

/** @} */ /* End of group 87x3g_DEBUG_MONITOR_Exported_Functions */

/** @} */ /* End of group 87x3g_DEBUG_MONITOR */

#ifdef __cplusplus
}
#endif

#endif  /* __DEBUG_MONITOR_H */