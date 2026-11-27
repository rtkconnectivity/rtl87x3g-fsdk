/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */


#ifndef _SMARTCARD_H_
#define _SMARTCARD_H_

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdbool.h>
#include <stdint.h>

/* Defines ------------------------------------------------------------------*/
#define SC_INIT_TIME_MAX    3
#define SC_PROTOCOL_NUM_MAX 4

#define SC_T0_BUF_SIZE_MAX  (5 + 255)
#define SC_T1_BUF_SIZE_MAX  (5 + 254)

/* ------------------------------ ATR Defines ------------------------------ */
/* Position in ATR define in ISO 7816-3. */
#define POS_TS              0
#define POS_T0              1
#define POS_TA1             2
#define POS_TB1             3
#define POS_TC1             4
#define POS_TD1             5
#define POS_TA2             6
#define POS_TB2             7
#define POS_TC2             8
#define POS_TD2             9
#define POS_TA3             10
#define POS_TB3             11
#define POS_TC3             12
#define POS_TD3             13
#define POS_TA4             14
#define POS_TB4             15
#define POS_TC4             16
#define POS_T1              17
#define POS_T2              18
#define POS_T3              19
#define POS_T4              20
#define POS_T5              21
#define POS_T6              22
#define POS_T7              23
#define POS_T8              24
#define POS_T9              25
#define POS_T10             26
#define POS_T11             27
#define POS_T12             28
#define POS_T13             29
#define POS_T14             30
#define POS_T15             31
#define POS_TCK             32

#define ATR_CHAR_LEN_MAX    33

/* ------------------------------ T1 Defines ------------------------------ */
#define SC_DEFAULT_IFSC     32
#define SC_DEFAULT_IFSD     32

/* Constants ------------------------------------------------------------------*/
/* Error status for smartcard init. */
typedef enum
{
    INIT_ERR_NOERR          = 0x00,
    INIT_ERR_UNSUPPORT      = 0x01,  // Invalid parameter
    INIT_ERR_INVALIDPARAM   = 0x01,  // Invalid parameter
    INIT_ERR_PARAM_NOSUPPORT,
    INIT_ERR_CLASS_NOSUPPORT,
    INIT_ERR_NOATR          = 0x02,
    INIT_ERR_BADATR         = 0x03,
    INIT_ERR_ATR_READ       = 4,
    INIT_ERR_ATR_DECODE     = 5,
    INIT_ERR_TS             = 6,
    INIT_ERR_T0             = 7,
    INIT_ERR_TA1            = 8,
    INIT_ERR_TD1            = 9,
    INIT_ERR_TB1            = 10,
    INIT_ERR_TC1            = 11,
    INIT_ERR_TA2            = 12,
    INIT_ERR_TC2            = 13,
    INIT_ERR_TD2            = 14,
    INIT_ERR_TA3            = 15,
    INIT_ERR_TB3            = 16,
    INIT_ERR_TA4            = 17,
    INIT_ERR_TCK            = 18,
    INIT_ERR_PPS            = 19,
    INIT_ERR_ERROR          = 20,
} SC_INIT_ERR_E;

/* State for smartcard init. */
typedef enum
{
    STATE_INIT          = 0,
    STATE_ACTIVE_T0     = 1,
    STATE_ACTIVE_T1     = 2,
    STATE_CLOCK_STOP    = 3,
} SC_STATE_E;

/* TS enum for smartcard data coding convention */
typedef enum
{
    SC_CODING_CONVENTION_DIRECT,
    SC_CODING_CONVENTION_INVERSE
} SC_CodingConvention_E;

/* TA1 enum for smartcard speed */
typedef enum
{
    SC_SPEED_372    = 372 - 1, /* defalt speed during ATR */
    SC_SPEED_64     = 64 - 1, /* ehhance speed 64 */
    SC_SPEED_32     = 32 - 1, /* ehhance speed 32 */
    SC_SPEED_16     = 16,  /* ehhance speed 16 */
} SC_SPEED_E;

/* After T=15 first TA bit8 bit7 enum for smartcard clk stop polarity */
typedef enum
{
    SC_CLK_STOP_NOT_SUPPORT = 0x00, /* bit8 bit7 defult not support clk stop feature */
    SC_CLK_STOP_LOW         = 0x40, /* STATE L */
    SC_CLK_STOP_HIGH        = 0x80, /* STATE H */
    SC_CLK_STOP_NO_PREFER   = 0xC0, /* No preference, either STATE H or STATE L, */
} SC_CLK_STOP_E;

