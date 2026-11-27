//#ifdef OTG_IP_EN
#ifdef USB_BC12

typedef union REG_SOC_CHARGER_DET_A
{
    // 0x2E0
    // HW detection register

    /** raw register data */
    uint32_t d32;
    /** register bits */
    struct
    {
        uint32_t det_enable: 1;//[0]
        uint32_t vbus_det: 1;
        uint32_t skip_sec_detection: 1;
        uint32_t Reserved: 1;//[3]
        uint32_t REG_LDO_USB: 4;//[7:4]
        uint32_t sdp_0p5a: 1;
        uint32_t dcp_cdp_1p5a: 1;
        uint32_t cdp_det: 1;
        uint32_t dcp_det: 1;
        uint32_t others_0p5a: 1;
        uint32_t Reserved1: 1;
        uint32_t Reserved2: 1;
        uint32_t Reserved3: 1;
        uint32_t det_is_done: 1;
        uint32_t Reserved4: 1;
        uint32_t Reserved5: 1;
        uint32_t reserved19_31: 13;
    } b;
} STR_REG_SOC_CHARGER_DET_A;


typedef union REG_SOC_CHARGER_DET_B
{
    // 0x2E4
    // firmware detection register

    /** raw register data */
    uint32_t d32;
    /** register bits */
    struct
    {
        uint32_t idp_src_en: 1;     //[0]
        uint32_t rdm_dwn_en: 1; //[1]
        uint32_t vdp_src_en: 1;     //[2]
        uint32_t idm_snk_en: 1;     //[3]
        uint32_t vdm_src_en: 1;     //[4]
        uint32_t idp_snk_en: 1;     //[5]
        uint32_t non_std_det_en: 1; //[6]
        uint32_t Rserved: 1;        //[7], this bit is not det_enable, MP hw change
        uint32_t fw_ctrl_mode: 1;   //[8], 0: hw_det, 1: fw_det
        uint32_t Reserved9_15: 7;
        uint32_t VDP_COMP_L: 4;     //R, [16:19]
        uint32_t VDP_LT_VLOW_L: 1;  //R, [20], 1: D+<0.8V,
        uint32_t VDM_COMP_L: 4;     //R, [21:24]
        uint32_t VDM_LT_VLOW_L: 1;  //R, [25] 0: D->0.4V or D+>0.4V

        uint32_t reserved26_31: 6;
    } b;
} STR_REG_SOC_CHARGER_DET_B;


//enum ADP_TYPE {SDP_0P5A = 0,   DCP_1P5A = 1,   CDP_1P5A = 2,   OTHERS_0P5A = 3,
//               ADP_ERROR = 0xFF};


#define REG_SOC_CHARGER_DET_A_OFFSET 0x2E0
#define REG_SOC_CHARGER_DET_B_OFFSET 0x2E4

#define BC12_DCD_B_TIMEOUT 500

enum DETECTION_TYPE {DONOT_DETECT = 0, DO_HW_DETECT, DO_FW_DETECT, DO_HW_FW_COMPARE_DETECT};

#endif//USB_BC12
//#endif//OTG_IP_EN

