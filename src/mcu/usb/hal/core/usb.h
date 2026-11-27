/*
 * Copyright (c) 1998 The NetBSD Foundation, Inc.
 * All rights reserved.
 *
 * This code is derived from software contributed to The NetBSD Foundation
 * by Lennart Augustsson (lennart@augustsson.net) at
 * Carlstedt Research & Technology.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *        This product includes software developed by the NetBSD
 *        Foundation, Inc. and its contributors.
 * 4. Neither the name of The NetBSD Foundation nor the names of its
 *    contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE NETBSD FOUNDATION, INC. AND CONTRIBUTORS
 * ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE FOUNDATION OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

/* Modified by Synopsys, Inc, 12/12/2007 */

//#ifdef OTG_IP_EN
#ifndef _USB_H_
#define _USB_H_

#include <stdint.h>
#include "errno.h"
#include <stdbool.h>

/*
 * The USB records contain some unaligned little-endian word
 * components.  The U[SG]ETW macros take care of both the alignment
 * and endian problem and should always be used to access non-byte
 * values.
 */
//#define UGETW(w) ((w)[0] | ((w)[1] << 8))
#define UGETW(w) (w)

/*
 * Macros for accessing UAS IU fields, which are big-endian
 */

#define UPACKED
typedef struct
{
    uint8_t       bmRequestType;
    uint8_t       bRequest;
    uint16_t       wValue;
    uint16_t       wIndex;
    uint16_t       wLength;
} UPACKED usb_device_request_t;

#define UT_GET_DIR(a) ((a) & 0x80)
#define UT_WRITE        0x00
#define UT_READ         0x80

#define UT_GET_TYPE(a) ((a) & 0x60)
#define UT_STANDARD     0x00
#define UT_CLASS        0x20
#define UT_VENDOR       0x40

#define UT_GET_RECIPIENT(a) ((a) & 0x1f)
#define UT_DEVICE       0x00
#define UT_INTERFACE        0x01
#define UT_ENDPOINT     0x02
#define UT_OTHER        0x03

#define UT_READ_DEVICE      (UT_READ  | UT_STANDARD | UT_DEVICE)
#define UT_READ_INTERFACE   (UT_READ  | UT_STANDARD | UT_INTERFACE)
#define UT_READ_ENDPOINT    (UT_READ  | UT_STANDARD | UT_ENDPOINT)
#define UT_WRITE_DEVICE     (UT_WRITE | UT_STANDARD | UT_DEVICE)
#define UT_WRITE_INTERFACE  (UT_WRITE | UT_STANDARD | UT_INTERFACE)
#define UT_WRITE_ENDPOINT   (UT_WRITE | UT_STANDARD | UT_ENDPOINT)
#define UT_READ_CLASS_DEVICE    (UT_READ  | UT_CLASS | UT_DEVICE)
#define UT_READ_CLASS_INTERFACE (UT_READ  | UT_CLASS | UT_INTERFACE)
#define UT_READ_CLASS_OTHER (UT_READ  | UT_CLASS | UT_OTHER)
#define UT_READ_CLASS_ENDPOINT  (UT_READ  | UT_CLASS | UT_ENDPOINT)
#define UT_WRITE_CLASS_DEVICE   (UT_WRITE | UT_CLASS | UT_DEVICE)
#define UT_WRITE_CLASS_INTERFACE (UT_WRITE | UT_CLASS | UT_INTERFACE)
#define UT_WRITE_CLASS_OTHER    (UT_WRITE | UT_CLASS | UT_OTHER)
#define UT_WRITE_CLASS_ENDPOINT (UT_WRITE | UT_CLASS | UT_ENDPOINT)
#define UT_READ_VENDOR_DEVICE   (UT_READ  | UT_VENDOR | UT_DEVICE)
#define UT_READ_VENDOR_INTERFACE (UT_READ  | UT_VENDOR | UT_INTERFACE)
#define UT_READ_VENDOR_OTHER    (UT_READ  | UT_VENDOR | UT_OTHER)
#define UT_READ_VENDOR_ENDPOINT (UT_READ  | UT_VENDOR | UT_ENDPOINT)
#define UT_WRITE_VENDOR_DEVICE  (UT_WRITE | UT_VENDOR | UT_DEVICE)
#define UT_WRITE_VENDOR_INTERFACE (UT_WRITE | UT_VENDOR | UT_INTERFACE)
#define UT_WRITE_VENDOR_OTHER   (UT_WRITE | UT_VENDOR | UT_OTHER)
#define UT_WRITE_VENDOR_ENDPOINT (UT_WRITE | UT_VENDOR | UT_ENDPOINT)

