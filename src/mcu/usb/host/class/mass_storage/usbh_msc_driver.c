/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */
#include <string.h>
#include "usb_errno.h"
#include "usb_utils.h"
#include "usbh_core.h"
#include "usbh_msc_bot.h"
#include "scsi.h"
#include "usbh_msc_driver.h"
#include "usbh_mgr_int.h"

#define T_USBH_SCSI_CAPACITY T_CAPACITY_DATA
#define T_USBH_SCSI_INQUIRY T_STD_INQUIRY_DATA
#define T_USBH_SCSI_SENSE   T_SENSE_DATA

#define USBH_LUN_MAX      (1)

#define USBH_MSC_SUBCLASS_SCSI   (0x06)

#define USBH_MSC_PROTOCOL_BOT    (0x50)

#define USBH_MSC_MAX_XFER_LEN    (4096)

#define USBH_MSC_CDS_QUEUE_NUM   (0x20)

#define CTRL_REQUEST_BOT_GET_MAX_LUN_CONSTRUCT(setup, if_num)  {\
        (setup).bmRequestType = USB_DIR_IN|USB_TYPE_CLASS|USB_RECIP_INTERFACE; \
        (setup).bRequest = USB_MS_REQ_GET_MAX_LUN; \
        (setup).wValue = 0; \
        (setup).wIndex = if_num; \
        (setup).wLength = 1; \
    }

#define CTRL_REQUEST_BOT_RESET_CONSTRUCT(setup, if_num)  {\
        (setup).bmRequestType = USB_DIR_OUT|USB_TYPE_CLASS|USB_RECIP_INTERFACE; \
        (setup).bRequest = USB_MS_REQ_BO_RESET; \
        (setup).wValue = 0; \
        (setup).wIndex = if_num; \
        (setup).wLength = 0; \
    }


#define CTRL_REQUEST_BOT_EP_CLEAR_STALL_CONSTRUCT(setup, ep_num)  {\
        (setup).bmRequestType = USB_DIR_OUT|USB_TYPE_STANDARD|USB_RECIP_ENDPOINT; \
        (setup).bRequest = USB_REQ_CODE_CLEAR_FEATURE; \
        (setup).wValue = UF_ENDPOINT_HALT; \
        (setup).wIndex = ep_num; \
        (setup).wLength = 0; \
    }

#define USBH_BOT_DIR_GET(cbw)  ((((cbw).bmCBWFlags & 0x80) == 0)? USB_PIPE_DIR_OUT:USB_PIPE_DIR_IN)
#define USBH_BOT_CSW_VALID(csw, len, cbw)  ((len == sizeof(T_CSW))&&((csw).dCSWSignature == USBH_MSC_BOT_CSW_SIGNATURE)&&((csw).dCSWTag == (cbw).dCBWTag))
#define USBH_BOT_CSW_MEANINGFUL(csw, cbw)  ((((csw).bCSWStatus == CB_STATUS_OK || (csw).bCSWStatus == CB_STATUS_FAILED) && (csw).dCSWDataResidue <= (cbw).dCBWDataTransferLength)||(csw).bCSWStatus == CB_STATUS_PHASE_ERROR)

#define SCSI_READ_CAPACITY_CONSTRUCT(cdb, lun)   {  memset(&cdb, 0, sizeof(T_SCSI_CDB_10B));   \
        cdb.op_code = SCSI_READ_CAPACITY10; \
        cdb.lun = lun; \
        cdb.len.xfer = 0; \
    }
#define CBW_SCSI_READ_CAPACITY_CONSTRUCT(cbw, tag, lun)   {   cbw.dCBWSignature = USBH_MSC_BOT_CBW_SIGNATURE;    \
        cbw.dCBWTag = tag;    \
        cbw.dCBWDataTransferLength = sizeof(T_CAPACITY_DATA);    \
        cbw.bmCBWFlags = 0x80;    \
        cbw.bCBWLUN = lun;    \
        cbw.bCBWCBLength = sizeof(T_SCSI_CDB_10B);    \
        T_SCSI_CDB_10B cdb;         \
        SCSI_READ_CAPACITY_CONSTRUCT(cdb, lun);         \
        memcpy(cbw.CBWCB, &cdb, sizeof(T_SCSI_CDB_10B));           \
    }

#define SCSI_INQUIRY_CONSTRUCT(cdb, lun)            {  memset(&cdb, 0, sizeof(T_SCSI_CDB_6B));   \
        cdb.op_code = SCSI_INQUIRY; \
        cdb.lun = lun; \
        cdb.len.alloc = sizeof(T_STD_INQUIRY_DATA); \
    }
#define CBW_SCSI_INQUIRY_CONSTRUCT(cbw, tag, lun)   {   cbw.dCBWSignature = USBH_MSC_BOT_CBW_SIGNATURE;    \
        cbw.dCBWTag = tag;    \
        cbw.dCBWDataTransferLength = sizeof(T_STD_INQUIRY_DATA);    \
        cbw.bmCBWFlags = 0x80;    \
        cbw.bCBWLUN = lun;    \
        cbw.bCBWCBLength = sizeof(T_SCSI_CDB_6B);    \
        T_SCSI_CDB_6B cdb;          \
        SCSI_INQUIRY_CONSTRUCT(cdb, lun);         \
        memcpy(cbw.CBWCB, &cdb, sizeof(T_SCSI_CDB_6B));           \
    }

#define SCSI_READ10_CONSTRUCT(cdb, lun, lba, blk_cnt)         {  memset(&cdb, 0, sizeof(T_SCSI_CDB_10B));   \
        cdb.op_code = SCSI_READ10; \
        cdb.lun = lun; \
        cdb.lba = rtk_cpu_to_be32(lba);     \
        cdb.len.xfer = rtk_cpu_to_be16(blk_cnt); \
    }
#define CBW_SCSI_READ10_CONSTRUCT(cbw, tag, lun, lba, blk_len, blk_cnt)   {   cbw.dCBWSignature = USBH_MSC_BOT_CBW_SIGNATURE;    \
        cbw.dCBWTag = tag;    \
        cbw.dCBWDataTransferLength = (blk_len) * (blk_cnt);    \
        cbw.bmCBWFlags = 0x80;    \
        cbw.bCBWLUN = lun;    \
        cbw.bCBWCBLength = sizeof(T_SCSI_CDB_10B);    \
        T_SCSI_CDB_10B cdb;         \
        SCSI_READ10_CONSTRUCT(cdb, lun, lba, blk_cnt);         \
        memcpy(cbw.CBWCB, &cdb, sizeof(T_SCSI_CDB_10B));           \
    }


#define SCSI_WRITE10_CONSTRUCT(cdb, lun, lba, blk_cnt)         {  memset(&cdb, 0, sizeof(T_SCSI_CDB_10B));   \
        cdb.op_code = SCSI_WRITE10; \
        cdb.lun = lun; \
        cdb.lba = rtk_cpu_to_be32(lba);     \
        cdb.len.xfer = rtk_cpu_to_be16(blk_cnt); \
    }
#define CBW_SCSI_WRITE10_CONSTRUCT(cbw, tag, lun,lba, blk_len, blk_cnt)   {   cbw.dCBWSignature = USBH_MSC_BOT_CBW_SIGNATURE;    \
        cbw.dCBWTag = tag;    \
        cbw.dCBWDataTransferLength = (blk_len) * (blk_cnt);    \
        cbw.bmCBWFlags = 0x00;    \
        cbw.bCBWLUN = lun;    \
        cbw.bCBWCBLength = sizeof(T_SCSI_CDB_10B);    \
        T_SCSI_CDB_10B cdb;         \
        SCSI_WRITE10_CONSTRUCT(cdb, lun, lba, blk_cnt);         \
        memcpy(cbw.CBWCB, &cdb, sizeof(T_SCSI_CDB_10B));           \
    }

#define SCSI_TEST_UNIT_READY_CONSTRUCT(cdb, lun)            {  memset(&cdb, 0, sizeof(T_SCSI_CDB_10B));   \
        cdb.op_code = SCSI_TEST_UNIT_READY; \
        cdb.lun = lun; \
        cdb.len.xfer = sizeof(T_SCSI_CDB_10B); \
    }
#define CBW_SCSI_TEST_UNIT_READY_CONSTRUCT(cbw, tag, lun)   {   cbw.dCBWSignature = USBH_MSC_BOT_CBW_SIGNATURE;    \
        cbw.dCBWTag = tag;    \
        cbw.dCBWDataTransferLength = 0;    \
        cbw.bmCBWFlags = 0x00;    \
        cbw.bCBWLUN = lun;    \
        cbw.bCBWCBLength = sizeof(T_SCSI_CDB_10B);    \
        T_SCSI_CDB_10B cdb;          \
        SCSI_TEST_UNIT_READY_CONSTRUCT(cdb, lun);         \
        memcpy(cbw.CBWCB, &cdb, sizeof(T_SCSI_CDB_10B));           \
    }

