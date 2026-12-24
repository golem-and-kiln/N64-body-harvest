/* Particle/jet-stream effect lifecycle and display-list quad rendering routines for Body Harvest. */
#include "game_api.h"
#include "cutscene/intro_and_ending_core.h"

STATIC_ASSERT(sizeof(IntroAndEndingBhCsGfxCmd) == 8, "BhCsGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(IntroAndEndingBhCsVtx) == 0x10, "BhCsVtx must be 16 bytes");
STATIC_ASSERT(sizeof(IntroAndEndingBhCsBillboardAxes) == 0x18, "BhCsBillboardAxes must be 24 bytes");
STATIC_ASSERT(sizeof(IntroAndEndingBhCsEffectSlot) == 0x0C, "BhCsEffectSlot must be 12 bytes");
STATIC_ASSERT(offsetof(IntroAndEndingBhCsEffectSlot, head_unit) == 0x06, "BhCsEffectSlot.head_unit must be at 0x06");
STATIC_ASSERT(sizeof(IntroAndEndingBhCsEffectUnit) == 0x16, "BhCsEffectUnit must be 22 bytes");
STATIC_ASSERT(sizeof(BhCsOscSpriteUnit) == 0x16, "BhCsOscSpriteUnit must be 22 bytes");
STATIC_ASSERT(offsetof(BhCsOscSpriteUnit, alpha_delta) == 0x12, "BhCsOscSpriteUnit.alpha_delta must be at 0x12");
STATIC_ASSERT(offsetof(BhCsOscSpriteUnit, radial_offset) == 0x15, "BhCsOscSpriteUnit.radial_offset must be at 0x15");
STATIC_ASSERT(sizeof(BhCsJitterQuadUnit) == 0x16, "BhCsJitterQuadUnit must be 22 bytes");
STATIC_ASSERT(offsetof(BhCsJitterQuadUnit, jitter_11) == 0x11, "BhCsJitterQuadUnit.jitter_11 must be at 0x11");
STATIC_ASSERT(sizeof(BhCsSpurtAnchorUnit) == 0x16, "BhCsSpurtAnchorUnit must be 22 bytes");
STATIC_ASSERT(offsetof(BhCsSpurtAnchorUnit, env_r) == 0x11, "BhCsSpurtAnchorUnit.env_r must be at 0x11");
STATIC_ASSERT(sizeof(IntroAndEndingBhCsSpurtCtrlUnit) == 0x16, "BhCsSpurtCtrlUnit must be 22 bytes");
STATIC_ASSERT(offsetof(IntroAndEndingBhCsSpurtCtrlUnit, spawn_delay) == 0x0E, "BhCsSpurtCtrlUnit.spawn_delay must be at 0x0E");
STATIC_ASSERT(sizeof(BhCsJetEmitterUnit) == 0x16, "BhCsJetEmitterUnit must be 22 bytes");
STATIC_ASSERT(offsetof(BhCsJetEmitterUnit, active_emit) == 0x11, "BhCsJetEmitterUnit.active_emit must be at 0x11");
STATIC_ASSERT(offsetof(BhCsJetEmitterUnit, color_mode) == 0x12, "BhCsJetEmitterUnit.color_mode must be at 0x12");
STATIC_ASSERT(sizeof(BhCsJetParticleUnit) == 0x16, "BhCsJetParticleUnit must be 22 bytes");
STATIC_ASSERT(offsetof(BhCsJetParticleUnit, alpha) == 0x11, "BhCsJetParticleUnit.alpha must be at 0x11");
STATIC_ASSERT(offsetof(BhCsJetParticleUnit, bounced) == 0x15, "BhCsJetParticleUnit.bounced must be at 0x15");

/* Converts a 32-bit guest address into a generic pointer without pointer casts. */
static void *Cs_AddrToPtr(u32 addr) {
    BhCsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a pointer into a 32-bit guest address without pointer casts. */
static u32 Cs_PtrToAddr(void *ptr) {
    BhCsAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Converts a pointer into a masked 32-bit physical address for RSP display-list words. */
static u32 Cs_PtrToPhysAddr(void *ptr) {
    return Cs_PtrToAddr(ptr) & BH_CS_K0_PHYS_MASK;
}

/* Returns nonzero while a linked-list unit index points to an active pool entry. */
static s32 Cs_HasMoreUnits(s16 unit_idx) {
    return (unit_idx != BH_CS_FX_UNIT_END_A) && (unit_idx != BH_CS_FX_UNIT_END_B);
}

/* Appends one 64-bit RSP/RDP command word pair to the active display list. */
static void Cs_EmitGfx(u32 w0, u32 w1) {
    void *cmd_raw = Cs_AddrToPtr(gBhState_0023);
    IntroAndEndingBhCsGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(IntroAndEndingBhCsGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Allocates contiguous RSP vertices from the active frame vertex buffer. */
static IntroAndEndingBhCsVtx *Cs_AllocVertices(u32 count) {
    void *vtx_raw = Cs_AddrToPtr(gBhState_0040);

    gBhState_0040 += count * (u32)sizeof(IntroAndEndingBhCsVtx);
    return vtx_raw;
}

/* Populates a single 16-byte RSP vertex entry. */
static void Cs_WriteVtx(IntroAndEndingBhCsVtx *vtx, s16 x, s16 y, s16 z, s16 s, s16 t, u8 r, u8 g, u8 b, u8 a) {
    vtx->x = x;
    vtx->y = y;
    vtx->z = z;
    vtx->flag = 0U;
    vtx->s = s;
    vtx->t = t;
    vtx->r = r;
    vtx->g = g;
    vtx->b = b;
    vtx->a = a;
}

/* Emits a 7-command I4 texture load and tile configuration sequence. */
static void Cs_EmitI4TextureLoad(void *tex_seg, u32 settimg_w0, u32 settile_load_w0,
                                 u32 loadblock_w1, u32 settile_draw_w0, u32 tilesize_w1) {
    Cs_EmitGfx(settimg_w0, Cs_PtrToPhysAddr(tex_seg));
    Cs_EmitGfx(settile_load_w0, BH_CS_GFX_SETTILE_LOAD_W1);
    Cs_EmitGfx(BH_CS_GFX_LOAD_SYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_LOADBLOCK, loadblock_w1);
    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
    Cs_EmitGfx(settile_draw_w0, BH_CS_GFX_SETTILE_DRAW_W1);
    Cs_EmitGfx(BH_CS_GFX_SETTILESIZE, tilesize_w1);
}

/* Emits a 32x32 I4 texture load sequence for the given texture segment. */
static void Cs_EmitI4TextureLoad32(void *tex_seg) {
    Cs_EmitI4TextureLoad(tex_seg, BH_CS_GFX_SETTIMG_I4_32, BH_CS_GFX_SETTILE_LOAD_I4_32,
                         BH_CS_GFX_LOADBLOCK_32X32_W1, BH_CS_GFX_SETTILE_DRAW_32X32,
                         BH_CS_GFX_SETTILESIZE_32X32_W1);
}

/* Emits a 16x16 I4 texture load sequence for the given texture segment. */
static void Cs_EmitI4TextureLoad16(void *tex_seg) {
    Cs_EmitI4TextureLoad(tex_seg, BH_CS_GFX_SETTIMG_I4_16, BH_CS_GFX_SETTILE_LOAD_I4_16,
                         BH_CS_GFX_LOADBLOCK_16X16_W1, BH_CS_GFX_SETTILE_DRAW_16X16,
                         BH_CS_GFX_SETTILESIZE_16X16_W1);
}

void Cs_Task_195(void) {
    void *units_raw = &gCsData_0270;
    BhCsOscSpriteUnit *units = units_raw;
    void *cam_pos_raw = &gCsData_0225;
    const Vec3f *cam_pos = cam_pos_raw;
    s16 unit_idx = gCsData_0266;
    s32 tex_toggle = 0;

    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_SET_COMBINE_MOD_HI, BH_CS_GFX_SET_COMBINE_MOD_LO);

    gCsData_0255 = BH_CS_TEX_SIZE_32;
    gCsData_0256 = BH_CS_TEX_SIZE_32;

    while (Cs_HasMoreUnits(unit_idx)) {
        BhCsOscSpriteUnit *unit = &units[unit_idx];
        Vec3f dir;
        f32 radial_offset;

        Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
        if (tex_toggle == 0) {
            Cs_EmitI4TextureLoad32(gRspSegment_0026);
            tex_toggle = 1;
        } else {
            Cs_EmitI4TextureLoad32(gRspSegment_0027);
            tex_toggle = 0;
        }

        Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);

        dir.x = (cam_pos->x * (f32)BH_CS_POS_SCALE) - (f32)unit->pos_x;
        dir.y = (cam_pos->y * (f32)BH_CS_POS_SCALE) - (f32)unit->pos_y;
        dir.z = (cam_pos->z * (f32)BH_CS_POS_SCALE) - (f32)unit->pos_z;
        Cs_Task_150(&dir.x, &dir.x);

        radial_offset = (f32)unit->radial_offset;
        gCsFlt_0028 = (f32)unit->pos_x + (dir.x * radial_offset);
        gCsFlt_0029 = (f32)unit->pos_y + (dir.y * radial_offset);
        gCsFlt_0030 = (f32)unit->pos_z + (dir.z * radial_offset);
        gCsData_0253 = Cs_PtrToAddr(&unit->color_r);
        gCsFlt_0031 = (f32)unit->size;
        gCsData_0254 = (u8)((s32)unit->alpha + (s32)unit->alpha_delta);
        Cs_Task_207();

        unit_idx = unit->next_unit;
    }
}

void Cs_Task_196(void) {
    void *units_raw = &gCsData_0270;
    const BhCsJitterQuadUnit *units = units_raw;
    void *axes_raw = &gCsData_0250;
    const IntroAndEndingBhCsBillboardAxes *axes = axes_raw;
    s16 unit_idx = gCsData_0265;

    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_SET_COMBINE_MOD_HI, BH_CS_GFX_SET_COMBINE_MOD_LO);
    Cs_EmitI4TextureLoad32(gRspSegment_0028);
    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);

    while (Cs_HasMoreUnits(unit_idx)) {
        const BhCsJitterQuadUnit *unit = &units[unit_idx];
        f32 off_11 = (f32)unit->jitter_11;
        f32 off_12 = (f32)unit->jitter_12;
        f32 off_13 = (f32)unit->jitter_13;
        f32 off_14 = (f32)unit->jitter_14;
        IntroAndEndingBhCsVtx *vtx = Cs_AllocVertices(BH_CS_VTX_PER_QUAD);

        Cs_WriteVtx(&vtx[0], unit->pos_x, unit->pos_y, unit->pos_z,
                    BH_CS_VTX_TEX_FULL, 0,
                    BH_CS_JITTER_R, BH_CS_JITTER_V0_G, BH_CS_JITTER_V0_B, BH_CS_JITTER_V0_A);
        Cs_WriteVtx(&vtx[1], unit->pos_x, (s16)(unit->size + unit->pos_y), unit->pos_z,
                    0, BH_CS_VTX_TEX_FULL,
                    BH_CS_JITTER_R, BH_CS_JITTER_V12_G, BH_CS_JITTER_V12_B, BH_CS_JITTER_V123_A);
        Cs_WriteVtx(&vtx[2],
                    (s16)(s32)((f32)unit->pos_x + (off_11 * axes->right.x)),
                    (s16)(s32)((f32)unit->pos_y + off_12),
                    (s16)(s32)((f32)unit->pos_z + (off_11 * axes->right.z)),
                    0, 0,
                    BH_CS_JITTER_R, BH_CS_JITTER_V12_G, BH_CS_JITTER_V12_B, BH_CS_JITTER_V123_A);
        Cs_WriteVtx(&vtx[3],
                    (s16)(s32)((f32)unit->pos_x + (off_13 * axes->up.x)),
                    (s16)(s32)((f32)unit->pos_y + off_14),
                    (s16)(s32)((f32)unit->pos_z + (off_13 * axes->up.z)),
                    BH_CS_VTX_TEX_FULL, BH_CS_VTX_TEX_FULL,
                    BH_CS_JITTER_R, BH_CS_JITTER_V3_G, BH_CS_JITTER_V3_B, BH_CS_JITTER_V123_A);

        Cs_EmitGfx(BH_CS_GFX_VTX_QUAD, Cs_PtrToPhysAddr(vtx));
        Cs_EmitGfx(BH_CS_GFX_TRI2_QUAD_046, BH_CS_GFX_TRI2_INDICES);
        unit_idx = unit->next_unit;
    }
}

void Cs_Task_197(void) {
    void *units_raw = &gCsData_0270;
    IntroAndEndingBhCsEffectUnit *units = units_raw;
    s16 unit_idx = gCsData_0264;

    gCsData_0255 = BH_CS_TEX_SIZE_32;
    gCsData_0256 = BH_CS_TEX_SIZE_32;

    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_SET_COMBINE_MOD_HI, BH_CS_GFX_SET_COMBINE_MOD_LO);
    Cs_EmitI4TextureLoad32(gRspSegment_0029);

    while (Cs_HasMoreUnits(unit_idx)) {
        IntroAndEndingBhCsEffectUnit *unit = &units[unit_idx];

        Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
        gCsFlt_0028 = (f32)unit->pos_x;
        gCsData_0253 = Cs_PtrToAddr(&unit->color_r);
        gCsFlt_0029 = (f32)unit->pos_y;
        gCsFlt_0030 = (f32)unit->pos_z;
        gCsFlt_0031 = (f32)unit->size;
        gCsData_0254 = unit->phase_12;
        Cs_Task_206();
        unit_idx = unit->next_unit;
    }
}

