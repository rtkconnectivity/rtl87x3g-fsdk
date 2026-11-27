#ifndef USB_REG_H
#define USB_REG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "rtl876x.h"
#include "core_cm4.h"
//#include "rtl876x_usb.h"
#include "dwc_otg_regs.h"


/******** Configs ********/
#define USE_MPS64_IN_HS         0
#define USB_ACTIVE_EP_NUM       2   // include ep0


#define USE_TXFIFO_RESIZING     1
#define USE_DBG_DIRECT          0

#define SD_BUF_SIZE             8   // n * 512 B 
#define USB_TASK_STACK_SIZE     (1024 * 1)

#define USB_TASK_PRIORITY       1

#define SLAVE_MODE              1   // bugs exist. not suppoet packet larger than 128 bytes
#define BUFFER_DMA_MODE         2   // not implemented yet
#define SCATTER_GATHER_DMA_MODE 3   // support
#define USB_DMA_MODE            SCATTER_GATHER_DMA_MODE

#define USB_RAM_TYPE            OS_MEM_TYPE_SHARING

#define USB_EP_NUM              5   // include ep0

// unit: DWORD / 32-bit word
// total: 0x850 (2128) (as shown in GHWCFG3[31:16])
#define USB_RXFIFO_DEPTH        (1024 + 512)    // max: 0x880 
#define USB_TXFIFO0_DEPTH       32  // max: 0x20
#define USB_TXFIFO1_DEPTH       512 // max: 0x200
#define USB_TXFIFO2_DEPTH       0   // max: 0x100
#define USB_TXFIFO3_DEPTH       0   // max: 0x200
#define USB_TXFIFO4_DEPTH       0   // max: 0x60
#define USB_TXFIFO5_DEPTH       0   // max: 0x80



