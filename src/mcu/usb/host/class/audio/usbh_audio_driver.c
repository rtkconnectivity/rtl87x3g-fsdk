/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#include <string.h>
#ifndef ARRAY_SIZE
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
#endif
#include "usb_errno.h"
#include "usb_utils.h"
#include "usbh_core.h"
#include "usbh_mgr_int.h"
#include "usb_audio1_spec.h"
#include "usb_audio2_spec.h"
#include "usbh_audio_driver.h"

/* Internal types */

#define USBH_AUDIO_MAX_IT    4
#define USBH_AUDIO_MAX_OT    4
#define USBH_AUDIO_MAX_FU    4
#define USBH_AUDIO_MAX_CLK   4
#define USBH_AUDIO_MAX_FREQ  8
/* Max AudioControl interfaces per device (e.g. headset = speaker AC + mic AC) */
#define USBH_AUDIO_MAX_AC    2
/* Depth of the pending control-operation FIFO (logical ops, not xfer steps) */
#define USBH_AUDIO_CTRL_Q_DEPTH 8

/* Largest ctrl data payload: UAC2 clock RANGE = 2 + MAX_FREQ * 12 bytes */
#define USBH_AUDIO_CTRL_DATA_MAX  (2 + USBH_AUDIO_MAX_FREQ * 12)

typedef struct
{
    uint8_t  id;
    uint16_t terminal_type;
    uint8_t  csource_id;   /* UAC2: linked clock source */
} T_USBH_AUDIO_IT_INFO;

typedef struct
{
    uint8_t  id;
    uint16_t terminal_type;
    uint8_t  source_id;
    uint8_t  csource_id;   /* UAC2: linked clock source */
} T_USBH_AUDIO_OT_INFO;

typedef struct
{
    uint8_t  id;
    uint8_t  nr_freqs;
    uint32_t freqs[USBH_AUDIO_MAX_FREQ];
} T_USBH_AUDIO_CLK_INFO;

typedef struct
{
    uint8_t  id;
    uint8_t  if_num;       /* AC interface this FU belongs to (control routing) */
    uint8_t  source_id;
    uint8_t  ctrl_size;
    uint8_t  nr_channels;
    uint8_t  bma_controls[4];
    uint8_t  dir;
    T_USBH_AUDIO_VOL_ATTR volume;
    bool     muted;
} T_USBH_AUDIO_FU_INFO;

typedef struct
{
    uint8_t  if_num;
    uint8_t  ac_if_num;    /* owning AC interface (UAC2 clock source lookup) */
    uint8_t  alt_setting;
    uint8_t  terminal_link;
    uint8_t  dir;
    uint8_t  nr_channels;
    uint8_t  subframe_size;
    uint8_t  bit_resolution;
    uint8_t  nr_freqs;
    uint32_t freqs[USBH_AUDIO_MAX_FREQ];
    T_USB_ENDPOINT_DESC std_ep_desc;
    bool                has_feedback;   /* this alt carries an async feedback EP */
    T_USB_ENDPOINT_DESC fb_ep_desc;     /* ISO IN feedback endpoint descriptor */
} T_USBH_AUDIO_AS_INFO;

/* Forward-declared here; full definition (and the two version instances) sits
 * after the control-op enum, once the types they reference are complete. */
typedef struct usbh_audio_ac_ops T_USBH_AUDIO_AC_OPS;

typedef struct
{
    uint8_t  if_num;
    uint8_t  uac_ver;   /* 1 or 2 */
    uint8_t  nr_it;
    uint8_t  nr_ot;
    uint8_t  nr_fu;
    uint8_t  nr_clk;
    T_USBH_AUDIO_IT_INFO  it[USBH_AUDIO_MAX_IT];
    T_USBH_AUDIO_OT_INFO  ot[USBH_AUDIO_MAX_OT];
    T_USBH_AUDIO_FU_INFO  fu[USBH_AUDIO_MAX_FU];
    T_USBH_AUDIO_CLK_INFO clk[USBH_AUDIO_MAX_CLK];
    /* UAC2 deferred init state -- per AC, so two UAC2 control interfaces do
     * not overwrite each other's clock-query progress / AS descriptor window. */
    uint8_t               clk_query_pending;
    uint8_t               dir_mask;   /* bit0=OUT stream, bit1=IN stream */
    uint8_t              *as_desc_ptr;
    uint8_t              *as_desc_limit;
    const T_USBH_AUDIO_AC_OPS *ops;   /* version-bound behavior (set at mount) */
} T_USBH_AUDIO_AC_INFO;

typedef struct _usbh_audio_stream
{
    T_USBH_AUDIO_AS_INFO          as_info;
    T_USB_HOST_PIPE               pipe;
    T_HAL_USBH_ISO_REQUEST_BLOCK *iso_urb;
    uint32_t                      buf_proc_intrvl;
    uint32_t                      sample_freq;  /* selected clock freq (UAC2: set via CUR) */
    USBH_AUDIO_STREAM_CB          cb;
    void                         *priv;
    const T_USBH_AUDIO_AC_OPS    *ops;  /* owning AC's version ops (set at start) */
    bool                          active;
    bool                          start_pending; /**< async start chain; stop returns -EBUSY */
    /* SET_INTERFACE xfer for stream start/stop -- must outlive the async submit */
    T_USB_HOST_XFER               set_if_xfer;
    /* ---- async feedback endpoint (OUT playback rate control) ---- */
    bool                          fb_active;      /**< feedback pipe running */
    T_USB_HOST_PIPE               fb_pipe;        /**< ISO IN feedback pipe */
    T_HAL_USBH_ISO_REQUEST_BLOCK *fb_iso_urb;     /**< feedback URB */
    volatile uint32_t             fb_target_rate; /**< Q16.16 samples per OUT packet */
    uint32_t                      fb_acc;         /**< Q16.16 fractional accumulator */
    uint32_t                      nominal_rate;   /**< Q16.16 fallback samples per pkt */
    uint32_t                      bps;            /**< bytes per sample frame */
    uint32_t                      max_pkt_len;    /**< wMaxPacketSize (length clamp) */
    /* Private SET_CUR(SAM_FREQ) payload buffer (4 bytes UAC2 / 3 bytes UAC1).
     * Kept separate from the shared g_usbh_audio->ctrl_data so a concurrent
     * volume/mute control op on EP0 cannot clobber the stream-start frequency
     * data -- both the control ops and the start chain share the EP0 channel
     * but must not share the data buffer. */
    uint8_t                       freq_data[4];
} T_USBH_AUDIO_STREAM;

/* State machine for chained async FU control operations.
 * Intermediate steps (VOL_GET_CUR, MIN, MAX) re-submit in the
 * complete callback; terminal steps call the user's cb. */
typedef enum
{
    CTRL_OP_IDLE = 0,
    CTRL_OP_VOL_GET_CUR,    /* volume_get: first step */
    CTRL_OP_VOL_GET_MIN,    /* UAC1: step 2 */
    CTRL_OP_VOL_GET_MAX,    /* UAC1: step 3 */
    CTRL_OP_VOL_GET_RES,    /* UAC1: step 4 (terminal) */
    CTRL_OP_VOL_GET_RANGE,  /* UAC2: step 2 (terminal) */
    CTRL_OP_VOL_SET,        /* volume_set: single step */
    CTRL_OP_MUTE_GET,       /* mute_get:   single step */
    CTRL_OP_MUTE_SET,       /* mute_set:   single step */
} T_USBH_AUDIO_CTRL_OP;

/* Version-bound operations, selected once at mount (UAC1 vs UAC2) so the hot
 * paths (control ops, stream start) dispatch through a pointer instead of
 * re-checking uac_ver on every call. */
struct usbh_audio_ac_ops
{
    uint8_t  get_cur_cmd;   /* bRequest for volume/mute GET CUR */
    uint8_t  set_cur_cmd;   /* bRequest for volume/mute SET CUR */
    uint8_t  vol_cs;        /* Feature Unit volume control selector */
    uint8_t  mute_cs;       /* Feature Unit mute control selector */
    /* Submit the volume-attribute probe that follows GET_CUR and return the
     * ctrl-op state to advance to (UAC1 -> GET_MIN chain, UAC2 -> RANGE). */
    T_USBH_AUDIO_CTRL_OP(*vol_probe_after_cur)(T_USBH_AUDIO_FU_INFO *fu,
                                               uint8_t ch);
    /* Version-specific sample-rate setup + SET_INTERFACE start chain. */
    int (*stream_start)(T_USBH_AUDIO_STREAM *stream);
};

/* Ops implementations are defined further down; declare them and the two
 * version instances up-front so both the control complete callback and mount
 * (which are on opposite sides of the implementations) can reference them. */
static T_USBH_AUDIO_CTRL_OP usbh_audio_uac1_vol_probe(T_USBH_AUDIO_FU_INFO *fu,
                                                      uint8_t ch);
static T_USBH_AUDIO_CTRL_OP usbh_audio_uac2_vol_probe(T_USBH_AUDIO_FU_INFO *fu,
                                                      uint8_t ch);
static int usbh_audio_uac1_stream_start(T_USBH_AUDIO_STREAM *stream);
static int usbh_audio_uac2_stream_start(T_USBH_AUDIO_STREAM *stream);

static const T_USBH_AUDIO_AC_OPS uac1_ops =
{
    .get_cur_cmd         = UAC1_GET_CUR,
    .set_cur_cmd         = UAC1_SET_CUR,
    .vol_cs              = UAC1_FU_VOLUME_CONTROL,
    .mute_cs             = UAC1_FU_MUTE_CONTROL,
    .vol_probe_after_cur = usbh_audio_uac1_vol_probe,
    .stream_start        = usbh_audio_uac1_stream_start,
};
static const T_USBH_AUDIO_AC_OPS uac2_ops =
{
    .get_cur_cmd         = UAC2_CUR,
    .set_cur_cmd         = UAC2_CUR,
    .vol_cs              = UAC2_FU_VOLUME_CONTROL,
    .mute_cs             = UAC2_FU_MUTE_CONTROL,
    .vol_probe_after_cur = usbh_audio_uac2_vol_probe,
    .stream_start        = usbh_audio_uac2_stream_start,
};

typedef struct
{
    T_USBH_AUDIO_CTRL_OP    op;
    uint8_t                 evt;          /* T_USBH_AUDIO_EVT */
    T_USBH_AUDIO_FU_INFO   *fu;
    uint8_t                 ch;
    uint8_t                 dir;
    T_USBH_AUDIO_VOL_ATTR     vol_attr_buf; /* accumulates volume GET result */
    int16_t                 vol_set_val;  /* volume_set value -- stored for fu update */
    bool                    mute_set_val;
} T_USBH_AUDIO_CTRL_CTX;

/* Kind of a pending logical control operation (one queue entry). */
typedef enum
{
    CTRL_REQ_VOL_GET = 0,
    CTRL_REQ_VOL_SET,
    CTRL_REQ_MUTE_GET,
    CTRL_REQ_MUTE_SET,
} T_USBH_AUDIO_CTRL_KIND;

/* A complete logical control operation, queued until the single shared EP0
 * control channel is free.  Holds everything needed to rebuild ctrl_ctx and
 * start the (possibly multi-step) transfer chain. */
typedef struct
{
    uint8_t                 kind;         /* T_USBH_AUDIO_CTRL_KIND */
    uint8_t                 dir;
    uint8_t                 ch;
    int16_t                 vol_val;      /* VOL_SET */
    bool                    mute_val;     /* MUTE_SET */
    T_USBH_AUDIO_FU_INFO   *fu_target;   /* non-NULL: bypass fu_resolve_for_dir */
} T_USBH_AUDIO_CTRL_REQ;

typedef struct
{
    T_USBH_AUDIO_AC_INFO  ac[USBH_AUDIO_MAX_AC];
    uint8_t               nr_ac;
    uint8_t               nr_as[2];
    T_USBH_AUDIO_AS_INFO  as[2][USBH_AUDIO_MAX_FORMATS];
    T_USBH_AUDIO_STREAM   stream[2];
    /* Shared ctrl xfer descriptor and data buffer for all control ops.
     * DMA requires these to be in heap memory, not the stack. */
    T_USB_HOST_XFER       ctrl_xfer;
    uint8_t               ctrl_data[USBH_AUDIO_CTRL_DATA_MAX];
    /* Async FU control state machine -- ctrl_ctx holds the operation currently
     * executing on EP0; ctrl_q holds operations still waiting their turn. */
    T_USBH_AUDIO_CTRL_CTX ctrl_ctx;
    T_USBH_AUDIO_CTRL_REQ ctrl_q[USBH_AUDIO_CTRL_Q_DEPTH];
    uint8_t               ctrl_q_head;
    uint8_t               ctrl_q_tail;
    uint8_t               ctrl_q_count;
    bool                  ctrl_busy;    /* a logical op (incl. its chain) in flight */
    USBH_AUDIO_EVT_CB     evt_cb;
    void                 *evt_priv;
    uint8_t               dev_spd;      /* HAL_USBH_SPEED_FULL or HAL_USBH_SPEED_HIGH */
} T_USBH_AUDIO;

#define DESC_NEXT(ptr)    ((uint8_t *)(ptr) + ((uint8_t *)(ptr))[0])
#define DESC_TYPE(ptr)    (((uint8_t *)(ptr))[1])
#define DESC_SUBTYPE(ptr) (((uint8_t *)(ptr))[2])

/* Walk limit: UAC1 config descriptors rarely exceed 512 bytes */
#define USBH_AUDIO_DESC_WALK_MAX  512

static T_USBH_AUDIO *g_usbh_audio = NULL;

/* Find the parsed AC interface that owns the given interface number. */
static T_USBH_AUDIO_AC_INFO *usbh_audio_ac_by_if(T_USBH_AUDIO *audio,
                                                 uint8_t if_num)
{
    uint8_t i;
    for (i = 0; i < audio->nr_ac; i++)
    {
        if (audio->ac[i].if_num == if_num)
        {
            return &audio->ac[i];
        }
    }
    return NULL;
}

/* AC descriptor walk */

static void usbh_audio_ac_it_parse(T_USBH_AUDIO_AC_INFO *ac, uint8_t *ptr)
{
    T_UAC1_IT_DESC *it = (T_UAC1_IT_DESC *)ptr;
    if (ac->nr_it >= USBH_AUDIO_MAX_IT)
    {
        return;
    }
    ac->it[ac->nr_it].id            = it->bTerminalID;
    ac->it[ac->nr_it].terminal_type = it->wTerminalType;
    ac->nr_it++;
}