void Cs_Task_198(s32 slot_id) {
    void *slots_raw = &gCsData_0259;
    const IntroAndEndingBhCsEffectSlot *slots = slots_raw;
    void *units_raw = &gCsData_0270;
    IntroAndEndingBhCsEffectUnit *units = units_raw;
    BhCsSpurtAnchorUnit *anchors = units_raw;
    const IntroAndEndingBhCsSpurtCtrlUnit *ctrls = units_raw;
    const IntroAndEndingBhCsEffectSlot *slot = &slots[slot_id & BH_CS_FX_SLOT_MASK];
    BhCsSpurtAnchorUnit *anchor = &anchors[slot->head_unit];
    const IntroAndEndingBhCsSpurtCtrlUnit *ctrl = &ctrls[anchor->next_unit];
    s16 unit_idx = ctrl->next_unit;

    gCsData_0255 = BH_CS_TEX_SIZE_16;
    gCsData_0256 = BH_CS_TEX_SIZE_16;

    if (ctrl->spawn_delay != 0U) {
        return;
    }

    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_SET_COMBINE_SPURT_HI, BH_CS_GFX_SET_COMBINE_SPURT_LO);
    Cs_EmitI4TextureLoad16(gRspSegment_0025);
    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);

    while (Cs_HasMoreUnits(unit_idx)) {
        const IntroAndEndingBhCsEffectUnit *unit = &units[unit_idx];
        u32 prim_color = ((u32)anchor->color_r << 24) | ((u32)anchor->color_g << 16) |
                         ((u32)anchor->color_b << 8) | (u32)unit->alpha;
        u32 env_color = ((u32)anchor->env_r << 24) | ((u32)anchor->env_g << 16) |
                        ((u32)anchor->env_b << 8) | (u32)unit->alpha;

        Cs_EmitGfx(BH_CS_GFX_SET_PRIM_COLOR, prim_color);
        Cs_EmitGfx(BH_CS_GFX_SET_ENV_COLOR, env_color);
        Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);

        gCsFlt_0028 = (f32)unit->pos_x;
        gCsFlt_0029 = (f32)unit->pos_y;
        gCsFlt_0030 = (f32)unit->pos_z;
        gCsData_0253 = Cs_PtrToAddr(&anchor->color_r);
        gCsFlt_0031 = (f32)unit->size;
        gCsData_0254 = unit->alpha;
        Cs_Task_207();

        unit_idx = unit->next_unit;
    }
}