/* Requests */
#define UR_GET_STATUS       0x00
#define  USTAT_STANDARD_STATUS  0x00
#define  WUSTAT_WUSB_FEATURE    0x01
#define  WUSTAT_CHANNEL_INFO    0x02
#define  WUSTAT_RECEIVED_DATA   0x03
#define  WUSTAT_MAS_AVAILABILITY 0x04
#define  WUSTAT_CURRENT_TRANSMIT_POWER 0x05
#define UR_CLEAR_FEATURE    0x01
#define UR_SET_FEATURE      0x03
#define UR_SET_AND_TEST_FEATURE 0x0c
#define UR_SET_ADDRESS      0x05
#define UR_GET_DESCRIPTOR   0x06
#define  UDESC_DEVICE       0x01
#define  UDESC_CONFIG       0x02
#define  UDESC_STRING       0x03
#define  UDESC_INTERFACE    0x04
#define  UDESC_ENDPOINT     0x05
#define  UDESC_SS_USB_COMPANION 0x30
#define  UDESC_DEVICE_QUALIFIER 0x06
#define  UDESC_OTHER_SPEED_CONFIGURATION 0x07
#define  UDESC_INTERFACE_POWER  0x08
#define  UDESC_OTG      0x09
#define  WUDESC_SECURITY    0x0c
#define  WUDESC_KEY     0x0d
#define   WUD_GET_KEY_INDEX(_wValue_) ((_wValue_) & 0xf)
#define   WUD_GET_KEY_TYPE(_wValue_) (((_wValue_) & 0x30) >> 4)
#define    WUD_KEY_TYPE_ASSOC    0x01
#define    WUD_KEY_TYPE_GTK      0x02
#define   WUD_GET_KEY_ORIGIN(_wValue_) (((_wValue_) & 0x40) >> 6)
#define    WUD_KEY_ORIGIN_HOST   0x00
#define    WUD_KEY_ORIGIN_DEVICE 0x01
#define  WUDESC_ENCRYPTION_TYPE 0x0e
#define  WUDESC_BOS     0x0f
#define  WUDESC_DEVICE_CAPABILITY 0x10
#define  WUDESC_WIRELESS_ENDPOINT_COMPANION 0x11
#define  UDESC_BOS      0x0f
#define  UDESC_DEVICE_CAPABILITY 0x10
#define  UDESC_CS_DEVICE    0x21    /* class specific */
#define  UDESC_CS_CONFIG    0x22
#define  UDESC_CS_STRING    0x23
#define  UDESC_CS_INTERFACE 0x24
#define  UDESC_CS_ENDPOINT  0x25
#define  UDESC_HUB      0x29
#define UR_SET_DESCRIPTOR   0x07
#define UR_GET_CONFIG       0x08
#define UR_SET_CONFIG       0x09
#define UR_GET_INTERFACE    0x0a
#define UR_SET_INTERFACE    0x0b
#define UR_SYNCH_FRAME      0x0c
#define WUR_SET_ENCRYPTION      0x0d
#define WUR_GET_ENCRYPTION  0x0e
#define WUR_SET_HANDSHAKE   0x0f
#define WUR_GET_HANDSHAKE   0x10
#define WUR_SET_CONNECTION  0x11
#define WUR_SET_SECURITY_DATA   0x12
#define WUR_GET_SECURITY_DATA   0x13
#define WUR_SET_WUSB_DATA   0x14
#define  WUDATA_DRPIE_INFO  0x01
#define  WUDATA_TRANSMIT_DATA   0x02
#define  WUDATA_TRANSMIT_PARAMS 0x03
#define  WUDATA_RECEIVE_PARAMS  0x04
#define  WUDATA_TRANSMIT_POWER  0x05
#define WUR_LOOPBACK_DATA_WRITE 0x15
#define WUR_LOOPBACK_DATA_READ  0x16
#define WUR_SET_INTERFACE_DS    0x17

