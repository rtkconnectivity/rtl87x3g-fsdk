/*
 * lock_history.c
 *
 *  Created on: 2022/12/20
 *      Author: mi
 */

#include <time.h>
#include "miio_user_api.h"
#include "lock_operation.h"
#include "lock_manage.h"
#include "lock_history.h"

#include "iid.h"
#include "S_5_Lock_History_doChange.h"
#include "S_5_Lock_History_doEvent.h"

lock_history_manage_t lock_history = {0};

extern mible_status_t rtk_record_write(uint16_t record_id, const uint8_t *p_data, uint8_t len);
extern mible_status_t rtk_record_read(uint16_t record_id, uint8_t *p_data, uint8_t len);
extern mible_status_t rtk_record_delete(uint16_t record_id);

void lock_history_store(uint8_t pos, uint8_t method, uint16_t op_id, uint8_t lock_action)
{
    if (lock_history.last_index == 0)
    {
        //Read user record
        if (rtk_record_read(MIBLE_LOCK_HISTORY_REC_ID_BASE, (uint8_t *)&lock_history,
                            sizeof(lock_history)) != MI_SUCCESS)
        {
            memset(&lock_history, 0, sizeof(lock_history));
            lock_history.last_index = MIBLE_LOCK_HISTORY_REC_ID_BASE;
        }
    }

    lock_history_t lock_data;
    lock_data.utc_time = time(NULL);
    lock_data.data.lock.pos_method = (pos << 6) + (method & 0x3f);
    lock_data.data.lock.op_id = op_id;
    lock_data.data.lock.lock_action = lock_action;

    if (rtk_record_write(lock_history.last_index + 1, (uint8_t *)&lock_data,
                         sizeof(lock_data)) == MI_SUCCESS)
    {
        lock_history.last_index++;
        rtk_record_write(MIBLE_LOCK_HISTORY_REC_ID_BASE, (uint8_t *)&lock_history, sizeof(lock_history));
    }
}

