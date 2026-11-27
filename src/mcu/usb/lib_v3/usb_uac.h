#ifndef USB_UAC_H
#define USB_UAC_H

#include <stdint.h>
#include <stdbool.h>



#define UAC_SUBCLASS_AUDIOCONTROL  0x01
#define UAC_SUBCLASS_AUDIOSTREAMING  0x02
#define UAC_SUBCLASS_MIDISTREAMING  0x03


#define UAC_DT_CS_DEVICE  0x21
#define UAC_DT_CS_CONFIG  0x22
#define UAC_DT_CS_STRING  0x23
#define UAC_DT_CS_INTERFACE  0x24
#define UAC_DT_CS_ENDPOINT  0x25


/* A.5 Audio Class-Specific AC Interface Descriptor Subtypes */
#define UAC_HEADER  0x01
#define UAC_INPUT_TERMINAL  0x02
#define UAC_OUTPUT_TERMINAL  0x03
#define UAC_MIXER_UNIT  0x04
#define UAC_SELECTOR_UNIT  0x05
#define UAC_FEATURE_UNIT  0x06
#define UAC_PROCESSING_UNIT  0x07
#define UAC_EXTENSION_UNIT  0x08


/* A.6 Audio Class-Specific AS Interface Descriptor Subtypes */
#define UAC_AS_GENERAL  0x01
#define UAC_FORMAT_TYPE  0x02
#define UAC_FORMAT_SPECIFIC  0x03


/* A.8 Audio Class-Specific Endpoint Descriptor Subtypes */
#define UAC_EP_GENERAL  0x01


/* A.9 Audio Class-Specific Request Codes */
#define UAC_SET_CUR   0x01
#define UAC_GET_CUR   0x81
#define UAC_SET_MIN   0x02
#define UAC_GET_MIN   0x82
#define UAC_SET_MAX   0x03
#define UAC_GET_MAX   0x83
#define UAC_SET_RES   0x04
#define UAC_GET_RES   0x84
#define UAC_SET_MEM   0x05
#define UAC_GET_MEM   0x85
#define UAC_GET_STAT  0xff


/* A.10.2 Feature Unit Control Selectors */
#define UAC_FU_CS_MUTE  0x01
#define UAC_FU_CS_VOLUME  0x02
#define UAC_FU_CS_BASS  0x03
#define UAC_FU_CS_MID  0x04
#define UAC_FU_CS_TREBLE  0x05
#define UAC_FU_CS_GRAPHIC_EQUALIZER  0x06
#define UAC_FU_CS_AUTOMATIC_GAIN  0x07
#define UAC_FU_CS_DELAY  0x08
#define UAC_FU_CS_BASS_BOOST  0x09
#define UAC_FU_CS_LOUDNESS  0x0a


/* A.10.5 Endpoint Control Selectors */
#define UAC_EP_CS_SAMPLING_FREQ      0x01
#define UAC_EP_CS_PITCH_CONTROL    0x02


/* Terminals - 2.1 USB Terminal Types */
#define UAC_USB_TERMINAL_UNDEFINED  0x100
#define UAC_USB_TERMINAL_STREAMING  0x101
#define UAC_USB_TERMINAL_VENDOR_SPEC  0x1FF


/* Terminals - 2.2 Input Terminal Types */
#define UAC_INPUT_TERMINAL_UNDEFINED  0x200
#define UAC_INPUT_TERMINAL_MICROPHONE  0x201
#define UAC_INPUT_TERMINAL_DESKTOP_MICROPHONE  0x202
#define UAC_INPUT_TERMINAL_PERSONAL_MICROPHONE  0x203
#define UAC_INPUT_TERMINAL_OMNI_DIR_MICROPHONE  0x204
#define UAC_INPUT_TERMINAL_MICROPHONE_ARRAY  0x205
#define UAC_INPUT_TERMINAL_PROC_MICROPHONE_ARRAY  0x206


/* Terminals - 2.3 Output Terminal Types */
#define UAC_OUTPUT_TERMINAL_UNDEFINED  0x300
#define UAC_OUTPUT_TERMINAL_SPEAKER  0x301
#define UAC_OUTPUT_TERMINAL_HEADPHONES  0x302
#define UAC_OUTPUT_TERMINAL_HEAD_MOUNTED_DISPLAY_AUDIO  0x303
#define UAC_OUTPUT_TERMINAL_DESKTOP_SPEAKER  0x304
#define UAC_OUTPUT_TERMINAL_ROOM_SPEAKER  0x305
#define UAC_OUTPUT_TERMINAL_COMMUNICATION_SPEAKER  0x306
#define UAC_OUTPUT_TERMINAL_LOW_FREQ_EFFECTS_SPEAKER  0x307


