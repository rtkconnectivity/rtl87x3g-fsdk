#ifndef USB_PHY_REG_DEF_H
#define USB_PHY_REG_DEF_H
#include <stdint.h>

/* ================================================================================ */
/* ================                USB Register               ================ */
/* ===========     Reference: USB_register_BB2U_250114_v3.xlsx     =========== */
/* ================================================================================ */
#define USB_REG_PHY_PAGE0_E0    0xE0
#define USB_REG_PHY_PAGE0_E1    0xE1
#define USB_REG_PHY_PAGE0_E2    0xE2
#define USB_REG_PHY_PAGE0_E3    0xE3
#define USB_REG_PHY_PAGE0_E5    0xE5
#define USB_REG_PHY_PAGE0_E6    0xE6
#define USB_REG_PHY_PAGE1_E0    0xE0
#define USB_REG_PHY_PAGE1_E1    0xE1
#define USB_REG_PHY_PAGE1_E2    0xE2
#define USB_REG_PHY_PAGE1_E3    0xE3
#define USB_REG_PHY_PAGE1_E5    0xE5
#define USB_REG_PHY_PAGE1_E6    0xE6
#define USB_REG_PHY_PAGE1_E7    0xE7
#define USB_REG_PHY_PAGE0_F0    0xF0
#define USB_REG_PHY_PAGE0_F1    0xF1
#define USB_REG_PHY_PAGE0_F2    0xF2
#define USB_REG_PHY_PAGE0_F3    0xF3
#define USB_REG_PHY_PAGE0_F4    0xF4
#define USB_REG_PHY_PAGE0_F5    0xF5
#define USB_REG_PHY_PAGE0_F6    0xF6
#define USB_REG_PHY_PAGE0_F7    0xF7

typedef enum {UPAGE_0 = 0, UPAGE_1, UPAGE_2} UPHY_REG_PAGE;

/* USB PHY register structure */
/* Ex: 0E1, indicate page 0, and offset E1 */
typedef union _DPHY_ADDRESS
{
    unsigned char d16;
    struct
    {
        unsigned char phy_offset: 8;         //[7:0]
        unsigned char phy_page: 8;           //[15:8], but only bit [9:8] valid
    };
} DPHY_ADDRESS;

/* 0xE0     0x4010_00e0
    2:0     R/W     REG_CP                  3'b100
    3       R/W     REG_HSCK_SEL            1'b0
    5:4     R/W     REG_RX_BOOST            2'b10
    7:6     R/W     REG_PI_CAP              2'b00
 */
typedef union _USB_REG_PHY_PAGE0_E0_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t REG_CP: 3;
        uint8_t REG_HSCK_SEL: 1;
        uint8_t REG_RX_BOOST: 2;
        uint8_t REG_PI_CAP: 2;
    };
} USB_REG_PHY_PAGE0_E0_TYPE;

/* 0xE1     0x4010_00e1
    2:0     R/W     REG_SR                  3'b111
    4:3     R/W     REG_SD                  2'b01
    5       R/W     REG_Z0_EN               1'b1
    6       R/W     REG_AUTOK               1'b0
    7       R/W     REG_CAL                 1'b0
 */
typedef union _USB_REG_PHY_PAGE0_E1_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t REG_SR: 3;
        uint8_t REG_SD: 2;
        uint8_t REG_Z0_EN: 1;
        uint8_t REG_AUTOK: 1;
        uint8_t REG_CAL: 1;
    };
} USB_REG_PHY_PAGE0_E1_TYPE;

/* 0xE2     0x4010_00e2
    3:0     R/W     REG_SH                  4'b1000
    7:4     R/W     REG_SEN_DEV             4'b1000
 */
typedef union _USB_REG_PHY_PAGE0_E2_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t REG_SH: 4;
        uint8_t REG_SEN_DEV: 4;
    };
} USB_REG_PHY_PAGE0_E2_TYPE;

/* 0xE3     0x4010_00e3
    1:0     R/W     REG_RPU                 2'b01
    4:2     R/W     REG_TS                  3'b000
    6:5     R/W     REG_RPD                 2'b01
    7       R/W     REG_HSXMTPDEN           1'b1
 */