/* Feature numbers */
#define UF_ENDPOINT_HALT    0
#define UF_DEVICE_REMOTE_WAKEUP 1
#define UF_TEST_MODE        2
#define UF_DEVICE_B_HNP_ENABLE  3
#define UF_DEVICE_A_HNP_SUPPORT 4
#define UF_DEVICE_A_ALT_HNP_SUPPORT 5
#define WUF_WUSB        3
#define  WUF_TX_DRPIE       0x0
#define  WUF_DEV_XMIT_PACKET    0x1
#define  WUF_COUNT_PACKETS  0x2
#define  WUF_CAPTURE_PACKETS    0x3
#define UF_FUNCTION_SUSPEND 0
#define UF_U1_ENABLE        48
#define UF_U2_ENABLE        49
#define UF_LTM_ENABLE       50


#define USB_MAX_STRING_LEN 128


typedef struct
{
    uint8_t       bLength;
    uint8_t       bDescriptorType;
    uint16_t       bcdUSB;
    uint8_t       bDeviceClass;
    uint8_t       bDeviceSubClass;
    uint8_t       bDeviceProtocol;
    uint8_t       bMaxPacketSize0;
    uint8_t       bNumConfigurations;
    uint8_t       bReserved;
} UPACKED usb_device_qualifier_t;
#define USB_DEVICE_QUALIFIER_SIZE 10


/* Device class codes */
#define UDCLASS_IN_INTERFACE    0x00
#define UDCLASS_COMM        0x02
#define UDCLASS_HUB     0x09
#define  UDSUBCLASS_HUB     0x00
#define  UDPROTO_FSHUB      0x00
#define  UDPROTO_HSHUBSTT   0x01
#define  UDPROTO_HSHUBMTT   0x02
#define UDCLASS_DIAGNOSTIC  0xdc
#define UDCLASS_WIRELESS    0xe0
#define  UDSUBCLASS_RF      0x01
#define   UDPROTO_BLUETOOTH 0x01
#define UDCLASS_VENDOR      0xff

/* Interface class codes */
#define UICLASS_UNSPEC      0x00

#define UICLASS_AUDIO       0x01
#define  UISUBCLASS_AUDIOCONTROL    1
#define  UISUBCLASS_AUDIOSTREAM     2
#define  UISUBCLASS_MIDISTREAM      3

#define UICLASS_CDC     0x02 /* communication */
#define  UISUBCLASS_DIRECT_LINE_CONTROL_MODEL   1
#define  UISUBCLASS_ABSTRACT_CONTROL_MODEL  2
#define  UISUBCLASS_TELEPHONE_CONTROL_MODEL 3
#define  UISUBCLASS_MULTICHANNEL_CONTROL_MODEL  4
#define  UISUBCLASS_CAPI_CONTROLMODEL       5
#define  UISUBCLASS_ETHERNET_NETWORKING_CONTROL_MODEL 6
#define  UISUBCLASS_ATM_NETWORKING_CONTROL_MODEL 7
#define   UIPROTO_CDC_AT            1

#define UICLASS_HID     0x03
#define  UISUBCLASS_BOOT    1
#define  UIPROTO_BOOT_KEYBOARD  1

#define UICLASS_PHYSICAL    0x05

#define UICLASS_IMAGE       0x06

#define UICLASS_PRINTER     0x07
#define  UISUBCLASS_PRINTER 1
#define  UIPROTO_PRINTER_UNI    1
#define  UIPROTO_PRINTER_BI 2
#define  UIPROTO_PRINTER_1284   3

