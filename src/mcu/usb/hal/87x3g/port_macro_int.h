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
#include "hal_usb.h"
#include "errno.h"
#include "core_capacity_int.h"
#if !defined(CONFIG_SOC_SERIES_RTL87X3G)
#include "utils.h"
#include "access.h"
#endif
#if defined(CONFIG_SOC_SERIES_RTL87X3D) || defined(IC_RTL87X3E_C) || defined(IC_RTL87X3E_C)
#include "pcc_reg.h"
#elif defined(IC_RTL87X2J)
#include "rtl_utils.h"
#endif

#define DWC_E_SUCCESS       ESUCCESS
#define DWC_E_INVALID       EINVAL
#define DWC_E_NO_MEMORY     ENOMEM
#define DWC_E_NO_DEVICE     ENODEV
#define DWC_E_NOT_SUPPORTED EOPNOTSUPP
#define DWC_E_TIMEOUT       ETIMEDOUT
#define DWC_E_BUSY          EBUSY
#define DWC_E_AGAIN         EAGAIN
#define DWC_E_RESTART       ERESTART
#define DWC_E_ABORT         ECONNABORTED
#define DWC_E_SHUTDOWN      ESHUTDOWN
#define DWC_E_NO_DATA       ENODATA
#define DWC_E_DISCONNECT    ECONNRESET
#define DWC_E_UNKNOWN       EINVAL
#define DWC_E_NO_STREAM_RES ENOSR
#define DWC_E_COMMUNICATION ECOMM
#define DWC_E_OVERFLOW      EOVERFLOW
#define DWC_E_PROTOCOL      EPROTO
#define DWC_E_IN_PROGRESS   EINPROGRESS
#define DWC_E_PIPE          EPIPE
#define DWC_E_IO            EIO
#define DWC_E_NO_SPACE      ENOSPC

#define DWC_UDELAY(usecs)  platform_delay_us(usecs)

#define DWC_MDELAY(msecs) platform_delay_ms(msecs)

#if defined(CONFIG_SOC_SERIES_RTL87X3D) || defined(IC_RTL87X3E_C) || defined(IC_RTL87X2J) || defined(CONFIG_SOC_SERIES_RTL87X3G)
#if defined(IC_RTL87X2J) || defined(CONFIG_SOC_SERIES_RTL87X3G)
#define USB_OTG_REG_BASE                    0x40100000UL
#else
#define USB_OTG_REG_BASE                    0x400C0000UL
#endif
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

#define DWC_PHY_TYPE_PARAM_FS 0
#define DWC_PHY_TYPE_PARAM_UTMI 1
#define DWC_PHY_TYPE_PARAM_ULPI 2

#define PHY_TYPE                (DWC_PHY_TYPE_PARAM_UTMI)

#define MPI_SUPPORT             (true)

#if !defined(CONFIG_SOC_SERIES_RTL87X3G)
#define DMA_MODE                (DMA_MODE_SCATTER_GATHER)
#else
#define DMA_MODE                (DMA_MODE_SCATTER_GATHER)
#endif

#define PHY_UTMI_WIDTH          (16)
#define MULTIPLE_TX_FIFO_ENABLE (true)
#define DYNAMIC_FIFO_ENABLE     (true)
#if defined(CONFIG_SOC_SERIES_RTL87X3D)
#define MAX_EPS_CHANNELS        (7)//include ep0
#define MAX_TX_FIFOS            (MAX_EPS_CHANNELS)
#define TOTAL_DATA_FIFO_SIZE    (2456)
#define RX_FIFO_SIZE            (640)
#define EPn_TX_FIFO_SIZE_ARRAY  {32, 512, 256, 512, 96, 256, 256}
#elif defined(IC_RTL87X3E_C)
#define MAX_EPS_CHANNELS        (6)//include ep0
#define MAX_TX_FIFOS            (MAX_EPS_CHANNELS)
#define TOTAL_DATA_FIFO_SIZE    (2128)
#define RX_FIFO_SIZE            (512 - 48)
#define EPn_TX_FIFO_SIZE_ARRAY  {32, 512, 256, 512, 96, 128}
#elif defined(IC_RTL87X2J)
#define MAX_EPS_CHANNELS        (6)//include ep0
#define MAX_TX_FIFOS            (MAX_EPS_CHANNELS)
#define TOTAL_DATA_FIFO_SIZE    (2128)
#define RX_FIFO_SIZE            (512 - 48)
#define EPn_TX_FIFO_SIZE_ARRAY  {32, 512, 256, 512, 96, 128}
#elif defined(CONFIG_SOC_SERIES_RTL87X3G)
#define MAX_EPS_CHANNELS        (6)//include ep0
#define MAX_TX_FIFOS            (MAX_EPS_CHANNELS)
#define TOTAL_DATA_FIFO_SIZE    (2128)
#define RX_FIFO_SIZE            (512 - 48)
#define EPn_TX_FIFO_SIZE_ARRAY  {32, 512, 256, 512, 96, 128}
#endif

#define MAX(a,b)            (((a) > (b)) ? (a) : (b))
#define MIN(a,b)            (((a) < (b)) ? (a) : (b))

#define pf_delay_us(us) platform_delay_us(us)
#define pf_delay(ms) platform_delay_ms(ms)

// bbpro
#define HAL_OTG_READ32(addr)            HAL_READ32(USB_OTG_REG_BASE, (uint32_t)addr)
#define HAL_OTG_WRITE32(addr, value)    HAL_WRITE32(USB_OTG_REG_BASE, (uint32_t)addr, value)

#define HAL_OTG_MODIFY32(addr, clrmsk, setmsk)     HAL_WRITE32(USB_OTG_REG_BASE,(uint32_t)addr,\
                                                               ((HAL_READ32(USB_OTG_REG_BASE, (uint32_t)addr) & (~clrmsk)) | setmsk))

#define DWC_READ_REG32(_reg_)   HAL_OTG_READ32((uint32_t)_reg_)
#define DWC_WRITE_REG32(_reg_, _val_)   HAL_OTG_WRITE32((uint32_t)_reg_,_val_)
#define DWC_MODIFY_REG32(_reg_,_cmsk_,_smsk_)   HAL_OTG_MODIFY32((uint32_t)_reg_,_cmsk_,_smsk_)

#define USB_ASSERT(condition) { if(!condition){\
            DBG_DIRECT("usb assert fail, func:%s, line:%d", __FUNCTION__, __LINE__);\
            *((uint32_t*)0xDEADBEEF) = 0;}}

extern void btaon_fast_write_safe(uint16_t offset, uint16_t data);
extern uint16_t btaon_fast_read_safe(uint16_t offset);
#define USB_AON_REG_READ(offset)    btaon_fast_read_safe(offset)
#define USB_AON_REG_WRITE(offset, data)    btaon_fast_write_safe(offset, data)

#if defined(CONFIG_SOC_SERIES_RTL87X3D) || defined(IC_RTL87X3E_C) || defined(IC_RTL87X3E_C)
#define USB_ISOC_ISR_ENABLE()   do{ \
        RamVectorTableUpdate(USB_ISOC_IRQn, hal_usb_isoc_isr_handler); \
        SYSBLKCTRL->u_340.BITS_340.iso_int_out_en = 1;  \
    }while(0)

#define USB_ISOC_ISR_DISABLE()   do{    \
        SYSBLKCTRL->u_340.BITS_340.iso_int_out_en = 0;    \
    }while(0)
#else
#define USB_ISOC_ISR_ENABLE()

#define USB_ISOC_ISR_DISABLE()
#endif

#endif