typedef union _USB_REG_PHY_PAGE0_E3_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t REG_RPU: 2;
        uint8_t REG_TS: 3;
        uint8_t REG_RPD: 2;
        uint8_t REG_HSXMTPDEN: 1;
    };
} USB_REG_PHY_PAGE0_E3_TYPE;

/* 0xE5     0x4010_00e5
    0       R/W     REG_SC                  1'b0
    1       R/W     REG_REV                 1'b1
    4:2     R/W     REG_SRC                 3'b111
    5       R/W     REG_TESTEN              1'b0
    6       R/W     REG_DBG_EN              1'b0
    7       R/W     REG_SERX_TH             1'b1
 */
typedef union _USB_REG_PHY_PAGE0_E5_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t REG_SC: 1;
        uint8_t REG_REV: 1;
        uint8_t REG_SRC: 3;
        uint8_t REG_TESTEN: 1;
        uint8_t REG_DBG_EN: 1;
        uint8_t REG_SERX_TH: 1;
    };
} USB_REG_PHY_PAGE0_E5_TYPE;

/* 0xE6     0x4010_00e6
    3:0     R/W     REG_ADJR                4'b0110
    7:4     R/W     REG_SEN_HST             4'b1001
 */
typedef union _USB_REG_PHY_PAGE0_E6_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t REG_ADJR: 4;
        uint8_t REG_SEN_HST: 4;
    };
} USB_REG_PHY_PAGE0_E6_TYPE;

/* 0xD0     0x4010_00d0
    1:0     R/W     REG_OTGVTH              2'b10
    4:2     R/W     REG_BG                  3'b011
    7:5     R/W     REG_REV                 3'b111
 */
typedef union _USB_REG_PHY_PAGE1_E0_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t REG_OTGVTH: 2;
        uint8_t REG_BG: 3;
        uint8_t REG_REV: 3;
    };
} USB_REG_PHY_PAGE1_E0_TYPE;

/* 0xD1     0x4010_00d1
    1:0     R/W     REG_PI_BIAS             2'b01
    2       R/W     REG_EN_OTG              1'b1
    7:3     R/W     REG_CKREF_DIV           5'b10000
 */
typedef union _USB_REG_PHY_PAGE1_E1_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t REG_PI_BIAS: 2;
        uint8_t REG_EN_OTG: 1;
        uint8_t REG_CKREF_DIV: 5;
    };
} USB_REG_PHY_PAGE1_E1_TYPE;

/* 0xD2     0x4010_00d2
    1:0     R/W     REG_VLDO                2'b01
    2       R/W     DUMMY                   1'b0
    3       R/W     REG_EN_NEW              1'b1
    4       R/W     REG_EN_DCP              1'b0
    5       R/W     REG_CCO_SEL             1'b1
    6       R/W     REG_CCO_BIG_KVCO        1'b1
    7       R/W     REG_USB_BYPASS_PI       1'b0
 */
typedef union _USB_REG_PHY_PAGE1_E2_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t REG_VLDO: 2;
        uint8_t DUMMY: 1;
        uint8_t REG_EN_NEW: 1;
        uint8_t REG_EN_DCP: 1;
        uint8_t REG_CCO_SEL: 1;
        uint8_t REG_CCO_BIG_KVCO: 1;
        uint8_t REG_USB_BYPASS_PI: 1;
    };
} USB_REG_PHY_PAGE1_E2_TYPE;

/* 0xD3     0x4010_00d3
    3:0     R/W     REG_TX_DUMMY            4'b0000
    7:4     R/W     REG_RX_DUMMY            4'b0100
 */
typedef union _USB_REG_PHY_PAGE1_E3_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t REG_TX_DUMMY: 4;
        uint8_t REG_RX_DUMMY: 4;
    };
} USB_REG_PHY_PAGE1_E3_TYPE;

/* 0xD5     0x4010_00d5
    7:0     R/W     REG_N_SSC               8'b00010110
 */
