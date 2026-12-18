/* Bubble, expanding ring, and starburst particle effect updating and display-list rendering. */
#include "game_api.h"
#include "render/hud_and_lighting_state.h"

STATIC_ASSERT(sizeof(BhHudStateColorRgb) == 0x04, "BhHudStateColorRgb must be 4 bytes");
STATIC_ASSERT(sizeof(BhHudStateGfxCmd) == 0x08, "BhHudStateGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhHudStateVtx) == 0x10, "BhHudStateVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhHudStateEffectSlot) == 0x0C, "BhHudStateEffectSlot must be 12 bytes");
STATIC_ASSERT(sizeof(BhHudStateUnitPayload) == 0x14, "BhHudStateUnitPayload must be 20 bytes");
STATIC_ASSERT(sizeof(BhHudStateUnit) == 0x1C, "BhHudStateUnit must be 28 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *BhHls_AddrToPtr(u32 addr) {
    BhHudStateAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without casts. */
static u32 BhHls_PtrToAddr(const void *ptr) {
    BhHudStateAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base array of 0x1C-byte shared effect units at gArenaWork_0024. */
static BhHudStateUnit *BhHls_GetUnits(void) {
    void *raw = &gArenaWork_0024;

    return raw;
}

/* Returns the base array of 0x0C-byte dynamic effect slots at gArenaWork_0364. */
static BhHudStateEffectSlot *BhHls_GetDynEffects(void) {
    void *raw = &gArenaWork_0364;

    return raw;
}

/* Emits one 64-bit RSP/RDP display list command into gBhState_0023. */
static void BhHls_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhHls_AddrToPtr(gBhState_0023);
    BhHudStateGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhHudStateGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Emits an IA8 texture TMEM load and tile setup sequence ending with PipeSync. */
static void BhHls_EmitIa8TileSetup(u32 timg_phys, u32 loadblock_w1, u32 draw_cmd, u32 tilesize_w1) {
    BhHls_EmitGfxCmd(BH_HLS_DL_SETTIMG_IA8, timg_phys);
    BhHls_EmitGfxCmd(BH_HLS_DL_SETTILE_LOAD_IA8, BH_HLS_DL_SETTILE_LOAD_W1);
    BhHls_EmitGfxCmd(BH_HLS_DL_LOADSYNC, 0U);
    BhHls_EmitGfxCmd(BH_HLS_DL_LOADBLOCK, loadblock_w1);
    BhHls_EmitGfxCmd(BH_HLS_DL_PIPESYNC, 0U);
    BhHls_EmitGfxCmd(draw_cmd, BH_HLS_DL_SETTILE_DRAW_W1);
    BhHls_EmitGfxCmd(BH_HLS_DL_SETTILESIZE, tilesize_w1);
    BhHls_EmitGfxCmd(BH_HLS_DL_PIPESYNC, 0U);
}

/* Emits TLUT load and 32x32 CI8 texture setup commands ending with PipeSync. */
static void BhHls_EmitCi8TileSetup(u32 tlut_addr, u32 tex_phys) {
    BhHls_EmitGfxCmd(BH_HLS_DL_PIPESYNC, 0U);
    BhHls_EmitGfxCmd(BH_HLS_DL_SETCOMBINE_FULL_W0, BH_HLS_DL_SETCOMBINE_CI8_W1);
    BhHls_EmitGfxCmd(BH_HLS_DL_PIPESYNC, 0U);
    BhHls_EmitGfxCmd(BH_HLS_DL_SETOTHERMODE_H_TLUT, BH_HLS_DL_TLUT_ENABLE_W1);
    BhHls_EmitGfxCmd(BH_HLS_DL_SETTIMG_RGBA16, tlut_addr);
    BhHls_EmitGfxCmd(BH_HLS_DL_TILESYNC, 0U);
    BhHls_EmitGfxCmd(BH_HLS_DL_SETTILE_TLUT, BH_HLS_DL_SETTILE_TLUT_W1);
    BhHls_EmitGfxCmd(BH_HLS_DL_LOADSYNC, 0U);
    BhHls_EmitGfxCmd(BH_HLS_DL_LOADTLUT, BH_HLS_DL_LOADTLUT_256);
    BhHls_EmitGfxCmd(BH_HLS_DL_PIPESYNC, 0U);
    BhHls_EmitGfxCmd(BH_HLS_DL_SETTIMG_CI8, tex_phys);
    BhHls_EmitGfxCmd(BH_HLS_DL_SETTILE_LOAD_CI8, BH_HLS_DL_SETTILE_LOAD_W1);
    BhHls_EmitGfxCmd(BH_HLS_DL_LOADSYNC, 0U);
    BhHls_EmitGfxCmd(BH_HLS_DL_LOADBLOCK, BH_HLS_DL_LOADBLOCK_32X32_CI8);
    BhHls_EmitGfxCmd(BH_HLS_DL_PIPESYNC, 0U);
    BhHls_EmitGfxCmd(BH_HLS_DL_SETTILE_DRAW_CI8, BH_HLS_DL_SETTILE_DRAW_W1);
    BhHls_EmitGfxCmd(BH_HLS_DL_SETTILESIZE, BH_HLS_DL_SETTILESIZE_32X32);
    BhHls_EmitGfxCmd(BH_HLS_DL_PIPESYNC, 0U);
}

/* Writes one F3DEX vertex with zero flag field into an expanding ring quad. */
static void BhHls_WriteRingVtx(
    BhHudStateVtx *dst,
    s16 x,
    s16 y,
    s16 z,
    s16 s,
    s16 t,
    u8 r,
    u8 g,
    u8 b,
    u8 a
) {
    dst->x = x;
    dst->y = y;
    dst->z = z;
    dst->flag = 0U;
    dst->s = s;
    dst->t = t;
    dst->r = r;
    dst->g = g;
    dst->b = b;
    dst->a = a;
}

/* Updates an existing bubble/splash unit's position, tint, scale, and blink variant. */
void HudAnd_037(s16 pos_x, s16 pos_y, s16 pos_z, u8 intensity, s16 unit_idx, s32 variant) {
    if ((unit_idx != BH_HLS_UNIT_INVALID) && (unit_idx < BH_HLS_UNIT_CAP)) {
        BhHudStateUnit *units = BhHls_GetUnits();
        BhHudStateUnit *unit = &units[unit_idx];

        if ((unit->flags & BH_HLS_UNIT_FLAG_ACTIVE) != 0U) {
            u8 clamped_intensity = (intensity == 0U) ? 1U : intensity;
            u8 tex_idx = unit->data.bubble.tex_idx;

            unit->data.bubble.pos_x = pos_x;
            unit->data.bubble.pos_y = pos_y;
            unit->data.bubble.pos_z = pos_z;
            unit->data.bubble.color_r = (u8)((Core_Routine_037() % BH_HLS_BUBBLE_RGB_MOD) + BH_HLS_BUBBLE_RGB_BASE);
            unit->data.bubble.color_g = (u8)((Core_Routine_037() % BH_HLS_BUBBLE_RGB_MOD) + BH_HLS_BUBBLE_RGB_BASE);
            unit->data.bubble.color_b = (u8)((Core_Routine_037() % BH_HLS_BUBBLE_RGB_MOD) + BH_HLS_BUBBLE_RGB_BASE);
            unit->scale = (s16)clamped_intensity;

            if ((tex_idx == BH_HLS_BUBBLE_TYPE_LARGE_A) ||
                (((s32)tex_idx >= BH_HLS_BUBBLE_TYPE_LARGE_MIN) && ((s32)tex_idx < BH_HLS_BUBBLE_TYPE_LARGE_MAX))) {
                unit->scale = (s16)(unit->scale * 2);
                unit->data.bubble.pos_y = (s16)(unit->data.bubble.pos_y + BH_HLS_BUBBLE_LARGE_Y_BIAS);
            }

            unit->data.bubble.height_offset = (u8)((clamped_intensity * 4U) - 1U);
            unit->data.bubble.blink_period = (u8)variant;
            return;
        }
    }

    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
    osSyncPrintf("** WARNING: tried to update a bubble effect that doesn't exist! **\n");
}

/* Advances color pulsing and animation frames for all active bubble/splash units. */
void HudAnd_038(void) {
    BhHudStateUnit *units = BhHls_GetUnits();
    s16 cur_idx = gArenaWork_0377;

    if ((cur_idx == BH_HLS_UNIT_LIST_TAIL) || (cur_idx == BH_HLS_UNIT_LIST_EMPTY)) {
        PlayerControl_068(BH_HLS_PERM_SLOT_BUBBLE, BH_HLS_POOL_PERMANENT);
        return;
    }

    while ((cur_idx != BH_HLS_UNIT_LIST_TAIL) && (cur_idx != BH_HLS_UNIT_LIST_EMPTY)) {
        BhHudStateUnit *unit = &units[cur_idx];
        u8 next_frame;

        unit->data.bubble.color_r = (u8)((Core_Routine_037() % BH_HLS_BUBBLE_PULSE_MOD) + BH_HLS_BUBBLE_PULSE_BASE);
        next_frame = (u8)(unit->data.bubble.anim_frame + 1U);
        unit->data.bubble.color_g = (u8)((Core_Routine_037() % BH_HLS_BUBBLE_PULSE_MOD) + BH_HLS_BUBBLE_PULSE_BASE);
        unit->data.bubble.color_b = BH_HLS_RGB_MAX;
        unit->data.bubble.anim_frame = next_frame;
        if (next_frame >= BH_HLS_BUBBLE_ANIM_FRAMES) {
            unit->data.bubble.anim_frame = 0U;
        }

        cur_idx = unit->next_idx;
    }
}

/* Renders visible bubble/splash ground shadows, animated rings, and CI8 icons. */
void HudAnd_039(void) {
    BhHudStateUnit *units = BhHls_GetUnits();
    void *tex_table_raw = &gGameData_0199;
    u32 *tex_table = tex_table_raw;
    s16 cur_idx;

    if ((gArenaWork_0412 >= BH_HLS_MAX_VTX_BUDGET) || (gArenaWork_0411 == BH_HLS_LOAD_HIGH)) {
        return;
    }

    gArenaWork_0359 = BH_HLS_BUBBLE_TILE_DIM;
    gArenaWork_0360 = BH_HLS_BUBBLE_TILE_DIM;
    cur_idx = gArenaWork_0377;

    while ((cur_idx != BH_HLS_UNIT_LIST_TAIL) && (cur_idx != BH_HLS_UNIT_LIST_EMPTY)) {
        BhHudStateUnit *unit = &units[cur_idx];
        u8 blink_period = unit->data.bubble.blink_period;

        if ((blink_period == 0U) ||
            ((gBhState_0017 % (u32)(blink_period * 2U)) >= (u32)blink_period)) {
            s16 world_x = (s16)(unit->data.bubble.pos_x * 4);
            s16 world_z = (s16)(unit->data.bubble.pos_z * 4);

            if (PlayerControl_021(
                    world_x,
                    world_z,
                    (u16)unit->scale,
                    (s16)(s32)(gBhConstFlt_0062 * BH_HLS_WORLD_SCALE),
                    (s16)(s32)(gBhConstFlt_0064 * BH_HLS_WORLD_SCALE),
                    BH_HLS_CAM_YAW_OFFSET - (s32)gBhState_0416) != 0) {
                s16 elevated_y = (s16)((unit->data.bubble.pos_y +
                                        ((s32)unit->data.bubble.height_offset / BH_HLS_BUBBLE_RISE_DIV)) * 4);
                u32 shadow_phys = BhHls_PtrToAddr(gRspSegment_0026) & BH_HLS_K0_PHYS_MASK;
                u32 ring_offset = (u32)unit->data.bubble.anim_frame << BH_HLS_BUBBLE_TEX_SHIFT;
                u32 ring_phys = BhHls_PtrToAddr(&gRspSegment_0024[ring_offset]) & BH_HLS_K0_PHYS_MASK;
                u32 icon_phys = tex_table[unit->data.bubble.tex_idx] & BH_HLS_K0_PHYS_MASK;

                /* Ground-projected shadow disc. */
                BhHls_EmitGfxCmd(BH_HLS_DL_PIPESYNC, 0U);
                BhHls_EmitGfxCmd(BH_HLS_DL_SETCOMBINE_IA8_W0, BH_HLS_DL_SETCOMBINE_IA8_W1);
                BhHls_EmitGfxCmd(BH_HLS_DL_PIPESYNC, 0U);
                BhHls_EmitIa8TileSetup(
                    shadow_phys,
                    BH_HLS_DL_LOADBLOCK_32X32_IA8,
                    BH_HLS_DL_SETTILE_DRAW_IA8_32,
                    BH_HLS_DL_SETTILESIZE_32X32);

                gBhConstFlt_0103 = (f32)world_x;
                gBhConstFlt_0104 = (f32)((PlayerControl_012(world_x, world_z) >> 8) + BH_HLS_BUBBLE_SHADOW_Y_LIFT);
                gBhConstFlt_0105 = (f32)world_z;
                gArenaWork_0357 = BhHls_PtrToAddr(&gArenaWork_0349);
                gBhConstFlt_0106 = (f32)(unit->scale >> 2);
                gArenaWork_0358 = BH_HLS_BUBBLE_SHADOW_ALPHA;
                DestructiblesAnd_005();

                /* Animated IA8 bubble ring billboard. */
                BhHls_EmitIa8TileSetup(
                    ring_phys,
                    BH_HLS_DL_LOADBLOCK_32X32_IA8,
                    BH_HLS_DL_SETTILE_DRAW_IA8_32,
                    BH_HLS_DL_SETTILESIZE_32X32);

                gBhConstFlt_0103 = (f32)world_x;
                gBhConstFlt_0104 = (f32)elevated_y;
                gBhConstFlt_0105 = (f32)world_z;
                BhHls_EmitGfxCmd(BH_HLS_DL_SETPRIMCOLOR, BH_HLS_DL_SETPRIMCOLOR_BLK_W1);
                gArenaWork_0357 = BhHls_PtrToAddr(&unit->data.bubble.color_r);
                gBhConstFlt_0106 = (f32)((f64)(f32)unit->scale * BH_HLS_BUBBLE_RING_SCALE);
                gArenaWork_0358 = BH_HLS_RGB_MAX;
                DestructiblesAnd_006();

                /* CI8 paletted pickup/bubble icon billboard. */
                BhHls_EmitCi8TileSetup(BhHls_PtrToAddr(gRspSegment_0031), icon_phys);

                gBhConstFlt_0103 = (f32)world_x;
                gBhConstFlt_0104 = (f32)elevated_y;
                gBhConstFlt_0105 = (f32)world_z;
                gArenaWork_0357 = BhHls_PtrToAddr(&gArenaWork_0349);
                gBhConstFlt_0106 = (f32)((f64)(f32)unit->scale * BH_HLS_BUBBLE_ICON_SCALE);
                DestructiblesAnd_006();

                BhHls_EmitGfxCmd(BH_HLS_DL_PIPESYNC, 0U);
                BhHls_EmitGfxCmd(BH_HLS_DL_SETOTHERMODE_H_TLUT, 0U);
                gArenaWork_0412 = (s16)(gArenaWork_0412 + BH_HLS_BUBBLE_VTX_STEP);
            }
        }

        cur_idx = unit->next_idx;
    }
}

/* Pops a bubble unit with an upward burst of dark sparks and returns it to the pool. */
void HudAnd_040(s16 unit_idx) {
    if ((unit_idx < BH_HLS_UNIT_CAP) && (unit_idx != BH_HLS_UNIT_INVALID)) {
        BhHudStateUnit *units = BhHls_GetUnits();
        BhHudStateUnit *unit = &units[unit_idx];

        HudAnd_011(
            (s16)(unit->data.bubble.pos_x * 4),
            (s16)((unit->data.bubble.pos_y * 4) + BH_HLS_BUBBLE_POP_Y_OFFSET),
            (s16)(unit->data.bubble.pos_z * 4),
            0,
            BH_HLS_BUBBLE_POP_DIR_Y,
            0,
            BH_HLS_BUBBLE_POP_SPARK_SPEED,
            BH_HLS_BUBBLE_POP_SPARK_SPREAD,
            BH_HLS_BUBBLE_POP_SPARK_COUNT,
            BH_HLS_BUBBLE_POP_SPARK_SIZE,
            0U,
            0U,
            0U);
        PlayerControl_076(unit_idx, BH_HLS_PERM_SLOT_BUBBLE, BH_HLS_POOL_PERMANENT);
    }
}

/* Spawns an expanding or contracting ring effect unit using the current preset color. */
void HudAnd_041(s16 scale, s16 pos_x, s16 pos_y, s16 pos_z, u8 reverse_flag) {
    s16 unit_idx = PlayerControl_072(BH_HLS_PERM_SLOT_RING, BH_HLS_POOL_PERMANENT);

    if (unit_idx != BH_HLS_UNIT_INVALID) {
        BhHudStateUnit *units = BhHls_GetUnits();
        BhHudStateUnit *unit = &units[unit_idx];
        void *color_raw = &gGameData_0206;
        const BhHudStateColorRgb *preset = color_raw;

        unit->data.ring.alpha_a = 0U;
        unit->data.ring.alpha_b = 0U;
        unit->data.ring.reverse = reverse_flag;
        unit->scale = scale;
        unit->data.ring.pos_x = pos_x;
        unit->data.ring.pos_y = pos_y;
        unit->data.ring.pos_z = pos_z;
        unit->data.ring.color_r = preset->r;
        unit->data.ring.color_g = preset->g;
        unit->data.ring.color_b = preset->b;
        unit->data.ring.phase = (reverse_flag == 0U) ? 0 : BH_HLS_RING_REVERSE_PHASES;
    }
}

/* Advances lifecycle phase and dual-band alpha fade for all active ring units. */
void HudAnd_042(s8 unused_arg) {
    BhHudStateUnit *units = BhHls_GetUnits();
    s16 cur_idx = gArenaWork_0379;
    s32 expire_pending = FALSE;

    (void)unused_arg;

    if ((cur_idx == BH_HLS_UNIT_LIST_TAIL) || (cur_idx == BH_HLS_UNIT_LIST_EMPTY)) {
        PlayerControl_068(BH_HLS_PERM_SLOT_RING, BH_HLS_POOL_PERMANENT);
        return;
    }

    while ((cur_idx != BH_HLS_UNIT_LIST_TAIL) && (cur_idx != BH_HLS_UNIT_LIST_EMPTY)) {
        BhHudStateUnit *unit = &units[cur_idx];
        s32 freed_current = FALSE;
        s32 dir;
        s8 phase;

        if (unit->data.ring.reverse == 0U) {
            dir = 1;
            unit->data.ring.phase = (s8)(unit->data.ring.phase + 1);
            if (unit->data.ring.phase >= BH_HLS_RING_REVERSE_PHASES) {
                expire_pending = TRUE;
            }
        } else {
            dir = -1;
            unit->data.ring.phase = (s8)(unit->data.ring.phase - 1);
            if (unit->data.ring.phase <= 0) {
                expire_pending = TRUE;
            }
        }

        if (expire_pending != FALSE) {
            s16 next_idx = unit->next_idx;

            PlayerControl_076(cur_idx, BH_HLS_PERM_SLOT_RING, BH_HLS_POOL_PERMANENT);
            cur_idx = next_idx;
            freed_current = TRUE;
        }

        phase = unit->data.ring.phase;
        if (phase < BH_HLS_RING_PHASE_Q1) {
            unit->data.ring.alpha_a = (u8)(unit->data.ring.alpha_a + (dir * BH_HLS_RING_ALPHA_STEP));
        } else if (phase < BH_HLS_RING_PHASE_Q2) {
            unit->data.ring.alpha_b = (u8)(unit->data.ring.alpha_b + (dir * BH_HLS_RING_ALPHA_STEP));
        } else if (phase < BH_HLS_RING_PHASE_Q3) {
            unit->data.ring.alpha_a = (u8)(unit->data.ring.alpha_a - (dir * BH_HLS_RING_ALPHA_STEP));
        } else {
            unit->data.ring.alpha_b = (u8)(unit->data.ring.alpha_b - (dir * BH_HLS_RING_ALPHA_STEP));
        }

        if (freed_current == FALSE) {
            cur_idx = unit->next_idx;
        }
    }
}

/* Emits display list vertices and quads for all active expanding ring effects. */
void HudAnd_043(void) {
    BhHudStateUnit *units = BhHls_GetUnits();
    void *diag_a_raw = &gArenaWork_0344;
    const Vec3f *diag_a = diag_a_raw;
    void *diag_b_raw = &gArenaWork_0345;
    const Vec3f *diag_b = diag_b_raw;
    void *preset_raw = &gGameData_0206;
    u8 *preset_rgb = preset_raw;
    s16 cur_idx = gArenaWork_0379;

    BhHls_EmitGfxCmd(BH_HLS_DL_PIPESYNC, 0U);
    BhHls_EmitGfxCmd(BH_HLS_DL_SETCOMBINE_IA8_W0, BH_HLS_DL_SETCOMBINE_IA8_W1);
    BhHls_EmitIa8TileSetup(
        BhHls_PtrToAddr(gRspSegment_0064) & BH_HLS_K0_PHYS_MASK,
        BH_HLS_DL_LOADBLOCK_32X16_IA8,
        BH_HLS_DL_SETTILE_DRAW_IA8_32,
        BH_HLS_DL_SETTILESIZE_32X16);

    while ((cur_idx != BH_HLS_UNIT_LIST_TAIL) && (cur_idx != BH_HLS_UNIT_LIST_EMPTY)) {
        BhHudStateUnit *unit = &units[cur_idx];
        s16 abs_scale = (unit->scale < 0) ? (s16)(-unit->scale) : unit->scale;
        f32 radius;
        f32 ax;
        f32 ay;
        f32 az;
        f32 bx;
        f32 bz;
        void *vtx_raw;
        BhHudStateVtx *vtx;
        u32 vtx_phys;
        f32 base_x;
        f32 base_y;
        f32 base_z;
        f32 half_scale;
        s16 land_xz[2];

        BhHls_EmitGfxCmd(BH_HLS_DL_PIPESYNC, 0U);

        if (unit->data.ring.phase < BH_HLS_RING_GROW_END) {
            radius = (f32)abs_scale * ((f32)unit->data.ring.phase / BH_HLS_RING_GROW_DIV) * BH_HLS_RING_GROW_GAIN;
        } else {
            radius = (f32)abs_scale -
                     (((f32)(unit->data.ring.phase - BH_HLS_RING_GROW_END) / BH_HLS_RING_SHRINK_DIV) *
                      BH_HLS_RING_SHRINK_GAIN);
        }

        ax = radius * diag_a->x;
        ay = radius * diag_a->y;
        az = radius * diag_a->z;
        bx = radius * diag_b->x;
        bz = radius * diag_b->z;

        vtx_raw = BhHls_AddrToPtr(gBhState_0040);
        vtx = vtx_raw;
        vtx_phys = gBhState_0040 & BH_HLS_K0_PHYS_MASK;
        gBhState_0040 += (u32)(BH_HLS_VTX_PER_QUAD * (s32)sizeof(BhHudStateVtx));

        base_x = (f32)unit->data.ring.pos_x;
        base_y = (f32)unit->data.ring.pos_y;
        base_z = (f32)unit->data.ring.pos_z;
        half_scale = (f32)(unit->scale >> 1);

        BhHls_WriteRingVtx(
            &vtx[0],
            (s16)(s32)(base_x + ax),
            (s16)(s32)(base_y + ay + BH_HLS_RING_TOP_Y_BIAS),
            (s16)(s32)(base_z + az),
            0,
            0,
            unit->data.ring.color_r,
            unit->data.ring.color_g,
            unit->data.ring.color_b,
            unit->data.ring.alpha_a);
        BhHls_WriteRingVtx(
            &vtx[1],
            (s16)(s32)(base_x + bx),
            (s16)(s32)(base_y + ay + BH_HLS_RING_TOP_Y_BIAS),
            (s16)(s32)(base_z + bz),
            BH_HLS_RING_TEX_S_MAX,
            0,
            unit->data.ring.color_r,
            unit->data.ring.color_g,
            unit->data.ring.color_b,
            unit->data.ring.alpha_a);
        BhHls_WriteRingVtx(
            &vtx[2],
            (s16)(s32)(base_x - ax),
            (s16)(s32)(half_scale + (base_y - ay)),
            (s16)(s32)(base_z - az),
            BH_HLS_RING_TEX_S_MAX,
            BH_HLS_RING_TEX_T_MAX,
            unit->data.ring.color_r,
            unit->data.ring.color_g,
            unit->data.ring.color_b,
            unit->data.ring.alpha_b);
        BhHls_WriteRingVtx(
            &vtx[3],
            (s16)(s32)(base_x - bx),
            (s16)(s32)(half_scale + (base_y - (radius * diag_b->y))),
            (s16)(s32)(base_z - bz),
            0,
            BH_HLS_RING_TEX_T_MAX,
            unit->data.ring.color_r,
            unit->data.ring.color_g,
            unit->data.ring.color_b,
            unit->data.ring.alpha_b);

        BhHls_EmitGfxCmd(BH_HLS_DL_VTX_4, vtx_phys);
        BhHls_EmitGfxCmd(BH_HLS_DL_TRI2, BH_HLS_DL_TRI2_QUAD_W1);

        land_xz[0] = unit->data.ring.pos_x;
        land_xz[1] = unit->data.ring.pos_z;
        if (unit->data.ring.phase == BH_HLS_RING_SPAWN_PHASE) {
            PlayerControl_024(
                land_xz,
                BH_HLS_RING_LAND_P1,
                BH_HLS_RING_LAND_P2,
                BH_HLS_RGB_MAX,
                preset_rgb,
                BH_HLS_RING_LAND_P5,
                BH_HLS_RING_LAND_P6,
                0U);
        }

        cur_idx = unit->next_idx;
    }

    gArenaWork_0412 = (s16)(gArenaWork_0412 + (gArenaWork_0378 * BH_HLS_VTX_PER_QUAD));
}

/* Spawns a white starburst sparkle particle with randomized offset and trailing sparks. */
s16 HudAnd_044(s16 scale, s16 spread, u8 lifetime, s16 pos_x, s16 pos_y, s16 pos_z) {
    s16 unit_idx = PlayerControl_072(BH_HLS_PERM_SLOT_STAR, BH_HLS_POOL_PERMANENT);

    if (unit_idx != BH_HLS_UNIT_INVALID) {
        BhHudStateUnit *units = BhHls_GetUnits();
        BhHudStateUnit *unit = &units[unit_idx];
        s32 half_spread = spread / 2;
        s8 vel_x;
        s8 vel_z;
        u16 rng_vy;
        u16 rng_spread;

        unit->scale = scale;
        unit->data.star.pos_x = (s16)(((Core_Routine_037() % spread) + pos_x) - half_spread);
        unit->data.star.pos_y = (s16)(((Core_Routine_037() % spread) + pos_y) - half_spread);
        unit->data.star.pos_z = (s16)(((Core_Routine_037() % spread) + pos_z) - half_spread);
        unit->data.star.color_r = BH_HLS_RGB_MAX;
        unit->data.star.color_g = BH_HLS_RGB_MAX;
        unit->data.star.color_b = BH_HLS_RGB_MAX;
        unit->data.star.flags_12 = spread;
        unit->data.star.frame_idx = (u8)(Core_Routine_037() % (s32)BH_HLS_STAR_FRAME_COUNT);
        unit->data.star.lifetime = lifetime;

        vel_x = (s8)((Core_Routine_037() % BH_HLS_STAR_VEL_MOD) + BH_HLS_STAR_VEL_BASE);
        vel_z = (s8)((Core_Routine_037() % BH_HLS_STAR_VEL_MOD) + BH_HLS_STAR_VEL_BASE);
        if ((Core_Routine_037() % BH_HLS_STAR_SIGN_MOD) < BH_HLS_STAR_SIGN_THRESH) {
            vel_x = (s8)(-vel_x);
        }
        if ((Core_Routine_037() % BH_HLS_STAR_SIGN_MOD) < BH_HLS_STAR_SIGN_THRESH) {
            vel_z = (s8)(-vel_z);
        }

        rng_vy = (u16)Core_Routine_037();
        rng_spread = (u16)Core_Routine_037();
        HudAnd_011(
            pos_x,
            pos_y,
            pos_z,
            vel_x,
            (s8)(((s32)rng_vy % BH_HLS_STAR_SPARK_VY_MOD) + BH_HLS_STAR_SPARK_VY_BASE),
            vel_z,
            BH_HLS_STAR_SPARK_SPEED,
            (u8)(((s32)rng_spread % BH_HLS_STAR_SPARK_SPREAD_MOD) + BH_HLS_STAR_SPARK_SPREAD_BASE),
            (u8)((Core_Routine_037() % BH_HLS_STAR_SPARK_COUNT_MOD) + BH_HLS_STAR_SPARK_COUNT_BASE),
            BH_HLS_STAR_SPARK_SIZE,
            BH_HLS_STAR_SPARK_R,
            BH_HLS_STAR_SPARK_G,
            BH_HLS_RGB_MAX);
    }

    return unit_idx;
}

/* Spawns a short-lived starburst sparkle burst marked with the 0x80 drift flag. */
void HudAnd_045(s16 pos_x, s16 pos_y, s16 pos_z) {
    u8 lifetime = (u8)((Core_Routine_037() % BH_HLS_STAR_BURST_LIFE_MOD) + BH_HLS_STAR_BURST_LIFE_BASE);
    s16 unit_idx = HudAnd_044(
        BH_HLS_STAR_BURST_SCALE,
        BH_HLS_STAR_BURST_SPREAD,
        lifetime,
        pos_x,
        pos_y,
        pos_z);

    if (unit_idx != BH_HLS_UNIT_INVALID) {
        BhHudStateUnit *units = BhHls_GetUnits();
        BhHudStateUnit *unit = &units[unit_idx];

        unit->data.star.flags_12 = (s16)(unit->data.star.flags_12 | BH_HLS_STAR_FLAG_DRIFT);
    }
}

/* Advances lifetimes, twinkling colors, and sprite frames for all starburst particles. */
void HudAnd_046(void) {
    BhHudStateUnit *units = BhHls_GetUnits();
    void *drift_raw = &gArenaWork_0414;
    const Vec3s *drift = drift_raw;
    s16 cur_idx = gArenaWork_0381;

    if ((cur_idx == BH_HLS_UNIT_LIST_TAIL) || (cur_idx == BH_HLS_UNIT_LIST_EMPTY)) {
        PlayerControl_068(BH_HLS_PERM_SLOT_STAR, BH_HLS_POOL_PERMANENT);
        return;
    }

    while ((cur_idx != BH_HLS_UNIT_LIST_TAIL) && (cur_idx != BH_HLS_UNIT_LIST_EMPTY)) {
        BhHudStateUnit *unit = &units[cur_idx];

        unit->data.star.lifetime = (u8)(unit->data.star.lifetime - 1U);
        if (unit->data.star.lifetime == 0U) {
            s16 next_idx = unit->next_idx;

            PlayerControl_076(cur_idx, BH_HLS_PERM_SLOT_STAR, BH_HLS_POOL_PERMANENT);
            cur_idx = next_idx;
        } else {
            u8 next_frame;

            /* Preserves retail equality check against 1 (false for bit 0x80). */
            if ((unit->data.star.flags_12 & BH_HLS_STAR_FLAG_DRIFT) == 1) {
                unit->data.star.pos_x = (s16)(unit->data.star.pos_x + drift->x);
                unit->data.star.pos_y = (s16)(unit->data.star.pos_y + drift->y);
                unit->data.star.pos_z = (s16)(unit->data.star.pos_z + drift->z);
            }

            unit->data.star.color_r = (u8)((Core_Routine_037() % BH_HLS_STAR_TWINKLE_MOD) + BH_HLS_STAR_TWINKLE_BASE);
            next_frame = (u8)(unit->data.star.frame_idx + 1U);
            unit->data.star.color_g = (u8)((Core_Routine_037() % BH_HLS_STAR_TWINKLE_MOD) + BH_HLS_STAR_TWINKLE_BASE);
            unit->data.star.color_b = BH_HLS_RGB_MAX;
            unit->data.star.frame_idx = next_frame;
            if (next_frame >= BH_HLS_STAR_FRAME_COUNT) {
                unit->data.star.frame_idx = 0U;
            }

            cur_idx = unit->next_idx;
        }
    }
}

/* Renders all active starburst sparkle billboards offset toward the camera eye. */
void HudAnd_047(void) {
    BhHudStateUnit *units = BhHls_GetUnits();
    void *cam_raw = &gArenaWork_0353;
    const Vec3f *cam_pos = cam_raw;
    s16 cur_idx = gArenaWork_0381;

    gArenaWork_0359 = BH_HLS_STAR_TILE_DIM;
    gArenaWork_0360 = BH_HLS_STAR_TILE_DIM;

    BhHls_EmitGfxCmd(BH_HLS_DL_PIPESYNC, 0U);
    BhHls_EmitGfxCmd(BH_HLS_DL_SETCOMBINE_IA8_W0, BH_HLS_DL_SETCOMBINE_IA8_W1);

    while ((cur_idx != BH_HLS_UNIT_LIST_TAIL) && (cur_idx != BH_HLS_UNIT_LIST_EMPTY)) {
        BhHudStateUnit *unit = &units[cur_idx];
        u32 tex_offset = (u32)unit->data.star.frame_idx << BH_HLS_STAR_TEX_SHIFT;
        u32 tex_phys = BhHls_PtrToAddr(&gRspSegment_0030[tex_offset]) & BH_HLS_K0_PHYS_MASK;
        Vec3f to_cam;

        BhHls_EmitGfxCmd(BH_HLS_DL_PIPESYNC, 0U);
        BhHls_EmitIa8TileSetup(
            tex_phys,
            BH_HLS_DL_LOADBLOCK_16X16_IA8,
            BH_HLS_DL_SETTILE_DRAW_IA8_16,
            BH_HLS_DL_SETTILESIZE_16X16);

        to_cam.x = (cam_pos->x * BH_HLS_WORLD_SCALE) - (f32)unit->data.star.pos_x;
        to_cam.y = (cam_pos->y * BH_HLS_WORLD_SCALE) - (f32)unit->data.star.pos_y;
        to_cam.z = (cam_pos->z * BH_HLS_WORLD_SCALE) - (f32)unit->data.star.pos_z;
        PlayerControl_059(&to_cam.x, &to_cam.x);

        gBhConstFlt_0103 = (f32)unit->data.star.pos_x + (to_cam.x * (f32)unit->data.star.flags_12);
        gBhConstFlt_0104 = (f32)unit->data.star.pos_y + (to_cam.y * (f32)unit->data.star.flags_12);
        gBhConstFlt_0105 = (f32)unit->data.star.pos_z + (to_cam.z * (f32)unit->data.star.flags_12);
        gArenaWork_0358 = BH_HLS_RGB_MAX;
        gBhConstFlt_0106 = (f32)unit->scale;
        gArenaWork_0357 = BhHls_PtrToAddr(&unit->data.star.color_r);
        DestructiblesAnd_006();

        cur_idx = unit->next_idx;
    }

    gArenaWork_0412 = (s16)(gArenaWork_0412 + (gArenaWork_0380 * BH_HLS_STAR_VTX_STEP));
}

/* Allocates one dynamic spark child particle inheriting emitter position and jittered velocity. */
void HudAnd_048(s32 effect_id_raw) {
    u8 effect_id = (u8)((u32)effect_id_raw & BH_HLS_BYTE_MASK);
    BhHudStateEffectSlot *dyn_effects = BhHls_GetDynEffects();
    s16 head_idx = dyn_effects[effect_id].head_unit;
    s16 unit_idx = PlayerControl_072(effect_id, BH_HLS_POOL_DYNAMIC);

    if (unit_idx != BH_HLS_UNIT_INVALID) {
        BhHudStateUnit *units = BhHls_GetUnits();
        BhHudStateUnit *unit = &units[unit_idx];
        BhHudStateUnit *head = &units[head_idx];
        s32 jitter_z;

        unit->scale = (s16)((Core_Routine_037() % BH_HLS_SPARK_SCALE_MOD) + BH_HLS_SPARK_SCALE_BASE);
        unit->data.spark_child.color_r = BH_HLS_RGB_MAX;
        unit->data.spark_child.color_g = BH_HLS_RGB_MAX;
        unit->data.spark_child.color_b = BH_HLS_RGB_MAX;
        unit->data.spark_child.color_a = BH_HLS_RGB_MAX;
        unit->data.spark_child.pos_x = head->data.spark_head.pos_x;
        unit->data.spark_child.pos_y = head->data.spark_head.pos_y;
        unit->data.spark_child.pos_z = head->data.spark_head.pos_z;
        unit->data.spark_child.vel_x = (s8)(((Core_Routine_037() % BH_HLS_SPARK_VEL_JITTER_MOD) +
                                             head->data.spark_head.vel_x) -
                                            BH_HLS_SPARK_VEL_JITTER_BIAS);
        unit->data.spark_child.vel_y = (s8)(((Core_Routine_037() % BH_HLS_SPARK_VEL_JITTER_MOD) +
                                             head->data.spark_head.vel_y) -
                                            BH_HLS_SPARK_VEL_JITTER_BIAS);
        jitter_z = Core_Routine_037() % BH_HLS_SPARK_VEL_JITTER_MOD;
        unit->data.spark_child.mode = 0U;
        unit->data.spark_child.vel_z = (s8)((jitter_z + head->data.spark_head.vel_z) - BH_HLS_SPARK_VEL_JITTER_BIAS);
    }
}