#define UICLASS_MASS        0x08
#define  UISUBCLASS_RBC     1
#define  UISUBCLASS_SFF8020I    2
#define  UISUBCLASS_QIC157  3
#define  UISUBCLASS_UFI     4
#define  UISUBCLASS_SFF8070I    5
#define  UISUBCLASS_SCSI    6
#define  UIPROTO_MASS_CBI_I 0
#define  UIPROTO_MASS_CBI   1
#define  UIPROTO_MASS_BBB_OLD   2   /* Not in the spec anymore */
#define  UIPROTO_MASS_BBB   80  /* 'P' for the Iomega Zip drive */

#define UICLASS_HUB     0x09
#define  UISUBCLASS_HUB     0
#define  UIPROTO_FSHUB      0
#define  UIPROTO_HSHUBSTT   0 /* Yes, same as previous */
#define  UIPROTO_HSHUBMTT   1

#define UICLASS_CDC_DATA    0x0a
#define  UISUBCLASS_DATA        0
#define   UIPROTO_DATA_ISDNBRI      0x30    /* Physical iface */
#define   UIPROTO_DATA_HDLC     0x31    /* HDLC */
#define   UIPROTO_DATA_TRANSPARENT  0x32    /* Transparent */
#define   UIPROTO_DATA_Q921M        0x50    /* Management for Q921 */
#define   UIPROTO_DATA_Q921     0x51    /* Data for Q921 */
#define   UIPROTO_DATA_Q921TM       0x52    /* TEI multiplexer for Q921 */
#define   UIPROTO_DATA_V42BIS       0x90    /* Data compression */
#define   UIPROTO_DATA_Q931     0x91    /* Euro-ISDN */
#define   UIPROTO_DATA_V120     0x92    /* V.24 rate adaption */
#define   UIPROTO_DATA_CAPI     0x93    /* CAPI 2.0 commands */
#define   UIPROTO_DATA_HOST_BASED   0xfd    /* Host based driver */
#define   UIPROTO_DATA_PUF      0xfe    /* see Prot. Unit Func. Desc.*/
#define   UIPROTO_DATA_VENDOR       0xff    /* Vendor specific */

#define UICLASS_SMARTCARD   0x0b

/*#define UICLASS_FIRM_UPD  0x0c*/

#define UICLASS_SECURITY    0x0d

#define UICLASS_DIAGNOSTIC  0xdc

#define UICLASS_WIRELESS    0xe0
#define  UISUBCLASS_RF          0x01
#define   UIPROTO_BLUETOOTH     0x01

#define UICLASS_VENDOR      0xff


/*
 * Minimum time a device needs to be powered down to go through
 * a power cycle.  XXX Are these time in the spec?
 */
#define USB_POWER_DOWN_TIME 200 /* ms */
#define USB_PORT_POWER_DOWN_TIME    100 /* ms */


#define USB_MIN_POWER       100 /* mA */
#define USB_MAX_POWER       500 /* mA */

#define USB_BUS_RESET_DELAY 100 /* ms XXX?*/

#define USB_UNCONFIG_NO 0
#define USB_UNCONFIG_INDEX (-1)



/* Original Host */
/* USB directions */
#define USB_DIR_OUT           0
#define USB_DIR_IN            0x80

/* Endpoints */
#define USB_ENDPOINT_NUMBER_MASK  0x0f  /* in bEndpointAddress */
#define USB_ENDPOINT_DIR_MASK     0x80

#define USB_ENDPOINT_XFERTYPE_MASK 0x03 /* in bmAttributes */
#define USB_ENDPOINT_XFER_CONTROL  0
#define USB_ENDPOINT_XFER_ISOC     1
#define USB_ENDPOINT_XFER_BULK     2
#define USB_ENDPOINT_XFER_INT      3

#define USB_ENDPOINT_HALT          0    /* IN/OUT will STALL */


/* Everything is aribtrary */
#define USB_ALTSETTINGALLOC     4
#define USB_MAXALTSETTING       128 /* Hard limit */

