/*
 * lock_manage.c
 *
 *  Created on: 2022/12/1
 *      Author: mi
 */

#include <time.h>
#include "miio_user_api.h"
#include "mible_log.h"
#include "lock_operation.h"
#include "lock_manage.h"
#include "lock_history.h"
#define UART_LOG_ENABLE     0
#if UART_LOG_ENABLE
#include "data_uart.h"
#endif

#include "iid.h"
#include "S_4_Lock_Manage_doEvent.h"
#include "S_5_Lock_History_doChange.h"


#define USER_ID_MAX                         10
#define OPERATION_ID_UNUSED                 0xFFFF
#define FINGER_PRINT_INPUT_MAX_STEP         8
#define CREDENTIAL_ADD_TIMEOUT              30000

void *m_credential_timer = NULL;

// replace to actual credential format
static uint32_t cred_input = 0;
static lock_manage_state_t lock_manage_state = {0};
static lock_user_t curr_lock_user = {0};

extern mible_status_t rtk_record_write(uint16_t record_id, const uint8_t *p_data, uint8_t len);
extern mible_status_t rtk_record_read(uint16_t record_id, uint8_t *p_data, uint8_t len);
extern mible_status_t rtk_record_delete(uint16_t record_id);

void credential_timeout(void *p_context)
{
    lock_manage_state.curr_step = 0;
    cred_input = 0;

    E_4_2_Update_Unlock_Method_doEvent(IID_4_7_6_MI_ERR_TIMEOUT, lock_manage_state.curr_uid,
                                       lock_manage_state.curr_method, lock_manage_state.curr_opid, time(NULL));
}

int sync_lock_user(bool report_en, uint16_t *p_uid)
{
    uint16_t error = IID_4_7_3_MI_ERR_NOT_FOUND;
    uint16_t user_id = 0xFFFF;
    for (int i = 0; i < MIBLE_USER_MAX_NUM; i++)
    {
        //Search user record, if not find, default USER_NORMAL
        if (rtk_record_read(MIBLE_LOCK_MANAGE_REC_ID_BASE + i, (uint8_t *)&curr_lock_user,
                            sizeof(curr_lock_user)) == MI_SUCCESS)
        {
            error = IID_4_7_0_MI_SUCCESS;
            if (report_en)
            {
                E_4_1_Update_Lock_User_doEvent(error, curr_lock_user.user_id, curr_lock_user.user_type,
                                               curr_lock_user.creat_time);    //time(NULL));
            }
        }
        else if (i > 0)
        {
            if (user_id == 0xFFFF)
            {
                user_id = i;
            }
        }
    }

    if (p_uid != NULL)
    {
        *p_uid = user_id;
    }
    return error;
}

int sync_unlock_method(bool report_en, uint16_t *p_opid)
{
    uint16_t error = IID_4_7_3_MI_ERR_NOT_FOUND;
    uint16_t op_id = 0;    //last operation id
    for (int i = 0; i < MIBLE_USER_MAX_NUM; i++)
    {
        //Search user record, if not find, default USER_NORMAL
        if (rtk_record_read(MIBLE_LOCK_MANAGE_REC_ID_BASE + i, (uint8_t *)&curr_lock_user,
                            sizeof(curr_lock_user)) == MI_SUCCESS)
        {
            for (int j = 0; j < curr_lock_user.op_num; j++)
            {
                error = IID_4_7_0_MI_SUCCESS;
                if (report_en)
                    E_4_2_Update_Unlock_Method_doEvent(error, curr_lock_user.user_id,
                                                       curr_lock_user.lock_op[j].op_method,
                                                       curr_lock_user.lock_op[j].op_id, curr_lock_user.creat_time);//time(NULL));
                if (op_id < curr_lock_user.lock_op[j].op_id)
                {
                    op_id = curr_lock_user.lock_op[j].op_id;
                }
            }
        }
    }

    if (p_opid != NULL)
    {
        *p_opid = op_id + 1;
    }
    return error;
}

