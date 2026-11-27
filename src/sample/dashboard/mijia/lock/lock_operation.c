/*
 * lock_operation.c
 *
 *  Created on: 2022/12/1
 *      Author: mi
 */

#include <time.h>
#include "miio_user_api.h"
#include "mible_log.h"
#include "lock_operation.h"
#include "lock_manage.h"
#include "io_led.h"
#define UART_LOG_ENABLE     0
#if UART_LOG_ENABLE
#include "data_uart.h"
#endif
#if (HAVE_MSC == 0) //MSC: Mijia Secure Chip
#include "standard_auth/mible_standard_auth.h"
#else
#include "secure_auth/mible_secure_auth.h"
#endif

#include "iid.h"
#include "S_3_Door_doChange.h"
#include "S_2_Lock_doEvent.h"


//default state: lock close
lock_state_t xiaomi_lock =
{
    .s_door = 1,

    .s_dead_bolt = true,
    .s_latch_bolt = true,
    .s_triangle_bolt = false,
    .s_child_bolt = false,

    .s_child_lock = false,
    .s_anti_lock = false,
    .s_button_func = 1,
    .s_awayhome_mode = false,
    .s_awayhome_enable = false,
    .s_twostep_verify = false,
    .s_local_settings = false,
    .s_face_sensitivity = 0,
    .s_face_sleep_time = 0,

    .s_battery = 100,
    .s_timezone = 8.0,
};

static void *m_door_detect_timer = NULL;
extern void *m_credential_timer;
void credential_timeout(void *p_context);
extern void rtk_record_part_init(void);
extern mible_status_t rtk_record_read(uint16_t record_id, uint8_t *p_data, uint8_t len);

uint32_t s_otp_refresh_interval = 600;
uint8_t  s_unlock_fail_cnt = 0;
uint32_t s_unlock_cooldown = 0;

int clear_unlock_cooldown(void)
{
    s_unlock_fail_cnt = 0;
    s_unlock_cooldown = 0;
    return 0;
}

static int check_unlock_cooldown(void)
{
    if (time(NULL) - s_unlock_cooldown > 300)
    {
        if (s_unlock_cooldown)
        {
            s_unlock_fail_cnt = 0;
            s_unlock_cooldown = 0;
        }
        return 0;
    }
    else
    {
        //data_uart_debug("unlock cooldown: %d s\r\n", s_unlock_cooldown + 300 - time(NULL));
    }
    return IID_4_7_6_MI_ERR_TIMEOUT;
}

static int check_unlock_fail(uint16_t err)
{
    if (err)
    {
        s_unlock_fail_cnt++;
        if (s_unlock_fail_cnt >= 5)
        {
            s_unlock_cooldown = time(NULL);
            return IID_4_7_2_MI_ERR_INTERNAL;
        }
#if UART_LOG_ENABLE
        data_uart_print("unlock fail cnt: %d\r\n", s_unlock_fail_cnt);
#endif
    }
    else
    {
        //exit away home mode
        if (xiaomi_lock.s_awayhome_enable)
        {
            xiaomi_lock.s_awayhome_enable = 0;
        }
        s_unlock_fail_cnt = 0;
        s_unlock_cooldown = 0;
    }
    return 0;
}

static int check_twostep_verify(uint16_t err)
{
    static uint32_t timeout = 0;
    if (xiaomi_lock.s_twostep_verify)
    {
        if (err)
        {
            timeout = 0;
            return IID_4_7_5_MI_ERR_INVALID_PARAM;
        }

        if (time(NULL) > timeout)
        {
            timeout = time(NULL) + 60;
            return IID_4_7_6_MI_ERR_TIMEOUT;
        }
        else
        {
            timeout = 0;
            E_2_1020_Lock_Event_doEvent(IID_2_1_2_Outdoor, IID_2_2_10_Two_Step_Verification, IID_2_3_2_Unlock,
                                        0xffff);
            return IID_4_7_1_MI_ASYNC_SUCCESS;
        }
    }
    return IID_4_7_0_MI_SUCCESS;
}