#define USB_MAX_DEVICE          3       // at least 2: 1 for the root hub device, 1 for usb device
#define USB_MAXCONFIG           8
#define USB_MAXINTERFACES       8
#define USB_MAXENDPOINTS        16
#define USB_MAXCHILDREN         8   /* This is arbitrary */
#define USB_MAX_HUB             2

#define USB_MAXIADS             (USB_MAXINTERFACES/2)

#define USB_CNTL_TIMEOUT 5000 /* 100ms timeout */

/* Requests */
#define UR_GET_STATUS       0x00
#define  USTAT_STANDARD_STATUS  0x00
#define  WUSTAT_WUSB_FEATURE    0x01
#define  WUSTAT_CHANNEL_INFO    0x02
#define  WUSTAT_RECEIVED_DATA   0x03
#define  WUSTAT_MAS_AVAILABILITY 0x04
#define  WUSTAT_CURRENT_TRANSMIT_POWER 0x05
#define UR_CLEAR_FEATURE    0x01
#define UR_SET_FEATURE      0x03
#define UR_SET_AND_TEST_FEATURE 0x0c
#define UR_SET_ADDRESS      0x05
#define UR_GET_DESCRIPTOR   0x06
#define  UDESC_DEVICE       0x01
#define  UDESC_CONFIG       0x02
#define  UDESC_STRING       0x03
#define  UDESC_INTERFACE    0x04
#define  UDESC_ENDPOINT     0x05
#define  UDESC_SS_USB_COMPANION 0x30
#define  UDESC_DEVICE_QUALIFIER 0x06
#define  UDESC_OTHER_SPEED_CONFIGURATION 0x07
#define  UDESC_INTERFACE_POWER  0x08
#define  UDESC_OTG      0x09
#define  WUDESC_SECURITY    0x0c
#define  WUDESC_KEY     0x0d
#define   WUD_GET_KEY_INDEX(_wValue_) ((_wValue_) & 0xf)
#define   WUD_GET_KEY_TYPE(_wValue_) (((_wValue_) & 0x30) >> 4)
#define    WUD_KEY_TYPE_ASSOC    0x01
#define    WUD_KEY_TYPE_GTK      0x02
#define   WUD_GET_KEY_ORIGIN(_wValue_) (((_wValue_) & 0x40) >> 6)
#define    WUD_KEY_ORIGIN_HOST   0x00
#define    WUD_KEY_ORIGIN_DEVICE 0x01
#define  WUDESC_ENCRYPTION_TYPE 0x0e
#define  WUDESC_BOS     0x0f
#define  WUDESC_DEVICE_CAPABILITY 0x10
#define  WUDESC_WIRELESS_ENDPOINT_COMPANION 0x11
#define  UDESC_BOS      0x0f
#define  UDESC_DEVICE_CAPABILITY 0x10
#define  UDESC_CS_DEVICE    0x21    /* class specific */
#define  UDESC_CS_CONFIG    0x22
#define  UDESC_CS_STRING    0x23
#define  UDESC_CS_INTERFACE 0x24
#define  UDESC_CS_ENDPOINT  0x25
#define  UDESC_HUB      0x29
#define UR_SET_DESCRIPTOR   0x07
#define UR_GET_CONFIG       0x08
#define UR_SET_CONFIG       0x09
#define UR_GET_INTERFACE    0x0a
#define UR_SET_INTERFACE    0x0b
#define UR_SYNCH_FRAME      0x0c
#define WUR_SET_ENCRYPTION      0x0d
#define WUR_GET_ENCRYPTION  0x0e
#define WUR_SET_HANDSHAKE   0x0f
#define WUR_GET_HANDSHAKE   0x10
#define WUR_SET_CONNECTION  0x11
#define WUR_SET_SECURITY_DATA   0x12
#define WUR_GET_SECURITY_DATA   0x13
#define WUR_SET_WUSB_DATA   0x14
#define  WUDATA_DRPIE_INFO  0x01
#define  WUDATA_TRANSMIT_DATA   0x02
#define  WUDATA_TRANSMIT_PARAMS 0x03
#define  WUDATA_RECEIVE_PARAMS  0x04
#define  WUDATA_TRANSMIT_POWER  0x05
#define WUR_LOOPBACK_DATA_WRITE 0x15
#define WUR_LOOPBACK_DATA_READ  0x16
#define WUR_SET_INTERFACE_DS    0x17

