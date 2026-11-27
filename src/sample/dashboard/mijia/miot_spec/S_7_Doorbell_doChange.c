/**
 * Copyright (C) 2013-2015
 *
 * @file   S_7_Doorbell_doChange.c
 *
 * @remark
 *
 */

#include "S_7_Doorbell_doChange.h"
#include "miio_user_api.h"
#include "iid.h"

void P_7_2_Volume_doChange(uint8_t newValue)
{
    if (get_mi_authorization() == UNAUTHORIZATION ||
        miio_gatt_property_changed(7, 2, property_value_new_uchar(newValue)) != 0)
    {
        MI_LOG_ERROR("send_property_changed failed!\n");
    }
}


void P_7_3_Ringtone_doChange(uint8_t newValue)
{
    if (get_mi_authorization() == UNAUTHORIZATION ||
        miio_gatt_property_changed(7, 3, property_value_new_uchar(newValue)) != 0)
    {
        MI_LOG_ERROR("send_property_changed failed!\n");
    }
}