/******** Registers ********/
typedef struct
{
    /********* dwc_otg_core_global_regs ********/

    /** OTG Control and Status Register.  <i>Offset: 000h</i> */
    volatile uint32_t GOTGCTL;
    /** OTG Interrupt Register.  <i>Offset: 004h</i> */
    volatile uint32_t GOTGINT;
    /**Core AHB Configuration Register.  <i>Offset: 008h</i> */
    volatile uint32_t GAHBCFG;

#define DWC_GLBINTRMASK     0x0001
#define DWC_DMAENABLE       0x0020
#define DWC_NPTXEMPTYLVL_EMPTY  0x0080
#define DWC_NPTXEMPTYLVL_HALFEMPTY  0x0000
#define DWC_PTXEMPTYLVL_EMPTY   0x0100
#define DWC_PTXEMPTYLVL_HALFEMPTY   0x0000

    /**Core USB Configuration Register.  <i>Offset: 00Ch</i> */
    volatile uint32_t GUSBCFG;
    /**Core Reset Register.  <i>Offset: 010h</i> */
    volatile uint32_t GRSTCTL;
    /**Core Interrupt Register.  <i>Offset: 014h</i> */
    volatile uint32_t GINTSTS;
    /**Core Interrupt Mask Register.  <i>Offset: 018h</i> */
    volatile uint32_t GINTMSK;
    /**Receive Status Queue Read Register (Read Only).  <i>Offset: 01Ch</i> */
    volatile uint32_t GRXSTSR;
    /**Receive Status Queue Read & POP Register (Read Only).  <i>Offset: 020h</i>*/
    volatile uint32_t GRXSTSP;
    /**Receive FIFO Size Register.  <i>Offset: 024h</i> */
    volatile uint32_t GRXFSIZ;
    /**Non Periodic Transmit FIFO Size Register.  <i>Offset: 028h</i> */
    volatile uint32_t GNPTXFSIZ;
    /**Non Periodic Transmit FIFO/Queue Status Register (Read
     * Only). <i>Offset: 02Ch</i> */
    volatile uint32_t GNPTXSTS;
    /**I2C Access Register.  <i>Offset: 030h</i> */
    volatile uint32_t GI2CCTL;
    /**PHY Vendor Control Register.  <i>Offset: 034h</i> */
    volatile uint32_t GPVNDCTL;
    /**General Purpose Input/Output Register.  <i>Offset: 038h</i> */
    volatile uint32_t GGPIO;
    /**User ID Register.  <i>Offset: 03Ch</i> */
    volatile uint32_t GUID;
    /**Synopsys ID Register (Read Only).  <i>Offset: 040h</i> */
    volatile uint32_t GSNPSID;
    /**User HW Config1 Register (Read Only).  <i>Offset: 044h</i> */
    volatile uint32_t GHWCFG1;
    /**User HW Config2 Register (Read Only).  <i>Offset: 048h</i> */
    volatile uint32_t GHWCFG2;
#define DWC_SLAVE_ONLY_ARCH 0
#define DWC_EXT_DMA_ARCH 1
#define DWC_INT_DMA_ARCH 2

#define DWC_MODE_HNP_SRP_CAPABLE    0
#define DWC_MODE_SRP_ONLY_CAPABLE   1
#define DWC_MODE_NO_HNP_SRP_CAPABLE     2
#define DWC_MODE_SRP_CAPABLE_DEVICE     3
#define DWC_MODE_NO_SRP_CAPABLE_DEVICE  4
#define DWC_MODE_SRP_CAPABLE_HOST   5
#define DWC_MODE_NO_SRP_CAPABLE_HOST    6

    /**User HW Config3 Register (Read Only).  <i>Offset: 04Ch</i> */
    volatile uint32_t GHWCFG3;
    /**User HW Config4 Register (Read Only).  <i>Offset: 050h</i>*/
    volatile uint32_t GHWCFG4;
    /** Core LPM Configuration register <i>Offset: 054h</i>*/
    volatile uint32_t GLPMCFG;
    /** Global PowerDn Register <i>Offset: 058h</i> */
    volatile uint32_t GPWRDN;
    /** Global DFIFO SW Config Register  <i>Offset: 05Ch</i> */
    volatile uint32_t GDFIFOCFG;
    /** ADP Control Register  <i>Offset: 060h</i> */
    volatile uint32_t ADPCTL;
    /** Reserved  <i>Offset: 064h-0FFh</i> */
    volatile uint32_t RESERVED64[39];
    /** Host Periodic Transmit FIFO Size Register. <i>Offset: 100h</i> */
    volatile uint32_t HPTXFSIZ;
    /** Device Periodic Transmit FIFO#n Register if dedicated fifos are disabled,
        otherwise Device Transmit FIFO#n Register.
     * <i>Offset: 104h + (FIFO_Number-1)*04h, 1 <= FIFO Number <= 15 (1<=n<=15).</i> */
    volatile uint32_t DIEPTXF[15];
    /** Reserved  <i>Offset: 140h-3FFh</i> */
    volatile uint32_t RESERVED140[(0x400 - 0x100) / 4 - 15 - 1];


    /********* dwc_otg_core_global_regs ********/

    /** Host Configuration Register.   <i>Offset: 400h</i> */
    volatile uint32_t HCFG;
    /** Host Frame Interval Register.   <i>Offset: 404h</i> */
    volatile uint32_t HFIR;
    /** Host Frame Number / Frame Remaining Register. <i>Offset: 408h</i> */
    volatile uint32_t HFNUM;
    /** Reserved.   <i>Offset: 40Ch</i> */
    uint32_t RESERVED40C;
    /** Host Periodic Transmit FIFO/ Queue Status Register. <i>Offset: 410h</i> */
    volatile uint32_t HPTXSTS;
    /** Host All Channels Interrupt Register. <i>Offset: 414h</i> */
    volatile uint32_t HAINT;
    /** Host All Channels Interrupt Mask Register. <i>Offset: 418h</i> */
    volatile uint32_t HAINTMSK;
    /** Host Frame List Base Address Register . <i>Offset: 41Ch</i> */
    volatile uint32_t HFLBADDR;
    /** Reserved  <i>Offset: 420h-43Fh</i> */
    volatile uint32_t RESERVED420[(0x440 - 0x420) / 4];
    /** Host Port Control and Status Register . <i>Offset: 440h</i> */
    volatile uint32_t HPRT;
    /** Reserved  <i>Offset: 444h-4FFh</i> */
    volatile uint32_t RESERVED444[(0x500 - 0x444) / 4];

    volatile struct
    {
        /** Host Channel 0 Characteristic Register. <i>Offset: 500h + (chan_num * 20h) + 00h</i> */
        volatile uint32_t HCCHAR;
        /** Host Channel 0 Split Control Register. <i>Offset: 500h + (chan_num * 20h) + 04h</i> */
        volatile uint32_t HCSPLT;
        /** Host Channel 0 Interrupt Register. <i>Offset: 500h + (chan_num * 20h) + 08h</i> */
        volatile uint32_t HCINT;
        /** Host Channel 0 Interrupt Mask Register. <i>Offset: 500h + (chan_num * 20h) + 0Ch</i> */
        volatile uint32_t HCINTMSK;
        /** Host Channel 0 Transfer Size Register. <i>Offset: 500h + (chan_num * 20h) + 10h</i> */
        volatile uint32_t HCTSIZ;
        /** Host Channel 0 DMA Address Register. <i>Offset: 500h + (chan_num * 20h) + 14h</i> */
        volatile uint32_t HCDMA;
        volatile uint32_t RESERVED;
        /** Host Channel 0 DMA Buffer Address Register. <i>Offset: 500h + (chan_num * 20h) + 1Ch</i> */
        volatile uint32_t HCDMAB;
    } HC[16];
    /** Reserved  <i>Offset: 700h-7FFh</i> */
    volatile uint32_t RESERVED700[(0x800 - 0x700) / 4];

    /********* dwc_otg_core_global_regs ********/

    /** Device Configuration Register. <i>Offset 800h</i> */
    volatile uint32_t DCFG;
    /** Device Control Register. <i>Offset: 804h</i> */
    volatile uint32_t DCTL;
    /** Device Status Register (Read Only). <i>Offset: 808h</i> */
    volatile uint32_t DSTS;
    /** Reserved. <i>Offset: 80Ch</i> */
    uint32_t UNUSED;
    /** Device IN Endpoint Common Interrupt Mask
     * Register. <i>Offset: 810h</i> */
    volatile uint32_t DIEPMSK;
    /** Device OUT Endpoint Common Interrupt Mask
     * Register. <i>Offset: 814h</i> */
    volatile uint32_t DOEPMSK;
    /** Device All Endpoints Interrupt Register.  <i>Offset: 818h</i> */
    volatile uint32_t DAINT;
    /** Device All Endpoints Interrupt Mask Register.  <i>Offset:
     * 81Ch</i> */
    volatile uint32_t DAINTMSK;
    /** Device IN Token Queue Read Register-1 (Read Only).
     * <i>Offset: 820h</i> */
    volatile uint32_t DTKNQR1;
    /** Device IN Token Queue Read Register-2 (Read Only).
     * <i>Offset: 824h</i> */
    volatile uint32_t DTKNQR2;
    /** Device VBUS  discharge Register.  <i>Offset: 828h</i> */
    volatile uint32_t DVBUSDIS;
    /** Device VBUS Pulse Register.  <i>Offset: 82Ch</i> */
    volatile uint32_t DVBUSPULSE;
    /** Device IN Token Queue Read Register-3 (Read Only). /
     *  Device Thresholding control register (Read/Write)
     * <i>Offset: 830h</i> */
    volatile uint32_t DTKNQR3_DTHRCTL;
    /** Device IN Token Queue Read Register-4 (Read Only). /
     *  Device IN EPs empty Inr. Mask Register (Read/Write)
     * <i>Offset: 834h</i> */
    volatile uint32_t DTKNQR4_FIFOEMPTYMSK;
    /** Device Each Endpoint Interrupt Register (Read Only). /
     * <i>Offset: 838h</i> */
    volatile uint32_t DEACHINT;
    /** Device Each Endpoint Interrupt mask Register (Read/Write). /
     * <i>Offset: 83Ch</i> */
    volatile uint32_t DEACHINTMSK;
    /** Device Each In Endpoint Interrupt mask Register (Read/Write). /
     * <i>Offset: 840h</i> */
    volatile uint32_t DIEPEACHINTMSK[16];
    /** Device Each Out Endpoint Interrupt mask Register (Read/Write). /
     * <i>Offset: 880h</i> */
    volatile uint32_t DOEPEACHINTMSK[16];
    /** Reserved  <i>Offset: 8C0h-8FFh</i> */
    volatile uint32_t RESERVED8C0[(0x900 - 0x8C0) / 4];

    volatile struct
    {
        /** Device IN Endpoint Control Register. <i>Offset:900h +
         * (ep_num * 20h) + 00h</i> */
        volatile uint32_t DIEPCTL;
        /** Reserved. <i>Offset:900h + (ep_num * 20h) + 04h</i> */
        uint32_t RESERVED04;
        /** Device IN Endpoint Interrupt Register. <i>Offset:900h +
         * (ep_num * 20h) + 08h</i> */
        volatile uint32_t DIEPINT;
        /** Reserved. <i>Offset:900h + (ep_num * 20h) + 0Ch</i> */
        uint32_t RESERVED0C;
        /** Device IN Endpoint Transfer Size
         * Register. <i>Offset:900h + (ep_num * 20h) + 10h</i> */
        volatile uint32_t DIEPTSIZ;
        /** Device IN Endpoint DMA Address Register. <i>Offset:900h +
         * (ep_num * 20h) + 14h</i> */
        volatile uint32_t DIEPDMA;
        /** Device IN Endpoint Transmit FIFO Status Register. <i>Offset:900h +
         * (ep_num * 20h) + 18h</i> */
        volatile uint32_t DTXFSTS;
        /** Device IN Endpoint DMA Buffer Register. <i>Offset:900h +
         * (ep_num * 20h) + 1Ch</i> */
        volatile uint32_t DIEPDMAB;
    } DIEP[16];

    volatile struct
    {
        /** Device OUT Endpoint Control Register. <i>Offset:B00h +
         * (ep_num * 20h) + 00h</i> */
        volatile uint32_t DOEPCTL;
        /** Reserved. <i>Offset:B00h + (ep_num * 20h) + 04h</i> */
        uint32_t RESERVED04;
        /** Device OUT Endpoint Interrupt Register. <i>Offset:B00h +
         * (ep_num * 20h) + 08h</i> */
        volatile uint32_t DOEPINT;
        /** Reserved. <i>Offset:B00h + (ep_num * 20h) + 0Ch</i> */
        uint32_t RESERVED0C;
        /** Device OUT Endpoint Transfer Size Register. <i>Offset:
         * B00h + (ep_num * 20h) + 10h</i> */
        volatile uint32_t DOEPTSIZ;
        /** Device OUT Endpoint DMA Address Register. <i>Offset:B00h
         * + (ep_num * 20h) + 14h</i> */
        volatile uint32_t DOEPDMA;
        /** Reserved. <i>Offset:B00h +   * (ep_num * 20h) + 18h</i> */
        uint32_t UNUSED;
        /** Device OUT Endpoint DMA Buffer Register. <i>Offset:B00h
         * + (ep_num * 20h) + 1Ch</i> */
        volatile uint32_t DOEPDMAB;
    } DOEP[16];

    /** Reserved  <i>Offset: D00h-DFFh</i> */
    volatile uint32_t RESERVEDD00[(0xE00 - 0xD00) / 4];

    /** Power and Clock Gating Control Register. <i>Offset: e00h</i> */
    volatile uint32_t PCGCCTL;
    /** Power and Clock Gating Control Register1 . <i>Offset: e04h</i> */
    volatile uint32_t PCGCCTL1;
} USB_TypeDef;