// #define SCSI_VENDOR_CONSTRUCT(cdb, lun)            {  memset(&cdb, 0, sizeof(T_SCSI_CDB_10B));   \
//         cdb.op_code = 0xFF; \
//         cdb.lun = lun; \
//         cdb.len.xfer = sizeof(T_SCSI_CDB_10B); \
//     }
// #define CBW_SCSI_VENDOR_CONSTRUCT(cbw, tag, lun)   {   cbw.dCBWSignature = USBH_MSC_BOT_CBW_SIGNATURE;    \
//         cbw.dCBWTag = tag;    \
//         cbw.dCBWDataTransferLength = 4096 + 1021;    \
//         cbw.bmCBWFlags = 0x00;    \
//         cbw.bCBWLUN = lun;    \
//         cbw.bCBWCBLength = sizeof(T_SCSI_CDB_10B);    \
//         T_SCSI_CDB_10B cdb;          \
//         SCSI_VENDOR_CONSTRUCT(cdb, lun);         \
//         memcpy(cbw.CBWCB, &cdb, sizeof(T_SCSI_CDB_10B));           \
//     }

// #define SCSI_VENDOR1_CONSTRUCT(cdb, lun)            {  memset(&cdb, 0, sizeof(T_SCSI_CDB_10B));   \
//         cdb.op_code = 0xFE; \
//         cdb.lun = lun; \
//         cdb.len.xfer = sizeof(T_SCSI_CDB_10B); \
//     }
// #define CBW_SCSI_VENDOR1_CONSTRUCT(cbw, tag, lun)   {   cbw.dCBWSignature = USBH_MSC_BOT_CBW_SIGNATURE;    \
//         cbw.dCBWTag = tag;    \
//         cbw.dCBWDataTransferLength = 4096 + 1021;    \
//         cbw.bmCBWFlags = 0x80;    \
//         cbw.bCBWLUN = lun;    \
//         cbw.bCBWCBLength = sizeof(T_SCSI_CDB_10B);    \
//         T_SCSI_CDB_10B cdb;          \
//         SCSI_VENDOR1_CONSTRUCT(cdb, lun);         \
//         memcpy(cbw.CBWCB, &cdb, sizeof(T_SCSI_CDB_10B));           \
//     }

// #define SCSI_VENDOR2_CONSTRUCT(cdb, lun)            {  memset(&cdb, 0, sizeof(T_SCSI_CDB_10B));   \
//         cdb.op_code = 0xFE; \
//         cdb.lun = lun; \
//         cdb.len.xfer = sizeof(T_SCSI_CDB_10B); \
//     }
// #define CBW_SCSI_VENDOR2_CONSTRUCT(cbw, tag, lun)   {   cbw.dCBWSignature = USBH_MSC_BOT_CBW_SIGNATURE;    \
//         cbw.dCBWTag = tag;    \
//         cbw.dCBWDataTransferLength = 1024;    \
//         cbw.bmCBWFlags = 0x80;    \
//         cbw.bCBWLUN = lun;    \
//         cbw.bCBWCBLength = sizeof(T_SCSI_CDB_10B);    \
//         T_SCSI_CDB_10B cdb;          \
//         SCSI_VENDOR2_CONSTRUCT(cdb, lun);         \
//         memcpy(cbw.CBWCB, &cdb, sizeof(T_SCSI_CDB_10B));           \
//     }

// #define SCSI_VENDOR3_CONSTRUCT(cdb, lun)            {  memset(&cdb, 0, sizeof(T_SCSI_CDB_10B));   \
//         cdb.op_code = 0xFF; \
//         cdb.lun = lun; \
//         cdb.len.xfer = sizeof(T_SCSI_CDB_10B); \
//     }
// #define CBW_SCSI_VENDOR3_CONSTRUCT(cbw, tag, lun)   {   cbw.dCBWSignature = USBH_MSC_BOT_CBW_SIGNATURE;    \
//         cbw.dCBWTag = tag;    \
//         cbw.dCBWDataTransferLength =  1024;    \
//         cbw.bmCBWFlags = 0x00;    \
//         cbw.bCBWLUN = lun;    \
//         cbw.bCBWCBLength = sizeof(T_SCSI_CDB_10B);    \
//         T_SCSI_CDB_10B cdb;          \
//         SCSI_VENDOR3_CONSTRUCT(cdb, lun);         \
//         memcpy(cbw.CBWCB, &cdb, sizeof(T_SCSI_CDB_10B));           \
//     }

#define SCSI_SENSE_REQUEST_CONSTRUCT(cdb, lun)      {  memset(&cdb, 0, sizeof(T_SCSI_CDB_6B));   \
        cdb.op_code = SCSI_REQUEST_SENSE; \
        cdb.lun = lun; \
        cdb.len.alloc = sizeof(T_SENSE_DATA); \
    }
#define CBW_SCSI_SENSE_REQUEST_CONSTRUCT(cbw, tag, lun)   {   cbw.dCBWSignature = USBH_MSC_BOT_CBW_SIGNATURE;    \
        cbw.dCBWTag = tag;    \
        cbw.dCBWDataTransferLength = sizeof(T_SENSE_DATA);    \
        cbw.bmCBWFlags = 0x80;    \
        cbw.bCBWLUN = lun;    \
        cbw.bCBWCBLength = sizeof(T_SCSI_CDB_6B);    \
        T_SCSI_CDB_6B cdb;          \
        SCSI_SENSE_REQUEST_CONSTRUCT(cdb, lun);         \
        memcpy(cbw.CBWCB, &cdb, sizeof(T_SCSI_CDB_6B));           \
    }
#define IS_SCSI_SENSE_REQUEST(cbw) (((T_SCSI_CDB_6B*)cbw.CBWCB)->op_code == SCSI_REQUEST_SENSE)

static int fail_line = 0;

typedef enum
{
    USBH_CDS_STATUS_OK,
    USBH_CDS_STATUS_UNSUPPORTED,
    USBH_CDS_STATUS_PHASE_ERROR,

} T_USBH_MSC_STATUS;

typedef enum
{
    USBH_MSC_PIPE_STATUS_ILDE,
    USBH_MSC_PIPE_STATUS_READY,
    USBH_MSC_PIPE_STATUS_STALLED,
    USBH_MSC_PIPE_STATUS_STALL_CLEARED,
} T_USBH_MSC_PIPE_STATUS;


struct _usbh_msc;
typedef struct _usbh_msc T_USBH_MSC;

typedef struct
{
    uint8_t status;
    T_USB_HOST_PIPE handle;

    T_USBH_MSC *usbh_msc;
} T_USBH_MSC_PIPE;

typedef struct _usbh_msc_lun
{
    union
    {
        uint32_t d32;
        struct
        {
            uint32_t ready: 1;
            uint32_t rsv: 31;
        } b;
    } status;

    T_USBH_SCSI_CAPACITY capacity;
    T_USBH_SCSI_INQUIRY inquiry;
    T_USBH_SCSI_SENSE sense;
} T_USBH_MSC_LUN;

struct _usbh_msc_bot_cds;
typedef struct _usbh_msc_bot_cds T_USBH_MSC_BOT_CDS;
typedef  int (*USBH_MSC_CDS_COMPLETE_CB)(T_USBH_MSC_BOT_CDS *);
struct _usbh_msc_bot_cds
{
    struct _usbh_msc_bot_cds *p_next;

    uint32_t status;

    T_CBW cbw;
    uint8_t *data;
    uint32_t len_xferd;
    uint32_t len_total;
    T_CSW csw;

    uint32_t complete_in_isr: 1;
    uint32_t rsv: 1;
    USBH_MSC_CDS_COMPLETE_CB complete;
    USBH_MSC_USER_CB user_cb;

    T_USBH_MSC *usbh_msc;

    char *trace;

    void *priv;
};

struct _usbh_msc
{
    int status;

    T_CRITICAL_REGION_HANDLE critical_region_handle;
    T_SEMA_HANDLE sema;
    uint8_t if_num;
    T_USB_ENDPOINT_DESC in_ep_desc;
    T_USB_ENDPOINT_DESC out_ep_desc;

    T_USBH_MSC_BOT_CDS *cds_cur;
    T_USB_UTILS_LIST cds_queue_idle;
    T_USB_UTILS_LIST cds_queue_pending;

    // T_USBH_MSC_BOT_CDS cds;
    T_USBH_MSC_PIPE cmd_pipe;
    T_USBH_MSC_PIPE data_pipe_in;
    T_USBH_MSC_PIPE data_pipe_out;
    T_USBH_MSC_PIPE status_pipe;

    uint32_t cbw_tag_next;

    T_USB_HOST_XFER xfer_cbw;
    T_USB_HOST_XFER xfer_data;
    T_USB_HOST_XFER xfer_csw;

    uint8_t lun_cur;
    uint8_t lun_max;
    T_USBH_MSC_LUN lun[USBH_LUN_MAX];
};

T_USBH_MSC *g_usbh_msc = NULL;

static int32_t usbh_msc_driver_bot_cbw_complete(T_USB_HOST_XFER *xfer);
static int32_t usbh_msc_driver_xfer_fail_handle(T_USB_HOST_XFER *xfer);
static int32_t usbh_msc_driver_dev_gone_handle(T_USBH_MSC *usbh_msc);
static int32_t usbh_msc_driver_bot_platform_reset_recovery(T_USBH_MSC *usbh_msc);
static int usbh_msc_driver_bot_scsi_sense_request(T_USBH_MSC *usbh_msc,  USBH_MSC_USER_CB user_cb);
static int usbh_msc_driver_scsi_bot_inquiry(T_USBH_MSC *usbh_msc);