void Cs_Task_199(f32 *pos_ptr, void *color_raw, u16 size, u8 alpha) {
    void *axes_raw = &gCsData_0250;
    const IntroAndEndingBhCsBillboardAxes *axes = axes_raw;
    const u8 *rgb = color_raw;
    f32 scale = (f32)size;
    f32 rx = scale * axes->right.x;
    f32 ry = scale * axes->right.y;
    f32 rz = scale * axes->right.z;
    f32 ux = scale * axes->up.x;
    f32 uy = scale * axes->up.y;
    f32 uz = scale * axes->up.z;
    IntroAndEndingBhCsVtx *vtx = Cs_AllocVertices(BH_CS_VTX_PER_TRI);

    Cs_WriteVtx(&vtx[0],
                (s16)(s32)(pos_ptr[0] + rx),
                (s16)(s32)(pos_ptr[1] + ry),
                (s16)(s32)(pos_ptr[2] + rz),
                0, 0, rgb[0], rgb[1], rgb[2], alpha);
    Cs_WriteVtx(&vtx[1],
                (s16)(s32)(pos_ptr[0] + ux),
                (s16)(s32)(pos_ptr[1] + uy),
                (s16)(s32)(pos_ptr[2] + uz),
                0, 0, rgb[0], rgb[1], rgb[2], alpha);
    Cs_WriteVtx(&vtx[2],
                (s16)(s32)(pos_ptr[0] - rx),
                (s16)(s32)(pos_ptr[1] - ry),
                (s16)(s32)(pos_ptr[2] - rz),
                0, 0, rgb[0], rgb[1], rgb[2], alpha);

    Cs_EmitGfx(BH_CS_GFX_VTX_TRI, Cs_PtrToPhysAddr(vtx));
    Cs_EmitGfx(BH_CS_GFX_TRI1, BH_CS_GFX_TRI1_INDICES);
}

