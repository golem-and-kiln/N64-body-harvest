/* Particle stream collision, floating score digit sprites, shockwave rings, and blast flash effects. */
#include "game_api.h"
#include "render/hud_and_lighting_dispatch.h"

STATIC_ASSERT(sizeof(BhDispGfxCmd) == 0x08, "BhDispGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhDispVtx) == 0x10, "BhDispVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhDispEffectSlot) == 0x0C, "BhDispEffectSlot must be 12 bytes");
STATIC_ASSERT(sizeof(BhDispUnitPayload) == 0x14, "BhDispUnitPayload must be 20 bytes");
STATIC_ASSERT(sizeof(BhDispEffectUnit) == 0x1C, "BhDispEffectUnit must be 28 bytes");
STATIC_ASSERT(sizeof(BhDispSurfaceInfo) == 0x18, "BhDispSurfaceInfo must be 24 bytes");
STATIC_ASSERT(sizeof(BhDispVehicleSlot) == 0x5C, "BhDispVehicleSlot must be 92 bytes");
STATIC_ASSERT(sizeof(BhDispVehicleSpec) == 0x70, "BhDispVehicleSpec must be 112 bytes");
STATIC_ASSERT(sizeof(BhDispActorSlot) == 0x50, "BhDispActorSlot must be 80 bytes");
STATIC_ASSERT(sizeof(BhDispActorSpec) == 0x68, "BhDispActorSpec must be 104 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without pointer casts. */
static void *BhDisp_AddrToPtr(u32 addr) {
    BhDispAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without pointer casts. */
static u32 BhDisp_PtrToAddr(void *ptr) {
    BhDispAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base pointer to the 400-slot shared effect unit pool at gArenaWork_0024. */
static BhDispEffectUnit *BhDisp_GetUnits(void) {
    void *raw = &gArenaWork_0024;

    return raw;
}

/* Returns the base pointer to the dynamic effect slot table at gArenaWork_0364. */
static BhDispEffectSlot *BhDisp_GetDynEffects(void) {
    void *raw = &gArenaWork_0364;

    return raw;
}

/* Emits one 64-bit RSP/RDP display list command into gBhState_0023. */
static void BhDisp_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhDisp_AddrToPtr(gBhState_0023);
    BhDispGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhDispGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Writes one crossed-beam F3DEX vertex into gBhState_0040 and advances the cursor. */
static void BhDisp_EmitBeamVtx(s16 x, s16 y, s16 z, s16 s, s16 t) {
    void *vtx_raw = BhDisp_AddrToPtr(gBhState_0040);
    BhDispVtx *vtx = vtx_raw;

    gBhState_0040 += (u32)sizeof(BhDispVtx);
    vtx->x = x;
    vtx->y = y;
    vtx->z = z;
    vtx->flag = 0U;
    vtx->s = s;
    vtx->t = t;
    vtx->r = BH_HD_BEAM_VTX_R;
    vtx->g = BH_HD_BEAM_VTX_G;
    vtx->b = BH_HD_BEAM_VTX_B;
    vtx->a = BH_HD_BEAM_VTX_A;
}

/* Checks whether a world sphere falls within the active camera frustum. */
static s32 BhDisp_IsVisible(s16 pos_x, s16 pos_z, u16 radius) {
    return PlayerControl_021(
        pos_x,
        pos_z,
        radius,
        (s16)(s32)(gBhConstFlt_0062 * BH_HD_WORLD_SCALE),
        (s16)(s32)(gBhConstFlt_0064 * BH_HD_WORLD_SCALE),
        BH_HD_CAM_YAW_OFFSET - (s32)gBhState_0416);
}

/* Emits a 32x32 or 16x16 texture load block and tile configuration sequence. */
static void BhDisp_EmitTextureSetup(
    u32 settimg_cmd,
    u32 tex_addr,
    u32 load_tile_cmd,
    u32 load_tile_w1,
    u32 load_block_w1,
    u32 draw_tile_cmd,
    u32 draw_tile_w1,
    u32 tile_size_w1) {
    BhDisp_EmitGfxCmd(settimg_cmd, tex_addr);
    BhDisp_EmitGfxCmd(load_tile_cmd, load_tile_w1);
    BhDisp_EmitGfxCmd(BH_HD_GFX_LOADSYNC, 0U);
    BhDisp_EmitGfxCmd(BH_HD_GFX_LOADBLOCK, load_block_w1);
    BhDisp_EmitGfxCmd(BH_HD_GFX_PIPESYNC, 0U);
    BhDisp_EmitGfxCmd(draw_tile_cmd, draw_tile_w1);
    BhDisp_EmitGfxCmd(BH_HD_GFX_SETTILESIZE, tile_size_w1);
}

/* Clamps a non-negative float channel to an unsigned byte, matching N64 cvt.w.s overflow behavior. */
static u8 BhDisp_FloatToAlphaU8(f32 value) {
    if (value < 0.0f) {
        return BH_HD_RGB_MAX;
    }
    return (u8)(u32)value;
}

/* Computes integer absolute value for 32-bit coordinate deltas. */
static s32 BhDisp_AbsS32(s32 value) {
    return (value < 0) ? -value : value;
}

/* Clamps an 8-bit color channel incremented by delta to [0, 255]. */
static u8 BhDisp_AddClampedU8(u8 channel, s32 delta) {
    s32 sum = (s32)channel + delta;

    if (sum >= (s32)(BH_HD_RGB_MAX + 1U)) {
        return BH_HD_RGB_MAX;
    }
    return (u8)sum;
}

/* Generates a signed random offset in [-spread_max, -1] or [1, spread_max] for radial sparks. */
static f32 BhDisp_RandomSparkAxis(void) {
    f32 axis = (f32)(Core_Routine_037() % BH_HD_FLASH_SPARK_SPREAD_MOD) + 1.0f;

    if ((Core_Routine_037() % BH_HD_FLASH_SPARK_SIGN_MOD) < BH_HD_FLASH_SPARK_SIGN_THRESH) {
        axis = 0.0f - axis;
    }
    return axis;
}

/* Invokes HudAnd_041 with its full 8-argument stack ABI via a void-pointer bridge. */
static void BhDisp_SpawnRingLight(s16 radius, s16 pos_x, s16 pos_y, s16 pos_z, u8 r, u8 g, u8 b, u8 mode) {
    void *fn_raw = HudAnd_041;
    BhDispRingLightFn ring_fn = fn_raw;

    ring_fn(radius, pos_x, pos_y, pos_z, (s32)r, (s32)g, (s32)b, (s32)mode);
}

/* Updates falling stream particles, checks terrain/water hits, and spawns splash or spark effects. */
void HudAnd_061(s32 effect_id_raw) {
    u8 effect_id = (u8)((u32)effect_id_raw & BH_HD_BYTE_MASK);
    BhDispEffectSlot *effects = BhDisp_GetDynEffects();
    BhDispEffectSlot *effect = &effects[effect_id];
    BhDispEffectUnit *units = BhDisp_GetUnits();
    void *surf_raw = &gBhState_0016;
    const BhDispSurfaceInfo *surfaces = surf_raw;
    s16 unit_idx = effect->head_idx;
    s32 hit_spawned = 0;

    if ((unit_idx == BH_HD_UNIT_LIST_TAIL) || (unit_idx == BH_HD_UNIT_LIST_EMPTY)) {
        PlayerControl_068(effect_id, BH_HD_POOL_DYNAMIC);
        PlayerControl_067(effect_id);
        return;
    }

    {
        BhDispStreamPayload *tail_stream = &units[effect->tail_idx].data.stream;
        WaveAnd_061(tail_stream->pos_x, tail_stream->pos_y, tail_stream->pos_z, BH_HD_STREAM_WAVE_TYPE, (s16)effect_id);
    }

    while ((unit_idx != BH_HD_UNIT_LIST_TAIL) && (unit_idx != BH_HD_UNIT_LIST_EMPTY)) {
        BhDispEffectUnit *unit = &units[unit_idx];
        BhDispStreamPayload *stream = &unit->data.stream;
        s16 ground_top;
        s16 ground_low;
        s16 ground_high;
        s16 surface_type;
        s16 pos_y;

        stream->vel_y = (s16)(stream->vel_y - BH_HD_STREAM_GRAVITY);
        if (stream->vel_y < BH_HD_STREAM_VEL_Y_MIN) {
            stream->vel_y = BH_HD_STREAM_VEL_Y_MIN;
        }
        stream->pos_x = (s16)(stream->pos_x + stream->vel_x);
        stream->pos_z = (s16)(stream->pos_z + stream->vel_z);
        stream->pos_y = (s16)(stream->pos_y + stream->vel_y);

        surface_type = VehiclePhysics_174(
            (s8)(stream->pos_x >> BH_HD_STREAM_TILE_SHIFT),
            (s8)(stream->pos_z >> BH_HD_STREAM_TILE_SHIFT));
        AlienHarvesters_083(stream->pos_x, stream->pos_z, &ground_top, &ground_low, &ground_high);

        pos_y = stream->pos_y;
        {
            s32 hit = 0;
            s32 terrain_hit = 0;

            if ((pos_y >= ground_low) && (ground_high >= pos_y)) {
                hit = 1;
                terrain_hit = 1;
                if (hit_spawned == 0) {
                    hit_spawned = 1;
                    if ((Core_Routine_037() % BH_HD_STREAM_SPLASH_CHANCE) == 0) {
                        DestructiblesAnd_046(stream->pos_x, stream->pos_y, stream->pos_z);
                    }
                }
            } else if (gArenaWork_0009 >= pos_y) {
                hit = 1;
                if (hit_spawned == 0) {
                    hit_spawned = 1;
                    if ((Core_Routine_037() % BH_HD_STREAM_WATER_CHANCE) == 0) {
                        HudAnd_029(stream->pos_x, stream->pos_z, BH_HD_STREAM_SPLASH_SIZE, 0xBEU, 0xC8U, 0xFFU, 0xAAU);
                    }
                }
            } else if (ground_top >= pos_y) {
                hit = 1;
                if (hit_spawned == 0) {
                    hit_spawned = 1;
                    if ((Core_Routine_037() & 1) == 0) {
                        HudAnd_029(stream->pos_x, stream->pos_z, BH_HD_STREAM_SPLASH_SIZE, 0x96U, 0xA0U, 0xFFU, 0x96U);
                    }
                }
            }

            if (hit == 0) {
                unit_idx = unit->next_idx;
                continue;
            }
            if ((s32)effect->unit_count < BH_HD_MIN_STREAM_UNITS) {
                PlayerControl_068(effect_id, BH_HD_POOL_DYNAMIC);
                PlayerControl_067(effect_id);
                return;
            }
            {
                s16 next_idx = unit->next_idx;
                PlayerControl_076(unit_idx, effect_id, BH_HD_POOL_DYNAMIC);
                unit_idx = next_idx;
            }
            if (terrain_hit != 0) {
                if (((surfaces[surface_type].flags & BH_HD_SURFACE_FLAG_SPARKS) != 0U) &&
                    ((Core_Routine_037() % BH_HD_STREAM_SPARK_CHANCE) == 0)) {
                    s32 rand_x = Core_Routine_037() & BH_HD_HALFWORD_MASK;
                    s32 rand_y = Core_Routine_037() & BH_HD_HALFWORD_MASK;
                    s32 rand_z = Core_Routine_037() & BH_HD_HALFWORD_MASK;

                    DestructiblesAnd_015(
                        (s16)(((rand_x % BH_HD_STREAM_SPARK_SPREAD) + stream->pos_x) - BH_HD_STREAM_SPARK_BIAS),
                        (s16)(((rand_y % BH_HD_STREAM_SPARK_SPREAD) + stream->pos_y) - BH_HD_STREAM_SPARK_BIAS),
                        (s16)(((rand_z % BH_HD_STREAM_SPARK_SPREAD) + stream->pos_z) - BH_HD_STREAM_SPARK_BIAS),
                        BH_HD_STREAM_SPARK_TYPE,
                        (u16)((Core_Routine_037() % BH_HD_STREAM_SPARK_LIFE_MOD) + BH_HD_STREAM_SPARK_LIFE_BASE));
                }
                DestructiblesAnd_002((s32)((u32)surface_type & BH_HD_BYTE_MASK));
            }
        }
    }
}

/* Renders linked stream particles as crossed 3D textured beam quads. */
void HudAnd_062(u8 effect_id) {
    BhDispEffectSlot *effects = BhDisp_GetDynEffects();
    BhDispEffectUnit *units = BhDisp_GetUnits();
    s16 unit_idx = effects[effect_id].head_idx;
    BhDispStreamPayload *head_stream;
    BhDispStreamPayload *next_stream;
    s8 offset_x;
    s8 offset_z;

    BhDisp_EmitGfxCmd(BH_HD_GFX_PIPESYNC, 0U);
    BhDisp_EmitGfxCmd(BH_HD_GFX_SETCOMBINE_BEAM_W0, BH_HD_GFX_SETCOMBINE_BEAM_W1);
    BhDisp_EmitGfxCmd(BH_HD_GFX_PIPESYNC, 0U);
    BhDisp_EmitTextureSetup(
        BH_HD_GFX_SETTIMG_IA8,
        BhDisp_PtrToAddr(gRspSegment_0065) & BH_HD_K0_PHYS_MASK,
        BH_HD_GFX_SETTILE_LOAD_IA8,
        BH_HD_GFX_SETTILE_LOAD_IA8_W1,
        BH_HD_GFX_LOADBLOCK_32X32,
        BH_HD_GFX_SETTILE_DRAW_IA8,
        BH_HD_GFX_SETTILE_DRAW_IA8_W1,
        BH_HD_GFX_SETTILESIZE_32X32);

    if ((unit_idx == BH_HD_UNIT_LIST_TAIL) || (unit_idx == BH_HD_UNIT_LIST_EMPTY)) {
        return;
    }

    head_stream = &units[unit_idx].data.stream;
    if (units[unit_idx].next_idx == BH_HD_UNIT_LIST_TAIL) {
        return;
    }
    next_stream = &units[units[unit_idx].next_idx].data.stream;
    if (next_stream->pos_x < head_stream->pos_x) {
        offset_z = BH_HD_BEAM_HALF_WIDTH;
    } else {
        offset_z = -BH_HD_BEAM_HALF_WIDTH;
    }
    if (next_stream->pos_z < head_stream->pos_z) {
        offset_x = -BH_HD_BEAM_HALF_WIDTH;
    } else {
        offset_x = BH_HD_BEAM_HALF_WIDTH;
    }

    while ((unit_idx != BH_HD_UNIT_LIST_TAIL) && (unit_idx != BH_HD_UNIT_LIST_EMPTY)) {
        BhDispEffectUnit *cur_unit = &units[unit_idx];
        s16 next_idx = cur_unit->next_idx;

        if (next_idx != BH_HD_UNIT_LIST_TAIL) {
            BhDispStreamPayload *cur = &cur_unit->data.stream;
            BhDispStreamPayload *nxt = &units[next_idx].data.stream;

            /* Vertical crossed ribbon quad. */
            BhDisp_EmitBeamVtx(
                cur->pos_x,
                (s16)((Core_Routine_037() % BH_HD_BEAM_Y_JITTER_MOD) + cur->pos_y + BH_HD_BEAM_HALF_WIDTH),
                cur->pos_z,
                0,
                0);
            BhDisp_EmitBeamVtx(
                cur->pos_x,
                (s16)((cur->pos_y - (Core_Routine_037() % BH_HD_BEAM_Y_JITTER_MOD)) - BH_HD_BEAM_HALF_WIDTH),
                cur->pos_z,
                0,
                BH_HD_BEAM_TC_MAX);
            BhDisp_EmitBeamVtx(
                nxt->pos_x,
                (s16)((nxt->pos_y - (Core_Routine_037() % BH_HD_BEAM_Y_JITTER_MOD)) - BH_HD_BEAM_HALF_WIDTH),
                nxt->pos_z,
                BH_HD_BEAM_TC_MAX,
                BH_HD_BEAM_TC_MAX);
            BhDisp_EmitBeamVtx(
                nxt->pos_x,
                (s16)((Core_Routine_037() % BH_HD_BEAM_Y_JITTER_MOD) + nxt->pos_y + BH_HD_BEAM_HALF_WIDTH),
                nxt->pos_z,
                BH_HD_BEAM_TC_MAX,
                0);

            /* Horizontal crossed ribbon quad. */
            BhDisp_EmitBeamVtx((s16)(cur->pos_x + offset_x), cur->pos_y, (s16)(cur->pos_z + offset_z), 0, 0);
            BhDisp_EmitBeamVtx(
                (s16)(cur->pos_x - offset_x),
                cur->pos_y,
                (s16)(cur->pos_z - offset_z),
                0,
                BH_HD_BEAM_TC_MAX);
            BhDisp_EmitBeamVtx(
                (s16)(nxt->pos_x - offset_x),
                nxt->pos_y,
                (s16)(nxt->pos_z - offset_z),
                BH_HD_BEAM_TC_MAX,
                BH_HD_BEAM_TC_MAX);
            BhDisp_EmitBeamVtx(
                (s16)(nxt->pos_x + offset_x),
                nxt->pos_y,
                (s16)(nxt->pos_z + offset_z),
                BH_HD_BEAM_TC_MAX,
                0);

            BhDisp_EmitGfxCmd(
                BH_HD_GFX_VTX_8,
                (gBhState_0040 - (u32)(BH_HD_BEAM_VTX_COUNT * sizeof(BhDispVtx))) & BH_HD_K0_PHYS_MASK);
            BhDisp_EmitGfxCmd(BH_HD_GFX_TRI2_A, BH_HD_GFX_TRI2_A_W1);
            BhDisp_EmitGfxCmd(BH_HD_GFX_TRI2_B, BH_HD_GFX_TRI2_B_W1);
            gArenaWork_0412 += BH_HD_BEAM_LINE_COST;
        }
        unit_idx = next_idx;
    }
}

/* Spawns a floating 3D BCD numeric popup sprite at (pos_x, pos_y, pos_z) for the given value. */
void HudAnd_063(s16 pos_x, s16 pos_y, s16 pos_z, s16 value) {
    if (BhDisp_IsVisible(pos_x, pos_z, BH_HD_SCORE_VIS_RADIUS) != 0) {
        s16 unit_idx = PlayerControl_072(BH_HD_PERM_SLOT_SCORE, BH_HD_POOL_PERMANENT);

        if (unit_idx != BH_HD_UNIT_INVALID) {
            BhDispEffectUnit *units = BhDisp_GetUnits();
            BhDispEffectUnit *unit = &units[unit_idx];
            BhDispScorePayload *score = &unit->data.score;
            s16 rem = value;
            s16 thousands = (s16)(rem / 1000);
            s16 hundreds;
            s16 tens;
            s16 ones;

            rem = (s16)(rem - (thousands * 1000));
            hundreds = (s16)(rem / 100);
            rem = (s16)(rem - (hundreds * 100));
            tens = (s16)(rem / 10);
            ones = (s16)(rem - (tens * 10));

            unit->scale = (s16)((value / BH_HD_SCORE_SCALE_DIV) + BH_HD_SCORE_SCALE_BASE);
            score->pos_x = pos_x;
            score->pos_y = pos_y;
            score->pos_z = pos_z;
            score->bcd_high = (u8)((thousands << 4) | hundreds);
            score->bcd_low = (u8)((tens << 4) | ones);
            score->alpha = BH_HD_SCORE_ALPHA_INIT;
            score->rise_speed = (u8)((rem / BH_HD_SCORE_RISE_DIV) + BH_HD_SCORE_RISE_BASE);

            if (rem < BH_HD_SCORE_HIGH_THRESH) {
                score->color_r = 0xFFU;
                score->color_g = 0xFFU;
                score->color_b = 0xFFU;
            } else {
                score->color_r = 0xFFU;
                score->color_g = 0xE6U;
                score->color_b = 0x28U;
            }
        }
    }
}

/* Advances floating 3D numeric popup sprites upward while fading out and freeing expired entries. */
void HudAnd_064(void) {
    s16 unit_idx = gArenaWork_0383;
    BhDispEffectUnit *units = BhDisp_GetUnits();

    if ((unit_idx == BH_HD_UNIT_LIST_TAIL) || (unit_idx == BH_HD_UNIT_LIST_EMPTY)) {
        PlayerControl_068(BH_HD_PERM_SLOT_SCORE, BH_HD_POOL_PERMANENT);
        return;
    }

    while ((unit_idx != BH_HD_UNIT_LIST_TAIL) && (unit_idx != BH_HD_UNIT_LIST_EMPTY)) {
        BhDispEffectUnit *unit = &units[unit_idx];
        BhDispScorePayload *score = &unit->data.score;
        s16 next_idx = unit->next_idx;

        if ((s32)score->alpha < BH_HD_SCORE_ALPHA_MIN) {
            PlayerControl_076(unit_idx, BH_HD_PERM_SLOT_SCORE, BH_HD_POOL_PERMANENT);
        } else {
            score->alpha = (u8)(score->alpha - BH_HD_SCORE_ALPHA_STEP);
            score->pos_y = (s16)(score->pos_y + (s16)score->rise_speed);
        }
        unit_idx = next_idx;
    }
}

/* Loads a digit glyph texture and emits a billboarded digit sprite at world_pos. */
void HudAnd_065(f32 *world_pos, s32 digit) {
    u8 digit_idx = (u8)((u32)digit & BH_HD_BYTE_MASK);
    void *tex_table_raw = &gGameData_0200;
    const u32 *digit_textures = tex_table_raw;

    BhDisp_EmitGfxCmd(BH_HD_GFX_PIPESYNC, 0U);
    BhDisp_EmitTextureSetup(
        BH_HD_GFX_SETTIMG_I8,
        digit_textures[digit_idx] & BH_HD_K0_PHYS_MASK,
        BH_HD_GFX_SETTILE_LOAD_I8,
        BH_HD_GFX_SETTILE_LOAD_SCORE_W1,
        BH_HD_GFX_LOADBLOCK_32X32,
        BH_HD_GFX_SETTILE_DRAW_SCORE,
        0U,
        BH_HD_GFX_SETTILESIZE_32X32);
    BhDisp_EmitGfxCmd(BH_HD_GFX_PIPESYNC, 0U);

    gBhConstFlt_0103 = world_pos[0];
    gBhConstFlt_0104 = world_pos[1];
    gBhConstFlt_0105 = world_pos[2];
    DestructiblesAnd_006();
    gArenaWork_0412 += BH_HD_SCORE_LINE_COST;
}

/* Renders all active 3D BCD numeric popup sprites facing the camera. */
void HudAnd_066(void) {
    s16 unit_idx = gArenaWork_0383;
    BhDispEffectUnit *units = BhDisp_GetUnits();

    gArenaWork_0359 = BH_HD_SCORE_TILE_DIM;
    gArenaWork_0360 = BH_HD_SCORE_TILE_DIM;
    BhDisp_EmitGfxCmd(BH_HD_GFX_PIPESYNC, 0U);
    BhDisp_EmitGfxCmd(BH_HD_GFX_SETCOMBINE_SCORE_W0, BH_HD_GFX_SETCOMBINE_SCORE_W1);

    while ((unit_idx != BH_HD_UNIT_LIST_TAIL) && (unit_idx != BH_HD_UNIT_LIST_EMPTY)) {
        BhDispEffectUnit *unit = &units[unit_idx];
        BhDispScorePayload *score = &unit->data.score;

        if (BhDisp_IsVisible(score->pos_x, score->pos_z, (u16)unit->scale) != 0) {
            Vec3f right_dir;
            Vec3f up_dir;
            Vec3f pos_d0;
            Vec3f pos_d3;
            Vec3f pos_d1;
            Vec3f pos_d2;
            f32 scaled_size;
            s32 d0;
            s32 d1;
            s32 d2;
            s32 d3;
            void *color_raw = &score->color_r;

            BhDisp_EmitGfxCmd(BH_HD_GFX_PIPESYNC, 0U);
            if ((gBhState_0017 & 3U) < 2U) {
                BhDisp_EmitGfxCmd(BH_HD_GFX_SETPRIMCOLOR, (u32)score->alpha | 0xFF000000U);
            } else {
                BhDisp_EmitGfxCmd(BH_HD_GFX_SETPRIMCOLOR, (u32)score->alpha | 0x00008000U);
            }
            BhDisp_EmitGfxCmd(BH_HD_GFX_SETENVCOLOR, (u32)score->alpha | 0xFFFFFF00U);

            gBhConstFlt_0106 = (f32)unit->scale;
            scaled_size = (f32)((f64)unit->scale * BH_HD_SCORE_SCALE_MUL);
            gArenaWork_0358 = score->alpha;
            gArenaWork_0357 = BhDisp_PtrToAddr(color_raw);

            PlayerControl_063(scaled_size, &gArenaWork_0344, &right_dir.x);
            PlayerControl_063(scaled_size, &gArenaWork_0345, &up_dir.x);

            pos_d0.x = (f32)(((f64)(right_dir.x - up_dir.x) * BH_HD_SCORE_HALF_SPAN) + (f64)(f32)score->pos_x);
            pos_d0.y = (f32)(((f64)(right_dir.y - up_dir.y) * BH_HD_SCORE_HALF_SPAN) + (f64)(f32)score->pos_y);
            pos_d0.z = (f32)(((f64)(right_dir.z - up_dir.z) * BH_HD_SCORE_HALF_SPAN) + (f64)(f32)score->pos_z);

            pos_d3.x = (f32)(((f64)(up_dir.x - right_dir.x) * BH_HD_SCORE_HALF_SPAN) + (f64)(f32)score->pos_x);
            pos_d3.y = (f32)(((f64)(up_dir.y - right_dir.y) * BH_HD_SCORE_HALF_SPAN) + (f64)(f32)score->pos_y);
            pos_d3.z = (f32)(((f64)(up_dir.z - right_dir.z) * BH_HD_SCORE_HALF_SPAN) + (f64)(f32)score->pos_z);

            pos_d2.x = (f32)((f64)(pos_d3.x - pos_d0.x) * BH_HD_SCORE_THIRD_SPAN);
            pos_d2.y = (f32)((f64)(pos_d3.y - pos_d0.y) * BH_HD_SCORE_THIRD_SPAN);
            pos_d2.z = (f32)((f64)(pos_d3.z - pos_d0.z) * BH_HD_SCORE_THIRD_SPAN);

            PlayerControl_062(&pos_d0.x, &pos_d2.x, &pos_d1.x);
            PlayerControl_061(&pos_d3.x, &pos_d2.x, &pos_d2.x);

            d0 = ((s32)score->bcd_high >> 4) & (s32)BH_HD_BYTE_MASK;
            d1 = (s32)score->bcd_high & 0xF;
            d2 = ((s32)score->bcd_low >> 4) & (s32)BH_HD_BYTE_MASK;
            d3 = (s32)score->bcd_low & 0xF;

            if (d0 == 0) {
                if (d1 == 0) {
                    if (d2 == 0) {
                        HudAnd_065(&pos_d2.x, d3);
                    } else {
                        HudAnd_065(&pos_d1.x, d2);
                        HudAnd_065(&pos_d2.x, d3);
                    }
                } else {
                    HudAnd_065(&pos_d3.x, d3);
                    HudAnd_065(&pos_d1.x, d1);
                    HudAnd_065(&pos_d2.x, d2);
                }
            } else {
                HudAnd_065(&pos_d0.x, d0);
                HudAnd_065(&pos_d3.x, d3);
                HudAnd_065(&pos_d1.x, d1);
                HudAnd_065(&pos_d2.x, d2);
            }
        }
        unit_idx = unit->next_idx;
    }
}

/* Spawns an expanding or contracting shockwave ring with water ripples and ring lighting. */
void HudAnd_067(s16 pos_x, s16 pos_y, s16 pos_z, s16 radius, u8 color_r, u8 color_g, u8 color_b, u8 mode_flags) {
    s16 unit_idx = PlayerControl_072(BH_HD_PERM_SLOT_RING, BH_HD_POOL_PERMANENT);

    if (unit_idx != BH_HD_UNIT_INVALID) {
        BhDispEffectUnit *units = BhDisp_GetUnits();
        BhDispEffectUnit *unit = &units[unit_idx];
        BhDispRingPayload *ring = &unit->data.ring;
        void *base_color_raw = &gGameData_0206;
        const BhDispColorRgb *base_color = base_color_raw;
        u8 shrink_mode = (u8)(mode_flags & BH_HD_RING_FLAG_SHRINK);

        unit->scale = radius;
        ring->flags = mode_flags;
        ring->pos_x = pos_x;
        ring->pos_y = pos_y;
        ring->pos_z = pos_z;
        ring->color_r = base_color->r;
        ring->color_g = base_color->g;
        ring->color_b = base_color->b;

        if (shrink_mode == 0U) {
            ring->life_tick = BH_HD_RING_INIT_LIFE_EXPAND;
            WaveAnd_060(pos_x, pos_y, pos_z, 3);
        } else {
            ring->life_tick = BH_HD_RING_INIT_LIFE_SHRINK;
            WaveAnd_060(pos_x, pos_y, pos_z, 4);
        }
        BhDisp_SpawnRingLight(radius, pos_x, pos_y, pos_z, color_r, color_g, color_b, shrink_mode);
    }
}

/* Updates shockwave rings, pushing nearby vehicles and damaging nearby buildings. */
void HudAnd_068(void) {
    s16 unit_idx = gArenaWork_0385;
    BhDispEffectUnit *units = BhDisp_GetUnits();
    void *active_veh_raw = &gArenaWork_0535;
    const u8 *active_vehicles = active_veh_raw;
    void *veh_slots_raw = &gBhState_0011;
    BhDispVehicleSlot *vehicles = veh_slots_raw;
    void *veh_specs_raw = &gArenaWork_0018;
    const BhDispVehicleSpec *veh_specs = veh_specs_raw;
    const u8 *active_actors = &gArenaWork_0223;
    void *actor_slots_raw = &gBhState_0007;
    BhDispActorSlot *actors = actor_slots_raw;
    void *actor_specs_raw = &gArenaWork_0810;
    const BhDispActorSpec *actor_specs = actor_specs_raw;

    if ((unit_idx == BH_HD_UNIT_LIST_TAIL) || (unit_idx == BH_HD_UNIT_LIST_EMPTY)) {
        PlayerControl_068(BH_HD_PERM_SLOT_RING, BH_HD_POOL_PERMANENT);
        return;
    }

    while ((unit_idx != BH_HD_UNIT_LIST_TAIL) && (unit_idx != BH_HD_UNIT_LIST_EMPTY)) {
        BhDispEffectUnit *unit = &units[unit_idx];
        BhDispRingPayload *ring = &unit->data.ring;
        s16 next_idx = unit->next_idx;
        s32 life_tick;

        if ((ring->flags & BH_HD_RING_FLAG_SHRINK) == BH_HD_RING_FLAG_SHRINK) {
            ring->life_tick -= 1;
        } else {
            ring->life_tick += 1;
        }

        life_tick = ring->life_tick;
        if ((life_tick <= 0) || (life_tick >= BH_HD_RING_MAX_LIFE)) {
            PlayerControl_076(unit_idx, BH_HD_PERM_SLOT_RING, BH_HD_POOL_PERMANENT);
        } else if (life_tick < BH_HD_RING_PULSE_TICK) {
            s32 idx;
            s32 abs_scale = BhDisp_AbsS32((s32)unit->scale);

            for (idx = 0; idx < (s32)gArenaWork_0543; idx = (idx + 1) & (s32)BH_HD_BYTE_MASK) {
                BhDispVehicleSlot *veh = &vehicles[active_vehicles[idx]];
                s32 reach = (s32)veh_specs[veh->vehicle_type].radius + abs_scale + BH_HD_RING_PUSH_PAD;
                s32 dx = BhDisp_AbsS32((s32)ring->pos_x - (s32)veh->pos_x);
                s32 dy = BhDisp_AbsS32((s32)ring->pos_y - (s32)veh->pos_y);
                s32 dz = BhDisp_AbsS32((s32)ring->pos_z - (s32)veh->pos_z);

                if ((dx < reach) && (dy < reach) && (dz < reach)) {
                    s32 dist_sq = (dx * dx) + (dy * dy) + (dz * dz);
                    f32 dist_sq_f = (f32)dist_sq;

                    if (dist_sq < 0) {
                        dist_sq_f += 4294967296.0f;
                    }
                    if (((s32)sqrtf(dist_sq_f) < reach) &&
                        (unit->scale > 0) &&
                        ((veh->flags & BH_HD_RING_ACTOR_NO_PUSH_FLAG) == 0U)) {
                        VehiclePhysics_035(
                            &veh->pos_x,
                            (u16)Core_Routine_035((f32)(-dx), (f32)(-dz)),
                            0,
                            BH_HD_RING_PUSH_SPEED);
                    }
                }
            }
        } else if ((life_tick == BH_HD_RING_PULSE_TICK) && ((ring->flags & BH_HD_RING_FLAG_NO_BUILDING_DMG) == 0U)) {
            u32 actor_count = gArenaWork_0230;
            u32 idx;

            for (idx = 0U; idx < actor_count; idx = (idx + 1U) & BH_HD_BYTE_MASK) {
                BhDispActorSlot *actor = &actors[active_actors[idx]];
                s32 dx = (s32)ring->pos_x - (s32)actor->pos_x;
                s32 dy = (s32)ring->pos_y - (s32)actor->pos_y;
                s32 dz = (s32)ring->pos_z - (s32)actor->pos_z;
                s32 scale_s = (s32)unit->scale;

                if (((dx * dx) + (dy * dy) + (dz * dz)) <
                    (actor_specs[actor->species_id].hit_radius_sq + (scale_s * scale_s))) {
                    CameraAnd_064(&actor->pos_x);
                }
            }
        }
        unit_idx = next_idx;
    }
}

/* Renders all active shockwave rings with animated ring textures and faded alpha. */
void HudAnd_069(void) {
    s16 unit_idx = gArenaWork_0385;
    BhDispEffectUnit *units = BhDisp_GetUnits();

    BhDisp_EmitGfxCmd(BH_HD_GFX_PIPESYNC, 0U);
    BhDisp_EmitGfxCmd(BH_HD_GFX_RDPTILESYNC, 0U);
    BhDisp_EmitGfxCmd(BH_HD_GFX_SETOTHERMODE_H_14, 0x00100000U);
    BhDisp_EmitGfxCmd(BH_HD_GFX_SETOTHERMODE_L, BH_HD_GFX_SETOTHERMODE_L_W1);
    BhDisp_EmitGfxCmd(BH_HD_GFX_SET_GEOMMODE, 0x00032000U);
    BhDisp_EmitGfxCmd(BH_HD_GFX_SET_GEOMMODE, 1U);
    BhDisp_EmitGfxCmd(BH_HD_GFX_SETOTHERMODE_H_13, 0x00080000U);
    BhDisp_EmitGfxCmd(BH_HD_GFX_SETOTHERMODE_H_0E, 0U);
    BhDisp_EmitGfxCmd(BH_HD_GFX_SETOTHERMODE_H_10, 0U);
    BhDisp_EmitGfxCmd(BH_HD_GFX_SP_TEXTURE_ON, BH_HD_GFX_SP_TEXTURE_SCALE_10);
    BhDisp_EmitGfxCmd(BH_HD_GFX_SETCOMBINE_RING_W0, BH_HD_GFX_SETCOMBINE_RING_W1);

    while ((unit_idx != BH_HD_UNIT_LIST_TAIL) && (unit_idx != BH_HD_UNIT_LIST_EMPTY)) {
        BhDispEffectUnit *unit = &units[unit_idx];
        BhDispRingPayload *ring = &unit->data.ring;

        if (ring->life_tick >= BH_HD_RING_MIN_RENDER_LIFE) {
            s32 abs_scale = BhDisp_AbsS32((s32)unit->scale);
            f32 scale_factor;
            Vec3s scale_vec;
            s32 life_tick = ring->life_tick;

            if (life_tick < BH_HD_RING_GROW_SPLIT_TICK) {
                scale_factor = BH_HD_RING_GROW_SCALE_STEP * (f32)(life_tick - BH_HD_RING_GROW_LIFE_BASE);
            } else {
                scale_factor = BH_HD_RING_SHRINK_SCALE_BASE +
                               (BH_HD_RING_SHRINK_SCALE_STEP * (f32)(BH_HD_RING_GROW_SPLIT_TICK - life_tick));
            }
            scale_vec.x = (s16)(s32)((f32)abs_scale * scale_factor);
            scale_vec.y = scale_vec.x;
            scale_vec.z = scale_vec.x;

            if (BhDisp_IsVisible(ring->pos_x, ring->pos_z, (u16)scale_vec.x) != 0) {
                Vec3s pos_vec;
                Vec3s rot_vec;
                u8 alpha;
                u32 rgb_packed;
                s32 tex_offset;
                void *mtx_raw = BhDisp_AddrToPtr((u32)gBhState_0024);
                s32 *mtx_ptr = mtx_raw;

                if (ring->life_tick < BH_HD_RING_GROW_SPLIT_TICK) {
                    alpha = BhDisp_FloatToAlphaU8(
                        (f32)(ring->life_tick - BH_HD_RING_GROW_ALPHA_BASE) * BH_HD_RING_GROW_ALPHA_STEP);
                } else {
                    alpha = BhDisp_FloatToAlphaU8(
                        BH_HD_RING_SHRINK_ALPHA_BASE +
                        ((f32)(BH_HD_RING_GROW_SPLIT_TICK - ring->life_tick) * BH_HD_RING_SHRINK_ALPHA_STEP));
                }

                rgb_packed = ((u32)ring->color_r << 24) | ((u32)ring->color_g << 16) | ((u32)ring->color_b << 8);
                BhDisp_EmitGfxCmd(BH_HD_GFX_SETPRIMCOLOR, rgb_packed | (u32)alpha);

                pos_vec.x = ring->pos_x;
                pos_vec.y = ring->pos_y;
                pos_vec.z = ring->pos_z;
                rot_vec.x = (s16)(ring->life_tick << BH_HD_RING_ROT_X_SHIFT);
                rot_vec.y = 0;
                rot_vec.z = 0;
                tex_offset = (ring->life_tick % BH_HD_RING_TEX_FRAME_COUNT) << BH_HD_RING_TEX_FRAME_SHIFT;

                Render_Routine_003(&pos_vec.x, &rot_vec.x, &scale_vec.x, mtx_ptr);
                BhDisp_EmitTextureSetup(
                    BH_HD_GFX_SETTIMG_I8,
                    BhDisp_PtrToAddr(&gRspSegment_0101[tex_offset]),
                    BH_HD_GFX_SETTILE_LOAD_I8,
                    BH_HD_GFX_SETTILE_LOAD_RING_W1,
                    BH_HD_GFX_LOADBLOCK_16X16,
                    BH_HD_GFX_SETTILE_DRAW_RING,
                    BH_HD_GFX_SETTILE_DRAW_RING_W1,
                    BH_HD_GFX_SETTILESIZE_16X16);
                BhDisp_EmitGfxCmd(BH_HD_GFX_PIPESYNC, 0U);
                BhDisp_EmitGfxCmd(BH_HD_GFX_RDPTILESYNC, 0U);
                BhDisp_EmitGfxCmd(BH_HD_GFX_MTX, (u32)gBhState_0024 & BH_HD_K0_PHYS_MASK);
                gBhState_0024 += BH_HD_RING_MTX_STRIDE;
                BhDisp_EmitGfxCmd(BH_HD_GFX_DL, BhDisp_PtrToAddr(gRspSegment_0102));
                BhDisp_EmitGfxCmd(BH_HD_GFX_POPMTX, 0U);
                gArenaWork_0412 += BH_HD_RING_LINE_COST;
            }
        }
        unit_idx = unit->next_idx;
    }
}

/* Spawns a blast flash effect with default spark burst enabled. */
void HudAnd_070(s16 pos_x, s16 pos_y, s16 pos_z, s32 radius, u8 color_r, u8 color_g, u8 color_b) {
    HudAnd_071(pos_x, pos_y, pos_z, radius & (s32)BH_HD_HALFWORD_MASK, color_r, color_g, color_b, 1);
}

/* Spawns a blast flash effect with dynamic lighting, camera shake, and radial spark streaks. */
s16 HudAnd_071(
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s32 radius,
    u8 color_r,
    u8 color_g,
    u8 color_b,
    s32 spawn_sparks) {
    s32 clamped_radius = radius & (s32)BH_HD_HALFWORD_MASK;
    s16 unit_idx;

    if (BhDisp_IsVisible(pos_x, pos_z, (u16)(clamped_radius * 2)) == 0) {
        return BH_HD_UNIT_INVALID;
    }

    unit_idx = PlayerControl_072(BH_HD_PERM_SLOT_FLASH, BH_HD_POOL_PERMANENT);
    if (unit_idx != BH_HD_UNIT_INVALID) {
        BhDispEffectUnit *units = BhDisp_GetUnits();
        BhDispEffectUnit *unit = &units[unit_idx];
        BhDispFlashPayload *flash = &unit->data.flash;
        u8 light_id;
        s32 spark_count;
        void *payload_raw = flash;

        WaveAnd_058(payload_raw, BH_HD_FLASH_WAVE_MODEL_ID, pos_x, pos_y, pos_z, BH_HD_FLASH_WAVE_SCALE);
        unit->scale = (s16)clamped_radius;
        flash->pos_x = pos_x;
        flash->pos_y = pos_y;
        flash->pos_z = pos_z;
        flash->color_r = color_r;
        flash->color_g = color_g;
        flash->color_b = color_b;
        flash->tick = 0U;
        flash->alpha = BH_HD_RGB_MAX;

        light_id = DestructiblesAnd_015(
            pos_x,
            pos_y,
            pos_z,
            BH_HD_FLASH_LIGHT_KIND,
            (u16)(clamped_radius / BH_HD_FLASH_LIGHT_LIFE_DIV));
        flash->light_id = light_id;
        DestructiblesAnd_021(light_id, (s8)(clamped_radius / BH_HD_FLASH_LIGHT_INTENSITY_DIV), 0);

        if ((u32)gArenaWork_0410 == BH_HD_FLASH_LOAD_MEDIUM) {
            spark_count = 2;
        } else if ((u32)gArenaWork_0410 == BH_HD_FLASH_LOAD_HIGH) {
            spark_count = 0;
        } else {
            spark_count = (Core_Routine_037() % 3) + 3;
        }

        if (clamped_radius >= BH_HD_FLASH_SHAKE_HIGH_THRESH) {
            WaveAnd_046(pos_x, pos_y, pos_z, BH_HD_FLASH_SHAKE_HIGH);
        } else if (clamped_radius >= BH_HD_FLASH_SHAKE_MED_THRESH) {
            WaveAnd_046(pos_x, pos_y, pos_z, BH_HD_FLASH_SHAKE_MED);
        } else if (clamped_radius >= BH_HD_FLASH_SHAKE_LOW_THRESH) {
            WaveAnd_046(pos_x, pos_y, pos_z, BH_HD_FLASH_SHAKE_LOW);
        }

        if ((spawn_sparks == 1) && (spark_count > 0)) {
            s32 half_radius = clamped_radius / 2;
            s32 idx;

            for (idx = 0; idx < spark_count; idx += 1) {
                Vec3f dir;
                s16 streak_len = (s16)(((Core_Routine_037() % clamped_radius) / 4) + half_radius);
                f32 len_f = (f32)streak_len;

                dir.x = BhDisp_RandomSparkAxis();
                dir.y = BhDisp_RandomSparkAxis();
                dir.z = BhDisp_RandomSparkAxis();
                PlayerControl_059(&dir.x, &dir.x);

                HudAnd_078(
                    pos_x,
                    pos_y,
                    pos_z,
                    (s16)((s32)pos_x + (s32)(dir.x * len_f)),
                    (s16)(pos_y + (s16)(s32)(dir.y * len_f)),
                    (s16)(pos_z + (s16)(s32)(dir.z * len_f)),
                    (s16)((Core_Routine_037() % BH_HD_FLASH_SPARK_LIFE_MOD) + BH_HD_FLASH_SPARK_LIFE_BASE));
            }
        }
    }

    return unit_idx;
}

/* Advances blast flash fade/brightening timers and pulses attached point lights. */
void HudAnd_072(void) {
    s16 unit_idx = gArenaWork_0382;
    BhDispEffectUnit *units = BhDisp_GetUnits();

    if ((unit_idx == BH_HD_UNIT_LIST_TAIL) || (unit_idx == BH_HD_UNIT_LIST_EMPTY)) {
        PlayerControl_068(BH_HD_PERM_SLOT_FLASH, BH_HD_POOL_PERMANENT);
        return;
    }

    while ((unit_idx != BH_HD_UNIT_LIST_TAIL) && (unit_idx != BH_HD_UNIT_LIST_EMPTY)) {
        BhDispEffectUnit *unit = &units[unit_idx];
        BhDispFlashPayload *flash = &unit->data.flash;
        s16 next_idx = unit->next_idx;

        if ((flash->tick & BH_HD_FLASH_TICK_PAUSE_BIT) == 0U) {
            if (flash->tick == BH_HD_FLASH_TICK_EXPIRE) {
                PlayerControl_076(unit_idx, BH_HD_PERM_SLOT_FLASH, BH_HD_POOL_PERMANENT);
            } else {
                if (flash->tick == BH_HD_FLASH_TICK_LIGHT_PULSE) {
                    DestructiblesAnd_020(flash->light_id, BH_HD_FLASH_LIGHT_PULSE_VAL);
                }
                if ((s32)flash->tick >= BH_HD_FLASH_TICK_FADE_START) {
                    s32 faded_alpha = (s32)flash->alpha - BH_HD_FLASH_ALPHA_STEP;

                    flash->alpha = (faded_alpha < 0) ? 0U : (u8)faded_alpha;
                }
                flash->tick = (u8)(flash->tick + 1U);
                if (flash->tick >= BH_HD_FLASH_TICK_BRIGHT_START) {
                    flash->color_r = BhDisp_AddClampedU8(flash->color_r, BH_HD_FLASH_RGB_STEP);
                    flash->color_g = BhDisp_AddClampedU8(flash->color_g, BH_HD_FLASH_RGB_STEP);
                    flash->color_b = BhDisp_AddClampedU8(flash->color_b, BH_HD_FLASH_RGB_STEP);
                }
            }
        }
        unit_idx = next_idx;
    }
}
