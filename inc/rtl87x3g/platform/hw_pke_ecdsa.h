/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef __HW_PKE_ECDSA_H
#define __HW_PKE_ECDSA_H
// *INDENT-OFF*
#ifdef __cplusplus
extern "C" {
#endif
/* Includes ------------------------------------------------------------------*/
#include <stdbool.h>
#include "hw_pke_ecc.h"

#if PKE_SIMPLIFY_SUPPORT == 1
/* simplified ecdsa parameter offset */
#define ECDSA_CURVE_PRIME_OFFSET            TMEM(0x80)
#define ECDSA_PRIVATE_KEY_OFFSET            TMEM(0xC0)
#define ECDSA_CURVE_A_OFFSET                TMEM(0x100)
#define ECDSA_CURVE_B_OFFSET                TMEM(0x140)
#define ECDSA_BASEPOINT_X_OFFSET            TMEM(0x180)
#define ECDSA_BASEPOINT_Y_OFFSET            TMEM(0x1C0)
#define ECDSA_BASEPOINT_Z_OFFSET            TMEM(0x200)
#define ECDSA_PUBLIC_KEY_X_OFFSET           TMEM(0x240)
#define ECDSA_PUBLIC_KEY_Y_OFFSET           TMEM(0x280)
#define ECDSA_RANDOM_OFFSET                 TMEM(0x2C0)
#define ECDSA_CURVE_ORDER_OFFSET            TMEM(0x300)
#define ECDSA_HASH_OFFSET                   TMEM(0x380)
#define ECDSA_HASH_LENGTH_OFFSET            TMEM(0x7c4)
#define ECDSA_SIGNATURE_R_OFFSET            TMEM(0x340)
#define ECDSA_SIGNATURE_S_OFFSET            TMEM(0x3C0)
#define ECDSA_SIGNATURE_RQ_OFFSET           TMEM(0x540)
#endif // PKE_SIMPLIFY_SUPPORT

#define ECDSA_GEN_SIGNATURE_MAX_TRY_COUNT   30

typedef struct 
{
    uint8_t r[64];
    uint8_t s[64];
}ECDSA_SIGNATURE;

extern bool (*hw_ecdsa_sign)(ECC_GROUP *grp, const ECC_OPERAND *private_key, ECDSA_SIGNATURE *signature, ECC_OPERAND *hash);
extern bool (*hw_ecdsa_verify)(ECC_GROUP *grp, const ECC_POINT *public_key, const ECDSA_SIGNATURE *signature, ECC_OPERAND *hash);

#ifdef __cplusplus
}
#endif
#endif /*__HW_PKE_ECDSA_H*/