int add_lock_user(uint16_t *p_uid, uint8_t type)
{
    uint16_t error = 0;

    if (p_uid == NULL)
    {
        return IID_4_7_5_MI_ERR_INVALID_PARAM;
    }

    if (*p_uid == 0xFFFF)
    {
        sync_lock_user(false, p_uid);
    }
    uint16_t user_id = *p_uid;

    //Search user record, if not find, default USER_NORMAL
    if (rtk_record_read(MIBLE_LOCK_MANAGE_REC_ID_BASE + user_id, (uint8_t *)&curr_lock_user,
                        sizeof(curr_lock_user)) != MI_SUCCESS)
    {
        memset(&curr_lock_user, 0, sizeof(curr_lock_user));
        curr_lock_user.user_id = user_id;
        curr_lock_user.user_type = type;
    }
    curr_lock_user.user_type = type;
    curr_lock_user.creat_time = time(NULL);

    //store history
    lock_history_store(0, 0, ((uint16_t)type << 8) + MIBLE_LOCK_HISTORY_TYPE_USER_ADD, user_id);
    E_4_4_Add_User_Complete_doEvent(user_id, type, curr_lock_user.creat_time);

    //store user info
    if (rtk_record_write(MIBLE_LOCK_MANAGE_REC_ID_BASE + user_id, (uint8_t *)&curr_lock_user,
                         sizeof(curr_lock_user)) != MI_SUCCESS)
    {
        error = IID_4_7_4_MI_ERR_NO_MEM;
    }

    //E_4_1_Update_Lock_User_doEvent(error, user_id, type, time(NULL));

    return error;
}

int delete_lock_user(uint16_t user_id, uint8_t type)
{
    uint16_t error = IID_4_7_0_MI_SUCCESS;

    //store history
    lock_history_store(0, 0, ((uint16_t)type << 8) + MIBLE_LOCK_HISTORY_TYPE_USER_DELETE, user_id);
    E_4_5_Delete_User_Complete_doEvent(user_id, type, time(NULL));

    if (rtk_record_read(MIBLE_LOCK_MANAGE_REC_ID_BASE + user_id, (uint8_t *)&curr_lock_user,
                        sizeof(curr_lock_user)) != MI_SUCCESS)
    {
        error = IID_4_7_3_MI_ERR_NOT_FOUND;
    }
    else
    {
        rtk_record_delete(MIBLE_LOCK_MANAGE_REC_ID_BASE + user_id);
    }
    //E_4_1_Update_Lock_User_doEvent(error, user_id, type, time(NULL));

    return error;
}

int delete_unlock_method(uint16_t user_id, uint16_t op_id)
{
    uint16_t error = IID_4_7_3_MI_ERR_NOT_FOUND;//IID_4_7_1_MI_DEL_SUCCESS;
    uint8_t op_method = 0xFF;
#if UART_LOG_ENABLE
    data_uart_print("delete_unlock_method\r\n");
#endif
    if (rtk_record_read(MIBLE_LOCK_MANAGE_REC_ID_BASE + user_id, (uint8_t *)&curr_lock_user,
                        sizeof(curr_lock_user)) == MI_SUCCESS)
    {
#if UART_LOG_ENABLE
        data_uart_print("delete: find record %d, num %d\r\n", user_id, curr_lock_user.op_num);
#endif
        for (int i = 0; i < curr_lock_user.op_num; i++)
        {

            if (curr_lock_user.lock_op[i].op_id == op_id)
            {
                //find op id, copy op_method
                op_method = curr_lock_user.lock_op[i].op_method;
                //memset(&curr_lock_user.lock_op[i], 0, sizeof(lock_op_t));
#if UART_LOG_ENABLE
                data_uart_print("delete: find op method %d, id %d\r\n", op_method, op_id);
#endif
            }

            //already find the op_id, move behind lock_op
            if (op_method != 0xFF && i < MIBLE_UNLOCK_METHOD_MAX_NUM - 1)
            {
                memcpy(&curr_lock_user.lock_op[i], &curr_lock_user.lock_op[i + 1], sizeof(lock_op_t));
            }
        }
        if (op_method != 0xFF)
        {
            curr_lock_user.op_num--;
            //store user info
            if (rtk_record_write(MIBLE_LOCK_MANAGE_REC_ID_BASE + user_id, (uint8_t *)&curr_lock_user,
                                 sizeof(curr_lock_user)) != MI_SUCCESS)
            {
                error = IID_4_7_4_MI_ERR_NO_MEM;
            }
            else
            {
                error = IID_4_7_0_MI_SUCCESS;
            }
        }
    }

    if (error == IID_4_7_0_MI_SUCCESS)
    {
        //store history
        lock_history_store(0, (op_method & MIBLE_LOCK_HISTORY_MASK_USER_KEY) +
                           MIBLE_LOCK_HISTORY_TYPE_USER_KEY_DELETE, op_id, user_id);
        E_4_7_Delete_User_Key_Complete_doEvent(user_id, op_id, op_method, time(NULL));
    }
    return error;
}