static int32_t usbh_msc_bot_driver_cds_xfer_next(T_USBH_MSC *usbh_msc, uint32_t timeout)
{
//    uint8_t data_dir = USB_PIPE_DIR_OUT;
    T_USBH_MSC_BOT_CDS *cds = NULL;
    bool xfer_now = false;
    int s = 0;
    int ret = 0;

    USB_UTILS_CRITICAL_ENTER(s);

    if (!USB_UTILS_LIST_EMPTY(&usbh_msc->cds_queue_pending) &&  usbh_msc->cds_cur == NULL)
    {
        USB_UTILS_LIST_PEEK_REMOVE_HEAD(&usbh_msc->cds_queue_pending, T_USBH_MSC_BOT_CDS *, cds);
        usbh_msc->cds_cur = cds;
        xfer_now = true;
    }
    USB_UTILS_CRITICAL_EXIT(s);

    if (xfer_now)
    {
        usbh_msc->xfer_cbw.type = T_USB_HOST_XFER_TYPE_BULK;
        usbh_msc->xfer_cbw.pipe = usbh_msc->data_pipe_out.handle;
        usbh_msc->xfer_cbw.data = (uint8_t *)&cds->cbw;
        usbh_msc->xfer_cbw.len = sizeof(T_CBW);
        usbh_msc->xfer_cbw.complete = usbh_msc_driver_bot_cbw_complete;
        usbh_msc->xfer_cbw.complete_in_isr = cds->complete_in_isr;
        usbh_msc->xfer_cbw.priv = (void *)&usbh_msc->data_pipe_out;
        usbh_msc->xfer_cbw.trace = cds->trace;

        USB_PRINT_INFO8("usbh_msc_bot_driver_cds_xfer_next:0x%x-0x%x-0x%x-0x%x-0x%x-0x%x-0x%x-0x%x", cds,
                        &cds->cbw, cds->cbw.bCBWCBLength, cds->cbw.bmCBWFlags, cds->cbw.CBWCB[0],
                        cds->cbw.CBWCB[1], cds->cbw.CBWCB[2], cds->cbw.CBWCB[3]);
        ret = usbh_pipe_xfer_submit(usbh_msc->cmd_pipe.handle, &usbh_msc->xfer_cbw, timeout);
    }

//end:
    USB_PRINT_INFO2("usbh_msc_bot_driver_cds_xfer_next, ret:%d, fail line:%d", ret, fail_line);
    return ret;
}

static int32_t usbh_msc_driver_bot_csw_complete(T_USB_HOST_XFER *xfer)
{
    T_USBH_MSC_PIPE *msc_pipe = (T_USBH_MSC_PIPE *)xfer->priv;
    T_USBH_MSC *usbh_msc = msc_pipe->usbh_msc;
    T_USBH_MSC_BOT_CDS *cds = NULL;
    bool xfer_next = true;
    int s = 0;
    int ret = 0;

    // USB_PRINT_INFO2("usbh_msc_driver_bot_csw_complete:0x%x 0x%x", usbh_msc->cds_cur, usbh_msc->cds_cur->complete);
    // USB_PRINT_INFO8("usbh_msc_driver_bot_csw_complete:0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x", xfer->data[0], xfer->data[1], xfer->data[2], xfer->data[3], xfer->data[4],
    // xfer->data[5], xfer->data[6], xfer->data[7]);
    // USB_PRINT_INFO5("usbh_msc_driver_bot_csw_complete:0x%x 0x%x 0x%x 0x%x 0x%x", xfer->data[8], xfer->data[9], xfer->data[10], xfer->data[11], xfer->data[12]);
    USB_PRINT_INFO4("usbh_msc_driver_bot_csw_complete %d %d %d %d", xfer->status, msc_pipe->status,
                    USBH_BOT_CSW_VALID(usbh_msc->cds_cur->csw, xfer->len, usbh_msc->cds_cur->cbw),
                    usbh_msc->cds_cur->csw.bCSWStatus);
    if (xfer->status == USB_HOST_XFER_STATUS_OK)
    {
        if (!USBH_BOT_CSW_VALID(usbh_msc->cds_cur->csw, xfer->len, usbh_msc->cds_cur->cbw) ||
            (usbh_msc->cds_cur->csw.bCSWStatus == CB_STATUS_PHASE_ERROR))
        {
            //msc_pipe->status = USBH_CDS_STATUS_PHASE_ERROR;
            usbh_msc->cds_cur->status = USBH_CDS_STATUS_PHASE_ERROR;
            xfer_next = false;

            usbh_msc_driver_xfer_fail_handle(xfer);
        }
        else
        {
            if (usbh_msc->cds_cur->csw.bCSWStatus == CB_STATUS_FAILED)
            {
                usbh_msc->cds_cur->status = USBH_CDS_STATUS_UNSUPPORTED;
                usbh_msc_driver_bot_scsi_sense_request(usbh_msc, usbh_msc->cds_cur->user_cb);
            }
            else
            {
                usbh_msc->cds_cur->status = USBH_CDS_STATUS_OK;
            }
        }
        cds = usbh_msc->cds_cur;
        USB_UTILS_CRITICAL_ENTER(s);
        USB_UTILS_LIST_INSERT_TAIL(&usbh_msc->cds_queue_idle, usbh_msc->cds_cur);
        usbh_msc->cds_cur = NULL;
        USB_UTILS_CRITICAL_EXIT(s);
        usbh_msc_bot_driver_cds_xfer_next(usbh_msc, 0XFFFFFFFF);
        if (cds->complete)
        {
            cds->complete(cds);
        }
    }
    else if (xfer->status == USB_HOST_XFER_STATUS_NO_DEV)
    {
        xfer_next = false;
        usbh_msc_driver_dev_gone_handle(usbh_msc);
    }
    else
    {
        xfer_next = false;
        if (msc_pipe->status == USBH_MSC_PIPE_STATUS_READY)
        {
            msc_pipe->status = USBH_MSC_PIPE_STATUS_STALLED;
        }
        usbh_msc->cds_cur->status = USBH_CDS_STATUS_UNSUPPORTED;
        usbh_msc_driver_xfer_fail_handle(xfer);
    }

    // if (xfer_next)
    // {
    //     USB_UTILS_CRITICAL_ENTER(s);
    //     USB_UTILS_LIST_INSERT_TAIL(&usbh_msc->cds_queue_idle, usbh_msc->cds_cur);
    //     usbh_msc->cds_cur = NULL;
    //     USB_UTILS_CRITICAL_EXIT(s);
    //     usbh_msc_bot_driver_cds_xfer_next(usbh_msc, 0XFFFFFFFF);
    // }
    return ret;
}

static int32_t usbh_msc_driver_bot_csw_xfer(T_USBH_MSC *usbh_msc)
{
    int timeout = 0;
    int ret = 0;

    memset(&usbh_msc->xfer_csw, 0, sizeof(T_USB_HOST_XFER));

    usbh_msc->xfer_csw.type = T_USB_HOST_XFER_TYPE_BULK;
    usbh_msc->xfer_csw.priv = (void *)&usbh_msc->status_pipe;
    usbh_msc->xfer_csw.pipe = usbh_msc->status_pipe.handle;
    usbh_msc->xfer_csw.data = (uint8_t *)&usbh_msc->cds_cur->csw;
    usbh_msc->xfer_csw.len = sizeof(T_CSW);
    usbh_msc->xfer_csw.complete = usbh_msc_driver_bot_csw_complete;
    usbh_msc->xfer_csw.complete_in_isr = usbh_msc->cds_cur->complete_in_isr;
    USB_PRINT_INFO3("usbh_msc_driver_bot_csw_xfer:%d, 0x%x 0x%x", usbh_msc->status_pipe.status,
                    usbh_msc->cds_cur, &usbh_msc->cds_cur->csw);
    ret = usbh_pipe_xfer_submit(usbh_msc->xfer_csw.pipe, &usbh_msc->xfer_csw, timeout);

    return ret;
}

static int32_t usbh_msc_driver_bot_data_complete(T_USB_HOST_XFER *xfer);

static int32_t usbh_msc_driver_bot_data_xfer(T_USBH_MSC *usbh_msc, uint8_t *data, uint32_t len)
{
    T_CBW *cbw = &usbh_msc->cds_cur->cbw;
    int timeout = 0;
    int ret = 0;

    usbh_msc->xfer_data.type = T_USB_HOST_XFER_TYPE_BULK;

    if (USBH_BOT_DIR_GET(*cbw) == USB_PIPE_DIR_OUT)
    {
        usbh_msc->xfer_data.pipe = usbh_msc->data_pipe_out.handle;
        usbh_msc->xfer_data.priv = (void *)&usbh_msc->data_pipe_out;
    }
    else
    {
        usbh_msc->xfer_data.pipe = usbh_msc->data_pipe_in.handle;
        usbh_msc->xfer_data.priv = (void *)&usbh_msc->data_pipe_in;
    }

    usbh_msc->xfer_data.data = data;
    usbh_msc->xfer_data.len = (len <= USBH_MSC_MAX_XFER_LEN) ? len : USBH_MSC_MAX_XFER_LEN;
    usbh_msc->xfer_data.complete = usbh_msc_driver_bot_data_complete;
    usbh_msc->xfer_data.complete_in_isr = usbh_msc->cds_cur->complete_in_isr;


    ret = usbh_pipe_xfer_submit(usbh_msc->xfer_data.pipe, &usbh_msc->xfer_data, timeout);

    return ret;

}

