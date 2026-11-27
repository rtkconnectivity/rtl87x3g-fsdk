/**
 * Copyright (C) 2013-2015
 *
 * @file   S_4_Lock_Manage_doEvent.h
 *
 * @remark
 *
 */

#ifndef __S_4_Lock_Manage_doEvent_H__
#define __S_4_Lock_Manage_doEvent_H__

#include "ble_spec/mi_spec_type.h"

void E_4_1_Update_Lock_User_doEvent(uint16_t error, uint16_t user_id, uint8_t user_type,
                                    uint32_t utc);
void E_4_2_Update_Unlock_Method_doEvent(uint16_t error, uint16_t user_id, uint8_t op_method,
                                        uint16_t op_id, uint32_t utc);
void E_4_3_Add_Credential_Event_doEvent(uint8_t state, uint8_t cur_step, uint8_t all_step);
void E_4_4_Add_User_Complete_doEvent(uint16_t user_id, uint8_t user_type, uint32_t utc);
void E_4_5_Delete_User_Complete_doEvent(uint16_t user_id, uint8_t user_type, uint32_t utc);
void E_4_6_Add_User_Key_Complete_doEvent(uint16_t user_id, uint16_t op_id, uint8_t op_method,
                                         uint32_t utc);
void E_4_7_Delete_User_Key_Complete_doEvent(uint16_t user_id, uint16_t op_id, uint8_t op_method,
                                            uint32_t utc);

#endif /* __S_4_Lock_Manage_doEvent_H__ */


