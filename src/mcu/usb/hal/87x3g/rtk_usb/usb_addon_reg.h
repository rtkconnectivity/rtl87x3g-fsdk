#ifndef USB_ADDON_REG_H
#define USB_ADDON_REG_H
#include <stdint.h>
/* ================================================================================ */
/* ================                USB_ADDON Register               ================ */
/* ===========     Reference: USB_HS_register_BB2U_20241106.xlsx     =========== */
/* ================================================================================ */
#define USB_ADDON_REG_AOCR      0x30004
#define USB_ADDON_REG_AOUSR     0x3001C
#define USB_ADDON_REG_AOSCR     0x30020
#define USB_ADDON_REG_AOSCCR    0x30034
#define USB_ADDON_REG_AOSHCR    0x30038
#define USB_ADDON_REG_AOSCICR   0x3003C
#define USB_ADDON_REG_AOSISR    0x30040
/* 0x30004  0x4013_0004
    0       R/W     DUMMY_0X4_0         1'b0
    1       R/W     DIS_SUSB            1'b0
    3:2     R/W     DUMMY_0X4_3_2       2'h0
    4       R       SUSPENDM            1'b0
    5       R       UPLL_CKRDY          1'b0
    7:6     R       LS                  2'h0
    8       R/W     USB_MAC_DPHY_FEN    1'b0
    9       R/W     USB_PHY_FEN         1'b0
    10      R/W     USB_GATE_LS_EN      1'b0
    11      R/W     USB_APHY_RSTN       1'b0
    31:12   R/W     DUMMY_0X4_31_12     20'h0
 */
// typedef union _USB_ADDON_REG_AOCR_TYPE
// {
//     uint32_t d32;
//     struct
//     {
//         uint32_t DUMMY_0X4_0: 1;
//         uint32_t DIS_SUSB: 1;
//         uint32_t DUMMY_0X4_3_2: 2;
//         uint32_t SUSPENDM: 1;
//         uint32_t UPLL_CKRDY: 1;
//         uint32_t LS: 2;
//         uint32_t USB_MAC_DPHY_FEN: 1;
//         uint32_t USB_PHY_FEN: 1;
//         uint32_t USB_GATE_LS_EN: 1;
//         uint32_t USB_APHY_RSTN: 1;
//         uint32_t DUMMY_0X4_31_12: 20;
//     };
// } USB_ADDON_REG_AOCR_TYPE;
typedef union _USB_ADDON_REG_AOCR_TYPE
{
    uint32_t d32;
    struct
    {
        uint32_t DUMMY_0X4_0: 1;
        uint32_t DIS_SUSB: 1;
        uint32_t DUMMY_0X4_3_2: 2;
        uint32_t SUSPENDM: 1;
        uint32_t UPLL_CKRDY: 1;
        uint32_t LS: 2;
        uint32_t USB_MAC_DPHY_FEN: 1;
        uint32_t USB_PHY_FEN: 1;
        uint32_t USB_GATE_LS_EN: 1;
        uint32_t USB_APHY_RSTN: 1;
        uint32_t DPPULLDOWN: 1;
        uint32_t DMPULLDOWN: 1;
        uint32_t IDPULLUP: 1;
        uint32_t DUMMY_0X4_31_15: 17;
    };
} USB_ADDON_REG_AOCR_TYPE;
/* 0x3001C  0x4013_001c
    7:0     R/W     UTMI_STATUS_OUT     8'h0
    31:8    R/W     RESERVED31_8        24'h0
 */
typedef union _USB_ADDON_REG_AOUSR_TYPE
{
    uint32_t d32;
    struct
    {
        uint32_t UTMI_STATUS_OUT: 8;
        uint32_t RESERVED31_8: 24;
    };
} USB_ADDON_REG_AOUSR_TYPE;
/* 0x30020  0x4013_0020
    1:0     R/W     SLBBIST_PSL         2'b00
    3:2     R/W     DUMMY_0X20_3_2      2'b00
    4       R/W     SLBBIST_DONE        1'b0
    5       R/W     SLBBIST_FAIL        1'b0
    6       R/W     SLBBIST_RST         1'b0
    7       R/W     SLBBIST_EN          1'b0
    8       R/W     SLBBIST_FSHSB       1'b0
    23:9    R/W     DUMMY_0X20_23_9     15'h0
    24      R/W     SLB_DONE            1'b0
    25      R/W     SLB_FAIL            1'b0
    29:26   R/W     DUMMY_0X20_29_26    4'b0
    30      R/W     SLB_HS              1'b0
    31      R/W     FORCE_LBK           1'b0
 */
