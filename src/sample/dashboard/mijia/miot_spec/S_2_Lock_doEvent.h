/**
 * Copyright (C) 2013-2015
 *
 * @file   S_2_Lock_doEvent.h
 *
 * @remark
 *
 */

#ifndef __S_2_Lock_doEvent_H__
#define __S_2_Lock_doEvent_H__

#include "ble_spec/mi_spec_type.h"

void E_2_1007_Exception_Occurred_doEvent(uint8_t abnormal);
void E_2_1020_Lock_Event_doEvent(uint8_t position, uint8_t method, uint8_t action, uint16_t op_id);

#endif /* __S_2_Lock_doEvent_H__ */


