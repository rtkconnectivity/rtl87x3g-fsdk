/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef __ELLIPTIC_CURVE_PARAMETER_H
#define __ELLIPTIC_CURVE_PARAMETER_H

#include <stdint.h>

#define ECC_CURVE_PARAMETER_SECTION             __attribute__((section(".ecc_curve_parameter")))

/* elliptic curve sel */
#define CURVE_P256       0x0
#define CURVE_SM2        0x1
#define CURVE_ED25519    0x2

#define SECURE_BOOT_ENABLE_SECP256R1
#define SECURE_BOOT_ENABLE_SM2
// #define SECURE_BOOT_ENABLE_ED25519

#ifdef SECURE_BOOT_ENABLE_SECP256R1
// secp256r1-curve
extern const uint8_t SECP256R1_p[];

extern const uint8_t SECP256R1_a[];

extern const uint8_t SECP256R1_b[];

extern const uint8_t SECP256R1_gx[];

extern const uint8_t SECP256R1_gy[];

extern const uint8_t SECP256R1_n[];

extern uint32_t SECP256R1_pbits;

extern uint32_t SECP256R1_nbits;
#endif

#ifdef SECURE_BOOT_ENABLE_SM2
// sm2-curve
extern const uint8_t SM2_p[];

extern const uint8_t SM2_a[];

extern const uint8_t SM2_b[];

extern const uint8_t SM2_gx[];

extern const uint8_t SM2_gy[];

extern const uint8_t SM2_n[];

extern uint32_t SM2_pbits;

extern uint32_t SM2_nbits;
#endif

#ifdef SECURE_BOOT_ENABLE_ED25519
// ed25519
extern const uint8_t ED25519_p[];

extern const uint8_t ED25519_a[];

extern const uint8_t ED25519_b[];

extern const uint8_t ED25519_gx[];

extern const uint8_t ED25519_gy[];

extern const uint8_t ED25519_n[];

extern uint32_t ED25519_pbits;

extern uint32_t ED25519_nbits;
#endif

#endif // __ELLIPTIC_CURVE_PARAMETER_H