#define EFUSE_USB_CONFIGS_SIZE  50

typedef struct
{
    uint8_t       bLength;
    uint8_t       bDescriptorType;
    uint8_t       bDescriptorSubtype;
} UPACKED usb_descriptor_t;

typedef struct
{
    uint8_t       bLength;
    uint8_t       bDescriptorType;
} UPACKED usb_descriptor_header_t;

typedef struct
{
    uint8_t       bLength;
    uint8_t       bDescriptorType;
    uint16_t       bcdUSB;
#define UD_USB_2_0      0x0200
#define UD_IS_USB2(d) (UGETW((d)->bcdUSB) >= UD_USB_2_0)
    uint8_t       bDeviceClass;
    uint8_t       bDeviceSubClass;
    uint8_t       bDeviceProtocol;
    uint8_t       bMaxPacketSize;
    /* The fields below are not part of the initial descriptor. */
    uint16_t       idVendor;
    uint16_t       idProduct;
    uint16_t       bcdDevice;
    uint8_t       iManufacturer;
    uint8_t       iProduct;
    uint8_t       iSerialNumber;
    uint8_t       bNumConfigurations;
} UPACKED usb_device_descriptor_t;

typedef struct
{
    uint8_t       bLength;
    uint8_t       bDescriptorType;
    uint16_t       wTotalLength;
    uint8_t       bNumInterface;
    uint8_t       bConfigurationValue;
    uint8_t       iConfiguration;
#define UC_ATT_ONE      (1 << 7)    /* must be set */
#define UC_ATT_SELFPOWER    (1 << 6)    /* self powered */
#define UC_ATT_WAKEUP       (1 << 5)    /* can wakeup */
#define UC_ATT_BATTERY      (1 << 4)    /* battery powered */
    uint8_t       bmAttributes;
#define UC_BUS_POWERED      0x80
#define UC_SELF_POWERED     0x40
#define UC_REMOTE_WAKEUP    0x20
    uint8_t       bMaxPower; /* max current in 2 mA units */
#define UC_POWER_FACTOR 2
} UPACKED usb_config_descriptor_t;
#define USB_CONFIG_DESCRIPTOR_SIZE 9

typedef struct
{
    uint8_t       bLength;
    uint8_t       bDescriptorType;
    uint8_t       bInterfaceNumber;
    uint8_t       bAlternateSetting;
    uint8_t       bNumEndpoints;
    uint8_t       bInterfaceClass;
    uint8_t       bInterfaceSubClass;
    uint8_t       bInterfaceProtocol;
    uint8_t       iInterface;
} UPACKED usb_interface_descriptor_t;
#define USB_INTERFACE_DESCRIPTOR_SIZE 9

/* device request (setup) */
struct devrequest
{
    unsigned char   requesttype;
    unsigned char   request;
    unsigned short  value;
    unsigned short  index;
    unsigned short  length;
} UPACKED;


/* USB_DT_INTERFACE_ASSOCIATION: groups interfaces */

enum
{
    /* Maximum packet size; encoded as 0,1,2,3 = 8,16,32,64 */
    PACKET_SIZE_8   = 0,
    PACKET_SIZE_16  = 1,
    PACKET_SIZE_32  = 2,
    PACKET_SIZE_64  = 3,
};


/*
 * urb->transfer_flags:
 *
 * Note: URB_DIR_IN/OUT is automatically set in usb_submit_urb().
 */
#define URB_SHORT_NOT_OK    0x0001  /* report short reads as errors */
#define URB_ISO_ASAP        0x0002  /* iso-only, urb->start_frame
                     * ignored */
