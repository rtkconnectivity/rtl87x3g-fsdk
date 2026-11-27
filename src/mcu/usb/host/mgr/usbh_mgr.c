/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */
#include <string.h>
#include "pm.h"
#include "hal_usbh.h"
#include "usbh_core.h"
#include "usb_task.h"
#include "usb_utils.h"
#include "usbh_mgr_int.h"
#include "usbh_isr.h"
#include "pmu_api.h"


typedef enum
{
    USBH_MGR_MSG_UNDEFINED,
    USBH_MGR_MSG_START,
    USBH_MGR_MSG_STOP,

    USBH_MGR_MSG_SUSPEND,
    USBH_MGR_MSG_RESUME,

} T_USBH_MGR_MSG;

typedef struct _usbh_mgr_cb_item
{
    struct _usbh_mgr_cb_item *p_next;
    T_USBH_MGR_EVT_MSK msk;
    USBH_MGR_CB cb;
} T_USBH_MGR_CB_ITEM;

static T_USB_UTILS_LIST g_usbh_mgr_cb_list;
static T_USBH_MGR_PORT_STATE g_usbh_mgr_port_state = USBH_MGR_PORT_STATE_PDN;

RAM_TEXT_SECTION
int usbh_mgr_state_set(T_USBH_MGR_PORT_STATE state, uint32_t opt)
{
    if (state != g_usbh_mgr_port_state)
    {
        USB_PRINT_INFO2("usbh_mgr_state_set, pre:%d, new:%d", g_usbh_mgr_port_state, state);
        g_usbh_mgr_port_state = state;

        T_USBH_MGR_EVT_PARAM evt_param;
        memset(&evt_param, 0, sizeof(T_USBH_MGR_EVT_PARAM));
        evt_param.port_state.state = state;
        /*reset done*/
        if (state == USBH_MGR_PORT_STATE_DEV_RESET_DONE)
        {
            evt_param.port_state.info.speed = (uint8_t)opt;
        }
        usbh_mgr_evt_dispatch(USBH_MGR_EVT_PORT_STATE_CHANGED, &evt_param);
    }

    return ESUCCESS;
}

static int usbh_mgr_do_suspend(void)
{
    if (usbh_mgr_state_get() > USBH_MGR_PORT_STATE_PDN &&
        usbh_mgr_state_get() != USBH_MGR_PORT_STATE_SUSPENDED)
    {
        usbh_mgr_state_set(USBH_MGR_PORT_STATE_SUSPENDED, 0);
        usbh_suspend();
        hal_usbh_port_suspend();
    }

    return 0;
}

int usbh_mgr_do_resume(T_USBH_MGR_SUSPEND_EXIT_REASON reason)
{
    int s = 0;

    USB_UTILS_CRITICAL_ENTER(s);
    if (usbh_mgr_state_get() == USBH_MGR_PORT_STATE_SUSPENDED)
    {
        uint32_t actual_mhz = 0;
        pm_usb_freq_set(140 * 2, &actual_mhz);
        hal_usbh_port_resume(reason == T_USBH_MGR_SUSPEND_EXIT_REASON_LOCAL_WAKEUP);
        usbh_resume();
    }
    USB_UTILS_CRITICAL_EXIT(s);

    return 0;
}