static int32_t usbh_msc_driver_bot_data_continue(T_USBH_MSC *usbh_msc, uint8_t *data, uint32_t len)
{
    int timeout = 0;
    int ret = 0;

    usbh_msc->xfer_data.data = data;
    usbh_msc->xfer_data.len = (len <= USBH_MSC_MAX_XFER_LEN) ? len : USBH_MSC_MAX_XFER_LEN;

    ret = usbh_pipe_xfer_submit(usbh_msc->xfer_data.pipe, &usbh_msc->xfer_data, timeout);

    return ret;

}

static int32_t usbh_msc_driver_bot_clear_ep_stall_complete(T_USB_HOST_XFER *ctrl_xfer)
{
    T_USBH_MSC_PIPE *msc_pipe = (T_USBH_MSC_PIPE *)ctrl_xfer->priv;
    T_USBH_MSC *usbh_msc = msc_pipe->usbh_msc;
    int ret = 0;

    USB_PRINT_INFO1("usbh_msc_driver_bot_clear_ep_stall_complete:%d", msc_pipe->status);
    if (msc_pipe->status == USBH_MSC_PIPE_STATUS_STALLED)
    {
        msc_pipe->status = USBH_MSC_PIPE_STATUS_STALL_CLEARED;
        usbh_msc_driver_bot_csw_xfer(usbh_msc);
    }

    return ret;
}

static int32_t usbh_msc_driver_bot_platform_reset_recovery_complete(T_USB_HOST_XFER *ctrl_xfer)
{
    T_USBH_MSC *usbh_msc = (T_USBH_MSC *)ctrl_xfer->priv;
    USBH_MSC_USER_CB user_cb =  usbh_msc->cds_cur->user_cb;
    int s = 0;
    int ret = 0;

    USB_PRINT_INFO3("usbh_msc_driver_bot_platform_reset_recovery_complete: 0x%x 0x%x %d", usbh_msc,
                    usbh_msc->cds_cur, usbh_msc->cds_cur->status);


    USB_UTILS_CRITICAL_ENTER(s);
    USB_UTILS_LIST_INSERT_TAIL(&usbh_msc->cds_queue_idle, usbh_msc->cds_cur);
    usbh_msc->cds_cur = NULL;
    USB_UTILS_CRITICAL_EXIT(s);
    usbh_msc_driver_bot_scsi_sense_request(usbh_msc, user_cb);
    usbh_msc_bot_driver_cds_xfer_next(usbh_msc, 0xffffffff);


    return ret;
}

static int32_t usbh_msc_driver_bot_rest_complete(T_USB_HOST_XFER *ctrl_xfer)
{
//    T_USBH_MSC *usbh_msc = (T_USBH_MSC *)ctrl_xfer->priv;
    int ret = 0;

    USB_PRINT_INFO0("usbh_msc_driver_bot_rest_complete");

    return ret;
}

static int32_t usbh_msc_driver_bot_platform_reset_recovery(T_USBH_MSC *usbh_msc)
{
    T_USB_HOST_XFER ctrl_xfer;
    int ret = 0;

    USB_PRINT_INFO0("usbh_msc_driver_bot_platform_reset_recovery");
    memset(&ctrl_xfer, 0, sizeof(T_USB_HOST_XFER));
    ctrl_xfer.type = T_USB_HOST_XFER_TYPE_CTRL;
    CTRL_REQUEST_BOT_RESET_CONSTRUCT(ctrl_xfer.setup, usbh_msc->if_num);
    ctrl_xfer.len = ctrl_xfer.setup.wLength;
    ctrl_xfer.priv = usbh_msc;
    ret = usbh_pipe_ctrl_xfer_submit(&ctrl_xfer, 0xffffffff);

    //memset(&ctrl_xfer, 0, sizeof(T_USB_HOST_XFER));
    CTRL_REQUEST_BOT_EP_CLEAR_STALL_CONSTRUCT(ctrl_xfer.setup, usbh_msc->out_ep_desc.bEndpointAddress);
    ctrl_xfer.len = ctrl_xfer.setup.wLength;
    ret += usbh_pipe_ctrl_xfer_submit(&ctrl_xfer, 0xffffffff);

    //memset(&ctrl_xfer, 0, sizeof(T_USB_HOST_XFER));
    CTRL_REQUEST_BOT_EP_CLEAR_STALL_CONSTRUCT(ctrl_xfer.setup, usbh_msc->in_ep_desc.bEndpointAddress);
    ctrl_xfer.len = ctrl_xfer.setup.wLength;
    ctrl_xfer.complete = usbh_msc_driver_bot_platform_reset_recovery_complete;
    ret += usbh_pipe_ctrl_xfer_submit(&ctrl_xfer, 0xffffffff);

    return ret;
}

/*
 * Device removed (transfer nuked with -ESHUTDOWN).  Terminate the in-flight
 * CDS immediately: return it to the idle queue and invoke its completion so a
 * synchronous caller blocked in sema_take (read/write) wakes at once instead
 * of waiting for the full timeout.  Must NOT attempt stall recovery -- control
 * transfers to a gone device silently fail with -EPERM and never complete.
 */
static int32_t usbh_msc_driver_dev_gone_handle(T_USBH_MSC *usbh_msc)
{
    T_USBH_MSC_BOT_CDS *cds = NULL;
    int s = 0;

    USB_UTILS_CRITICAL_ENTER(s);
    cds = usbh_msc->cds_cur;
    usbh_msc->cds_cur = NULL;
    if (cds)
    {
        USB_UTILS_LIST_INSERT_TAIL(&usbh_msc->cds_queue_idle, cds);
    }
    USB_UTILS_CRITICAL_EXIT(s);

    USB_PRINT_INFO1("usbh_msc_driver_dev_gone_handle: cds 0x%x", cds);
    if (cds)
    {
        cds->status = USBH_CDS_STATUS_UNSUPPORTED;
        if (cds->complete)
        {
            cds->complete(cds);
        }
    }

    return 0;
}

static int32_t usbh_msc_driver_xfer_fail_handle(T_USB_HOST_XFER *xfer)
{
    T_USBH_MSC_PIPE *msc_pipe = (T_USBH_MSC_PIPE *)xfer->priv;
    T_USBH_MSC *usbh_msc = msc_pipe->usbh_msc;
    T_USB_HOST_XFER ctrl_xfer;
    int ret = 0;

    memset(&ctrl_xfer, 0, sizeof(ctrl_xfer));
    ctrl_xfer.type = T_USB_HOST_XFER_TYPE_CTRL;
    ctrl_xfer.priv = msc_pipe;
    USB_PRINT_INFO7("usbh_msc_driver_xfer_fail_handle %d 0x%x 0x%x 0x%x 0x%x 0x%x %d", xfer->status,
                    xfer->pipe, usbh_msc->data_pipe_in, usbh_msc->data_pipe_out.handle,
                    usbh_msc->cmd_pipe, usbh_msc->status_pipe.handle, msc_pipe->status);
    if (xfer->status != USB_HOST_XFER_STATUS_OK)
    {
        if (msc_pipe->status == USBH_MSC_PIPE_STATUS_STALLED)
        {
            T_USB_ENDPOINT_DESC *ep_desc = usbh_pipe_ep_desc_get(msc_pipe->handle);
            CTRL_REQUEST_BOT_EP_CLEAR_STALL_CONSTRUCT(ctrl_xfer.setup, ep_desc->bEndpointAddress);

            ctrl_xfer.len = ctrl_xfer.setup.wLength;
            ctrl_xfer.complete = usbh_msc_driver_bot_clear_ep_stall_complete;
            ret += usbh_pipe_ctrl_xfer_submit(&ctrl_xfer, 0xffffffff);
        }
        else if (msc_pipe->status ==  USBH_MSC_PIPE_STATUS_STALL_CLEARED)
        {
            usbh_msc_driver_bot_platform_reset_recovery(usbh_msc);

        }

        // usbh_msc_driver_bot_scsi_sense_request(usbh_msc);
    }
    else if (usbh_msc->cds_cur->status == USBH_CDS_STATUS_PHASE_ERROR)
    {
        usbh_msc_driver_bot_platform_reset_recovery(usbh_msc);
    }

    return ret;

}