static void usbh_audio_ac_ot_parse(T_USBH_AUDIO_AC_INFO *ac, uint8_t *ptr)
{
    T_UAC1_OT_DESC *ot = (T_UAC1_OT_DESC *)ptr;
    if (ac->nr_ot >= USBH_AUDIO_MAX_OT)
    {
        return;
    }
    ac->ot[ac->nr_ot].id            = ot->bTerminalID;
    ac->ot[ac->nr_ot].terminal_type = ot->wTerminalType;
    ac->ot[ac->nr_ot].source_id     = ot->bSourceID;
    ac->nr_ot++;
}

static void usbh_audio_ac_fu_parse(T_USBH_AUDIO_AC_INFO *ac, uint8_t *ptr)
{
    uint8_t bLength = ptr[0];
    uint8_t fu_id   = ptr[3];
    uint8_t src_id  = ptr[4];
    uint8_t ctrl_sz = ptr[5];
    uint8_t nr_ch;
    uint8_t i;

    if (ac->nr_fu >= USBH_AUDIO_MAX_FU)
    {
        return;
    }

    T_USBH_AUDIO_FU_INFO *fu = &ac->fu[ac->nr_fu];
    fu->id        = fu_id;
    fu->if_num    = ac->if_num;
    fu->source_id = src_id;
    fu->ctrl_size = ctrl_sz;

    /* bmaControls: (bLength - 7) / ctrl_sz channels, copy up to 4 */
    nr_ch = (ctrl_sz > 0) ? ((bLength - 7) / ctrl_sz) : 0;
    fu->nr_channels = nr_ch;
    for (i = 0; i < nr_ch && i < 4; i++)
    {
        fu->bma_controls[i] = ptr[6 + i * ctrl_sz];
    }
    ac->nr_fu++;
}

/*
 * Resolve FU direction by tracing the terminal chain.
 *
 * UAC1 direction semantics:
 *   IT(USB_STREAMING=0x0101) as FU source: host pushes audio to device
 *     = PLAYBACK = DIR_OUT
 *   OT(USB_STREAMING=0x0101) as FU sink:  device sends audio to host
 *     = RECORDING = DIR_IN
 *
 * Playback topology:  IT(USB_STREAMING) -> FU -> OT(Speaker/0x03xx)
 * Recording topology: IT(Microphone/0x02xx) -> FU -> OT(USB_STREAMING)
 */
static uint8_t usbh_audio_fu_dir_resolve(T_USBH_AUDIO_AC_INFO *ac,
                                         T_USBH_AUDIO_FU_INFO *fu)
{
    uint8_t i;

    /* IT USB_STREAMING as FU source: host to device = playback = DIR_OUT */
    for (i = 0; i < ac->nr_it; i++)
    {
        if (ac->it[i].id == fu->source_id &&
            ac->it[i].terminal_type == UAC1_TERMINAL_STREAMING)
        {
            return USBH_AUDIO_DIR_OUT;
        }
    }

    /* Check OT connected to this FU */
    for (i = 0; i < ac->nr_ot; i++)
    {
        if (ac->ot[i].source_id == fu->id)
        {
            /* Output terminal family 0x300-0x3FF: speaker/headphone = playback */
            if (ac->ot[i].terminal_type >= UAC1_OUTPUT_TERMINAL_UNDEFINED &&
                ac->ot[i].terminal_type < UAC1_BI_DIRECTIONAL_TERMINAL_UNDEFINED)
            {
                return USBH_AUDIO_DIR_OUT;
            }
            /* OT USB_STREAMING: device sends to host = recording = DIR_IN */
            if (ac->ot[i].terminal_type == UAC1_TERMINAL_STREAMING)
            {
                return USBH_AUDIO_DIR_IN;
            }
        }
    }

    return USBH_AUDIO_DIR_OUT;
}

static uint8_t *usbh_audio_ac_cs_parse(T_USBH_AUDIO_AC_INFO *ac,
                                       uint8_t *ptr, uint8_t *limit)
{
    uint8_t i;

    while (ptr < limit && ptr[0] > 0)
    {
        if (DESC_TYPE(ptr) != UAC1_DT_CS_INTERFACE)
        {
            break;
        }
        switch (DESC_SUBTYPE(ptr))
        {
        case UAC1_INPUT_TERMINAL:
            usbh_audio_ac_it_parse(ac, ptr);
            break;
        case UAC1_OUTPUT_TERMINAL:
            usbh_audio_ac_ot_parse(ac, ptr);
            break;
        case UAC1_FEATURE_UNIT:
            usbh_audio_ac_fu_parse(ac, ptr);
            break;
        default:
            break;
        }
        ptr = DESC_NEXT(ptr);
    }

    /* Resolve FU directions now that IT/OT arrays are complete */
    for (i = 0; i < ac->nr_fu; i++)
    {
        ac->fu[i].dir = usbh_audio_fu_dir_resolve(ac, &ac->fu[i]);
    }

    return ptr;
}

/* UAC2 AC descriptor parsers */

static void usbh_audio_ac_it_parse_v2(T_USBH_AUDIO_AC_INFO *ac, uint8_t *ptr)
{
    T_UAC2_IT_DESC *it = (T_UAC2_IT_DESC *)ptr;
    if (ac->nr_it >= USBH_AUDIO_MAX_IT)
    {
        return;
    }
    ac->it[ac->nr_it].id            = it->bTerminalID;
    ac->it[ac->nr_it].terminal_type = it->wTerminalType;
    ac->it[ac->nr_it].csource_id    = it->bCSourceID;
    ac->nr_it++;
}

static void usbh_audio_ac_ot_parse_v2(T_USBH_AUDIO_AC_INFO *ac, uint8_t *ptr)
{
    T_UAC2_OT_DESC *ot = (T_UAC2_OT_DESC *)ptr;
    if (ac->nr_ot >= USBH_AUDIO_MAX_OT)
    {
        return;
    }
    ac->ot[ac->nr_ot].id            = ot->bTerminalID;
    ac->ot[ac->nr_ot].terminal_type = ot->wTerminalType;
    ac->ot[ac->nr_ot].source_id     = ot->bSourceID;
    ac->ot[ac->nr_ot].csource_id    = ot->bCSourceID;
    ac->nr_ot++;
}

static void usbh_audio_ac_fu_parse_v2(T_USBH_AUDIO_AC_INFO *ac, uint8_t *ptr)
{
    /* UAC2 FU: bLength bDescriptorType bDescriptorSubtype bUnitID bSourceID
     *          bmaControls[0..N] (4 bytes each)  iFeature
     * bLength = 6 + 4*(nr_ch+1)
     */
    uint8_t bLength = ptr[0];
    uint8_t fu_id   = ptr[3];
    uint8_t src_id  = ptr[4];
    uint8_t nr_ch;
    uint8_t i;

    if (ac->nr_fu >= USBH_AUDIO_MAX_FU)
    {
        return;
    }

    T_USBH_AUDIO_FU_INFO *fu = &ac->fu[ac->nr_fu];
    fu->id        = fu_id;
    fu->if_num    = ac->if_num;
    fu->source_id = src_id;
    fu->ctrl_size = 4;   /* UAC2 always 4-byte bmaControls */

    /* bmaControls entry count = (bLength - 6) / 4, including master channel 0.
     * Kept consistent with UAC1 (usbh_audio_ac_fu_parse), which also counts the
     * master entry in nr_channels. */
    nr_ch = (bLength >= 10) ? ((bLength - 6) / 4) : 0;
    fu->nr_channels = nr_ch;
    for (i = 0; i < nr_ch && i < 4; i++)
    {
        /* Store low byte of each 4-byte bmaControls entry */
        fu->bma_controls[i] = ptr[5 + i * 4];
    }
    ac->nr_fu++;
}

static void usbh_audio_ac_clk_src_parse(T_USBH_AUDIO_AC_INFO *ac, uint8_t *ptr)
{
    T_UAC2_CLK_SRC_DESC *cs = (T_UAC2_CLK_SRC_DESC *)ptr;
    if (ac->nr_clk >= USBH_AUDIO_MAX_CLK)
    {
        return;
    }
    ac->clk[ac->nr_clk].id      = cs->bClockID;
    ac->clk[ac->nr_clk].nr_freqs = 0;
    ac->nr_clk++;
}

static uint8_t *usbh_audio_ac_cs_parse_v2(T_USBH_AUDIO_AC_INFO *ac,
                                          uint8_t *ptr, uint8_t *limit)
{
    uint8_t i;

    while (ptr < limit && ptr[0] > 0)
    {
        if (DESC_TYPE(ptr) != UAC2_DT_CS_INTERFACE)
        {
            break;
        }
        switch (DESC_SUBTYPE(ptr))
        {
        case UAC2_INPUT_TERMINAL:
            usbh_audio_ac_it_parse_v2(ac, ptr);
            break;
        case UAC2_OUTPUT_TERMINAL:
            usbh_audio_ac_ot_parse_v2(ac, ptr);
            break;
        case UAC2_FEATURE_UNIT:
            usbh_audio_ac_fu_parse_v2(ac, ptr);
            break;
        case UAC2_CLOCK_SOURCE:
            usbh_audio_ac_clk_src_parse(ac, ptr);
            break;
        default:
            break;
        }
        ptr = DESC_NEXT(ptr);
    }

    for (i = 0; i < ac->nr_fu; i++)
    {
        ac->fu[i].dir = usbh_audio_fu_dir_resolve(ac, &ac->fu[i]);
    }

    return ptr;
}

/* UAC2 clock source frequency query */

/* Forward declaration -- defined after the AS descriptor walk functions. */
static void usbh_audio_as_interfaces_parse_v2(T_USBH_AUDIO *audio,
                                              T_USBH_AUDIO_AC_INFO *ac,
                                              uint8_t *ptr, uint8_t *limit);

/* Dispatch USBH_MGR_EVT_DEV_INFO_INFORM for one AC and its AS interfaces.
 * Filters global as[2][] by ac_if_num so each AC is a self-contained device.
 * Called once per AC: at UAC1 mount end, or after the last UAC2 clock query. */
static void usbh_audio_dispatch_device(T_USBH_AUDIO *audio,
                                       T_USBH_AUDIO_AC_INFO *ac)
{
    T_USBH_MGR_EVT_PARAM      evt_param;
    T_USBH_MGR_DEV_INFO_AUDIO audio_info;
    uint8_t i, j, idx;

    USB_PRINT_INFO5("usbh_audio_dispatch_device: UAC%d AC if=%d dir=0x%x "
                    "AS_OUT=%d AS_IN=%d",
                    ac->uac_ver, ac->if_num, ac->dir_mask,
                    audio->nr_as[USBH_AUDIO_DIR_OUT],
                    audio->nr_as[USBH_AUDIO_DIR_IN]);

    memset(&audio_info, 0, sizeof(audio_info));
    audio_info.dir_cap = ac->dir_mask;

    /* Expand each AS entry belonging to this AC into one format per frequency. */
    idx = 0;
    for (i = 0; i < audio->nr_as[USBH_AUDIO_DIR_OUT] &&
         idx < USBH_AUDIO_MAX_FORMATS; i++)
    {
        T_USBH_AUDIO_AS_INFO *as = &audio->as[USBH_AUDIO_DIR_OUT][i];
        if (as->ac_if_num != ac->if_num) { continue; }
        for (j = 0; j < as->nr_freqs && idx < USBH_AUDIO_MAX_FORMATS; j++)
        {
            T_USBH_AUDIO_FORMAT *f = &audio_info.formats_out[idx++];
            f->nr_channels    = as->nr_channels;
            f->subframe_size  = as->subframe_size;
            f->bit_resolution = as->bit_resolution;
            f->sample_freq    = as->freqs[j];
        }
    }
    audio_info.nr_formats_out = idx;

    idx = 0;
    for (i = 0; i < audio->nr_as[USBH_AUDIO_DIR_IN] &&
         idx < USBH_AUDIO_MAX_FORMATS; i++)
    {
        T_USBH_AUDIO_AS_INFO *as = &audio->as[USBH_AUDIO_DIR_IN][i];
        if (as->ac_if_num != ac->if_num) { continue; }
        for (j = 0; j < as->nr_freqs && idx < USBH_AUDIO_MAX_FORMATS; j++)
        {
            T_USBH_AUDIO_FORMAT *f = &audio_info.formats_in[idx++];
            f->nr_channels    = as->nr_channels;
            f->subframe_size  = as->subframe_size;
            f->bit_resolution = as->bit_resolution;
            f->sample_freq    = as->freqs[j];
        }
    }
    audio_info.nr_formats_in = idx;

    memset(&evt_param, 0, sizeof(evt_param));
    evt_param.dev_info.class   = UAC1_CLASS_CODE_AUDIO;
    evt_param.dev_info.subclass = 0;
    evt_param.dev_info.audio   = &audio_info;

    usbh_mgr_evt_dispatch(USBH_MGR_EVT_DEV_INFO_INFORM, &evt_param);
}

/* Called from USB task when the RANGE response arrives. */
static int32_t usbh_audio_clk_freq_query_complete(T_USB_HOST_XFER *xfer)
{
    uint8_t               if_num = (uint8_t)(xfer->setup.wIndex & 0xFF);
    uint8_t               clk_id = (uint8_t)(xfer->setup.wIndex >> 8);
    T_USBH_AUDIO_AC_INFO *ac   = usbh_audio_ac_by_if(g_usbh_audio, if_num);
    uint8_t              *buf  = xfer->data; /* pipe->urb->buf at complete time */
    uint16_t              actual = (uint16_t)xfer->actual;
    T_USBH_AUDIO_CLK_INFO *clk = NULL;
    uint16_t n_sub;
    uint8_t  i;

    if (!ac)
    {
        USB_PRINT_ERROR1("clk_freq_query_complete: no AC for if=%d", if_num);
        return 0;
    }

    if (xfer->status != USB_HOST_XFER_STATUS_OK || actual < 2)
    {
        USB_PRINT_ERROR2("clk_freq_query_complete: clk_id=%d status=%d",
                         clk_id, xfer->status);
        goto done;
    }

    for (i = 0; i < ac->nr_clk; i++)
    {
        if (ac->clk[i].id == clk_id)
        {
            clk = &ac->clk[i];
            break;
        }
    }
    if (!clk)
    {
        goto done;
    }

    n_sub = (uint16_t)buf[0] | ((uint16_t)buf[1] << 8);
    if (n_sub > USBH_AUDIO_MAX_FREQ)
    {
        n_sub = USBH_AUDIO_MAX_FREQ;
    }

    clk->nr_freqs = 0;
    for (i = 0; i < n_sub; i++)
    {
        uint8_t  *sub  = &buf[2 + i * 12];
        uint32_t  dmin, dmax;

        if ((uint16_t)(2 + (i + 1) * 12) > actual)
        {
            break;
        }
        dmin = (uint32_t)sub[0] | ((uint32_t)sub[1] << 8) |
               ((uint32_t)sub[2] << 16) | ((uint32_t)sub[3] << 24);
        dmax = (uint32_t)sub[4] | ((uint32_t)sub[5] << 8) |
               ((uint32_t)sub[6] << 16) | ((uint32_t)sub[7] << 24);

        clk->freqs[clk->nr_freqs++] = dmin;
        if (dmin != dmax && clk->nr_freqs < USBH_AUDIO_MAX_FREQ)
        {
            clk->freqs[clk->nr_freqs++] = dmax;
        }
    }

    USB_PRINT_INFO2("clk_freq_query_complete: clk_id=%d nr_freqs=%d",
                    clk->id, clk->nr_freqs);

done:
    /* Always decrement -- even on error -- so the pending count reaches zero
     * and the deferred AS parse + dispatch fires for the remaining clocks.
     * clk_query_pending was set to nr_clk before submitting the first query.
     * State is per-AC so a second UAC2 control interface cannot interfere. */
    if (ac->clk_query_pending > 0)
    {
        ac->clk_query_pending--;
    }
    if (ac->clk_query_pending == 0 && ac->as_desc_ptr)
    {
        usbh_audio_as_interfaces_parse_v2(g_usbh_audio, ac,
                                          ac->as_desc_ptr,
                                          ac->as_desc_limit);
        ac->as_desc_ptr = NULL; /* mark as consumed */
        usbh_audio_dispatch_device(g_usbh_audio, ac);
    }

    return 0;
}