/**
 * After T=15 first TA bit6~bit1enum for smartcard power
 *    define smartcard vcc voltage class
 *    bit3: 1.8v C class
 *    bit2: 3.0v B class
 *    bit1: 5.0v A class
 */
typedef enum
{
    SC_PWR_UNKNOWN      = 0x0,  /*!< unknow support Vcc voltage class */
    SC_PWR_CLASS_A_50V  = 0x1,  /* only support 5.0v vcc */
    SC_PWR_CLASS_B_30V  = 0x2,  /* only support 3.0v vcc */
    SC_PWR_CLASS_C_18V  = 0x4,  /* only support 1.8v vcc */
    SC_PWR_CLASS_AB     = SC_PWR_CLASS_A_50V | SC_PWR_CLASS_B_30V,
    SC_PWR_CLASS_BC     = SC_PWR_CLASS_B_30V | SC_PWR_CLASS_C_18V,
    SC_PWR_CLASS_ABC    = SC_PWR_CLASS_C_18V | SC_PWR_CLASS_B_30V | SC_PWR_CLASS_A_50V,
} SC_PWR_LEVEL_E;

typedef enum
{
    NONE,
    CRC,
    LRC,
} TCK_TYPE_E;

/* Defines ------------------------------------------------------------------*/
#ifdef ISO7816_TX_BUF_SIZE
#undef ISO7816_TX_BUF_SIZE
#define ISO7816_TX_BUF_SIZE              (5 + 256)
#else
#define ISO7816_TX_BUF_SIZE              (5 + 256)
#endif

#ifdef ISO7816_RX_BUF_SIZE
#undef ISO7816_RX_BUF_SIZE
#define ISO7816_RX_BUF_SIZE              (1 + 1 + 256)
#else
#define ISO7816_RX_BUF_SIZE              (1 + 1 + 256)
#endif

#define MAX_INIT_TIMES              3
#define MAX_ATR_CHARS               33

#define ISO7816_ETU_DEFAULT_DIV     372

/* WI:Waiting integer CWI: waiting integer N: extra guard integer */
#define ISO7816_INIT_FI             372
#define ISO7816_INIT_WI             10

/* enum for smartcard err code */
typedef enum
{
    ERR_NOERR        = 0x00,  // SIM work finished successfully
    ERR_HARDWARE     = 0x01,  // SIM controller hardware out of action or link failure
    ERR_INVALIDPARAM = 0x02,  // Invalid parameter
    ERR_NOATR        = 0x03,  // Answer To Reset is not received
    ERR_BADATR       = 0x04,  // The received ATR is not complete or right
    ERR_TB1          = 0x05,  // PI1 is not 0
    ERR_TC1          = 0x06,  // TC1 is neither 0 nor 255
    ERR_TD1          = 0x07,  // First offered protocol?is not 0
    ERR_PPS          = 0x08,  // PPS Response error
    ERR_PARITY       = 0x09,  // There is a parity error in the read data
    ERR_OVERRUN     = 0x0A,  // Overrun happened
    ERR_LESSDATA    = 0x0B,  // The number of read data is less than the planed one
    ERR_TIMEOUT     = 0x0C,  // The timer is out before the end of the service
    ERR_NOTALLOWED  = 0x0D,  // The function is not allowed at current status
    ERR_RETX        = 0x0E,  // TX data has been retransitted
    ERR_TX          = 0x0F,  // TX transmit err
    /* Begin to add status in UAI_TRANSMIT_T0T1 */
    ERR_TD2         = 0x10,  /* T=1 TD2 error  */
    ERR_EDC         = 0x11,  /* T=1 LRC error in the read data */
    ERR_NAD         = 0x12,  /* T=1 NAD is not 0 */
    ERR_LEN         = 0x13,  /* T=1 LEN is 0xff */
    ERR_SYNC        = 0x14,  /* T=1 Loss of synchronization error */
    ERR_HW          = 0x15,  /* T=1 hardware error */
    ERR_RESET       = 0x16,  /* T=1 NEED to reset */
    /* End to add status in UAI_TRANSMIT_T0T1 */
    ERR_VAL_CHECK_FAIL,       // VAL check failure
    ERR_UNSUPPORT,            // un support proterty
    ERR_LDO,            // un support proterty
} ISO7816_ERR_E;

