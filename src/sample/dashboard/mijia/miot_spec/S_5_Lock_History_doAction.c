/**
* Copyright (C) 2013-2015
*
* @file   S_5_Lock_History_doAction.c
*
* @remark
*
*/

#include "S_5_Lock_History_doAction.h"
//#include "S_2_Light_doChange.h"
#include "iid.h"

#include "app_main.h"
#include "lock_history.h"

/**
 * 将Action调用转换为强类型的函数调用。
 */
static void A_5_1_History_Notify_Action_doInvoke(action_operation_t *o)
{
    // 检查输入参数个数
#if 1
    if (o->in->size != 1)
    {
        o->code = OPERATION_INVALID;
        return;
    }
#endif
    // 输出结果个数
    o->out->size = 0;

    // TODO: 调用真正的执行函数
    uint32_t start_time = o->in->arguments[0].value->data.number.ulongValue;
    lock_history_notify(start_time);

    o->code = OPERATION_OK;
}

void S_5_Lock_History_doAction(action_operation_t *o)
{
    switch (o->aiid)
    {
    case IID_5_1_History_Notify_Action:
        A_5_1_History_Notify_Action_doInvoke(o);
        break;

    default:
        o->code = OPERATION_INVALID;
        break;
    }
}