static void usbh_audio_clk_freq_query(T_USBH_AUDIO_AC_INFO *ac, uint8_t clk_idx)
{
    /* Submit only. Data parsing happens in usbh_audio_clk_freq_query_complete
     * because usbh_pipe_ctrl_xfer_submit is async -- buf is not valid on return. */
    T_USB_HOST_XFER       *xfer = &g_usbh_audio->ctrl_xfer;
    T_USBH_AUDIO_CLK_INFO *clk  = &ac->clk[clk_idx];

    memset(xfer, 0, sizeof(*xfer));
    xfer->type                = T_USB_HOST_XFER_TYPE_CTRL;
    xfer->setup.bmRequestType = USB_DIR_IN | USB_TYPE_CLASS | USB_RECIP_INTERFACE;
    xfer->setup.bRequest      = UAC2_RANGE;
    xfer->setup.wValue        = (uint16_t)(UAC2_CS_SAM_FREQ_CONTROL << 8);
    xfer->setup.wIndex        = (uint16_t)((uint16_t)clk->id << 8) | ac->if_num;
    xfer->setup.wLength       = USBH_AUDIO_CTRL_DATA_MAX;
    xfer->data                = g_usbh_audio->ctrl_data;
    xfer->len                 = USBH_AUDIO_CTRL_DATA_MAX;
    xfer->complete            = usbh_audio_clk_freq_query_complete;
    xfer->trace               = (char *)__func__;
    usbh_pipe_ctrl_xfer_submit(xfer, 0xFFFFFFFF);
}

/* AS descriptor walk */

static uint32_t usbh_audio_freq_decode(uint8_t *p3)
{
    return (uint32_t)p3[0] | ((uint32_t)p3[1] << 8) | ((uint32_t)p3[2] << 16);
}

static void usbh_audio_as_alt_parse(T_USBH_AUDIO *audio,
                                    uint8_t dir, uint8_t if_num,
                                    uint8_t ac_if_num,
                                    uint8_t alt_setting,
                                    uint8_t *ptr, uint8_t *limit)
{
    T_USBH_AUDIO_AS_INFO info;
    bool got_as_hdr = false;
    bool got_fmt    = false;
    bool got_ep     = false;
    uint8_t *cnt;

    memset(&info, 0, sizeof(info));
    info.if_num      = if_num;
    info.ac_if_num   = ac_if_num;
    info.alt_setting = alt_setting;
    info.dir         = dir;

    while (ptr < limit && ptr[0] > 0)
    {
        uint8_t dtype    = DESC_TYPE(ptr);
        uint8_t dsubtype = DESC_SUBTYPE(ptr);

        if (dtype == UAC1_DT_CS_INTERFACE)
        {
            if (dsubtype == UAC1_AS_GENERAL && !got_as_hdr)
            {
                T_UAC1_AS_HDR_DESC *hdr = (T_UAC1_AS_HDR_DESC *)ptr;
                info.terminal_link = hdr->bTerminalLink;
                got_as_hdr = true;
            }
            else if (dsubtype == UAC1_FORMAT_TYPE && !got_fmt)
            {
                if (ptr[3] == UAC1_FORMAT_TYPE_I_PCM)
                {
                    uint8_t nr_freq = ptr[7];
                    uint8_t i;

                    info.nr_channels    = ptr[4];
                    info.subframe_size  = ptr[5];
                    info.bit_resolution = ptr[6];
                    info.nr_freqs = (nr_freq < USBH_AUDIO_MAX_FREQ) ?
                                    nr_freq : USBH_AUDIO_MAX_FREQ;
                    for (i = 0; i < info.nr_freqs; i++)
                    {
                        info.freqs[i] = usbh_audio_freq_decode(&ptr[8 + i * 3]);
                    }
                    got_fmt = true;
                }
            }
        }
        else if (dtype == USB_DESC_TYPE_ENDPOINT)
        {
            uint8_t attr = ptr[3];
            if ((attr & USB_EP_TYPE_MASK) == USB_EP_TYPE_ISOC)
            {
                if ((attr & USB_EP_USAGE_MSK) == USB_EP_USAGE_FEEDBACK)
                {
                    /* Async feedback IN endpoint -- capture for OUT rate ctrl */
                    if (!info.has_feedback &&
                        UE_GET_DIR(ptr[2]) == USB_DIR_IN)
                    {
                        memcpy(&info.fb_ep_desc, ptr, sizeof(T_USB_ENDPOINT_DESC));
                        info.has_feedback = true;
                    }
                }
                else if (!got_ep)
                {
                    memcpy(&info.std_ep_desc, ptr, sizeof(T_USB_ENDPOINT_DESC));
                    got_ep = true;
                }
            }
        }
        else if (dtype == USB_DESC_TYPE_INTERFACE)
        {
            break;
        }

        ptr = DESC_NEXT(ptr);
    }

    if (!got_as_hdr || !got_fmt || !got_ep)
    {
        return;
    }

    cnt = &audio->nr_as[dir];
    if (*cnt < USBH_AUDIO_MAX_FORMATS)
    {
        audio->as[dir][*cnt] = info;
        (*cnt)++;
        {
            T_USBH_AUDIO_AC_INFO *owner =
                usbh_audio_ac_by_if(audio, info.ac_if_num);
            if (owner) { owner->dir_mask |= (uint8_t)(1u << dir); }
        }
    }
}

/* Return the first ISO data endpoint in an AS alt-setting.
 * Skips FEEDBACK endpoints (bmAttributes bits 5:4 = 01b); treats DATA (00b)
 * and IMPLICIT_FEEDBACK (10b) as data endpoints. Returns NULL if none found. */
static uint8_t *usbh_audio_find_data_ep(uint8_t *scan, uint8_t *limit)
{
    uint8_t *s = scan;
    while (s < limit && s[0] > 0 && DESC_TYPE(s) != USB_DESC_TYPE_INTERFACE)
    {
        if (DESC_TYPE(s) == USB_DESC_TYPE_ENDPOINT)
        {
            uint8_t attr  = s[3];
            uint8_t usage = attr & USB_EP_USAGE_MSK;
            if ((attr & USB_EP_TYPE_MASK) == USB_EP_TYPE_ISOC &&
                usage != USB_EP_USAGE_FEEDBACK)
            {
                return s;
            }
        }
        s = DESC_NEXT(s);
    }
    return NULL;
}

static bool usbh_audio_ac_has_dir(T_USBH_AUDIO_AC_INFO *ac, uint8_t dir)
{
    return ac && (ac->dir_mask & (uint8_t)(1u << dir));
}

static void usbh_audio_as_interfaces_parse(T_USBH_AUDIO *audio,
                                           uint8_t ac_if_num,
                                           uint8_t *ac_hdr_ptr,
                                           uint8_t *ptr, uint8_t *limit)
{
    uint8_t  nr_as_if  = ac_hdr_ptr[7]; /* bInCollection */
    uint8_t *as_if_nr  = &ac_hdr_ptr[8];

    while (ptr < limit && ptr[0] > 0)
    {
        T_USB_INTERFACE_DESC *if_desc;
        bool is_as;
        uint8_t i;

        if (DESC_TYPE(ptr) != USB_DESC_TYPE_INTERFACE)
        {
            ptr = DESC_NEXT(ptr);
            continue;
        }

        if_desc = (T_USB_INTERFACE_DESC *)ptr;

        is_as = false;
        for (i = 0; i < nr_as_if; i++)
        {
            if (as_if_nr[i] == if_desc->bInterfaceNumber)
            {
                is_as = true;
                break;
            }
        }

        if (!is_as || if_desc->bAlternateSetting == 0)
        {
            ptr = DESC_NEXT(ptr);
            continue;
        }

        /* Determine direction from data EP (skip feedback endpoints) */
        {
            uint8_t *scan    = DESC_NEXT(ptr);
            uint8_t *data_ep = usbh_audio_find_data_ep(scan, limit);
            uint8_t  ep_dir;

            if (!data_ep) { ptr = DESC_NEXT(ptr); continue; }
            ep_dir = (UE_GET_DIR(data_ep[2]) == USB_DIR_IN) ?
                     USBH_AUDIO_DIR_IN : USBH_AUDIO_DIR_OUT;
            usbh_audio_as_alt_parse(audio, ep_dir,
                                    if_desc->bInterfaceNumber,
                                    ac_if_num,
                                    if_desc->bAlternateSetting,
                                    scan, limit);
        }

        ptr = DESC_NEXT(ptr);
    }
}

/* UAC2 AS descriptor walk */

static T_USBH_AUDIO_CLK_INFO *usbh_audio_clk_find(T_USBH_AUDIO_AC_INFO *ac,
                                                  uint8_t clk_id)
{
    uint8_t i;
    for (i = 0; i < ac->nr_clk; i++)
    {
        if (ac->clk[i].id == clk_id)
        {
            return &ac->clk[i];
        }
    }
    return NULL;
}

static uint8_t usbh_audio_csource_for_terminal(T_USBH_AUDIO_AC_INFO *ac,
                                               uint8_t terminal_link)
{
    uint8_t i;
    for (i = 0; i < ac->nr_it; i++)
    {
        if (ac->it[i].id == terminal_link)
        {
            return ac->it[i].csource_id;
        }
    }
    for (i = 0; i < ac->nr_ot; i++)
    {
        if (ac->ot[i].id == terminal_link)
        {
            return ac->ot[i].csource_id;
        }
    }
    return 0;
}

static void usbh_audio_as_alt_parse_v2(T_USBH_AUDIO *audio,
                                       T_USBH_AUDIO_AC_INFO *ac,
                                       uint8_t dir, uint8_t if_num,
                                       uint8_t alt_setting,
                                       uint8_t *ptr, uint8_t *limit)
{
    T_USBH_AUDIO_AS_INFO info;
    bool got_as_hdr = false;
    bool got_fmt    = false;
    bool got_ep     = false;
    uint8_t *cnt;

    memset(&info, 0, sizeof(info));
    info.if_num      = if_num;
    info.ac_if_num   = ac->if_num;
    info.alt_setting = alt_setting;
    info.dir         = dir;

    while (ptr < limit && ptr[0] > 0)
    {
        uint8_t dtype    = DESC_TYPE(ptr);
        uint8_t dsubtype = DESC_SUBTYPE(ptr);

        if (dtype == UAC2_DT_CS_INTERFACE)
        {
            if (dsubtype == UAC2_AS_GENERAL && !got_as_hdr)
            {
                T_UAC2_AS_IF_DESC *hdr = (T_UAC2_AS_IF_DESC *)ptr;
                info.terminal_link = hdr->bTerminalLink;
                info.nr_channels   = hdr->bNrChannels;
                got_as_hdr = true;
            }
            else if (dsubtype == UAC2_FORMAT_TYPE && !got_fmt)
            {
                if (ptr[3] == UAC2_FORMAT_TYPE_I_PCM)
                {
                    T_UAC2_AS_TYPE_1_FMT_DESC *fmt =
                        (T_UAC2_AS_TYPE_1_FMT_DESC *)ptr;
                    info.subframe_size  = fmt->bSubslotSize;
                    info.bit_resolution = fmt->bBitResolution;
                    got_fmt = true;
                }
            }
        }
        else if (dtype == USB_DESC_TYPE_ENDPOINT)
        {
            uint8_t attr = ptr[3];
            if ((attr & USB_EP_TYPE_MASK) == USB_EP_TYPE_ISOC)
            {
                if ((attr & USB_EP_USAGE_MSK) == USB_EP_USAGE_FEEDBACK)
                {
                    /* Async feedback IN endpoint -- capture for OUT rate ctrl */
                    if (!info.has_feedback &&
                        UE_GET_DIR(ptr[2]) == USB_DIR_IN)
                    {
                        memcpy(&info.fb_ep_desc, ptr, sizeof(T_USB_ENDPOINT_DESC));
                        info.has_feedback = true;
                    }
                }
                else if (!got_ep)
                {
                    memcpy(&info.std_ep_desc, ptr, sizeof(T_USB_ENDPOINT_DESC));
                    got_ep = true;
                }
            }
        }
        else if (dtype == USB_DESC_TYPE_INTERFACE)
        {
            break;
        }

        ptr = DESC_NEXT(ptr);
    }

    if (!got_as_hdr || !got_fmt || !got_ep)
    {
        return;
    }

    /* Populate frequencies from linked clock source */
    {
        uint8_t clk_id = usbh_audio_csource_for_terminal(ac,
                                                         info.terminal_link);
        T_USBH_AUDIO_CLK_INFO *clk = usbh_audio_clk_find(ac, clk_id);
        if (clk && clk->nr_freqs > 0)
        {
            uint8_t n = clk->nr_freqs < USBH_AUDIO_MAX_FREQ ?
                        clk->nr_freqs : USBH_AUDIO_MAX_FREQ;
            uint8_t i;
            info.nr_freqs = n;
            for (i = 0; i < n; i++)
            {
                info.freqs[i] = clk->freqs[i];
            }
        }
    }

    if (info.nr_freqs == 0)
    {
        return;
    }

    cnt = &audio->nr_as[dir];
    if (*cnt < USBH_AUDIO_MAX_FORMATS)
    {
        audio->as[dir][*cnt] = info;
        (*cnt)++;
        ac->dir_mask |= (uint8_t)(1u << dir);
    }
}