/* State for smartcard init */
typedef enum
{
    INIT_STATE_COLD_RESET   = 1,
    INIT_STATE_RST_SET      = 2,
    INIT_STATE_ATR_WAIT     = 3,
    INIT_STATE_ATR_READ     = 4,
    INIT_STATE_ATR_DECODE   = 5,
    INIT_STATE_TS_CHECK     = 6,
    INIT_STATE_T0_CHECK     = 7,
    INIT_STATE_TA1_CHECK    = 8,
    INIT_STATE_TD1_CHECK    = 9,
    INIT_STATE_TB1_CHECK    = 10,
    INIT_STATE_TC1_CHECK    = 11,
    INIT_STATE_TA2_CHECK    = 12,
    INIT_STATE_TC2_CHECK    = 13,
    INIT_STATE_TD2_CHECK    = 14,
    INIT_STATE_TA3_CHECK    = 15,
    INIT_STATE_TB3_CHECK    = 16,
    INIT_STATE_TA4_CHECK    = 17,
    INIT_STATE_TCK_CHECK    = 18,
    INIT_STATE_SUCCESS      = 19,
    INIT_STATE_ERROR        = 20,
} ISO7816_INIT_STATE_E;

/* ATR structure - Answer To Reset -------------------------------------------*/
typedef struct
{
    uint8_t     buffer[MAX_ATR_CHARS + 1];    // Received ATR array, at most 33 characters
    uint8_t     decoded[MAX_ATR_CHARS + 1];   // Decoded ATR array
    uint8_t     byte_exist[MAX_ATR_CHARS + 1];// Flag array if the specificed ATR character exists
    uint8_t     tck;
    uint16_t    buffer_len;
} ISO7816_ATR_T;

typedef struct
{
    uint8_t                 times;
    ISO7816_INIT_STATE_E    state;
    ISO7816_ERR_E           result;
//    ISO7816_ATR_T           atr;
} ISO7816_CardInit_T;

/* TS enum for smartcard data coding convention */
typedef enum
{
    ISO7816_CONVENTION_DIRECT,
    ISO7816_CONVENTION_INVERSE
} ISO7816_CONVENTION_E;

/* After T=15 first TA bit8 bit7enum for smartcard clk stop polarity */
typedef enum
{
    ISO7816_CLK_STOP_NOT_SUPPORT = 0x00, /* bit8 bit7 defult not support clk stop feature */
    ISO7816_CLK_STOP_LOW         = 0x40, /* STATE L */
    ISO7816_CLK_STOP_HIGH        = 0x80, /* STATE H */
    ISO7816_CLK_STOP_NO_PREFER   = 0xC0, /* No preference, either STATE H or STATE L, */
} ISO7816_CLK_STOP_POL_E;

/**
 * After T=15 first TA bit6~bit1enum for smartcard power
 *    define smartcard vcc voltage class
 *    bit3: 1.8v C class
 *    bit2: 3.0v B class
 *    bit1: 5.0v A class
 */
typedef enum
{
    ISO7816_PWR_UNKNOWN      = 0x0,   /*!< unkonw simc support Vcc Voltage class */
    ISO7816_PWR_CLASS_A_50V  = 0x1, /* only support 5.0v vcc */
    ISO7816_PWR_CLASS_B_30V  = 0x2, /* only support 3.0v vcc */
    ISO7816_PWR_CLASS_C_18V  = 0x4, /* only support 1.8v vcc */
    ISO7816_PWR_CLASS_AB    = ISO7816_PWR_CLASS_A_50V | ISO7816_PWR_CLASS_B_30V,
    ISO7816_PWR_CLASS_BC        = ISO7816_PWR_CLASS_B_30V | ISO7816_PWR_CLASS_C_18V,
    ISO7816_PWR_CLASS_ABC   = ISO7816_PWR_CLASS_C_18V | ISO7816_PWR_CLASS_B_30V | ISO7816_PWR_CLASS_A_50V,
} ISO7816_PWR_LEVEL_E;

