/**
 * Copyright (C) 2013-2015
 *
 * @file   S_6_Battery_doChange.c
 *
 * @remark
 *
 */

#include "S_6_Battery_doChange.h"
#include "miio_user_api.h"
#include "iid.h"

void P_6_1003_Battery_doChange(uint8_t newValue)
{
    if (get_mi_reg_stat())
    {
        miio_ble_property_changed(6, 1003, property_value_new_uchar(newValue), 0);
    }

    if (get_mi_authorization() == UNAUTHORIZATION ||
        miio_gatt_property_changed(6, 1003, property_value_new_uchar(newValue)) != 0)
    {
        MI_LOG_ERROR("send_property_changed failed!\n");
    }
}
