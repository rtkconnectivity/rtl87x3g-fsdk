/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef __HW_PKE_ECC_H
#define __HW_PKE_ECC_H
// *INDENT-OFF*
#ifdef __cplusplus
extern "C" {
#endif
/* Includes ------------------------------------------------------------------*/
#include <stdbool.h>
#include <stdint.h>
#include "rtl876x_public_key_engine.h"

/* ecc parameter offset */
#define ECC_CURVE_PRIME_OFFSET              MMEM(0x0)
#define ECC_PRIVATE_KEY_OFFSET              MMEM(0x40)
#define ECC_CURVE_A_OFFSET                  MMEM(0x80)
#define ECC_CURVE_B_OFFSET                  MMEM(0x100)
#define ECC_BASEPOINT_X_OFFSET              MMEM(0x140)
#define ECC_BASEPOINT_Y_OFFSET              MMEM(0x180)
#define ECC_BASEPOINT_Z_OFFSET              MMEM(0x1C0)
#define ECC_OUTPUT_X_OFFSET                 MMEM(0x200)
#define ECC_OUTPUT_Y_OFFSET                 MMEM(0x240)
#define ECC_OUTPUT_Z_OFFSET                 MMEM(0x280)

/* ecc point addition parameter offset */
#define ECC_POINT_ADD_CURVE_A_OFFSET        MMEM(0x80)
#define ECC_POINT_ADD_CURVE_B_OFFSET        MMEM(0x100)
#define ECC_POINT_ADD_POINT_1_X_OFFSET      MMEM(0x140)
#define ECC_POINT_ADD_POINT_1_Y_OFFSET      MMEM(0x180)
#define ECC_POINT_ADD_POINT_1_Z_OFFSET      MMEM(0x1C0)
#define ECC_POINT_ADD_POINT_2_X_OFFSET      MMEM(0x200)
#define ECC_POINT_ADD_POINT_2_Y_OFFSET      MMEM(0x240)
#define ECC_POINT_ADD_POINT_2_Z_OFFSET      MMEM(0x280)
#define ECC_POINT_ADD_OUTPUT_X_OFFSET       MMEM(0x200)
#define ECC_POINT_ADD_OUTPUT_Y_OFFSET       MMEM(0x240)
#define ECC_POINT_ADD_OUTPUT_Z_OFFSET       MMEM(0x280)

#define HW_ECC_CHK(f)                  \
    do                                 \
    {                                  \
        if( ( result = (f) ) != true ) \
            goto exit;                 \
    } while( 0 )

#define LOAD_GROUP( G )   hw_ecc_group_load( grp,          \
                                             G ## _p,      \
                                             G ## _a,      \
                                             G ## _b,      \
                                             G ## _gx,     \
                                             G ## _gy,     \
                                             G ## _n,      \
                                             G ## _pbits,  \
                                             G ## _nbits   \
                                           )

#define ECC_UNCOMPRESSED_FORMAT_LEN(key_len)    (key_len*2+1)
#define ECC_GEN_PRIVATE_KEY_MAX_TRY_COUNT       30

typedef PKE_OPERAND ECC_OPERAND;

typedef enum
{
    ECC_PRIME_KEY_SEL_192 = 192,
    ECC_PRIME_KEY_SEL_224 = 224,
    ECC_PRIME_KEY_SEL_256 = 256,
    ECC_PRIME_KEY_SEL_384 = 384,
    ECC_PRIME_KEY_SEL_512 = 512,
    ECC_BINARY_KEY_SEL_163 = 163,
    ECC_BINARY_KEY_SEL_233 = 233,
    ECC_BINARY_KEY_SEL_283 = 283,
    ECC_BINARY_KEY_SEL_409 = 409,
    ECC_ED25519 = 255,
} ECC_KEY_SEL_TYPE;

typedef struct
{
    uint8_t x[64];
    uint8_t y[64];
    uint8_t z[64];
}ECC_POINT;

typedef struct
{
    uint8_t *p;     // the prime for prime field curve
    uint8_t *A;     // curve parameter a
    uint8_t *B;     // curve parameter b
    uint8_t *n;     // order of G
    ECC_POINT G;    // base point

    uint32_t pbits; // The number of bits in p
    uint32_t nbits; /* For Short Weierstrass: The number of bits in p.
                       For Montgomery curves: the number of bits in the private keys. */
    PKE_MODE mode;

}ECC_GROUP;

extern const uint8_t all_0x0[64];
extern void (*ecc_rand_func)(uint8_t *output, uint8_t byte_len);
extern bool (*patch_hw_pke_ecc_curve_init)(ECC_GROUP *grp, uint32_t curve_sel);     // reference the elliptic curve sel #define in elliptic_curve_parameter.h
extern bool (*hw_ecc)(ECC_GROUP *grp, const ECC_POINT *base_point, const ECC_OPERAND *private_key, ECC_POINT *output);
extern bool (*hw_ecc_point_addition)(ECC_GROUP *grp, const ECC_POINT *point1, const ECC_POINT *point2, ECC_POINT *output_point);
extern bool (*hw_ecc_gen_private_key)(ECC_GROUP *grp, ECC_OPERAND *private_key);

__STATIC_INLINE bool hw_ecc_gen_public_key(ECC_GROUP *grp, const ECC_OPERAND *private_key, ECC_POINT *public_key)
{
    return hw_ecc(grp, &grp->G, private_key, public_key);
}

__STATIC_INLINE bool hw_ecdh_gen_public_key(ECC_GROUP *grp, const ECC_OPERAND *private_key, ECC_POINT *public_key)
{
    return hw_ecc(grp, &grp->G, private_key, public_key);
}

__STATIC_INLINE bool hw_ecdh_compute_shared_secret(ECC_GROUP *grp, const ECC_POINT *peer_public_key, const ECC_OPERAND *private_key, ECC_POINT *shared_secret)
{
    return hw_ecc(grp, peer_public_key, private_key, shared_secret);
}

__STATIC_INLINE void hw_ecc_update_bit(uint8_t *ptr, uint32_t pos, uint8_t val)
{
    ptr[pos / 8] &= ~(1 << (pos % 8));
    ptr[pos / 8] |= (val << (pos % 8));
}

void hw_ecc_group_load(ECC_GROUP *grp, const uint8_t *p, const uint8_t *a, const uint8_t *b, const uint8_t *base_point_x, const uint8_t *base_point_y, const uint8_t *n, uint32_t pbits, uint32_t nbits);
void hw_pke_ecc_curve_init(ECC_GROUP *grp, uint32_t curve_sel);
bool hw_ecc_set_operands(ECC_GROUP *grp, const ECC_POINT *base_point, const ECC_OPERAND *private_key);
void right_shift_operand(uint8_t *input, uint32_t input_byte_len, uint32_t shift_bit_len);
bool hw_ecc_uncompressed_public_key_to_point(const uint8_t *raw_public_key, uint32_t key_len, ECC_POINT *output_public_key);
void hw_ecc_point_to_uncompressed_data(ECC_POINT *point, uint32_t key_len, uint8_t *uncompressed_data);
bool hw_ecc_gen_keypair(ECC_GROUP *grp, ECC_OPERAND *private_key, ECC_POINT *public_key);
void set_ecc_rand_function(void (*rand_func)(uint8_t *output, uint8_t byte_len));

#ifdef __cplusplus
}
#endif
#endif /*__HW_PKE_ECC_H*/
