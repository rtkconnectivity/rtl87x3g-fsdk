/**
 * Copyright (C) 2013-2015
 *
 * @file   S_10_Lock_Volume_Management_doChange.h
 *
 * @remark
 *
 */

#ifndef __S_10_Lock_Volume_Management_doChange_H__
#define __S_10_Lock_Volume_Management_doChange_H__

#include "ble_spec/mi_spec_type.h"

void P_8_1_No_Disturb_doChange(bool newValue);
void P_8_2_Enable_Time_Period_doChange(const char *newValue, uint16_t slen);

#endif /* __S_10_Lock_Volume_Management_doChange_H__ */


