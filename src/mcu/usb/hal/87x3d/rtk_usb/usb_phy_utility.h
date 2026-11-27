#ifndef _USB_UTILITY_H_
#define _USB_UTILITY_H_

typedef union _ADDON_SLBBIST_CTRL
{
    unsigned int d32;
    struct
    {
        unsigned int slbbist_psl: 2; //[1:0]
        unsigned int rsvd0: 2;
        // control mac
        unsigned int slbbist_done: 1;   //[4]
        unsigned int slbbist_fail: 1;
        unsigned int slbbist_rst: 1;
        unsigned int slbbist_en: 1;
        unsigned int slbbist_fshsb: 1; //[8],0hs, 1fs
        unsigned int rsvd1: 15;

        // control phy
        unsigned int slb_done: 1; //[24], hw status
        unsigned int slb_fail: 1; //[25], fw clear
        unsigned int rsvd3: 4;      //[29:26]
        unsigned int slb_hs: 1; //[30],1 hs, 0 fs
        unsigned int force_lbk: 1;  //[31]  enable

    };

} ADDON_SLBBIST_CTRL;

typedef enum {lbk_pass = 0, lbk_fail, lbk_timeout_fail } USB_LBK_RESULT;

typedef enum {TESTK = 0, TESTJ, SE0_NAK} DPHY_TESTMODE;
typedef enum {FORCE_PHY_HS = 0, FORCE_PHY_FS} FORCE_PHYSPEED;
typedef enum {SE0 = 0, FS_TESTJ, FS_TESTK, HS_TESTJ, HS_TESTK, HS_CHIRPJ, HS_CHIRPK} PHY_TESTITEM;

#endif