static void usbh_audio_as_interfaces_parse_v2(T_USBH_AUDIO *audio,
                                              T_USBH_AUDIO_AC_INFO *ac,
                                              uint8_t *ptr, uint8_t *limit)
{
    while (ptr < limit && ptr[0] > 0)
    {
        T_USB_INTERFACE_DESC *if_desc;

        if (DESC_TYPE(ptr) != USB_DESC_TYPE_INTERFACE)
        {
            ptr = DESC_NEXT(ptr);
            continue;
        }

        if_desc = (T_USB_INTERFACE_DESC *)ptr;

        if (if_desc->bInterfaceSubClass != UAC2_SUBCLASS_AUDIOSTREAMING ||
            if_desc->bAlternateSetting == 0)
        {
            ptr = DESC_NEXT(ptr);
            continue;
        }

        /* Determine direction from data EP (skip feedback endpoints) */
        {
            uint8_t *scan    = DESC_NEXT(ptr);
            uint8_t *data_ep = usbh_audio_find_data_ep(scan, limit);
            uint8_t  ep_dir;

            if (!data_ep) { ptr = DESC_NEXT(ptr); continue; }
            ep_dir = (UE_GET_DIR(data_ep[2]) == USB_DIR_IN) ?
                     USBH_AUDIO_DIR_IN : USBH_AUDIO_DIR_OUT;
            usbh_audio_as_alt_parse_v2(audio, ac, ep_dir,
                                       if_desc->bInterfaceNumber,
                                       if_desc->bAlternateSetting,
                                       scan, limit);
        }

        ptr = DESC_NEXT(ptr);
    }
}

/* Control operations */

static int usbh_audio_set_interface(uint8_t if_num, uint8_t alt_setting)
{
    T_USB_HOST_XFER *xfer = &g_usbh_audio->ctrl_xfer;
    memset(xfer, 0, sizeof(*xfer));
    xfer->type                = T_USB_HOST_XFER_TYPE_CTRL;
    xfer->setup.bmRequestType = USB_DIR_OUT | USB_TYPE_STANDARD | USB_RECIP_INTERFACE;
    xfer->setup.bRequest      = USB_REQ_CODE_SET_INTERFACE;
    xfer->setup.wValue        = alt_setting;
    xfer->setup.wIndex        = if_num;
    xfer->setup.wLength       = 0;
    xfer->len                 = 0;
    xfer->trace               = (char *)__func__;
    return usbh_pipe_ctrl_xfer_submit(xfer, 0xFFFFFFFF);
}

/* Submit SET_INTERFACE using stream->set_if_xfer (not global ctrl_xfer),
 * with a completion callback. Used by stream_stop to avoid colliding with
 * control operations on the shared ctrl_xfer. */
static int usbh_audio_stream_set_iface(T_USBH_AUDIO_STREAM *stream,
                                       uint8_t if_num, uint8_t alt_setting,
                                       USB_HOST_XFER_CB complete,
                                       void *priv)
{
    T_USB_HOST_XFER *xfer = &stream->set_if_xfer;
    memset(xfer, 0, sizeof(*xfer));
    xfer->type                = T_USB_HOST_XFER_TYPE_CTRL;
    xfer->setup.bmRequestType = USB_DIR_OUT | USB_TYPE_STANDARD | USB_RECIP_INTERFACE;
    xfer->setup.bRequest      = USB_REQ_CODE_SET_INTERFACE;
    xfer->setup.wValue        = alt_setting;
    xfer->setup.wIndex        = if_num;
    xfer->setup.wLength       = 0;
    xfer->len                 = 0;
    xfer->complete            = complete;
    xfer->priv                = priv;
    xfer->trace               = (char *)__func__;
    return usbh_pipe_ctrl_xfer_submit(xfer, 0xFFFFFFFF);
}

/* Forward declarations -- defined after the submit helpers. */
static int32_t usbh_audio_ctrl_complete(T_USB_HOST_XFER *xfer);
static void    usbh_audio_ctrl_evt_fire(T_USBH_AUDIO_EVT evt, int status,
                                        uint8_t dir, uint8_t ch,
                                        const T_USBH_AUDIO_VOL_ATTR *vol_attr,
                                        bool muted);
static void    usbh_audio_ctrl_pump(void);

/* Low-level submit helpers -- build and queue a single FU ctrl xfer. */

static void usbh_audio_fu_ctrl_submit_get(T_USBH_AUDIO_FU_INFO *fu,
                                          uint8_t ch, uint8_t cs,
                                          uint8_t cmd, uint16_t len)
{
    T_USB_HOST_XFER *xfer = &g_usbh_audio->ctrl_xfer;
    memset(xfer, 0, sizeof(*xfer));
    xfer->type                = T_USB_HOST_XFER_TYPE_CTRL;
    xfer->setup.bmRequestType = USB_DIR_IN | USB_TYPE_CLASS | USB_RECIP_INTERFACE;
    xfer->setup.bRequest      = cmd;
    xfer->setup.wValue        = (uint16_t)((uint16_t)cs << 8) | ch;
    xfer->setup.wIndex        = (uint16_t)((uint16_t)fu->id << 8) |
                                fu->if_num;
    xfer->setup.wLength       = len;
    xfer->data                = g_usbh_audio->ctrl_data;
    xfer->len                 = len;
    xfer->complete            = usbh_audio_ctrl_complete;
    xfer->trace               = (char *)__func__;
    usbh_pipe_ctrl_xfer_submit(xfer, 0xFFFFFFFF);
}

static void usbh_audio_fu_ctrl_submit_set(T_USBH_AUDIO_FU_INFO *fu,
                                          uint8_t ch, uint8_t cs,
                                          uint8_t cmd,
                                          uint8_t *data, uint16_t len)
{
    T_USB_HOST_XFER *xfer = &g_usbh_audio->ctrl_xfer;
    memcpy(g_usbh_audio->ctrl_data, data, len);  /* copy before submit */
    memset(xfer, 0, sizeof(*xfer));
    xfer->type                = T_USB_HOST_XFER_TYPE_CTRL;
    xfer->setup.bmRequestType = USB_DIR_OUT | USB_TYPE_CLASS | USB_RECIP_INTERFACE;
    xfer->setup.bRequest      = cmd;   /* UAC1_SET_CUR / UAC2_CUR */
    xfer->setup.wValue        = (uint16_t)((uint16_t)cs << 8) | ch;
    xfer->setup.wIndex        = (uint16_t)((uint16_t)fu->id << 8) |
                                fu->if_num;
    xfer->setup.wLength       = len;
    xfer->data                = g_usbh_audio->ctrl_data;
    xfer->len                 = len;
    xfer->complete            = usbh_audio_ctrl_complete;
    xfer->trace               = (char *)__func__;
    usbh_pipe_ctrl_xfer_submit(xfer, 0xFFFFFFFF);
}

/* Volume GET probe after GET_CUR -- version-bound via T_USBH_AUDIO_AC_OPS.
 * UAC1 reads MIN/MAX/RES as a 3-step chain; UAC2 reads them in one RANGE. */
static T_USBH_AUDIO_CTRL_OP usbh_audio_uac1_vol_probe(T_USBH_AUDIO_FU_INFO *fu,
                                                      uint8_t ch)
{
    usbh_audio_fu_ctrl_submit_get(fu, ch, UAC1_FU_VOLUME_CONTROL,
                                  UAC1_GET_MIN, 2);
    return CTRL_OP_VOL_GET_MIN;
}

static T_USBH_AUDIO_CTRL_OP usbh_audio_uac2_vol_probe(T_USBH_AUDIO_FU_INFO *fu,
                                                      uint8_t ch)
{
    usbh_audio_fu_ctrl_submit_get(fu, ch, UAC2_FU_VOLUME_CONTROL,
                                  UAC2_RANGE, USBH_AUDIO_CTRL_DATA_MAX);
    return CTRL_OP_VOL_GET_RANGE;
}

/* Fire unified event callback for control operations. */
static void usbh_audio_ctrl_evt_fire(T_USBH_AUDIO_EVT evt, int status,
                                     uint8_t dir, uint8_t ch,
                                     const T_USBH_AUDIO_VOL_ATTR *vol_attr,
                                     bool muted)
{
    if (!g_usbh_audio->evt_cb)
    {
        return;
    }
    T_USBH_AUDIO_EVT_PARAM param;
    memset(&param, 0, sizeof(param));
    param.status = status;
    param.dir    = dir;
    param.ch     = ch;
    if (vol_attr)
    {
        param.volume = *vol_attr;
    }
    else
    {
        param.mute.state = muted;
    }
    g_usbh_audio->evt_cb(evt, &param, g_usbh_audio->evt_priv);
}

/* State-machine complete callback for all FU control operations.
 *
 * This function now dispatches results via the unified evt_cb
 * (usbh_audio_ctrl_evt_fire) instead of per-op callbacks.
 *
 * ctx->op is cleared to IDLE before any re-submit or cb call so that
 * the callback itself may safely start a new operation. */
static int32_t usbh_audio_ctrl_complete(T_USB_HOST_XFER *xfer)
{
    T_USBH_AUDIO_CTRL_CTX  *ctx     = &g_usbh_audio->ctrl_ctx;
    T_USBH_AUDIO_CTRL_OP    op      = ctx->op;
    uint8_t                *buf     = xfer->data;
    int16_t                 v;

    ctx->op = CTRL_OP_IDLE;  /* clear before re-submit or cb -- allows re-entry */
    USB_PRINT_INFO1("usbh_audio_ctrl_complete: op=%d", op);

    /* Bail early if device was unmounted (ctx->fu NULLed) or spurious callback. */
    if (op == CTRL_OP_IDLE || !ctx->fu)
    {
        g_usbh_audio->ctrl_busy = false;
        usbh_audio_ctrl_pump();
        return 0;
    }

    if (xfer->status != USB_HOST_XFER_STATUS_OK)
    {
        USB_PRINT_ERROR1("usbh_audio_ctrl_complete: op=%d err", op);
        g_usbh_audio->ctrl_busy = false;
        usbh_audio_ctrl_evt_fire(ctx->evt, -EIO, ctx->dir, ctx->ch, NULL, false);
        usbh_audio_ctrl_pump();
        return 0;
    }

    switch (op)
    {
    /* ---- volume_get: step 1 ------------------------------------------ */
    case CTRL_OP_VOL_GET_CUR:
        if (xfer->actual >= 2)
        {
            memcpy(&v, buf, 2);
            ctx->vol_attr_buf.cur = v;
        }
        {
            T_USBH_AUDIO_AC_INFO *fu_ac = usbh_audio_ac_by_if(g_usbh_audio,
                                                              ctx->fu->if_num);
            const T_USBH_AUDIO_AC_OPS *ops = fu_ac ? fu_ac->ops : &uac1_ops;
            ctx->op = ops->vol_probe_after_cur(ctx->fu, ctx->ch);
        }
        return 0;

    /* ---- volume_get UAC1: step 2 -------------------------------------- */
    case CTRL_OP_VOL_GET_MIN:
        if (xfer->actual >= 2)
        {
            memcpy(&v, buf, 2);
            ctx->vol_attr_buf.min = v;
        }
        ctx->op = CTRL_OP_VOL_GET_MAX;
        usbh_audio_fu_ctrl_submit_get(ctx->fu, ctx->ch,
                                      UAC1_FU_VOLUME_CONTROL,
                                      UAC1_GET_MAX, 2);
        return 0;

    /* ---- volume_get UAC1: step 3 -------------------------------------- */
    case CTRL_OP_VOL_GET_MAX:
        if (xfer->actual >= 2)
        {
            memcpy(&v, buf, 2);
            ctx->vol_attr_buf.max = v;
        }
        ctx->op = CTRL_OP_VOL_GET_RES;
        usbh_audio_fu_ctrl_submit_get(ctx->fu, ctx->ch,
                                      UAC1_FU_VOLUME_CONTROL,
                                      UAC1_GET_RES, 2);
        return 0;

    /* ---- volume_get UAC1: terminal ------------------------------------ */
    case CTRL_OP_VOL_GET_RES:
        if (xfer->actual >= 2)
        {
            memcpy(&v, buf, 2);
            ctx->vol_attr_buf.res = v;
        }
        ctx->fu->volume = ctx->vol_attr_buf;
        break;

    /* ---- volume_get UAC2: terminal ------------------------------------ */
    case CTRL_OP_VOL_GET_RANGE:
        /* wNumSubRanges(2) + {wMIN, wMAX, wRES} x N (2 bytes each).
         * Use memcpy: buf points at the byte array ctrl_data, so a 16-bit
         * pointer cast would be an unaligned/type-punned access. */
        if (xfer->actual >= 2 + 6 && buf[0] >= 1)
        {
            memcpy(&ctx->vol_attr_buf.min, &buf[2], 2);
            memcpy(&ctx->vol_attr_buf.max, &buf[4], 2);
            memcpy(&ctx->vol_attr_buf.res, &buf[6], 2);
        }
        ctx->fu->volume = ctx->vol_attr_buf;
        break;

    /* ---- volume_set: terminal ----------------------------------------- */
    case CTRL_OP_VOL_SET:
        ctx->fu->volume.cur = ctx->vol_set_val;
        break;

    /* ---- mute_get: terminal ------------------------------------------- */
    case CTRL_OP_MUTE_GET:
        if (xfer->actual >= 1)
        {
            ctx->fu->muted = (buf[0] != 0);
        }
        break;

    /* ---- mute_set: terminal ------------------------------------------- */
    case CTRL_OP_MUTE_SET:
        ctx->fu->muted = ctx->mute_set_val;
        break;

    default:
        break;
    }

    /* Terminal step: release channel, fire unified event callback, pump next op. */
    g_usbh_audio->ctrl_busy = false;
    switch (ctx->evt)
    {
    case USBH_AUDIO_EVT_VOLUME_GET:
        usbh_audio_ctrl_evt_fire(ctx->evt, 0, ctx->dir, ctx->ch,
                                 &ctx->fu->volume, false);
        break;
    case USBH_AUDIO_EVT_MUTE_GET:
        usbh_audio_ctrl_evt_fire(ctx->evt, 0, ctx->dir, ctx->ch,
                                 NULL, ctx->fu->muted);
        break;
    default:
        usbh_audio_ctrl_evt_fire(ctx->evt, 0, ctx->dir, ctx->ch, NULL, false);
        break;
    }
    usbh_audio_ctrl_pump();
    return 0;
}