static void door_detect_timeout(void *p_context)
{
    if (!xiaomi_lock.s_dead_bolt && !xiaomi_lock.s_latch_bolt && !xiaomi_lock.s_triangle_bolt)
    {
        if (xiaomi_lock.s_door == 1 || xiaomi_lock.s_door >= 5)
        {
            //2. unlock -> lock: 0 0 0 -> 1 1 0 timeout 10s
            xiaomi_lock.s_dead_bolt = true;
            xiaomi_lock.s_latch_bolt = true;
            E_2_1020_Lock_Event_doEvent(IID_2_1_3_NotTell, IID_2_2_12_Auto, IID_2_3_1_Lock, 0xffff);
        }
        else
        {
            //5. open -> ajar: 0 1 1 -> 0 0 0, timeout 10s
            xiaomi_lock.s_door = 4;
            P_3_1021_Door_State_doChange(xiaomi_lock.s_door);
            E_2_1007_Exception_Occurred_doEvent(24);
        }
    }
    else if (!xiaomi_lock.s_dead_bolt && xiaomi_lock.s_latch_bolt && xiaomi_lock.s_triangle_bolt)
    {
        //4. open -> timeout: 0 1 1 timeout 10s
        xiaomi_lock.s_door = 3;
        P_3_1021_Door_State_doChange(xiaomi_lock.s_door);
        E_2_1007_Exception_Occurred_doEvent(23);
    }
    lock_state_indicate(xiaomi_lock.s_door);
}

//RED: Close, GREEN: Open, Yellow: timeout/ajar, Pink: child or anti, Write: child & anti
void lock_state_indicate(uint8_t state)
{
    switch (state)
    {
    case 1:
        set_led_red(true); set_led_green(false); set_led_blue(false);
        break;
    case 2:
        set_led_red(false); set_led_green(true); set_led_blue(false);
        break;
    case 3:
    case 4:
        set_led_red(true); set_led_green(true); set_led_blue(false);
        break;
    case 5:
    case 6:
        set_led_red(true); set_led_green(false); set_led_blue(true);
        break;
    case 7:
        set_led_red(true); set_led_green(true); set_led_blue(true);
        break;
    default:
        set_led_red(false); set_led_green(false); set_led_blue(false);
        break;
    }
}

bool lock_state_restore(void)
{
    //rtk_record_sort_out();
    rtk_record_part_init();

    if (m_door_detect_timer == NULL)
    {
        miio_timer_create(&m_door_detect_timer, door_detect_timeout, MIBLE_TIMER_SINGLE_SHOT);
    }

    if (m_credential_timer == NULL)
    {
        miio_timer_create(&m_credential_timer, credential_timeout, MIBLE_TIMER_SINGLE_SHOT);
    }

    if (MI_SUCCESS == miio_record_read(RECORD_ID_LOCK_STATE, (uint8_t *)&xiaomi_lock,
                                       sizeof(xiaomi_lock)))
    {
        MI_LOG_INFO("lock_state_restore s_door %d, s_child %d-%d, s_anti %d, s_button %d, s_awayhome %d, s_twostep %d, s_battery %d, s_timezone %d\r\n",
                    xiaomi_lock.s_door, xiaomi_lock.s_child_bolt, xiaomi_lock.s_child_lock, xiaomi_lock.s_anti_lock,
                    xiaomi_lock.s_button_func,
                    xiaomi_lock.s_awayhome_mode, xiaomi_lock.s_twostep_verify, xiaomi_lock.s_battery,
                    xiaomi_lock.s_timezone);
        lock_state_indicate(xiaomi_lock.s_door);
        return true;
    }
    else
    {
        miio_record_write(RECORD_ID_LOCK_STATE, (uint8_t *)&xiaomi_lock, sizeof(xiaomi_lock));
        lock_state_indicate(xiaomi_lock.s_door);
    }
    return false;
}

