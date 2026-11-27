#ifndef USB_HID_H
#define USB_HID_H

#include <stdint.h>
#include <stdbool.h>


#define USB_DT_HID  0x21
#define USB_DT_REPORT  0x22
#define USB_DT_PHYSICAL  0x23


#define CLASS_REQ_GET_REPORT  0x1
#define CLASS_REQ_GET_IDLE  0x2
#define CLASS_REQ_GET_PROTOCOL  0x3
#define CLASS_REQ_SET_REPORT  0x9
#define CLASS_REQ_SET_IDLE  0xa
#define CLASS_REQ_SET_PROTOCOL  0xb


#define REPROT_TYPE_INPUT  1
#define REPROT_TYPE_OUTPUT  2
#define REPROT_TYPE_FEATURE  3


#define HID_BOOT_PROTOCOL  0
#define HID_REPORT_PROTOCOL  1


typedef struct
{
    uint8_t bLength;
    uint8_t bDescriptorType;

    uint16_t bcdHID;
    uint8_t bCountryCode;
    uint8_t bNumDescriptors;

    uint8_t bDescriptorType0;
    uint16_t wDescriptorLength0;
} __attribute__((packed)) HidDesc_t;







#endif // USB_HID_H
