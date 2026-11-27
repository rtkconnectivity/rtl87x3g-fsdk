#ifndef __USB_HC__
#define __USB_HC__
#include <stdint.h>
#include "usb_utils.h"
#include "hal_usbh.h"
#include "usb_portable.h"
#include "dwc_otg_regs.h"
//#include "usb_hc_perio_xfer.h"

#define USB_HC_CHANNEL_MAX      (8)
#define USB_HC_SPLIT_MAX_XFER_LEN   (188)

#define CLEAR_GINT(_int)    {gintsts_data_t _gintsts = {.d32 = 0}; _gintsts.b._int = 1; DWC_WRITE_REG32(&REGS_CORE_GLOBAL->gintsts, _gintsts.d32);}

#define CLEAR_HCINT(num, _int)  {hcint_data_t _hcint = {.d32 = 0}; _hcint.b._int = 1; DWC_WRITE_REG32(&REGS_HOST_CHANNELS(num)->hcint, _hcint.d32);}

struct _usb_hc;
typedef struct _usb_hc T_USB_HC;

struct _usb_hc_channel;
typedef struct _usb_hc_channel T_USB_HC_CHANNEL;

#define HCFG_FRLISTEN_8      (0)
#define USB_HC_FRAME_LIST_SIZE_8      (8)
#define HCFG_FRLISTEN_16     (1)
#define USB_HC_FRAME_LIST_SIZE_16     (16)
#define HCFG_FRLISTEN_32     (2)
#define USB_HC_FRAME_LIST_SIZE_32     (32)
#define HCFG_FRLISTEN_64     (3)
#define USB_HC_FRAME_LIST_SIZE_64     (64)


// #define HCFG_FRLISTEN                   (HCFG_FRLISTEN_32)
// #define USB_HC_FRAME_LIST_SIZE          (USB_HC_FRAME_LIST_SIZE_32)

#define HCFG_FRLISTEN                   (HCFG_FRLISTEN_64)
#define USB_HC_FRAME_LIST_SIZE          (USB_HC_FRAME_LIST_SIZE_64)

typedef enum
{
    HC_XFER_HALT_REASON_NONE,
    HC_XFER_HALT_REASON_COMPLETE,
    HC_XFER_HALT_REASON_URB_COMPLETE,
    HC_XFER_HALT_REASON_ACK,
    HC_XFER_HALT_REASON_NAK,
    HC_XFER_HALT_REASON_NYET,
    HC_XFER_HALT_REASON_STALL,
    HC_XFER_HALT_REASON_XACT_ERR,
    HC_XFER_HALT_REASON_FRAME_OVERRUN,
    HC_XFER_HALT_REASON_BABBLE_ERR,
    HC_XFER_HALT_REASON_DATA_TOGGLE_ERR,
    HC_XFER_HALT_REASON_AHB_ERR,
    HC_XFER_HALT_REASON_PERIODIC_INCOMPLETE,
    HC_XFER_HALT_REASON_URB_DEQUEUE
} T_USB_XFER_HALT_REASON;

typedef enum
{
    USB_PID_DATA0,
    USB_PID_DATA2,
    USB_PID_DATA1,
    USB_PID_MDATA,
    USB_PID_SETUP = USB_PID_MDATA,

} T_USB_PID;

typedef struct _usb_hc_xfer_param
{
    uint32_t total_len;
    uint32_t xfer_len;
    uint32_t remaining_len;
    uint32_t actual_len;
    uint32_t max_xfer_len;
    uint8_t *buf;
    uint8_t sent_zlp;
    uint8_t pkt_cnt;
    uint8_t status;

    void *priv;

} T_USB_HC_XFER_PARAM;


typedef struct _usb_dc_iso_pkt_info
{
    uint32_t offset;
    uint32_t length;
    uint32_t actual;
    int32_t status;
} T_USB_HC_ISO_PKT_INFO;

typedef struct _usb_hc_iso_xfer_param
{
    uint32_t data_per_frame;
    uint8_t buf_proc_intrvl;
    uint8_t pkt_per_frm;

    uint8_t proc_buf_num;
    uint8_t *buf0;
    uint8_t *buf1;

    uint8_t pkt_cnt;
    T_USB_HC_ISO_PKT_INFO *pkt_info0;
    T_USB_HC_ISO_PKT_INFO *pkt_info1;

    void *priv;
} T_USB_HC_ISO_XFER_PARAM;

typedef struct _usb_hc_channel_info
{
    uint8_t num;
    uint8_t dev_addr;
    uint8_t data_toggle;
    uint8_t spd;
    uint8_t do_ping;
    union
    {
        uint32_t d32;
        struct
        {
            uint32_t is_in: 1;
            uint32_t num: 4;
            uint32_t type: 2;
            uint32_t mps: 12;
            uint32_t polling: 6;//unit sof number
            uint32_t rsv: 7;
        } b;
    } ep;

    union
    {
        uint32_t d32;
        struct
        {
            uint32_t enable: 1;
            uint32_t port_addr: 7;
            uint32_t hub_addr: 7;
            uint32_t xact_pos: 2;
            uint32_t complete_split: 1;
            uint32_t rsv: 14;
        } b;
    } split;

    void *priv;

} T_USB_HC_CHANNEL_INFO;

