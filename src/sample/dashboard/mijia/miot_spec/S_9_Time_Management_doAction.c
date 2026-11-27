/**
* Copyright (C) 2013-2015
*
* @file   S_9_Time_Management_doAction.c
*
* @remark
*
*/

#include <time.h>
#include "S_9_Time_Management_doAction.h"
//#include "S_2_Light_doChange.h"
#include "iid.h"

#include "app_main.h"
#include "lock_operation.h"

extern void time_correction(time_t new_time);

/**
 * 将Action调用转换为强类型的函数调用。
 */
static void A_9_1_Time_Correction_doInvoke(action_operation_t *o)
{
    // 检查输入参数个数
#if 0
    if (o->in->size != 2)
    {
        o->code = OPERATION_INVALID;
        return;
    }
#endif
    // 输出结果个数
    o->out->size = 0;

    // TODO: 调用真正的执行函数
    xiaomi_lock.s_timezone = o->in->arguments[0].value->data.number.floatValue;
    uint32_t s_utc = o->in->arguments[1].value->data.number.ulongValue;
    //mible_systime_utc_set(xiaomi_lock.s_utc);
    time_correction(s_utc);

    o->code = OPERATION_OK;
}

void S_9_Time_Management_doAction(action_operation_t *o)
{
    switch (o->aiid)
    {
    case IID_9_1_Time_Correction:
        A_9_1_Time_Correction_doInvoke(o);
        break;

    default:
        o->code = OPERATION_INVALID;
        break;
    }
}
