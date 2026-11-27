/**
 * Copyright (C) 2013-2015
 *
 * @file   S_5_Lock_History_doChange.h
 *
 * @remark
 *
 */

#ifndef __S_5_Lock_History_doChange_H__
#define __S_5_Lock_History_doChange_H__

#include "ble_spec/mi_spec_type.h"

void P_5_1_Lock_History_Data_doChange(int64_t newValue);
void P_5_2_Abnormal_Data_doChange(int64_t newValue);
void P_5_3_Door_Data_doChange(int64_t newValue);
void P_5_4_Doorbell_Data_doChange(int64_t newValue);
void P_5_7_User_Add_doChange(int64_t newValue);
void P_5_8_User_Delete_doChange(int64_t newValue);
void P_5_9_User_Key_Add_doChange(int64_t newValue);
void P_5_10_User_Key_Delete_doChange(int64_t newValue);

#endif /* __S_5_Lock_History_doChange_H__ */