void Cs_Task_200(s32 slot_id) {
    u8 slot_idx = (u8)(slot_id & BH_CS_FX_SLOT_MASK);
    void *slots_raw = &gCsData_0259;
    const IntroAndEndingBhCsEffectSlot *slots = slots_raw;
    void *units_raw = &gCsData_0270;
    const BhCsJetEmitterUnit *emitters = units_raw;
    BhCsJetParticleUnit *particles = units_raw;
    s16 emitter_idx = slots[slot_idx].head_unit;
    s16 unit_idx = Cs_Task_157(slot_idx);
    const BhCsJetEmitterUnit *emitter;
    BhCsJetParticleUnit *unit;

    if (unit_idx == BH_CS_FX_UNIT_INVALID) {
        return;
    }

    emitter = &emitters[emitter_idx];
    unit = &particles[unit_idx];

    switch (emitter->color_mode) {
    case BH_CS_JET_COLOR_SMOKE:
        unit->size = (s16)((Core_Routine_037() % BH_CS_JET_SMOKE_SIZE_SPAN) + BH_CS_JET_SMOKE_SIZE_MIN);
        unit->alpha = BH_CS_JET_SMOKE_ALPHA;
        unit->color_r = BH_CS_JET_SMOKE_GRAY;
        unit->color_g = BH_CS_JET_SMOKE_GRAY;
        unit->color_b = BH_CS_JET_SMOKE_GRAY;
        break;

    case BH_CS_JET_COLOR_WHITE:
        unit->size = (s16)((Core_Routine_037() % BH_CS_JET_STD_SIZE_SPAN) + BH_CS_JET_STD_SIZE_MIN);
        unit->alpha = BH_CS_JET_STD_ALPHA;
        unit->color_r = BH_CS_JET_STD_ALPHA;
        unit->color_g = BH_CS_JET_STD_ALPHA;
        unit->color_b = BH_CS_JET_STD_ALPHA;
        break;

    default:
        unit->size = (s16)((Core_Routine_037() % BH_CS_JET_STD_SIZE_SPAN) + BH_CS_JET_STD_SIZE_MIN);
        unit->alpha = BH_CS_JET_STD_ALPHA;
        unit->color_r = BH_CS_JET_PLASMA_R;
        unit->color_g = BH_CS_JET_PLASMA_G;
        unit->color_b = BH_CS_JET_PLASMA_B;
        break;
    }

    unit->pos_x = emitter->pos_x;
    unit->pos_y = emitter->pos_y;
    unit->pos_z = emitter->pos_z;
    unit->vel_x = (s8)(((Core_Routine_037() % BH_CS_JET_VEL_JITTER_SPAN) + (s32)emitter->vel_x) - BH_CS_JET_VEL_JITTER_BIAS);
    unit->vel_y = (s8)(((Core_Routine_037() % BH_CS_JET_VEL_JITTER_SPAN) + (s32)emitter->vel_y) - BH_CS_JET_VEL_JITTER_BIAS);
    unit->vel_z = (s8)(((Core_Routine_037() % BH_CS_JET_VEL_JITTER_SPAN) + (s32)emitter->vel_z) - BH_CS_JET_VEL_JITTER_BIAS);
    unit->bounced = 0U;
}

