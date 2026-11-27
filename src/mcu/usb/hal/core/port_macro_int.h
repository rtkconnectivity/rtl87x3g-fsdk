/**
 * @copyright Copyright (C) 2023 Realtek Semiconductor Corporation.
 *
 * @file port_macro_int.h
 * @version 1.0
 * @brief
 *
 * @note:
 */
#ifndef _PORT_MACRO_INT_H_
#define _PORT_MACRO_INT_H_
#include "dwc_otg_core_if.h"
#include "hal_usb.h"
//#include "core_capacity_int.h"

#if defined(CONFIG_SOC_SERIES_RTL8773D) || defined(CONFIG_SOC_SERIES_RTL8763E)
#define USB_OTG_REG_BASE                    0x400C0000UL
#define REG_ADDON_VENDOR_STATUS_OUT         0x3001C     //indirect write phy data
#define REG_ADDON_SLBBIST_CTRL              0x30020     // SLBBIST Control Register
#define REG_OTG_PWCSEQ_IP_OFF               0x30004     //This is in OTG IP

//4 REG_OTG_PWCSEQ_OTG
#define BIT_SHIFT_UPLL_CKRDY                5
#define BIT_MASK_UPLL_CKRDY                 0x1
#define BIT_UPLL_CKRDY(x)                   (((x) & BIT_MASK_UPLL_CKRDY) << BIT_SHIFT_UPLL_CKRDY)
#define BIT_INVC_UPLL_CKRDY                 (~(BIT_MASK_UPLL_CKRDY << BIT_SHIFT_UPLL_CKRDY))

#define BIT_SHIFT_USBOTG_EN                 8
#define BIT_MASK_USBOTG_EN                  0x1
#define BIT_USBOTG_EN(x)                    (((x) & BIT_MASK_USBOTG_EN) << BIT_SHIFT_USBOTG_EN)
#define BIT_INVC_USBOTG_EN                  (~(BIT_MASK_USBOTG_EN << BIT_SHIFT_USBOTG_EN))

#define BIT_SHIFT_USBPHY_EN                 9
#define BIT_MASK_USBPHY_EN                  0x1
#define BIT_USBPHY_EN(x)                    (((x) & BIT_MASK_USBPHY_EN) << BIT_SHIFT_USBPHY_EN)
#define BIT_INVC_USBPHY_EN                  (~(BIT_MASK_USBPHY_EN << BIT_SHIFT_USBPHY_EN))

#define BIT_SHIFT_PORETB_TOP_EN             11
#define BIT_MASK_PORETB_TOP_EN              0x1
#define BIT_PORETB_TOP_EN(x)                (((x) & BIT_MASK_PORETB_TOP_EN) << BIT_SHIFT_PORETB_TOP_EN)
#define BIT_INVC_PORETB_TOP_EN              (~(BIT_MASK_PORETB_TOP_EN << BIT_SHIFT_PORETB_TOP_EN))
#endif

#define PHY_TYPE                (DWC_PHY_TYPE_PARAM_UTMI)
#define MPI_ENABLE              (false)
#define DMA_MODE                (DMA_MODE_SCATTER_GATHER)

#define PHY_UTMI_WIDTH          (16)
#define MULTIPLE_TX_FIFO_ENABLE (true)
#define DYNAMIC_FIFO_ENABLE     (true)
#if defined(CONFIG_SOC_SERIES_RTL8773D)
#define MAX_EPS_CHANNELS        (7)//include ep0
#define MAX_TX_FIFOS            (MAX_EPS_CHANNELS)
#define TOTAL_DATA_FIFO_SIZE    (2456)
#define RX_FIFO_SIZE            (640)
#define EPn_TX_FIFO_SIZE_ARRAY  {32, 512, 256, 512, 96, 256, 256}
#elif defined(CONFIG_SOC_SERIES_RTL8763E)
#define MAX_EPS_CHANNELS        (6)//include ep0
#define MAX_TX_FIFOS            (MAX_EPS_CHANNELS)
#define TOTAL_DATA_FIFO_SIZE    (2128)
#define RX_FIFO_SIZE            (512 - 48)
#define EPn_TX_FIFO_SIZE_ARRAY  {32, 512, 256, 512, 96, 128}
#endif
#endif
