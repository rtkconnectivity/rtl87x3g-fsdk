#ifndef _USB_PHY_REG_DEF_H_
#define _USB_PHY_REG_DEF_H_


#define UPHY_REG_PAGE0_E0 0xE0
#define UPHY_REG_PAGE0_E1 0xE1
#define UPHY_REG_PAGE0_E2 0xE2
#define UPHY_REG_PAGE0_E3 0xE3
#define UPHY_REG_PAGE0_E4 0xE4
#define UPHY_REG_PAGE0_E5 0xE5
#define UPHY_REG_PAGE0_E6 0xE6

#define UPHY_REG_PAGE0_F0 0xF0
#define UPHY_REG_PAGE0_F1 0xF1
#define UPHY_REG_PAGE0_F2 0xF2
#define UPHY_REG_PAGE0_F3 0xF3
#define UPHY_REG_PAGE0_F4 0xF4
#define UPHY_REG_PAGE0_F5 0xF5
#define UPHY_REG_PAGE0_F6 0xF6

#define UPHY_REG_PAGE0_B6 0xB6

typedef enum {UPAGE_0 = 0, UPAGE_1, UPAGE_2} UPHY_REG_PAGE;

typedef union _DPHY_PAGE0_F0
{
    unsigned char d8;
    struct
    {
        unsigned char slb_en: 1;                //[0]
        unsigned char slb_inner: 1;         //[1]
        unsigned char sop_kk: 1;                //[2]
        unsigned char hs_lp_mode: 1;        //[3]
        unsigned char late_dllen: 1;        //[4]
        unsigned char en_err_underrun: 1; //[5]
        unsigned char discon_enable: 1; //[6]
        unsigned char dbnc_en: 1;               //[7]
    };
} DPHY_PAGE0_F0;

typedef union _DPHY_PAGE0_F1
{
    unsigned char d8;
    struct
    {
        unsigned char slb_fs: 1;        //[0]
        unsigned char tx_delay: 2;          //[2:1]
        unsigned char slb_auto_sel: 1;      //[3]
        unsigned char slb_sel: 2; //[5:4]
        unsigned char slb_rst: 1;   //[6]
        unsigned char utmi_pos_out: 1;      //[7]
    };
} DPHY_PAGE0_F1;

typedef union _DPHY_PAGE0_F2
{
    unsigned char d8;
    struct
    {
        unsigned char opmode_mode: 2;       //[1:0]
        unsigned char force_opmode: 1;      //[2]
        unsigned char termsel_mode: 1;      //[3]
        unsigned char force_termsel: 1; //[4]
        unsigned char xcvrsel_mode: 2;      //[6:5]
        unsigned char force_xcvrsel: 1; //[7]
    };
} DPHY_PAGE0_F2;

typedef union _DPHY_PAGE0_F3
{
    unsigned char d8;
    struct
    {
        unsigned char txenable_n_mode: 1;       //[0]
        unsigned char force_txenable_n: 1;      //[1]
        unsigned char txse0_mode: 1;    //[2]
        unsigned char force_txse0: 1;       //[3]
        unsigned char suspendm_mode: 1; //[4]
        unsigned char force_suspendm: 1;    //[5]
        unsigned char serial_mode: 1;       //[6]
        unsigned char force_serial: 1;  //[7]
    };
} DPHY_PAGE0_F3;


typedef union _DPHY_PAGE0_B6
{
    unsigned char d8;
    struct
    {
        unsigned char NSQ: 1;           //[0]
        unsigned char NSQ_HST: 1;           //1]
        unsigned char HSRCV: 1;     //[2]
        unsigned char HSXMPTPD: 1; //[3]
        unsigned char NHSDLLRB: 1;  //[4]
        unsigned char SLB_FAIL: 1;      //[5]
        unsigned char SLB_DONE: 1;      //[6]
        unsigned char one_bit_zero: 1;      //[7]
    };
} DPHY_PAGE0_B6;


#endif