s16 Cs_Task_201(s16 pos_x, s16 pos_y, s16 pos_z, s8 vel_x, s8 vel_y, s8 vel_z, u8 color_mode) {
    u8 slot_idx = Cs_Task_155(BH_CS_FX_TYPE_JET_STREAM);
    s16 emitter_idx;
    void *units_raw;
    BhCsJetEmitterUnit *emitters;
    BhCsJetEmitterUnit *emitter;

    if (slot_idx == BH_CS_FX_SLOT_INVALID) {
        return (s16)slot_idx;
    }

    emitter_idx = Cs_Task_157(slot_idx);
    if (emitter_idx == BH_CS_FX_UNIT_INVALID) {
        osSyncPrintf("EFFECTS WARNING: Failed to create a jet stream - could not allocate any units\n");
        Cs_Task_156(slot_idx);
        return BH_CS_FX_SLOT_INVALID;
    }

    units_raw = &gCsData_0270;
    emitters = units_raw;
    emitter = &emitters[emitter_idx];
    emitter->pos_x = (s16)(pos_x * BH_CS_POS_SCALE);
    emitter->pos_y = (s16)(pos_y * BH_CS_POS_SCALE);
    emitter->pos_z = (s16)(pos_z * BH_CS_POS_SCALE);
    emitter->active_emit = 1U;
    emitter->vel_x = vel_x;
    emitter->vel_y = vel_y;
    emitter->vel_z = vel_z;
    emitter->color_mode = color_mode;
    return (s16)slot_idx;
}

