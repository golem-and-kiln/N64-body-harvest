/* Era transition countdown/briefing sequence, 4-digit year display list builder, and 3D vector/matrix math helpers. */
#include "game_api.h"
#include "frontend/stage_and_slot_select_ops.h"

STATIC_ASSERT(sizeof(BhFeOpsGfxCmd) == 8, "BhFeOpsGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhFeOpsStageSpan) == 0x10, "BhFeOpsStageSpan must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhFeOpsMat3f) == 0x24, "BhFeOpsMat3f must be 0x24 bytes");

/* Converts a 32-bit guest or RSP segment address into a generic pointer without pointer casts. */
static void *Fe_OpsResolveAddr(u32 addr) {
    BhFeOpsValConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a pointer into a 32-bit address word without pointer casts. */
static u32 Fe_OpsPtrToAddr(const void *ptr) {
    BhFeOpsValConv conv = { 0 };

    conv.cptr = ptr;
    return (u32)conv.addr;
}

/* Appends one 64-bit RSP/RDP command pair to the active display list cursor. */
static void Fe_OpsEmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = Fe_OpsResolveAddr(gBhState_0023);
    BhFeOpsGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhFeOpsGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Copies a packed Vec3s from an untyped global word address without pointer casts. */
static Vec3s Fe_OpsReadVec3s(const void *src_raw) {
    const Vec3s *src = src_raw;

    return *src;
}

/* Draws the localized next-objective prompt and dismisses it on controller confirmation. */
static void Fe_OpsRenderBriefingPrompt(s32 *prompt_timer, s32 *prompt_active, s32 *year_step) {
    BhFeOpsFnBridge text_fn;
    const void *lang_table_raw = NULL;
    const u32 *lang_table;
    const void *str_raw;
    const char *str_ptr;

    text_fn.raw_render_fn = Render_Routine_057;
    (*prompt_timer)++;
    Render_Routine_058();

    switch ((BhFeOpsLangId)(s16)gBhConst_0029) {
    case BH_FE_OPS_LANG_ENGLISH:
        text_fn.fmt_text_fn("%C", 0x50U, 0, NULL);
        text_fn.fmt_text_fn("%@Primary objective complete.", 0x80U, 2);
        text_fn.fmt_text_fn("%@Co-ordinates for next", 0x80U, 3);
        text_fn.fmt_text_fn("%@objective selected:", 0x80U, 4);
        break;
    case BH_FE_OPS_LANG_FRENCH:
        text_fn.fmt_text_fn("%C", 0x50U, 0, NULL);
        text_fn.fmt_text_fn("%@Objectif principal atteint.", 0x80U, 2);
        str_raw = &gFeData_0166;
        str_ptr = str_raw;
        text_fn.fmt_text_fn(str_ptr, 0x80U, 3);
        text_fn.fmt_text_fn("%@le prochain objectif:", 0x80U, 4);
        break;
    case BH_FE_OPS_LANG_GERMAN: {
        const void * const german_lines[3] = { &gFeData_0167, &gFeData_0168, &gFeData_0169 };
        s32 line_idx;

        text_fn.fmt_text_fn("%C", 0x50U, 0, NULL);
        for (line_idx = 0; line_idx < 3; line_idx++) {
            str_ptr = german_lines[line_idx];
            text_fn.fmt_text_fn(str_ptr, 0x80U, line_idx + 2);
        }
        break;
    }
    default:
        break;
    }

    switch ((BhFeOpsLangId)(s16)gBhConst_0029) {
    case BH_FE_OPS_LANG_ENGLISH:
        lang_table_raw = &gFeData_0069;
        break;
    case BH_FE_OPS_LANG_FRENCH:
        lang_table_raw = &gFeData_0070;
        break;
    case BH_FE_OPS_LANG_GERMAN:
        lang_table_raw = &gFeData_0071;
        break;
    default:
        break;
    }

    if (lang_table_raw != NULL) {
        lang_table = lang_table_raw;
        str_ptr = Fe_OpsResolveAddr(lang_table[gBhState_0004]);
        text_fn.fmt_text_fn("%@%s", 0x80U, 6, str_ptr);
    }

    if (Core_Routine_031(0, BH_FE_OPS_BTN_PROMPT_DISMISS) != 0) {
        *prompt_timer = 0;
        *prompt_active = 0;
        (*year_step)++;
    }

    Fe_OpsEmitGfxCmd(BH_FE_OPS_GFX_MOVEMEM_BASE, gBhState_0264 + BH_FE_OPS_KSEG0_BASE);
    Render_Routine_059();
}

/* Computes Euclidean length of a 3D float vector without triggering sqrtf(0). */
static f32 Fe_OpsVec3fLength(const Vec3f *vec) {
    BhFeOpsValConv conv = { 0 };
    f32 len_sq;

    conv.cptr = vec;
    len_sq = Fe_Task_123(conv.ptr);
    if ((f64)len_sq != 0.0) {
        return sqrtf(len_sq);
    }
    return len_sq;
}

/* Splits a 4-digit integer into base-10 glyphs and emits RSP display list commands to draw them. */
void Fe_Task_118(s32 p0) {
    s32 digits[BH_FE_OPS_DIGIT_COUNT];
    s32 remaining = p0;
    s32 divisor = BH_FE_OPS_DIGIT_DIVISOR_INIT;
    u32 seg_base = Fe_OpsPtrToAddr(&gRspSegment_0038[0]);
    s32 idx;

    for (idx = 0; idx < BH_FE_OPS_DIGIT_COUNT; idx++) {
        digits[idx] = remaining / divisor;
        remaining %= divisor;
        divisor /= 10;
    }

    for (idx = 0; idx < BH_FE_OPS_DIGIT_COUNT; idx++) {
        s32 digit = digits[(BH_FE_OPS_DIGIT_COUNT - 1) - idx];
        u32 tex_addr = seg_base + (u32)(digit << BH_FE_OPS_DIGIT_TEX_SHIFT);
        u32 tmem_offset = (u32)idx * BH_FE_OPS_DIGIT_TMEM_STEP;

        Fe_OpsEmitGfxCmd(BH_FE_OPS_GFX_RDPTILESYNC, 0U);
        Fe_OpsEmitGfxCmd(BH_FE_OPS_GFX_SETTIMG_DIGIT_IA8, tex_addr);
        Fe_OpsEmitGfxCmd(BH_FE_OPS_GFX_SETTILE_DIGIT_IA8 | tmem_offset, BH_FE_OPS_GFX_SETTILE_TILE_7);
        Fe_OpsEmitGfxCmd(BH_FE_OPS_GFX_RDPLOADSYNC, 0U);
        Fe_OpsEmitGfxCmd(BH_FE_OPS_GFX_LOADBLOCK, BH_FE_OPS_GFX_LOADBLOCK_DIGIT);
    }

    Fe_OpsEmitGfxCmd(BH_FE_OPS_GFX_DL, Fe_OpsPtrToAddr(&gRspSegment_0036[0]));
}

/* Runs the interactive stage transition sequence, animating the 3D year tunnel and next-objective prompt. */
s32 Fe_Task_119(s32 p0, void *p1) {
    Vec3s rot_b = Fe_OpsReadVec3s(&gFeData_0076);
    Vec3s pos_b = Fe_OpsReadVec3s(&gFeData_0077);
    Vec3s rot_a = Fe_OpsReadVec3s(&gFeData_0078);
    Vec3s cam_rot = Fe_OpsReadVec3s(&gFeData_0079);
    Vec3s eye_pos = Fe_OpsReadVec3s(&gFeData_0080);
    Vec3s look_at = Fe_OpsReadVec3s(&gFeData_0081);
    const void *spans_raw = &gFeData_0072;
    const BhFeOpsStageSpan *spans = spans_raw;
    const BhFeOpsStageSpan *stage_span = &spans[p0];
    s32 start_year = stage_span->start_year;
    s32 end_year = stage_span->end_year_base + 1;
    s32 mid_year;
    s32 mid_step;
    s32 end_step;
    s32 fade_start_step;
    s32 year_step = 0;
    s32 frame_tick = 0;
    s32 prompt_timer = 0;
    s32 prompt_active = 0;
    BhFeOpsFnBridge sdk_bridge;

    (void)p1;
    gBhState_0039 = (u8)BH_FE_OPS_STATE_ERA_TRANSITION;
    Audio_Routine_034();
    Render_Routine_058();
    Fe_Task_114();

    mid_year = (end_year + start_year + 1) / 2;
    mid_step = ((mid_year - start_year) * BH_FE_OPS_YEAR_STEP_PER_YEAR) + BH_FE_OPS_MID_STEP_OFFSET;
    end_step = ((end_year - start_year) * BH_FE_OPS_YEAR_STEP_PER_YEAR) + BH_FE_OPS_END_STEP_OFFSET;
    fade_start_step = mid_step - BH_FE_OPS_MID_STEP_OFFSET;

    do {
        s32 steps_to_mid = mid_step - year_step;
        s32 cam_z_scaled = steps_to_mid * BH_FE_OPS_CAM_Z_STEP_SCALE;
        s32 abs_steps = (steps_to_mid >= 0) ? steps_to_mid : -steps_to_mid;
        u16 persp_norm = 0U;
        s32 saved_view_mtx;
        s32 year_cur;
        s32 year_end;
        s32 cam_fade;

        osRecvMesg(&gBhState_0319, &gBhState_0302, 1);
        Core_Routine_054(0U);
        Render_Routine_024();
        Render_Routine_025();
        Fe_Task_113(0xFFU, 0U, 0U);
        Fe_OpsEmitGfxCmd(BH_FE_OPS_GFX_SETOTHERMODE_L, BH_FE_OPS_GFX_RENDERMODE_TRANS);

        look_at.z = (s16)(frame_tick * BH_FE_OPS_LOOK_RATE_Z);
        look_at.y = (s16)(frame_tick * BH_FE_OPS_LOOK_RATE_Y);
        look_at.x = (s16)(frame_tick * BH_FE_OPS_LOOK_RATE_X);

        if (mid_step < year_step) {
            rot_b.z = BH_FE_OPS_RING_Z_OFFSET;
            rot_a.x = 0;
        }
        if (year_step <= mid_step) {
            pos_b.z = (s16)((year_step * BH_FE_OPS_POS_Z_STEP_SCALE) + BH_FE_OPS_POS_Z_PRE_MID_BIAS);
        } else {
            pos_b.z = (s16)(((year_step - mid_step) * BH_FE_OPS_POS_Z_STEP_SCALE) + BH_FE_OPS_POS_Z_POST_MID_BIAS);
        }

        /* bh_sdk.h swaps guRotate/guPerspective relative to the binary's libultra routines. */
        sdk_bridge.sdk_rotate_fn = guRotate;
        sdk_bridge.persp_fn(
            Fe_OpsResolveAddr((u32)gBhState_0267),
            &persp_norm,
            55.0f,
            1.3333334f,
            50.0f,
            20000.0f,
            1.0f
        );
        sdk_bridge.sdk_persp_fn = guPerspective;
        sdk_bridge.lookat_fn(
            Fe_OpsResolveAddr((u32)gBhState_0024),
            0.0f,
            0.0f,
            0.0f,
            (f32)eye_pos.x,
            (f32)eye_pos.y,
            (f32)eye_pos.z,
            0.0f,
            1.0f,
            0.0f
        );

        saved_view_mtx = gBhState_0024;
        Render_Routine_003(NULL, &cam_rot.x, NULL, Fe_OpsResolveAddr((u32)gBhState_0024));
        Fe_OpsEmitGfxCmd(BH_FE_OPS_GFX_SP_PERSPNORM, (u32)persp_norm);
        Fe_OpsEmitGfxCmd(BH_FE_OPS_GFX_MTX_PROJ_LOAD, (u32)gBhState_0267 & BH_FE_OPS_PHYS_ADDR_MASK);
        Fe_OpsEmitGfxCmd(BH_FE_OPS_GFX_MTX_MV_MUL, (u32)gBhState_0024 & BH_FE_OPS_PHYS_ADDR_MASK);
        gBhState_0024 += BH_FE_OPS_MTX_SIZE_BYTES;

        Fe_Task_117(frame_tick & 0xF);
        Fe_Task_116(year_step, p0);

        eye_pos.z = (s16)cam_z_scaled;
        if (abs_steps < BH_FE_OPS_CAM_ORBIT_RANGE) {
            s32 angle_fixed = (s32)((u32)steps_to_mid << 16) / BH_FE_OPS_CAM_ORBIT_DIVISOR;
            s16 cos_val = coss((u16)(angle_fixed & 0xFFFF));

            eye_pos.x = (s16)(BH_FE_OPS_CAM_ORBIT_BASE_X - ((s32)(cos_val * BH_FE_OPS_CAM_ORBIT_RADIUS) / 0xFFFF));
        }

        Fe_Task_115(&eye_pos.x, &look_at.x, frame_tick);

        sdk_bridge.sdk_rotate_fn = guRotate;
        sdk_bridge.persp_fn(
            Fe_OpsResolveAddr((u32)gBhState_0024),
            &persp_norm,
            55.0f,
            1.3333334f,
            1.0f,
            2000.0f,
            1.0f
        );
        Fe_OpsEmitGfxCmd(BH_FE_OPS_GFX_SP_PERSPNORM, (u32)persp_norm);
        Fe_OpsEmitGfxCmd(BH_FE_OPS_GFX_MTX_PROJ_LOAD, (u32)gBhState_0024 & BH_FE_OPS_PHYS_ADDR_MASK);
        gBhState_0024 += BH_FE_OPS_MTX_SIZE_BYTES;
        Fe_OpsEmitGfxCmd(BH_FE_OPS_GFX_MTX_MV_LOAD, (u32)saved_view_mtx & BH_FE_OPS_PHYS_ADDR_MASK);

        Render_Routine_003(&pos_b.x, &rot_a.x, NULL, Fe_OpsResolveAddr((u32)gBhState_0024));
        Fe_OpsEmitGfxCmd(BH_FE_OPS_GFX_MTX_MV_MUL, (u32)gBhState_0024 & BH_FE_OPS_PHYS_ADDR_MASK);
        gBhState_0024 += BH_FE_OPS_MTX_SIZE_BYTES;
        Render_Routine_003(&rot_b.x, NULL, NULL, Fe_OpsResolveAddr((u32)gBhState_0024));

        if (year_step < mid_step) {
            year_cur = start_year;
            year_end = mid_year;
        } else {
            year_cur = mid_year;
            year_end = end_year;
        }

        if (year_cur < year_end) {
            do {
                Fe_Task_118(year_cur);
                year_cur++;
                Fe_OpsEmitGfxCmd(BH_FE_OPS_GFX_MTX_MODEL_MUL, (u32)gBhState_0024 & BH_FE_OPS_PHYS_ADDR_MASK);
            } while (year_cur != year_end);
        }

        gBhState_0024 += BH_FE_OPS_MTX_SIZE_BYTES;
        Core_Routine_030(BH_FE_OPS_BTN_PROMPT_DISMISS);

        if (prompt_active != 0) {
            Fe_OpsRenderBriefingPrompt(&prompt_timer, &prompt_active, &year_step);
        } else if ((year_step == mid_step) && ((gBhState_0025 & (u16)BH_FE_OPS_BTN_PROMPT_SKIP) == 0U)) {
            prompt_active = 1;
        } else if (Core_Routine_031(0, BH_FE_OPS_BTN_PROMPT_SKIP) != 0) {
            if (year_step < mid_step) {
                frame_tick = (frame_tick + mid_step) - year_step;
                year_step = mid_step;
            } else {
                Render_Routine_035(0xFFU, 0xFFU, 0xFFU, 0x20);
            }
        } else {
            year_step++;
        }

        frame_tick++;
        if (year_step < fade_start_step) {
            cam_fade = 0;
        } else if ((mid_step + BH_FE_OPS_MID_STEP_OFFSET) < year_step) {
            cam_fade = BH_FE_OPS_CAM_FADE_MAX;
        } else {
            cam_fade = (year_step - mid_step) + BH_FE_OPS_MID_STEP_OFFSET;
        }
        cam_rot.x = (s16)((cam_fade << 10) + BH_FE_OPS_CAM_PITCH_HALF_TURN);

        if ((end_step < year_step) || (year_step == 0)) {
            Render_Routine_035(0xFFU, 0xFFU, 0xFFU, 0x20);
        }
        Render_Routine_037();
        BhDisplay_FinishFrameList();
    } while (Render_Routine_036() == 0);

    gBhState_0039 = (u8)BH_FE_OPS_STATE_ERA_RETURN;
    return 1;
}

/* Transforms a 3D float vector by a 3x3 column-major basis matrix. */
void Fe_Task_120(void *p0, f32 *p1, f32 *p2) {
    const BhFeOpsMat3f *mat = p0;
    void *in_raw = p1;
    const Vec3f *vec = in_raw;
    void *out_raw = p2;
    Vec3f *out = out_raw;

    out->x = (vec->x * mat->m[0][0]) + (vec->y * mat->m[1][0]) + (vec->z * mat->m[2][0]);
    out->y = (vec->x * mat->m[0][1]) + (vec->y * mat->m[1][1]) + (vec->z * mat->m[2][1]);
    out->z = (vec->x * mat->m[0][2]) + (vec->y * mat->m[1][2]) + (vec->z * mat->m[2][2]);
}

/* Computes the 3D cross product out = lhs x rhs. */
void Fe_Task_121(f32 *p0, f32 *p1, f32 *p2) {
    void *lhs_raw = p0;
    const Vec3f *lhs = lhs_raw;
    void *rhs_raw = p1;
    const Vec3f *rhs = rhs_raw;
    void *out_raw = p2;
    Vec3f *out = out_raw;

    out->x = (lhs->y * rhs->z) - (lhs->z * rhs->y);
    out->y = (lhs->z * rhs->x) - (lhs->x * rhs->z);
    out->z = (lhs->x * rhs->y) - (lhs->y * rhs->x);
}

/* Divides each component of a 3D float vector by a scalar divisor. */
void Fe_Task_122(f32 p0, f32 *p1, f32 *p2) {
    void *in_raw = p1;
    const Vec3f *vec = in_raw;
    void *out_raw = p2;
    Vec3f *out = out_raw;

    out->x = vec->x / p0;
    out->y = vec->y / p0;
    out->z = vec->z / p0;
}

/* Returns the squared Euclidean length of a 3D float vector. */
f32 Fe_Task_123(void *p0) {
    const Vec3f *vec = p0;

    return (vec->x * vec->x) + (vec->y * vec->y) + (vec->z * vec->z);
}

/* Returns Euclidean length of a 3D vector (bh_prototypes.h declares void; binary forwards $a0 to Fe_Task_123). */
f32 Fe_Task_124(void) {
    Vec3f zero = { 0.0f, 0.0f, 0.0f };

    return Fe_OpsVec3fLength(&zero);
}

/* Normalizes a 3D float vector, or copies it unchanged when its length is zero. */
void Fe_Task_125(f32 *p0, f32 *p1) {
    void *in_raw = p0;
    const Vec3f *vec = in_raw;
    void *out_raw = p1;
    Vec3f *out = out_raw;
    f32 len = Fe_OpsVec3fLength(vec);

    if ((f64)len == 0.0) {
        *out = *vec;
        return;
    }

    Fe_Task_122(len, p0, p1);
}

/* Computes the dot product of two 3D float vectors. */
f32 Fe_Task_126(void *p0, void *p1) {
    const Vec3f *lhs = p0;
    const Vec3f *rhs = p1;

    return (lhs->x * rhs->x) + (lhs->y * rhs->y) + (lhs->z * rhs->z);
}

/* Subtracts two 3D float vectors component-wise (out = lhs - rhs). */
void Fe_Task_127(f32 *p0, f32 *p1, f32 *p2) {
    void *lhs_raw = p0;
    const Vec3f *lhs = lhs_raw;
    void *rhs_raw = p1;
    const Vec3f *rhs = rhs_raw;
    void *out_raw = p2;
    Vec3f *out = out_raw;

    out->x = lhs->x - rhs->x;
    out->y = lhs->y - rhs->y;
    out->z = lhs->z - rhs->z;
}

/* Adds two 3D float vectors component-wise (out = lhs + rhs). */
void Fe_Task_128(f32 *p0, f32 *p1, f32 *p2) {
    void *lhs_raw = p0;
    const Vec3f *lhs = lhs_raw;
    void *rhs_raw = p1;
    const Vec3f *rhs = rhs_raw;
    void *out_raw = p2;
    Vec3f *out = out_raw;

    out->x = lhs->x + rhs->x;
    out->y = lhs->y + rhs->y;
    out->z = lhs->z + rhs->z;
}

/* Scales each component of a 3D float vector by a scalar factor. */
void Fe_Task_129(f32 p0, f32 *p1, f32 *p2) {
    void *in_raw = p1;
    const Vec3f *vec = in_raw;
    void *out_raw = p2;
    Vec3f *out = out_raw;

    out->x = vec->x * p0;
    out->y = vec->y * p0;
    out->z = vec->z * p0;
}