typedef union _USB_REG_PHY_PAGE1_E5_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t REG_N_SSC;
    };
} USB_REG_PHY_PAGE1_E5_TYPE;

/* 0xD6     0x4010_00d6
    4:0     R/W     REG_F_SSC               5'b00000
    5       R/W     REG_SSC_ORDER           1'b0
    6       R/W     REG_PI_BYPASS           1'b1
    7       R/W     REG_USB_REF_MANUAL      1'b0
 */
typedef union _USB_REG_PHY_PAGE1_E6_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t REG_F_SSC: 5;
        uint8_t REG_SSC_ORDER: 1;
        uint8_t REG_PI_BYPASS: 1;
        uint8_t REG_USB_REF_MANUAL: 1;
    };
} USB_REG_PHY_PAGE1_E6_TYPE;

/* 0xD7     0x4010_00d7
    7:0     R/W     REG_F_SSC               8'b00000000
 */
typedef union _USB_REG_PHY_PAGE1_E7_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t REG_F_SSC;
    };
} USB_REG_PHY_PAGE1_E7_TYPE;

/* 0xF0     0x4010_00f0
    0       R/W     slb_en                  1'b0
    1       R/W     slb_inner               1'b0
    2       R/W     sop_kk                  1'b1
    3       R/W     hs_lp_mode              1'b1
    4       R/W     late_dllen              1'b1
    5       R/W     en_err_underrun         1'b1
    6       R/W     discon_enable           1'b1
    7       R/W     dbnc_en                 1'b1
 */
typedef union _USB_REG_PHY_PAGE0_F0_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t slb_en: 1;
        uint8_t slb_inner: 1;
        uint8_t sop_kk: 1;
        uint8_t hs_lp_mode: 1;
        uint8_t late_dllen: 1;
        uint8_t en_err_underrun: 1;
        uint8_t discon_enable: 1;
        uint8_t dbnc_en: 1;
    };
} USB_REG_PHY_PAGE0_F0_TYPE;

/* 0xF1     0x4010_00f1
    0       R/W     slb_fs                  1'b0
    2:1     R/W     tx_delay                2'b10
    3       R/W     slb_auto_sel            1'b1
    5:4     R/W     slb_sel                 2'b00
    6       R/W     slb_rst                 1'b0
    7       R/W     utmi_pos_out            1'b1
 */
typedef union _USB_REG_PHY_PAGE0_F1_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t slb_fs: 1;
        uint8_t tx_delay: 2;
        uint8_t slb_auto_sel: 1;
        uint8_t slb_sel: 2;
        uint8_t slb_rst: 1;
        uint8_t utmi_pos_out: 1;
    };
} USB_REG_PHY_PAGE0_F1_TYPE;

/* 0xF2     0x4010_00f2
    1:0     R/W     opmode_mode             2'b00
    2       R/W     force_opmode            1'b0
    3       R/W     termsel_mode            1'b0
    4       R/W     force_termsel           1'b0
    6:5     R/W     xcvrsel_mode            2'b00
    7       R/W     force_xcvrsel           1'b0
 */
typedef union _USB_REG_PHY_PAGE0_F2_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t opmode_mode: 2;
        uint8_t force_opmode: 1;
        uint8_t termsel_mode: 1;
        uint8_t force_termsel: 1;
        uint8_t xcvrsel_mode: 2;
        uint8_t force_xcvrsel: 1;
    };
} USB_REG_PHY_PAGE0_F2_TYPE;

/* 0xF3     0x4010_00f3
    0       R/W     txenable_n_mode         1'b1
    1       R/W     force_txenable_n        1'b0
    2       R/W     txse0_mode              1'b0
    3       R/W     force_txse0             1'b0
    4       R/W     suspendm_mode           1'b1
    5       R/W     force_suspendm          1'b0
    6       R/W     serial_mode             1'b0
    7       R/W     force_serial            1'b0
 */