/* FU lookup -- search every parsed AC interface so speaker (if=0) and mic
 * (if=2) Feature Units are both reachable by direction. */

static T_USBH_AUDIO_FU_INFO *usbh_audio_fu_find(T_USBH_AUDIO *audio, uint8_t dir)
{
    uint8_t a, i;
    for (a = 0; a < audio->nr_ac; a++)
    {
        T_USBH_AUDIO_AC_INFO *ac = &audio->ac[a];
        for (i = 0; i < ac->nr_fu; i++)
        {
            if (ac->fu[i].dir == dir)
            {
                return &ac->fu[i];
            }
        }
    }
    return NULL;
}

static T_USBH_AUDIO_FU_INFO *usbh_audio_fu_find_in_ac(T_USBH_AUDIO_AC_INFO *ac,
                                                      uint8_t dir)
{
    uint8_t i;
    if (!ac) { return NULL; }
    for (i = 0; i < ac->nr_fu; i++)
    {
        if (ac->fu[i].dir == dir) { return &ac->fu[i]; }
    }
    return NULL;
}

/* 3-tier: active stream's AC -> dir_mask-matched AC -> global fallback */
static T_USBH_AUDIO_FU_INFO *usbh_audio_fu_resolve_for_dir(uint8_t dir)
{
    T_USBH_AUDIO         *audio = g_usbh_audio;
    T_USBH_AUDIO_FU_INFO *fu;
    uint8_t               i;

    if (audio->stream[dir].active)
    {
        T_USBH_AUDIO_AC_INFO *ac =
            usbh_audio_ac_by_if(audio,
                                audio->stream[dir].as_info.ac_if_num);
        fu = usbh_audio_fu_find_in_ac(ac, dir);
        if (fu) { return fu; }
    }
    for (i = 0; i < audio->nr_ac; i++)
    {
        if (usbh_audio_ac_has_dir(&audio->ac[i], dir))
        {
            fu = usbh_audio_fu_find_in_ac(&audio->ac[i], dir);
            if (fu) { return fu; }
        }
    }
    return usbh_audio_fu_find(audio, dir);
}

/* Control-operation FIFO
 *
 * All four public control APIs (volume/mute get/set) build a logical request
 * and append it to ctrl_q.  Only one request executes at a time on the single
 * shared EP0 channel; ctrl_busy guards it.  pump() starts the next request
 * when the channel is free, so back-to-back calls (e.g. set speaker volume
 * then mic volume) all complete in order instead of the second being dropped. */

/* Start a logical control op: resolve its FU (across all AC interfaces),
 * populate ctrl_ctx, and submit the first transfer of its chain.
 * Caller has already set ctrl_busy = true and dequeued the request. */
static void usbh_audio_ctrl_op_start(T_USBH_AUDIO_CTRL_REQ *req)
{
    T_USBH_AUDIO_FU_INFO  *fu;
    T_USBH_AUDIO_AC_INFO  *fu_ac;
    T_USBH_AUDIO_CTRL_CTX *ctx = &g_usbh_audio->ctrl_ctx;
    const T_USBH_AUDIO_AC_OPS *ops;
    uint8_t                cmd;

    fu = req->fu_target ? req->fu_target : usbh_audio_fu_resolve_for_dir(req->dir);
    if (!fu)
    {
        /* No Feature Unit for this direction -- report and move on. */
        {
            static const uint8_t kind_to_evt[] =
            {
                [CTRL_REQ_VOL_GET]  = USBH_AUDIO_EVT_VOLUME_GET,
                [CTRL_REQ_VOL_SET]  = USBH_AUDIO_EVT_VOLUME_SET,
                [CTRL_REQ_MUTE_GET] = USBH_AUDIO_EVT_MUTE_GET,
                [CTRL_REQ_MUTE_SET] = USBH_AUDIO_EVT_MUTE_SET,
            };
            uint8_t evt = (req->kind < ARRAY_SIZE(kind_to_evt))
                          ? kind_to_evt[req->kind]
                          : USBH_AUDIO_EVT_VOLUME_SET;
            usbh_audio_ctrl_evt_fire(evt, -ENODEV, req->dir, req->ch, NULL, false);
        }
        g_usbh_audio->ctrl_busy = false;
        usbh_audio_ctrl_pump();
        return;
    }

    /* Version-specific behavior comes from the FU's owning AC ops table. */
    fu_ac = usbh_audio_ac_by_if(g_usbh_audio, fu->if_num);
    ops   = fu_ac ? fu_ac->ops : &uac1_ops;

    ctx->fu  = fu;
    ctx->ch  = req->ch;
    ctx->dir = req->dir;

    switch (req->kind)
    {
    case CTRL_REQ_VOL_GET:
        ctx->op  = CTRL_OP_VOL_GET_CUR;
        ctx->evt = USBH_AUDIO_EVT_VOLUME_GET;
        /* Clear the accumulator so a short/absent MIN/MAX/RES response does not
         * leave stale attributes from a previous volume_get in the result. */
        memset(&ctx->vol_attr_buf, 0, sizeof(ctx->vol_attr_buf));
        cmd = ops->get_cur_cmd;
        usbh_audio_fu_ctrl_submit_get(fu, req->ch, ops->vol_cs, cmd, 2);
        break;

    case CTRL_REQ_VOL_SET:
        ctx->op          = CTRL_OP_VOL_SET;
        ctx->evt         = USBH_AUDIO_EVT_VOLUME_SET;
        ctx->vol_set_val = req->vol_val;
        usbh_audio_fu_ctrl_submit_set(fu, req->ch, ops->vol_cs,
                                      ops->set_cur_cmd,
                                      (uint8_t *)&req->vol_val, 2);
        break;

    case CTRL_REQ_MUTE_GET:
        ctx->op  = CTRL_OP_MUTE_GET;
        ctx->evt = USBH_AUDIO_EVT_MUTE_GET;
        ctx->ch  = 0;
        cmd = ops->get_cur_cmd;
        usbh_audio_fu_ctrl_submit_get(fu, 0, ops->mute_cs, cmd, 1);
        break;

    case CTRL_REQ_MUTE_SET:
    default:
        {
            uint8_t val = req->mute_val ? 1 : 0;
            ctx->op           = CTRL_OP_MUTE_SET;
            ctx->evt          = USBH_AUDIO_EVT_MUTE_SET;
            ctx->ch           = 0;
            ctx->mute_set_val = req->mute_val;
            usbh_audio_fu_ctrl_submit_set(fu, 0, ops->mute_cs,
                                          ops->set_cur_cmd, &val, 1);
        }
        break;
    }
}

/* Start the next queued control op if the channel is idle. */
static void usbh_audio_ctrl_pump(void)
{
    T_USBH_AUDIO_CTRL_REQ req;

    if (g_usbh_audio->ctrl_busy || g_usbh_audio->ctrl_q_count == 0)
    {
        return;
    }

    req = g_usbh_audio->ctrl_q[g_usbh_audio->ctrl_q_head];
    g_usbh_audio->ctrl_q_head = (g_usbh_audio->ctrl_q_head + 1) % USBH_AUDIO_CTRL_Q_DEPTH;
    g_usbh_audio->ctrl_q_count--;
    g_usbh_audio->ctrl_busy = true;

    usbh_audio_ctrl_op_start(&req);
}

/* Append a logical control op and kick the pump.  -ENOSPC if the queue
 * is full. */
static int usbh_audio_ctrl_enqueue(const T_USBH_AUDIO_CTRL_REQ *req)
{
    if (g_usbh_audio->ctrl_q_count >= USBH_AUDIO_CTRL_Q_DEPTH)
    {
        USB_PRINT_ERROR0("usbh_audio_ctrl_enqueue: queue full");
        return -ENOSPC;
    }

    g_usbh_audio->ctrl_q[g_usbh_audio->ctrl_q_tail] = *req;
    g_usbh_audio->ctrl_q_tail = (g_usbh_audio->ctrl_q_tail + 1) % USBH_AUDIO_CTRL_Q_DEPTH;
    g_usbh_audio->ctrl_q_count++;

    usbh_audio_ctrl_pump();
    return 0;
}

/* Public API: volume */

int usbh_audio_driver_volume_get(uint8_t dir, uint8_t ch)
{
    T_USBH_AUDIO_CTRL_REQ req;

    if (!g_usbh_audio || dir > USBH_AUDIO_DIR_IN)
    {
        return -EINVAL;
    }
    memset(&req, 0, sizeof(req));
    req.kind = CTRL_REQ_VOL_GET;
    req.dir  = dir;
    req.ch   = ch;
    return usbh_audio_ctrl_enqueue(&req);
}

int usbh_audio_driver_volume_set(uint8_t dir, uint8_t ch, int16_t vol_db256)
{
    T_USBH_AUDIO_CTRL_REQ req;

    if (!g_usbh_audio || dir > USBH_AUDIO_DIR_IN)
    {
        return -EINVAL;
    }
    memset(&req, 0, sizeof(req));
    req.kind    = CTRL_REQ_VOL_SET;
    req.dir     = dir;
    req.ch      = ch;
    req.vol_val = vol_db256;
    return usbh_audio_ctrl_enqueue(&req);
}

/* Public API: mute */

int usbh_audio_driver_mute_get(uint8_t dir)
{
    T_USBH_AUDIO_CTRL_REQ req;

    if (!g_usbh_audio || dir > USBH_AUDIO_DIR_IN)
    {
        return -EINVAL;
    }
    memset(&req, 0, sizeof(req));
    req.kind = CTRL_REQ_MUTE_GET;
    req.dir  = dir;
    return usbh_audio_ctrl_enqueue(&req);
}

int usbh_audio_driver_mute_set(uint8_t dir, bool mute)
{
    T_USBH_AUDIO_CTRL_REQ req;

    if (!g_usbh_audio || dir > USBH_AUDIO_DIR_IN)
    {
        return -EINVAL;
    }
    memset(&req, 0, sizeof(req));
    req.kind     = CTRL_REQ_MUTE_SET;
    req.dir      = dir;
    req.mute_val = mute;
    return usbh_audio_ctrl_enqueue(&req);
}

/* Public API: event callback registration */

void usbh_audio_driver_evt_cb_register(USBH_AUDIO_EVT_CB cb, void *priv)
{
    if (!g_usbh_audio)
    {
        return;
    }
    g_usbh_audio->evt_cb   = cb;
    g_usbh_audio->evt_priv = priv;
}

/* Public API: formats */

int usbh_audio_driver_formats_get(uint8_t dir, T_USBH_AUDIO_FORMAT *formats,
                                  uint8_t *count)
{
    uint8_t n;
    uint8_t i, j, idx;

    if (!g_usbh_audio || !formats || !count || dir > USBH_AUDIO_DIR_IN)
    {
        return -EINVAL;
    }
    n   = g_usbh_audio->nr_as[dir];
    idx = 0;
    for (i = 0; i < n && idx < USBH_AUDIO_MAX_FORMATS; i++)
    {
        T_USBH_AUDIO_AS_INFO *as = &g_usbh_audio->as[dir][i];
        for (j = 0; j < as->nr_freqs && idx < USBH_AUDIO_MAX_FORMATS; j++)
        {
            formats[idx].nr_channels    = as->nr_channels;
            formats[idx].subframe_size  = as->subframe_size;
            formats[idx].bit_resolution = as->bit_resolution;
            formats[idx].sample_freq    = as->freqs[j];
            idx++;
        }
    }
    *count = idx;
    return 0;
}

/* ISO streaming */

/*
 * Decode an async feedback value (USB 2.0 5.12.4.2) into a Q16.16 sample
 * count per OUT service interval (one OUT packet).  Handles both formats:
 *   FS: 3-byte 10.14 samples/frame       -> raw << 2, then * out frames/pkt
 *   HS: 4-byte 16.16 samples/microframe  -> raw,      then * out uframes/pkt
 * Returns 0 if the packet is too short to hold a valid value.
 */
