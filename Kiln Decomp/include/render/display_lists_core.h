#ifndef RENDER_DISPLAY_LISTS_CORE_H
#define RENDER_DISPLAY_LISTS_CORE_H

#include "common.h"

#define BH_FIXED_ONE 0x10000
#define BH_MTX_TRIG_SHIFT 15
#define BH_MTX_SCALE_SHIFT 8
#define BH_TRIG_SCALE 32768.0
#define BH_FPOW_FRAC_BITS 16
#define BH_FPOW_MSB_MASK 0x8000
#define BH_F32_MANTISSA_MASK 0x7FFFFFU
#define BH_F32_IMPLICIT_BIT 0x800000
#define BH_F32_EXP_BIAS 0x7F
#define BH_F32_EXP_SPECIAL 0x80
#define BH_F32_EXP_SUBNORMAL (-0x7F)
#define BH_F32_MANTISSA_BITS 23

/* Bit-level reinterpretation union for IEEE-754 single-precision floats. */
typedef union BhFloatBits {
    f32 f32_val;
    s32 s32_val;
    u32 u32_val;
} BhFloatBits;

/* 4x4 16.16 fixed-point scratch matrix used before RSP Mtx packing. */
typedef struct BhFixedMtx4x4 {
    s32 m[4][4];
} BhFixedMtx4x4;

/* Unsigned 16-bit Euler rotation triplet (N64 binary angle units). */
typedef struct BhRot3u16 {
    u16 x;
    u16 y;
    u16 z;
} BhRot3u16;

/* Signed 32-bit 3D vector output from fixed-angle vector rotation. */
typedef struct BhVec3i {
    s32 x;
    s32 y;
    s32 z;
} BhVec3i;

#endif /* RENDER_DISPLAY_LISTS_CORE_H */