//#define USB_OTG_REG_BASE            0x400C0000UL
#define USB_REG_BASE USB_OTG_REG_BASE
#define USB ((USB_TypeDef *)USB_REG_BASE)

#define USB_RXFIFO (*(volatile uint32_t *)(USB_REG_BASE + 0x1000))
#define USB_TXFIFO(n) (*(volatile uint32_t *)(USB_REG_BASE + 0x1000 * ((n) + 1)))
#define USB_TXFIFO1 (*(volatile uint32_t *)(USB_REG_BASE + 0x2800))

#define check_offset(x) printf(#x ": %#zx\n", offsetof(USB_TypeDef, x))




#define USB_RXFIFO_ADDR 0
#define USB_TXFIFO0_ADDR (USB_RXFIFO_ADDR + USB_RXFIFO_DEPTH)
#define USB_TXFIFO1_ADDR (USB_TXFIFO0_ADDR + USB_TXFIFO0_DEPTH)
#define USB_TXFIFO2_ADDR (USB_TXFIFO1_ADDR + USB_TXFIFO1_DEPTH)
#define USB_TXFIFO3_ADDR (USB_TXFIFO2_ADDR + USB_TXFIFO2_DEPTH)
#define USB_TXFIFO4_ADDR (USB_TXFIFO3_ADDR + USB_TXFIFO3_DEPTH)
#define USB_TXFIFO5_ADDR (USB_TXFIFO4_ADDR + USB_TXFIFO4_DEPTH)

