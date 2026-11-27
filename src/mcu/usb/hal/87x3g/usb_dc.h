#ifndef __USB_DC_H__
#define __USB_DC_H__
#include "dwc_otg_regs.h"
//#include "usb_config.h"
#include "usb_spec20.h"

#define OTG_CORE_REV_2_60a  0x4F54260A
#define OTG_CORE_REV_2_71a  0x4F54271A
#define OTG_CORE_REV_2_72a  0x4F54272A
#define OTG_CORE_REV_2_80a  0x4F54280A
#define OTG_CORE_REV_2_81a  0x4F54281A
#define OTG_CORE_REV_2_90a  0x4F54290A
#define OTG_CORE_REV_2_91a  0x4F54291A
#define OTG_CORE_REV_2_92a  0x4F54292A
#define OTG_CORE_REV_2_93a  0x4F54293A
#define OTG_CORE_REV_2_94a  0x4F54294A
#define OTG_CORE_REV_3_00a  0x4F54300A
#define OTG_CORE_REV_3_10a  0x4F54310A

// for dwc_ep::type
#define DWC_OTG_EP_TYPE_CONTROL    0
#define DWC_OTG_EP_TYPE_ISOC       1
#define DWC_OTG_EP_TYPE_BULK       2
#define DWC_OTG_EP_TYPE_INTR       3

#define USB_DC_ISR_HANDLER_HOOKS(hooks, irq, param)  do          \
    {           \
        /*        USB_PRINT_INFO3("USB_DC_ISR_HANDLER_HOOKS:0x%x-0x%x-0x%x", hooks, (hooks)->handler, irq); */\
        if((hooks) && (hooks)->handler) \
        {                           \
            (hooks)->handler(irq, param);  \
        }                           \
    }while(0)

struct _usb_dc;
typedef struct _usb_dc T_USB_DC;

struct _usb_dc_ep;
typedef struct _usb_dc_ep T_USB_DC_EP;

/**
 * States of EP0.
 */
typedef enum
{
    EP0_DISCONNECT,     /* no host */
    EP0_IDLE,
    EP0_IN_DATA_PHASE,
    EP0_OUT_DATA_PHASE,
    EP0_IN_STATUS_PHASE,
    EP0_OUT_STATUS_PHASE,
    EP0_STALL,
} T_EP0STATE;

typedef enum _usb_dc_xfer_exception
{
    USB_DC_XFER_EXCEPTION_NONE,
    USB_DC_XFER_EXCEPTION_INCOMPLETE,
    USB_DC_XFER_EXCEPTION_BNA,
    USB_DC_XFER_EXCEPTION_TKNEPDIS,
} T_USB_DC_XFER_EXCEPTION;

typedef struct _usb_dc_iso_pkt_info
{
    uint32_t offset;
    uint32_t length;
    int32_t status;
} T_USB_DC_ISO_PKT_INFO;

typedef struct _usb_dc_xfer_param
{
    uint32_t total_len;
    uint32_t xfer_len;
    uint32_t remaining_len;
    uint32_t actual_len;
    uint32_t max_xfer_len;
    uint8_t *buf;
    uint8_t sent_zlp;

    void *priv;
} T_USB_DC_XFER_PARAM;


typedef struct _usb_dc_iso_xfer_param
{
    uint32_t data_per_frame;
    uint8_t buf_proc_intrvl;
    uint8_t proc_buf_num;
    uint8_t pkt_per_frm;
    uint8_t *buf0;
    uint8_t *buf1;

    uint8_t pkt_cnt;
    T_USB_DC_ISO_PKT_INFO *pkt_info;

    void *priv;
} T_USB_DC_ISO_XFER_PARAM;

/**
 * The <code>dwc_ep</code> structure represents the state of a single
 * endpoint when acting in device mode. It contains the data items
 * needed for an endpoint to be activated and transfer packets.
 */
