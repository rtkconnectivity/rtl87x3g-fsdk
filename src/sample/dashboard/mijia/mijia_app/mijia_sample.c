/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if (CONFIG_REALTEK_APP_DASHBOARD_WITH_MIJIA_SUPPORT == 1)
#include "trace.h"
#include "miio_user_api.h"
#include "mible_log.h"
#include "mijia_profiles/stdio_service_server.h"

#include "mible_mcu.h"

#include "time.h"
#include "errno.h"
#include "ble_conn.h"
#include "rtk_common.h"
#include "rtc_calendar.h"
#include "gap_conn_le.h"
#include "app_mmi.h"
#include "board.h"
#include "app_cmd.h"
#include "app_report.h"

#if (MI_PID_7676||MI_PID_463||MI_PID_13996)
#if MI_BLE_MSC_ENABLE
#include "on_property_set.h"
#include "on_property_get.h"
#include "on_action_invoke.h"
#include "S_2_Lock_doChange.h"
#include "S_2_Lock_doEvent.h"
#include "hal_gpio.h"
#include "rtl876x.h"
#endif
#endif

#if (HAVE_MSC == 0) //MSC: Mijia Secure Chip
#include "standard_auth/mible_standard_auth.h"
#else
#include "secure_auth/mible_secure_auth.h"
extern uint32_t s_otp_refresh_interval;
#endif

#define TEST_GATT_SPEC                  1
#define TEST_PERIOD_REPORT              1
#define TEST_STDIO_SERVICE              1
#define TEST_OBJ_PERIOD_ADV             0

/* NOTE: advertise will close after 30min if unreg.
 */
#define MIBEACON_ADV_TIMEOUT            (30*60*1000)
#define MIBEACON_ADV_ON                 (0xFFFFFFFF)
#define MIBEACON_ADV_OFF                (0)

uint32_t key_id, key_create_time;
static void *m_bindconfirm_timer = NULL;
extern void user_record_init(void);


/* YOUR_JOB: Select OOB methods in custom_mi_config.h(NUMPAD_INPUT or QR_CODE_OUT or both).
 * You will receive SCHD_EVT_OOB_REQUEST event and
 * Use mi_schd_oob_rsp() to response oob info.
 * NOTE: demo use uart input & static qr_code(should be random for each device)
 */
bool need_kbd_input = false;
uint8_t is_msc_exist = 1;
static const uint8_t qr_code[16] =
{
    0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae, 0xaf,
};

/* YOUR_JOB: Must Select at least 1 support method (default DEV_INFO_HARDWARE_VERSION).
 * You can select DEV_INFO_NEW_SN for every device
 */



static const uint8_t support_devinfo[] =
{
#if MI_MCU_CMD_ENABLE
    DEV_INFO_MCU_VERSION,
#endif
    DEV_INFO_HARDWARE_VERSION,
    DEV_INFO_NEW_SN,
};

static uint16_t mi_connect_handle = 0xFFFF;    /**< Handle of the current connection. */
static void bind_confirm_timeout(void *p_context);
extern void user_record_clear(void);
extern void time_correction(time_t new_time);

static void user_devinfo_callback(dev_info_type_t type, dev_info_t *buf)
{
    switch (type)
    {
    case DEV_INFO_SUPPORT:
        buf->len = sizeof(support_devinfo);
        memcpy(buf->buff, support_devinfo, buf->len);
        break;
    case DEV_INFO_NEW_SN:
        buf->len = strlen("123456789/123456789/123456789/123456789/123456789/123456789/12");
        memcpy(buf->buff, "123456789/123456789/123456789/123456789/123456789/123456789/12", buf->len);
        break;
    case DEV_INFO_HARDWARE_VERSION:
        buf->len = strlen("RTL877EWP");
        memcpy(buf->buff, "RTL877EWP", buf->len);
        break;
    default:
        buf->code = MI_ERR_NOT_FOUND;
        return;
    }
    buf->code = MI_SUCCESS;
    return;
}

static void bind_confirm_timeout(void *p_context)
{
    MI_LOG_WARNING("bind confirm bit clear.\n");
    miio_ble_user_adv_init(0);
}