#define USB_EP0_MAX_IN_XFERSIZE     ((1UL << 7) - 1)  // 2^7 - 1 = 127
#define USB_EP0_MAX_IN_PKTCNT       ((1UL << 2) - 1)  // 3

#define USB_EPN_MAX_IN_XFERSIZE     ((1UL << 19) - 1)  // 2^19 - 1 = 524287
#define USB_EPN_MAX_IN_PKTCNT       ((1UL << 10) - 1)  // 1023

#define USB_EP0_MAX_OUT_XFERSIZE    ((1UL << 7) - 1)  // 2^7 - 1 = 127
#define USB_EP0_MAX_OUT_PKTCNT      ((1UL << 1) - 1)  // 1

#define USB_EPN_MAX_OUT_XFERSIZE     ((1UL << 19) - 1)  // 2^19 - 1 = 524287
#define USB_EPN_MAX_OUT_PKTCNT       ((1UL << 10) - 1)  // 1023

#define USB_GRSTCTL_AHBIDLE     BIT31
#define USB_GRSTCTL_CSFTRSTDONE BIT29   // unsupported
#define USB_GRSTCTL_CSFTRST     BIT0

#define USB_GINTSTS_OEPINT      BIT19
#define USB_GINTSTS_IEPINT      BIT18
#define USB_GINTSTS_ENUMDONE    BIT13
#define USB_GINTSTS_USBRST      BIT12
#define USB_GINTSTS_USBSUSP     BIT11
#define USB_GINTSTS_ERLYSUSP    BIT10
#define USB_GINTSTS_GOUTNAKEFF  BIT7
#define USB_GINTSTS_NPTXFEMP    BIT5
#define USB_GINTSTS_RXFLVL      BIT4
#define USB_GINTSTS_SOF         BIT3
//#define USB_GINTSTS_ BIT // Used as a template

