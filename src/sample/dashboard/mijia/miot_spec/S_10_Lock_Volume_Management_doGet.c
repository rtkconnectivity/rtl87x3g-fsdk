/**
* Copyright (C) 2013-2015
*
* @file   S_10_Lock_Volume_Management_doGet.c
*
* @remark
*
*/

#include "S_10_Lock_Volume_Management_doGet.h"
#include "iid.h"

#include "app_main.h"
#include "lock_setting.h"

/**
 * format: property_value_new_uchar
 * value: 0~2
 */
static void P_10_1_Door_Operation_Volume_deGet(property_operation_t *o)
{

    o->value = property_value_new_uchar(
                   xiaomi_lock_setting.door_operation_volume); // TODO:
    o->code = OPERATION_OK;

    return;
}

/**
 * format: property_value_new_uchar
 * value: 0~2
 */
static void P_10_2_Door_Open_Reminder_Volume_deGet(property_operation_t *o)
{

    o->value = property_value_new_uchar(
                   xiaomi_lock_setting.door_open_reminder_volume); // TODO:

    o->code = OPERATION_OK;

    return;
}

/**
 * format: property_value_new_uchar
 * value: 0~2
 */
static void P_10_3_Door_Open_Reminder_Time_deGet(property_operation_t *o)
{

    o->value = property_value_new_uchar(
                   xiaomi_lock_setting.door_open_reminder_time); // TODO:

    o->code = OPERATION_OK;

    return;
}

/**
 * format: property_value_new_uchar
 * value: 0~2
 */
static void P_10_4_Door_Ajar_Reminder_Volume_deGet(property_operation_t *o)
{

    o->value = property_value_new_uchar(
                   xiaomi_lock_setting.door_ajar_reminder_volume); // TODO:

    o->code = OPERATION_OK;

    return;
}

/**
 * format: property_value_new_uchar
 * value: 0~2
 */
static void P_10_5_Door_Ajar_Reminder_Time_deGet(property_operation_t *o)
{

    o->value = property_value_new_uchar(
                   xiaomi_lock_setting.door_ajar_reminder_time); // TODO:

    o->code = OPERATION_OK;

    return;
}

/**
 * format: property_value_new_uchar
 * value: 0~2
 */
static void P_10_6_Door_Lock_Broken_Reminder_Volume_deGet(property_operation_t *o)
{

    o->value = property_value_new_uchar(
                   xiaomi_lock_setting.door_lock_broken_reminder_volume); // TODO:

    o->code = OPERATION_OK;

    return;
}

/**
 * format: property_value_new_uchar
 * value: 0~2
 */
static void P_10_7_Door_Lock_Broken_Reminder_Time_deGet(property_operation_t *o)
{

    o->value = property_value_new_uchar(
                   xiaomi_lock_setting.door_lock_broken_reminder_time); // TODO:

    o->code = OPERATION_OK;

    return;
}

static void P_10_8_Language_deGet(property_operation_t *o)
{

    o->value = property_value_new_uchar(
                   xiaomi_lock_setting.language); // TODO:
    o->code = OPERATION_OK;

    return;
}

void S_10_Lock_Volume_Management_deGet(property_operation_t *o)
{
    switch (o->piid)
    {
    case IID_10_1_Door_Operation_Volume:
        P_10_1_Door_Operation_Volume_deGet(o);
        break;

    case IID_10_2_Door_Open_Reminder_Volume:
        P_10_2_Door_Open_Reminder_Volume_deGet(o);
        break;

    case IID_10_3_Door_Open_Reminder_Time:
        P_10_3_Door_Open_Reminder_Time_deGet(o);
        break;

    case IID_10_4_Door_Ajar_Reminder_Volume:
        P_10_4_Door_Ajar_Reminder_Volume_deGet(o);
        break;

    case IID_10_5_Door_Ajar_Reminder_Time:
        P_10_5_Door_Ajar_Reminder_Time_deGet(o);
        break;

    case IID_10_6_Door_Lock_Broken_Reminder_Volume:
        P_10_6_Door_Lock_Broken_Reminder_Volume_deGet(o);
        break;

    case IID_10_7_Door_Lock_Broken_Reminder_Time:
        P_10_7_Door_Lock_Broken_Reminder_Time_deGet(o);
        break;

    case IID_10_8_Language:
        P_10_8_Language_deGet(o);

    default:
        o->code = OPERATION_ERROR_CANNOT_WRITE;
        break;
    }
}