typedef union _USB_REG_PHY_PAGE0_F3_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t txenable_n_mode: 1;
        uint8_t force_txenable_n: 1;
        uint8_t txse0_mode: 1;
        uint8_t force_txse0: 1;
        uint8_t suspendm_mode: 1;
        uint8_t force_suspendm: 1;
        uint8_t serial_mode: 1;
        uint8_t force_serial: 1;
    };
} USB_REG_PHY_PAGE0_F3_TYPE;

/* 0xF4     0x4010_00f4
    1:0     R/W     fs_lstermenselect       2'b11
    3:2     R/W     usbphy_dbugselect       2'b10
    4       R/W     disconnect_select       1'b1
    6:5     R/W     page_sel                2'b00
    7       R/W     slb_rst_forceselect     1'b1
 */
typedef union _USB_REG_PHY_PAGE0_F4_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t fs_lstermenselect: 2;
        uint8_t usbphy_dbugselect: 2;
        uint8_t disconnect_select: 1;
        uint8_t page_sel: 2;
        uint8_t slb_rst_forceselect: 1;
    };
} USB_REG_PHY_PAGE0_F4_TYPE;

/* 0xF5     0x4010_00f5
    0       R/W     eop_det_en              1'b1
    3:1     R/W     eop_thr_2_0             3'b010
    5:4     R/W     opt_edge_sel            2'b01
    6       R/W     edge_sel                1'b0
    7       R/W     deglitch_en             1'b1
 */
typedef union _USB_REG_PHY_PAGE0_F5_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t eop_det_en: 1;
        uint8_t eop_thr_2_0: 3;
        uint8_t opt_edge_sel: 2;
        uint8_t edge_sel: 1;
        uint8_t deglitch_en: 1;
    };
} USB_REG_PHY_PAGE0_F5_TYPE;

/* 0xF6     0x4010_00f6
    0       R/W     LFOE_pre_act            1'b0
    1       R/W     oen_sel                 1'b0
    2       R/W     nsq_dly_sel             1'b0
    3       R/W     jitter_tst              1'b0
    5:4     R/W     test_pattern_speed      2'b00
    6       R/W     test_pattern_sel        1'b0
    7       R/W     test_pattern_en         1'b0
 */
typedef union _USB_REG_PHY_PAGE0_F6_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t LFOE_pre_act: 1;
        uint8_t oen_sel: 1;
        uint8_t nsq_dly_sel: 1;
        uint8_t jitter_tst: 1;
        uint8_t test_pattern_speed: 2;
        uint8_t test_pattern_sel: 1;
        uint8_t test_pattern_en: 1;
    };
} USB_REG_PHY_PAGE0_F6_TYPE;

/* 0xF7     0x4010_00f7
    0       R/W     Reg_rx_ready_bypass     1'b0
    1       R/W     reg_nsq_gating          1'b1
    2       R/W     Reg_fs_deglitch         1'b0
    3       R/W     Reg_double_sensitivity  1'b1
    5:4     R/W     Reg_nsq_hst_level       2'b11
    6       R/W     REG_NSQ_EOP_Detect      1'b0
    7       R/W     REG_tolerance           1'b0
 */
typedef union _USB_REG_PHY_PAGE0_F7_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t Reg_rx_ready_bypass: 1;
        uint8_t reg_nsq_gating: 1;
        uint8_t Reg_fs_deglitch: 1;
        uint8_t Reg_double_sensitivity: 1;
        uint8_t Reg_nsq_hst_level: 2;
        uint8_t REG_NSQ_EOP_Detect: 1;
        uint8_t REG_tolerance: 1;
    };
} USB_REG_PHY_PAGE0_F7_TYPE;


typedef union _USB_REG_PHY_PAGE0_B6_TYPE
{
    uint8_t d8;
    struct
    {
        uint8_t NSQ: 1;
        uint8_t NSQ_HST: 1;
        uint8_t HSRCV: 1;
        uint8_t HSXMPTPD: 1;
        uint8_t NHSDLLRB: 1;
        uint8_t SLB_FAIL: 1;
        uint8_t SLB_DONE: 1;
        uint8_t one_bit_zero: 1;
    };
} USB_REG_PHY_PAGE0_B6_TYPE;

#endif //#define USB_PHY_REG_DEF_H