#define URB_NO_TRANSFER_DMA_MAP 0x0004  /* urb->transfer_dma valid on submit */
#define URB_NO_FSBR     0x0020  /* UHCI-specific */
#define URB_ZERO_PACKET     0x0040  /* Finish bulk OUT with short packet */
#define URB_NO_INTERRUPT    0x0080  /* HINT: no non-error interrupt
                     * needed */
#define URB_FREE_BUFFER     0x0100  /* Free transfer buffer with the URB */

/* The following flags are used internally by usbcore and HCDs */
#define URB_DIR_IN      0x0200  /* Transfer from device to host */
#define URB_DIR_OUT     0
#define URB_DIR_MASK        URB_DIR_IN

#define URB_DMA_MAP_SINGLE  0x00010000  /* Non-scatter-gather mapping */
#define URB_DMA_MAP_PAGE    0x00020000  /* HCD-unsupported S-G */
#define URB_DMA_MAP_SG      0x00040000  /* HCD-supported S-G */
#define URB_MAP_LOCAL       0x00080000  /* HCD-local-memory mapping */
#define URB_SETUP_MAP_SINGLE    0x00100000  /* Setup packet DMA mapped */
#define URB_SETUP_MAP_LOCAL 0x00200000  /* HCD-local setup packet */
#define URB_DMA_SG_COMBINED 0x00400000  /* S-G entries were combined */
#define URB_ALIGNED_TEMP_BUFFER 0x00800000  /* Temp buffer was alloc'd */

struct usb_iso_packet_descriptor
{
    unsigned int offset;
    unsigned int length;        /* expected length */
    unsigned int actual_length;
    int status;
};


//#define le16_to_cpu rtk_le16_to_cpu
//#define cpu_to_le16 rtk_cpu_to_le16

/*-------------------------------------------------------------------------*/



/*=====================================================*/
//#ifdef DWC_DEVICE_ONLY
typedef struct
{
    uint8_t       bLength;
    uint8_t       bDescriptorType;
    uint8_t       bEndpointAddress;
#define UE_GET_DIR(a)   ((a) & 0x80)
#define UE_SET_DIR(a,d) ((a) | (((d)&1) << 7))
#define UE_DIR_IN   0x80
#define UE_DIR_OUT  0x00
#define UE_ADDR     0x0f
#define UE_GET_ADDR(a)  ((a) & UE_ADDR)
    uint8_t       bmAttributes;
#define UE_XFERTYPE 0x03
#define  UE_CONTROL 0x00
#define  UE_ISOCHRONOUS 0x01
#define  UE_BULK    0x02
#define  UE_INTERRUPT   0x03
#define UE_GET_XFERTYPE(a)  ((a) & UE_XFERTYPE)
#define UE_ISO_TYPE 0x0c
#define  UE_ISO_ASYNC   0x04
#define  UE_ISO_ADAPT   0x08
#define  UE_ISO_SYNC    0x0c
#define UE_GET_ISO_TYPE(a)  ((a) & UE_ISO_TYPE)
    uint16_t       wMaxPacketSize;
    uint8_t       bInterval;
} UPACKED usb_endpoint_descriptor_t;
//#endif

typedef struct
{
    uint8_t       bLength;
    uint8_t       bDescriptorType;
    uint16_t       bString[127];
} UPACKED usb_string_descriptor_t;


/**
 * @struct EFUSE_USB_CONFIG
 * @brief usb EFuse settings.
 *
 * Refer to EFUSE[0x].
 */
typedef struct
{
    /* usb Parameters */
    // bit[2], default (1),
    //  00: always disbale,
    //  01: enable usb only cdp, sdp detect(must enable bc12 detect),
    //  10: force enable USB in lower stack init flow
    //  11:
    uint32_t usb_func_en:               2; // software resource
    uint32_t usb_start_policy:          2; // merge force_usb_adp_in & force_usb_when_usb_init
    //uint32_t force_usb_adp_in:        1; // power on usb hw, for asic normal, need adp_in interrupt
    //uint32_t force_usb_when_usb_init: 1; // power on usb hw, for electric or fpga test
    //uint32_t bulk_in_zlp:               1;
    //uint32_t intr_in_zlp:               1;
    uint32_t usb_vendor_class_enable:   1;
    uint32_t usb_audio_class_enable:    1;
    uint32_t usb_audio_hid_enable:      1;
    uint32_t usb_mass_storage_enable:   1;
    uint32_t usb_ram_type:              3;
    uint32_t usb_dma_ram_type:          3;
    uint32_t usb_speed:                 1;
    uint32_t enable_iso_interrupt:      1;
    //uint32_t test_iso_in_gen_data:      1;// only for a-cut bringup,  remove it b-cut
    uint32_t otg_log_selection:         16;
} __attribute__((packed)) EFUSE_USB_CONFIG;

