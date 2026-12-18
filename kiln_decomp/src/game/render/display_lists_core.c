/* Core rendering math helpers: fixed-point RSP matrix construction, vector rotation, and float power/decomposition utilities. */
#include "game_api.h"
#include "render/display_lists_core.h"

static void render_init_mtx_translation(BhFixedMtx4x4 *mtx, const Vec3s *pos) {
    mtx->m[0][3] = 0;
    mtx->m[1][3] = 0;
    mtx->m[2][3] = 0;
    mtx->m[3][3] = BH_FIXED_ONE;

    if (pos != NULL) {
        mtx->m[3][0] = (s32)((u32)(s32)pos->x << 16);
        mtx->m[3][1] = (s32)((u32)(s32)pos->y << 16);
        mtx->m[3][2] = (s32)((u32)(s32)pos->z << 16);
    } else {
        mtx->m[3][0] = 0;
        mtx->m[3][1] = 0;
        mtx->m[3][2] = 0;
    }
}

static void render_set_mtx_identity_rot(BhFixedMtx4x4 *mtx) {
    mtx->m[0][0] = BH_FIXED_ONE;
    mtx->m[0][1] = 0;
    mtx->m[0][2] = 0;
    mtx->m[1][0] = 0;
    mtx->m[1][1] = BH_FIXED_ONE;
    mtx->m[1][2] = 0;
    mtx->m[2][0] = 0;
    mtx->m[2][1] = 0;
    mtx->m[2][2] = BH_FIXED_ONE;
}

static void render_apply_mtx_scale(BhFixedMtx4x4 *mtx, const Vec3s *scale) {
    s32 factors[3];
    s32 row;
    s32 col;

    factors[0] = scale->x;
    factors[1] = scale->y;
    factors[2] = scale->z;

    for (row = 0; row < 3; row++) {
        for (col = 0; col < 3; col++) {
            mtx->m[row][col] = (mtx->m[row][col] * factors[row]) >> BH_MTX_SCALE_SHIFT;
        }
    }
}

static void render_pack_fixed_mtx_to_rsp(const BhFixedMtx4x4 *src, s32 *dst) {
    s32 row;

    for (row = 0; row < 4; row++) {
        u32 a0 = (u32)src->m[row][0];
        u32 a1 = (u32)src->m[row][1];
        u32 a2 = (u32)src->m[row][2];
        u32 a3 = (u32)src->m[row][3];

        dst[row * 2] = (s32)(((a1 & 0xFFFF0000U) >> 16) + (a0 & 0xFFFF0000U));
        dst[row * 2 + 8] = (s32)((a1 & 0xFFFFU) + (a0 << 16));
        dst[row * 2 + 1] = (s32)(((a3 & 0xFFFF0000U) >> 16) + (a2 & 0xFFFF0000U));
        dst[row * 2 + 9] = (s32)((a3 & 0xFFFFU) + (a2 << 16));
    }
}

/*
 * Binary computes base^exp in $f0; bh_prototypes.h declares s32 return
 * from auto-generated m2c signatures, so return IEEE-754 bits via BhFloatBits.
 */
s32 Render_Routine_001(f32 base, s32 exp) {
    BhFloatBits bits;
    f32 result = 1.0f;
    s32 count = exp;

    while (count != 0) {
        count--;
        result *= base;
    }

    bits.f32_val = result;
    return bits.s32_val;
}

s32 Render_Routine_002(f32 base, s32 exp_fixed) {
    BhFloatBits bits;
    f32 cur_base = base;
    f32 result;
    s32 frac_mask = BH_FPOW_MSB_MASK;
    s32 step;

    bits.s32_val = Render_Routine_001(base, exp_fixed >> BH_FPOW_FRAC_BITS);
    result = bits.f32_val;

    for (step = 0; step < BH_FPOW_FRAC_BITS; step++) {
        cur_base = sqrtf(cur_base);
        if ((exp_fixed & frac_mask) != 0) {
            result *= cur_base;
        }
        frac_mask >>= 1;
    }

    bits.f32_val = result;
    return bits.s32_val;
}