void lock_history_notify(uint32_t history_time)
{
    uint32_t last_time = history_time;
    lock_history_t lock_data;
    //Demo: report multi props
    properties_t newProps[20];
    uint8_t report_cnt = 0;

    if (lock_history.last_index == 0)
    {
        //Read user record
        if (rtk_record_read(MIBLE_LOCK_HISTORY_REC_ID_BASE, (uint8_t *)&lock_history,
                            sizeof(lock_history)) != MI_SUCCESS)
        {
            memset(&lock_history, 0, sizeof(lock_history));
            lock_history.last_index = MIBLE_LOCK_HISTORY_REC_ID_BASE;
        }
    }

    for (int i = MIBLE_LOCK_HISTORY_REC_ID_BASE + 1; i <= lock_history.last_index; i++)
    {
        if (rtk_record_read(i, (uint8_t *)&lock_data, sizeof(lock_data)) == MI_SUCCESS)
        {
            if (lock_data.utc_time > last_time)
            {
                last_time = lock_data.utc_time;
            }

            //search & report data after history_time
            if (lock_data.utc_time > history_time)
            {

                MI_LOG_ERROR("History Report, index %d, pm %02x, op_id %04x, action %02x\n",
                             i, lock_data.data.lock.pos_method, lock_data.data.lock.op_id, lock_data.data.lock.lock_action);

                int64_t history_data = 0;

                memcpy((uint8_t *)&history_data, (uint8_t *)&lock_data.utc_time, sizeof(lock_data.utc_time));

                if ((lock_data.data.lock.pos_method & MIBLE_LOCK_HISTORY_MASK_POSITION) != 0)
                {
                    memcpy((uint8_t *)&history_data + 4, (uint8_t *)&lock_data.data.lock.pos_method, sizeof(uint8_t));
                    memcpy((uint8_t *)&history_data + 5, (uint8_t *)&lock_data.data.lock.op_id, sizeof(uint16_t));
                    memcpy((uint8_t *)&history_data + 7, (uint8_t *)&lock_data.data.lock.lock_action, sizeof(uint8_t));
                    newProps[report_cnt].siid = IID_5_Lock_History;
                    newProps[report_cnt].piid = IID_5_1_Lock_History_Data;
                    newProps[report_cnt].value = property_value_new_longlong(history_data);
                    //P_5_1_Lock_History_Data_doChange(history_data);
                }
                else if ((lock_data.data.lock.pos_method & MIBLE_LOCK_HISTORY_MASK_METHOD) != 0)
                {
                    memcpy((uint8_t *)&history_data + 4, (uint8_t *)&lock_data.data.user_key.user_id, sizeof(uint8_t));
                    memcpy((uint8_t *)&history_data + 5, (uint8_t *)&lock_data.data.user_key.op_id, sizeof(uint16_t));
                    uint8_t op_method = lock_data.data.user_key.pos_method & MIBLE_LOCK_HISTORY_MASK_USER_KEY;
                    memcpy((uint8_t *)&history_data + 7, &op_method, sizeof(uint8_t));
                    newProps[report_cnt].siid = IID_5_Lock_History;
                    newProps[report_cnt].piid = (lock_data.data.lock.pos_method &
                                                 MIBLE_LOCK_HISTORY_TYPE_USER_KEY_DELETE) ?
                                                IID_5_10_User_Key_Delete : IID_5_9_User_Key_Add;
                    newProps[report_cnt].value = property_value_new_longlong(history_data);
                    //P_5_9_User_Key_Add_doChange(history_data);
                    //P_5_10_User_Key_Delete_doChange(history_data);
                }
                else if (lock_data.data.lock.op_id == MIBLE_LOCK_HISTORY_TYPE_ABNORMAL)
                {
                    memcpy((uint8_t *)&history_data + 4, (uint8_t *)&lock_data.data.abnormal.ab_condition,
                           sizeof(uint8_t));
                    newProps[report_cnt].siid = IID_5_Lock_History;
                    newProps[report_cnt].piid = IID_5_2_Abnormal_Data;
                    newProps[report_cnt].value = property_value_new_longlong(history_data);
                    //P_5_2_Abnormal_Data_doChange(history_data);
                }
                else if (lock_data.data.lock.op_id == MIBLE_LOCK_HISTORY_TYPE_DOOR)
                {
                    memcpy((uint8_t *)&history_data + 4, (uint8_t *)&lock_data.data.door.door_state, sizeof(uint8_t));
                    newProps[report_cnt].siid = IID_5_Lock_History;
                    newProps[report_cnt].piid = IID_5_3_Door_Data;
                    newProps[report_cnt].value = property_value_new_longlong(history_data);
                    //P_5_3_Door_Data_doChange(history_data);
                }
                else if (lock_data.data.lock.op_id == MIBLE_LOCK_HISTORY_TYPE_DOORBELL)
                {
                    newProps[report_cnt].siid = IID_5_Lock_History;
                    newProps[report_cnt].piid = IID_5_4_Doorbell_Data;
                    newProps[report_cnt].value = property_value_new_longlong(history_data);
                    //P_5_4_Doorbell_Data_doChange(history_data);
                }
                else if ((lock_data.data.lock.op_id & 0xFF) == MIBLE_LOCK_HISTORY_TYPE_USER_ADD)
                {
                    memcpy((uint8_t *)&history_data + 4, (uint8_t *)&lock_data.data.user.user_id, sizeof(uint8_t));
                    memcpy((uint8_t *)&history_data + 5, (uint8_t *)&lock_data.data.user.user_type, sizeof(uint8_t));
                    newProps[report_cnt].siid = IID_5_Lock_History;
                    newProps[report_cnt].piid = IID_5_7_User_Add;
                    newProps[report_cnt].value = property_value_new_longlong(history_data);
                    //P_5_7_User_Add_doChange(history_data);
                }
                else if ((lock_data.data.lock.op_id & 0xFF) == MIBLE_LOCK_HISTORY_TYPE_USER_DELETE)
                {
                    memcpy((uint8_t *)&history_data + 4, (uint8_t *)&lock_data.data.user.user_id, sizeof(uint8_t));
                    memcpy((uint8_t *)&history_data + 5, (uint8_t *)&lock_data.data.user.user_type, sizeof(uint8_t));
                    newProps[report_cnt].siid = IID_5_Lock_History;
                    newProps[report_cnt].piid = IID_5_8_User_Delete;
                    newProps[report_cnt].value = property_value_new_longlong(history_data);
                    //P_5_8_User_Delete_doChange(history_data);
                }
                else
                {
                    MI_LOG_ERROR("Invalid History Type, report cnt %d\n", report_cnt);
                    continue;
                }

                report_cnt++;
                if (report_cnt >= 20)
                {
                    miio_gatt_properties_changed(report_cnt, newProps);
                    report_cnt = 0;
                }
            }
        }
    }

    //search finish, report last packets
    if (report_cnt)
    {
        miio_gatt_properties_changed(report_cnt, newProps);
        report_cnt = 0;
    }

    E_5_1_History_Notify_Complete_doEvent(last_time);
}