void Cs_Task_202(s32 pos_x, s32 pos_y, s32 pos_z, s32 slot_id) {
    void *slots_raw = &gCsData_0259;
    const IntroAndEndingBhCsEffectSlot *slots = slots_raw;
    void *units_raw = &gCsData_0270;
    BhCsJetEmitterUnit *emitters = units_raw;
    BhCsJetEmitterUnit *emitter = &emitters[slots[slot_id & BH_CS_FX_SLOT_MASK].head_unit];

    emitter->pos_x = (s16)(pos_x * BH_CS_POS_SCALE);
    emitter->pos_y = (s16)(pos_y * BH_CS_POS_SCALE);
    emitter->pos_z = (s16)(pos_z * BH_CS_POS_SCALE);
}

void Cs_Task_203(s8 slot_id) {
    u8 slot_idx = (u8)slot_id;
    void *slots_raw = &gCsData_0259;
    const IntroAndEndingBhCsEffectSlot *slots = slots_raw;

    if ((u32)slot_idx < BH_CS_FX_MAX_SLOTS) {
        const IntroAndEndingBhCsEffectSlot *slot = &slots[slot_idx];

        if (slot->type == BH_CS_FX_TYPE_JET_STREAM) {
            void *units_raw = &gCsData_0270;
            BhCsJetEmitterUnit *emitters = units_raw;

            if (slot->unit_count < BH_CS_JET_FREE_MIN_UNITS) {
                Cs_Task_163(slot_idx);
                Cs_Task_156(slot_idx);
                return;
            }
            emitters[slot->head_unit].active_emit = 0U;
        }
    }
}