int start_credential_add(uint16_t user_id, uint8_t op_method, uint16_t *p_opid, credential_t *cred)
{
    uint16_t error = 0;
    lock_manage_state.is_exec = 1;
    lock_manage_state.curr_step = 0;

    if (p_opid == NULL)
    {
        return IID_4_7_5_MI_ERR_INVALID_PARAM;
    }
    //Not specified op_id, use new
    if (*p_opid == 0xFFFF)
    {
        sync_unlock_method(false, p_opid);
    }

    uint16_t op_id = *p_opid;

    //Search user record, if not find, default USER_NORMAL
    if (rtk_record_read(MIBLE_LOCK_MANAGE_REC_ID_BASE + user_id, (uint8_t *)&curr_lock_user,
                        sizeof(curr_lock_user)) != MI_SUCCESS)
    {
        memset(&curr_lock_user, 0, sizeof(curr_lock_user));
        curr_lock_user.user_id = user_id;
        curr_lock_user.user_type = user_id ? USER_NORMAL : USER_OWNER;
    }

    switch (op_method)
    {
    //(Period) Password
    case IID_2_2_3_Password:
    case IID_2_2_8_Periodic_Password:
        {
            error = IID_4_7_0_MI_SUCCESS;
            if (cred == NULL)
            {
                error = IID_4_7_5_MI_ERR_INVALID_PARAM;
            }
            else
            {
                //credential is already added?
                lock_user_t lock_user = {0};
                for (int i = 0; i < MIBLE_USER_MAX_NUM; i++)
                {
                    //Search user record
                    if (rtk_record_read(MIBLE_LOCK_MANAGE_REC_ID_BASE + i, (uint8_t *)&lock_user,
                                        sizeof(lock_user)) == MI_SUCCESS)
                    {
                        //find same users
                        if (user_id == lock_user.user_id)
                        {
                            //Search operation method
                            for (int j = 0; j < lock_user.op_num; j++)
                            {
                                if (op_method == lock_user.lock_op[j].op_method)
                                {
                                    if (cred->credential == lock_user.lock_op[j].cred.credential)
                                    {
                                        //IID_4_7_7_MI_ERR_DUPLICATE_PARAM
                                        error = IID_4_7_7_MI_ERR_DUPLICATE_PARAM;
                                        return error;
                                    }
                                }
                            }
                        }
                    }
                }

                curr_lock_user.lock_op[curr_lock_user.op_num].op_method = op_method;
                curr_lock_user.lock_op[curr_lock_user.op_num].op_id = op_id;
                curr_lock_user.lock_op[curr_lock_user.op_num].creat_time = time(NULL);//xiaomi_lock.s_utc;
                memcpy(&curr_lock_user.lock_op[curr_lock_user.op_num].cred, cred, sizeof(credential_t));
                curr_lock_user.op_num++;
#if UART_LOG_ENABLE
                data_uart_print("add cred %d, from %d, to %d, end %d, repeat %d\r\n",
                                cred->credential, cred->from_time, cred->to_time, cred->end_time, cred->repeat_time);
#endif
                //store user info
                if (rtk_record_write(MIBLE_LOCK_MANAGE_REC_ID_BASE + user_id, (uint8_t *)&curr_lock_user,
                                     sizeof(curr_lock_user)) != MI_SUCCESS)
                {
                    error = IID_4_7_4_MI_ERR_NO_MEM;
                }
                else
                {
                    //store history
                    lock_history_store(0, op_method & MIBLE_LOCK_HISTORY_MASK_USER_KEY, op_id, user_id);
                    E_4_6_Add_User_Key_Complete_doEvent(user_id, op_id, op_method, time(NULL));
                }
            }
        }
        break;
    case IID_2_2_2_Finger_Print:
    case IID_2_2_4_NFC:
    case IID_2_2_5_Face:
    case IID_2_2_9_Coerce:
        {
            curr_lock_user.lock_op[curr_lock_user.op_num].op_method = op_method;
            curr_lock_user.lock_op[curr_lock_user.op_num].op_id = op_id;
            //local add immediately finish
            if (cred != NULL)
            {
                curr_lock_user.lock_op[curr_lock_user.op_num].creat_time = time(NULL);
                memcpy(&curr_lock_user.lock_op[curr_lock_user.op_num].cred, cred, sizeof(*cred));
                curr_lock_user.op_num++;
                //store user info
                if (rtk_record_write(MIBLE_LOCK_MANAGE_REC_ID_BASE + user_id, (uint8_t *)&curr_lock_user,
                                     sizeof(curr_lock_user)) != MI_SUCCESS)
                {
                    error = IID_4_7_4_MI_ERR_NO_MEM;
                }
                else
                {
                    //lock_manage_state.max_opid++;
                    //xiaomi_lock.s_op_id++;
                    //miio_record_write(RECORD_ID_LOCK_STATE, (uint8_t *)&xiaomi_lock, sizeof(xiaomi_lock));
                }
                E_4_2_Update_Unlock_Method_doEvent(error, user_id, op_method, op_id,
                                                   time(NULL));//xiaomi_lock.s_utc);
            }
            else
            {
                lock_manage_state.is_exec = 1;
                lock_manage_state.curr_step = 0;
                lock_manage_state.curr_method = op_method;
                lock_manage_state.curr_uid = user_id;
                lock_manage_state.curr_opid = op_id;
                error = IID_4_7_1_MI_ASYNC_SUCCESS;
                miio_timer_start(m_credential_timer, CREDENTIAL_ADD_TIMEOUT, NULL);
            }
        }
        break;
    }


    return error;
}

