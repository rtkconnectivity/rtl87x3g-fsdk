/**
 * Copyright (C) 2013-2015
 *
 * @file   on_property_get.c
 *
 * @remark
 *
 */

#include "on_property_set.h"
#include "iid.h"
#include "S_2_Lock_doSet.h"
#include "S_7_Doorbell_doSet.h"
#include "S_8_No_Disturb_doSet.h"
#include "S_10_Lock_Volume_Management_doSet.h"

void on_property_set(property_operation_t *o)
{
    MI_LOG_INFO("[on_property_set]siid %d, piid %d\n", o->siid, o->piid);

    if (o->value == NULL)
    {
        MI_LOG_ERROR("value is NULL\n");
        return;
    }

    switch (o->siid)
    {
    case IID_2_Lock:
        S_2_Lock_doSet(o);
        break;

    case IID_7_Doorbell:
        S_7_Doorbell_doSet(o);
        break;

    case IID_8_No_Disturb:
        S_8_No_Disturb_doSet(o);
        break;

    case IID_10_Lock_Volume_Management:
        S_10_Lock_Volume_Management_doSet(o);
        break;

    default:
        o->code = OPERATION_OK;
        break;
    }
}