void Render_Routine_003(s16 *pos, void *rot, s16 *scale, s32 *out_mtx) {
    void *scratch_raw = &gBhState_0133;
    BhFixedMtx4x4 *scratch_mtx = scratch_raw;
    void *pos_raw = pos;
    const Vec3s *pos_vec = pos_raw;
    const BhRot3u16 *rot_angles = rot;
    void *scale_raw = scale;
    const Vec3s *scale_vec = scale_raw;

    render_init_mtx_translation(scratch_mtx, pos_vec);

    if (rot_angles != NULL) {
        s32 cx = coss(rot_angles->x);
        s32 sx = sins(rot_angles->x);
        s32 cz = coss(rot_angles->z);
        s32 sz = sins(rot_angles->z);
        s32 cy = coss(rot_angles->y);
        s32 sy = sins(rot_angles->y);
        s32 sz_sx = (sz * sx) >> BH_MTX_TRIG_SHIFT;
        s32 cx_cz = (cx * cz) >> BH_MTX_TRIG_SHIFT;
        s32 sx_cz = (sx * cz) >> BH_MTX_TRIG_SHIFT;
        s32 cx_sz = (cx * sz) >> BH_MTX_TRIG_SHIFT;

        scratch_mtx->m[0][0] = ((cx * cy) >> BH_MTX_TRIG_SHIFT) * 2;
        scratch_mtx->m[1][0] = (sz_sx - ((cx_cz * sy) >> BH_MTX_TRIG_SHIFT)) * 2;
        scratch_mtx->m[2][0] = (sx_cz + ((cx_sz * sy) >> BH_MTX_TRIG_SHIFT)) * 2;
        scratch_mtx->m[0][1] = sy * 2;
        scratch_mtx->m[1][1] = ((cz * cy) >> BH_MTX_TRIG_SHIFT) * 2;
        scratch_mtx->m[2][1] = ((-sz * cy) >> BH_MTX_TRIG_SHIFT) * 2;
        scratch_mtx->m[0][2] = ((-sx * cy) >> BH_MTX_TRIG_SHIFT) * 2;
        scratch_mtx->m[1][2] = (cx_sz + ((sx_cz * sy) >> BH_MTX_TRIG_SHIFT)) * 2;
        scratch_mtx->m[2][2] = (cx_cz - ((sz_sx * sy) >> BH_MTX_TRIG_SHIFT)) * 2;
    } else {
        render_set_mtx_identity_rot(scratch_mtx);
    }

    if (scale_vec != NULL) {
        render_apply_mtx_scale(scratch_mtx, scale_vec);
    }

    render_pack_fixed_mtx_to_rsp(scratch_mtx, out_mtx);
}

void Render_Routine_004(void *pos, void *rot, void *scale, s32 *out_mtx) {
    void *scratch_raw = &gBhState_0133;
    BhFixedMtx4x4 *scratch_mtx = scratch_raw;
    const Vec3s *pos_vec = pos;
    const BhRot3u16 *rot_angles = rot;
    const Vec3s *scale_vec = scale;

    render_init_mtx_translation(scratch_mtx, pos_vec);

    if (rot_angles != NULL) {
        s32 cx = coss(rot_angles->x);
        s32 sx = sins(rot_angles->x);
        s32 cz = coss(rot_angles->z);
        s32 sz = sins(rot_angles->z);
        s32 cy = coss(rot_angles->y);
        s32 sy = sins(rot_angles->y);
        s32 sx_sz = (sx * sz) >> BH_MTX_TRIG_SHIFT;
        s32 sx_cz = (sx * cz) >> BH_MTX_TRIG_SHIFT;

        scratch_mtx->m[0][2] = sx * -2;
        scratch_mtx->m[0][0] = ((cx * cy) >> BH_MTX_TRIG_SHIFT) * 2;
        scratch_mtx->m[0][1] = ((cx * sy) >> BH_MTX_TRIG_SHIFT) * 2;
        scratch_mtx->m[1][0] = (((-cz * sy) >> BH_MTX_TRIG_SHIFT) + ((sx_sz * cy) >> BH_MTX_TRIG_SHIFT)) * 2;
        scratch_mtx->m[1][1] = (((cz * cy) >> BH_MTX_TRIG_SHIFT) + ((sx_sz * sy) >> BH_MTX_TRIG_SHIFT)) * 2;
        scratch_mtx->m[1][2] = ((sz * cx) >> BH_MTX_TRIG_SHIFT) * 2;
        scratch_mtx->m[2][0] = (((sz * sy) >> BH_MTX_TRIG_SHIFT) + ((sx_cz * cy) >> BH_MTX_TRIG_SHIFT)) * 2;
        scratch_mtx->m[2][1] = (((-sz * cy) >> BH_MTX_TRIG_SHIFT) + ((sx_cz * sy) >> BH_MTX_TRIG_SHIFT)) * 2;
        scratch_mtx->m[2][2] = ((cx * cz) >> BH_MTX_TRIG_SHIFT) * 2;
    } else {
        render_set_mtx_identity_rot(scratch_mtx);
    }

    if (scale_vec != NULL) {
        render_apply_mtx_scale(scratch_mtx, scale_vec);
    }

    render_pack_fixed_mtx_to_rsp(scratch_mtx, out_mtx);
}