int cancel_credential_add(void)
{
    lock_manage_state.is_exec = 0;
    lock_manage_state.curr_step = 0;
    return 0;
}

void process_cred_add(uint32_t cred)
{
    uint16_t error = 0;

    //credential is already added?
    lock_user_t lock_user = {0};
    for (int i = 0; i < MIBLE_USER_MAX_NUM; i++)
    {
        //Search user record
        if (rtk_record_read(MIBLE_LOCK_MANAGE_REC_ID_BASE + i, (uint8_t *)&lock_user,
                            sizeof(lock_user)) == MI_SUCCESS)
        {
            //find same users
            if (lock_manage_state.curr_uid == lock_user.user_id)
            {
                //Search operation method
                for (int j = 0; j < lock_user.op_num; j++)
                {
                    if (lock_manage_state.curr_method == lock_user.lock_op[j].op_method)
                    {
                        if (cred == lock_user.lock_op[j].cred.credential)
                        {
                            //IID_4_7_7_MI_ERR_DUPLICATE_PARAM
                            error = IID_4_7_7_MI_ERR_DUPLICATE_PARAM;
                            E_4_2_Update_Unlock_Method_doEvent(error, lock_manage_state.curr_uid,
                                                               lock_manage_state.curr_method, lock_manage_state.curr_opid, time(NULL));
                            miio_timer_stop(m_credential_timer);
                            lock_manage_state.curr_step = 0;
                            cred_input = 0;
                            return;
                        }
                    }
                }
            }
        }
    }

    //start first input
    if (lock_manage_state.curr_method == IID_2_2_2_Finger_Print ||
        lock_manage_state.curr_method == IID_2_2_9_Coerce)
    {
        if (lock_manage_state.curr_step == 0)
        {
            cred_input = cred;
            lock_manage_state.curr_step++;
            E_4_3_Add_Credential_Event_doEvent(0, lock_manage_state.curr_step, FINGER_PRINT_INPUT_MAX_STEP);
            miio_timer_start(m_credential_timer, CREDENTIAL_ADD_TIMEOUT, NULL);
        }
        else
        {
            //next input
            if (cred_input == cred)
            {
                lock_manage_state.curr_step++;
                if (lock_manage_state.curr_step == FINGER_PRINT_INPUT_MAX_STEP)
                {
                    curr_lock_user.lock_op[curr_lock_user.op_num].creat_time = time(NULL);//xiaomi_lock.s_utc;
                    memset(&curr_lock_user.lock_op[curr_lock_user.op_num].cred, 0, sizeof(credential_t));
                    curr_lock_user.lock_op[curr_lock_user.op_num].cred.credential = cred_input;
                    curr_lock_user.op_num++;
                    //store user info
                    if (rtk_record_write(MIBLE_LOCK_MANAGE_REC_ID_BASE + curr_lock_user.user_id,
                                         (uint8_t *)&curr_lock_user, sizeof(curr_lock_user)) != MI_SUCCESS)
                    {
                        error = IID_4_7_4_MI_ERR_NO_MEM;
                    }
                    else
                    {
                        //lock_manage_state.max_opid++;
                        //xiaomi_lock.s_op_id++;
                        //miio_record_write(RECORD_ID_LOCK_STATE, (uint8_t *)&xiaomi_lock, sizeof(xiaomi_lock));
                    }

                    if (!error)
                    {
                        //store history
                        lock_history_store(0, lock_manage_state.curr_method & MIBLE_LOCK_HISTORY_MASK_USER_KEY,
                                           lock_manage_state.curr_opid, lock_manage_state.curr_uid);
                        E_4_6_Add_User_Key_Complete_doEvent(lock_manage_state.curr_uid,
                                                            lock_manage_state.curr_opid, lock_manage_state.curr_method, time(NULL));
                    }

                    //update add success
                    E_4_2_Update_Unlock_Method_doEvent(error, lock_manage_state.curr_uid,
                                                       lock_manage_state.curr_method, lock_manage_state.curr_opid, time(NULL));
                    miio_timer_stop(m_credential_timer);
                    lock_manage_state.curr_step = 0;
                    cred_input = 0;
                }
                else
                {
                    E_4_3_Add_Credential_Event_doEvent(0, lock_manage_state.curr_step, FINGER_PRINT_INPUT_MAX_STEP);
                    miio_timer_start(m_credential_timer, CREDENTIAL_ADD_TIMEOUT, NULL);
                }
            }
            else
            {
                //fail, try again
                E_4_3_Add_Credential_Event_doEvent(1, lock_manage_state.curr_step, FINGER_PRINT_INPUT_MAX_STEP);
                miio_timer_start(m_credential_timer, CREDENTIAL_ADD_TIMEOUT, NULL);
            }
        }
    }
    else
    {
        cred_input = cred;
        curr_lock_user.lock_op[curr_lock_user.op_num].creat_time = time(NULL);//xiaomi_lock.s_utc;
        memset(&curr_lock_user.lock_op[curr_lock_user.op_num].cred, 0, sizeof(credential_t));
        curr_lock_user.lock_op[curr_lock_user.op_num].cred.credential = cred_input;
        curr_lock_user.op_num++;

        //store user info
        if (rtk_record_write(MIBLE_LOCK_MANAGE_REC_ID_BASE + curr_lock_user.user_id,
                             (uint8_t *)&curr_lock_user, sizeof(curr_lock_user)) != MI_SUCCESS)
        {
            error = IID_4_7_4_MI_ERR_NO_MEM;
        }

        if (!error)
        {
            //store history
            lock_history_store(0, lock_manage_state.curr_method & MIBLE_LOCK_HISTORY_MASK_USER_KEY,
                               lock_manage_state.curr_opid, lock_manage_state.curr_uid);
            E_4_6_Add_User_Key_Complete_doEvent(lock_manage_state.curr_uid,
                                                lock_manage_state.curr_opid, lock_manage_state.curr_method, time(NULL));
        }

        //update add success
        E_4_2_Update_Unlock_Method_doEvent(error, lock_manage_state.curr_uid,
                                           lock_manage_state.curr_method, lock_manage_state.curr_opid, time(NULL));
        miio_timer_stop(m_credential_timer);
        lock_manage_state.curr_step = 0;
        cred_input = 0;
    }
}