void Cs_Task_204(s32 slot_id) {
    u8 slot_idx = (u8)(slot_id & BH_CS_FX_SLOT_MASK);
    void *slots_raw = &gCsData_0259;
    const IntroAndEndingBhCsEffectSlot *slots = slots_raw;
    void *units_raw = &gCsData_0270;
    const BhCsJetEmitterUnit *emitters = units_raw;
    BhCsJetParticleUnit *particles = units_raw;
    const IntroAndEndingBhCsEffectSlot *slot = &slots[slot_idx];
    const BhCsJetEmitterUnit *emitter = &emitters[slot->head_unit];
    s16 unit_idx = emitter->next_unit;

    while (Cs_HasMoreUnits(unit_idx)) {
        BhCsJetParticleUnit *unit = &particles[unit_idx];

        if (unit->alpha < BH_CS_JET_MIN_ALPHA) {
            s16 next_idx;

            if ((slot->unit_count < BH_CS_JET_MIN_UNITS) && (emitter->active_emit == 0U)) {
                Cs_Task_163(slot_idx);
                Cs_Task_156(slot_idx);
                return;
            }
            next_idx = unit->next_unit;
            Cs_Task_160(unit_idx, slot_idx);
            unit_idx = next_idx;
        } else {
            if (unit->bounced == 0U) {
                unit->alpha = (u8)((unit->alpha - (Core_Routine_037() % 6)) - 6);
                unit->size = (s16)(unit->size + (Core_Routine_037() % 3) + 3);
            } else {
                unit->alpha = (u8)((unit->alpha - (Core_Routine_037() % 7)) - 7);
                unit->size = (s16)(unit->size + (Core_Routine_037() % 6) + 6);
            }

            unit->pos_x = (s16)(unit->pos_x + unit->vel_x);
            unit->pos_y = (s16)(unit->pos_y + unit->vel_y);
            unit->pos_z = (s16)(unit->pos_z + unit->vel_z);

            if (emitter->color_mode == BH_CS_JET_COLOR_PLASMA) {
                unit->color_r = (u8)(unit->color_r - 2U);
                unit->color_g = (u8)(unit->color_g - 3U);
                unit->color_b = (u8)(unit->color_b - 2U);
            } else {
                unit->color_r = (u8)(unit->color_r - 4U);
                unit->color_g = (u8)(unit->color_g - 4U);
                unit->color_b = (u8)(unit->color_b - 4U);
            }

            if (unit->pos_y < 0) {
                unit->pos_y = 0;
                if (unit->bounced == 0U) {
                    unit->bounced = 1U;
                    unit->vel_x = (s8)(((s32)unit->vel_x + (Core_Routine_037() % BH_CS_JET_BOUNCE_SPAN)) - BH_CS_JET_BOUNCE_BIAS);
                    unit->vel_z = (s8)(((s32)unit->vel_z + (Core_Routine_037() % BH_CS_JET_BOUNCE_SPAN)) - BH_CS_JET_BOUNCE_BIAS);
                }
            }

            unit_idx = unit->next_unit;
        }
    }

    if (emitter->active_emit == 1U) {
        Cs_Task_200((s32)slot_idx);
    }
}