#if PRODUCT_ID == 4611
static void enqueue_new_objs(void)
{
    static float temp = 0.0f;
    static float hum = 0.0f;
    static int8_t  battery;

    temp = temp < 50.0f ? temp + 1.0f : -50.0f;
    hum = hum < 100.0f ? hum + 1.0f : 0.0f;
    battery = battery < 100 ? battery + 1 : 0;
    /*
        miio_ble_obj_enque(MI_STA_TEMPERATURE, sizeof(temp), &temp, 0);
        miio_ble_obj_enque(MI_STA_HUMIDITY, sizeof(hum), &hum, 0);
        miio_ble_obj_enque(MI_STA_BATTERY, sizeof(battery), &battery, 0);
    */
    miio_ble_property_changed(2, 1003, property_value_new_uchar(battery), 0);
    miio_ble_property_changed(3, 1001, property_value_new_float(temp), 0);
    miio_ble_property_changed(3, 1008, property_value_new_float(hum), 1);

    miio_ble_event_occurred(2, 1001, NULL, 0);
    /*
        arguments_t *newArgs = arguments_new();
        newArgs->size = 5;
        newArgs->arguments[0].piid = 1;
        newArgs->arguments[0].value = property_value_new_uchar(2);
        newArgs->arguments[1].piid = 2;
        newArgs->arguments[1].value = property_value_new_uchar(2);
        newArgs->arguments[2].piid = 3;
        newArgs->arguments[2].value = property_value_new_uchar(2);
        newArgs->arguments[3].piid = 5;
        newArgs->arguments[3].value = property_value_new_ushort(0);
        newArgs->arguments[4].piid = 6;
        newArgs->arguments[4].value = property_value_new_ulong(1642680475);//mible_systime_utc_get());//1642680475);
        miio_ble_event_occurred(2, 1020, newArgs, 1);
    */
}
#endif

#if TEST_OBJ_PERIOD_ADV
void on_property_get_by_objid(property_operation_obj_t *o)
{
    static float temp = 0.0f, hum = 0.0f;
    uint8_t siid = (o->obj_id & 0x3C00) >> 10;
    uint16_t piid = (o->obj_id & 0x01FF) + 1000;

    if (siid == 3 && piid == 1001)
    {
        temp = temp < 50.0f ? temp + 0.1f : -50.0f;
        *(o->len) = sizeof(temp);
        memcpy(o->value, &temp, sizeof(temp));
        o->code = 0;
    }
    else if (siid == 3 && piid == 1008)
    {
        hum = hum < 100.0f ? hum + 1.0f : 0.0f;
        *(o->len) = sizeof(hum);
        memcpy(o->value, &hum, sizeof(hum));
        o->code = 0;
    }
    else
    {
        o->code = -4004;
    }

    MI_LOG_INFO("[on_property_get_by_objid] obj_id 0x%04X\n", o->obj_id);
}
#endif

#if TEST_GATT_SPEC
const char *str1 = "Hi, Susan, We re throwing a surprise party for Xiaomings birthday. \
As scheduled, all the classmates in our class will gather at the Students  Centre at \
8 pm this Friday evening to celebrate Xiaoming s birthday. We would feel much honored \
if you could come and enjoy it, which is to finish at 9, lasting an hour. As the party \
starts, we will light the candles and sing Happy Birthday for him. Then the birthday \
cake will be presented and cut for all of us to enjoy, following which we ll sing songs \
and play some small games. What s more, as a surprise, we ll all prepare some secret \
birthday gifts for him, and it ll be great to see how surprised he will be seeing the \
gifts. As it s a surprise party, he will know nothing about it beforehand, and we do hope\
that you could manage to attend it. Looking forward to your coming. Yours Li Hua";
#if MI_BLE_MSC_ENABLE

