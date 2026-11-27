
#ifndef __USB_ADDON_REG_H
#define __USB_ADDON_REG_H

#include "usb_config.h"
#include "usb_platform.h"

#define REG_ADDON_CONTRL_OFFSET              0x30004

typedef union REG_ADDON_CONTROL
{
    /** raw register data */
    uint32_t d32;
    /** register bits */
    struct
    {
        uint32_t Reserved0: 1;          //[0]
        uint32_t Reserved1: 1;      //[1]
        uint32_t Reserved3_2: 2;    //[3:2]
        uint32_t Suspend: 1;            //[4]
        uint32_t UPLL_CKRDY: 1;     //[5]
        uint32_t Reserved7_6: 2;    //[7:6]
        uint32_t USB_OTG_RSTn: 1;   //[8]
        uint32_t USB_PHY_FEN: 1;    //[9]
        uint32_t Reserved10: 1;     //[10]
        uint32_t PORETB_TOP_EN: 1;  //[11]
        uint32_t Reserved131_12: 20;    //[31:12]
    } b;
} STR_REG_ADDON_CONTROL;

#endif