static uint32_t usbh_audio_fb_target_from_raw(T_USBH_AUDIO_STREAM *stream,
                                              const uint8_t *p, uint32_t actual)
{
    uint32_t out_bi = stream->as_info.std_ep_desc.bInterval;
    uint32_t target;

    if (g_usbh_audio->dev_spd == HAL_USBH_SPEED_HIGH)
    {
        uint32_t raw;
        if (actual < 4)
        {
            return 0;
        }
        raw = (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
              ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); /* Q16.16/uframe */
        /* OUT packet spans 2^(bInterval-1) microframes */
        target = raw * (uint32_t)(1u << (out_bi ? (out_bi - 1) : 0));
    }
    else
    {
        uint32_t raw;
        if (actual < 3)
        {
            return 0;
        }
        raw = (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
              ((uint32_t)p[2] << 16);              /* Q10.14 samples/frame */
        target = (raw << 2) * (out_bi ? out_bi : 1); /* 10.14 -> 16.16 */
    }
    return target;
}

/* Feedback ISO IN completion (ISR).  Parses the most recent feedback value
 * and stores it (clamped to nominal +/- ~1.5%) for the OUT accumulator. */
static int usbh_audio_fb_iso_complete(T_HAL_USBH_ISO_REQUEST_BLOCK *iso_urb,
                                      uint8_t proc_buf_num)
{
    T_USBH_AUDIO_STREAM     *stream = (T_USBH_AUDIO_STREAM *)iso_urb->priv;
    uint8_t                 *buf    = (proc_buf_num == 0) ? iso_urb->buf0 : iso_urb->buf1;
    T_HAL_USBH_ISO_PKT_INFO *pi     = (proc_buf_num == 0) ?
                                      iso_urb->iso_pkt0 : iso_urb->iso_pkt1;
    int i;

    /* Walk packets newest-first; take the last successfully received value. */
    for (i = (int)iso_urb->pkt_cnt - 1; i >= 0; i--)
    {
        uint32_t target;

        if (pi[i].status != 0 || pi[i].actual == 0)
        {
            continue;
        }
        target = usbh_audio_fb_target_from_raw(stream, buf + pi[i].offset,
                                               pi[i].actual);
        if (target)
        {
            /* Async feedback drift is at most a few hundred ppm, so a value more
             * than ~1.5% off nominal is garbage (wrong byte order, half a packet
             * mistaken for a whole one, device firmware bug, ...).  Reject it
             * outright and keep the previous rate -- clamping it to the boundary
             * would turn the bad value into a large fractional rate and produce
             * a burst of long/short packets instead of the steady stream we want. */
            uint32_t lo = stream->nominal_rate - (stream->nominal_rate >> 6);
            uint32_t hi = stream->nominal_rate + (stream->nominal_rate >> 6);
            if (target >= lo && target <= hi)
            {
                stream->fb_target_rate = target;  /* 32-bit aligned atomic store */
            }
            else
            {
                USB_PRINT_WARN3("usbh_audio_fb: feedback 0x%08x out of range "
                                "[0x%08x,0x%08x], ignored", target, lo, hi);
            }
        }
        break;
    }
    return 0;
}

static int usbh_audio_iso_complete(T_HAL_USBH_ISO_REQUEST_BLOCK *iso_urb,
                                   uint8_t proc_buf_num)
{
    T_USBH_AUDIO_STREAM  *stream   = (T_USBH_AUDIO_STREAM *)iso_urb->priv;
    uint8_t              *buf      = (proc_buf_num == 0) ? iso_urb->buf0 : iso_urb->buf1;
    T_USBH_AUDIO_PKT_INFO *pkt_info = (proc_buf_num == 0) ?
                                      (T_USBH_AUDIO_PKT_INFO *)iso_urb->iso_pkt0 :
                                      (T_USBH_AUDIO_PKT_INFO *)iso_urb->iso_pkt1;

    if (stream->cb)
    {
        stream->cb(stream->as_info.dir, buf, pkt_info, iso_urb->pkt_cnt, stream->priv);
    }

    /* OUT rate control: after the app has filled this buffer according to the
     * current per-packet lengths (what the HAL just armed), recompute lengths
     * for this buffer's next arming from the feedback-driven target rate.  The
     * fractional accumulator turns the Q16.16 rate into integer sample counts,
     * so non-integer rates (44.1k, or feedback fine-tuning) carry no drift.
     * With no feedback fb_target_rate stays at nominal_rate -> steady rate. */
    if (stream->as_info.dir == USBH_AUDIO_DIR_OUT && stream->bps)
    {
        uint32_t rate = stream->fb_target_rate;   /* atomic load */
        uint32_t off  = 0;
        uint8_t  i;

        for (i = 0; i < iso_urb->pkt_cnt; i++)
        {
            uint32_t samples;
            uint32_t len;

            stream->fb_acc += rate;
            samples = stream->fb_acc >> 16;
            stream->fb_acc &= 0xFFFF;

            len = samples * stream->bps;
            if (len > stream->max_pkt_len)
            {
                len = stream->max_pkt_len;
            }
            pkt_info[i].offset = off;
            pkt_info[i].length = len;
            off += len;
        }
    }
    return 0;
}


/* Free the per-packet info arrays allocated into a single iso_urb.  Owned by
 * the audio (class) layer, symmetric with the common_ram_alloc in
 * usbh_audio_stream_pipe_open_and_start / usbh_audio_fb_pipe_open.  Must run
 * while the urb is still valid, i.e. before usbh_pipe_free() releases the
 * iso_urb container.  NULL-safe on both the urb and each pkt array so it can
 * run on partially-initialised urbs from a failure path. */
static void usbh_audio_iso_urb_pkt_free(T_HAL_USBH_ISO_REQUEST_BLOCK *urb)
{
    if (!urb)
    {
        return;
    }
    if (urb->iso_pkt0)
    {
        common_ram_free(urb->iso_pkt0);
        urb->iso_pkt0 = NULL;
    }
    if (urb->iso_pkt1)
    {
        common_ram_free(urb->iso_pkt1);
        urb->iso_pkt1 = NULL;
    }
}

/* Free the data stream's per-packet arrays (see usbh_audio_iso_urb_pkt_free). */
static void usbh_audio_stream_iso_pkt_free(T_USBH_AUDIO_STREAM *stream)
{
    usbh_audio_iso_urb_pkt_free(stream->iso_urb);
}

/* Open and start the async feedback IN pipe for an OUT stream.  Best-effort:
 * on any failure the OUT stream keeps running at the nominal rate. */
static void usbh_audio_fb_pipe_open(T_USBH_AUDIO_STREAM *stream)
{
    T_USBH_AUDIO_AS_INFO *as = &stream->as_info;
    uint32_t fb_bytes = (g_usbh_audio->dev_spd == HAL_USBH_SPEED_HIGH) ? 4 : 3;
    uint8_t  fb_pkt_cnt = (uint8_t)stream->buf_proc_intrvl;
    uint32_t buf_size;
    uint8_t  i;
    int      ret;

    if (fb_pkt_cnt == 0)
    {
        fb_pkt_cnt = 1;
    }
    buf_size = fb_bytes * fb_pkt_cnt;

    stream->fb_pipe = usbh_pipe_alloc(USB_PIPE_DIR_IN, buf_size, 1);
    if (!stream->fb_pipe)
    {
        USB_PRINT_WARN0("usbh_audio_fb_pipe_open: pipe alloc failed, no feedback");
        return;
    }

    ret = usbh_pipe_open(stream->fb_pipe, &as->fb_ep_desc);
    if (ret != 0)
    {
        USB_PRINT_WARN1("usbh_audio_fb_pipe_open: pipe open failed %d", ret);
        goto fail_free;
    }

    stream->fb_iso_urb = usbh_pipe_iso_urb_get(stream->fb_pipe);
    if (!stream->fb_iso_urb)
    {
        USB_PRINT_WARN0("usbh_audio_fb_pipe_open: ISO URB get failed");
        goto fail_free;
    }

    stream->fb_iso_urb->data_per_frame  = fb_bytes;
    stream->fb_iso_urb->buf_proc_intrvl = fb_pkt_cnt;
    stream->fb_iso_urb->pkt_cnt         = fb_pkt_cnt;
    stream->fb_iso_urb->complete        = usbh_audio_fb_iso_complete;
    stream->fb_iso_urb->priv            = stream;

    stream->fb_iso_urb->iso_pkt0 = (T_HAL_USBH_ISO_PKT_INFO *)common_ram_alloc(
                                       sizeof(T_HAL_USBH_ISO_PKT_INFO) * fb_pkt_cnt);
    stream->fb_iso_urb->iso_pkt1 = (T_HAL_USBH_ISO_PKT_INFO *)common_ram_alloc(
                                       sizeof(T_HAL_USBH_ISO_PKT_INFO) * fb_pkt_cnt);
    if (!stream->fb_iso_urb->iso_pkt0 || !stream->fb_iso_urb->iso_pkt1)
    {
        USB_PRINT_WARN0("usbh_audio_fb_pipe_open: pkt_info alloc failed");
        goto fail_free;
    }
    for (i = 0; i < fb_pkt_cnt; i++)
    {
        stream->fb_iso_urb->iso_pkt0[i].offset = i * fb_bytes;
        stream->fb_iso_urb->iso_pkt0[i].length = fb_bytes;
        stream->fb_iso_urb->iso_pkt1[i].offset = i * fb_bytes;
        stream->fb_iso_urb->iso_pkt1[i].length = fb_bytes;
    }

    ret = usbh_pipe_iso_start(stream->fb_pipe, stream->fb_iso_urb);
    if (ret != 0)
    {
        USB_PRINT_WARN1("usbh_audio_fb_pipe_open: ISO start failed %d", ret);
        goto fail_free;
    }

    stream->fb_active = true;
    USB_PRINT_INFO2("usbh_audio_fb_pipe_open: feedback started (%d bytes x %d)",
                    fb_bytes, fb_pkt_cnt);
    return;

fail_free:
    /* Free per-packet arrays before the pipe: iso_pkt lives inside fb_iso_urb,
     * so it must be released before usbh_pipe_free() reclaims the container. */
    usbh_audio_iso_urb_pkt_free(stream->fb_iso_urb);
    usbh_pipe_free(stream->fb_pipe);
    stream->fb_pipe    = NULL;
    stream->fb_iso_urb = NULL;
    stream->fb_active  = false;
}

/* Stop and free the feedback pipe (safe to call when not active). */
static void usbh_audio_fb_pipe_close(T_USBH_AUDIO_STREAM *stream)
{
    if (stream->fb_pipe && stream->fb_iso_urb)
    {
        usbh_pipe_iso_stop(stream->fb_pipe, stream->fb_iso_urb);
    }
    if (stream->fb_pipe)
    {
        /* Free per-packet arrays (owned here) before the pipe releases the
         * iso_urb container -- same ordering as the data stream stop path. */
        usbh_audio_iso_urb_pkt_free(stream->fb_iso_urb);
        usbh_pipe_free(stream->fb_pipe);
    }
    stream->fb_pipe    = NULL;
    stream->fb_iso_urb = NULL;
    stream->fb_active  = false;
}

static void usbh_audio_stream_start_fail(T_USBH_AUDIO_STREAM *stream, int status)
{
    stream->active = false;
    stream->start_pending = false;
    if (g_usbh_audio->evt_cb)
    {
        T_USBH_AUDIO_EVT_PARAM param;
        memset(&param, 0, sizeof(param));
        param.status = status;
        param.dir    = stream->as_info.dir;
        g_usbh_audio->evt_cb(USBH_AUDIO_EVT_STREAM_START, &param,
                             g_usbh_audio->evt_priv);
    }
}

static int usbh_audio_stream_pipe_open_and_start(T_USBH_AUDIO_STREAM *stream)
{
    T_USBH_AUDIO_AS_INFO *as = &stream->as_info;
    uint8_t  dir = as->dir;
    uint32_t data_per_frame;
    uint32_t slot_bytes;
    uint32_t bps;
    uint32_t buf_size;
    int ret;

    /* 1. Samples per service interval (one ISO packet), Q16.16.  Keep the
     *    fraction so non-integer rates (e.g. 44.1k) average exactly and do
     *    not drift -- deriving the rate from a floored byte count would lose
     *    the fraction and run ~0.23% slow at 44.1k when there is no feedback.
     *      FS: samples/pkt = sample_freq * bInterval       / 1000
     *      HS: samples/pkt = sample_freq * 2^(bInterval-1) / 8000 */
    bps = (uint32_t)as->nr_channels * as->subframe_size;
    {
        uint8_t  bi = as->std_ep_desc.bInterval;
        uint64_t spp_q16;               /* Q16.16 samples per packet */
        uint32_t spp_floor, spp_ceil;

        if (g_usbh_audio->dev_spd == HAL_USBH_SPEED_HIGH)
        {
            /* Guard bInterval == 0 (malformed descriptor): a bare (bi - 1)
             * would shift by 0xFFFFFFFF -- undefined behavior. Treat as 1. */
            uint32_t uframes = 1u << (bi ? (bi - 1) : 0);
            spp_q16 = (((uint64_t)stream->sample_freq * uframes) << 16) / 8000;
        }
        else
        {
            uint32_t frames = bi ? bi : 1;
            spp_q16 = (((uint64_t)stream->sample_freq * frames) << 16) / 1000;
        }

        stream->nominal_rate = (uint32_t)spp_q16;
        spp_floor = (uint32_t)(spp_q16 >> 16);
        spp_ceil  = (uint32_t)((spp_q16 + 0xFFFFu) >> 16);

        /* Nominal (floor) integer bytes per packet -- used for the OUT
         * contiguous initial fill; usbh_audio_iso_complete recomputes the real
         * per-packet lengths from the accumulator on every completion. */
        data_per_frame = spp_floor * bps;

        /* Per-packet slot capacity (bytes) -- must hold the largest packet:
         *   OUT: floor + 1 frame (covers the 44.1k round-up and feedback
         *        fine-tuning; the accumulator never emits more than this).
         *   IN : device may send up to its wMaxPacketSize (>= ceil), so arm
         *        each RX slot to that to avoid babble/truncation. */
        if (dir == USBH_AUDIO_DIR_OUT)
        {
            slot_bytes = (spp_floor + 1) * bps;
        }
        else
        {
            uint32_t mps = (uint32_t)as->std_ep_desc.wMaxPacketSize & 0x7FFu;
            slot_bytes = spp_ceil * bps;
            if (mps > slot_bytes)
            {
                slot_bytes = mps;
            }
        }
    }

    /* Both ping-pong buffers are slot_bytes * buf_proc_intrvl: OUT gets one
     * frame/packet of headroom for the fractional-rate round-up; IN gets room
     * for the device's largest packet. */
    buf_size = slot_bytes * stream->buf_proc_intrvl;

    /* Accumulator state (Q16.16 samples per OUT packet).  nominal_rate (set
     * above) keeps the fractional part so 44.1k averages exactly.
     * fb_target_rate starts at nominal and is updated by the feedback callback
     * if a feedback EP opens. */
    stream->bps            = bps;
    stream->max_pkt_len    = as->std_ep_desc.wMaxPacketSize ?
                             as->std_ep_desc.wMaxPacketSize : 0xFFFFFFFFu;
    stream->fb_target_rate = stream->nominal_rate;
    stream->fb_acc         = 0;
    stream->fb_active      = false;
    stream->fb_pipe        = NULL;
    stream->fb_iso_urb     = NULL;

    /* 2. Allocate ISO pipe (ISO URB with buf_size per buffer allocated inside) */
    stream->pipe = usbh_pipe_alloc(
                       (dir == USBH_AUDIO_DIR_OUT) ? USB_PIPE_DIR_OUT : USB_PIPE_DIR_IN,
                       buf_size, 1);
    if (!stream->pipe)
    {
        USB_PRINT_ERROR1("usbh_audio_stream_pipe_open_and_start: pipe alloc failed (size %d)",
                         buf_size);
        usbh_audio_stream_start_fail(stream, -ENOMEM);
        return -ENOMEM;
    }

    /* 3. Open pipe: bind endpoint descriptor */
    ret = usbh_pipe_open(stream->pipe, &as->std_ep_desc);
    if (ret != 0)
    {
        usbh_pipe_free(stream->pipe);
        stream->pipe = NULL;
        usbh_audio_stream_start_fail(stream, ret);
        USB_PRINT_ERROR1("usbh_audio_stream_pipe_open_and_start: pipe open failed %d", ret);
        return ret;
    }

    /* 4. Get ISO URB from pipe */
    stream->iso_urb = usbh_pipe_iso_urb_get(stream->pipe);
    if (!stream->iso_urb)
    {
        usbh_pipe_free(stream->pipe);
        stream->pipe = NULL;
        usbh_audio_stream_start_fail(stream, -ENOMEM);
        USB_PRINT_ERROR0("usbh_audio_stream_pipe_open_and_start: ISO URB get failed");
        return -ENOMEM;
    }

    /* 5. Configure URB (chnl_handle set by usbh_pipe_iso_start internally) */
    stream->iso_urb->data_per_frame  = data_per_frame;
    stream->iso_urb->buf_proc_intrvl = stream->buf_proc_intrvl;
    stream->iso_urb->pkt_cnt         = (uint8_t)stream->buf_proc_intrvl;
    stream->iso_urb->complete        = usbh_audio_iso_complete;
    stream->iso_urb->priv            = stream;

    /* 5a. Allocate per-packet info arrays (owned here; freed by
     *     usbh_audio_stream_iso_pkt_free before usbh_pipe_free) */
    {
        uint8_t  pkt_cnt       = stream->iso_urb->pkt_cnt;
        uint32_t pkt_info_size = sizeof(T_HAL_USBH_ISO_PKT_INFO) * pkt_cnt;

        stream->iso_urb->iso_pkt0 = (T_HAL_USBH_ISO_PKT_INFO *)common_ram_alloc(pkt_info_size);
        stream->iso_urb->iso_pkt1 = (T_HAL_USBH_ISO_PKT_INFO *)common_ram_alloc(pkt_info_size);
        if (!stream->iso_urb->iso_pkt0 || !stream->iso_urb->iso_pkt1)
        {
            usbh_audio_stream_iso_pkt_free(stream);
            usbh_pipe_free(stream->pipe);
            stream->pipe    = NULL;
            stream->iso_urb = NULL;
            usbh_audio_stream_start_fail(stream, -ENOMEM);
            USB_PRINT_ERROR1("usbh_audio_stream_pipe_open_and_start: pkt_info alloc failed (cnt %d)",
                             pkt_cnt);
            return -ENOMEM;
        }
        /* IN: fixed max-size slots so a device sending ceil(samples) frames
         *     (e.g. 45 at 44.1k) never overruns its RX slot.
         * OUT: contiguous floor-size init; usbh_audio_iso_complete recomputes
         *      real per-packet lengths from the Q16.16 accumulator each buffer. */
        uint32_t init_slot = (dir == USBH_AUDIO_DIR_OUT) ? data_per_frame : slot_bytes;
        for (uint8_t i = 0; i < pkt_cnt; i++)
        {
            stream->iso_urb->iso_pkt0[i].offset = i * init_slot;
            stream->iso_urb->iso_pkt0[i].length = init_slot;
            stream->iso_urb->iso_pkt1[i].offset = i * init_slot;
            stream->iso_urb->iso_pkt1[i].length = init_slot;
        }
    }

    /* 6. For OUT direction, zero-fill both buffers (silence) as initial data */
    if (dir == USBH_AUDIO_DIR_OUT)
    {
        memset(stream->iso_urb->buf0, 0, buf_size);
        memset(stream->iso_urb->buf1, 0, buf_size);
    }

    /* 7. Start ISO transfer */
    ret = usbh_pipe_iso_start(stream->pipe, stream->iso_urb);
    if (ret != 0)
    {
        usbh_audio_stream_iso_pkt_free(stream);
        usbh_pipe_free(stream->pipe);
        stream->pipe = NULL;
        stream->iso_urb = NULL;
        usbh_audio_stream_start_fail(stream, ret);
        USB_PRINT_ERROR1("usbh_audio_stream_pipe_open_and_start: ISO start failed %d", ret);
        return ret;
    }

    stream->active = true;
    stream->start_pending = false;

    /* 8. OUT playback: if the alt-setting exposes an async feedback IN
     *    endpoint, open it now so the device can steer our send rate.
     *    Best-effort -- failure leaves the stream at the nominal rate. */
    if (dir == USBH_AUDIO_DIR_OUT && as->has_feedback)
    {
        usbh_audio_fb_pipe_open(stream);
    }

    if (g_usbh_audio->evt_cb)
    {
        T_USBH_AUDIO_EVT_PARAM p;
        memset(&p, 0, sizeof(p));
        p.status = 0; p.dir = dir;
        g_usbh_audio->evt_cb(USBH_AUDIO_EVT_STREAM_START, &p,
                             g_usbh_audio->evt_priv);
    }
    USB_PRINT_INFO5("usbh_audio_stream_pipe_open_and_start: dir=%d if=%d alt=%d "
                    "data_per_frame=%d feedback=%d",
                    dir, as->if_num, as->alt_setting, data_per_frame,
                    stream->fb_active);
    return 0;
}


/*
 * Submit a UAC2 CLOCK_SOURCE CUR SET for the selected sample frequency.
 * complete is called on xfer completion (async).
 * Caller must verify UAC2 and clock source existence before calling.
 */
static int usbh_audio_set_clk_freq(T_USBH_AUDIO_STREAM *stream,
                                   USB_HOST_XFER_CB complete)
{
    uint8_t clk_id;
    T_USBH_AUDIO_AC_INFO *ac;

    ac = usbh_audio_ac_by_if(g_usbh_audio, stream->as_info.ac_if_num);

    clk_id = usbh_audio_csource_for_terminal(ac, stream->as_info.terminal_link);

    {
        T_USB_HOST_XFER *xfer = &stream->set_if_xfer;
        uint32_t         freq = stream->sample_freq;
        int              ret;

        /* Pack frequency into the stream's private buffer (4-byte LE).  Not the
         * shared ctrl_data: a concurrent volume/mute op must not clobber it. */
        stream->freq_data[0] = (uint8_t)(freq);
        stream->freq_data[1] = (uint8_t)(freq >> 8);
        stream->freq_data[2] = (uint8_t)(freq >> 16);
        stream->freq_data[3] = (uint8_t)(freq >> 24);

        memset(xfer, 0, sizeof(*xfer));
        xfer->type                = T_USB_HOST_XFER_TYPE_CTRL;
        xfer->setup.bmRequestType = USB_DIR_OUT | USB_TYPE_CLASS | USB_RECIP_INTERFACE;
        xfer->setup.bRequest      = UAC2_CUR;
        xfer->setup.wValue        = (uint16_t)(UAC2_CS_SAM_FREQ_CONTROL << 8);
        xfer->setup.wIndex        = (uint16_t)((uint16_t)clk_id << 8) |
                                    ac->if_num;
        xfer->setup.wLength       = 4;
        xfer->data                = stream->freq_data;
        xfer->len                 = 4;
        xfer->trace               = (char *)__func__;
        xfer->complete            = complete;
        xfer->priv                = stream;

        USB_PRINT_INFO3("usbh_audio_set_clk_freq: clk_id=%d freq=%d if_num=%d",
                        clk_id, freq, ac->if_num);
        ret = usbh_pipe_ctrl_xfer_submit(xfer, 0xFFFFFFFF);
        if (ret != 0)
        {
            usbh_audio_stream_start_fail(stream, ret);
        }
        return ret;
    }
}

static int32_t usbh_audio_set_iface_start_complete(T_USB_HOST_XFER *xfer)
{
    T_USBH_AUDIO_STREAM *stream = (T_USBH_AUDIO_STREAM *)xfer->priv;

    USB_PRINT_INFO2("usbh_audio_set_iface_start_complete: status=%d stream=0x%x",
                    xfer->status, stream);

    /* Device unplugged mid-chain: unmount zeroed the stream (start_pending=0).
     * Abort without firing events or opening pipes on stale/zeroed as_info. */
    if (!stream->start_pending)
    {
        return 0;
    }

    if (xfer->status != USB_HOST_XFER_STATUS_OK)
    {
        USB_PRINT_ERROR1("usbh_audio_driver_stream_start: SET_INTERFACE failed status=%d",
                         xfer->status);
        usbh_audio_stream_start_fail(stream, -EIO);
        return -EIO;
    }

    return usbh_audio_stream_pipe_open_and_start(stream);
}

static int32_t usbh_audio_clk_freq_start_complete(T_USB_HOST_XFER *xfer)
{
    T_USBH_AUDIO_STREAM *stream = (T_USBH_AUDIO_STREAM *)xfer->priv;
    T_USBH_AUDIO_AS_INFO *as   = &stream->as_info;

    USB_PRINT_INFO2("usbh_audio_clk_freq_start_complete: status=%d stream=0x%x",
                    xfer->status, stream);

    /* Device unplugged mid-chain: unmount zeroed the stream (start_pending=0). */
    if (!stream->start_pending)
    {
        return 0;
    }

    if (xfer->status != USB_HOST_XFER_STATUS_OK)
    {
        USB_PRINT_WARN1("usbh_audio_clk_freq_start_complete: "
                        "SET CUR SAM_FREQ failed status=%d, continuing",
                        xfer->status);
    }

    USB_PRINT_INFO2("usbh_audio_clk_freq_start_complete: set if=%d alt=%d",
                    as->if_num, as->alt_setting);
    return usbh_audio_stream_set_iface(stream, as->if_num, as->alt_setting,
                                       usbh_audio_set_iface_start_complete,
                                       stream);
}

/*
 * Submit a UAC1 SET CUR SAMPLING_FREQ_CONTROL to the streaming endpoint.
 * Called after SET_INTERFACE to explicitly set the selected sample
 * frequency on devices that declare one or more discrete rates.
 *
 * In Audio 1.0 the sampling frequency is an *endpoint* control (spec
 * 5.2.3.2), so the request is addressed to the ISO data endpoint
 * (RECIP_ENDPOINT / wIndex = bEndpointAddress), not to the AS interface.
 */
static int usbh_audio_uac1_set_freq(T_USBH_AUDIO_STREAM *stream,
                                    USB_HOST_XFER_CB complete)
{
    T_USB_HOST_XFER *xfer   = &stream->set_if_xfer;
    uint32_t         freq   = stream->sample_freq;
    uint8_t          ep_addr = stream->as_info.std_ep_desc.bEndpointAddress;
    int              ret;

    /* Pack frequency into the stream's private buffer (3-byte LE for UAC1).
     * Not the shared ctrl_data: a concurrent volume/mute op must not clobber it. */
    stream->freq_data[0] = (uint8_t)(freq);
    stream->freq_data[1] = (uint8_t)(freq >> 8);
    stream->freq_data[2] = (uint8_t)(freq >> 16);

    memset(xfer, 0, sizeof(*xfer));
    xfer->type                = T_USB_HOST_XFER_TYPE_CTRL;
    xfer->setup.bmRequestType = USB_DIR_OUT | USB_TYPE_CLASS | USB_RECIP_ENDPOINT;
    xfer->setup.bRequest      = UAC1_SET_CUR;
    xfer->setup.wValue        = (uint16_t)(UAC1_EP_SAMPLING_FREQ_CONTROL << 8);
    xfer->setup.wIndex        = ep_addr;
    xfer->setup.wLength       = 3;
    xfer->data                = stream->freq_data;
    xfer->len                 = 3;
    xfer->trace               = (char *)__func__;
    xfer->complete            = complete;
    xfer->priv                = stream;

    USB_PRINT_INFO2("usbh_audio_uac1_set_freq: ep=0x%x freq=%d",
                    ep_addr, freq);
    ret = usbh_pipe_ctrl_xfer_submit(xfer, 0xFFFFFFFF);
    if (ret != 0)
    {
        usbh_audio_stream_start_fail(stream, ret);
    }
    return ret;
}

static int32_t usbh_audio_uac1_freq_set_complete(T_USB_HOST_XFER *xfer)
{
    T_USBH_AUDIO_STREAM *stream = (T_USBH_AUDIO_STREAM *)xfer->priv;

    USB_PRINT_INFO2("usbh_audio_uac1_freq_set_complete: status=%d stream=0x%x",
                    xfer->status, stream);

    /* Device unplugged mid-chain: unmount zeroed the stream (start_pending=0). */
    if (!stream->start_pending)
    {
        return 0;
    }

    if (xfer->status != USB_HOST_XFER_STATUS_OK)
    {
        USB_PRINT_WARN1("usbh_audio_uac1_freq_set_complete: "
                        "SET CUR SAM_FREQ failed status=%d, continuing",
                        xfer->status);
    }

    return usbh_audio_stream_pipe_open_and_start(stream);
}

static int32_t usbh_audio_uac1_set_iface_start_complete(T_USB_HOST_XFER *xfer)
{
    T_USBH_AUDIO_STREAM *stream = (T_USBH_AUDIO_STREAM *)xfer->priv;

    USB_PRINT_INFO2("usbh_audio_uac1_set_iface_start_complete: status=%d stream=0x%x",
                    xfer->status, stream);

    /* Device unplugged mid-chain: unmount zeroed the stream (start_pending=0). */
    if (!stream->start_pending)
    {
        return 0;
    }

    if (xfer->status != USB_HOST_XFER_STATUS_OK)
    {
        USB_PRINT_ERROR1("usbh_audio_driver_stream_start: SET_INTERFACE failed status=%d",
                         xfer->status);
        usbh_audio_stream_start_fail(stream, -EIO);
        return -EIO;
    }

    return usbh_audio_uac1_set_freq(stream, usbh_audio_uac1_freq_set_complete);
}

/* Shared start tail: SET_INTERFACE to the streaming alt, then open the ISO
 * pipe.  Used by both versions when no explicit rate setup is (or can be) done. */
static int usbh_audio_stream_start_plain(T_USBH_AUDIO_STREAM *stream)
{
    T_USBH_AUDIO_AS_INFO *as = &stream->as_info;

    USB_PRINT_INFO2("usbh_audio_stream_start_plain: if=%d alt=%d",
                    as->if_num, as->alt_setting);
    return usbh_audio_stream_set_iface(stream, as->if_num, as->alt_setting,
                                       usbh_audio_set_iface_start_complete,
                                       stream);
}

/* UAC2 start: set the clock-source frequency (CUR) first when a linked clock
 * exists, else fall back to a plain SET_INTERFACE. */
static int usbh_audio_uac2_stream_start(T_USBH_AUDIO_STREAM *stream)
{
    T_USBH_AUDIO_AS_INFO *as = &stream->as_info;
    T_USBH_AUDIO_AC_INFO *ac = usbh_audio_ac_by_if(g_usbh_audio, as->ac_if_num);
    uint8_t clk_id = usbh_audio_csource_for_terminal(ac, as->terminal_link);

    if (usbh_audio_clk_find(ac, clk_id) != NULL)
    {
        USB_PRINT_INFO3("usbh_audio_uac2_stream_start: if=%d alt=%d clk=%d",
                        as->if_num, as->alt_setting, clk_id);
        return usbh_audio_set_clk_freq(stream,
                                       usbh_audio_clk_freq_start_complete);
    }
    return usbh_audio_stream_start_plain(stream);
}

/* UAC1 start: SET_INTERFACE then SET CUR sampling frequency when the device
 * declares discrete rates, else a plain SET_INTERFACE. */
static int usbh_audio_uac1_stream_start(T_USBH_AUDIO_STREAM *stream)
{
    T_USBH_AUDIO_AS_INFO *as = &stream->as_info;

    if (as->nr_freqs > 0)
    {
        USB_PRINT_INFO3("usbh_audio_uac1_stream_start: if=%d alt=%d nr_freqs=%d",
                        as->if_num, as->alt_setting, as->nr_freqs);
        return usbh_audio_stream_set_iface(stream, as->if_num, as->alt_setting,
                                           usbh_audio_uac1_set_iface_start_complete,
                                           stream);
    }
    return usbh_audio_stream_start_plain(stream);
}

static int usbh_audio_stream_start_internal(T_USBH_AUDIO_STREAM *stream,
                                            uint8_t dir)
{
    (void)dir;

    /* stream->ops was bound to the owning AC when the format was matched. */
    if (stream->ops)
    {
        return stream->ops->stream_start(stream);
    }
    return usbh_audio_stream_start_plain(stream);
}

static int32_t usbh_audio_set_iface_stop_complete(T_USB_HOST_XFER *xfer)
{
    T_USBH_AUDIO_STREAM *stream = (T_USBH_AUDIO_STREAM *)xfer->priv;

    stream->active = false;
    stream->start_pending = false;

    if (g_usbh_audio->evt_cb)
    {
        T_USBH_AUDIO_EVT_PARAM param;
        memset(&param, 0, sizeof(param));
        param.status = (xfer->status == USB_HOST_XFER_STATUS_OK) ? 0 : -EIO;
        param.dir    = stream->as_info.dir;
        g_usbh_audio->evt_cb(USBH_AUDIO_EVT_STREAM_STOP, &param,
                             g_usbh_audio->evt_priv);
    }
    return 0;
}

static int usbh_audio_stream_stop_internal(T_USBH_AUDIO_STREAM *stream)
{
    if (!stream->active)
    {
        /* Idempotent: fire STOP_COMPLETE(0) immediately */
        if (g_usbh_audio->evt_cb)
        {
            T_USBH_AUDIO_EVT_PARAM param;
            memset(&param, 0, sizeof(param));
            param.status = 0;
            param.dir    = stream->as_info.dir;
            g_usbh_audio->evt_cb(USBH_AUDIO_EVT_STREAM_STOP, &param,
                                 g_usbh_audio->evt_priv);
        }
        return 0;
    }

    if (stream->start_pending)
    {
        return -EBUSY;
    }

    /* 0. Stop the feedback pipe first (before the data pipe it steers). */
    usbh_audio_fb_pipe_close(stream);

    /* 1. Stop ISO transfer (synchronous) */
    if (stream->pipe && stream->iso_urb)
    {
        usbh_pipe_iso_stop(stream->pipe, stream->iso_urb);
    }

    /* 2. Free the per-packet arrays (owned here), then the core pipe (which
     *    releases the iso_urb container). Order matters: iso_pkt lives inside
     *    iso_urb, so it must be freed before usbh_pipe_free. */
    if (stream->pipe)
    {
        usbh_audio_stream_iso_pkt_free(stream);
        usbh_pipe_free(stream->pipe);
        stream->pipe    = NULL;
        stream->iso_urb = NULL;
    }

    /* 3. SET_INTERFACE back to alt 0 (zero bandwidth, async).
     *    active cleared in usbh_audio_set_iface_stop_complete. */
    return usbh_audio_stream_set_iface(stream, stream->as_info.if_num, 0,
                                       usbh_audio_set_iface_stop_complete,
                                       stream);
}

int usbh_audio_driver_stream_start(uint8_t dir, T_USBH_AUDIO_FORMAT *fmt,
                                   uint32_t buf_proc_intrvl,
                                   USBH_AUDIO_STREAM_CB cb, void *priv)
{
    T_USBH_AUDIO_STREAM  *stream;
    T_USBH_AUDIO_AS_INFO *match = NULL;
    uint8_t i;
    int ret;

    if (!g_usbh_audio || !fmt || dir > USBH_AUDIO_DIR_IN)
    {
        return -EINVAL;
    }

    stream = &g_usbh_audio->stream[dir];
    if (stream->active)
    {
        return -EBUSY;
    }

    for (i = 0; i < g_usbh_audio->nr_as[dir]; i++)
    {
        uint8_t j;
        T_USBH_AUDIO_AS_INFO *as = &g_usbh_audio->as[dir][i];
        if (as->nr_channels    != fmt->nr_channels    ||
            as->subframe_size  != fmt->subframe_size  ||
            as->bit_resolution != fmt->bit_resolution)
        {
            continue;
        }
        /* Check all frequencies in this AS entry (UAC2 may have many) */
        for (j = 0; j < as->nr_freqs; j++)
        {
            if (as->freqs[j] == fmt->sample_freq)
            {
                match = as;
                break;
            }
        }
        if (match)
        {
            break;
        }
    }
    if (!match)
    {
        return -ENOENT;
    }

    stream->as_info         = *match;
    stream->buf_proc_intrvl = buf_proc_intrvl;
    stream->sample_freq     = fmt->sample_freq;
    stream->cb              = cb;
    stream->priv            = priv;

    /* Bind the owning AC's version ops so the async start chain never has to
     * look the AC up again (NULL AC -> plain start via stream_start_internal). */
    {
        T_USBH_AUDIO_AC_INFO *ac =
            usbh_audio_ac_by_if(g_usbh_audio, match->ac_if_num);
        stream->ops = ac ? ac->ops : NULL;
    }

    /* Reserve the stream up-front so a second start on the same direction
     * (e.g. a duplicate mount/dispatch) gets -EBUSY before the async
     * SET_INTERFACE chain even begins.  The async failure paths
     * (set_iface_start_complete / set_clk_freq / pipe_open_and_start) and the
     * synchronous submit failure below all roll this back. */
    stream->active        = true;
    stream->start_pending = true;

    ret = usbh_audio_stream_start_internal(stream, dir);
    if (ret != 0)
    {
        stream->active        = false;
        stream->start_pending = false;
    }
    return ret;
}

int usbh_audio_driver_stream_stop(uint8_t dir)
{
    if (!g_usbh_audio || dir > USBH_AUDIO_DIR_IN)
    {
        return -EINVAL;
    }
    return usbh_audio_stream_stop_internal(&g_usbh_audio->stream[dir]);
}

/* Class driver callbacks */

static int32_t usbh_audio_driver_mount(T_USB_HOST_CLASS_DRIVER *driver,
                                       void *param)
{
    T_USB_INTERFACE_DESC *if_desc  = (T_USB_INTERFACE_DESC *)param;
    T_USBH_AUDIO         *audio   = (T_USBH_AUDIO *)driver->priv;
    T_USBH_AUDIO_AC_INFO *ac;
    uint8_t              *ptr;
    uint8_t              *limit;
    uint8_t              *ac_hdr_ptr = NULL;
    uint8_t i;
    int ret = 0;

    audio->dev_spd = usbh_dev_speed_get();

    /* mount() fires once per AudioControl interface.  Clear the per-connection
     * shared region only on the first AC of this connection; subsequent AC
     * interfaces accumulate into ac[nr_ac] so speaker and mic coexist. */
    if (audio->nr_ac == 0)
    {
        memset(audio->nr_as, 0, sizeof(audio->nr_as));
        memset(audio->as, 0, sizeof(audio->as));
        memset(audio->stream, 0, sizeof(audio->stream));
    }

    if (audio->nr_ac >= USBH_AUDIO_MAX_AC)
    {
        USB_PRINT_WARN2("usbh_audio_driver_mount: too many AC interfaces (>%d), ignoring if=%d",
                        USBH_AUDIO_MAX_AC, if_desc->bInterfaceNumber);
        return 0;
    }

    ac = &audio->ac[audio->nr_ac];
    memset(ac, 0, sizeof(*ac));
    ac->if_num = if_desc->bInterfaceNumber;

    /* UAC version: bInterfaceProtocol 0x20 = UAC2, else UAC1 */
    ac->uac_ver = (if_desc->bInterfaceProtocol == IP_VERSION_02_00) ? 2 : 1;
    /* Bind version-specific ops once; hot paths dispatch through ac->ops. */
    ac->ops     = (ac->uac_ver == 2) ? &uac2_ops : &uac1_ops;

    ptr   = (uint8_t *)if_desc;
    limit = ptr + USBH_AUDIO_DESC_WALK_MAX;

    /* Advance past the standard AC interface descriptor */
    ptr = DESC_NEXT(ptr);

    /* Find the AC HEADER (first CS_INTERFACE with subtype HEADER=0x01) */
    while (ptr < limit && ptr[0] > 0)
    {
        if (DESC_TYPE(ptr) == UAC1_DT_CS_INTERFACE &&
            DESC_SUBTYPE(ptr) == UAC1_HEADER)
        {
            ac_hdr_ptr = ptr;
            break;
        }
        if (DESC_TYPE(ptr) == USB_DESC_TYPE_INTERFACE)
        {
            break;
        }
        ptr = DESC_NEXT(ptr);
    }

    if (!ac_hdr_ptr)
    {
        USB_PRINT_ERROR0("usbh_audio_driver_mount: AC HEADER not found");
        return -ENODATA;
    }

    if (ac->uac_ver == 2)
    {
        /* UAC2: AC header has wTotalLength covering all CS descriptors.
         * Advance ptr past the HEADER descriptor itself to start CS entity walk. */
        ptr = DESC_NEXT(ac_hdr_ptr);
        ptr = usbh_audio_ac_cs_parse_v2(ac, ptr, limit);

        /* AS parse and evt dispatch are deferred until all clock RANGE queries
         * complete, because usbh_audio_as_alt_parse_v2 needs clk->nr_freqs > 0
         * to register an AS interface.  Save the descriptor window (per-AC) and
         * submit the queries; the last complete callback triggers the deferred
         * work for this AC.  Count this AC as present before submitting so the
         * deferred completion can resolve it via nr_ac. */
        ac->as_desc_ptr   = ptr;
        ac->as_desc_limit = limit;
        audio->nr_ac++;

        USB_PRINT_INFO3("usbh_audio_driver_mount: UAC2 AC if=%d FU=%d CLK=%d",
                        ac->if_num, ac->nr_fu, ac->nr_clk);

        if (ac->nr_clk > 0)
        {
            ac->clk_query_pending = ac->nr_clk;
            for (i = 0; i < ac->nr_clk; i++)
            {
                usbh_audio_clk_freq_query(ac, i);
            }
            /* dispatch happens in usbh_audio_clk_freq_query_complete */
        }
        else
        {
            /* No clock entities -- parse AS interfaces and dispatch now. */
            usbh_audio_as_interfaces_parse_v2(audio, ac, ptr, limit);
            ac->as_desc_ptr = NULL;
            usbh_audio_dispatch_device(audio, ac);
        }
    }
    else
    {
        /* UAC1: synchronous descriptor walk; dispatch immediately. */
        ptr = usbh_audio_ac_cs_parse(ac, ac_hdr_ptr, limit);
        audio->nr_ac++;
        usbh_audio_as_interfaces_parse(audio, ac->if_num, ac_hdr_ptr, ptr, limit);

        USB_PRINT_INFO5("usbh_audio_driver_mount: UAC%d AC if=%d dir=0x%x "
                        "FU=%d AS_OUT=%d",
                        ac->uac_ver, ac->if_num, ac->dir_mask,
                        ac->nr_fu,
                        audio->nr_as[USBH_AUDIO_DIR_OUT]);

        usbh_audio_dispatch_device(audio, ac);
    }

    return ret;
}

static int32_t usbh_audio_driver_unmount(T_USB_HOST_CLASS_DRIVER *driver,
                                         void *param)
{
    T_USBH_AUDIO *audio = (T_USBH_AUDIO *)driver->priv;

    /* Synchronous cleanup -- device is going away, do not rely on async
     * SET_INTERFACE complete callbacks. */
    for (uint8_t d = 0; d <= USBH_AUDIO_DIR_IN; d++)
    {
        T_USBH_AUDIO_STREAM *s = &audio->stream[d];
        /* Feedback pipe first, then the data pipe it steers. */
        usbh_audio_fb_pipe_close(s);
        if (s->pipe && s->iso_urb)
        {
            usbh_pipe_iso_stop(s->pipe, s->iso_urb);
        }
        if (s->pipe)
        {
            usbh_audio_stream_iso_pkt_free(s);
            usbh_pipe_free(s->pipe);
        }
        s->pipe    = NULL;
        s->iso_urb = NULL;
        s->active  = false;
        s->start_pending = false;
    }

    memset(audio->ac, 0, sizeof(audio->ac));
    audio->nr_ac = 0;
    memset(audio->nr_as, 0, sizeof(audio->nr_as));
    memset(audio->as, 0, sizeof(audio->as));
    memset(audio->stream, 0, sizeof(audio->stream));

    /* Drop any in-flight / queued control operations for the gone device. */
    audio->ctrl_busy    = false;
    audio->ctrl_q_head  = 0;
    audio->ctrl_q_tail  = 0;
    audio->ctrl_q_count = 0;
    memset(&audio->ctrl_ctx, 0, sizeof(audio->ctrl_ctx));
    /* Do NOT clear evt_cb / evt_priv here: the event callback is an
     * application-level subscription that must survive device unplug/replug.
     * Clearing it on unmount would silently drop all audio events after the
     * next re-attach unless the app re-registers on every mount. */

    USB_PRINT_INFO0("usbh_audio_driver_unmount: done");
    return 0;
}

static T_USB_HOST_CLASS_DRIVER g_usbh_audio_driver =
{
    .class    = UAC1_CLASS_CODE_AUDIO,
    .subclass = UAC1_SUBCLASS_AUDIOCONTROL,
    .mount    = usbh_audio_driver_mount,
    .unmount  = usbh_audio_driver_unmount,
    .suspend  = NULL,
    .resume   = NULL,
    .priv     = NULL,
};

int usbh_audio_driver_init(void)
{
    g_usbh_audio = (T_USBH_AUDIO *)common_ram_alloc(sizeof(T_USBH_AUDIO));
    if (!g_usbh_audio)
    {
        USB_PRINT_ERROR0("usbh_audio_driver_init: alloc failed");
        return -ENOMEM;
    }
    memset(g_usbh_audio, 0, sizeof(T_USBH_AUDIO));

    g_usbh_audio_driver.priv = g_usbh_audio;
    usbh_class_driver_register(&g_usbh_audio_driver);

    USB_PRINT_INFO1("usbh_audio_driver_init: ctx=0x%x", g_usbh_audio);
    return 0;
}