typedef struct dwc_ep
{
    /** EP number used for register address lookup */
    uint8_t num;
    /** EP direction 0 = OUT */
    unsigned is_in: 1;
    /** EP active. */
    unsigned active: 1;

    /**
     * Periodic Tx FIFO # for IN EPs For INTR EP set to 0 to use non-periodic
     * Tx FIFO. If dedicated Tx FIFOs are enabled Tx FIFO # FOR IN EPs*/
    unsigned tx_fifo_num: 4;
    /** EP type: 0 - Control, 1 - ISOC,  2 - BULK,  3 - INTR */
    unsigned type: 2;
    /** Max Packet bytes */
    unsigned maxpacket: 11;
    unsigned rsv: 13;

    T_USB_DC_XFER_EXCEPTION xfer_exception;
    /*for free resource when dc deinit*/
    int (*xfer_nuke)(struct dwc_ep *dwc_ep);
    union
    {
        T_USB_DC_XFER_PARAM non_iso;
        T_USB_DC_ISO_XFER_PARAM iso;
    } xfer_param;
    uint32_t frame_num;
    uint32_t bInterval;
    uint32_t next_frame;
} dwc_ep_t;

typedef struct _usb_dc_request
{
    T_HAL_USB_REQUEST_BLOCK urb;
    uint32_t buf_len;

    uint32_t buf_allocated: 1;
    uint32_t rsv: 31;
} T_USB_DC_REQUEST;

typedef int (*EP_ISR_HANDLER)(T_USB_DC_EP *ep, uint8_t epnum);
struct _usb_dc_ep
{
    /** USB EP Descriptor */
    const T_USB_ENDPOINT_DESC *desc;

    /** queue of usb_dc_requests. */
    // struct req_list queue;
    union
    {
        // T_HAL_USB_REQUEST_BLOCK *cur_req;
        T_USB_DC_REQUEST *cur_req;
        T_HAL_USB_ISO_REQUEST_BLOCK *iso_req_handle;
    };


    uint8_t stopped: 1;
    uint8_t stall: 1;
    uint8_t rsv: 6;
    uint8_t addr;
    uint16_t magic;

    /** DWC_otg ep data. */
    dwc_ep_t dwc_ep;

    /** Pointer to PCD */
    T_USB_DC *pcd;

    EP_ISR_HANDLER isr_handler;

    void *priv;
};

typedef enum usb_dc_lx_state
{
    /** On state */
    USB_DC_LX_STATE_L0,
    /** LPM sleep state*/
    USB_DC_LX_STATE_L1,
    /** USB suspend state*/
    USB_DC_LX_STATE_L2,
    /** Off state*/
    USB_DC_LX_STATE_L3
} T_USB_DC_LX_STATE;

#define PCD_EP_VALIDITY_MAGIC       (0x4F4B)
#define HAL_USB_EP_HANDLE_VALIDITY_CHECK(handle) (((T_USB_DC_EP*)handle)->magic == PCD_EP_VALIDITY_MAGIC)

typedef uint32_t    dwc_dma_t;

struct _usb_dc
{
    T_CRITICAL_REGION_HANDLE critical_region_handle;
    // struct usb_dc_function_ops *fops;

    uint8_t phy_init_done;
    T_USB_DC_LX_STATE lx_state;
    uint8_t num_in_eps;      /**< Number # of Tx EP range: 0-15 exept ep0 */
    uint8_t num_out_eps;         /**< Number # of Rx EP range: 0-15 exept ep 0*/

    uint8_t enum_speed;

    /** State of EP0 */
    T_EP0STATE ep0state;
    uint32_t setup_desc_index;
    dwc_otg_dev_dma_desc_t *setup_desc_addr[2];
    dwc_otg_dev_dma_desc_t *in_desc_addr;
    dwc_otg_dev_dma_desc_t *out_desc_addr;
    /** SETUP packet for EP0
     * This structure is allocated as a DMA buffer on PCD initialization
     * with enough space for up to 3 setup packets.
     */
    union
    {
        T_USB_DEVICE_REQUEST req;
        uint32_t d32[2];
    } *setup_pkt;