int lock_state_store(void)
{
    return miio_record_write(RECORD_ID_LOCK_STATE, (uint8_t *)&xiaomi_lock, sizeof(xiaomi_lock));
}

//1. close -> unlock: 1 1 0 -> 0 0 0
//2. unlock -> lock: timeout 10s
//3. unlock -> open: 0 0 0 -> 0 1 1
//4. open -> timeout: timeout 10s
//5. open -> ajar: 0 1 1 -> 0 0 0, timeout 10s
//6. ajar -> open: 0 0 0 -> 0 1 1
//7. ajar -> close: 0 0 0 -> 0 1 0 -> 1 1 0
//8. open -> close: 0 1 1 -> 0 1 0 -> 1 1 0
void process_door_blot(bool dead, bool latch, bool triangle)
{
    int ret = 0;
    bool need_report = false;

    //1. close -> unlock: 1 1 0 -> 0 0 0
    if (xiaomi_lock.s_dead_bolt && xiaomi_lock.s_latch_bolt && !xiaomi_lock.s_triangle_bolt)
    {
        if (!dead && !latch && !triangle)
        {
            MI_LOG_INFO("unlock\r\n");
            xiaomi_lock.s_child_lock = false;
            xiaomi_lock.s_anti_lock = false;
            //2. unlock -> lock: timeout 10s
            miio_timer_start(m_door_detect_timer, 10000, NULL);
        }
    }
    else if (!xiaomi_lock.s_dead_bolt && !xiaomi_lock.s_latch_bolt && !xiaomi_lock.s_triangle_bolt)
    {
        //3. unlock -> open: 0 0 0 -> 0 1 1
        //6. ajar -> open: 0 0 0 -> 0 1 1
        if (!dead && latch && triangle)
        {
            MI_LOG_INFO("door open\r\n");
            xiaomi_lock.s_door = 2;
            //4. open -> timeout: timeout 10s
            miio_timer_start(m_door_detect_timer, 10000, NULL);
            //7. ajar -> close: 0 0 0 -> 0 1 0 -> 1 1 0
        }
        else if (!dead && latch && !triangle)
        {
            //auto lock
            MI_LOG_INFO("door close & lock\r\n");
            dead = true;
            if (xiaomi_lock.s_child_bolt)
            {
                if (xiaomi_lock.s_button_func == 0)
                {
                    xiaomi_lock.s_door = 5;
                    xiaomi_lock.s_anti_lock = true;
                }
                else if (xiaomi_lock.s_button_func == 1)
                {
                    xiaomi_lock.s_door = 6;
                    xiaomi_lock.s_child_lock = true;
                }
                else
                {
                    xiaomi_lock.s_door = 7;
                    xiaomi_lock.s_anti_lock = true;
                    xiaomi_lock.s_child_lock = true;
                }
            }
            else
            {
                xiaomi_lock.s_door = 1;
            }
            E_2_1020_Lock_Event_doEvent(IID_2_1_3_NotTell, IID_2_2_12_Auto, IID_2_3_1_Lock, 0xffff);
        }
        need_report = true;
    }
    else if (!xiaomi_lock.s_dead_bolt && xiaomi_lock.s_latch_bolt && xiaomi_lock.s_triangle_bolt)
    {
        //5. open -> ajar: 0 1 1 -> 0 0 0, timeout 3s
        if (!dead && !latch && !triangle)
        {
            MI_LOG_INFO("door ajar\r\n");
            miio_timer_start(m_door_detect_timer, 3000, NULL);
            //8. open -> close: 0 1 1 -> 0 1 0 -> 1 1 0
        }
        else if (!dead && latch && !triangle)
        {
            //auto lock
            MI_LOG_INFO("door close & lock\r\n");
            dead = true;
            if (xiaomi_lock.s_child_bolt)
            {
                if (xiaomi_lock.s_button_func == 0)
                {
                    xiaomi_lock.s_door = 5;
                    xiaomi_lock.s_anti_lock = true;
                }
                else if (xiaomi_lock.s_button_func == 1)
                {
                    xiaomi_lock.s_door = 6;
                    xiaomi_lock.s_child_lock = true;
                }
                else
                {
                    xiaomi_lock.s_door = 7;
                    xiaomi_lock.s_anti_lock = true;
                    xiaomi_lock.s_child_lock = true;
                }
            }
            else
            {
                xiaomi_lock.s_door = 1;
            }
            E_2_1020_Lock_Event_doEvent(IID_2_1_3_NotTell, IID_2_2_12_Auto, IID_2_3_1_Lock, 0xffff);
            need_report = true;
        }
    }
    else
    {
        ret = -1;
    }

    if (ret == 0)
    {
        xiaomi_lock.s_dead_bolt = dead;
        xiaomi_lock.s_latch_bolt = latch;
        xiaomi_lock.s_triangle_bolt = triangle;
    }
    else
    {
        MI_LOG_ERROR("error door state %d, last %d-%d-%d, current %d-%d-%d\r\n", ret,
                     xiaomi_lock.s_dead_bolt, xiaomi_lock.s_latch_bolt, xiaomi_lock.s_triangle_bolt,
                     dead, latch, triangle);
        //lock sensor fault
        E_2_1007_Exception_Occurred_doEvent(17);
    }

    if (need_report)
    {
        P_3_1021_Door_State_doChange(xiaomi_lock.s_door);
        lock_state_indicate(xiaomi_lock.s_door);
    }
}

