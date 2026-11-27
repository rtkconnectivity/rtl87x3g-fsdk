/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef __ECC_INTERFACE_H
#define __ECC_INTERFACE_H
// *INDENT-OFF*
#ifdef __cplusplus
extern "C" {
#endif
/* Includes ------------------------------------------------------------------*/
#include "crypto_interface_config.h"

#if HW_PKE_SUPPORT == CTC
#include "hw_pke_ecc.h"
#include "hw_pke_ecdsa.h"
#include "elliptic_curve_parameter.h"
#elif HW_PKE_SUPPORT == CN4
#error "error pke config"
#else
#include "uECC.h"
#endif

#if HW_PKE_SUPPORT == CTC

#define MAX_GRP_SIZE            sizeof(ECC_GROUP)
#define MAX_PUBLIC_KEY_SIZE     sizeof(ECC_POINT)
#define MAX_SIGNATURE_SIZE      sizeof(ECDSA_SIGNATURE)

#define POINT_X_OFFSET(grp)     0
#define POINT_Y_OFFSET(grp)     (MAX_PUBLIC_KEY_SIZE/3)
#define POINT_Z_OFFSET(grp)     (MAX_PUBLIC_KEY_SIZE/3*2)
#define SIGNATURE_R_OFFSET(grp) 0
#define SIGNATURE_S_OFFSET(grp) (MAX_SIGNATURE_SIZE/2)

/* elliptic curve sel */
#define ECC_SEL_SECP256R1       CURVE_P256
#define ECC_SEL_SM2             CURVE_SM2
#define ECC_SEL_ED25519         CURVE_ED25519

/* function sel */
#define ECDSA_SUPPORT_SIGN      1
#define ECDSA_SUPPORT_GEN_KEY   1

#else

#define MAX_GRP_SIZE            (UECC_CRUVE_STRUCT_SIZE)
#define MAX_PUBLIC_KEY_SIZE     (32 * 2)
#define MAX_SIGNATURE_SIZE      (32 * 2)

#define POINT_X_OFFSET(grp)     0
#define POINT_Y_OFFSET(grp)     (ecc_get_curve_length_bytes((void *)grp))
#define SIGNATURE_R_OFFSET(grp) 0
#define SIGNATURE_S_OFFSET(grp) (ecc_get_curve_length_bytes((void *)grp))

/* elliptic curve sel */
#define ECC_SEL_SECP160R1       CURVE_SECP160R1
#define ECC_SEL_SECP192R1       CURVE_P192
#define ECC_SEL_SECP224R1       CURVE_P224
#define ECC_SEL_SECP256R1       CURVE_P256
#define ECC_SEL_SECP256K1       CURVE_SECP256K1

/* function sel */
#define ECDSA_SUPPORT_SIGN      uECC_SUPPORT_SIGN
#define ECDSA_SUPPORT_GEN_KEY   uECC_SUPPORT_GEN_KEY

#endif

typedef struct 
{
    uint8_t hash[64];
    uint32_t hash_len;
}ECDSA_HASH_CTX;

void ecc_curve_init(void *grp, uint32_t curve_sel);
uint32_t ecc_get_curve_length_bytes(void *grp);
void ecc_decode_uncompressed_data(const uint8_t *uncompressed_data, uint32_t key_len, uint8_t *public_key);
bool ecc_gen_public_key(void *grp, const uint8_t *private_key, uint8_t *public_key);

#if ECDSA_SUPPORT_GEN_KEY == 1
bool ecc_gen_keypair(void *grp, uint8_t *private_key, uint8_t *public_key);
#endif

#if ECDSA_SUPPORT_SIGN == 1
bool ecdsa_sign(void *grp, const uint8_t *private_key, uint8_t *signature, ECDSA_HASH_CTX *message_hash);
#endif
bool ecdsa_verify(void *grp, const uint8_t *public_key, const uint8_t *signature, ECDSA_HASH_CTX *message_hash);

#ifdef __cplusplus
}
#endif
#endif /*__ECC_INTERFACE_H*/