    /* Additional buffer and flag for CTRL_WR premature case */
    uint8_t *backup_buf;
    unsigned premature_status;

    /** EP0 */
    T_USB_DC_EP ep0;

    /** Array of IN EPs. */
    T_USB_DC_EP in_ep[MAX_EPS_CHANNELS - 1];
    /** Array of OUT EPs. */
    T_USB_DC_EP out_ep[MAX_EPS_CHANNELS - 1];

    EP_ISR_HANDLER iso_iep_isr_handler;
    EP_ISR_HANDLER iso_oep_isr_handler;
    /** The test mode to enter when the tasklet is executed. */
    unsigned test_mode;

    void *priv;
};

int usb_dc_init(T_USB_DC *pcd);

int usb_dc_deinit(T_USB_DC *pcd);

int usb_dc_ep_xfer(T_USB_DC *pcd, T_USB_DC_EP *ep_handle,  T_USB_DC_REQUEST *req_handle);

int usb_dc_ep_enable(T_USB_DC *pcd,
                     const uint8_t *ep_desc, T_USB_DC_EP *ep_handle);

int usb_dc_ep_disable(T_USB_DC *pcd, T_USB_DC_EP *ep_handle);

void usb_dc_ep_set_stall(T_USB_DC *pcd, T_USB_DC_EP *ep);
void usb_dc_ep_clear_stall(T_USB_DC *pcd, T_USB_DC_EP *ep);

int usb_dc_handle_intr(T_USB_DC *pcd);

int usb_dc_iso_ep_start(T_USB_DC *pcd, T_USB_DC_EP *ep_handle,
                        T_HAL_USB_ISO_REQUEST_BLOCK *req_handle);
int usb_dc_iso_ep_stop(T_USB_DC *pcd, T_USB_DC_EP *ep_handle,
                       void *req_handle);

int usb_dc_remote_wakeup(T_USB_DC *pcd);

void usb_dc_soft_connect(T_USB_DC *pcd);
void usb_dc_soft_disconnect(T_USB_DC *pcd);
void usb_dc_do_test_mode(void *data);

int32_t usb_dc_handle_isoc_out_xfer_fail_intr(T_USB_DC *pcd, T_USB_DC_EP *ep);
int32_t usb_dc_handle_isoc_in_xfer_fail_intr(T_USB_DC *pcd, T_USB_DC_EP *ep);
int32_t usb_dc_handle_in_epn_intr_forisoirq(T_USB_DC_EP *ep, uint8_t epnum);
int32_t usb_dc_handle_out_epn_intr_forisoirq(T_USB_DC_EP *ep, uint8_t epnum);
int32_t usb_dc_handle_in_epn_intr(T_USB_DC_EP *ep, uint8_t epnum);
int32_t usb_dc_handle_out_epn_intr(T_USB_DC_EP *ep, uint8_t epnum);
typedef int (*T_USB_DC_ISO_XFER_FAIL_HANDLER)(T_USB_DC *pcd, T_USB_DC_EP *ep);

#if !MPI_SUPPORT
void usb_dc_iso_xfer_fail_handler_init(T_USB_DC_ISO_XFER_FAIL_HANDLER in_handler,
                                       T_USB_DC_ISO_XFER_FAIL_HANDLER out_handler);
#endif

void usb_dc_flush_tx_fifo(const int num);
void usb_dc_flush_rx_fifo(void);

void usb_dc_enable_global_interrupts(void);
void usb_dc_disable_global_interrupts(void);
int32_t usb_dc_handle_common_intr(T_USB_DC *udc);

void usb_dc_ep_interrupt_enable(T_USB_DC_EP *ep);
void usb_dc_ep_interrupt_disable(T_USB_DC_EP *ep);
#endif