void process_child_blot(bool child)
{
    xiaomi_lock.s_child_bolt = child;
    if (child)
    {
        //manu enable/disable child lock
        E_2_1020_Lock_Event_doEvent(1, 11, 5, 0xffff);
    }
    else
    {
        E_2_1020_Lock_Event_doEvent(1, 11, 6, 0xffff);
    }

    if (xiaomi_lock.s_dead_bolt && xiaomi_lock.s_latch_bolt && !xiaomi_lock.s_triangle_bolt)
    {
        //if lock close, update door state
        if (xiaomi_lock.s_child_bolt)
        {
            if (xiaomi_lock.s_button_func == 0)
            {
                xiaomi_lock.s_door = 5;
                xiaomi_lock.s_anti_lock = true;
            }
            else if (xiaomi_lock.s_button_func == 1)
            {
                xiaomi_lock.s_door = 6;
                xiaomi_lock.s_child_lock = true;
            }
            else
            {
                xiaomi_lock.s_door = 7;
                xiaomi_lock.s_anti_lock = true;
                xiaomi_lock.s_child_lock = true;
            }
        }
        else
        {
            xiaomi_lock.s_door = 1;
            xiaomi_lock.s_anti_lock = false;
            xiaomi_lock.s_child_lock = false;
        }
        P_3_1021_Door_State_doChange(xiaomi_lock.s_door);
    }
}