#define USB_DAINT_OEP(n)        (BIT((n)+16))
#define USB_DAINT_IEP(n)        (BIT((n)))

#define USB_DOEPINT_BNAINTR     BIT9
#define USB_DOEPINT_STSPHSERCVD BIT5
#define USB_DOEPINT_SETUP       BIT3
#define USB_DOEPINT_AHBERR      BIT2
#define USB_DOEPINT_XFERCOMPL   BIT0

#define USB_DOEPINT_SGDMA_COMB  (USB_DOEPINT_STSPHSERCVD | USB_DOEPINT_SETUP | USB_DOEPINT_XFERCOMPL)
#define USB_DOEPINT_SGDMA_CASEA (USB_DOEPINT_XFERCOMPL)
#define USB_DOEPINT_SGDMA_CASEB (USB_DOEPINT_SETUP)
#define USB_DOEPINT_SGDMA_CASEC (USB_DOEPINT_SETUP | USB_DOEPINT_XFERCOMPL)
#define USB_DOEPINT_SGDMA_CASED (USB_DOEPINT_STSPHSERCVD)
#define USB_DOEPINT_SGDMA_CASEE (USB_DOEPINT_STSPHSERCVD | USB_DOEPINT_XFERCOMPL)

#define USB_DIEPINT_TXFEMP      BIT7
#define USB_DIEPINT_XFERCOMPL   BIT0

