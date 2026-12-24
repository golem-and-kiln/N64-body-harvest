/* Frontend particle emitter pool reset, radial burst updates, and overlay quad/sprite display list emitters. */
#include "game_api.h"
#include "frontend/frontend_render_update.h"

STATIC_ASSERT(sizeof(FrontendRenderUpdateBhFeRenderGfxCmd) == 8, "BhFeRenderGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(FrontendRenderUpdateBhFeRenderVtx) == 0x10, "BhFeRenderVtx must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhFeRgb) == 3, "BhFeRgb must be 3 bytes");
STATIC_ASSERT(sizeof(BhFeRgbAligned) == 4, "BhFeRgbAligned must be 4 bytes");
STATIC_ASSERT(sizeof(BhFeRgba) == 4, "BhFeRgba must be 4 bytes");
STATIC_ASSERT(sizeof(BhFeQuadPos) == 0x30, "BhFeQuadPos must be 0x30 bytes");
STATIC_ASSERT(sizeof(BhFeQuadColors) == 0x10, "BhFeQuadColors must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhFeEffectSlot) == 0x0C, "BhFeEffectSlot must be 0x0C bytes");
STATIC_ASSERT(offsetof(BhFeEffectSlot, init_flag) == 0x04, "BhFeEffectSlot.init_flag must be at 0x04");
STATIC_ASSERT(offsetof(BhFeEffectSlot, value_06) == 0x06, "BhFeEffectSlot.value_06 must be at 0x06");
STATIC_ASSERT(offsetof(BhFeEffectSlot, value_08) == 0x08, "BhFeEffectSlot.value_08 must be at 0x08");
STATIC_ASSERT(sizeof(BhFeParticleSlot) == 0x1C, "BhFeParticleSlot must be 0x1C bytes");

/* Converts a 32-bit guest/segment address into a generic pointer without pointer casts. */
static void *Fe_AddrToPtr(u32 addr) {
    BhFeRenderAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic pointer into a 32-bit address word without pointer casts. */
static u32 Fe_PtrToAddr(void *ptr) {
    BhFeRenderAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Appends one 64-bit RSP/RDP command pair to the active display list cursor. */
static void Fe_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = Fe_AddrToPtr(gBhState_0023);
    FrontendRenderUpdateBhFeRenderGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(FrontendRenderUpdateBhFeRenderGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

void Fe_Task_204(s16 x, s16 y, s16 z, s32 size, u8 count, void *color_ptr) {
    gFeData_0261 = 1;
    Fe_Task_203(x, y, z, (u16)(size & 0xFFFF), count, color_ptr, 0U);
    gFeData_0261 = 0;
}

void Fe_Task_205(u8 *dst_colors) {
    void *palette_raw = &gFeData_0108;
    const BhFeRgb *base_palette = palette_raw;
    s32 row;
    s32 col;

    for (row = 0; row < BH_FE_RENDER_PALETTE_ROWS; row++) {
        for (col = 0; col < BH_FE_RENDER_COLOR_CHANNELS; col++) {
            s16 jittered = (s16)((Core_Routine_037() % BH_FE_RENDER_COLOR_JITTER_MOD) +
                                 (s32)base_palette[row].channels[col] -
                                 BH_FE_RENDER_COLOR_JITTER_BIAS);

            if (jittered < 0) {
                jittered = 0;
            } else if (jittered >= 0x100) {
                jittered = 0xFF;
            }

            dst_colors[(row * BH_FE_RENDER_COLOR_CHANNELS) + col] = (u8)jittered;
        }
    }
}

void Fe_Task_206(void) {
    Vec3f dir;
    s32 idx;

    if (gFeData_0246 != 1U) {
        return;
    }

    for (idx = 0; idx < BH_FE_BURST_STREAK_COUNT; idx++) {
        dir.x = (f32)((Core_Routine_037() % BH_FE_BURST_RAND_MOD) - BH_FE_BURST_RAND_MOD);
        dir.y = (f32)((Core_Routine_037() % BH_FE_BURST_RAND_MOD) - BH_FE_BURST_RAND_HALF);
        dir.z = (f32)((Core_Routine_037() % BH_FE_BURST_RAND_MOD) - BH_FE_BURST_RAND_MOD);
        Fe_Task_125(&dir.x, &dir.x);
        Fe_Task_129(BH_FE_RING_SPEED_NEAR, &dir.x, &dir.x);
        Fe_Task_149((s16)(s32)dir.x, (s16)(s32)dir.y, (s16)(s32)dir.z,
                    -1, 0, 0, 0x46U, 0x19U, 3, 0x6EU, 0xFFU, 0xFFU, 0xFFU, 3U);
    }

    dir.x = (f32)((Core_Routine_037() % BH_FE_BURST_RAND_MOD) - BH_FE_BURST_RAND_HALF);
    dir.y = (f32)((Core_Routine_037() % BH_FE_BURST_RAND_MOD) - BH_FE_BURST_RAND_HALF);
    dir.z = (f32)((Core_Routine_037() % BH_FE_BURST_RAND_MOD) - BH_FE_BURST_RAND_HALF);
    Fe_Task_125(&dir.x, &dir.x);
    Fe_Task_129(BH_FE_RING_SPEED_FAR, &dir.x, &dir.x);
    /* Particle kind 0x0D: max 7 animation frames checked in Fe_Task_199. */
    Fe_Task_192((s16)(s32)dir.x, (s16)(s32)dir.y, (s16)(s32)dir.z,
                BH_FE_PARTICLE_KIND_0D, (u16)((Core_Routine_037() % 15) + 15));
}

void Fe_Task_207(void) {
    Vec3f dir;
    s32 idx;

    if (gFeData_0247 != 1U) {
        return;
    }

    if (gFeData_0251 > 0U) {
        gFeData_0251 -= 2U;
    }

    for (idx = 0; idx < BH_FE_BURST_STREAK_COUNT; idx++) {
        s16 angle_deg = (s16)(Core_Routine_037() % BH_FE_DEG_360);

        dir.z = 0.0f;
        if (angle_deg == 0) {
            dir.y = BH_FE_RING_RADIUS;
            dir.x = 0.0f;
        } else if (angle_deg < BH_FE_DEG_90) {
            f32 rad = (f32)(((f64)(f32)angle_deg * BH_FE_TWO_PI) / 360.0);

            dir.y = sinf(rad) * BH_FE_RING_RADIUS;
            dir.x = cosf(rad) * BH_FE_RING_RADIUS;
        } else if (angle_deg == BH_FE_DEG_90) {
            dir.y = 0.0f;
            dir.x = BH_FE_RING_RADIUS;
        } else if (angle_deg < BH_FE_DEG_180) {
            f32 rad = (f32)(((f64)(f32)(BH_FE_DEG_180 - angle_deg) * BH_FE_TWO_PI) / 360.0);

            dir.y = sinf(rad) * (-BH_FE_RING_RADIUS);
            dir.x = cosf(rad) * BH_FE_RING_RADIUS;
        } else if (angle_deg == BH_FE_DEG_180) {
            dir.y = -BH_FE_RING_RADIUS;
            dir.x = 0.0f;
        } else if (angle_deg < BH_FE_DEG_270) {
            f32 rad = (f32)(((f64)(f32)(angle_deg - BH_FE_DEG_180) * BH_FE_TWO_PI) / 360.0);

            dir.y = sinf(rad) * (-BH_FE_RING_RADIUS);
            dir.x = cosf(rad) * (-BH_FE_RING_RADIUS);
        } else if (angle_deg == BH_FE_DEG_270) {
            dir.y = 0.0f;
            dir.x = -BH_FE_RING_RADIUS;
        } else if (angle_deg < BH_FE_DEG_360) {
            f32 rad = (f32)(((f64)(f32)(BH_FE_DEG_360 - angle_deg) * BH_FE_TWO_PI) / 360.0);

            dir.y = sinf(rad) * BH_FE_RING_RADIUS;
            dir.x = cosf(rad) * (-BH_FE_RING_RADIUS);
        }

        Fe_Task_125(&dir.x, &dir.x);
        Fe_Task_129(BH_FE_RING_SPEED_MID, &dir.x, &dir.x);
        Fe_Task_149((s16)(s32)dir.x, (s16)(s32)dir.y, (s16)(s32)dir.z,
                    0, 0, -1, 0x46U, 0x1EU, 3, 0x6EU, 0xFFU, 0xFFU, 0xFFU, 4U);
    }
}

void Fe_Task_208(s8 kind, s32 slot_idx) {
    void *slots_raw = &gFeData_0272;
    BhFeEffectSlot *slots = slots_raw;
    BhFeEffectSlot *slot = &slots[slot_idx & 0xFF];

    slot->kind = (u8)kind;
    slot->state_01 = 0U;
    slot->init_flag = 0U;
    slot->value_06 = BH_FE_EFFECT_INIT_VALUE;
    slot->value_08 = BH_FE_EFFECT_INIT_VALUE;
}

void Fe_Task_209(void) {
    void *origin_raw = &gFeData_0243;
    Vec3s *origin = origin_raw;
    void *color_a_raw = &gFeData_0259;
    BhFeRgbAligned *color_a = color_a_raw;
    void *color_b_raw = &gFeData_0260;
    BhFeRgbAligned *color_b = color_b_raw;
    void *effects_raw = &gFeData_0272;
    BhFeEffectSlot *effects = effects_raw;
    void *particles_raw = &gFeData_0284;
    BhFeParticleSlot *particles = particles_raw;
    s32 idx;

    gFeData_0261 = 0;
    origin->x = BH_FE_ORIGIN_INIT_X;
    origin->y = BH_FE_ORIGIN_INIT_Y;
    origin->z = BH_FE_ORIGIN_INIT_Z;

    color_a->r = 0xFFU;
    color_a->g = 0xFFU;
    color_a->b = 0xFFU;

    color_b->r = 0x28U;
    color_b->g = 0x28U;
    color_b->b = 0x28U;

    Fe_Task_191();

    for (idx = 0; idx < BH_FE_RENDER_EFFECT_SLOTS; idx++) {
        effects[idx].kind = BH_FE_EFFECT_KIND_NONE;
    }

    for (idx = 0; idx < BH_FE_RENDER_PARTICLE_SLOTS; idx++) {
        particles[idx].active = 0U;
    }

    gFeData_0289 = 0;
    gFeData_0288 = 0;

    Fe_Task_208(BH_FE_EFFECT_KIND_02, BH_FE_EFFECT_INIT_SLOT_A);
    Fe_Task_208(BH_FE_EFFECT_KIND_03, BH_FE_EFFECT_INIT_SLOT_B);
    Fe_Task_208(BH_FE_EFFECT_KIND_05, BH_FE_EFFECT_INIT_SLOT_C);
    Fe_Task_208(BH_FE_EFFECT_KIND_10, BH_FE_EFFECT_INIT_SLOT_D);

    gFeData_0254 = BH_FE_OVERLAY_QUAD_NONE;
    gFeData_0255 = BH_FE_OVERLAY_QUAD_NONE;
    gFeData_0246 = 0U;
    gFeData_0247 = 0U;
    gFeData_0248 = 0U;
    gFeData_0249 = 0U;
    gFeData_0253 = 0U;
    gFeData_0250 = 0U;
    gFeData_0251 = 0xFFU;
    gFeData_0283 = 0U;
    gFeData_0282 = 4U;
    gFeData_0298 = 0;
    gFeData_0299 = 0U;
}

void Fe_Task_210(u8 quad_idx) {
    void *positions_raw = &gFeData_0117;
    const BhFeQuadPos *quad_positions = positions_raw;
    void *colors_raw = &gFeData_0116;
    const BhFeQuadColors *quad_colors = colors_raw;
    const BhFeQuadPos *pos_entry = &quad_positions[quad_idx];
    const BhFeQuadColors *color_entry = &quad_colors[quad_idx];
    s32 i;

    Fe_EmitGfxCmd(BH_FE_G_DL_PIPE_SYNC_HI, 0U);
    Fe_EmitGfxCmd(BH_FE_G_DL_SET_COMBINE_HI, BH_FE_G_DL_SET_COMBINE_LO);
    Fe_EmitGfxCmd(BH_FE_G_DL_PIPE_SYNC_HI, 0U);

    for (i = 0; i < BH_FE_RENDER_QUAD_VERTS; i++) {
        void *vtx_raw = Fe_AddrToPtr(gBhState_0040);
        FrontendRenderUpdateBhFeRenderVtx *vtx = vtx_raw;

        vtx->x = (s16)(s32)pos_entry->verts[i].x;
        vtx->y = (s16)(s32)pos_entry->verts[i].y;
        vtx->z = (s16)(s32)pos_entry->verts[i].z;
        vtx->flag = 0U;
        vtx->s = 0;
        vtx->t = 0;
        vtx->r = color_entry->verts[i].r;
        vtx->g = color_entry->verts[i].g;
        vtx->b = color_entry->verts[i].b;
        vtx->a = color_entry->verts[i].a;

        gBhState_0040 += (u32)sizeof(FrontendRenderUpdateBhFeRenderVtx);
    }

    Fe_EmitGfxCmd(
        BH_FE_G_DL_SP_VTX_QUAD_HI,
        (gBhState_0040 - (u32)(BH_FE_RENDER_QUAD_VERTS * (s32)sizeof(FrontendRenderUpdateBhFeRenderVtx))) &
            BH_FE_KSEG0_PHYS_MASK
    );
    Fe_EmitGfxCmd(BH_FE_G_DL_SP_2TRIS_HI, BH_FE_G_DL_SP_2TRIS_LO);
    Fe_EmitGfxCmd(BH_FE_G_DL_PIPE_SYNC_HI, 0U);
}

void Fe_Task_211(void) {
    if (gFeData_0254 != BH_FE_OVERLAY_QUAD_NONE) {
        Fe_Task_210(gFeData_0254);
    }
    if (gFeData_0255 != BH_FE_OVERLAY_QUAD_NONE) {
        Fe_Task_210(gFeData_0255);
    }
}

void Fe_Task_212(void) {
    void *origin_raw = &gFeData_0243;
    Vec3s *origin = origin_raw;

    Core_Routine_029(BH_FE_BTN_DPAD_UP, 0);
    if ((gBhState_0025 & BH_FE_BTN_DPAD_UP) != 0U) {
        origin->y = (s16)(origin->y + BH_FE_ORIGIN_STEP);
    }

    Core_Routine_029(BH_FE_BTN_DPAD_DOWN, 0);
    if ((gBhState_0025 & BH_FE_BTN_DPAD_DOWN) != 0U) {
        origin->y = (s16)(origin->y - BH_FE_ORIGIN_STEP);
    }

    Core_Routine_029(BH_FE_BTN_DPAD_LEFT, 0);
    if ((gBhState_0025 & BH_FE_BTN_DPAD_LEFT) != 0U) {
        origin->x = (s16)(origin->x - BH_FE_ORIGIN_STEP);
    }

    Core_Routine_029(BH_FE_BTN_DPAD_RIGHT, 0);
    if ((gBhState_0025 & BH_FE_BTN_DPAD_RIGHT) != 0U) {
        origin->x = (s16)(origin->x + BH_FE_ORIGIN_STEP);
    }

    Core_Routine_029(BH_FE_BTN_C_UP, 0);
    if ((gBhState_0025 & BH_FE_BTN_C_UP) != 0U) {
        origin->z = (s16)(origin->z + BH_FE_ORIGIN_STEP);
    }

    Core_Routine_029(BH_FE_BTN_C_DOWN, 0);
    if ((gBhState_0025 & BH_FE_BTN_C_DOWN) != 0U) {
        origin->z = (s16)(origin->z - BH_FE_ORIGIN_STEP);
    }
}

void Fe_Task_213(void) {
    void *sprite_pos_raw = &gFeData_0267;
    Vec3f *sprite_pos = sprite_pos_raw;
    u8 sprite_color[3];

    Fe_EmitGfxCmd(BH_FE_G_DL_PIPE_SYNC_HI, 0U);
    Fe_EmitGfxCmd(BH_FE_G_DL_SET_TEX_IMG_HI, Fe_PtrToAddr(gRspSegment_0027) & BH_FE_KSEG0_PHYS_MASK);
    Fe_EmitGfxCmd(BH_FE_G_DL_SET_TILE_LOAD_HI, BH_FE_G_DL_SET_TILE_LOAD_LO);
    Fe_EmitGfxCmd(BH_FE_G_DL_LOAD_SYNC_HI, 0U);
    Fe_EmitGfxCmd(BH_FE_G_DL_LOAD_BLOCK_HI, BH_FE_G_DL_LOAD_BLOCK_LO);
    Fe_EmitGfxCmd(BH_FE_G_DL_PIPE_SYNC_HI, 0U);
    Fe_EmitGfxCmd(BH_FE_G_DL_SET_TILE_DRAW_HI, BH_FE_G_DL_SET_TILE_DRAW_LO);
    Fe_EmitGfxCmd(BH_FE_G_DL_SET_TILE_SIZE_HI, BH_FE_G_DL_SET_TILE_SIZE_LO);
    Fe_EmitGfxCmd(BH_FE_G_DL_PIPE_SYNC_HI, 0U);

    gFeData_0270 = BH_FE_SPRITE_TEX_W;
    gFeData_0271 = BH_FE_SPRITE_TEX_H;

    sprite_pos->x = (f32)gFeData_0243;
    sprite_pos->y = (f32)gFeData_0244;
    sprite_pos->z = (f32)gFeData_0245;

    sprite_color[0] = 0x19U;
    sprite_color[1] = 0xFFU;
    sprite_color[2] = 0x28U;

    gFeData_0268 = Fe_PtrToAddr(sprite_color);
    gFeData_0269 = BH_FE_SPRITE_ALPHA;
    gFeFlt_0038 = BH_FE_SPRITE_SCALE;
    Fe_Task_188();
}

void Fe_Task_214(void) {
    Fe_EmitGfxCmd(BH_FE_G_DL_SP_MTX_HI, Fe_PtrToAddr(&gBhConst_0179) & BH_FE_KSEG0_PHYS_MASK);
    Fe_Task_190();
}

void Fe_Task_215(void) {
    void *delta_raw = &gFeData_0262;
    Vec3f *delta = delta_raw;
    void *base_raw = &gFeData_0263;
    const Vec3f *base = base_raw;

    delta->x = (f32)gFeData_0264 - base->x;
    delta->y = (f32)gFeData_0265 - base->y;
    delta->z = (f32)gFeData_0266 - base->z;

    Fe_Task_186();
    Fe_Task_199();
    Fe_Task_206();
    Fe_Task_207();
    Fe_Task_212();
}