int process_password_unlock(uint32_t password)
{
    uint16_t error = IID_4_7_3_MI_ERR_NOT_FOUND;

    if (check_unlock_cooldown())
    {
        return IID_4_7_2_MI_ERR_INTERNAL;
    }

    lock_user_t curr_lock_user = {0};
    for (int i = 0; i < MIBLE_USER_MAX_NUM; i++)
    {
        //Search user record
        if (rtk_record_read(MIBLE_LOCK_MANAGE_REC_ID_BASE + i, (uint8_t *)&curr_lock_user,
                            sizeof(curr_lock_user)) == MI_SUCCESS)
        {
            for (int j = 0; j < curr_lock_user.op_num; j++)
            {
                if (curr_lock_user.lock_op[j].op_method == IID_2_2_3_Password)
                {
                    if (curr_lock_user.lock_op[j].cred.credential == password)
                    {
                        //anti lock: only allow admin pw
                        if (xiaomi_lock.s_anti_lock && curr_lock_user.user_type > 1)
                        {
                            error = IID_4_7_5_MI_ERR_INVALID_PARAM;
                            goto end;
                        }

                        //two step verify
                        error = check_twostep_verify(0);
                        if (error == IID_4_7_0_MI_SUCCESS)
                        {
                            //process_door_blot(0, 0, 0);
                            E_2_1020_Lock_Event_doEvent(IID_2_1_2_Outdoor, IID_2_2_3_Password, IID_2_3_2_Unlock,
                                                        curr_lock_user.lock_op[j].op_id);
                            //process_door_blot(0, 1, 1);
                        }
                        else if (error == IID_4_7_1_MI_ASYNC_SUCCESS)
                        {
                            error = IID_4_7_0_MI_SUCCESS;
                        }

                        goto end;
                    }
                }
                else if (curr_lock_user.lock_op[j].op_method == IID_2_2_8_Periodic_Password)
                {
                    if (curr_lock_user.lock_op[j].cred.credential == password)
                    {
                        //anti lock: only allow admin pw
                        if (xiaomi_lock.s_anti_lock && curr_lock_user.user_type > 1)
                        {
                            error = IID_4_7_5_MI_ERR_INVALID_PARAM;
                            goto end;
                        }

                        //process effective time
                        //TODO: process repeat logic
#if UART_LOG_ENABLE
                        data_uart_print("period pw timeout: active %d~%d, now %d\r\n",
                                        curr_lock_user.lock_op[j].cred.from_time,
                                        curr_lock_user.lock_op[j].cred.to_time, time(NULL));
#endif
                        if (time(NULL) <= curr_lock_user.lock_op[j].cred.from_time ||
                            time(NULL) >= curr_lock_user.lock_op[j].cred.to_time)
                        {
                            error = IID_4_7_6_MI_ERR_TIMEOUT;
                            goto end;
                        }

                        //two step verify
                        error = check_twostep_verify(0);
                        if (error == IID_4_7_0_MI_SUCCESS)
                        {
                            //process_door_blot(0, 0, 0);
                            E_2_1020_Lock_Event_doEvent(IID_2_1_2_Outdoor, IID_2_2_8_Periodic_Password, IID_2_3_2_Unlock,
                                                        curr_lock_user.lock_op[j].op_id);
                            //process_door_blot(0, 1, 1);
                        }
                        else if (error == IID_4_7_1_MI_ASYNC_SUCCESS)
                        {
                            error = IID_4_7_0_MI_SUCCESS;
                        }

                        goto end;
                    }
                }
            }
        }
    }

end:
#if UART_LOG_ENABLE
    data_uart_print("process_password_unlock: err %d\r\n", error);
#endif
    if (check_unlock_fail(error))
    {
        E_2_1007_Exception_Occurred_doEvent(2);
    }

    return error;
}

