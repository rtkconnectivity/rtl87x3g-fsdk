/**
 * Copyright (C) 2013-2015
 *
 * @file   S_8_No_Disturb_doChange.c
 *
 * @remark
 *
 */

#include "S_8_No_Disturb_doChange.h"
#include "miio_user_api.h"
#include "iid.h"

void P_8_1_No_Disturb_doChange(bool newValue)
{
    if (get_mi_authorization() == UNAUTHORIZATION ||
        miio_gatt_property_changed(8, 1, property_value_new_boolean(newValue)) != 0)
    {
        MI_LOG_ERROR("send_property_changed failed!\n");
    }
}


void P_8_2_Enable_Time_Period_doChange(const char *newValue, uint16_t slen)
{
    if (get_mi_authorization() == UNAUTHORIZATION ||
        miio_gatt_property_changed(8, 2, property_value_new_strn(newValue, slen)) != 0)
    {
        MI_LOG_ERROR("send_property_changed failed!\n");
    }
}
