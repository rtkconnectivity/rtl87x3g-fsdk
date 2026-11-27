/**
* Copyright (C) 2013-2015
*
* @file   S_12_Video_Doorbell_doAction.c
*
* @remark
*
*/

#include <time.h>
#include "S_12_Video_Doorbell_doAction.h"
#include "iid.h"

#include "app_main.h"
#include "lock_operation.h"


static void A_12_3_Video_Doorbell_doInvoke(action_operation_t *o)
{
#if 0
    if (o->in->size != 2)
    {
        o->code = OPERATION_INVALID;
        return;
    }
#endif
    o->out->size = 0;

    o->code = OPERATION_OK;
}

void S_12_Video_Doorbell_doAction(action_operation_t *o)
{
    switch (o->aiid)
    {
    case IID_12_3_Wake_Up:
        A_12_3_Video_Doorbell_doInvoke(o);
        break;

    default:
        o->code = OPERATION_INVALID;
        break;
    }
}