static int32_t usbh_msc_driver_bot_data_complete(T_USB_HOST_XFER *xfer)
{
    T_USBH_MSC_PIPE *msc_pipe = (T_USBH_MSC_PIPE *)xfer->priv;
    T_USBH_MSC *usbh_msc = msc_pipe->usbh_msc;
    T_USBH_MSC_BOT_CDS *cds = NULL;
    uint32_t offset = 0;
    int s = 0;
    int ret = 0;

    USB_PRINT_INFO6("usbh_msc_driver_bot_data_complete:%d 0x%x 0x%x %d %d %d", xfer->status,
                    usbh_msc->cds_cur,
                    USBH_BOT_DIR_GET(usbh_msc->cds_cur->cbw), usbh_msc->cds_cur->len_xferd, xfer->len,
                    usbh_msc->cds_cur->len_total);
    // USB_PRINT_INFO4("usbh_msc_driver_bot_data_complete:0x%x 0x%x 0x%X 0x%x",
    //                 usbh_msc->cds_cur->cbw.bCBWCBLength, usbh_msc->cds_cur->cbw.bmCBWFlags,
    //                 usbh_msc->cds_cur->cbw.dCBWSignature, usbh_msc->cds_cur->cbw.dCBWDataTransferLength);
    if (xfer->status == USB_HOST_XFER_STATUS_OK)
    {
        if (USBH_BOT_DIR_GET(usbh_msc->cds_cur->cbw) == USB_PIPE_DIR_IN)
        {
            T_CSW *csw = (T_CSW *)xfer->data;
            if (USBH_BOT_CSW_VALID(*csw, xfer->len, usbh_msc->cds_cur->cbw))
            {
                if (USBH_BOT_CSW_MEANINGFUL(*csw, usbh_msc->cds_cur->cbw))
                {
                    cds = usbh_msc->cds_cur;
                    USB_UTILS_CRITICAL_ENTER(s);
                    USB_UTILS_LIST_INSERT_TAIL(&usbh_msc->cds_queue_idle, usbh_msc->cds_cur);
                    usbh_msc->cds_cur = NULL;
                    USB_UTILS_CRITICAL_EXIT(s);
                    usbh_msc_bot_driver_cds_xfer_next(usbh_msc, 0XFFFFFFFF);
                    if (cds->complete)
                    {
                        cds->complete(cds);
                    }
                    // if (usbh_msc->cds_cur->complete)
                    // {
                    //     ret = usbh_msc->cds_cur->complete(usbh_msc->cds_cur);
                    // }
                }
            }
            else
            {
                offset = usbh_msc->cds_cur->len_xferd;

                memcpy(usbh_msc->cds_cur->data + offset, xfer->data, xfer->len);
                // USB_PRINT_INFO1("usbh_msc_driver_bot_data_complete:0x%x", usbh_msc->cds_cur->data);
                // USB_PRINT_INFO8("usbh_msc_driver_bot_data_complete:0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x",
                //                 usbh_msc->cds_cur->data[0], usbh_msc->cds_cur->data[1], usbh_msc->cds_cur->data[2],
                //                 usbh_msc->cds_cur->data[3],
                //                 usbh_msc->cds_cur->data[4], usbh_msc->cds_cur->data[5], usbh_msc->cds_cur->data[6],
                //                 usbh_msc->cds_cur->data[7]);
                usbh_msc->cds_cur->len_xferd += xfer->len;
                if ((xfer->len % usbh_msc->in_ep_desc.wMaxPacketSize) == 0 &&
                    usbh_msc->cds_cur->len_xferd < usbh_msc->cds_cur->len_total)
                {
                    usbh_msc_driver_bot_data_continue(usbh_msc, usbh_msc->cds_cur->data + usbh_msc->cds_cur->len_xferd,
                                                      usbh_msc->cds_cur->len_total - usbh_msc->cds_cur->len_xferd);

                }
                else
                {
                    usbh_msc_driver_bot_csw_xfer(usbh_msc);
                }
            }

        }
        else
        {

            usbh_msc->cds_cur->len_xferd += xfer->len;
            if ((xfer->len % usbh_msc->in_ep_desc.wMaxPacketSize) == 0 &&
                usbh_msc->cds_cur->len_xferd < usbh_msc->cds_cur->len_total)
            {

                usbh_msc_driver_bot_data_continue(usbh_msc, usbh_msc->cds_cur->data + usbh_msc->cds_cur->len_xferd,
                                                  usbh_msc->cds_cur->len_total - usbh_msc->cds_cur->len_xferd);

            }
            else
            {

            }
        }
    }
    else if (xfer->status == USB_HOST_XFER_STATUS_NO_DEV)
    {
        usbh_msc_driver_dev_gone_handle(usbh_msc);
    }
    else
    {
        USB_PRINT_INFO1("usbh_msc_driver_bot_data_complete msc_pipe 0x%x", msc_pipe);
        msc_pipe->status = USBH_MSC_PIPE_STATUS_STALLED;
        usbh_msc_driver_xfer_fail_handle(xfer);
    }
    return ret;
}


static int32_t usbh_msc_driver_bot_cbw_complete(T_USB_HOST_XFER *xfer)
{
    T_USBH_MSC_PIPE *msc_pipe = (T_USBH_MSC_PIPE *)xfer->priv;
    T_USBH_MSC *usbh_msc = msc_pipe->usbh_msc;
    T_CBW *cbw = &usbh_msc->cds_cur->cbw;
//    int timeout = 0;
    int ret = 0;
    USB_PRINT_INFO1("usbh_msc_driver_bot_cbw_complete %d", cbw->dCBWDataTransferLength);

    if (xfer->status == 0)
    {
        if (cbw->dCBWDataTransferLength)
        {
            usbh_msc_driver_bot_data_xfer(usbh_msc, usbh_msc->cds_cur->data,  usbh_msc->cds_cur->len_total);
            if (USBH_BOT_DIR_GET(*cbw) == USB_PIPE_DIR_OUT)
            {
                usbh_msc_driver_bot_csw_xfer(usbh_msc);
            }
        }
        else
        {
            // usbh_msc->xfer_data.pipe = (void *)&usbh_msc->status_pipe;
            // usbh_msc->xfer_data.complete = usbh_msc_driver_bot_csw_complete;
            usbh_msc_driver_bot_csw_xfer(usbh_msc);
        }

        // ret = usbh_pipe_xfer_submit(usbh_msc->xfer_data.pipe, &usbh_msc->xfer_data, timeout);
        // if (USBH_BOT_DIR_GET(*cbw) == USB_PIPE_DIR_OUT)
        // {
        //     usbh_msc_driver_bot_csw_xfer(usbh_msc);
        // }
    }
    else if (xfer->status == USB_HOST_XFER_STATUS_NO_DEV)
    {
        usbh_msc_driver_dev_gone_handle(usbh_msc);
    }
    else
    {
        msc_pipe->status = USBH_MSC_PIPE_STATUS_STALLED;
        usbh_msc_driver_xfer_fail_handle(xfer);
    }
    return ret;
}

static int32_t usbh_msc_driver_bot_cds_xfer(T_USBH_MSC *usbh_msc, T_USBH_MSC_BOT_CDS *cds,
                                            uint32_t timeout)
{
    uint8_t data_dir = USB_PIPE_DIR_OUT;
    T_USBH_MSC_BOT_CDS *_cds = NULL;
    bool xfer_now = true;
    int s = 0;
    int ret = 0;

//    memcpy(&usbh_msc->cds, cds, sizeof(T_USBH_MSC_BOT_CDS));
    if (USB_UTILS_LIST_EMPTY(&usbh_msc->cds_queue_idle))
    {
        ret = -ENODATA;
        fail_line = __LINE__;
        goto end;
    }

    USB_UTILS_CRITICAL_ENTER(s);
    USB_UTILS_LIST_PEEK_REMOVE_HEAD(&usbh_msc->cds_queue_idle, T_USBH_MSC_BOT_CDS *, _cds);
//    USB_PRINT_INFO1("usbh_msc_driver_bot_cds_xfer 0x%x", _cds);
    memcpy(_cds, cds, sizeof(T_USBH_MSC_BOT_CDS));
    _cds->status = USBH_CDS_STATUS_OK;
    if (IS_SCSI_SENSE_REQUEST(_cds->cbw))
    {
        USB_UTILS_LIST_INSERT_HEAD(&usbh_msc->cds_queue_pending, _cds);
    }
    else
    {
        USB_UTILS_LIST_INSERT_TAIL(&usbh_msc->cds_queue_pending, _cds);
    }
    if (usbh_msc->cds_cur == NULL)
    {
        USB_UTILS_LIST_PEEK_REMOVE_HEAD(&usbh_msc->cds_queue_pending, T_USBH_MSC_BOT_CDS *, _cds);
        usbh_msc->cds_cur = _cds;
    }
    else
    {
        xfer_now = false;
    }

    USB_UTILS_CRITICAL_EXIT(s);

    if (xfer_now)
    {
        usbh_msc->xfer_cbw.type = T_USB_HOST_XFER_TYPE_BULK;
        usbh_msc->xfer_cbw.pipe = usbh_msc->data_pipe_out.handle;
        usbh_msc->xfer_cbw.data = (uint8_t *)&_cds->cbw;
        usbh_msc->xfer_cbw.len = sizeof(T_CBW);
        usbh_msc->xfer_cbw.complete = usbh_msc_driver_bot_cbw_complete;
        usbh_msc->xfer_cbw.priv = (void *)&usbh_msc->data_pipe_out;
        usbh_msc->xfer_cbw.complete_in_isr = cds->complete_in_isr;
        usbh_msc->xfer_cbw.trace = cds->trace;
        USB_PRINT_INFO8("usbh_msc_driver_bot_cds_xfer:0x%x-0x%x-0x%x-0x%x-0x%x-0x%x-0x%x-0x%x", _cds,
                        &_cds->cbw,
                        _cds->cbw.bCBWCBLength, _cds->cbw.bmCBWFlags, _cds->cbw.CBWCB[0],
                        _cds->cbw.CBWCB[1], _cds->cbw.CBWCB[2], _cds->cbw.CBWCB[3]);
        ret = usbh_pipe_xfer_submit(usbh_msc->cmd_pipe.handle, &usbh_msc->xfer_cbw, timeout);
    }

end:
    USB_PRINT_INFO2("usbh_msc_driver_bot_cds_xfer, ret:%d, fail line:%d", ret, fail_line);
    return ret;
}