void Render_Routine_005(s16 uniform_scale, s32 *out_mtx) {
    s16 scale[3];

    scale[0] = uniform_scale;
    scale[1] = uniform_scale;
    scale[2] = uniform_scale;
    Render_Routine_003(NULL, NULL, scale, out_mtx);
}

s32 Render_Routine_006(f32 value, s32 frac_digits, s32 *int_part, s32 *frac_part) {
    BhFloatBits bits;
    s32 mantissa;
    s32 exponent;
    u32 frac_bits = 0;
    s32 idx;

    bits.f32_val = value;
    mantissa = (s32)(bits.u32_val & BH_F32_MANTISSA_MASK);
    exponent = (s32)((bits.u32_val << 1) >> 24) - BH_F32_EXP_BIAS;
    *frac_part = 0;

    if (exponent == BH_F32_EXP_SPECIAL) {
        if (mantissa == 0) {
            return 0;
        }
    } else if (exponent == BH_F32_EXP_SUBNORMAL) {
        frac_bits = (mantissa != 0) ? (u32)(mantissa >> 30) : 0U;
        *int_part = 0;
    } else {
        s32 significand = mantissa + BH_F32_IMPLICIT_BIT;

        *int_part = significand >> ((BH_F32_MANTISSA_BITS - exponent) & 0x1F);
        if (exponent > 0) {
            frac_bits = (u32)mantissa << (exponent & 0x1F);
        } else {
            frac_bits = (u32)(significand >> ((-exponent) & 0x1F));
        }
    }

    for (idx = 0; idx < frac_digits; idx++) {
        frac_bits = (frac_bits & BH_F32_MANTISSA_MASK) * 10U;
        *frac_part = (*frac_part * 10) + (s32)((frac_bits >> BH_F32_MANTISSA_BITS) % 10U);
    }

    return 1;
}

s32 Render_Routine_007(f32 value) {
    BhFloatBits bits;
    s32 exponent;

    bits.f32_val = value;
    exponent = (s32)((bits.u32_val << 1) >> 24) - BH_F32_EXP_BIAS;
    if ((exponent == BH_F32_EXP_SPECIAL) && ((bits.u32_val << 9) == 0)) {
        return 0;
    }

    return 1;
}

void Render_Routine_008(void *in_vec, void *out_vec, void *rot) {
    const Vec3s *src = in_vec;
    BhVec3i *dst = out_vec;
    const Vec3s *angles = rot;
    u16 angle_z = (u16)angles->z;
    u16 angle_neg_y = (u16)(-angles->y);
    u16 angle_x = (u16)angles->x;
    f32 x0 = (f32)src->x;
    f32 y1;
    f32 z1;
    f32 x2;
    f32 y2;

    y1 = (f32)(((f64)src->y * ((f64)coss(angle_z) / BH_TRIG_SCALE)) -
               (((f64)sins(angle_z) / BH_TRIG_SCALE) * (f64)src->z));
    z1 = (f32)((((f64)coss(angle_z) / BH_TRIG_SCALE) * (f64)src->z) +
               ((f64)src->y * ((f64)sins(angle_z) / BH_TRIG_SCALE)));

    x2 = (f32)((((f64)sins(angle_neg_y) / BH_TRIG_SCALE) * (f64)y1) +
               ((f64)x0 * ((f64)coss(angle_neg_y) / BH_TRIG_SCALE)));
    y2 = (f32)((((f64)coss(angle_neg_y) / BH_TRIG_SCALE) * (f64)y1) +
               ((f64)(-x0) * ((f64)sins(angle_neg_y) / BH_TRIG_SCALE)));

    dst->x = (s32)((((f64)sins(angle_x) / BH_TRIG_SCALE) * (f64)z1) +
                   ((f64)x2 * ((f64)coss(angle_x) / BH_TRIG_SCALE)));
    dst->y = (s32)y2;
    dst->z = (s32)((((f64)coss(angle_x) / BH_TRIG_SCALE) * (f64)z1) +
                   ((f64)(-x2) * ((f64)sins(angle_x) / BH_TRIG_SCALE)));
}

void Render_Routine_009(s32 unused_a, s32 unused_b) {
    (void)unused_a;
    (void)unused_b;
}

void Render_Routine_010(s32 unused_a, s32 unused_b, s32 unused_c) {
    (void)unused_a;
    (void)unused_b;
    (void)unused_c;
}

f32 Render_Routine_011(f32 value) {
    return value * value;
}

s32 Render_Routine_012(s16 value) {
    return (s32)value * (s32)value;
}
