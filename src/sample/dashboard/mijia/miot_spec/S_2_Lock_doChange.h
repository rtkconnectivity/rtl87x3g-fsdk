/**
 * Copyright (C) 2013-2015
 *
 * @file   S_2_Lock_doChange.h
 *
 * @remark
 *
 */

#ifndef __S_2_Lock_doChange_H__
#define __S_2_Lock_doChange_H__

#include "ble_spec/mi_spec_type.h"

void P_2_7_Anti_Lock_doChange(bool newValue);
void P_2_8_Child_Lock_doChange(bool newValue);
void P_2_9_Button_Function_doChange(uint8_t newValue);
void P_2_10_Away_Home_Mode_doChange(bool newValue);
void P_2_11_Two_Step_Verification_doChange(bool newValue);

#endif /* __S_2_Lock_doChange_H__ */