typedef struct
{
    // bit[1:0], default 01(default 01, hw detection),
    //  00 do not detect,
    //  01: hw detect, (default)
    //  10: fw detection,
    //  11: compare fw det & hw det
    uint32_t poweron_bc12_det_type:                 2;
    uint32_t bc12_det_when_first_pon:               1;
    uint32_t reserved5_3:                           3;
    uint32_t enable_usb_handle_charger:             1;
    uint32_t force_illegal_usb_suspend_current:     1;
    uint32_t usb_suspend_current_limit:             16;
    uint32_t reserved31_24:                         8;
} __attribute__((packed)) EFUSE_USB_BC12_CONFIG;

typedef struct
{
    uint32_t usb_unenumerated_current:              16;
    uint32_t usb_configurated_current:              16;

} __attribute__((packed)) EFUSE_USB_BC12_CONFIG1;


//typedef struct EFUSE_USB_ABILITY_RSV1_
//{
//    /* usb reserved */
//    uint32_t usb_ability_ra:        8;
//    uint32_t usb_ability_rb:        8;
//    uint32_t usb_ability_rc:        8;
//    uint32_t usb_ability_rd:        8;
//} __attribute__((packed)) EFUSE_USB_ABILITY_RSV1;

typedef struct
{
    uint8_t  bDeviceClass;
    uint8_t  bDeviceSubClass;
    uint8_t  bDeviceProtocol;
    uint8_t  bMaxPacketSize0;
    uint16_t idVendor;
    uint16_t idProduct;
    uint8_t  iManufacturer;
    uint8_t  iProduct;
    uint8_t  iSerialNumber;
    uint8_t  bNumConfigurations;
//    uint8_t  sManufacturer[32];
//    uint8_t  sProduct_desc[32];
//    uint8_t  sSerial_number[32];
} __attribute__((packed)) EFUSE_USB_DEVICE_DESC;

typedef struct
{
    uint16_t play_max_packet_size;
    uint16_t capture_max_packet_size;
    uint16_t hs_play_max_packet_size;
    uint16_t hs_capture_max_packet_size;

    uint32_t sample_rate[3];
    uint8_t sample_rate_num;
    uint8_t reserved;

    uint8_t play_bit_resolution;        // 0:16 and 1:24
    uint8_t capture_bit_resolution;      // 0:16 and 1:24

    uint8_t play_channel_mode;
    uint8_t capture_channel_mode;

//    uint16_t report_len;
//    uint8_t report_desc[256];
} __attribute__((packed)) EFUSE_USB_AUDIO_POLICY;

typedef union
{
    uint8_t value[EFUSE_USB_CONFIGS_SIZE];
    struct
    {
        EFUSE_USB_CONFIG efuse_usb_cfg;
        EFUSE_USB_BC12_CONFIG efuse_usb_bc12_cfg;
        EFUSE_USB_BC12_CONFIG1 efuse_usb_bc12_cfg1;
        //    EFUSE_USB_ABILITY_RSV0 efuse_usb_ability_rsv0;
        //    EFUSE_USB_ABILITY_RSV1 efuse_usb_ability_rsv1;
        EFUSE_USB_DEVICE_DESC efuse_usb_device_desc;
        EFUSE_USB_AUDIO_POLICY efuse_usb_audio_policy;
    };

} EFUSE_USB_CONFIGS;

extern EFUSE_USB_CONFIGS efuse_usb_cfgs;


#endif /* _USB_H_ */

