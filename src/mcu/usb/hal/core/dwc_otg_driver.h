/* ==========================================================================
 * $File: //dwh/usb_iip/dev/software/otg/linux/drivers/dwc_otg_driver.h $
 * $Revision: #19 $
 * $Date: 2010/11/15 $
 * $Change: 1627671 $
 *
 * Synopsys HS OTG Linux Software Driver and documentation (hereinafter,
 * "Software") is an Unsupported proprietary work of Synopsys, Inc. unless
 * otherwise expressly agreed to in writing between Synopsys and you.
 *
 * The Software IS NOT an item of Licensed Software or Licensed Product under
 * any End User Software License Agreement or Agreement for Licensed Product
 * with Synopsys or any supplement thereto. You are permitted to use and
 * redistribute this Software in source and binary forms, with or without
 * modification, provided that redistributions of source code must retain this
 * notice. You may not view, use, disclose, copy or distribute this file or
 * any information contained herein except pursuant to this license grant from
 * Synopsys. If you do not agree with this notice, including the disclaimer
 * below, then you are not authorized to use the Software.
 *
 * THIS SOFTWARE IS BEING DISTRIBUTED BY SYNOPSYS SOLELY ON AN "AS IS" BASIS
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE HEREBY DISCLAIMED. IN NO EVENT SHALL SYNOPSYS BE LIABLE FOR ANY DIRECT,
 * INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH
 * DAMAGE.
 * ========================================================================== */
//#ifdef OTG_IP_EN
#ifndef __DWC_OTG_DRIVER_H__
#define __DWC_OTG_DRIVER_H__

/** @file
 * This file contains the interface to the Linux driver.
 */

#include "dwc_otg_core_if.h"
#include "os_sync.h"
#include "usb_config.h"

/* Type declarations */
struct dwc_otg_pcd;

/**
 * This structure is a wrapper that encapsulates the driver components used to
 * manage a single DWC_otg controller.
 */
typedef struct dwc_otg_device
{
    /** Structure containing OS-dependent stuff. KEEP THIS STRUCT AT THE
     * VERY BEGINNING OF THE DEVICE STRUCT. OSes such as FreeBSD and NetBSD
     * require this. */
    //struct os_dependent os_dep;
    /** Base address returned from ioremap() */
    void *base;
    uint32_t reg_offset;
    /** Pointer to the core interface structure. */
    dwc_otg_core_if_t *core_if;

    /** Pointer to the PCD structure. */
    struct dwc_otg_pcd *pcd;

    /** Pointer to the HCD structure. */
    //struct dwc_otg_hcd *hcd;

    /** Flag to indicate whether the common IRQ handler is installed. */
    //uint8_t common_irq_installed;

} dwc_otg_device_t;

typedef enum
{
    INTR_TYPE_ISOC,
    INTR_TYPE_OTHER,
    INTR_TYPE_ERROR
} T_USB_INTR_TYPE;

typedef struct USB_OTG_DRV_ADP
{
    dwc_otg_device_t    *otgdev;
#if !TASK_SCHEDULER_DISABLED
#ifndef _BBLITE_DCUT_ENABLE_ISO_IRQ_
//    _sema       Sema;
    void       *Sema;
#else
    union
    {
//    _sema       Sema;
        void       *Sema;
        uint32_t    signal;
    } u;
#endif
#else
    uint32_t         Sema;
#endif
#ifdef PLATFORM_FREERTOS
    xTaskHandle OTGTask;
#else
    void         *OTGTask;
#endif

#ifdef _FIX_USB20_TESTMODE_CMD_
    void         *OTGTestModeTask;
#endif
} USB_OTG_DRV_ADP, *PUSB_OTG_DRV_ADP;

/* the module parameter settings */
struct dwc_otg_driver_module_params
{
    int32_t opt;
    int32_t otg_cap;
    int32_t dma_enable;
    int32_t dma_desc_enable;
    int32_t dma_burst_size;
    int32_t speed;
    int32_t host_support_fs_ls_low_power;
    int32_t host_ls_low_power_phy_clk;
    int32_t enable_dynamic_fifo;
    int32_t data_fifo_size;
    int32_t dev_rx_fifo_size;
    int32_t dev_nperio_tx_fifo_size;
    int32_t host_rx_fifo_size;
    int32_t host_nperio_tx_fifo_size;
    int32_t host_perio_tx_fifo_size;
    int32_t max_transfer_size;
    int32_t max_packet_count;
    int32_t host_channels;
    int32_t dev_endpoints;
    int32_t phy_type;
    int32_t phy_utmi_width;
    int32_t phy_ulpi_ddr;
    int32_t phy_ulpi_ext_vbus;
    int32_t i2c_enable;
    int32_t ulpi_fs_ls;
    int32_t ts_dline;
    int32_t en_multiple_tx_fifo;
    int32_t dev_tx_fifo_size[MAX_TX_FIFOS];
    int32_t thr_ctl;
    int32_t tx_thr_length;
    int32_t rx_thr_length;
    int32_t pti_enable;
    int32_t mpi_enable;
    int32_t lpm_enable;
    int32_t besl_enable;
    int32_t baseline_besl;
    int32_t deep_besl;
    int32_t ic_usb_cap;
    int32_t ahb_thr_ratio;
    int32_t power_down;
    int32_t reload_ctl;
    int32_t dev_out_nak;
    int32_t cont_on_bna;
    int32_t ahb_single;
    int32_t otg_ver;
    int32_t adp_enable;

};


#endif

//#endif //#ifdef OTG_IP_EN

