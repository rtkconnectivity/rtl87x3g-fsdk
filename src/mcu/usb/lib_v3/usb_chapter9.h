#ifndef USB_CHAPTER9_H
#define USB_CHAPTER9_H

#include <stdint.h>
#include "usb_util.h"
#include <wchar.h>


#pragma pack(push)
#pragma pack(1) // = __attribute__((packed))


typedef struct
{
    union
    {
        uint8_t bmRequestType;
        struct
        {
            uint8_t Recipient: 5;
            uint8_t Type: 2;
            uint8_t Direction: 1;
        } bmRequestType_b;
    };
    uint8_t bRequest;
    uint16_t wValue;
    uint16_t wIndex;
    uint16_t wLength;
} SetupPkt_t;
#define SETUP_PKT_BTYES  8
STATIC_ASSERT(sizeof(SetupPkt_t) == SETUP_PKT_BTYES);

typedef struct
{
    uint8_t Recipient: 5;
    uint8_t Type: 2;
    uint8_t Direction: 1;
} bmRequestType_t;

#define REQ_RCPT_DEVICE  0
#define REQ_RCPT_INTERFACE  1
#define REQ_RCPT_ENDPOINT  2
#define REQ_RCPT_OTHER  3
#define REQ_RCPT_COUNT  4
#define IS_VALID_REQ_RCPT(Rcpt)  ((Rcpt) < REQ_RCPT_COUNT)

#define REQ_TYPE_STANDARD  0
#define REQ_TYPE_CLASS  1
#define REQ_TYPE_VENDOR  2
#define REQ_TYPE_COUNT  3
#define IS_VALID_REQ_TYPE(Type)  ((Type) < REQ_TYPE_COUNT)

#define REQ_DIR_OUT  0
#define REQ_DIR_IN  1

#define USB_REQ_GET_STATUS  0x00
#define USB_REQ_CLEAR_FEATURE  0x01
#define USB_REQ_SET_FEATURE  0x03
#define USB_REQ_SET_ADDRESS  0x05
#define USB_REQ_GET_DESCRIPTOR  0x06
#define USB_REQ_SET_DESCRIPTOR  0x07
#define USB_REQ_GET_CONFIGURATION  0x08
#define USB_REQ_SET_CONFIGURATION  0x09
#define USB_REQ_GET_INTERFACE  0x0A
#define USB_REQ_SET_INTERFACE  0x0B
#define USB_REQ_SYNCH_FRAME  0x0C



typedef union
{
    uint16_t d16;
    struct
    {
        uint16_t SelfPowered: 1;
        uint16_t RemoteWakeUp: 1;
        uint16_t Reserved: 14;
    } b;
} DeviceStatus_t;

typedef union
{
    uint16_t d16;
    struct
    {
        uint16_t Halt: 1;
        uint16_t Reserved: 15;
    } b;
} EpStatus_t;

#define FEATURESELECTOR_DEVICE_REMOTE_WAKEUP  1
#define FEATURESELECTOR_ENDPOINT_HALT  0
#define FEATURESELECTOR_TEST_MODE  2


// DT = Descriptor Type
#define USB_DT_DEVICE  0x01
#define USB_DT_CONFIG  0x02
#define USB_DT_STRING  0x03
#define USB_DT_INTERFACE  0x04
#define USB_DT_ENDPOINT  0x05
#define USB_DT_DEVICE_QUALIFIER  0x06
#define USB_DT_OTHER_SPEED_CONFIG  0x07
#define USB_DT_INTERFACE_POWER  0x08  // Not implemented yet.
// these are from a minor usb 2.0 revision (ECN)
#define USB_DT_OTG  0x09
#define USB_DT_DEBUG  0x0a
#define USB_DT_INTERFACE_ASSOCIATION  0x0b


typedef struct
{
    uint8_t  bLength;
    uint8_t  bDescriptorType;

    uint16_t bcdUSB;
    uint8_t  bDeviceClass;
    uint8_t  bDeviceSubClass;
    uint8_t  bDeviceProtocol;
    uint8_t  bMaxPacketSize0;
    uint16_t idVendor;
    uint16_t idProduct;
    uint16_t bcdDevice;
    uint8_t  iManufacturer;
    uint8_t  iProduct;
    uint8_t  iSerialNumber;
    uint8_t  bNumConfigurations;
} DevDesc_t;
#define USB_DT_DEVICE_SIZE  18
STATIC_ASSERT(sizeof(DevDesc_t) == USB_DT_DEVICE_SIZE);


typedef struct
{
    uint8_t  bLength;
    uint8_t  bDescriptorType;

    uint16_t bcdUSB;
    uint8_t  bDeviceClass;
    uint8_t  bDeviceSubClass;
    uint8_t  bDeviceProtocol;
    uint8_t  bMaxPacketSize0;
    uint8_t  bNumConfigurations;
    uint8_t  bRESERVED;
} DevQualDesc_t;
#define USB_DT_DEVICE_QUALIFIER_SIZE  10
STATIC_ASSERT(sizeof(DevQualDesc_t) == USB_DT_DEVICE_QUALIFIER_SIZE);


