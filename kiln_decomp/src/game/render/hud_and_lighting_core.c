/* Fire, colored blast puff, and spark particle effect spawning, updating, and display-list rendering. */
#include "game_api.h"
#include "render/hud_and_lighting_core.h"

STATIC_ASSERT(sizeof(BhHudColorRgb) == 0x03, "BhHudColorRgb must be 3 bytes");
STATIC_ASSERT(sizeof(BhHudGfxCmd) == 0x08, "BhHudGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhHudVtx) == 0x10, "BhHudVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhHudEffectSlot) == 0x0C, "BhHudEffectSlot must be 12 bytes");
STATIC_ASSERT(sizeof(BhHudUnitPayload) == 0x14, "BhHudUnitPayload must be 20 bytes");
STATIC_ASSERT(sizeof(BhHudEffectUnit) == 0x1C, "BhHudEffectUnit must be 28 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without pointer casts. */
static void *BhHud_AddrToPtr(u32 addr) {
    BhHudAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without pointer casts. */
static u32 BhHud_PtrToAddr(void *ptr) {
    BhHudAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base pointer to the 400-slot effect unit pool at gArenaWork_0024. */
static BhHudEffectUnit *BhHud_GetUnits(void) {
    void *raw = &gArenaWork_0024;

    return raw;
}

/* Returns the base pointer to the 30-slot dynamic effect table at gArenaWork_0364. */
static BhHudEffectSlot *BhHud_GetDynEffects(void) {
    void *raw = &gArenaWork_0364;

    return raw;
}

/* Returns the base pointer to the 3-entry RGB puff color table at gGameData_0210. */
static const BhHudColorRgb *BhHud_GetPuffPalette(void) {
    void *raw = &gGameData_0210;

    return raw;
}

/* Emits one 64-bit RSP/RDP display list command into gBhState_0023. */
static void BhHud_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhHud_AddrToPtr(gBhState_0023);
    BhHudGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhHudGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Writes one F3DEX vertex with full opaque alpha and zero flag field. */
static void BhHud_WriteFireVtx(BhHudVtx *dst, s16 x, s16 y, s16 z, s16 s, s16 t, u8 r, u8 g, u8 b) {
    dst->x = x;
    dst->y = y;
    dst->z = z;
    dst->flag = 0U;
    dst->s = s;
    dst->t = t;
    dst->r = r;
    dst->g = g;
    dst->b = b;
    dst->a = BH_HUD_VTX_ALPHA_OPAQUE;
}

/* Brightens an 8-bit RGB channel by 1.5x, clamped to 255. */
static u8 BhHud_BrightenChannel(u8 channel) {
    u32 boosted = (u32)channel + (((u32)channel >> 1) & BH_HUD_RGB_MAX);

    if (boosted > BH_HUD_RGB_MAX) {
        boosted = BH_HUD_RGB_MAX;
    }
    return (u8)boosted;
}

/* Perturbs a normalized direction component by a signed random spread offset. */
static f32 BhHud_JitterAxis(f32 base, u8 spread) {
    f32 offset = (f32)((f64)(f32)(Core_Routine_037() % (s32)spread) / BH_HUD_SPARK_SPREAD_DIV);

    if ((Core_Routine_037() % BH_HUD_SPARK_SIGN_MOD) < BH_HUD_SPARK_SIGN_THRESH) {
        offset = 0.0f - offset;
    }
    return base + offset;
}

/* Checks whether a world sphere is within the active camera frustum. */
static s32 BhHud_IsVisible(s16 pos_x, s16 pos_z, u16 radius) {
    return PlayerControl_021(
        pos_x,
        pos_z,
        radius,
        (s16)(s32)(gBhConstFlt_0062 * BH_HUD_WORLD_SCALE),
        (s16)(s32)(gBhConstFlt_0064 * BH_HUD_WORLD_SCALE),
        BH_HUD_CAM_YAW_OFFSET - (s32)gBhState_0416);
}

/* Emits the 32x32 IA8 TMEM load and tile setup commands after SetTImg. */
static void BhHud_EmitTextureTileSetup(u32 timg_phys) {
    BhHud_EmitGfxCmd(BH_HUD_DL_SETTIMG_IA8, timg_phys);
    BhHud_EmitGfxCmd(BH_HUD_DL_SETTILE_LOAD, BH_HUD_DL_SETTILE_LOAD_W1);
    BhHud_EmitGfxCmd(BH_HUD_DL_LOADSYNC, 0U);
    BhHud_EmitGfxCmd(BH_HUD_DL_LOADBLOCK, BH_HUD_DL_LOADBLOCK_32X32);
    BhHud_EmitGfxCmd(BH_HUD_DL_PIPESYNC, 0U);
    BhHud_EmitGfxCmd(BH_HUD_DL_SETTILE_DRAW, BH_HUD_DL_SETTILE_DRAW_W1);
    BhHud_EmitGfxCmd(BH_HUD_DL_SETTILESIZE, BH_HUD_DL_SETTILESIZE_32X32);
}

/* Allocates a sparks effect slot and emitter unit when visible, returning NULL on cull or OOM. */
static BhHudEffectUnit *BhHud_CreateSparksEmitter(
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    u16 vis_radius,
    u8 size,
    u8 *out_slot_idx) {
    u8 slot_idx;
    s16 emitter_idx;
    BhHudEffectSlot *dyn_effects;
    BhHudEffectUnit *units;
    BhHudEffectUnit *emitter;

    if (BhHud_IsVisible(pos_x, pos_z, vis_radius) == 0) {
        return NULL;
    }

    slot_idx = PlayerControl_069(BH_HUD_FX_TYPE_SPARKS);
    if (slot_idx == BH_HUD_FX_SLOT_NONE) {
        return NULL;
    }

    emitter_idx = PlayerControl_072(slot_idx, 0);
    if (emitter_idx == BH_HUD_UNIT_INVALID) {
        osSyncPrintf("EFFECTS WARNING : Failed to create sparks system - cannot allocate any units\n");
        PlayerControl_067(slot_idx);
        return NULL;
    }

    dyn_effects = BhHud_GetDynEffects();
    units = BhHud_GetUnits();
    emitter = &units[emitter_idx];
    dyn_effects[slot_idx].anchor_unit_idx = emitter_idx;
    emitter->data.spark_emitter.pos_x = pos_x;
    emitter->data.spark_emitter.pos_y = pos_y;
    emitter->data.spark_emitter.pos_z = pos_z;
    emitter->scale = (s16)size;
    *out_slot_idx = slot_idx;
    return emitter;
}

/* Allocates and initializes a persistent fire effect pair, returning its head unit index or -3. */
s16 HudAnd_001(s16 pos_x, s16 pos_y, s16 pos_z, u16 size, u16 duration, u8 color_r, u8 color_g, u8 color_b) {
    s16 head_idx = PlayerControl_075(BH_HUD_FX_SLOT_FIRE, 1);

    if (head_idx != BH_HUD_UNIT_INVALID) {
        BhHudEffectUnit *units = BhHud_GetUnits();
        BhHudEffectUnit *head = &units[head_idx];
        BhHudEffectUnit *tail = &units[head->next_idx];
        u16 clamped_size = size;
        u16 clamped_dur = duration;

        head->data.fire_head.pos_x = pos_x;
        head->data.fire_head.pos_y = pos_y;
        head->data.fire_head.pos_z = pos_z;
        tail->data.fire_tail.anim_frame = 0U;
        head->data.fire_head.color_r = color_r;
        head->data.fire_head.color_g = color_g;
        head->data.fire_head.color_b = color_b;

        if (clamped_size < BH_HUD_FIRE_MIN_SIZE) {
            clamped_size = BH_HUD_FIRE_MIN_SIZE;
        }
        if (clamped_dur < BH_HUD_FIRE_MIN_DURATION) {
            clamped_dur = BH_HUD_FIRE_MIN_DURATION;
        }

        if (clamped_dur == BH_HUD_FIRE_DURATION_INF) {
            head->scale = (s16)clamped_size;
        } else {
            head->scale = (s16)((s32)clamped_size / 8);
        }

        tail->data.fire_tail.target_scale = (s16)clamped_size;
        tail->data.fire_tail.duration = clamped_dur;
        tail->data.fire_tail.grow_ticks = BH_HUD_FIRE_GROW_TICKS;

        head->data.fire_head.bright_r = BhHud_BrightenChannel(color_r);
        head->data.fire_head.bright_g = BhHud_BrightenChannel(color_g);
        head->data.fire_head.bright_b = BhHud_BrightenChannel(color_b);
    }

    return head_idx;
}

/* Moves an active fire effect to a new world position. */
void HudAnd_002(s16 pos_x, s16 pos_y, s16 pos_z, s16 unit_idx) {
    if (unit_idx != BH_HUD_UNIT_INVALID) {
        BhHudEffectUnit *units = BhHud_GetUnits();
        BhHudEffectUnit *unit = &units[unit_idx];

        if (((unit->flags & BH_HUD_UNIT_FLAG_ACTIVE) != 0U) && (unit->effect_id == BH_HUD_FX_SLOT_FIRE)) {
            unit->data.fire_head.pos_x = pos_x;
            unit->data.fire_head.pos_y = pos_y;
            unit->data.fire_head.pos_z = pos_z;
            return;
        }
    }

    osSyncPrintf("EFFECTS WARNING : Call to move a fire effect which doesn't exist\n");
}

/* Updates all active fire effects, advancing flame frames, spawning smoke, and stepping grow/fade lifetimes. */
void HudAnd_003(s8 unused_arg) {
    BhHudEffectUnit *units = BhHud_GetUnits();
    s16 cur_idx = gArenaWork_0387;

    (void)unused_arg;

    if ((cur_idx == BH_HUD_UNIT_LIST_TAIL) || (cur_idx == BH_HUD_UNIT_LIST_EMPTY)) {
        PlayerControl_068(BH_HUD_FX_SLOT_FIRE, 1);
        return;
    }

    while ((cur_idx != BH_HUD_UNIT_LIST_TAIL) && (cur_idx != BH_HUD_UNIT_LIST_EMPTY)) {
        BhHudEffectUnit *head = &units[cur_idx];
        BhHudEffectUnit *tail = &units[head->next_idx];
        s16 next_fire_idx;

        tail->data.fire_tail.anim_frame = (u8)(tail->data.fire_tail.anim_frame + 1U);
        if (tail->data.fire_tail.anim_frame == BH_HUD_FIRE_ANIM_FRAMES) {
            tail->data.fire_tail.anim_frame = 0U;
        }

        if ((Core_Routine_037() % BH_HUD_FIRE_SMOKE_CHANCE_MOD) == 0) {
            s32 rng_x = Core_Routine_037() & BH_HUD_U16_MASK;
            s32 rng_y = Core_Routine_037() & BH_HUD_U16_MASK;
            s32 rng_z = Core_Routine_037();
            s16 scale = head->scale;
            s32 quarter_scale = (s32)scale / 4;
            s16 puff_x = (s16)((head->data.fire_head.pos_x + ((rng_x % (s32)scale) / 2)) - quarter_scale);
            s16 puff_y = (s16)((rng_y % ((s32)scale / 2)) + head->data.fire_head.pos_y);
            s16 puff_z = (s16)((head->data.fire_head.pos_z + ((rng_z % (s32)scale) / 2)) - quarter_scale);
            u8 smoke_id = DestructiblesAnd_015(
                puff_x,
                puff_y,
                puff_z,
                BH_HUD_FIRE_SMOKE_LIFE,
                (u16)quarter_scale);
            s32 rng_r = Core_Routine_037() & BH_HUD_U16_MASK;
            s32 rng_g = Core_Routine_037() & BH_HUD_U16_MASK;
            s32 rng_b = Core_Routine_037();

            DestructiblesAnd_017(
                smoke_id,
                (rng_r % BH_HUD_FIRE_SMOKE_RGB_MOD) + BH_HUD_FIRE_SMOKE_RGB_BASE,
                (rng_g % BH_HUD_FIRE_SMOKE_RGB_MOD) + BH_HUD_FIRE_SMOKE_RGB_BASE,
                (rng_b % BH_HUD_FIRE_SMOKE_RGB_MOD) + BH_HUD_FIRE_SMOKE_RGB_BASE);
        }

        WaveAnd_061(
            head->data.fire_head.pos_x,
            head->data.fire_head.pos_y,
            head->data.fire_head.pos_z,
            BH_HUD_FIRE_LIGHT_KIND,
            cur_idx);

        next_fire_idx = tail->next_idx;
        if (tail->data.fire_tail.duration != BH_HUD_FIRE_DURATION_INF) {
            if (tail->data.fire_tail.grow_ticks > 0U) {
                s16 target_scale = tail->data.fire_tail.target_scale;

                head->scale = (s16)(head->scale + (target_scale / 8));
                head->data.fire_head.pos_y = (s16)(head->data.fire_head.pos_y + (target_scale / 16));
                tail->data.fire_tail.grow_ticks = (u8)(tail->data.fire_tail.grow_ticks - 1U);
                tail->data.fire_tail.duration = (u16)(tail->data.fire_tail.duration - 1U);
            } else if (tail->data.fire_tail.duration >= BH_HUD_FIRE_SHRINK_THRESH) {
                tail->data.fire_tail.duration = (u16)(tail->data.fire_tail.duration - 1U);
            } else if (tail->data.fire_tail.duration == 0U) {
                PlayerControl_078(cur_idx, (s8)BH_HUD_FX_SLOT_FIRE, 1);
            } else {
                s16 target_scale = tail->data.fire_tail.target_scale;

                head->scale = (s16)(head->scale - (target_scale / 8));
                head->data.fire_head.pos_y = (s16)(head->data.fire_head.pos_y - (target_scale / 16));
                tail->data.fire_tail.duration = (u16)(tail->data.fire_tail.duration - 1U);
            }
        }
        cur_idx = next_fire_idx;
    }
}

/* Emits F3DEX billboard quads and animated flame textures for all visible fire effects. */
void HudAnd_004(void) {
    BhHudEffectUnit *units = BhHud_GetUnits();
    s16 cur_idx = gArenaWork_0387;

    BhHud_EmitGfxCmd(BH_HUD_DL_PIPESYNC, 0U);
    BhHud_EmitGfxCmd(BH_HUD_DL_COMBINE_FIRE_W0, BH_HUD_DL_COMBINE_FIRE_W1);
    BhHud_EmitGfxCmd(BH_HUD_DL_PIPESYNC, 0U);

    while ((cur_idx != BH_HUD_UNIT_LIST_TAIL) && (cur_idx != BH_HUD_UNIT_LIST_EMPTY)) {
        BhHudEffectUnit *head = &units[cur_idx];
        BhHudEffectUnit *tail = &units[head->next_idx];

        if (BhHud_IsVisible(head->data.fire_head.pos_x, head->data.fire_head.pos_z, (u16)head->scale) != 0) {
            u32 tex_offset = (u32)tail->data.fire_tail.anim_frame << BH_HUD_FIRE_TEX_SHIFT;
            u32 tex_phys = BhHud_PtrToAddr(&gRspSegment_0022[tex_offset]) & BH_HUD_K0_PHYS_MASK;
            Vec3f diag_a;
            Vec3f diag_b;
            void *vtx_raw;
            BhHudVtx *vtx;
            u32 vtx_phys;
            f32 base_x;
            f32 base_y;
            f32 base_z;

            BhHud_EmitGfxCmd(BH_HUD_DL_PIPESYNC, 0U);
            BhHud_EmitTextureTileSetup(tex_phys);
            BhHud_EmitGfxCmd(BH_HUD_DL_PIPESYNC, 0U);

            PlayerControl_063((f32)head->scale, &gArenaWork_0344, &diag_a.x);
            PlayerControl_063((f32)head->scale, &gArenaWork_0345, &diag_b.x);

            vtx_raw = BhHud_AddrToPtr(gBhState_0040);
            vtx = vtx_raw;
            vtx_phys = gBhState_0040 & BH_HUD_K0_PHYS_MASK;
            gBhState_0040 += (u32)(BH_HUD_VTX_PER_QUAD * (s32)sizeof(BhHudVtx));

            base_x = (f32)head->data.fire_head.pos_x;
            base_y = (f32)head->data.fire_head.pos_y;
            base_z = (f32)head->data.fire_head.pos_z;

            BhHud_WriteFireVtx(
                &vtx[0],
                (s16)(s32)(base_x + diag_a.x),
                (s16)(s32)(base_y + diag_a.y),
                (s16)(s32)(base_z + diag_a.z),
                0,
                0,
                head->data.fire_head.color_r,
                head->data.fire_head.color_g,
                head->data.fire_head.color_b);
            BhHud_WriteFireVtx(
                &vtx[1],
                (s16)(s32)(base_x + diag_b.x),
                (s16)(s32)(base_y + diag_b.y),
                (s16)(s32)(base_z + diag_b.z),
                BH_HUD_QUAD_TC_MAX,
                0,
                head->data.fire_head.color_r,
                head->data.fire_head.color_g,
                head->data.fire_head.color_b);
            BhHud_WriteFireVtx(
                &vtx[2],
                (s16)(s32)(base_x - diag_a.x),
                (s16)(s32)(base_y - diag_a.y),
                (s16)(s32)(base_z - diag_a.z),
                BH_HUD_QUAD_TC_MAX,
                BH_HUD_QUAD_TC_MAX,
                head->data.fire_head.bright_r,
                head->data.fire_head.bright_g,
                head->data.fire_head.bright_b);
            BhHud_WriteFireVtx(
                &vtx[3],
                (s16)(s32)(base_x - diag_b.x),
                (s16)(s32)(base_y - diag_b.y),
                (s16)(s32)(base_z - diag_b.z),
                0,
                BH_HUD_QUAD_TC_MAX,
                head->data.fire_head.bright_r,
                head->data.fire_head.bright_g,
                head->data.fire_head.bright_b);

            BhHud_EmitGfxCmd(BH_HUD_DL_VTX_4, vtx_phys);
            BhHud_EmitGfxCmd(BH_HUD_DL_TRI2, BH_HUD_DL_TRI2_QUAD_W1);
            gArenaWork_0412 = (s16)(gArenaWork_0412 + BH_HUD_VTX_PER_QUAD);
        }

        cur_idx = tail->next_idx;
    }
}

/* Frees a fire effect pair when given a valid unit index. */
void HudAnd_005(s16 unit_idx) {
    if (unit_idx != BH_HUD_UNIT_INVALID) {
        PlayerControl_078(unit_idx, (s8)BH_HUD_FX_SLOT_FIRE, 1);
    }
}

/* Spawns a colored puff/blast effect unit under persistent slot 0 with load throttling. */
void HudAnd_006(s16 pos_x, s16 pos_y, s16 pos_z, u8 style, u8 alpha) {
    u8 load_level = gArenaWork_0410;
    s16 unit_idx;

    if (load_level == BH_HUD_LOAD_HIGH) {
        return;
    }
    if ((load_level == BH_HUD_LOAD_MEDIUM) && ((Core_Routine_037() % BH_HUD_PUFF_THROTTLE_MOD) < BH_HUD_PUFF_THROTTLE_CUTOFF)) {
        return;
    }

    unit_idx = PlayerControl_072(BH_HUD_FX_SLOT_PUFF, 1);
    if (unit_idx != BH_HUD_UNIT_INVALID) {
        BhHudEffectUnit *units = BhHud_GetUnits();
        BhHudEffectUnit *unit = &units[unit_idx];
        const BhHudColorRgb *palette = BhHud_GetPuffPalette();
        u8 color_idx = (u8)(Core_Routine_037() % BH_HUD_PUFF_PALETTE_COUNT);
        const BhHudColorRgb *color = &palette[color_idx];

        unit->scale = BH_HUD_PUFF_INIT_SCALE;
        unit->data.puff.pos_x = pos_x;
        unit->data.puff.pos_y = pos_y;
        unit->data.puff.pos_z = pos_z;
        unit->data.puff.alpha = alpha;
        unit->data.puff.style = style;
        unit->data.puff.color_r = color->r;
        unit->data.puff.color_g = color->g;
        unit->data.puff.color_b = color->b;
        unit->data.puff.palette_idx = color_idx;
        WaveAnd_060(pos_x, pos_y, pos_z, BH_HUD_PUFF_SPAWN_SOUND_ID);
    }
}

/* Returns the signed color channel step (-10, +10, or 0) toward a target byte value. */
s32 HudAnd_007(u8 cur_channel, u8 target_channel) {
    if (target_channel < cur_channel) {
        return -BH_HUD_PUFF_COLOR_STEP;
    }
    if (cur_channel < target_channel) {
        return BH_HUD_PUFF_COLOR_STEP;
    }
    return 0;
}

/* Updates all colored puff/blast units, fading alpha, growing scale, and cycling target colors. */
void HudAnd_008(void) {
    BhHudEffectUnit *units = BhHud_GetUnits();
    const BhHudColorRgb *palette = BhHud_GetPuffPalette();
    s16 cur_idx = gArenaWork_0371;

    if ((cur_idx == BH_HUD_UNIT_LIST_TAIL) || (cur_idx == BH_HUD_UNIT_LIST_EMPTY)) {
        PlayerControl_068(BH_HUD_FX_SLOT_PUFF, 1);
        return;
    }

    while ((cur_idx != BH_HUD_UNIT_LIST_TAIL) && (cur_idx != BH_HUD_UNIT_LIST_EMPTY)) {
        BhHudEffectUnit *unit = &units[cur_idx];
        s16 next_idx = unit->next_idx;

        if (unit->data.puff.alpha < BH_HUD_PUFF_ALPHA_KILL_THRESH) {
            PlayerControl_076(cur_idx, BH_HUD_FX_SLOT_PUFF, 1);
        } else {
            const BhHudColorRgb *target = &palette[unit->data.puff.palette_idx];

            unit->data.puff.alpha = (u8)(unit->data.puff.alpha - BH_HUD_PUFF_ALPHA_STEP);
            unit->scale = (s16)(unit->scale + BH_HUD_PUFF_SCALE_STEP);
            unit->data.puff.color_r = (u8)(unit->data.puff.color_r + HudAnd_007(unit->data.puff.color_r, target->r));
            unit->data.puff.color_g = (u8)(unit->data.puff.color_g + HudAnd_007(unit->data.puff.color_g, target->g));
            unit->data.puff.color_b = (u8)(unit->data.puff.color_b + HudAnd_007(unit->data.puff.color_b, target->b));

            if ((unit->data.puff.color_r == target->r) &&
                (unit->data.puff.color_g == target->g) &&
                (unit->data.puff.color_b == target->b)) {
                unit->data.puff.palette_idx = (u8)(Core_Routine_037() % BH_HUD_PUFF_PALETTE_COUNT);
            }
        }
        cur_idx = next_idx;
    }
}

/* Sets up RDP texture state and renders all active colored puff/blast quads. */
void HudAnd_009(void) {
    BhHudEffectUnit *units = BhHud_GetUnits();
    s16 cur_idx = gArenaWork_0371;

    gArenaWork_0359 = BH_HUD_PUFF_TILE_DIM;
    gArenaWork_0360 = BH_HUD_PUFF_TILE_DIM;

    BhHud_EmitGfxCmd(BH_HUD_DL_PIPESYNC, 0U);
    BhHud_EmitGfxCmd(BH_HUD_DL_COMBINE_FIRE_W0, BH_HUD_DL_COMBINE_FIRE_W1);
    BhHud_EmitGfxCmd(BH_HUD_DL_PIPESYNC, 0U);
    BhHud_EmitTextureTileSetup(BhHud_PtrToAddr(gRspSegment_0068) & BH_HUD_K0_PHYS_MASK);

    while ((cur_idx != BH_HUD_UNIT_LIST_TAIL) && (cur_idx != BH_HUD_UNIT_LIST_EMPTY)) {
        BhHudEffectUnit *unit = &units[cur_idx];

        gArenaWork_0357 = BhHud_PtrToAddr(&unit->data.puff.color_r);
        gArenaWork_0358 = unit->data.puff.alpha;
        gBhConstFlt_0103 = (f32)unit->data.puff.pos_x;
        gBhConstFlt_0104 = (f32)unit->data.puff.pos_y;
        gBhConstFlt_0105 = (f32)unit->data.puff.pos_z;
        gBhConstFlt_0106 = (f32)unit->scale;

        if (unit->data.puff.style == 0U) {
            DestructiblesAnd_007();
        } else {
            DestructiblesAnd_008();
        }

        cur_idx = unit->next_idx;
        gArenaWork_0412 = (s16)(gArenaWork_0412 + BH_HUD_VTX_PER_QUAD);
    }
}

/* Allocates and initializes one spark particle unit for a directional or radial sparks system. */
void HudAnd_010(s32 effect_id_raw, f32 *dir_vec, u8 speed, u8 spread) {
    u8 effect_id = (u8)effect_id_raw;
    BhHudEffectSlot *dyn_effects = BhHud_GetDynEffects();
    BhHudEffectUnit *units = BhHud_GetUnits();
    BhHudEffectUnit *emitter = &units[dyn_effects[effect_id].head_idx];
    s16 spark_idx = PlayerControl_072(effect_id, 0);

    if (spark_idx != BH_HUD_UNIT_INVALID) {
        BhHudEffectUnit *spark = &units[spark_idx];

        if (emitter->data.spark_emitter.mode == BH_HUD_SPARK_MODE_DIR) {
            Vec3f vel_dir;
            f32 speed_scale;

            spark->data.spark_unit.pos_x = emitter->data.spark_emitter.pos_x;
            spark->data.spark_unit.pos_y = emitter->data.spark_emitter.pos_y;
            spark->data.spark_unit.pos_z = emitter->data.spark_emitter.pos_z;

            vel_dir.x = BhHud_JitterAxis(dir_vec[0], spread);
            vel_dir.y = BhHud_JitterAxis(dir_vec[1], spread);
            vel_dir.z = BhHud_JitterAxis(dir_vec[2], spread);
            PlayerControl_059(&vel_dir.x, &vel_dir.x);

            speed_scale = (f32)((s32)speed / 4);
            spark->data.spark_unit.vel_x = (s8)(s32)(speed_scale * vel_dir.x);
            spark->data.spark_unit.vel_y = (s8)(s32)(speed_scale * vel_dir.y);
            spark->data.spark_unit.vel_z = (s8)(s32)(speed_scale * vel_dir.z);
            spark->data.spark_unit.life = BH_HUD_SPARK_DIR_LIFE;
            spark->data.spark_unit.mode = BH_HUD_SPARK_MODE_PARTICLE;
        } else {
            s16 radius = emitter->data.spark_emitter.radius;
            s32 diam = (s32)radius * 2;
            s16 dx = (s16)((Core_Routine_037() % diam) - radius);
            s16 dy = (s16)((Core_Routine_037() % diam) - radius);
            s16 dz = (s16)((Core_Routine_037() % diam) - radius);
            s32 speed_div = (s32)emitter->data.spark_emitter.speed_div;

            spark->data.spark_unit.pos_x = (s16)(emitter->data.spark_emitter.pos_x + dx);
            spark->data.spark_unit.pos_y = (s16)(emitter->data.spark_emitter.pos_y + dy);
            spark->data.spark_unit.pos_z = (s16)(emitter->data.spark_emitter.pos_z + dz);
            spark->data.spark_unit.vel_x = (s8)(-(dx / speed_div));
            spark->data.spark_unit.vel_y = (s8)(-(dy / speed_div));
            spark->data.spark_unit.vel_z = (s8)(-(dz / speed_div));
            spark->data.spark_unit.life = BH_HUD_SPARK_RADIAL_LIFE;
            spark->data.spark_unit.mode = BH_HUD_SPARK_MODE_PARTICLE;
        }
    }
}

/* Creates a directional burst of colored spark particles from a world origin. */
void HudAnd_011(
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s8 dir_x,
    s8 dir_y,
    s8 dir_z,
    u8 speed,
    u8 spread,
    u8 count,
    u8 size,
    u8 color_r,
    u8 color_g,
    u8 color_b) {
    u8 spawn_count = (count > BH_HUD_SPARK_MAX_COUNT) ? BH_HUD_SPARK_MAX_COUNT : count;
    s32 line_cmds_used = (s32)((gBhState_0266 - gBhState_0263) - BH_HUD_LINE_LIST_OFFSET) >> 3;
    u8 slot_idx = 0U;
    BhHudEffectUnit *emitter;
    Vec3f dir_vec;
    u8 i;

    if ((gArenaWork_0410 == BH_HUD_LOAD_MEDIUM) ||
        (gArenaWork_0410 == BH_HUD_LOAD_HIGH) ||
        ((BH_HUD_LINE_CMD_CAP - (s32)spawn_count) < line_cmds_used)) {
        spawn_count = 0U;
    }

    if (spawn_count == 0U) {
        return;
    }

    emitter = BhHud_CreateSparksEmitter(pos_x, pos_y, pos_z, BH_HUD_SPARK_VIS_RADIUS, size, &slot_idx);
    if (emitter == NULL) {
        return;
    }

    emitter->data.spark_emitter.mode = BH_HUD_SPARK_MODE_DIR;
    emitter->data.spark_emitter.color_r = color_r;
    emitter->data.spark_emitter.color_g = color_g;
    emitter->data.spark_emitter.color_b = color_b;

    dir_vec.x = (f32)dir_x;
    dir_vec.y = (f32)dir_y;
    dir_vec.z = (f32)dir_z;
    PlayerControl_059(&dir_vec.x, &dir_vec.x);

    for (i = 0U; i < spawn_count; i++) {
        HudAnd_010((s32)slot_idx, &dir_vec.x, speed, spread);
    }
}

/* Creates a spherical imploding burst of white spark particles within a world radius. */
void HudAnd_012(s16 pos_x, s16 pos_y, s16 pos_z, u16 radius, u8 speed_div, u8 count, u8 size) {
    u8 spawn_count;
    u8 slot_idx = 0U;
    BhHudEffectUnit *emitter;
    u8 i;

    if (gArenaWork_0411 == BH_HUD_LOAD_HIGH) {
        return;
    }

    spawn_count = (count > BH_HUD_SPARK_MAX_COUNT) ? BH_HUD_SPARK_MAX_COUNT : count;
    if ((gArenaWork_0410 == BH_HUD_LOAD_MEDIUM) || (gArenaWork_0410 == BH_HUD_LOAD_HIGH)) {
        spawn_count = 0U;
    }

    if (spawn_count == 0U) {
        return;
    }

    emitter = BhHud_CreateSparksEmitter(pos_x, pos_y, pos_z, radius, size, &slot_idx);
    if (emitter == NULL) {
        return;
    }

    emitter->data.spark_emitter.color_r = BH_HUD_RGB_MAX;
    emitter->data.spark_emitter.color_g = BH_HUD_RGB_MAX;
    emitter->data.spark_emitter.color_b = BH_HUD_RGB_MAX;
    emitter->data.spark_emitter.mode = BH_HUD_SPARK_MODE_RADIAL;
    emitter->data.spark_emitter.radius = (s16)radius;
    emitter->data.spark_emitter.speed_div = speed_div;

    for (i = 0U; i < spawn_count; i++) {
        HudAnd_010((s32)slot_idx, NULL, 0U, 0U);
    }
}