/* Formats - A.2 Format Type Codes */
#define UAC_FORMAT_TYPE_UNDEFINED       0x0
#define UAC_FORMAT_TYPE_I               0x1
#define UAC_FORMAT_TYPE_II              0x2
#define UAC_FORMAT_TYPE_III             0x3


/* Formats - A.1.1 Audio Data Format Type I Codes */
#define UAC_FORMAT_TYPE_I_UNDEFINED     0x0
#define UAC_FORMAT_TYPE_I_PCM           0x1
#define UAC_FORMAT_TYPE_I_PCM8          0x2
#define UAC_FORMAT_TYPE_I_IEEE_FLOAT    0x3
#define UAC_FORMAT_TYPE_I_ALAW          0x4
#define UAC_FORMAT_TYPE_I_MULAW         0x5


// CsAcIntfHdrDesc = Class-Specific AC Interface Header Descriptor. AC = Audio Control.
#define CsAcIntfHdrDesc_t(StreamCnt) \
    struct { \
        uint8_t bLength; \
        uint8_t bDescriptorType; \
        uint8_t bDescriptorSubtype; \
        uint16_t bcdADC; \
        uint16_t wTotalLength; \
        uint8_t bInCollection; \
        uint8_t baInterfaceNr[StreamCnt]; \
    } __attribute__((packed))


typedef struct
{
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bDescriptorSubtype;
    uint8_t bTerminalID;
    uint16_t wTerminalType;
    uint8_t bAssocTerminal;
    uint8_t bNrChannels;
    uint16_t wChannelConfig;
    uint8_t iChannelNames;
    uint8_t iTerminal;
} __attribute__((packed)) InputTerminalDesc_t;


typedef struct
{
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bDescriptorSubtype;
    uint8_t bTerminalID;
    uint16_t wTerminalType;
    uint8_t bAssocTerminal;
    uint8_t bSourceID;
    uint8_t iTerminal;
} __attribute__((packed)) OutputTerminalDesc_t;


#define FeatureUnitDesc_t(LogicChannelCnt) \
    struct { \
        uint8_t bLength; \
        uint8_t bDescriptorType; \
        uint8_t bDescriptorSubtype; \
        uint8_t bUnitID; \
        uint8_t bSourceID; \
        uint8_t bControlSize; \
        uint16_t bmaControls[1+(LogicChannelCnt)]; \
        uint8_t iFeature; \
    } __attribute__((packed))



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
    uint8_t bRefresh;
    uint8_t bSynchAddress;
} __attribute__((packed)) UacEpDesc_t;


// CsAsIntfDesc = Class-Specific AS Interface Descriptor.
typedef struct
{
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bDescriptorSubtype;
    uint8_t bTerminalLink;
    uint8_t bDelay;
    uint16_t wFormatTag;
} __attribute__((packed)) CsAsIntfDesc_t;



#define TypeIFormatTypeDesc_t(SamFreqCnt) \
    struct { \
        uint8_t bLength; \
        uint8_t bDescriptorType; \
        uint8_t bDescriptorSubtype; \
        uint8_t bFormatType; \
        uint8_t bNrChannels; \
        uint8_t bSubframeSize; \
        uint8_t bBitResolution; \
        uint8_t bSamFreqType; \
        uint8_t tSamFreq[SamFreqCnt][3]; \
    } __attribute__((packed))


// CsAsIsoAuDataEpDesc = Class-Specific AS Isochronous Audio Data Endpoint Descriptor.
typedef struct uac_iso_endpoint_descriptor
{
    uint8_t bLength;                  /* in bytes: 7 */
    uint8_t bDescriptorType;          /* USB_DT_CS_ENDPOINT */
    uint8_t bDescriptorSubtype;       /* EP_GENERAL */
    uint8_t bmAttributes;
    uint8_t bLockDelayUnits;
    uint16_t wLockDelay;
} __attribute__((packed)) CsAsIsoAuDataEpDesc_t;


typedef struct
{
    struct
    {
        uint8_t Originator: 4;
        uint8_t Reserved: 2;
        uint8_t MemoryContentsChanged: 1;
        uint8_t InterruptPending: 1;
    } bStatusType;
    uint8_t bOriginator;
} __attribute__((packed)) StatusWord_t;

#define STATUSWORD_ORIGINATOR_AC_INTF  0
#define STATUSWORD_ORIGINATOR_AS_INTF  1
#define STATUSWORD_ORIGINATOR_AS_EP  2



























#endif // USB_UAC_H