/* enum for smartcard half-duplex transmission protocal */
typedef enum
{
    ISO7816_PROTOCOL_T0,           /* half-duplex transmission of character */
    ISO7816_PROTOCOL_T1,           /* half-duplex transmission of blocks    */
    ISO7816_PROTOCOL_UNKNOW
} ISO7816_PROTOCAL_E;

/* Smartcard communication protocol context ----------------------------------*/
typedef struct
{
    uint8_t     convention;
    uint16_t    fi; //TA1
    uint8_t     di; //TA1
    uint32_t    fmax;
    uint8_t     N; //extra guard time
    SC_CLK_STOP_E x; //clock stop indicator
    SC_PWR_LEVEL_E y; //class indicator
    uint8_t     T_num;
    uint8_t     T[SC_PROTOCOL_NUM_MAX];
    uint8_t     wi;
    uint8_t     ifsc; /* Maximum length of information field which can be received by the card. */
    uint8_t     cwi; /* Character waiting time */
    uint8_t     bwi; /* Block waiting time */
    uint8_t     rc_len;
} SmartCard_ProtoParam_T;

/* struct for smartcard info */
typedef struct
{
    ISO7816_CONVENTION_E    convention;             /*!< character and coding conventions */
    bool                    is_support_clk_stop;    /*!< whether support clk stop feature */
    ISO7816_CLK_STOP_POL_E  clk_stop_pol;           /*!< STATE H or STATE L, or NO preference */
    ISO7816_PWR_LEVEL_E     power_level;            /*!< SIM_3V,SIM_5V ,SIM_1.8V*/
    SC_SPEED_E              speed;                  /*!< 372,64,32,16 */
    uint8_t                 protocol;               /*!< transmision protocol */
} ISO7816_CardInfo_T;

/* enum for sim state machine */
typedef enum
{
    STATE_INITED    = 1,    /*<! init state */
    STATE_WAIT_ATR  = 2,    /*<! wait atr state */
    STATE_ATR_PPS   = 3,    /*<! pps during atr */
    STATE_ACTIVIED  = 4,    /*<! actived state */
    STATE_DEACTIVED = 5,    /*<! deactived state */
    STATE_CLK_STOP  = 6,    /*<! clock stop state */
    STATE_MAX       = 7
} ISO7816_STATE_E;

typedef struct
{
    uint32_t                frequence;
    ISO7816_STATE_E         state;
    ISO7816_PWR_LEVEL_E     support_pwr_class;
    ISO7816_PWR_LEVEL_E     current_pwr_class;
    ISO7816_CardInfo_T      card_info;
    uint16_t                Fi;
    uint8_t                 WI;
    uint32_t                WWT; /*<! for T = 0 */
} ISO7816_GlobalData_T;

/* ADPU-Header command structure ---------------------------------------------*/
typedef struct
{
    uint8_t CLA;  /* Command class */
    uint8_t INS;  /* Operation code */
    uint8_t P1;   /* Selection Mode */
    uint8_t P2;   /* Selection Option */
} ISO7816_Header_T;

/* ADPU-Body command structure -----------------------------------------------*/
typedef struct
{
    uint8_t Lc;           /* Data field length */
    uint8_t Data[256];  /* Command parameters */
    uint8_t Le;           /* Expected length of data to be returned */
} ISO7816_Body_T;

/* ADPU Command structure ----------------------------------------------------*/
typedef struct
{
    ISO7816_Header_T header;
    ISO7816_Body_T body;
} ISO7816_ADPU_Commands_T;

/* ISO7816 response structure -----------------------------------------------------*/
typedef struct
{
    uint8_t Data[256];  /* Data returned from the card */
    uint8_t SW1;          /* Command Processing status */
    uint8_t SW2;          /* Command Processing qualification */
} ISO7816_ADPU_Responce_T;

/* ISO7816 APDU structure unification ---------------------------------------------*/
typedef struct
{
    ISO7816_ADPU_Commands_T APDU_S;
    ISO7816_ADPU_Responce_T APDU_R;
    uint8_t buffer[256];
} ISO7816_APDU_T;

extern uint8_t PTS_Flag;

ISO7816_ERR_E ISO7816_CardInit(uint8_t *pProtocol);

#ifdef __cplusplus
}
#endif

#endif /* _SMARTCARD_H_ */