static int usbh_mgr_msg_handle(T_USB_TASK_MSG *usb_msg)
{
    T_USBH_MGR_MSG type = (T_USBH_MGR_MSG)usb_msg->type;
    switch (type)
    {
    case USBH_MGR_MSG_START:
        {
            if (usbh_mgr_state_get() == USBH_MGR_PORT_STATE_PDN)
            {
                uint32_t actual_mhz = 0;
                pm_usb_freq_set(140 * 2, &actual_mhz);
#if defined(CONFIG_SOC_SERIES_RTL87X3G)
                pmu_vcore2_pon_domain_enable(PMU_USB);
#endif
                hal_usbh_init();
                hal_usbh_phy_power_on();
                usbh_mgr_state_set(USBH_MGR_PORT_STATE_POWERED, 0);
                hal_usbh_mac_init();
                usbh_isr_enable();
            }

        }
        break;

    case USBH_MGR_MSG_STOP:
        {
            if (usbh_mgr_state_get() > USBH_MGR_PORT_STATE_PDN)
            {
                usbh_isr_disable();
                /* Set PDN before mac_deinit: the state-set synchronously
                 * dispatches to usbh_core's usbh_mgr_evt_handle(), which runs
                 * detach while the device/controller are still up (each channel
                 * gets an in-place inline nuke in usb_hc_channel_free). */
                usbh_mgr_state_set(USBH_MGR_PORT_STATE_PDN, 0);
                hal_usbh_mac_deinit();
                hal_usbh_phy_power_down();
                hal_usbh_deinit();
            }
        }
        break;

    case USBH_MGR_MSG_SUSPEND:
        {
            if (usbh_mgr_state_get() > USBH_MGR_PORT_STATE_PDN)
            {
                usbh_mgr_do_suspend();
            }
        }
        break;

    case USBH_MGR_MSG_RESUME:
        {
            if (usbh_mgr_state_get() == USBH_MGR_PORT_STATE_SUSPENDED)
            {
                T_USBH_MGR_SUSPEND_EXIT_REASON reason =
                    (T_USBH_MGR_SUSPEND_EXIT_REASON)usb_msg->var[0];
                usbh_mgr_do_resume(reason);
            }
        }
        break;

    default:
        break;
    }
    USB_PRINT_INFO1("usbh_mgr_msg_handle %d", type);
    return 0;
}

void usbh_mgr_lpm_store(void)
{
    USB_PRINT_INFO0("usbh_mgr_lpm_store");
}

void usbh_mgr_lpm_restore(void)
{
    USB_PRINT_INFO0("usbh_mgr_lpm_restore");
    T_USBH_MGR_SUSPEND_EXIT_REASON reason = hal_usbh_wakeup_status_get() ?
                                            T_USBH_MGR_SUSPEND_EXIT_REASON_REMOTE_WAKEUP : T_USBH_MGR_SUSPEND_EXIT_REASON_LOCAL_WAKEUP;

    //if(hal_usbh_wakeup_status_get())
    if (usbh_mgr_state_get() == USBH_MGR_PORT_STATE_SUSPENDED &&
        (reason == T_USBH_MGR_SUSPEND_EXIT_REASON_REMOTE_WAKEUP))
    {
        usbh_isr_nvic_enable();
        usbh_mgr_do_resume(reason);
    }
}

RAM_TEXT_SECTION
T_USBH_MGR_PORT_STATE usbh_mgr_state_get(void)
{
    return g_usbh_mgr_port_state;
}

static bool usbh_mgr_lpm_mode_valid(void)
{
    bool ret = false;
#if defined(CONFIG_SOC_SERIES_RTL87X3G)
    ret = ((power_mode_get() == POWER_LPS_MODE) || (power_mode_get() == POWER_DLPS_MODE));
#endif
    return ret;
}

bool usbh_mgr_lpm_check(void)
{
    if ((usbh_mgr_state_get() == USBH_MGR_PORT_STATE_SUSPENDED && usbh_mgr_lpm_mode_valid()) ||
        usbh_mgr_state_get() == USBH_MGR_PORT_STATE_PDN)
    {
        return true;
    }

    return false;
}

void usbh_mgr_pm_cbs_register(void)
{
    power_check_cb_register(usbh_mgr_lpm_check);// register cb
    power_stage_cb_register(usbh_mgr_lpm_store, POWER_STAGE_STORE);
    power_stage_cb_register(usbh_mgr_lpm_restore, POWER_STAGE_RESTORE);// register cb
}

int usbh_mgr_init(void)
{
    USB_UTILS_LIST_INIT(&g_usbh_mgr_cb_list);
    usbh_init();
    usbh_mgr_pm_cbs_register();
    usb_task_create();
    usb_task_msg_handler_register(USB_TASK_MSG_GROUP_HOST_MGR, usbh_mgr_msg_handle);
    usb_task_msg_handler_register(USB_TASK_MSG_GROUP_HOST_HAL, usbh_isr_msg_handle);

    return 0;
}