#else
void on_property_set(property_operation_t *o)
{
    MI_LOG_INFO("[on_property_set] siid %d, piid %d\n", o->siid, o->piid);

    if (o->value == NULL)
    {
        o->code = OPERATION_ERROR_VALUE;
        MI_LOG_ERROR("value is NULL\n");
        return;
    }

    if (o->value->data.number.integerValue)
    {
        //set_led_red(true);
    }
    else
    {
        //set_led_red(false);
    }
    o->code = 0;
}
void on_property_get(property_operation_t *o)
{
    MI_LOG_INFO("[on_property_get] siid %d, piid %d\n", o->siid, o->piid);
    if (o->siid == 1)
    {
        o->value = property_value_new_string(str1);
    }
    else
    {
        o->value = property_value_new_float(123.45f);
    }
}
void on_action_invoke(action_operation_t *o)
{
//    static bool led_state = false;
    MI_LOG_INFO("[on_action_invoke] siid %d, aiid %d, in props %d\n", o->siid, o->aiid, o->in->size);
//    set_led_red(led_state);
//    led_state = !led_state;
    o->code = 0;

    o->out->size = 3;
    o->out->arguments[0].piid = 1;
    o->out->arguments[0].value = property_value_new_uchar(80);
    o->out->arguments[1].piid = 2;
    o->out->arguments[1].value = property_value_new_float(-12.3f);
    o->out->arguments[2].piid = 3;
    o->out->arguments[2].value = property_value_new_string("abcdefg12345");
}
#endif

#if (MI_PID_7676 || MI_PID_13996)
static void enqueue_unlock_events(void)
{
    arguments_t *newArgs = arguments_new();
    newArgs->size = 5;
    newArgs->arguments[0].piid = 1;
    newArgs->arguments[0].value = property_value_new_uchar(2);
    newArgs->arguments[1].piid = 2;
    newArgs->arguments[1].value = property_value_new_uchar(2);
    newArgs->arguments[2].piid = 3;
    newArgs->arguments[2].value = property_value_new_uchar(2);
    newArgs->arguments[3].piid = 5;
    newArgs->arguments[3].value = property_value_new_ushort(0);
    newArgs->arguments[4].piid = 6;
    newArgs->arguments[4].value = property_value_new_ulong(
                                      1642680475);//mible_systime_utc_get());//1642680475);
    miio_ble_event_occurred(2, 1020, newArgs, 1);

    miio_ble_property_changed(3, 1021, property_value_new_uchar(4), 0);
}

static void enqueue_lock_events(void)
{
    arguments_t *newArgs = arguments_new();
    newArgs->size = 5;
    newArgs->arguments[0].piid = 1;
    newArgs->arguments[0].value = property_value_new_uchar(3);
    newArgs->arguments[1].piid = 2;
    newArgs->arguments[1].value = property_value_new_uchar(16);
    newArgs->arguments[2].piid = 3;
    newArgs->arguments[2].value = property_value_new_uchar(1);
    newArgs->arguments[3].piid = 5;
    newArgs->arguments[3].value = property_value_new_ushort(16384);
    newArgs->arguments[4].piid = 6;
    newArgs->arguments[4].value = property_value_new_ulong(
                                      1642680192);//mible_systime_utc_get());//1642680192);
    miio_ble_event_occurred(2, 1020, newArgs, 1);

    miio_ble_property_changed(3, 1021, property_value_new_uchar(1), 0);
}
#endif

#if 0
static void enqueue_custom_events(void)
{
    arguments_t *newArgs = arguments_new();
    newArgs->size = 2;
    newArgs->arguments[0].piid = 4;
    newArgs->arguments[0].value = property_value_new_uchar(3);
    newArgs->arguments[1].piid = 6;
    newArgs->arguments[1].value = property_value_new_ulong(time(NULL));//mible_systime_utc_get());
    miio_ble_event_occurred(2, 1007, newArgs, 1);

    newArgs = arguments_new();
    newArgs->size = 1;
    newArgs->arguments[0].piid = 1;
    newArgs->arguments[0].value = property_value_new_uchar(255);
    miio_ble_event_occurred(6, 1022, newArgs, 0);

    newArgs = arguments_new();
    newArgs->size = 0;
    miio_ble_event_occurred(5, 1006, newArgs, 0);

    miio_ble_property_changed(4, 1003, property_value_new_uchar(100), 0);
    miio_ble_property_changed(6, 1018, property_value_new_uchar(50), 0);
}
#endif

