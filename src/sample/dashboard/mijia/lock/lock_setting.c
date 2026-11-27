/*
 * lock_operation.c
 *
 *  Created on: 2022/12/1
 *      Author: mi
 */

#include "miio_user_api.h"
#include "mible_log.h"
#include "lock_setting.h"
#define UART_LOG_ENABLE     0
#if UART_LOG_ENABLE
#include "data_uart.h"
#endif

//default state: lock close
lock_setting_t xiaomi_lock_setting;

bool lock_setting_restore(void)
{
    if (MI_SUCCESS == miio_record_read(RECORD_ID_LOCK_SETTING, (uint8_t *)&xiaomi_lock_setting,
                                       sizeof(xiaomi_lock_setting)))
    {
        return true;
    }
    else
    {
        int err = miio_record_write(RECORD_ID_LOCK_SETTING, (uint8_t *)&xiaomi_lock_setting,
                                    sizeof(xiaomi_lock_setting));
        MI_LOG_INFO("init lock setting err %d\r\n", err);
    }
    return false;
}

int lock_setting_store(void)
{
    return miio_record_write(RECORD_ID_LOCK_SETTING, (uint8_t *)&xiaomi_lock_setting,
                             sizeof(xiaomi_lock_setting));
}
