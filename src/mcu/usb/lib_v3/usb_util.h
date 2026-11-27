#ifndef USB_UTIL_H
#define USB_UTIL_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "platform_utils.h"
#include "trace.h"


#ifndef NDEBUG
#define ASSERT(e) \
    do { \
        if(!(e)) { \
            platform_delay_ms(1000); \
            DBG_DIRECT("(" #e ") assert failed! Func: %s. Line: %d.", __func__, __LINE__); \
            DBG_DIRECT("(" #e ") assert failed! Func: %s. Line: %d.", __func__, __LINE__); \
            *(volatile int *)0x1 = 0; \
        } \
    } while(0)
#else
#define ASSERT(e) ((void)0)
#endif // NDEBUG

#define STATIC_ASSERT(e)  typedef char StaticAssertOn##__LINE__[(e) ? 1 : -1]


#define IS_ADDR_ALIGNED(Addr)  ((uint32_t)(Addr) % 4 == 0)

//#define IS_ADDR_ACCESSIBLE(Addr)  \
//    (DSP_SHM_GLOBAL_ADDR <= (uint32_t)(Addr) && (uint32_t)(Addr) < DSP_SHM_GLOBAL_ADDR + DSP_SHM_TOTAl_SIZE)
#define IS_ADDR_ACCESSIBLE(Addr)  1

#define IS_ADDR_VALID(Addr)  (IS_ADDR_ALIGNED(Addr) && IS_ADDR_ACCESSIBLE(Addr))

#define ARR_ELM_CNT(Arr)  (sizeof(Arr) / sizeof((Arr)[0]))

#define TO_BE_SET  0

static inline uint32_t Min2(uint32_t a, uint32_t b)
{
    return (a < b) ? a : b;
}

static inline uint32_t Max2(uint32_t a, uint32_t b)
{
    return (a > b) ? a : b;
}

static inline uint8_t LowByte_u16(uint16_t u16)
{
    return u16;
}

static inline uint8_t HighByte_u16(uint16_t u16)
{
    return u16 >> 8;
}

static inline uint32_t RoundUpDiv(uint32_t Dividend, uint32_t Divisor)
{
    return (Dividend + Divisor - 1) / Divisor;
}

static inline uint8_t RoundDownLog2(uint32_t u32)
{
    ASSERT(u32 != 0);

    uint8_t i = 0;
    while (u32 >= 2)
    {
        u32 /= 2;
        ++i;
    }
    return i;
}

static inline bool IsInEp(uint8_t EpAddr)
{
    return EpAddr & 0x80;
}

static inline uint8_t GetEpIdx(uint8_t EpAddr)
{
    return EpAddr & 0xf;
}


static inline uint32_t GetBigEndianU32From(const void *pAddr)
{
    const uint8_t *pu = pAddr;
    return (pu[0] << 24UL) + (pu[1] << 16UL) + (pu[2] << 8UL) + pu[3];
}

static inline uint16_t GetBigEndianU16From(const void *pAddr)
{
    const uint8_t *pu = pAddr;
    return (pu[0] << 8UL) + pu[1];
}

static inline uint32_t ChangeEndian_u32(uint32_t u)
{
    return ((u & 0xFF000000) >> 24 | (u & 0x00FF0000) >> 8 |
            (u & 0x0000FF00) << 8 | (u & 0x000000FF) << 24);
}


#if 0
#undef USB_PRINT_ERROR1
#define USB_PRINT_ERROR1  DBG_DIRECT
#undef USB_PRINT_INFO0
#define USB_PRINT_INFO0  DBG_DIRECT
#undef USB_PRINT_INFO1
#define USB_PRINT_INFO1  DBG_DIRECT
#undef USB_PRINT_INFO2
#define USB_PRINT_INFO2  DBG_DIRECT
#undef USB_PRINT_INFO3
#define USB_PRINT_INFO3  DBG_DIRECT
#undef USB_PRINT_INFO4
#define USB_PRINT_INFO4  DBG_DIRECT
#undef USB_PRINT_INFO5
#define USB_PRINT_INFO5  DBG_DIRECT
#undef TRACE_BINARY
#define TRACE_BINARY(size, pbuf)  BufToStr(size, pbuf)
static const char *BufToStr(size_t BufSize, const void *pBuf)
{
    if (BufSize > 8)
    {
        BufSize = 8;
    }

    static char aOutBuf[3 * 8 + 1];
    uint8_t WrIdx = 0;
    const uint8_t *puBuf = (const uint8_t *)pBuf;
    for (size_t i = 0; i < BufSize; ++i)
    {
        static const char HexTable[] = "0123456789abcdef";
        aOutBuf[WrIdx++] = HexTable[puBuf[i] >> 4];
        aOutBuf[WrIdx++] = HexTable[puBuf[i] & 0xf];
        aOutBuf[WrIdx++] = ' ';
    }
    aOutBuf[WrIdx] = '\0';

    return aOutBuf;
}
#endif

#endif // USB_UTIL_H
