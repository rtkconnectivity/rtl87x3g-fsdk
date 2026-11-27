#ifndef USB_MSC_DISK_H
#define USB_MSC_DISK_H

#include <stdint.h>
#include <stdbool.h>
#include "usb_util.h"


// External functions are declared in usb_app_api.h


typedef struct
{
    uint32_t dCBWSignature;
    uint32_t dCBWTag;
    uint32_t dCBWDataTransferLength;
    uint8_t  bmCBWFlags;
    uint8_t  bCBWLUN       : 4;
    uint8_t                : 4;
    uint8_t  bCBWCBLength  : 5;
    uint8_t                : 3;
    uint8_t  CBWCB[16];
} __attribute__((packed)) Cbw_t;

#define CBW_BYTES  sizeof(Cbw_t)
#define CBW_SIGNATURE  0x43425355

typedef struct
{
    uint32_t dCSWSignature;
    uint32_t dCSWTag;
    uint32_t dCSWDataResidue;
    uint8_t  bCSWStatus;
} __attribute__((packed)) Csw_t;

#define CSW_BYTES  sizeof(Csw_t)
#define CSW_SIGNATURE  0x53425355


typedef struct
{
    uint8_t PeripheralDeviceType: 5;
    uint8_t Reserved0: 3;

    uint8_t Reserved1: 7;
    uint8_t RMB: 1;

    uint8_t AnsiVersion: 3;
    uint8_t EcmaVersion: 3;
    uint8_t IsoVersion: 2;

    uint8_t ResponseDataFormat: 4;
    uint8_t Reserved2: 4;

    uint8_t AdditionalLength;
    uint8_t Reserved3[3];
    uint8_t VendorInformation[8];
    uint8_t ProductInformation[16];
    uint8_t ProductRevisionLevel[4];
} __attribute__((packed)) InquiryData_t;

STATIC_ASSERT(sizeof(InquiryData_t) == 36);

typedef struct
{
    uint8_t Reserved1[3];
    uint8_t CapacityListLength;
    uint8_t NumberOfBlocks[4];  // big endian
    uint8_t DescriptorCode  : 2;
    uint8_t                 : 6;
    uint8_t BlockLength[3];     // big endian
} __attribute__((packed)) CapList_t;

typedef struct
{
    uint8_t LastLogicalBlockAddress[4]; // big endian
    uint8_t BlockLengthInBytes[4];  // big endian
} __attribute__((packed)) ReadCapData_t;

typedef struct
{
    uint8_t ModeDataLength;
    uint8_t MdeiumType;
    uint8_t DeviceSpecificParameter;
    uint8_t BlockDescriptorLength;
} __attribute__((packed)) ModeParmHdr_t;








#define USB_REQ_GET_MAX_LUN  0xfe
#define USB_REQ_BULK_ONLY_MASS_STORAGE_RESET  0xff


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

#define BLOCK_BYTES  512



#endif // USB_MSC_DISK_H