int process_finger_unlock(uint32_t finger)
{
    uint16_t error = IID_4_7_3_MI_ERR_NOT_FOUND;

    if (check_unlock_cooldown())
    {
        return IID_4_7_2_MI_ERR_INTERNAL;
    }

    lock_user_t curr_lock_user = {0};
    for (int i = 0; i < MIBLE_USER_MAX_NUM; i++)
    {
        //Search user record
        if (rtk_record_read(MIBLE_LOCK_MANAGE_REC_ID_BASE + i, (uint8_t *)&curr_lock_user,
                            sizeof(curr_lock_user)) == MI_SUCCESS)
        {
            for (int j = 0; j < curr_lock_user.op_num; j++)
            {
                if (curr_lock_user.lock_op[j].op_method == IID_2_2_2_Finger_Print)
                {
                    if (curr_lock_user.lock_op[j].cred.credential == finger)
                    {
                        //anti lock: only allow admin pw
                        if (xiaomi_lock.s_anti_lock && curr_lock_user.user_type > 1)
                        {
                            error = IID_4_7_5_MI_ERR_INVALID_PARAM;
                            goto end;
                        }

                        //two step verify
                        error = check_twostep_verify(0);
                        if (error == IID_4_7_0_MI_SUCCESS)
                        {
                            //process_door_blot(0, 0, 0);
                            E_2_1020_Lock_Event_doEvent(IID_2_1_2_Outdoor, IID_2_2_2_Finger_Print, IID_2_3_2_Unlock,
                                                        curr_lock_user.lock_op[j].op_id);
                            //process_door_blot(0, 1, 1);
                        }
                        else if (error == IID_4_7_1_MI_ASYNC_SUCCESS)
                        {
                            error = IID_4_7_0_MI_SUCCESS;
                        }

                        goto end;
                    }
                }
                else if (curr_lock_user.lock_op[j].op_method == IID_2_2_9_Coerce)
                {
                    if (curr_lock_user.lock_op[j].cred.credential == finger)
                    {
                        //anti lock: only allow admin pw
                        if (xiaomi_lock.s_anti_lock && curr_lock_user.user_type > 1)
                        {
                            error = IID_4_7_5_MI_ERR_INVALID_PARAM;
                            goto end;
                        }

                        //two step verify
                        error = check_twostep_verify(0);
                        if (error == IID_4_7_0_MI_SUCCESS)
                        {
                            //process_door_blot(0, 0, 0);
                            E_2_1020_Lock_Event_doEvent(IID_2_1_2_Outdoor, IID_2_2_9_Coerce, IID_2_3_2_Unlock,
                                                        curr_lock_user.lock_op[j].op_id);
                            //process_door_blot(0, 1, 1);
                        }
                        else if (error == IID_4_7_1_MI_ASYNC_SUCCESS)
                        {
                            error = IID_4_7_0_MI_SUCCESS;
                        }

                        goto end;
                    }
                }
            }
        }
    }

end:
#if UART_LOG_ENABLE
    data_uart_print("process_password_unlock: err %d\r\n", error);
#endif
    if (check_unlock_fail(error))
    {
        E_2_1007_Exception_Occurred_doEvent(3);
    }

    return error;
}

int process_nfc_unlock(uint32_t nfc)
{
    uint16_t error = IID_4_7_3_MI_ERR_NOT_FOUND;

    if (check_unlock_cooldown())
    {
        return IID_4_7_2_MI_ERR_INTERNAL;
    }

    lock_user_t curr_lock_user = {0};
    for (int i = 0; i < MIBLE_USER_MAX_NUM; i++)
    {
        //Search user record
        if (rtk_record_read(MIBLE_LOCK_MANAGE_REC_ID_BASE + i, (uint8_t *)&curr_lock_user,
                            sizeof(curr_lock_user)) == MI_SUCCESS)
        {
            for (int j = 0; j < curr_lock_user.op_num; j++)
            {
                if (curr_lock_user.lock_op[j].op_method == IID_2_2_4_NFC)
                {
                    if (curr_lock_user.lock_op[j].cred.credential == nfc)
                    {
                        //anti lock: only allow admin pw
                        if (xiaomi_lock.s_anti_lock && curr_lock_user.user_type > 1)
                        {
                            error = IID_4_7_5_MI_ERR_INVALID_PARAM;
                            goto end;
                        }

                        //two step verify
                        error = check_twostep_verify(0);
                        if (error == IID_4_7_0_MI_SUCCESS)
                        {
                            //process_door_blot(0, 0, 0);
                            E_2_1020_Lock_Event_doEvent(IID_2_1_2_Outdoor, IID_2_2_4_NFC, IID_2_3_2_Unlock,
                                                        curr_lock_user.lock_op[j].op_id);
                            //process_door_blot(0, 1, 1);
                        }
                        else if (error == IID_4_7_1_MI_ASYNC_SUCCESS)
                        {
                            error = IID_4_7_0_MI_SUCCESS;
                        }

                        goto end;
                    }
                }
            }
        }
    }

end:
#if UART_LOG_ENABLE
    data_uart_print("process_nfc_unlock: err %d\r\n", error);
#endif
    if (check_unlock_fail(error))
    {
        E_2_1007_Exception_Occurred_doEvent(4);
    }

    return error;
}