static int32_t usbh_msc_driver_bot_ep_desc_proc(T_USB_HOST_CLASS_DRIVER *driver, void *param)
{
    T_USB_ENDPOINT_DESC *ep_desc = (T_USB_ENDPOINT_DESC *)param;
    T_USBH_MSC *usbh_msc = (T_USBH_MSC *)driver->priv;
    int ret = 0;

    USB_PRINT_INFO1("usbh_msc_driver_bot_ep_desc_proc 0x%x", ep_desc->bEndpointAddress);
    if (UE_GET_DIR(ep_desc->bEndpointAddress) == USB_DIR_IN)
    {
        memcpy(&usbh_msc->in_ep_desc, ep_desc, sizeof(T_USB_ENDPOINT_DESC));
        usbh_msc->data_pipe_in.handle = usbh_pipe_alloc(USB_PIPE_DIR_IN, USBH_MSC_MAX_XFER_LEN, 0);
        usbh_msc->data_pipe_in.usbh_msc = usbh_msc;
        ret = usbh_pipe_open(usbh_msc->data_pipe_in.handle, ep_desc);
        usbh_msc->data_pipe_in.status = USBH_MSC_PIPE_STATUS_READY;

        usbh_msc->status_pipe.handle = usbh_msc->data_pipe_in.handle;
        usbh_msc->status_pipe.usbh_msc = usbh_msc;
        usbh_msc->status_pipe.status = USBH_MSC_PIPE_STATUS_READY;
    }
    else
    {
        memcpy(&usbh_msc->out_ep_desc, ep_desc, sizeof(T_USB_ENDPOINT_DESC));
        usbh_msc->data_pipe_out.handle = usbh_pipe_alloc(USB_PIPE_DIR_OUT, USBH_MSC_MAX_XFER_LEN, 0);
        usbh_msc->data_pipe_out.usbh_msc = usbh_msc;
        ret = usbh_pipe_open(usbh_msc->data_pipe_out.handle, ep_desc);
        usbh_msc->data_pipe_out.status = USBH_MSC_PIPE_STATUS_READY;

        usbh_msc->cmd_pipe.handle = usbh_msc->data_pipe_out.handle;
        usbh_msc->cmd_pipe.usbh_msc = usbh_msc;
        usbh_msc->cmd_pipe.status = USBH_MSC_PIPE_STATUS_READY;
    }

    return ret;
}

static int usbh_msc_driver_bot_scsi_read_complete(T_USBH_MSC_OP_PARAM param,
                                                  T_USBH_MSC_OP_STATUS status)
{
    USB_PRINT_INFO3("usbh_msc_driver_bot_scsi_read_complete success:%d, skey:0x%x, asc:0x%x",
                    status.success,
                    status.skey, status.asc);
    return 0;
}

static int usbh_msc_driver_bot_scsi_write_complete(T_USBH_MSC_OP_PARAM param,
                                                   T_USBH_MSC_OP_STATUS status)
{
    USB_PRINT_INFO3("usbh_msc_driver_bot_scsi_write_complete success:%d, skey:0x%x, asc:0x%x",
                    status.success,
                    status.skey, status.asc);
    return 0;
}

static int usbh_msc_driver_bot_scsi_capacity_read_complete(T_USBH_MSC_BOT_CDS *cds)
{
    T_USBH_MSC *usbh_msc = cds->usbh_msc;
    T_USBH_MGR_PARAM_DEV_INFO dev_info = {0};
    T_USBH_MGR_DEV_INFO_MSC   msc_info = {0};
    int ret = 0;

    if (cds->csw.bCSWStatus == CB_STATUS_OK)
    {
        usbh_msc->lun[usbh_msc->lun_cur].capacity.lba = rtk_be32_to_cpu(((T_CAPACITY_DATA *)
                                                                         cds->data)->lba);
        usbh_msc->lun[usbh_msc->lun_cur].capacity.blk_len = rtk_be32_to_cpu(((
                                                                                 T_CAPACITY_DATA *)cds->data)->blk_len);
        msc_info.lun              = usbh_msc->lun_cur;
        msc_info.capacity.lba     = usbh_msc->lun[usbh_msc->lun_cur].capacity.lba;
        msc_info.capacity.blk_len = usbh_msc->lun[usbh_msc->lun_cur].capacity.blk_len;
        dev_info.msc = &msc_info;
        usbh_mgr_evt_dispatch(USBH_MGR_EVT_DEV_INFO_INFORM, (T_USBH_MGR_EVT_PARAM *)&dev_info);
    }

    USB_PRINT_INFO4("usbh_msc_driver_bot_scsi_capacity_read_complete bCSWStatus:%d, data:0x%x lba: 0x%x blk_len:0x%x",
                    cds->csw.bCSWStatus, &usbh_msc->lun[usbh_msc->lun_cur].capacity,
                    usbh_msc->lun[usbh_msc->lun_cur].capacity.lba, usbh_msc->lun[usbh_msc->lun_cur].capacity.blk_len);

    return ret;
}

static int usbh_msc_driver_bot_scsi_capacity_read(T_USBH_MSC *usbh_msc)
{
    uint8_t lun = usbh_msc->lun_cur;
    T_USBH_MSC_BOT_CDS cds;
    int ret = 0;

    memset(&cds, 0, sizeof(T_USBH_MSC_BOT_CDS));
    CBW_SCSI_READ_CAPACITY_CONSTRUCT(cds.cbw, usbh_msc->cbw_tag_next, lun);
    cds.len_total = cds.cbw.dCBWDataTransferLength;
    cds.data = (uint8_t *)&usbh_msc->lun[usbh_msc->lun_cur].capacity;
    cds.complete = usbh_msc_driver_bot_scsi_capacity_read_complete;
    cds.usbh_msc = usbh_msc;
    cds.trace = "scsi read capacity";
    USB_PRINT_INFO3("usbh_msc_driver_bot_scsi_capacity_read 0x%x 0x%x 0x%X", &cds, usbh_msc, cds.data);
    ret = usbh_msc_driver_bot_cds_xfer(usbh_msc, &cds, 0);

    return ret;
}

static int usbh_msc_driver_bot_scsi_test_unit_ready_complete(T_USBH_MSC_BOT_CDS *cds)
{
    T_USBH_MSC *usbh_msc = cds->usbh_msc;
    int ret = 0;

    if (cds->csw.bCSWStatus != CB_STATUS_PHASE_ERROR)
    {
        usbh_msc->lun[usbh_msc->lun_cur].status.b.ready = 1;
        usbh_msc_driver_scsi_bot_inquiry(usbh_msc);
        usbh_msc->cbw_tag_next++;
        usbh_msc_driver_bot_scsi_capacity_read(usbh_msc);
        usbh_msc->cbw_tag_next++;
    }

    USB_PRINT_INFO1("usbh_msc_driver_bot_scsi_test_unit_ready_complete bCSWStatus:%d",
                    cds->csw.bCSWStatus);

    return ret;
}

static int usbh_msc_driver_bot_scsi_test_unit_ready(T_USBH_MSC *usbh_msc)
{
    uint8_t lun = usbh_msc->lun_cur;
    T_USBH_MSC_BOT_CDS cds;
    int ret = 0;

    memset(&cds, 0, sizeof(T_USBH_MSC_BOT_CDS));
    CBW_SCSI_TEST_UNIT_READY_CONSTRUCT(cds.cbw, usbh_msc->cbw_tag_next, lun);
    cds.len_total = cds.cbw.dCBWDataTransferLength;
    cds.data = NULL;
    cds.complete = usbh_msc_driver_bot_scsi_test_unit_ready_complete;
    cds.usbh_msc = usbh_msc;
    cds.trace = "scsi test unit ready";
    USB_PRINT_INFO3("usbh_msc_driver_bot_scsi_test_unit_ready 0x%x 0x%x 0x%X", &cds, usbh_msc,
                    cds.data);
    ret = usbh_msc_driver_bot_cds_xfer(usbh_msc, &cds, 0);

    return ret;
}

static int usbh_msc_driver_bot_scsi_inquiry_complete(T_USBH_MSC_BOT_CDS *cds)
{
    T_USBH_MSC *usbh_msc = cds->usbh_msc;
    int ret = 0;

    if (cds->csw.bCSWStatus == CB_STATUS_OK)
    {
        // usbh_msc->lun[usbh_msc->lun_cur].capacity.lba = rtk_be32_to_cpu(((T_CAPACITY_DATA*)cds->data)->lba);
        // usbh_msc->lun[usbh_msc->lun_cur].capacity.blk_len = rtk_be32_to_cpu(((T_CAPACITY_DATA*)cds->data)->blk_len);
    }

    USB_PRINT_INFO8("usbh_msc_driver_bot_scsi_inquiry_complete bCSWStatus:%d, vid 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x",
                    cds->csw.bCSWStatus, usbh_msc->lun[usbh_msc->lun_cur].inquiry.vnd_id[0],
                    usbh_msc->lun[usbh_msc->lun_cur].inquiry.vnd_id[1],
                    usbh_msc->lun[usbh_msc->lun_cur].inquiry.vnd_id[2],
                    usbh_msc->lun[usbh_msc->lun_cur].inquiry.vnd_id[3],
                    usbh_msc->lun[usbh_msc->lun_cur].inquiry.vnd_id[4],
                    usbh_msc->lun[usbh_msc->lun_cur].inquiry.vnd_id[5],
                    usbh_msc->lun[usbh_msc->lun_cur].inquiry.vnd_id[6]);
    return ret;
}