void Cs_Task_205(s32 slot_id) {
    void *slots_raw = &gCsData_0259;
    const IntroAndEndingBhCsEffectSlot *slots = slots_raw;
    void *units_raw = &gCsData_0270;
    const BhCsJetEmitterUnit *emitters = units_raw;
    BhCsJetParticleUnit *particles = units_raw;
    const BhCsJetEmitterUnit *emitter = &emitters[slots[slot_id & BH_CS_FX_SLOT_MASK].head_unit];
    s16 unit_idx = emitter->next_unit;

    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_SET_COMBINE_MOD_HI, BH_CS_GFX_SET_COMBINE_MOD_LO);
    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
    Cs_EmitI4TextureLoad32(gRspSegment_0029);

    gCsData_0255 = BH_CS_TEX_SIZE_32;
    gCsData_0256 = BH_CS_TEX_SIZE_32;

    while (Cs_HasMoreUnits(unit_idx)) {
        BhCsJetParticleUnit *unit = &particles[unit_idx];

        gCsFlt_0028 = (f32)unit->pos_x;
        gCsData_0253 = Cs_PtrToAddr(&unit->color_r);
        gCsData_0254 = unit->alpha;
        gCsFlt_0029 = (f32)unit->pos_y;
        gCsFlt_0030 = (f32)unit->pos_z;
        gCsFlt_0031 = (f32)unit->size;
        Cs_Task_207();

        unit_idx = unit->next_unit;
    }
}

void Cs_Task_206(void) {
    void *rgb_raw = Cs_AddrToPtr(gCsData_0253);
    const u8 *rgb = rgb_raw;
    s16 tex_s = (s16)(gCsData_0255 << BH_CS_TEX_COORD_SHIFT);
    s16 tex_t = (s16)(gCsData_0256 << BH_CS_TEX_COORD_SHIFT);
    s16 y = (s16)(s32)gCsFlt_0029;
    s16 x_pos = (s16)(s32)(gCsFlt_0028 + gCsFlt_0031);
    s16 x_neg = (s16)(s32)(gCsFlt_0028 - gCsFlt_0031);
    s16 z_pos = (s16)(s32)(gCsFlt_0030 + gCsFlt_0031);
    s16 z_neg = (s16)(s32)(gCsFlt_0030 - gCsFlt_0031);
    u8 alpha = gCsData_0254;
    IntroAndEndingBhCsVtx *vtx = Cs_AllocVertices(BH_CS_VTX_PER_QUAD);

    Cs_WriteVtx(&vtx[0], x_pos, y, z_pos, 0, 0, rgb[0], rgb[1], rgb[2], alpha);
    Cs_WriteVtx(&vtx[1], x_neg, y, z_pos, tex_s, 0, rgb[0], rgb[1], rgb[2], alpha);
    Cs_WriteVtx(&vtx[2], x_neg, y, z_neg, tex_s, tex_t, rgb[0], rgb[1], rgb[2], alpha);
    Cs_WriteVtx(&vtx[3], x_pos, y, z_neg, 0, tex_t, rgb[0], rgb[1], rgb[2], alpha);

    Cs_EmitGfx(BH_CS_GFX_VTX_QUAD, Cs_PtrToPhysAddr(vtx));
    Cs_EmitGfx(BH_CS_GFX_TRI2_QUAD_026, BH_CS_GFX_TRI2_INDICES);
}
