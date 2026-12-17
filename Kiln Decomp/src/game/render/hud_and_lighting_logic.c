/* Beam trail, triple-spinner projectile trail, and ribbon particle effect updating and display-list rendering. */
#include "game_api.h"
#include "render/hud_and_lighting_logic.h"

STATIC_ASSERT(sizeof(BhHlgColorRgb) == 0x03, "BhHlgColorRgb must be 3 bytes");
STATIC_ASSERT(sizeof(BhHlgGfxCmd) == 0x08, "BhHlgGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhHlgVtx) == 0x10, "BhHlgVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhHlgEffectSlot) == 0x0C, "BhHlgEffectSlot must be 12 bytes");
STATIC_ASSERT(sizeof(BhHlgUnitPayload) == 0x14, "BhHlgUnitPayload must be 20 bytes");
STATIC_ASSERT(sizeof(BhHlgEffectUnit) == 0x1C, "BhHlgEffectUnit must be 28 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without pointer casts. */
static void *BhHlg_AddrToPtr(u32 addr) {
    BhHlgAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without pointer casts. */
static u32 BhHlg_PtrToAddr(void *ptr) {
    BhHlgAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base pointer to the 400-slot effect unit pool at gArenaWork_0024. */
static BhHlgEffectUnit *BhHlg_GetUnits(void) {
    void *raw = &gArenaWork_0024;

    return raw;
}

/* Returns the base pointer to the 30-slot dynamic effect table at gArenaWork_0364. */
static BhHlgEffectSlot *BhHlg_GetDynEffects(void) {
    void *raw = &gArenaWork_0364;

    return raw;
}

/* Returns the base pointer to the 3-entry RGB color table at gGameData_0210. */
static const BhHlgColorRgb *BhHlg_GetPalette(void) {
    void *raw = &gGameData_0210;

    return raw;
}

/* Emits one 64-bit RSP/RDP display list command into gBhState_0023. */
static void BhHlg_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhHlg_AddrToPtr(gBhState_0023);
    BhHlgGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhHlgGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Emits the 32x32 IA8 TMEM load and tile setup commands after SetCombine. */
static void BhHlg_EmitTextureTileSetup(u32 timg_phys) {
    BhHlg_EmitGfxCmd(BH_HLG_DL_SETTIMG_IA8, timg_phys);
    BhHlg_EmitGfxCmd(BH_HLG_DL_SETTILE_LOAD, BH_HLG_DL_SETTILE_LOAD_W1);
    BhHlg_EmitGfxCmd(BH_HLG_DL_LOADSYNC, 0U);
    BhHlg_EmitGfxCmd(BH_HLG_DL_LOADBLOCK, BH_HLG_DL_LOADBLOCK_32X32);
    BhHlg_EmitGfxCmd(BH_HLG_DL_PIPESYNC, 0U);
    BhHlg_EmitGfxCmd(BH_HLG_DL_SETTILE_DRAW, BH_HLG_DL_SETTILE_DRAW_W1);
    BhHlg_EmitGfxCmd(BH_HLG_DL_SETTILESIZE, BH_HLG_DL_SETTILESIZE_32X32);
}

/* Writes one F3DEX vertex with explicit RGBA channels and zero flag field. */
static void BhHlg_WriteVtx(BhHlgVtx *dst, s16 x, s16 y, s16 z, s16 s, s16 t, u8 r, u8 g, u8 b, u8 a) {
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

/* Computes the XZ trajectory yaw angle for a triple spinner, returning FALSE if both deltas are zero. */
static s32 BhHlg_CalcSpinnerYaw(s8 dx, s8 dz, u16 *out_yaw) {
    if (dx > 0) {
        if (dz > 0) {
            *out_yaw = (u16)(BH_HLG_ANGLE_360_DEG - (s32)Core_Routine_034((f32)(dx / dz)));
        } else if (dz < 0) {
            *out_yaw = (u16)((s32)Core_Routine_034((f32)(dx / dz)) + BH_HLG_ANGLE_180_DEG);
        } else {
            *out_yaw = (u16)(s16)(-BH_HLG_ANGLE_90_DEG);
        }
        return TRUE;
    }

    if (dx < 0) {
        if (dz > 0) {
            *out_yaw = (u16)Core_Routine_034((f32)(dx / dz));
        } else if (dz < 0) {
            *out_yaw = (u16)(BH_HLG_ANGLE_180_DEG - (s32)Core_Routine_034((f32)(dx / dz)));
        } else {
            *out_yaw = (u16)BH_HLG_ANGLE_90_DEG;
        }
        return TRUE;
    }

    if (dz > 0) {
        *out_yaw = 0U;
        return TRUE;
    }

    if (dz < 0) {
        *out_yaw = (u16)(s16)(-BH_HLG_ANGLE_180_DEG);
        return TRUE;
    }

    return FALSE;
}

/* Updates all active beam trail effects in permanent slot 15, advancing age and playing positional audio. */
void HudAnd_097(void) {
    BhHlgEffectUnit *units = BhHlg_GetUnits();
    s16 cur_idx = gArenaWork_0390;

    if ((cur_idx == BH_HLG_LIST_TAIL) || (cur_idx == BH_HLG_LIST_EMPTY)) {
        PlayerControl_068(BH_HLG_FX_SLOT_BEAM, 1);
        return;
    }

    while ((cur_idx != BH_HLG_LIST_TAIL) && (cur_idx != BH_HLG_LIST_EMPTY)) {
        BhHlgEffectUnit *unit = &units[cur_idx];

        unit->data.beam.age = (u8)(unit->data.beam.age + 1U);
        WaveAnd_061(
            unit->data.beam.start_x,
            unit->data.beam.start_y,
            unit->data.beam.start_z,
            BH_HLG_SFX_BEAM_LOOP,
            cur_idx);
        cur_idx = unit->next_idx;
    }
}

/* Renders segmented billboard quads along each active beam trail in permanent slot 15. */
void HudAnd_098(u8 unused_arg) {
    BhHlgEffectUnit *units = BhHlg_GetUnits();
    const BhHlgColorRgb *palette = BhHlg_GetPalette();
    s16 cur_idx = gArenaWork_0390;

    (void)unused_arg;

    while ((cur_idx != BH_HLG_LIST_TAIL) && (cur_idx != BH_HLG_LIST_EMPTY)) {
        BhHlgEffectUnit *unit = &units[cur_idx];
        Vec3f delta;
        f32 dist;

        delta.x = (f32)(unit->data.beam.end_x - unit->data.beam.start_x);
        delta.y = (f32)(unit->data.beam.end_y - unit->data.beam.start_y);
        delta.z = (f32)(unit->data.beam.end_z - unit->data.beam.start_z);
        dist = sqrtf((delta.x * delta.x) + (delta.y * delta.y) + (delta.z * delta.z));

        if (dist != 0.0f) {
            u32 tex_phys = BhHlg_PtrToAddr(gRspSegment_0027) & BH_HLG_K0_PHYS_MASK;
            f64 cos_norm = (f64)(f32)coss((u16)BH_HLG_ANGLE_90_DEG) / BH_HLG_TRIG_UNIT_DIV;
            f64 sin_norm = (f64)(f32)sins((u16)BH_HLG_ANGLE_90_DEG) / BH_HLG_TRIG_UNIT_DIV;
            Vec3f side;
            Vec3f step;
            f32 step_len;
            s32 seg_count;
            s16 half_size;
            Vec3f pos;
            s32 seg_idx;

            side.x = (f32)((sin_norm * (f64)delta.z) + ((f64)delta.x * cos_norm));
            side.y = 0.0f;
            side.z = (f32)(((f64)delta.z * cos_norm) - (sin_norm * (f64)delta.x));
            PlayerControl_059(&side.x, &side.x);
            PlayerControl_059(&delta.x, &step.x);
            PlayerControl_063(BH_HLG_BEAM_STEP_LEN, &step.x, &step.x);
            step_len = sqrtf((step.x * step.x) + (step.y * step.y) + (step.z * step.z));

            BhHlg_EmitGfxCmd(BH_HLG_DL_COMBINE_W0, BH_HLG_DL_COMBINE_W1);
            BhHlg_EmitTextureTileSetup(tex_phys);
            BhHlg_EmitGfxCmd(BH_HLG_DL_PIPESYNC, 0U);

            seg_count = (s32)(u8)(u32)(dist / step_len);
            if (seg_count >= BH_HLG_BEAM_MAX_SEGS_CAP) {
                seg_count = BH_HLG_BEAM_MAX_SEGS;
            }

            half_size = (s16)((seg_count * BH_HLG_BEAM_SIZE_STEP) + BH_HLG_BEAM_SIZE_BASE);
            pos.x = (f32)unit->data.beam.end_x;
            pos.y = (f32)unit->data.beam.end_y;
            pos.z = (f32)unit->data.beam.end_z;

            for (seg_idx = 0; seg_idx < seg_count; seg_idx++) {
                f32 size_f = (f32)half_size;
                const BhHlgColorRgb *color = &palette[seg_idx % BH_HLG_PALETTE_COUNT];
                u8 alpha = (u8)(((seg_idx * (BH_HLG_BEAM_ALPHA_SPAN / seg_count)) + BH_HLG_BEAM_ALPHA_BASE) &
                                BH_HLG_BYTE_MASK);
                void *vtx_raw = BhHlg_AddrToPtr(gBhState_0040);
                BhHlgVtx *vtx = vtx_raw;
                u32 vtx_phys = gBhState_0040 & BH_HLG_K0_PHYS_MASK;
                s16 top_y;
                s16 bot_y;

                gBhState_0040 += (u32)(BH_HLG_VTX_PER_QUAD * (s32)sizeof(BhHlgVtx));
                pos.x -= step.x;
                pos.y -= step.y;
                pos.z -= step.z;

                top_y = (s16)(s32)(size_f + pos.y);
                bot_y = (s16)(s32)(pos.y - size_f);

                BhHlg_WriteVtx(
                    &vtx[0],
                    (s16)(s32)((size_f * side.x) + pos.x),
                    top_y,
                    (s16)(s32)((size_f * side.z) + pos.z),
                    0,
                    0,
                    color->r,
                    color->g,
                    color->b,
                    alpha);
                BhHlg_WriteVtx(
                    &vtx[1],
                    (s16)(s32)(pos.x - (size_f * side.x)),
                    top_y,
                    (s16)(s32)(pos.z - (size_f * side.z)),
                    BH_HLG_QUAD_TC_MAX,
                    0,
                    color->r,
                    color->g,
                    color->b,
                    alpha);
                BhHlg_WriteVtx(
                    &vtx[2],
                    (s16)(s32)(pos.x - (size_f * side.x)),
                    bot_y,
                    (s16)(s32)(pos.z - (size_f * side.z)),
                    BH_HLG_QUAD_TC_MAX,
                    BH_HLG_QUAD_TC_MAX,
                    color->r,
                    color->g,
                    color->b,
                    alpha);
                BhHlg_WriteVtx(
                    &vtx[3],
                    (s16)(s32)((size_f * side.x) + pos.x),
                    bot_y,
                    (s16)(s32)((size_f * side.z) + pos.z),
                    0,
                    BH_HLG_QUAD_TC_MAX,
                    color->r,
                    color->g,
                    color->b,
                    alpha);

                BhHlg_EmitGfxCmd(BH_HLG_DL_VTX_4, vtx_phys);
                BhHlg_EmitGfxCmd(BH_HLG_DL_TRI2_0246, BH_HLG_DL_TRI2_0462_W1);

                half_size = (s16)(half_size - BH_HLG_BEAM_SIZE_STEP);
                if (half_size <= 0) {
                    half_size = 1;
                }
            }
        }

        cur_idx = unit->next_idx;
    }
}

/* Allocates and initializes a triple-spinner effect pair and its three ribbon trail slots. */
s16 HudAnd_099(s16 pos_x, s16 pos_y, s16 pos_z, u8 color_r, u8 color_g, u8 color_b) {
    s16 head_idx = PlayerControl_075((u8)BH_HLG_FX_SLOT_SPINNER, 1);

    if (head_idx != BH_HLG_UNIT_INVALID) {
        BhHlgEffectUnit *units = BhHlg_GetUnits();
        BhHlgEffectUnit *head = &units[head_idx];
        BhHlgEffectUnit *tail = &units[head->next_idx];

        head->scale = 1;
        head->data.spinner_head.vel_x = 2;
        head->data.spinner_head.vel_y = 1;
        head->data.spinner_head.vel_z = 2;
        head->data.spinner_head.pos_x = pos_x;
        head->data.spinner_head.pos_y = pos_y;
        head->data.spinner_head.pos_z = pos_z;
        head->data.spinner_head.trail_slots[0] = HudAnd_105(pos_x, pos_y, pos_z, color_r, color_g, color_b);
        head->data.spinner_head.trail_slots[1] = HudAnd_105(pos_x, pos_y, pos_z, color_r, color_g, color_b);
        head->data.spinner_head.trail_slots[2] = HudAnd_105(pos_x, pos_y, pos_z, color_r, color_g, color_b);

        tail->data.spinner_tail.age = 0U;
        tail->data.spinner_tail.color_r = color_r;
        tail->data.spinner_tail.color_g = color_g;
        tail->data.spinner_tail.color_b = color_b;
    }

    return head_idx;
}

/* Frees a triple-spinner effect pair when given a valid unit index. */
void HudAnd_100(s16 unit_idx) {
    if (unit_idx != BH_HLG_UNIT_INVALID) {
        PlayerControl_078(unit_idx, (s8)BH_HLG_FX_SLOT_SPINNER, 1);
    }
}

/* Moves an active triple-spinner effect to a new world position and records its frame velocity. */
void HudAnd_101(s16 unit_idx, s16 pos_x, s16 pos_y, s16 pos_z) {
    if (unit_idx != BH_HLG_UNIT_INVALID) {
        BhHlgEffectUnit *units = BhHlg_GetUnits();
        BhHlgEffectUnit *unit = &units[unit_idx];

        if ((unit->flags & BH_HLG_UNIT_FLAG_ACTIVE) != 0U) {
            unit->data.spinner_head.vel_x = (s8)(pos_x - unit->data.spinner_head.pos_x);
            unit->data.spinner_head.vel_y = (s8)(pos_y - unit->data.spinner_head.pos_y);
            unit->data.spinner_head.vel_z = (s8)(pos_z - unit->data.spinner_head.pos_z);
            unit->data.spinner_head.pos_x = pos_x;
            unit->data.spinner_head.pos_y = pos_y;
            unit->data.spinner_head.pos_z = pos_z;
            return;
        }
    }

    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
    osSyncPrintf("** WARNING: tried to update a triple spinner that doesn't exist! **\n");
}

/* Updates all active triple-spinner effects in permanent slot 16, advancing age and playing audio. */
void HudAnd_102(void) {
    BhHlgEffectUnit *units = BhHlg_GetUnits();
    s16 cur_idx = gArenaWork_0391;

    if ((cur_idx == BH_HLG_LIST_TAIL) || (cur_idx == BH_HLG_LIST_EMPTY)) {
        PlayerControl_068((u8)BH_HLG_FX_SLOT_SPINNER, 1);
        return;
    }

    while ((cur_idx != BH_HLG_LIST_TAIL) && (cur_idx != BH_HLG_LIST_EMPTY)) {
        s16 tail_idx = units[cur_idx].next_idx;
        BhHlgEffectUnit *tail = &units[tail_idx];

        tail->data.spinner_tail.age = (u16)(tail->data.spinner_tail.age + 1U);
        WaveAnd_061(
            (s16)tail->data.spinner_tail.age,
            tail->data.spinner_tail_halfs.packed_rg,
            tail->data.spinner_tail_halfs.packed_b_ext,
            BH_HLG_SFX_SPINNER_LOOP,
            tail_idx);
        cur_idx = tail->next_idx;
    }
}

/* Emits one rotating arm node for a triple spinner into its corresponding ribbon trail slot. */
void HudAnd_103(s16 unit_idx, s32 radius, s16 angle_deg, u16 yaw_angle, u8 arm_idx) {
    BhHlgEffectUnit *units = BhHlg_GetUnits();
    BhHlgEffectUnit *head = &units[unit_idx];
    BhHlgEffectUnit *tail = &units[head->next_idx];
    u16 roll_angle = (u16)((((s32)angle_deg + ((s32)arm_idx * BH_HLG_SPINNER_ARM_DEG_STEP)) << BH_HLG_ANGLE_SHIFT) /
                           BH_HLG_SPINNER_FULL_DEG);
    f64 radius_d = (f64)(u16)(radius & (s32)BH_HLG_U16_MASK);
    f32 sin_roll = (f32)(((f64)(f32)sins(roll_angle) / BH_HLG_TRIG_UNIT_DIV) * radius_d);
    f32 cos_roll = (f32)(((f64)(f32)coss(roll_angle) / BH_HLG_TRIG_UNIT_DIV) * radius_d);
    s16 world_x = (s16)((s32)(((f64)(f32)coss(yaw_angle) / BH_HLG_TRIG_UNIT_DIV) * (f64)sin_roll) +
                        head->data.spinner_head.pos_x);
    s16 world_y = (s16)((s32)cos_roll + head->data.spinner_head.pos_y);
    s16 world_z = (s16)((s32)(((f64)(f32)sins(yaw_angle) / BH_HLG_TRIG_UNIT_DIV) * (f64)(-sin_roll)) +
                        head->data.spinner_head.pos_z);
    u8 trail_slot = head->data.spinner_head.trail_slots[(arm_idx < 2U) ? arm_idx : 2U];

    HudAnd_106(
        trail_slot,
        world_x,
        world_y,
        world_z,
        tail->data.spinner_tail.color_r,
        tail->data.spinner_tail.color_g,
        tail->data.spinner_tail.color_b);

    if (head->next_idx == BH_HLG_LIST_TAIL) {
        gArenaWork_0357 = BhHlg_PtrToAddr(&gArenaWork_0348);
        gBhConstFlt_0106 = BH_HLG_SPINNER_GLOW_SCALE;
        gArenaWork_0358 = BH_HLG_ALPHA_OPAQUE;
        gBhConstFlt_0103 = (f32)world_x;
        gBhConstFlt_0104 = (f32)world_y;
        gBhConstFlt_0105 = (f32)world_z;
        DestructiblesAnd_006();
    }
}

/* Sets up glow texture state and updates the three orbiting arms for all active triple spinners. */
void HudAnd_104(void) {
    BhHlgEffectUnit *units = BhHlg_GetUnits();
    s16 cur_idx = gArenaWork_0391;
    u32 tex_offset = (u32)(Core_Routine_037() % BH_HLG_SPINNER_TEX_FRAMES) << BH_HLG_SPINNER_TEX_SHIFT;
    u32 tex_phys = BhHlg_PtrToAddr(&gRspSegment_0066[tex_offset]) & BH_HLG_K0_PHYS_MASK;

    gArenaWork_0359 = BH_HLG_TILE_DIM;
    gArenaWork_0360 = BH_HLG_TILE_DIM;
    gArenaWork_0357 = BhHlg_PtrToAddr(&gArenaWork_0348);
    gBhConstFlt_0106 = BH_HLG_SPINNER_GLOW_SCALE;
    gArenaWork_0358 = BH_HLG_ALPHA_OPAQUE;

    BhHlg_EmitTextureTileSetup(tex_phys);

    while ((cur_idx != BH_HLG_LIST_TAIL) && (cur_idx != BH_HLG_LIST_EMPTY)) {
        BhHlgEffectUnit *head = &units[cur_idx];
        BhHlgEffectUnit *tail = &units[head->next_idx];
        s32 radius = (s32)(((u32)tail->data.spinner_tail.age * BH_HLG_SPINNER_RADIUS_MUL) & BH_HLG_U16_MASK);
        s16 angle_deg = (s16)(((s32)tail->data.spinner_tail.age * BH_HLG_SPINNER_DEG_PER_TICK) % BH_HLG_SPINNER_FULL_DEG);
        u16 yaw_angle = 0U;

        if (radius >= BH_HLG_SPINNER_RADIUS_CAP) {
            radius = BH_HLG_SPINNER_MAX_RADIUS;
        }

        if (BhHlg_CalcSpinnerYaw(head->data.spinner_head.vel_x, head->data.spinner_head.vel_z, &yaw_angle) == FALSE) {
            /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
            osSyncPrintf("TRIPLESPINNER draw warning : trajection is zero.\n");
            break;
        }

        if (gBhState_0068 == BH_HLG_SPINNER_DRAW_ENABLED) {
            HudAnd_103(cur_idx, radius, angle_deg, yaw_angle, 0U);
            HudAnd_103(cur_idx, radius, angle_deg, yaw_angle, 1U);
            HudAnd_103(cur_idx, radius, angle_deg, yaw_angle, 2U);
        }

        cur_idx = tail->next_idx;
    }
}

/* Allocates a dynamic ribbon trail slot and seeds its initial two trail nodes. */
u8 HudAnd_105(s16 pos_x, s16 pos_y, s16 pos_z, u8 color_r, u8 color_g, u8 color_b) {
    u8 slot_idx = PlayerControl_069(BH_HLG_FX_TYPE_RIBBON);

    if (slot_idx != BH_HLG_FX_SLOT_NONE) {
        HudAnd_106(slot_idx, pos_x, pos_y, pos_z, color_r, color_g, color_b);
        HudAnd_106(slot_idx, (s16)(pos_x + 2), pos_y, (s16)(pos_z + 2), color_r, color_g, color_b);
    }

    return slot_idx;
}

/* Appends a new colored trail node to an active dynamic ribbon slot. */
void HudAnd_106(u8 slot_idx, s16 pos_x, s16 pos_y, s16 pos_z, u8 color_r, u8 color_g, u8 color_b) {
    BhHlgEffectSlot *dyn_effects = BhHlg_GetDynEffects();

    if ((slot_idx < BH_HLG_DYN_SLOT_COUNT) && (dyn_effects[slot_idx].effect_type == BH_HLG_FX_TYPE_RIBBON)) {
        s16 unit_idx = PlayerControl_072(slot_idx, 0);

        if (unit_idx != BH_HLG_UNIT_INVALID) {
            BhHlgEffectUnit *units = BhHlg_GetUnits();
            BhHlgEffectUnit *unit = &units[unit_idx];

            unit->data.ribbon.life = BH_HLG_RIBBON_INIT_LIFE;
            unit->data.ribbon.pos_x = pos_x;
            unit->data.ribbon.pos_y = pos_y;
            unit->data.ribbon.pos_z = pos_z;
            unit->data.ribbon.color_r = color_r;
            unit->data.ribbon.color_g = color_g;
            unit->data.ribbon.color_b = color_b;
        }
    }
}

/* Decays color and lifetime on all nodes in a ribbon trail slot, freeing expired nodes and empty slots. */
void HudAnd_107(s32 slot_idx_raw) {
    u8 slot_idx = (u8)((u32)slot_idx_raw & BH_HLG_BYTE_MASK);
    BhHlgEffectSlot *dyn_effects = BhHlg_GetDynEffects();
    BhHlgEffectSlot *slot = &dyn_effects[slot_idx];
    BhHlgEffectUnit *units = BhHlg_GetUnits();
    s16 cur_idx = slot->head_idx;

    if ((cur_idx == BH_HLG_LIST_TAIL) || (cur_idx == BH_HLG_LIST_EMPTY)) {
        PlayerControl_068(slot_idx, 0);
        PlayerControl_067(slot_idx);
        return;
    }

    while ((cur_idx != BH_HLG_LIST_TAIL) && (cur_idx != BH_HLG_LIST_EMPTY)) {
        BhHlgEffectUnit *unit = &units[cur_idx];
        u8 next_life = (u8)(unit->data.ribbon.life - BH_HLG_RIBBON_LIFE_STEP);

        unit->data.ribbon.color_r = (u8)(unit->data.ribbon.color_r - BH_HLG_RIBBON_DECAY_R);
        unit->data.ribbon.color_g = (u8)(unit->data.ribbon.color_g - BH_HLG_RIBBON_DECAY_G);
        unit->data.ribbon.color_b = (u8)(unit->data.ribbon.color_b - BH_HLG_RIBBON_DECAY_B);
        unit->data.ribbon.life = next_life;

        if (next_life < BH_HLG_RIBBON_LIFE_KILL_THRESH) {
            PlayerControl_076(cur_idx, slot_idx, 0);
            if ((s32)slot->unit_count < BH_HLG_RIBBON_MIN_UNITS) {
                PlayerControl_068(slot_idx, 0);
                PlayerControl_067(slot_idx);
                return;
            }
        }

        cur_idx = unit->next_idx;
    }
}

/* Emits F3DEX crossed-quad display list geometry for all segments in a ribbon trail slot. */
void HudAnd_108(u8 slot_idx) {
    BhHlgEffectSlot *dyn_effects = BhHlg_GetDynEffects();
    BhHlgEffectUnit *units = BhHlg_GetUnits();
    s16 cur_idx = dyn_effects[slot_idx].head_idx;

    BhHlg_EmitGfxCmd(BH_HLG_DL_PIPESYNC, 0U);
    BhHlg_EmitGfxCmd(BH_HLG_DL_COMBINE_W0, BH_HLG_DL_COMBINE_W1);
    BhHlg_EmitGfxCmd(BH_HLG_DL_PIPESYNC, 0U);
    BhHlg_EmitTextureTileSetup(BhHlg_PtrToAddr(gRspSegment_0065) & BH_HLG_K0_PHYS_MASK);

    if ((cur_idx != BH_HLG_LIST_TAIL) && (cur_idx != BH_HLG_LIST_EMPTY)) {
        BhHlgEffectUnit *first = &units[cur_idx];
        BhHlgEffectUnit *second = &units[first->next_idx];
        s32 offset_z = (second->data.ribbon.pos_x < first->data.ribbon.pos_x)
                           ? BH_HLG_RIBBON_HALF_WIDTH
                           : -BH_HLG_RIBBON_HALF_WIDTH;
        s32 offset_x = (second->data.ribbon.pos_z < first->data.ribbon.pos_z)
                           ? -BH_HLG_RIBBON_HALF_WIDTH
                           : BH_HLG_RIBBON_HALF_WIDTH;

        while ((cur_idx != BH_HLG_LIST_TAIL) && (cur_idx != BH_HLG_LIST_EMPTY)) {
            BhHlgEffectUnit *cur = &units[cur_idx];
            s16 next_idx = cur->next_idx;

            if (next_idx != BH_HLG_LIST_TAIL) {
                BhHlgEffectUnit *next = &units[next_idx];
                void *vtx_raw = BhHlg_AddrToPtr(gBhState_0040);
                BhHlgVtx *vtx = vtx_raw;
                u32 vtx_phys = gBhState_0040 & BH_HLG_K0_PHYS_MASK;

                gBhState_0040 += (u32)(BH_HLG_RIBBON_VTX_COUNT * (s32)sizeof(BhHlgVtx));

                BhHlg_WriteVtx(
                    &vtx[0],
                    cur->data.ribbon.pos_x,
                    (s16)((Core_Routine_037() % BH_HLG_RIBBON_JITTER_MOD) + cur->data.ribbon.pos_y +
                          BH_HLG_RIBBON_HALF_WIDTH),
                    cur->data.ribbon.pos_z,
                    0,
                    0,
                    cur->data.ribbon.color_r,
                    cur->data.ribbon.color_g,
                    cur->data.ribbon.color_b,
                    cur->data.ribbon.life);
                BhHlg_WriteVtx(
                    &vtx[1],
                    cur->data.ribbon.pos_x,
                    (s16)((cur->data.ribbon.pos_y - (Core_Routine_037() % BH_HLG_RIBBON_JITTER_MOD)) -
                          BH_HLG_RIBBON_HALF_WIDTH),
                    cur->data.ribbon.pos_z,
                    0,
                    BH_HLG_QUAD_TC_MAX,
                    cur->data.ribbon.color_r,
                    cur->data.ribbon.color_g,
                    cur->data.ribbon.color_b,
                    cur->data.ribbon.life);
                BhHlg_WriteVtx(
                    &vtx[2],
                    next->data.ribbon.pos_x,
                    (s16)((next->data.ribbon.pos_y - (Core_Routine_037() % BH_HLG_RIBBON_JITTER_MOD)) -
                          BH_HLG_RIBBON_HALF_WIDTH),
                    next->data.ribbon.pos_z,
                    BH_HLG_QUAD_TC_MAX,
                    BH_HLG_QUAD_TC_MAX,
                    next->data.ribbon.color_r,
                    next->data.ribbon.color_g,
                    next->data.ribbon.color_b,
                    next->data.ribbon.life);
                BhHlg_WriteVtx(
                    &vtx[3],
                    next->data.ribbon.pos_x,
                    (s16)((Core_Routine_037() % BH_HLG_RIBBON_JITTER_MOD) + next->data.ribbon.pos_y +
                          BH_HLG_RIBBON_HALF_WIDTH),
                    next->data.ribbon.pos_z,
                    BH_HLG_QUAD_TC_MAX,
                    0,
                    next->data.ribbon.color_r,
                    next->data.ribbon.color_g,
                    next->data.ribbon.color_b,
                    next->data.ribbon.life);

                BhHlg_WriteVtx(
                    &vtx[4],
                    (s16)(cur->data.ribbon.pos_x + offset_x),
                    cur->data.ribbon.pos_y,
                    (s16)(cur->data.ribbon.pos_z + offset_z),
                    0,
                    0,
                    cur->data.ribbon.color_r,
                    cur->data.ribbon.color_g,
                    cur->data.ribbon.color_b,
                    cur->data.ribbon.life);
                BhHlg_WriteVtx(
                    &vtx[5],
                    (s16)(cur->data.ribbon.pos_x - offset_x),
                    cur->data.ribbon.pos_y,
                    (s16)(cur->data.ribbon.pos_z - offset_z),
                    0,
                    BH_HLG_QUAD_TC_MAX,
                    cur->data.ribbon.color_r,
                    cur->data.ribbon.color_g,
                    cur->data.ribbon.color_b,
                    cur->data.ribbon.life);
                BhHlg_WriteVtx(
                    &vtx[6],
                    (s16)(next->data.ribbon.pos_x - offset_x),
                    next->data.ribbon.pos_y,
                    (s16)(next->data.ribbon.pos_z - offset_z),
                    BH_HLG_QUAD_TC_MAX,
                    BH_HLG_QUAD_TC_MAX,
                    next->data.ribbon.color_r,
                    next->data.ribbon.color_g,
                    next->data.ribbon.color_b,
                    next->data.ribbon.life);
                BhHlg_WriteVtx(
                    &vtx[7],
                    (s16)(next->data.ribbon.pos_x + offset_x),
                    next->data.ribbon.pos_y,
                    (s16)(next->data.ribbon.pos_z + offset_z),
                    BH_HLG_QUAD_TC_MAX,
                    0,
                    next->data.ribbon.color_r,
                    next->data.ribbon.color_g,
                    next->data.ribbon.color_b,
                    next->data.ribbon.life);

                BhHlg_EmitGfxCmd(BH_HLG_DL_VTX_8, vtx_phys);
                BhHlg_EmitGfxCmd(BH_HLG_DL_TRI2_0246, BH_HLG_DL_TRI2_0624_W1);
                BhHlg_EmitGfxCmd(BH_HLG_DL_TRI2_E8AC_W0, BH_HLG_DL_TRI2_E0AC_W1);
                gArenaWork_0412 = (s16)(gArenaWork_0412 + BH_HLG_RIBBON_VTX_COUNT);
            }

            cur_idx = next_idx;
        }
    }
}