void gatt_prop()
{
    if (mi_connect_handle != 0xFFFF)
    {
        //3-1021 Door state, 4-1003 Battery, 6-1018 Custom property
//    miio_gatt_properties_changed(3, 1021, property_value_new_uchar(0));
//    miio_gatt_properties_changed(4, 1003, property_value_new_uchar(100));
//    miio_gatt_properties_changed(6, 1018, property_value_new_uchar(50));
        miio_gatt_property_changed(1, 2, property_value_new_uchar(80));
        miio_gatt_property_changed(2, 4, property_value_new_float(-12.3f));
        miio_gatt_property_changed(3, 6, property_value_new_string("abcdefg1234567!"));

        properties_t newProps[5];
        newProps[0].siid = 1; newProps[0].piid = 2;
        newProps[0].value = property_value_new_uchar(80);
        newProps[1].siid = 1; newProps[1].piid = 2;
        newProps[1].value = property_value_new_uchar(100);
        newProps[2].siid = 2; newProps[2].piid = 4;
        newProps[2].value = property_value_new_float(-12.3f);
        newProps[3].siid = 2; newProps[3].piid = 4;
        newProps[3].value = property_value_new_float(23.4f);
        newProps[4].siid = 3; newProps[4].piid = 6;
        newProps[4].value = property_value_new_string(str1);
        miio_gatt_properties_changed(5, newProps);
    }
}

void gatt_event()
{
    if (mi_connect_handle != 0xFFFF)
    {
        //5-1006 Door Ring
        miio_gatt_event_occurred(5, 1006, NULL);
        //2-1007 Lock abnormal
        arguments_t *newArgs = arguments_new();
        newArgs->size = 2;
        newArgs->arguments[0].piid = 4;
        newArgs->arguments[0].value = property_value_new_uchar(3);
        newArgs->arguments[1].piid = 6;
        newArgs->arguments[1].value = property_value_new_string("abcdefghijklmnopqrstuvwxyz1234567890!!!");
        miio_gatt_event_occurred(2, 1007, newArgs);
    }
}
#endif

#if TEST_PERIOD_REPORT
static void *m_poll_timer = NULL;
static void poll_timer_handler(void *p_context)
{
#if (MI_PID_7676 || MI_PID_13996)
    static int8_t  battery = 0;
    battery = battery < 100 ? battery + 1 : 0;
    // report battery level
    miio_ble_property_changed(6, 1003, property_value_new_uchar(battery), 0);
#elif MI_PID_4611
    enqueue_new_objs();
#elif MI_PID_25792
    static int8_t  battery = 0;
    battery = battery < 100 ? battery + 1 : 0;
    // report battery level
    miio_ble_property_changed(5, 1003, property_value_new_uchar(battery), 0);
#else
    gatt_event();
#endif

#if 1
    static uint32_t report_times = 0;
    report_times++;
    if (report_times >= 1000)
    {
        //stop timer
        report_times = 0;
        miio_timer_stop(m_poll_timer);
    }
#endif
}
#endif


#if TEST_STDIO_SERVICE
void stdio_rx_handler(uint8_t *p, uint8_t l)
{
    int err = errno;
    /* RX plain text (It has been decrypted) */
    MI_LOG_INFO("RX raw data\n");
    MI_LOG_HEXDUMP(p, l);

    /* TX plain text (It will be encrypted before send out.) */
    err = stdio_tx(p, l);
    MI_ERR_CHECK(err);
}
#endif