static int usbh_msc_driver_scsi_bot_inquiry(T_USBH_MSC *usbh_msc)
{
    uint8_t lun = usbh_msc->lun_cur;
    T_USBH_MSC_BOT_CDS cds;
    int ret = 0;

    memset(&cds, 0, sizeof(T_USBH_MSC_BOT_CDS));
    CBW_SCSI_INQUIRY_CONSTRUCT(cds.cbw, usbh_msc->cbw_tag_next, lun);
    cds.len_total = cds.cbw.dCBWDataTransferLength;
    cds.data = (uint8_t *)&usbh_msc->lun[usbh_msc->lun_cur].inquiry;
    cds.complete = usbh_msc_driver_bot_scsi_inquiry_complete;
    cds.usbh_msc = usbh_msc;
    cds.trace = "scsi inquiry";
    USB_PRINT_INFO3("usbh_msc_driver_scsi_bot_inquiry 0x%x 0x%x 0x%X", &cds, usbh_msc, cds.data);
    ret = usbh_msc_driver_bot_cds_xfer(usbh_msc, &cds, 0);

    return ret;
}

static int usbh_msc_driver_bot_scsi_sense_request_complete(T_USBH_MSC_BOT_CDS *cds)
{
    T_USBH_MSC *usbh_msc = cds->usbh_msc;
    USBH_MSC_USER_CB user_cb = cds->user_cb;
    T_USBH_MSC_OP_STATUS status;
    T_USBH_MSC_OP_PARAM param;
    int ret = 0;

    memset(&param, 0, sizeof(T_USBH_MSC_OP_PARAM));
    if (cds->csw.bCSWStatus == CB_STATUS_OK)
    {
        status.success = false;
        status.skey =  usbh_msc->lun[usbh_msc->lun_cur].sense.skey;
        status.asc =  usbh_msc->lun[usbh_msc->lun_cur].sense.asc;

        if (user_cb)
        {
            user_cb(param, status);
        }
        // usbh_msc->lun[usbh_msc->lun_cur].capacity.lba = rtk_be32_to_cpu(((T_CAPACITY_DATA*)cds->data)->lba);
        // usbh_msc->lun[usbh_msc->lun_cur].capacity.blk_len = rtk_be32_to_cpu(((T_CAPACITY_DATA*)cds->data)->blk_len);
    }

    USB_PRINT_INFO0("usbh_msc_driver_bot_scsi_sense_request_complete");
    return ret;
}

static int usbh_msc_driver_bot_scsi_sense_request(T_USBH_MSC *usbh_msc, USBH_MSC_USER_CB user_cb)
{
    uint8_t lun = usbh_msc->lun_cur;
    T_USBH_MSC_BOT_CDS cds;
    int ret = 0;

    memset(&cds, 0, sizeof(T_USBH_MSC_BOT_CDS));
    CBW_SCSI_SENSE_REQUEST_CONSTRUCT(cds.cbw, usbh_msc->cbw_tag_next, lun);
    cds.len_total = cds.cbw.dCBWDataTransferLength;
    cds.data = (uint8_t *)&usbh_msc->lun[usbh_msc->lun_cur].sense;
    cds.complete = usbh_msc_driver_bot_scsi_sense_request_complete;
    cds.usbh_msc = usbh_msc;
    cds.user_cb = user_cb;
    USB_PRINT_INFO3("usbh_msc_driver_bot_scsi_sense_request 0x%x 0x%x 0x%x", &cds, usbh_msc, cds.data);
    ret = usbh_msc_driver_bot_cds_xfer(usbh_msc, &cds, 0);

    return ret;
}

static int32_t usbh_msc_driver_bot_get_max_lun_complete(T_USB_HOST_XFER *ctrl_xfer)
{
    uint8_t lun_max = 0;
    T_USBH_MSC *usbh_msc = (T_USBH_MSC *)ctrl_xfer->priv;
    int ret = 0;

    USB_PRINT_INFO3("usbh_msc_driver_bot_get_max_lun_complete:0x%x %d %d", usbh_msc, ctrl_xfer->status,
                    *((uint8_t *)ctrl_xfer->data));
    if (ctrl_xfer->status == USB_HOST_XFER_STATUS_OK)
    {
        lun_max = *((uint8_t *)ctrl_xfer->data) + 1;
        usbh_msc->lun_max = lun_max;
    }

    if (ctrl_xfer->status != USB_HOST_XFER_STATUS_ERROR)
    {
        usbh_msc_driver_bot_scsi_test_unit_ready(usbh_msc);
        usbh_msc->cbw_tag_next++;
        // if(usbh_msc->lun[usbh_msc->lun_cur].status.b.ready)
        // {
        //     usbh_msc_driver_scsi_bot_inquiry(usbh_msc);
        //     usbh_msc->cbw_tag_next++;
        //     usbh_msc_driver_bot_scsi_capacity_read(usbh_msc);
        //     usbh_msc->cbw_tag_next++;
        // }
    }

    return ret;
}

static int32_t usbh_msc_driver_mount(T_USB_HOST_CLASS_DRIVER *driver, void *param)
{
    T_USB_INTERFACE_DESC *if_desc = (T_USB_INTERFACE_DESC *)param;
    T_USBH_MSC *usbh_msc = (T_USBH_MSC *)driver->priv;
    T_USB_HOST_XFER ctrl_xfer;
    int ret = 0;

    usbh_msc->if_num = if_desc->bInterfaceNumber;
    if (if_desc->bInterfaceProtocol == USBH_MSC_PROTOCOL_BOT)
    {
        ret = usbh_dev_ep_desc_traverse(driver, if_desc, usbh_msc_driver_bot_ep_desc_proc);
    }
    else
    {
        ret = -ENOTSUPP;
        fail_line = __LINE__;
        goto end;
    }

    if (ret == 0)
    {
        memset(&ctrl_xfer, 0, sizeof(ctrl_xfer));
        ctrl_xfer.type = T_USB_HOST_XFER_TYPE_CTRL;
        ctrl_xfer.complete = usbh_msc_driver_bot_get_max_lun_complete;
        ctrl_xfer.priv = usbh_msc;
        CTRL_REQUEST_BOT_GET_MAX_LUN_CONSTRUCT(ctrl_xfer.setup, usbh_msc->if_num);
        ctrl_xfer.len = ctrl_xfer.setup.wLength;
        usbh_pipe_ctrl_xfer_submit(&ctrl_xfer, 0xffffffff);
    }
end:
    USB_PRINT_INFO2("usbh_msc_driver_mount, fail line:%d, ret:%d", fail_line, ret);
    return ret;
}

static int32_t usbh_msc_driver_unmount(T_USB_HOST_CLASS_DRIVER *driver, void *param)
{
    T_USBH_MSC *usbh_msc = (T_USBH_MSC *)driver->priv;
    T_USBH_MSC_BOT_CDS *cds = NULL;
    int ret = 0;

    usbh_pipe_free(usbh_msc->data_pipe_in.handle);
    usbh_pipe_free(usbh_msc->data_pipe_out.handle);

    usbh_msc->data_pipe_in.handle = NULL;
    usbh_msc->data_pipe_in.status = USBH_MSC_PIPE_STATUS_ILDE;
    usbh_msc->data_pipe_out.handle = NULL;
    usbh_msc->data_pipe_out.status = USBH_MSC_PIPE_STATUS_ILDE;
    usbh_msc->cmd_pipe.handle = NULL;
    usbh_msc->cmd_pipe.status = USBH_MSC_PIPE_STATUS_ILDE;
    usbh_msc->status_pipe.handle = NULL;
    usbh_msc->status_pipe.status = USBH_MSC_PIPE_STATUS_ILDE;

    usbh_msc->if_num = 0;
    memset(&usbh_msc->in_ep_desc, 0, sizeof(T_USB_ENDPOINT_DESC));
    memset(&usbh_msc->out_ep_desc, 0, sizeof(T_USB_ENDPOINT_DESC));

    usbh_msc->cbw_tag_next = 0;
    usbh_msc->lun_cur = 0;
    usbh_msc->lun_max = 0;
    memset(&usbh_msc->lun, 0, sizeof(usbh_msc->lun));

    USB_UTILS_LIST_FOREACH(&usbh_msc->cds_queue_pending, T_USBH_MSC_BOT_CDS *, cds)
    {
        USB_UTILS_LIST_REMOVE(&usbh_msc->cds_queue_pending, cds);
        USB_UTILS_LIST_INSERT_TAIL(&usbh_msc->cds_queue_idle, cds);
    }
    usbh_msc->cds_cur = NULL;
    USB_PRINT_INFO2("usbh_msc_driver_unmount, fail line:%d, ret:%d", fail_line, ret);
    return ret;
}