typedef struct
{
    uint8_t  bLength;
    uint8_t  bDescriptorType;

    uint16_t wTotalLength;
    uint8_t  bNumInterfaces;
    uint8_t  bConfigurationValue;
    uint8_t  iConfiguration;
    union
    {
        uint8_t  bmAttributes;
        struct
        {
            uint8_t ReservedTo0: 5;
            uint8_t RemoteWakeup: 1;
            uint8_t SelfPowered: 1;
            uint8_t ReservedTo1: 1;
        } bmAttributes_b;
    };
    uint8_t  bMaxPower;
} CfgDesc_t, OtherSpeedDesc_t;
#define USB_DT_CONFIG_SIZE  9
#define USB_DT_OHER_SPEED_SIZE  9
STATIC_ASSERT(sizeof(OtherSpeedDesc_t) == USB_DT_CONFIG_SIZE);


typedef struct
{
    uint8_t bLength;
    uint8_t bDescriptorType;

    uint8_t bInterfaceNumber;
    uint8_t bAlternateSetting;
    uint8_t bNumEndpoints;
    uint8_t bInterfaceClass;
    uint8_t bInterfaceSubClass;
    uint8_t bInterfaceProtocol;
    uint8_t iInterface;
} IntfDesc_t;
#define USB_DT_INTERFACE_SIZE  9
STATIC_ASSERT(sizeof(IntfDesc_t) == USB_DT_INTERFACE_SIZE);


typedef struct
{
    uint8_t bLength;
    uint8_t bDescriptorType;
    union
    {
        uint8_t bEndpointAddress;
        struct
        {
            uint8_t EpIdx: 4;
            uint8_t Reserved: 3;
            uint8_t Direction: 1;
        } bEndpointAddress_b;
    };
    union
    {
        uint8_t bmAttributes;
        struct
        {
            uint8_t XferType: 2;
            uint8_t SynchronizationType: 2;
            uint8_t UsageType: 2;
            uint8_t Reserved: 2;
        } bmAttributes_b;
    };
    union
    {
        uint16_t wMaxPacketSize;
        struct
        {
            uint16_t Mps: 11;
            uint16_t AdditionalTransaction: 2;
            uint16_t Reserved: 3;
        } wMaxPacketSize_b;
    };
    uint8_t bInterval;
} EpDesc_t;
#define USB_DT_ENDPOINT_SIZE  7
STATIC_ASSERT(sizeof(EpDesc_t) == USB_DT_ENDPOINT_SIZE);

#define EPDESC_XFERTYPE_CTRL  0
#define EPDESC_XFERTYPE_ISO  1
#define EPDESC_XFERTYPE_BULK  2
#define EPDESC_XFERTYPE_INTR  3

#define EPDESC_DIR_OUT  0
#define EPDESC_DIR_IN  1

#define EPDESC_SYNCTYPE_NO_SYNC  0
#define EPDESC_SYNCTYPE_ASYNC  1
#define EPDESC_SYNCTYPE_ADAPTIVE  2
#define EPDESC_SYNCTYPE_SYNC  3

#define EPDESC_USAGETYPE_DATA_EP  0
#define EPDESC_USAGETYPE_FEEDBACK_EP  1
#define EPDESC_USAGETYPE_IMPLICIT_FEEDBACK_DATA_EP  2


typedef struct
{
    uint8_t bLength;
    uint8_t bDescriptorType;

    wchar_t wData[];       /* UTF-16LE encoded */
} StrDesc_t;

#define STR_DESC_HEADER_BYTES  2

STATIC_ASSERT(sizeof(wchar_t) == STR_DESC_HEADER_BYTES);




typedef struct
{
    uint8_t  bLength;
    uint8_t  bDescriptorType;

    uint8_t  bFirstInterface;
    uint8_t  bInterfaceCount;
    uint8_t  bFunctionClass;
    uint8_t  bFunctionSubClass;
    uint8_t  bFunctionProtocol;
    uint8_t  iFunction;
} IntfAssocDecr_t;


#define MICROFRAME_PEROID_us  125
#define FRAME_PERIOD_us  1000

#define MAX_INTR_TRANSACTION_CNT_PER_MICROFRAME  3
#define MAX_ISO_TRANSACTION_CNT_PER_MICROFRAME  3


#define DESC_LENGTH_OFS  0
#define DESC_TYPE_OFS  1
#define INTF_NUM_OFS  2
#define ALT_SETTING_OFS  3


#define USB_CLASS_PER_INTERFACE  0   /* for DeviceClass */
#define USB_CLASS_AUDIO  1
#define USB_CLASS_COMM  2
#define USB_CLASS_HID  3
#define USB_CLASS_PHYSICAL  5
#define USB_CLASS_STILL_IMAGE  6
#define USB_CLASS_PRINTER  7
#define USB_CLASS_MASS_STORAGE  8
#define USB_CLASS_HUB  9
#define USB_CLASS_CDC_DATA  0x0a
#define USB_CLASS_CSCID  0x0b    /* chip+ smart card */
#define USB_CLASS_CONTENT_SEC  0x0d    /* content security */
#define USB_CLASS_VIDEO  0x0e
#define USB_CLASS_WIRELESS_CONTROLLER  0xe0
#define USB_CLASS_APP_SPEC  0xfe
#define USB_CLASS_VENDOR_SPEC  0xff


#define LANGUAGE_ID_ENGLISH_US  0x0409


#pragma pack(pop)

#endif // USB_CHAPTER9_H