void mi_schd_event_handler(schd_evt_t *p_event)
{
    MI_LOG_INFO("USER CUSTOM CALLBACK RECV EVT ID %d\n", p_event->id);
    switch (p_event->id)
    {
    case SCHD_EVT_OOB_REQUEST:
        {
            MI_LOG_INFO("App selected IO cap is 0x%04X\n", p_event->data.IO_capability);
            switch (p_event->data.IO_capability)
            {
            case 0x0001:
                need_kbd_input = true;
                MI_LOG_INFO(MI_LOG_COLOR_GREEN "Please input your pair code ( MUST be 6 digits ) : \n");
                break;

            case 0x0080:
                mi_schd_oob_rsp(qr_code, 16);
                MI_LOG_INFO(MI_LOG_COLOR_GREEN "Please scan device QR code.\n");
                break;
            }
        }
        break;
    case SCHD_EVT_KEY_DEL_FAIL:
    case SCHD_EVT_KEY_DEL_SUCC:
        miio_system_reboot();
        break;

    case SCHD_EVT_REG_SUCCESS:
        // device has been reg.
#if MI_PID_7676
        time_correction(p_event->data.utc_time);
#endif
        miio_ble_user_adv_init(0);
        miio_ble_user_adv_start(500);
        miio_ble_set_adv_timeout(MIBEACON_ADV_ON);
        break;

    case SCHD_EVT_KEY_FOUND:
        {
            miio_ble_user_adv_init(0);
            miio_ble_user_adv_start(500);
            miio_ble_set_adv_timeout(MIBEACON_ADV_ON);
        } break;

    case SCHD_EVT_KEY_NOT_FOUND:
        {
            miio_ble_user_adv_init(0);
            miio_ble_user_adv_start(100);
            miio_ble_set_adv_timeout(MIBEACON_ADV_TIMEOUT);
        } break;

    case SCHD_EVT_ADMIN_LOGIN_SUCCESS:
        {
            key_id = 0;
        } break;
    case SCHD_EVT_RELOGIN_START:
        {
            MI_LOG_INFO("SCHD_EVT_RELOGIN_START");
        } break;

#if MI_BLE_MSC_ENABLE
    case SCHD_EVT_SHARE_LOGIN_SUCCESS:
        {
            key_id = p_event->data.user_info.key_id;
            key_create_time = p_event->data.user_info.create_time;
        } break;
#endif

    default:
        break;
    }
}

static void gap_event_handler(mible_gap_evt_t evt, mible_gap_evt_param_t *param)
{
    switch (evt)
    {
    case MIBLE_GAP_EVT_CONNECTED:
        mi_connect_handle = param->conn_handle;
        break;
    case MIBLE_GAP_EVT_DISCONNECT:
        mi_connect_handle = 0xFFFF;
        break;
    default:
        break;
    }
}

static bool first_recvd = false;

bool get_is_fisrt_recvd(void)
{
    if (first_recvd == false)
    {
        MI_LOG_INFO("get_is_fisrt_recvd is %d\n", first_recvd);
    }
    return first_recvd;
}

void set_is_fisrt_recvd(bool state)
{
    MI_LOG_INFO("set_is_fisrt_recvd to %d\n", state);
    first_recvd = state;
}

static void *m_dfu_disc_timer = NULL;
static void dfu_disc_timer_handler(void *p_context)
{
    MI_LOG_INFO("disconnect mijia link\n");
    le_disconnect(mible_gap_get_mijia_conn_id());
}

static void app_dfu_callback(mible_dfu_state_t state, mible_dfu_param_t *param)
{
    switch (state)
    {
    case MIBLE_DFU_STATE_START:
        ble_set_prefer_conn_param(mible_gap_get_mijia_conn_id(), 12, 12, 0, 500); //15ms
        set_is_fisrt_recvd(false);
#if F_APP_SHOW_DFU_PROGRESS
        mible_update_ota_progress(DFU_STATE_STARTED, 0);
#endif
        MI_LOG_INFO("fragment size is %d\n", param->start.fragment_size);
        break;
    case MIBLE_DFU_STATE_UPGRADE_STATUS:
        MI_LOG_INFO("upgrad status is %x\n", param->upgrade_status.req);
        param->upgrade_status.rsp = param->upgrade_status.req;
        break;
    case MIBLE_DFU_STATE_TRANSFER:
        MI_LOG_INFO("last fragment index is %d\n", param->trans.last_index);
        break;
    case MIBLE_DFU_STATE_VERIFY:
        MI_LOG_INFO("verify result is %d\n", param->verify.value);
        if (param->verify.value == 0)
        {
#if F_APP_BLE_HID_DEVICE_SUPPORT
            // if the device supports HID, the phone cannot disconnect the link when all dfu data
            // are received.
            miio_timer_start(m_dfu_disc_timer, 500, NULL);
#endif
        }
        break;
    case MIBLE_DFU_STATE_SWITCH:
        MI_LOG_INFO("switch to new firmware\n");
        break;
    case MIBLE_DFU_STATE_CANCEL:
        ble_set_prefer_conn_param(mible_gap_get_mijia_conn_id(), 24, 24, 0, 200); //30ms
        MI_LOG_INFO("the sequence is canceled\n");
#if F_APP_SHOW_DFU_PROGRESS
        mible_update_ota_progress(DFU_STATE_IDLE, 0);
#endif
        break;
    default:
        MI_LOG_INFO("state of DFU is unknown %d\n", state);
        break;
    }
#if MI_MCU_CMD_ENABLE
    rtk_mcu_status(state, param);
#endif
}

