/**
 * Copyright (C) 2013-2015
 *
 * @file   on_property_get.c
 *
 * @remark
 *
 */

#include "on_property_get.h"
#include "iid.h"
#include "S_1_DeviceInformation_doGet.h"
#include "S_2_Lock_doGet.h"
#include "S_3_Door_doGet.h"
#include "S_6_Battery_doGet.h"
#include "S_7_Doorbell_doGet.h"
#include "S_8_No_Disturb_doGet.h"
#include "S_10_Lock_Volume_Management_doGet.h"
#include "S_11_Lock_Version_doGet.h"

void on_property_get(property_operation_t *o)
{
    MI_LOG_INFO("[on_property_get]siid %d, piid %d\n", o->siid, o->piid);

    switch (o->siid)
    {
    case IID_1_DeviceInformation:
        S_1_DeviceInformation_doGet(o);
        break;

    case IID_2_Lock:
        S_2_Lock_doGet(o);
        break;

    case IID_3_Door:
        S_3_Door_doGet(o);
        break;

    case IID_6_Battery:
        S_6_Battery_doGet(o);
        break;

    case IID_7_Doorbell:
        S_7_Doorbell_doGet(o);
        break;

    case IID_8_No_Disturb:
        S_8_No_Disturb_doGet(o);
        break;

    case IID_10_Lock_Volume_Management:
        S_10_Lock_Volume_Management_deGet(o);
        break;

    case IID_11_Lock_Version:
        S_11_Lock_Version_doGet(o);
        break;

    default:
        o->code = OPERATION_INVALID;
        break;
    }
}