typedef struct _usb_hc_request
{
    T_HAL_USBH_REQUEST_BLOCK urb;
    uint32_t buf_len;
} T_USB_HC_REQUEST;

typedef struct _usb_hc_iso_request
{
    T_HAL_USBH_ISO_REQUEST_BLOCK urb;
} T_USB_HC_ISO_REQUEST;

typedef enum
{
    USB_HC_CH_STATUS_IDLE,
    USB_HC_CH_STATUS_ALLOCATED,
    USB_HC_CH_STATUS_INITED,
    USB_HC_CH_STATUS_IN_PROGRESS,
    USB_HC_CH_STATUS_HALTED,
    USB_HC_CH_STATUS_ERROR,
} T_USB_HC_CH_STATUS;

typedef int (*T_USBH_CHNL_N_INTR_HANDLER)(T_USB_HC_CHANNEL *chnl, uint8_t num);
struct _usb_hc_channel
{
    uint8_t status;

    uint8_t xfer_type;

    uint8_t halt_reason;

    T_USB_HC_CHANNEL_INFO info;

    union
    {
        T_USB_HC_XFER_PARAM xfer_param;
        T_USB_HC_ISO_XFER_PARAM iso_xfer_param;
    };

    union
    {
        T_USB_HC_REQUEST *cur_req;
        T_USB_HC_ISO_REQUEST *cur_iso_req;
    };

    T_USBH_CHNL_N_INTR_HANDLER intr_handler;

    T_USB_HC *hc;
    void *priv;

};

typedef enum
{
    USB_HC_PERIO_TYPE_ISO,      /**< Isochronous transfer */
    USB_HC_PERIO_TYPE_INTR       /**< Interrupt transfer */
} T_USB_HC_PERIO_TYPE;

/*
 * \brief Periodic frame list entry
 *
 * Each entry contains scheduled channel info (bits 0-15 for channels 0-15)
 * Reference: DWC_OTG register settings Section 8.2
 */
typedef struct _usb_hc_perio_frlist
{
    uint32_t entry[USB_HC_FRAME_LIST_SIZE];  /**< Frame list entries */
} T_USB_HC_PERIO_FRLIST;

struct _usb_hc
{
    T_USB_HC_PERIO_FRLIST frame_list;

    T_CRITICAL_REGION_HANDLE critical_region_handle;

    T_HAL_USBH_SPEED dev_spd;

    volatile union
    {
        uint32_t d32;
        struct
        {
            unsigned port_connected: 1;
            uint32_t rsv: 31;
        } b;
    } status;
    T_USB_HC_CHANNEL channels[USB_HC_CHANNEL_MAX];

    T_HAL_USBH_ISR_HOOKS *port_isr_hook;
    T_HAL_USBH_ISR_HOOKS *channel_isr_hook;
    void *priv;
} __attribute__((aligned(USB_HC_FRAME_LIST_SIZE * 4)));

static inline int usb_hc_channel_n_intr_get(uint8_t chnl_num)
{
    dwc_otg_hc_regs_t *hc_regs = REGS_HOST_CHANNELS(chnl_num);
    int hcint = DWC_READ_REG32(&hc_regs->hcint);
    int hcintmsk = DWC_READ_REG32(&hc_regs->hcintmsk);

    return (hcint & hcintmsk);
}

int usb_hc_init(T_USB_HC *hcd);
int usb_hc_deinit(T_USB_HC *hcd);
T_USB_HC_CHANNEL *usb_hc_channel_alloc(T_USB_HC *hcd);
int usb_hc_channel_free(T_USB_HC_CHANNEL *chnl);
int usb_hc_channel_init(T_USB_HC_CHANNEL *chnl);

void usb_hc_port_isr_hook_register(T_USB_HC *hcd, T_HAL_USBH_ISR_HOOKS *hook);

void usb_hc_channel_isr_hook_register(T_USB_HC *hcd, T_HAL_USBH_ISR_HOOKS *hook);

int usb_hc_xfer_start(T_USB_HC_CHANNEL *chnl, T_USB_HC_REQUEST *req);
int usb_hc_request_nuke(T_USB_HC *hcd);

/* Memory allocation hooks - can be overridden by application */
#ifndef USB_HC_MALLOC
#define USB_HC_MALLOC(size)     malloc(size)
#endif

#ifndef USB_HC_FREE
#define USB_HC_FREE(ptr)        free(ptr)
#endif

int usb_hc_port_reset(T_USB_HC *hcd);
int usb_hc_port_suspend(T_USB_HC *hcd);
int usb_hc_port_resume(T_USB_HC *hcd);

int usb_hc_port_test_control(T_USB_HC *hcd, T_USBH_TEST_MODE mode);

void usb_hc_global_intr_enable(void);
void usb_hc_global_intr_disable(void);

int usb_hc_intr_handle(T_USB_HC *hcd);

int usb_hc_sof_num_get(void);

#endif