void app_mijia_sample_handle_cmd(uint8_t app_idx, uint8_t cmd_path, uint8_t *cmd_ptr,
                                 uint16_t cmd_len, uint8_t *ack_pkt)
{
    uint16_t cmd_id = (uint16_t)(cmd_ptr[0] | (cmd_ptr[1] << 8));

    APP_PRINT_TRACE3("app_mijia_sample_handle_cmd: cmd_id 0x%04x, cmd_len 0x%04x, cmd_path %u",
                     cmd_id, cmd_len, cmd_path);


    switch (cmd_id)
    {
    case CMD_MIJIA_INPUT_OOB:
        {
            uint8_t oob[7] = {0};
            memcpy(oob, &cmd_ptr[2], 6);
            mi_schd_oob_rsp(oob, 6);
            APP_PRINT_TRACE1("OOB Input: %s\n", TRACE_BINARY(6, oob));
            app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);
        }
        break;

    case CMD_MIJIA_GET_OTP:
        {
#if MI_BLE_MSC_ENABLE
            struct
            {
                uint16_t cmd_id;
                uint32_t interval;
            } __attribute__((packed)) *cmd = (__typeof__(cmd))cmd_ptr;

            uint32_t refresh_interval = cmd->interval;
            s_otp_refresh_interval = refresh_interval;
            mi_otp_t otp = {0};
            mi_otp_t last_otp = {0};
            if (get_mi_one_time_passwd_by_keyid(key_id, key_create_time, s_otp_refresh_interval, time(NULL),
                                                &otp,
                                                &last_otp) != 0)
            {
                ack_pkt[2] = CMD_SET_STATUS_PROCESS_FAIL;
            }
            app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);
            struct
            {
                uint8_t key_id;
                uint32_t time;
                uint32_t otp[8];
                uint32_t otp_last[8];
            } __attribute__((packed)) rpt = {};

            rpt.key_id = key_id;
            rpt.time = (uint32_t)time(NULL);
            for (uint8_t i = 0; i < 8; i++)
            {
                rpt.otp[i] = otp[i] % 100000000;
                rpt.otp_last[i] = last_otp[i] % 100000000;
            }
            app_report_event(cmd_path, EVENT_MIJIA_OTP, app_idx, (uint8_t *)&rpt, sizeof(rpt));
#else
            ack_pkt[2] = CMD_SET_STATUS_SCENARIO_ERROR;
            app_cmd_set_event_ack(cmd_path, app_idx, ack_pkt);
#endif
        }
        break;

    default:
        break;
    }
}

void app_mijia_sample_handle_action(uint8_t action)
{
    uint32_t mi_reg_state = get_mi_reg_stat();
    APP_PRINT_INFO2("app_mijia_sample_handle_action: action %d, mi_reg_state %d", action, mi_reg_state);

    switch (action)
    {
    case MMI_MIJIA_KEY1_SHORT_PRESS:
        if (mi_reg_state)
        {
#if (MI_PID_7676 || MI_PID_13996)
            enqueue_unlock_events();
#elif PRODUCT_ID == 4611
            enqueue_new_objs();
#else
#if TEST_GATT_SPEC
            gatt_event();
            gatt_prop();
#endif
#endif
        }
        break;

    case MMI_MIJIA_KEY1_LONG_PRESS:
        if (mi_reg_state)
        {
#if TEST_PERIOD_REPORT
            uint32_t delay_ms = 10000;
            MI_LOG_INFO("start object adv after %d ms\n", delay_ms);
            miio_timer_start(m_poll_timer, 10000, NULL);
#endif
        }
        break;
    case MMI_MIJIA_KEY1_2_CLICKS:
        {
#if MI_BLE_MSC_ENABLE
            mi_scheduler_start(SYS_MSC_SELF_TEST);
#endif
        }

        break;

    case MMI_MIJIA_KEY3_SHORT_PRESS:
#if (MI_PID_7676 || MI_PID_13996)
        enqueue_lock_events();
#endif
        break;
    case MMI_MIJIA_KEY3_LONG_PRESS:
        MI_LOG_INFO("reboot...\n");
        mi_scheduler_start(SYS_KEY_DELETE);
        //user_record_clear();
        mible_record_delete(RECORD_DFU_INFO);
        //mible_record_delete(0x01); //RECORD_DEV_ID = 0x01
        break;
    case MMI_MIJIA_KEY3_2_CLICKS:
        if (miio_ble_get_registered_state())
        {
            MI_LOG_INFO("restore...\n");
            mi_scheduler_start(SYS_KEY_DELETE);
            miio_ble_user_adv_init(0);
            miio_ble_user_adv_start(100);
        }
        else
        {
            miio_timer_start(m_bindconfirm_timer, 10000, NULL);
            miio_ble_user_adv_init(1);
        }
        break;
    default:
        break;
    }
}