int usbh_mgr_deinit(void)
{
    T_USBH_MGR_CB_ITEM *item = NULL;
    int s = 0;

    /* Reverse of usbh_mgr_init(). The hardware must already be stopped
     * (usbh_mgr_stop() -> state PDN) before the software teardown below. */

    usb_task_msg_handler_unregister(USB_TASK_MSG_GROUP_HOST_MGR);
    usb_task_msg_handler_unregister(USB_TASK_MSG_GROUP_HOST_HAL);

    /* TODO: unregister the power-manager callbacks registered in
     * usbh_mgr_pm_cbs_register(). The pm module currently exposes no
     * power_check_cb_unregister / power_stage_cb_unregister API, so the
     * mirror of usbh_mgr_pm_cbs_register() cannot be completed here. */

    usbh_deinit();

    /* Free the event-callback subscription list. */
    USB_UTILS_CRITICAL_ENTER(s);
    USB_UTILS_LIST_FOREACH(&g_usbh_mgr_cb_list, T_USBH_MGR_CB_ITEM *, item)
    {
        USB_UTILS_LIST_REMOVE(&g_usbh_mgr_cb_list, item);
        common_ram_free(item);
    }
    USB_UTILS_CRITICAL_EXIT(s);

    return 0;
}

int usbh_mgr_start(void)
{
    T_USB_TASK_MSG msg = {.group = USB_TASK_MSG_GROUP_HOST_MGR, .type = USBH_MGR_MSG_START, };
    usb_task_msg_send(&msg);
    return 0;
}

int usbh_mgr_stop(void)
{
    T_USB_TASK_MSG msg = {.group = USB_TASK_MSG_GROUP_HOST_MGR, .type = USBH_MGR_MSG_STOP, };
    usb_task_msg_send(&msg);
    return 0;
}

int usbh_mgr_suspend(void)
{
    T_USB_TASK_MSG msg = {.group = USB_TASK_MSG_GROUP_HOST_MGR, .type = USBH_MGR_MSG_SUSPEND, };
    usb_task_msg_send(&msg);
    return 0;
}

int usbh_mgr_resume_req(T_USBH_MGR_SUSPEND_EXIT_REASON reason)
{
    T_USB_TASK_MSG msg = {.group = USB_TASK_MSG_GROUP_HOST_MGR, .type = USBH_MGR_MSG_RESUME, };
    msg.var[0] = (uint32_t)reason;
    usb_task_msg_send(&msg);
    return 0;
}

int usbh_mgr_resume(void)
{
    return usbh_mgr_resume_req(T_USBH_MGR_SUSPEND_EXIT_REASON_LOCAL_WAKEUP);
}

int usbh_mgr_cb_register(T_USBH_MGR_EVT_MSK evt_msk, USBH_MGR_CB cb)
{
    int s = 0;
    T_USBH_MGR_CB_ITEM *item = common_ram_alloc(sizeof(T_USBH_MGR_CB_ITEM));

    if (item)
    {
        item->msk.d32 = evt_msk.d32;
        item->cb = cb;
        USB_UTILS_CRITICAL_ENTER(s);
        USB_UTILS_LIST_INSERT_TAIL(&g_usbh_mgr_cb_list, item);
        USB_UTILS_CRITICAL_EXIT(s);
    }

    return 0;
}

int usbh_mgr_cb_unregister(USBH_MGR_CB cb)
{
    T_USBH_MGR_CB_ITEM *item = NULL;
    int s = 0;

    USB_UTILS_CRITICAL_ENTER(s);
    USB_UTILS_LIST_FOREACH(&g_usbh_mgr_cb_list, T_USBH_MGR_CB_ITEM *,  item)
    {
        if (item->cb == cb)
        {
            USB_UTILS_LIST_REMOVE(&g_usbh_mgr_cb_list, item);
            USB_UTILS_CRITICAL_EXIT(s);
            common_ram_free(item);
            return 0;
        }
    }
    USB_UTILS_CRITICAL_EXIT(s);

    return 0;
}

RAM_TEXT_SECTION
int usbh_mgr_evt_dispatch(T_USBH_MGR_EVT evt, T_USBH_MGR_EVT_PARAM *param)
{
    T_USBH_MGR_CB_ITEM *item = NULL;
    USBH_MGR_CB cb = NULL;
    int s = 0;

    USB_UTILS_CRITICAL_ENTER(s);
    USB_UTILS_LIST_FOREACH(&g_usbh_mgr_cb_list, T_USBH_MGR_CB_ITEM *,  item)
    {
        cb = item->cb;
        USB_UTILS_CRITICAL_EXIT(s);
        if ((item->msk.d32 & (1 << evt)) && cb)
        {
            cb(evt, param);
        }
        USB_UTILS_CRITICAL_ENTER(s);
    }
    USB_UTILS_CRITICAL_EXIT(s);

    return 0;
}
