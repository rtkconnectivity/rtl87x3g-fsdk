//#ifdef OTG_IP_EN
#ifndef _USB_PLATFORM_H_
#define _USB_PLATFORM_H_

#include "dwc_otg_core_if.h"
#include "rtl876x.h" // for USB_OTG_REG_BASE 0x400C0000
#include "platform_utils.h"

extern uint8_t usb_dma_ram_type;

#define RAM_TYPE_DATA_ON            0
#define common_ram_alloc(size)      os_mem_zalloc((T_OS_MEM_TYPE)RAM_TYPE_DATA_ON, size)
#define dma_ram_alloc(size)         os_mem_zalloc((T_OS_MEM_TYPE)usb_dma_ram_type, size)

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

#endif
//#endif //#ifdef OTG_IP_EN