int process_face_unlock(uint32_t face)
{
    uint16_t error = IID_4_7_3_MI_ERR_NOT_FOUND;

    if (check_unlock_cooldown())
    {
        return IID_4_7_2_MI_ERR_INTERNAL;
    }

    lock_user_t curr_lock_user = {0};
    for (int i = 0; i < MIBLE_USER_MAX_NUM; i++)
    {
        //Search user record
        if (rtk_record_read(MIBLE_LOCK_MANAGE_REC_ID_BASE + i, (uint8_t *)&curr_lock_user,
                            sizeof(curr_lock_user)) == MI_SUCCESS)
        {
            for (int j = 0; j < curr_lock_user.op_num; j++)
            {
                if (curr_lock_user.lock_op[j].op_method == IID_2_2_5_Face)
                {
                    if (curr_lock_user.lock_op[j].cred.credential == face)
                    {
                        //anti lock: only allow admin pw
                        if (xiaomi_lock.s_anti_lock && curr_lock_user.user_type > 1)
                        {
                            error = IID_4_7_5_MI_ERR_INVALID_PARAM;
                            goto end;
                        }

                        //two step verify
                        error = check_twostep_verify(0);
                        if (error == IID_4_7_0_MI_SUCCESS)
                        {
                            //process_door_blot(0, 0, 0);
                            E_2_1020_Lock_Event_doEvent(IID_2_1_2_Outdoor, IID_2_2_5_Face, IID_2_3_2_Unlock,
                                                        curr_lock_user.lock_op[j].op_id);
                            //process_door_blot(0, 1, 1);
                        }
                        else if (error == IID_4_7_1_MI_ASYNC_SUCCESS)
                        {
                            error = IID_4_7_0_MI_SUCCESS;
                        }

                        goto end;
                    }
                }
            }
        }
    }

end:
#if UART_LOG_ENABLE
    data_uart_print("process_nfc_unlock: err %d\r\n", error);
#endif
    if (check_unlock_fail(error))
    {
        E_2_1007_Exception_Occurred_doEvent(5);
    }

    return error;
}

static mi_otp_t otp = {0};
static mi_otp_t otp_used = {0};
static mi_otp_t last_otp = {0};
static mi_otp_t last_otp_used = {0};

int process_onetime_password(uint32_t password)
{
    int ret = -3;       //not match

    //anti lock: only allow admin pw
    if (xiaomi_lock.s_anti_lock)
    {
        return ret;
    }

    mi_otp_t new_otp = {0};
    mi_otp_t new_last_otp = {0};

    ret = get_mi_one_time_passwd(s_otp_refresh_interval, time(NULL), &new_otp, &new_last_otp);
    if (ret == 0)
    {
        //refresh password
        if (memcmp(otp, new_last_otp, sizeof(mi_otp_t)) == 0)
        {
            for (int i = 0; i < 8; i++)
            {
                last_otp[i] = otp[i];
                last_otp_used[i] = otp_used[i];
                otp[i] = new_otp[i];
                otp_used[i] = 0;
            }
        }
        else if (memcmp(otp, new_otp, sizeof(mi_otp_t)) != 0)
        {
            for (int i = 0; i < 8; i++)
            {
                otp[i] = new_otp[i];
                otp_used[i] = 0;
                last_otp[i] = new_last_otp[i];
                last_otp_used[i] = 0;
            }
        }

        ret = -3;       //not match
        // check if password is valid
        for (int i = 0; i < 8; i++)
        {
            if (otp[i] % 100000000 == password)
            {
                //check if password is used
                if (otp_used[i] == 0)
                {
                    otp_used[i] = otp[i];
                    ret = 0;
                }
                else
                {
                    ret = -4;
                }
                break;
            }
            else if (last_otp[i] % 100000000 == password)
            {
                //check if password is used
                if (last_otp_used[i] == 0)
                {
                    last_otp_used[i] = last_otp[i];
                    ret = 0;
                }
                else
                {
                    ret = -4;
                }
                break;
            }
        }
    }
    return ret;
}














