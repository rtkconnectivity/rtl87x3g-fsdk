/**
* Copyright (C) 2013-2015
*
* @file   IID.h
*
* @remark
*
*/

#ifndef __IID_H__
#define __IID_H__

#define IID_1_DeviceInformation                         1
#define IID_1_1_Manufacturer                            1
#define IID_1_2_Model                                   2
#define IID_1_3_SerialNumber                            3
#define IID_1_4_FirmwareRevision                        4

//service
#define IID_2_Lock                                      2
//props
#define IID_2_1_Operation_Position                      1
#define IID_2_2_Operation_Method                        2
#define IID_2_3_Lock_Action                             3
#define IID_2_4_Abnormal_Condition                      4
#define IID_2_5_Operation_Id                            5
#define IID_2_6_Current_Time                            6
#define IID_2_7_Anti_Lock                               7
#define IID_2_8_Child_Lock                              8
#define IID_2_9_Button_Function                         9
#define IID_2_10_Away_Home_Mode                         10
#define IID_2_11_Two_Step_Verification                  11
#define IID_2_12_Door_Lock_Local_Settings               12
#define IID_2_13_Face_Unlock_Sensitivity                13
#define IID_2_14_Face_Unlock_Sleep_Time                 14
//action
#define IID_2_1_Ble_Unlock                              1
#define IID_2_2_Ble_Awake_Dev                           2
//event
#define IID_2_1007_Exception_Occurred                   1007
#define IID_2_1020_Lock_Event                           1020
//operation-position
#define IID_2_1_1_Indoor                                1
#define IID_2_1_2_Outdoor                               2
#define IID_2_1_3_NotTell                               3
//operation-method
#define IID_2_2_1_Mobile_Phone                          1
#define IID_2_2_2_Finger_Print                          2
#define IID_2_2_3_Password                              3
#define IID_2_2_4_NFC                                   4
#define IID_2_2_5_Face                                  5
#define IID_2_2_6_Lock_Key                              6
#define IID_2_2_7_On_Time_Password                      7
#define IID_2_2_8_Periodic_Password                     8
#define IID_2_2_9_Coerce                                9
#define IID_2_2_10_Two_Step_Verification                10
#define IID_2_2_11_Manual                               11
#define IID_2_2_12_Auto                                 12
//lock-action
#define IID_2_3_1_Lock                                  1
#define IID_2_3_2_Unlock                                2
#define IID_2_3_3_Lifted_Up                             3
#define IID_2_3_4_Locked_From_Inside                    4
#define IID_2_3_5_Released_Lock_From_Inside             5
#define IID_2_3_6_Enabled_Child_Lock                    6
#define IID_2_3_7_Disabled_Child_Lock                   7
#define IID_2_3_8_Enabled_Awayhome                      8
#define IID_2_3_9_Disabled_Awayhome                     9

//service
#define IID_3_Door                                      3
//props
#define IID_3_1021_Door_State                           1021

//service
#define IID_4_Lock_Manage                               4
//action
#define IID_4_1_Add_Lock_User                           1
#define IID_4_2_Delete_Lock_User                        2
#define IID_4_3_Add_Unlock_Method                       3
#define IID_4_4_Cancel_Unlock_Method                    4
#define IID_4_5_Delete_Unlock_Method                    5
#define IID_4_6_Sync_Lock_User                          6
#define IID_4_7_Sync_Unlock_Method                      7
//event
#define IID_4_1_Update_Lock_User                        1
#define IID_4_2_Update_Unlock_Method                    2
#define IID_4_3_Add_Credential_Event                    3
#define IID_4_4_Add_User_Complete                       4
#define IID_4_5_Delete_User_Complete                    5
#define IID_4_6_Add_User_Key_Complete                   6
#define IID_4_7_Delete_User_Key_Complete                7
//error_code
#define IID_4_7_0_MI_SUCCESS                            0
#define IID_4_7_1_MI_ASYNC_SUCCESS                      1
#define IID_4_7_2_MI_ERR_INTERNAL                       2
#define IID_4_7_3_MI_ERR_NOT_FOUND                      3
#define IID_4_7_4_MI_ERR_NO_MEM                         4
#define IID_4_7_5_MI_ERR_INVALID_PARAM                  5
#define IID_4_7_6_MI_ERR_TIMEOUT                        6
#define IID_4_7_7_MI_ERR_BUSY                           7
#define IID_4_7_7_MI_ERR_DUPLICATE_PARAM                8

//service
#define IID_5_Lock_History                              5
//props
#define IID_5_1_Lock_History_Data                       1
#define IID_5_2_Abnormal_Data                           2
#define IID_5_3_Door_Data                               3
#define IID_5_4_Doorbell_Data                           4
#define IID_5_5_History_Time                            5
#define IID_5_6_Last_History_Time                       6
#define IID_5_7_User_Add                                7
#define IID_5_8_User_Delete                             8
#define IID_5_9_User_Key_Add                            9
#define IID_5_10_User_Key_Delete                        10
//action
#define IID_5_1_History_Notify_Action                   1
//event
#define IID_5_1_History_Notify_Complete                 1

//service
#define IID_6_Battery                                   6
//props
#define IID_6_1003_Battery                              1003

//service
#define IID_7_Doorbell                                  7
//props
#define IID_7_2_Volume                                  2
#define IID_7_3_Ringtone                                3
//event
#define IID_7_1006_Doorbell_Ring                        1006

//service
#define IID_8_No_Disturb                                8
//props
#define IID_8_1_No_Disturb                              1
#define IID_8_2_Enable_Time_Period                      2

//service
#define IID_9_Time_Management                           9
//action
#define IID_9_1_Time_Correction                         1

//service
#define IID_10_Lock_Volume_Management                   10
//props
#define IID_10_1_Door_Operation_Volume                  1
#define IID_10_2_Door_Open_Reminder_Volume              2
#define IID_10_3_Door_Open_Reminder_Time                3
#define IID_10_4_Door_Ajar_Reminder_Volume              4
#define IID_10_5_Door_Ajar_Reminder_Time                5
#define IID_10_6_Door_Lock_Broken_Reminder_Volume       6
#define IID_10_7_Door_Lock_Broken_Reminder_Time         7
#define IID_10_8_Language                               8

//service
#define IID_11_Lock_Version                             11
//props
#define IID_11_1_Front_Panel_Version                    1
#define IID_11_2_Rear_Panel_Version                     2
#define IID_11_3_Fingerprint_Board_Version              3
#define IID_11_4_Hardware_Version                       4
#define IID_11_5_Voice_Version                          5
#define IID_11_6_Wifi_Version                           6
#define IID_11_7_Camera_Version                         7

//service
#define IID_12_Video_Doorbell                           12
//action
#define IID_12_3_Wake_Up                                3

#endif /* __IID_H__ */



