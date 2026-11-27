#ifndef USB_COMMON_H
#define USB_COMMON_H

#include "usb_ch9.h"
#include "os_mem.h"
#include "usb_reg.h"
#include "usb_if.h"


/********** related to IP operation **********/

typedef struct
{
    uint16_t type;
    uint16_t subtype;
    union
    {
        uint32_t msg;
        void *buf;
    };
} T_USB_WATCH_MSG;


#define USB_MSG_GINT          0x0001

#if USB_DMA_MODE == SLAVE_MODE
#define SLV_MSG_RCV_PKT       0x0002
#define SLV_MSG_RCV_SETUP_PKT 0x0003
#define SLV_MSG_SEND_PKT      0x0004  // compeletely sent packet

#elif USB_DMA_MODE == BUFFER_DMA_MODE

#elif USB_DMA_MODE == SCATTER_GATHER_DMA_MODE

#endif




/********** related to USB protocal **********/

typedef struct
{
    uint8_t  bLength;
    uint8_t  bDescriptorType;
    uint16_t wData[32];       /* UTF-16LE encoded */
} __attribute__((packed)) T_STRING_DECSCRIPTOR;

#define USB_REQ_GET_MAX_LUN 0xfe
#define USB_REQ_BULK_ONLY_MASS_STORAGE_RESET 0xff

typedef enum
{
    //MSC_RESET,
    MSC_COMMAND_STAGE,

    MSC_DATA_STAGE_READ,
    MSC_DATA_STAGE_WRITE,
    MSC_DATA_STAGE_OTHER,

    MSC_STATUS_STAGE,
} T_MSC_STAGE;

#define UFI_OP_INQUIRY                      0x12
#define UFI_OP_READ_FORMAT_CAPACITIES       0x23
#define UFI_OP_READ_CAPACITIY               0x25
#define UFI_OP_READ10                       0x28
#define UFI_OP_READ12                       0xa8
#define UFI_OP_WRITE10                      0x2a
#define UFI_OP_WRITE12                      0xaa
#define UFI_OP_REQUEST_SENSE                0x03
#define UFI_OP_PREVENT_ALLOW_MEDIUM_REMOVAL 0x1e
#define UFI_OP_START_STOP_UNIT              0x1b
#define UFI_OP_MODE_SENSE6                  0x1a
#define UFI_OP_TEST_UNIT_READY              0x00

#define CSW_SIGNATURE   0x53425355

typedef struct
{
    uint32_t dCBWSignature;
    uint32_t dCBWTag;
    uint32_t dCBWDataTransferLength;
    uint8_t  bmCBWFlags;
    uint8_t  bCBWLUN       : 4;
    uint8_t                : 0;
    uint8_t  bCBWCBLength  : 5;
    uint8_t                : 0;
    uint8_t  CBWCB[16];
} __attribute__((packed)) T_MSC_CBW;

typedef struct
{
    uint32_t dCSWSignature;
    uint32_t dCSWTag;
    uint32_t dCSWDataResidue;
    uint8_t  bCSWStatus;
} __attribute__((packed)) T_MSC_CSW;

typedef struct
{
    uint8_t Reserved1[3];
    uint8_t CapacityListLength;
    uint8_t NumberOfBlocks[4];  // big endian
    uint8_t DescriptorCode  : 2;
    uint8_t                 : 0;
    uint8_t BlockLength[3];     // big endian
} __attribute__((packed)) T_MSC_CAP_LIST;

typedef struct
{
    uint8_t LastLogicalBlockAddress[4]; // big endian
    uint8_t BlockLengthInBytes[4];  // big endian
} __attribute__((packed)) T_MSC_READ_CAP_DATA;

typedef struct
{
    uint8_t ErrorCode       : 7;
    uint8_t Valid           : 1;
    uint8_t Reserved1;
    uint8_t SenseKey        : 4;
    uint8_t                 : 0;
    uint8_t Information[4]; // big endian
    uint8_t AdditionalSenseLength;
    uint8_t Reserved2[4];
    uint8_t AdditionalSenseCode;
    uint8_t AdditionalSenseCodeQualifier;
    uint8_t Reserved3[4];
} __attribute__((packed)) T_MSC_REQ_SENSE_DATA;

typedef struct
{
    uint8_t ModeDataLength;
    uint8_t MdeiumType;
    uint8_t DeviceSpecificParameter;
    uint8_t BlockDescriptorLength;
} __attribute__((packed)) T_MSC_MODE_PARAM_HEADER;

struct usb_descriptor_set
{
    struct usb_config_descriptor config_descriptor;
    struct usb_interface_descriptor interface_descriptor;
    struct usb_endpoint_descriptor in_ep1_descriptor;
    struct usb_endpoint_descriptor out_ep1_descriptor;
} __attribute__((packed));





extern struct usb_device_descriptor device_descriptor;
extern const struct usb_descriptor_set descriptor_set;
extern const struct usb_qualifier_descriptor qualifier_descriptor;
extern T_STRING_DECSCRIPTOR string_descriptor[];
extern const uint8_t standard_inquiry_data[36];

extern T_MSC_SD_CB msc_sd_cb;
extern void *usb_watch_task_handle;
extern void *usb_watch_queue_handle;




// common function and macro

#define MIN2(a, b)      (((a) < (b)) ? (a) : (b))
#define MIN3(a, b, c)   MIN2(MIN2(a, b), c)
#define MAX2(a, b)      (((a) > (b)) ? (a) : (b))

#define usb_prt_reg(x)  USB_PRINT_INFO1(#x ": 0x%x", USB->x)




void *usb_pbuf_malloc(size_t size);
void usb_watch_send_msg(T_USB_WATCH_MSG *p_msg);
void enable_usb_interrupt(void);
void usb_core_soft_reset(void);
void usb_controller_init(void);
void usb_device_init(void);
void init_on_usb_reset(void);
void init_on_enum_cmpl(void);
uint32_t get_in_ep_mps(uint8_t epn);
uint32_t get_out_ep_mps(uint8_t epn);
void stall_non_iso_in_ep(uint8_t epn);
bool try_stall_out_ep(uint8_t epn);
void clear_stall_on_in_ep(uint8_t epn);
void clear_stall_on_out_ep(uint8_t epn);
void usb_watch_task(void *arg);

bool set_global_out_nak(void);
void stall_pending_out_ep(void);
bool clear_global_out_nak(void);

#endif  // USB_COMMON_H














