//#ifdef OTG_IP_EN
#ifdef USB_BC12

extern uint8_t get_bc12_hw_result(void);
extern uint8_t do_bc12_hw_det(void);
extern uint8_t usb_bc12_det(uint8_t detection_policy);
extern uint8_t do_bc12_fw_det(void);

// TODO: remove it
typedef union REG_SOC_CHARGER_DET_B
{
    // 0x2E4
    // firmware detection register

    /** raw register data */
    uint32_t d32;
    /** register bits */
    struct
    {
        uint32_t idp_src_en: 1;     //[0] , fw_write_bus[0]
        uint32_t rdm_dwn_en: 1;     //[1] , fw_write_bus[1]
        uint32_t vdp_src_en: 1;     //[2] , fw_write_bus[2]
        uint32_t idm_snk_en: 1;     //[3] , fw_write_bus[3]
        uint32_t vdm_src_en: 1;     //[4] , fw_write_bus[4]
        uint32_t idp_snk_en: 1;     //[5] , fw_write_bus[5]
        uint32_t non_std_det_en: 1; //[6] , fw_write_bus[6]
        uint32_t pow_L: 1;        //[7], fw_write_bus[7]
        uint32_t fw_ctrl_mode: 1;   //[8], 0: hw_det, 1: fw_det
        uint32_t DUMMY15_9: 7; //[15:9]
        uint32_t VDP_COMP_L: 4;     //R, [19:16]
        uint32_t VDP_LT_VLOW_L: 1;  //R, [20], 1: D+<0.8V,
        uint32_t VDM_COMP_L: 4;     //R, [24:21]
        uint32_t VDM_LT_VLOW_L: 1;  //R, [25] 0: D->0.4V or D+>0.4V
        uint32_t DUMMY31_26: 6;

    } b;
} STR_REG_SOC_CHARGER_DET_B; // eual to u_2E4


//enum ADP_TYPE {SDP_0P5A = 0,   DCP_1P5A = 1,   CDP_1P5A = 2,   OTHERS_0P5A = 3,
//               ADP_ERROR = 0xFF};
enum {DCD_A, PRI_DET, DCD_B};

// 400002E0, 400002E4
//#define REG_SOC_CHARGER_DET_A_OFFSET 0x2E0
#define REG_SOC_CHARGER_DET_B_OFFSET 0x2E4

// after bbpro3
// bypass_non_std_det: BTAON_fast_reg 0x4C8[15]
// bypass_dcd_dbnc: BTAON_fast_reg 0x4CA[6]


enum DETECTION_POLICY {DONOT_DETECT = 0, DO_HW_DETECT, DO_FW_DETECT, DO_HW_FW_COMPARE_DETECT};

#define BC12_DCD_DELAY 21
#define BC12_DCD_B_TIMEOUT 500
#define BC12_PRI_DET_DELAY 40
#define BC12_NON_STD_DELAY 10
#define BC12_WAIT_DELAY 20
#define BC12_SECOND_DET_DELAY 40

#endif//USB_BC12
//#endif//OTG_IP_EN