typedef union _USB_ADDON_REG_AOSCR_TYPE
{
    uint32_t d32;
    struct
    {
        uint32_t SLBBIST_PSL: 2;
        uint32_t DUMMY_0X20_3_2: 2;
        uint32_t SLBBIST_DONE: 1;
        uint32_t SLBBIST_FAIL: 1;
        uint32_t SLBBIST_RST: 1;
        uint32_t SLBBIST_EN: 1;
        uint32_t SLBBIST_FSHSB: 1;
        uint32_t DUMMY_0X20_23_9: 15;
        uint32_t SLB_DONE: 1;
        uint32_t SLB_FAIL: 1;
        uint32_t DUMMY_0X20_29_26: 4;
        uint32_t SLB_HS: 1;
        uint32_t FORCE_LBK: 1;
    };
} USB_ADDON_REG_AOSCR_TYPE;
/* 0x30034  0x4013_0034
    18:0    R/W     SW_SOF_COUNTER      19'h08000
    30:19   R/W     RESERVED30_19       12'h0
    31      R/W     SOF_START           1'b0
 */
typedef union _USB_ADDON_REG_AOSCCR_TYPE
{
    uint32_t d32;
    struct
    {
        uint32_t SW_SOF_COUNTER: 19;
        uint32_t RESERVED30_19: 12;
        uint32_t SOF_START: 1;
    };
} USB_ADDON_REG_AOSCCR_TYPE;
/* 0x30038  0x4013_0038
    18:0    R       HW_SOF_COUNTER      19'b0
    31:19   R       RESERVED31_1        13'b0
 */
typedef union _USB_ADDON_REG_AOSHCR_TYPE
{
    uint32_t d32;
    struct
    {
        uint32_t HW_SOF_COUNTER: 19;
        uint32_t RESERVED31_1: 13;
    };
} USB_ADDON_REG_AOSHCR_TYPE;
/* 0x3003C  0x4013_003c
    0       R/W     SOF_INT_ENABLE      1'b0
    1       R/W     MODE_SELECT         1'b0
    31:2    R/W     RESERVED31_2        30'h0
 */
typedef union _USB_ADDON_REG_AOSCICR_TYPE
{
    uint32_t d32;
    struct
    {
        uint32_t SOF_INT_ENABLE: 1;
        uint32_t MODE_SELECT: 1;
        uint32_t RESERVED31_2: 30;
    };
} USB_ADDON_REG_AOSCICR_TYPE;
/* 0x30040  0x4013_0040
    0       R/W1C   SOF_INT_STS         1'b0
    31:1    R/W     RESERVED31_1        31'h0
 */
typedef union _USB_ADDON_REG_AOSISR_TYPE
{
    uint32_t d32;
    struct
    {
        uint32_t SOF_INT_STS: 1;
        uint32_t RESERVED31_1: 31;
    };
} USB_ADDON_REG_AOSISR_TYPE;
#define USB_ADDON_REG_BASE 0x40100000
#define USB_ADDON_REG_READ(Offset)\
    ((uint32_t)*((volatile uint32_t*)(USB_ADDON_REG_BASE+(Offset))))
#define USB_ADDON_REG_WRITE(Offset, Value)\
    ((*((volatile uint32_t*)(USB_ADDON_REG_BASE + (Offset)))) = (Value))
#define USB_ADDON_REG_UPDATE(Offset, Mask, Value) \
    do {\
        uint32_t temp;\
        temp = USB_ADDON_REG_READ(Offset) & ~(Mask);\
        USB_ADDON_REG_WRITE(Offset, (temp | ((Value) & (Mask))));\
    } while(0)
#define USB_ADDON_REG_READ_BITFIELD(Offset, Bitfield)                   \
    (((Offset##_TYPE)USB_ADDON_REG_READ(Offset)).Bitfield)
#define USB_ADDON_REG_WRITE_BITFIELD(Offset, Bitfield, Value)           \
    do {                                                        \
        Offset##_TYPE temp = {.d32 = USB_ADDON_REG_READ(Offset)};       \
        temp.Bitfield = Value;                                         \
        USB_ADDON_REG_WRITE(Offset, temp.d32);                          \
    } while(0)
#endif //#define USB_ADDON_REG_H
