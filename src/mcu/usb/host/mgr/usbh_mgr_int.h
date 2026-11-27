/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */
#ifndef __USBH_MGR_INT_H__
#define __USBH_MGR_INT_H__
#include <stdint.h>
#include "usbh_mgr.h"

typedef enum
{
    T_USBH_MGR_SUSPEND_EXIT_REASON_LOCAL_WAKEUP,
    T_USBH_MGR_SUSPEND_EXIT_REASON_REMOTE_WAKEUP,
} T_USBH_MGR_SUSPEND_EXIT_REASON;

int usbh_mgr_evt_dispatch(T_USBH_MGR_EVT evt, T_USBH_MGR_EVT_PARAM *param);
int usbh_mgr_state_set(T_USBH_MGR_PORT_STATE state, uint32_t opt);

T_USBH_MGR_PORT_STATE usbh_mgr_state_get(void);
int usbh_mgr_resume_req(T_USBH_MGR_SUSPEND_EXIT_REASON reason);
int usbh_mgr_do_resume(T_USBH_MGR_SUSPEND_EXIT_REASON reason);
#endif