#if MI_BLE_MSC_ENABLE
static const iic_config_t msc_iic_config =
{
    .scl_pin = MIJIA_SCL_PIN,
    .sda_pin = MIJIA_SDA_PIN,
    .freq = IIC_400K,
};

static int msc_pwr_manage(bool power_stat)
{
    if (power_stat == 1)
    {
        hal_gpio_set_level(MIJIA_PWR_PIN, GPIO_LEVEL_HIGH);

    }
    else
    {
        hal_gpio_set_level(MIJIA_PWR_PIN, GPIO_LEVEL_LOW);
    }

    MI_LOG_INFO("msc_pwr_manage msc_power %d\n", power_stat);

    return 0;
}
#endif

void mijia_sampe_rtc_init(void)
{
    T_UTC_TIME defut_utc_time;

    defut_utc_time.year = 2024;
    defut_utc_time.month = 3;
    defut_utc_time.day = 15;
    defut_utc_time.hour = 16;
    defut_utc_time.minutes = 15;
    defut_utc_time.seconds = 30;

    rtc_calendar_int(&defut_utc_time, 1);
}


void user_app_init(void)
{
#if MI_MCU_CMD_ENABLE
    /* init uart TX_PIN RX_PIN WAKE_PIN in rtk_uart.h */
    mible_mcu_init();
    miio_dfu_mcu_init();
#endif
#if TEST_PERIOD_REPORT
    miio_timer_create(&m_poll_timer, poll_timer_handler, MIBLE_TIMER_REPEATED);
#endif
    miio_timer_create(&m_dfu_disc_timer, dfu_disc_timer_handler, MIBLE_TIMER_SINGLE_SHOT);
    miio_timer_create(&m_bindconfirm_timer, bind_confirm_timeout, MIBLE_TIMER_SINGLE_SHOT);
    /* <!> mi_scheduler_init() must be called after ble_stack_init(). */

#if MI_BLE_MSC_ENABLE
    mible_libs_config_t config =
    {
        .msc_onoff        = msc_pwr_manage,
        .p_msc_iic_config = (void *) &msc_iic_config,
    };
    mi_scheduler_init(10, mi_schd_event_handler, &config);
#else
    mi_scheduler_init(10, mi_schd_event_handler, NULL);
#endif

#if (MI_PID_13996 || MI_PID_25792)
    set_mi_flag_relogin(true);
#endif

    MI_LOG_INFO("ZTEST: OOB_IO_CAP %d", OOB_IO_CAP);

    mi_scheduler_start(SYS_KEY_RESTORE);
    mible_gap_register(gap_event_handler);
    miio_dfu_callback_register(app_dfu_callback);

    mi_service_init();
    miio_system_info_callback_register(user_devinfo_callback);
#if TEST_OBJ_PERIOD_ADV
    miio_ble_user_callback_register(on_property_get_by_objid, 2000);
    miio_ble_period_spec_property_add(3, 1001);
    miio_ble_period_spec_property_add(3, 1008);
#endif
#if TEST_STDIO_SERVICE
    stdio_service_init(stdio_rx_handler);
#endif
#if TEST_GATT_SPEC
    miio_gatt_spec_init(on_property_set, on_property_get, on_action_invoke, 1024, 16);
#endif

    miio_ble_user_adv_init(0);
    miio_ble_user_adv_start(100);
    //miio_ble_set_power_saving(0x03);
}

void user_app_main_thread(void)
{
    mi_schd_process();
    return;
}
#endif