static int32_t usbh_msc_driver_resume(T_USB_HOST_CLASS_DRIVER *driver, void *param)
{
    T_USBH_MSC *usbh_msc = (T_USBH_MSC *)driver->priv;

    // usbh_pipe_open(usbh_msc->data_pipe_in.handle, &usbh_msc->in_ep_desc);
    // usbh_pipe_open(usbh_msc->data_pipe_out.handle, &usbh_msc->out_ep_desc);

    return 0;
}

static T_USB_HOST_CLASS_DRIVER g_usbh_msc_driver =
{
    .class = USB_CLASS_MSC,
    .subclass = USBH_MSC_SUBCLASS_SCSI,
    .mount = usbh_msc_driver_mount,
    .unmount = usbh_msc_driver_unmount,

    .suspend = NULL,
    .resume = usbh_msc_driver_resume,

    .priv = NULL,
};

static int usbh_msc_driver_data_read10_cds_complete(T_USBH_MSC_BOT_CDS *cds)
{
    T_SCSI_CDB_10B *cdb = (T_SCSI_CDB_10B *)cds->cbw.CBWCB;
    USBH_MSC_USER_CB user_cb = cds->user_cb;
    uint32_t blk_cnt = cds->len_xferd / cds->usbh_msc->lun[cds->usbh_msc->lun_cur].capacity.blk_len;
    int ret = 0;

    if (cds->status == USBH_CDS_STATUS_OK)
    {
        if (user_cb)
        {
            T_USBH_MSC_OP_STATUS status = {.success = true, .skey = 0, .asc = 0};
            T_USBH_MSC_OP_PARAM param = {.rw = {.buf = cds->data, .lba =  cdb->lba, .blk_actual = blk_cnt}};
            ret = user_cb(param, status);
        }
    }

    sema_give(cds->usbh_msc->sema);

    USB_PRINT_INFO3("usbh_msc_driver_data_read10_cds_complete, ret: %d, len_xferd:%d, blk_cnt:%d", ret,
                    cds->len_xferd, blk_cnt);
    return ret;
}

int usbh_msc_driver_data_read(uint8_t lun, uint8_t *buf, uint32_t lba, uint32_t blk_cnt,
                              USBH_MSC_USER_CB complete, uint32_t timeout)
{
    uint32_t lba_max = g_usbh_msc->lun[g_usbh_msc->lun_cur].capacity.lba;
    uint32_t blk_len = g_usbh_msc->lun[g_usbh_msc->lun_cur].capacity.blk_len;
    T_USBH_MSC_BOT_CDS cds;
    int ret = 0;

    if (lba_max == 0 || blk_len == 0 || lba > lba_max)
    {
        ret = -ENOMEDIUM;
        fail_line = __LINE__;
        goto end;
    }
    g_usbh_msc->cbw_tag_next++;
    memset(&cds, 0, sizeof(T_USBH_MSC_BOT_CDS));
    CBW_SCSI_READ10_CONSTRUCT(cds.cbw, g_usbh_msc->cbw_tag_next, lun, lba, blk_len, blk_cnt);
    cds.len_total = cds.cbw.dCBWDataTransferLength;
    // cds.data = malloc(cds.len_total);
    cds.data = buf;
    cds.complete = usbh_msc_driver_data_read10_cds_complete;
    cds.usbh_msc = g_usbh_msc;
    cds.user_cb = complete;
    cds.complete_in_isr = 1;
    cds.trace = "scsi read10";
    ret = usbh_msc_driver_bot_cds_xfer(g_usbh_msc, &cds, 0);
    if (ret != 0)
    {
        fail_line = __LINE__;
    }
    if (timeout)
    {
        ret = sema_take(g_usbh_msc->sema, timeout);
    }
end:
    USB_PRINT_INFO5("usbh_msc_driver_data_read, lba:%d, blk len:%d, lba max:%d, ret :%d, fail line:%d",
                    lba,
                    blk_len, lba_max, ret, fail_line);
    return ret;
}

static int usbh_msc_driver_data_write10_cds_complete(T_USBH_MSC_BOT_CDS *cds)
{
    T_SCSI_CDB_10B *cdb = (T_SCSI_CDB_10B *)cds->cbw.CBWCB;
    USBH_MSC_USER_CB user_cb = cds->user_cb;
    uint32_t blk_cnt = cds->len_xferd / cds->usbh_msc->lun[cds->usbh_msc->lun_cur].capacity.blk_len;
    int ret = 0;

    if (cds->status == USBH_CDS_STATUS_OK)
    {
        if (user_cb)
        {
            T_USBH_MSC_OP_STATUS status = {.success = true, .skey = 0, .asc = 0};
            T_USBH_MSC_OP_PARAM param = {.rw = {.buf = cds->data, .lba =  cdb->lba, .blk_actual = blk_cnt}};
            ret = user_cb(param, status);
        }
    }
    sema_give(cds->usbh_msc->sema);
    USB_PRINT_INFO1("usbh_msc_driver_data_write10_cds_complete, ret: %d", ret);
    return ret;
}

int usbh_msc_driver_data_write(uint8_t lun, uint8_t *buf, uint32_t lba, uint32_t blk_cnt,
                               USBH_MSC_USER_CB complete, uint32_t timeout)
{
    uint32_t lba_max = g_usbh_msc->lun[g_usbh_msc->lun_cur].capacity.lba;
    uint32_t blk_len = g_usbh_msc->lun[g_usbh_msc->lun_cur].capacity.blk_len;
    T_USBH_MSC_BOT_CDS cds;
    int ret = 0;

    if (lba_max == 0 || blk_len == 0 || lba > lba_max)
    {
        ret = -ENOMEDIUM;
        fail_line = __LINE__;
        goto end;
    }

    memset(&cds, 0, sizeof(T_USBH_MSC_BOT_CDS));
    CBW_SCSI_WRITE10_CONSTRUCT(cds.cbw, g_usbh_msc->cbw_tag_next, lun, lba, blk_len, blk_cnt);
    cds.len_total = cds.cbw.dCBWDataTransferLength;
    cds.data = buf;
    cds.complete = usbh_msc_driver_data_write10_cds_complete;
    cds.usbh_msc = g_usbh_msc;
    cds.user_cb = complete;
    cds.complete_in_isr = 1;
    cds.trace = "scsi write10";
    ret = usbh_msc_driver_bot_cds_xfer(g_usbh_msc, &cds, 0);
    if (ret != 0)
    {
        fail_line = __LINE__;
    }
    if (timeout)
    {
        ret = sema_take(g_usbh_msc->sema, timeout);
    }
end:
    USB_PRINT_INFO5("usbh_msc_driver_data_write, lba:%d, blk len:%d, lba max:%d, ret :%d, fail line:%d",
                    lba,
                    blk_len, lba_max, ret, fail_line);
    return ret;
}

T_USB_DISK_CAPACITY usbh_msc_driver_capacity_get(uint8_t lun)
{
    T_USB_DISK_CAPACITY capacity = {0};

    capacity.lba = g_usbh_msc->lun[lun].capacity.lba;
    capacity.blk_len = g_usbh_msc->lun[lun].capacity.blk_len;

    return capacity;
}

bool usbh_msc_driver_is_ready(uint8_t lun)
{
    return (g_usbh_msc->lun[lun].capacity.lba != 0 && g_usbh_msc->lun[lun].capacity.blk_len != 0);
}

int32_t usbh_msc_driver_init(void)
{
    int ret = 0;
    g_usbh_msc = common_ram_alloc(sizeof(T_USBH_MSC));

    if (g_usbh_msc)
    {
        memset(g_usbh_msc, 0, sizeof(T_USBH_MSC));
        g_usbh_msc_driver.priv = g_usbh_msc;
        usbh_class_driver_register(&g_usbh_msc_driver);

        USB_UTILS_LIST_INIT(&g_usbh_msc->cds_queue_idle);
        USB_UTILS_LIST_INIT(&g_usbh_msc->cds_queue_pending);
        T_USBH_MSC_BOT_CDS *cds = common_ram_alloc(USBH_MSC_CDS_QUEUE_NUM * sizeof(T_USBH_MSC_BOT_CDS));
        for (uint8_t i = 0; i < USBH_MSC_CDS_QUEUE_NUM; i++)
        {
            USB_UTILS_LIST_INSERT_TAIL(&g_usbh_msc->cds_queue_idle, cds + i);
            USB_PRINT_INFO2("usbh_msc_driver_init:0x%x-0x%x", cds,
                            USB_UTILS_LIST_LAST(&g_usbh_msc->cds_queue_idle));
        }

        g_usbh_msc->sema = sema_create("usbh_msc", 0, 1);
        if (g_usbh_msc->sema == NULL)
        {
            fail_line = __LINE__;
            ret = -ENOMEM;
            goto end;
        }
        g_usbh_msc->critical_region_handle = critical_region_create();

    }
end:
    USB_PRINT_INFO3("usbh_msc_init:g_usbh_msc 0x%x, fail_line:0x%x, ret:0x%x", g_usbh_msc, fail_line,
                    ret);
    return ret;
}