#define USB_DIEPCLT_EPENA       BIT31
#define USB_DIEPCLT_CNAK        BIT26
#define USB_DIEPCLT_NAKSTS      BIT17

#define USB_DOEPCLT_EPENA       BIT31
#define USB_DOEPCLT_CNAK        BIT26
#define USB_DOEPCLT_NAKSTS      BIT17

#define USB_DATA_PHASE_XFER_DIR_MASK BIT7





typedef struct
{
    union
    {
        struct
        {
            uint32_t TxBytes: 16; // A
            uint32_t Reserved0: 9;

            uint32_t InterruptOnComplete: 1; // A
            uint32_t ShortPacket: 1; // A
            uint32_t Last: 1; // A
            uint32_t TransmitState: 2;
            uint32_t BufferState: 2; // AC
        } NonIso;
        struct
        {
            uint32_t TxBytes: 12;
            uint32_t FrameNumber: 11;
            uint32_t PID: 2;

            uint32_t InterruptOnComplete: 1; // A
            uint32_t ShortPacket: 1; // A
            uint32_t Last: 1; // A
            uint32_t TransmitState: 2;
            uint32_t BufferState: 2; // AC
        } Iso;
    } Quad;
    uint32_t BufAddr;
} InDmaDesc_t;

typedef struct
{
    union
    {
        struct
        {
            uint32_t RxBytes: 16; // A
            uint32_t Reserved0: 7;
            uint32_t MTRF: 1;
            uint32_t SR: 1;

            uint32_t InterruptOnComplete: 1; // A
            uint32_t ShortPacket: 1; // A
            uint32_t Last: 1; // A
            uint32_t ReceiveState: 2;
            uint32_t BufferState: 2; // AC
        } NonIso;
        struct
        {
            uint32_t RxBytes: 11;
            uint32_t Reserved0: 1;
            uint32_t FrameNumber: 11;
            uint32_t PID: 2;

            uint32_t InterruptOnComplete: 1; // A
            uint32_t ShortPacket: 1; // A
            uint32_t Last: 1; // A
            uint32_t ReceiveState: 2;
            uint32_t BufferState: 2; // AC
        } Iso;
    } Quad;
    uint32_t BufAddr;
} OutDmaDesc_t;

#define QUAD_BS_HOST_READY  0x0
#define QUAD_BS_DMA_BUSY    0x1
#define QUAD_BS_DMA_DONE    0x2     // used to flag Tx desc avail
#define QUAD_BS_HOST_BUSY   0x3     // used to flag Rx desc avail, need to be manually set after handling Rx pkt

#define QUAD_RXSTS_SUCCESS  0x0
#define QUAD_RXSTS_BUFERR   0x3

#define QUAD_TXSTS_SUCCESS  0x0
#define QUAD_TXSTS_BUFFLUSH 0x1
#define QUAD_TXSTS_BUFERR   0x3


#ifdef __cplusplus
}
#endif
#endif  /* USB_REG_H */
