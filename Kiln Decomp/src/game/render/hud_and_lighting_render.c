/* Energy barrier, burning vent, electric beam, and ring-weapon bullet effects update and rendering. */
#include "game_api.h"
#include "render/hud_and_lighting_render.h"

STATIC_ASSERT(sizeof(BhHlrGfxCmd) == 0x08, "BhHlrGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhHlrVtx) == 0x10, "BhHlrVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhHlrBarrierColorPair) == 0x08, "BhHlrBarrierColorPair must be 8 bytes");
STATIC_ASSERT(sizeof(BhHlrSmokeParticle) == 0x14, "BhHlrSmokeParticle must be 20 bytes");
STATIC_ASSERT(sizeof(BhHlrBuildingSlot) == 0x18, "BhHlrBuildingSlot must be 24 bytes");
STATIC_ASSERT(sizeof(BhHlrUnitPayload) == 0x14, "BhHlrUnitPayload must be 20 bytes");
STATIC_ASSERT(sizeof(BhHlrEffectUnit) == 0x1C, "BhHlrEffectUnit must be 28 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *BhHlr_AddrToPtr(u32 addr) {
    BhHlrAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without casts. */
static u32 BhHlr_PtrToAddr(void *ptr) {
    BhHlrAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base pointer to the 0x1C-byte shared effect unit pool at gArenaWork_0024. */
static BhHlrEffectUnit *BhHlr_GetUnits(void) {
    void *raw = &gArenaWork_0024;

    return raw;
}

/* Returns the base pointer to the 0x14-byte smoke/spark pool at gArenaWork_0415. */
static BhHlrSmokeParticle *BhHlr_GetSmokePool(void) {
    void *raw = &gArenaWork_0415;

    return raw;
}

/* Returns the base pointer to the 0x18-byte building slot table at gBhState_0015. */
static BhHlrBuildingSlot *BhHlr_GetBuildings(void) {
    void *raw = &gBhState_0015;

    return raw;
}

/* Returns the base pointer to the barrier gradient palette table at gGameData_0217. */
static const BhHlrBarrierColorPair *BhHlr_GetBarrierPalette(void) {
    void *raw = &gGameData_0217;

    return raw;
}

/* Returns whether a unit index represents a valid active entry in an effect chain. */
static s32 BhHlr_IsUnitValid(s16 unit_idx) {
    return (unit_idx != BH_HLR_UNIT_LIST_TAIL) && (unit_idx != BH_HLR_UNIT_LIST_EMPTY);
}

/* Appends one 8-byte RSP/RDP display list command pair into gBhState_0023. */
static void BhHlr_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhHlr_AddrToPtr(gBhState_0023);
    BhHlrGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhHlrGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Emits the 32x32 IA8 TMEM load and tile setup commands for barrier and beam quads. */
static void BhHlr_EmitIa8QuadTexture(u32 tex_phys) {
    BhHlr_EmitGfxCmd(BH_HLR_DL_PIPESYNC, 0U);
    BhHlr_EmitGfxCmd(BH_HLR_DL_SETTIMG_IA8, tex_phys);
    BhHlr_EmitGfxCmd(BH_HLR_DL_SETTILE_LOAD, BH_HLR_DL_SETTILE_LOAD_W1);
    BhHlr_EmitGfxCmd(BH_HLR_DL_LOADSYNC, 0U);
    BhHlr_EmitGfxCmd(BH_HLR_DL_LOADBLOCK, BH_HLR_DL_LOADBLOCK_32X32);
    BhHlr_EmitGfxCmd(BH_HLR_DL_PIPESYNC, 0U);
    BhHlr_EmitGfxCmd(BH_HLR_DL_SETTILE_DRAW, BH_HLR_DL_SETTILE_DRAW_W1);
    BhHlr_EmitGfxCmd(BH_HLR_DL_SETTILESIZE, BH_HLR_DL_SETTILESIZE_32X32);
    BhHlr_EmitGfxCmd(BH_HLR_DL_PIPESYNC, 0U);
}

/* Populates a single F3DEX textured/colored vertex entry. */
static void BhHlr_WriteVtx(
    BhHlrVtx *dst,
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

/* Checks whether a world bounding circle is within the active camera frustum. */
static s32 BhHlr_IsVisible(s16 pos_x, s16 pos_z, u16 radius) {
    return PlayerControl_021(
        pos_x,
        pos_z,
        radius,
        (s16)(s32)(gBhConstFlt_0062 * BH_HLR_WORLD_SCALE),
        (s16)(s32)(gBhConstFlt_0064 * BH_HLR_WORLD_SCALE),
        BH_HLR_CAM_YAW_OFFSET - (s32)gBhState_0416);
}

/* Tests whether an entity lies inside the scaled barrier footprint and deals contact damage. */
static s32 BhHlr_CheckBarrierDamage(
    BhHlrEntityView *entity,
    const BhHlrBarrierHeadPayload *head,
    const BhHlrBarrierTailPayload *tail
) {
    s32 dx = (s32)(entity->pos_x - head->pos_x) >> 2;
    s32 dz = (s32)(entity->pos_z - head->pos_z) >> 2;
    s32 dist_sq = (dx * dx) + (dz * dz);
    s32 rx = (s32)tail->radius_x;

    if ((f64)dist_sq < ((f64)(rx * rx) / BH_HLR_BARRIER_DIST_DIV)) {
        WeaponsAnd_053(&entity->pos_x, BH_HLR_BARRIER_HIT_DAMAGE);
    }
    return dist_sq;
}

/* Computes quarter-vector XZ rotation for electric beam side branches. */
static void BhHlr_RotateQuarterXZ(f64 qx, f64 qz, u16 angle, s16 *out_x, s16 *out_z) {
    f64 cos_val = (f64)(f32)coss(angle) / BH_HLR_ARC_TRIG_NORM;
    f64 sin_val = (f64)(f32)sins(angle) / BH_HLR_ARC_TRIG_NORM;

    *out_x = (s16)(s32)((sin_val * qz) + (qx * cos_val));
    *out_z = (s16)(s32)((qz * cos_val) - (sin_val * qx));
}

/* Updates all active building barrier effects: contact damage, frame cycling, waves, and sparks. */
void HudAnd_085(s8 unused_arg) {
    BhHlrEffectUnit *units = BhHlr_GetUnits();
    s16 cur_idx = gArenaWork_0386;
    s32 dist_sq = 0;

    (void)unused_arg;

    if (!BhHlr_IsUnitValid(cur_idx)) {
        PlayerControl_068(BH_HLR_SLOT_BARRIER, BH_HLR_POOL_PERMANENT);
        return;
    }

    while (BhHlr_IsUnitValid(cur_idx)) {
        BhHlrEffectUnit *head = &units[cur_idx];
        BhHlrBarrierHeadPayload *head_data = &head->payload.barrier_head;
        BhHlrEffectUnit *tail = &units[head->next_unit];
        BhHlrBarrierTailPayload *tail_data = &tail->payload.barrier_tail;
        s32 side_idx;

        if (head_data->damage_active != 0U) {
            void *player_raw = BhHlr_AddrToPtr(gBhState_0019);
            BhHlrEntityView *player = player_raw;

            dist_sq = BhHlr_CheckBarrierDamage(player, head_data, tail_data);
            if (gGameData_0007 != gBhState_0019) {
                void *veh_raw = BhHlr_AddrToPtr(gGameData_0007);
                BhHlrEntityView *veh = veh_raw;

                if ((veh->flags_20 & BH_HLR_BARRIER_VEH_ACTIVE_FLAG) != 0U) {
                    dist_sq = BhHlr_CheckBarrierDamage(veh, head_data, tail_data);
                }
            }
        }

        if ((s32)head_data->fade >= (s32)BH_HLR_BARRIER_FADE_STEP) {
            head_data->fade = (u8)(head_data->fade - BH_HLR_BARRIER_FADE_STEP);
        }

        for (side_idx = 0; side_idx < BH_HLR_BARRIER_SIDE_COUNT; side_idx++) {
            u8 next_frame = (u8)(tail_data->tex_frames[side_idx] + 1U);

            if (next_frame >= BH_HLR_BARRIER_FRAME_COUNT) {
                next_frame = 0U;
            }
            tail_data->tex_frames[side_idx] = next_frame;
        }

        if (head_data->style == BH_HLR_BARRIER_MODE_FADE) {
            WaveAnd_061(head_data->pos_x, head_data->pos_y, head_data->pos_z, BH_HLR_BARRIER_WAVE_FADE_ID, cur_idx);
        } else if ((head_data->style == BH_HLR_BARRIER_MODE_PULSE) && (dist_sq < BH_HLR_BARRIER_PULSE_DIST_MAX)) {
            u32 tick = gBhState_0017;

            WaveAnd_058(
                &head_data->pos_x,
                BH_HLR_BARRIER_WAVE_PULSE_ID,
                head_data->pos_x,
                head_data->pos_y,
                head_data->pos_z,
                BH_HLR_BARRIER_WAVE_PULSE_SCL);
            if ((tick & 3U) == 0U) {
                WaveAnd_058(
                    NULL,
                    BH_HLR_BARRIER_WAVE_RING_ID,
                    head_data->pos_x,
                    head_data->pos_y,
                    head_data->pos_z,
                    BH_HLR_BARRIER_WAVE_RING_SCL);
            }
            if ((tick & 1U) == 0U) {
                WaveAnd_046(head_data->pos_x, head_data->pos_y, head_data->pos_z, BH_HLR_BARRIER_RIPPLE_SCALE);
            }
        }

        if (head_data->style == BH_HLR_BARRIER_MODE_FADE) {
            s32 rand_x;
            s32 rand_z;

            tail->scale = (s16)(((s32)head->scale * (BH_HLR_BARRIER_ALPHA_MAX - (s32)head_data->fade)) /
                                BH_HLR_BARRIER_ALPHA_MAX);
            rand_x = Core_Routine_037() & 0xFFFF;
            rand_z = Core_Routine_037() & 0xFFFF;
            DestructiblesAnd_015(
                (s16)(((rand_x % ((s32)tail_data->radius_x * 2)) + head_data->pos_x) - tail_data->radius_x),
                (s16)((tail->scale / 2) + head_data->pos_y),
                (s16)(((rand_z % ((s32)tail_data->radius_z * 2)) + head_data->pos_z) - tail_data->radius_z),
                BH_HLR_BARRIER_SPARK_KIND,
                (u16)((Core_Routine_037() % BH_HLR_BARRIER_SPARK_LIFE_MOD) + BH_HLR_BARRIER_SPARK_LIFE_BASE));
        } else {
            tail->scale = head->scale;
        }

        cur_idx = tail->next_unit;
    }
}

/* Emits display list commands and four vertices for a single vertical barrier wall quad. */
void HudAnd_086(s16 x0, s16 x1, s16 z0, s16 z1, s16 y_bot, s16 y_top, u8 tex_frame, u8 palette_idx) {
    const BhHlrBarrierColorPair *palette = BhHlr_GetBarrierPalette();
    const BhHlrBarrierColorPair *colors = &palette[palette_idx];
    u32 tex_offset = (u32)tex_frame << BH_HLR_TEX_FRAME_SHIFT;
    u32 tex_phys = BhHlr_PtrToAddr(&gRspSegment_0022[tex_offset]) & BH_HLR_K0_PHYS_MASK;
    void *vtx_raw = BhHlr_AddrToPtr(gBhState_0040);
    BhHlrVtx *vtx = vtx_raw;
    u32 vtx_phys = gBhState_0040 & BH_HLR_K0_PHYS_MASK;
    s16 fx0 = (s16)(s32)(f32)x0;
    s16 fx1 = (s16)(s32)(f32)x1;
    s16 fz0 = (s16)(s32)(f32)z0;
    s16 fz1 = (s16)(s32)(f32)z1;
    s16 fy_bot = (s16)(s32)(f32)y_bot;
    s16 fy_top = (s16)(s32)(f32)y_top;

    BhHlr_EmitIa8QuadTexture(tex_phys);

    gBhState_0040 += (u32)(BH_HLR_QUAD_VTX_COUNT * (s32)sizeof(BhHlrVtx));

    BhHlr_WriteVtx(
        &vtx[0],
        fx0,
        fy_top,
        fz0,
        BH_HLR_BARRIER_TC_S_MIN,
        0,
        colors->top_r,
        colors->top_g,
        colors->top_b,
        colors->top_a);
    BhHlr_WriteVtx(
        &vtx[1],
        fx1,
        fy_top,
        fz1,
        BH_HLR_BARRIER_TC_S_MAX,
        0,
        colors->top_r,
        colors->top_g,
        colors->top_b,
        colors->top_a);
    BhHlr_WriteVtx(
        &vtx[2],
        fx1,
        fy_bot,
        fz1,
        BH_HLR_BARRIER_TC_S_MAX,
        BH_HLR_BARRIER_TC_T_MAX,
        colors->bot_r,
        colors->bot_g,
        colors->bot_b,
        colors->bot_a);
    BhHlr_WriteVtx(
        &vtx[3],
        fx0,
        fy_bot,
        fz0,
        BH_HLR_BARRIER_TC_S_MIN,
        BH_HLR_BARRIER_TC_T_MAX,
        colors->bot_r,
        colors->bot_g,
        colors->bot_b,
        colors->bot_a);

    BhHlr_EmitGfxCmd(BH_HLR_DL_VTX_4, vtx_phys);
    BhHlr_EmitGfxCmd(BH_HLR_DL_TRI2, BH_HLR_DL_TRI2_BARRIER_W1);
}

/* Renders all visible octagonal building barriers and submits their dynamic ground lights. */
void HudAnd_087(void) {
    BhHlrEffectUnit *units = BhHlr_GetUnits();
    const BhHlrBarrierColorPair *palette = BhHlr_GetBarrierPalette();
    s16 cur_idx = gArenaWork_0386;

    BhHlr_EmitGfxCmd(BH_HLR_DL_PIPESYNC, 0U);
    BhHlr_EmitGfxCmd(BH_HLR_DL_COMBINE_W0, BH_HLR_DL_COMBINE_W1);
    BhHlr_EmitGfxCmd(BH_HLR_DL_PIPESYNC, 0U);

    while (BhHlr_IsUnitValid(cur_idx)) {
        BhHlrEffectUnit *head = &units[cur_idx];
        BhHlrBarrierHeadPayload *head_data = &head->payload.barrier_head;
        BhHlrEffectUnit *tail = &units[head->next_unit];
        BhHlrBarrierTailPayload *tail_data = &tail->payload.barrier_tail;

        if (BhHlr_IsVisible(
                head_data->pos_x,
                head_data->pos_z,
                (u16)(tail_data->radius_x + tail_data->radius_z)) != 0) {
            s16 rx = tail_data->radius_x;
            s16 rz = tail_data->radius_z;
            s16 half_rx = (s16)(rx / 2);
            s16 half_rz = (s16)(rz / 2);
            s16 cx = head_data->pos_x;
            s16 cz = head_data->pos_z;
            s16 y_bot = head_data->pos_y;
            s16 y_top = (s16)(tail->scale + y_bot);
            s16 vx[BH_HLR_BARRIER_SIDE_COUNT];
            s16 vz[BH_HLR_BARRIER_SIDE_COUNT];
            u8 light_rgb[3];
            s16 light_pos[2];
            s32 side_idx;

            vx[0] = (s16)(cx - half_rx);
            vz[0] = (s16)(cz + rz);
            vx[1] = (s16)(cx + half_rx);
            vz[1] = (s16)(cz + rz);
            vx[2] = (s16)(cx + rx);
            vz[2] = (s16)(cz + half_rz);
            vx[3] = (s16)(cx + rx);
            vz[3] = (s16)(cz - half_rz);
            vx[4] = (s16)(cx + half_rx);
            vz[4] = (s16)(cz - rz);
            vx[5] = (s16)(cx - half_rx);
            vz[5] = (s16)(cz - rz);
            vx[6] = (s16)(cx - rx);
            vz[6] = (s16)(cz - half_rz);
            vx[7] = (s16)(cx - rx);
            vz[7] = (s16)(cz + half_rz);

            for (side_idx = 0; side_idx < BH_HLR_BARRIER_SIDE_COUNT; side_idx++) {
                s32 next_side = (side_idx + 1) % BH_HLR_BARRIER_SIDE_COUNT;

                HudAnd_086(
                    vx[side_idx],
                    vx[next_side],
                    vz[side_idx],
                    vz[next_side],
                    y_bot,
                    y_top,
                    tail_data->tex_frames[side_idx],
                    head_data->style);
            }

            light_rgb[0] = (u8)(palette[head_data->style].top_r -
                                (Core_Routine_037() % BH_HLR_BARRIER_LIGHT_JITTER));
            light_rgb[1] = (u8)(palette[head_data->style].top_g -
                                (Core_Routine_037() % BH_HLR_BARRIER_LIGHT_JITTER));
            light_rgb[2] = (u8)(palette[head_data->style].top_b -
                                (Core_Routine_037() % BH_HLR_BARRIER_LIGHT_JITTER));
            light_pos[0] = cx;
            light_pos[1] = cz;
            TerrainCollision_112(light_pos, light_rgb, rx, BH_HLR_BARRIER_LIGHT_INTENSITY);
        }

        cur_idx = tail->next_unit;
    }
}

/* Removes the barrier effect owned by building_id and clears the building's barrier flag. */
void HudAnd_088(u8 building_id) {
    BhHlrEffectUnit *units = BhHlr_GetUnits();
    BhHlrBuildingSlot *buildings = BhHlr_GetBuildings();
    s16 cur_idx = gArenaWork_0386;

    while (BhHlr_IsUnitValid(cur_idx)) {
        BhHlrEffectUnit *head = &units[cur_idx];
        BhHlrEffectUnit *tail = &units[head->next_unit];

        if ((s16)building_id == head->payload.barrier_head.building_id) {
            PlayerControl_078(cur_idx, (s8)BH_HLR_SLOT_BARRIER, BH_HLR_POOL_PERMANENT);
            buildings[building_id].flags_08 &= ~BH_HLR_BUILDING_FLAG_BARRIER;
            return;
        }

        cur_idx = tail->next_unit;
    }
}

/* Updates active burning vent / crater emitters, spawning smoke, embers, and ejected debris. */
void HudAnd_089(void) {
    BhHlrEffectUnit *units = BhHlr_GetUnits();
    BhHlrSmokeParticle *smoke_pool = BhHlr_GetSmokePool();
    s16 cur_idx = gArenaWork_0388;

    if (gBhState_0051 != BH_HLR_GAME_MODE_ACTIVE) {
        return;
    }

    if (!BhHlr_IsUnitValid(cur_idx)) {
        PlayerControl_068(BH_HLR_SLOT_VENT, BH_HLR_POOL_PERMANENT);
        return;
    }

    while (BhHlr_IsUnitValid(cur_idx)) {
        BhHlrEffectUnit *unit = &units[cur_idx];
        BhHlrVentPayload *vent = &unit->payload.vent;
        s16 radius = unit->scale;

        if (BhHlr_IsVisible(vent->pos_x, vent->pos_z, (u16)radius) != 0) {
            if ((Core_Routine_037() % BH_HLR_VENT_SMOKE_CHANCE_MOD) < BH_HLR_VENT_SMOKE_CHANCE_MAX) {
                s32 rand_x = Core_Routine_037() & 0xFFFF;
                s32 rand_z = Core_Routine_037() & 0xFFFF;
                s32 half_radius = (s32)radius / 2;
                u8 smoke_idx = DestructiblesAnd_015(
                    (s16)(((rand_x % (s32)radius) + vent->pos_x) - half_radius),
                    (s16)(vent->pos_y + BH_HLR_VENT_Y_OFFSET),
                    (s16)(((rand_z % (s32)radius) + vent->pos_z) - half_radius),
                    BH_HLR_VENT_SMOKE_KIND,
                    (u16)(((Core_Routine_037() % (s32)radius) / 4) + BH_HLR_VENT_SMOKE_LIFE_BASE));

                if (smoke_idx != 0xFFU) {
                    BhHlrSmokeParticle *smoke = &smoke_pool[smoke_idx];

                    smoke->color_r = (u8)((Core_Routine_037() % BH_HLR_VENT_SMOKE_RGB_MOD) + BH_HLR_VENT_SMOKE_RGB_BASE);
                    smoke->color_g = (u8)((Core_Routine_037() % BH_HLR_VENT_SMOKE_RGB_MOD) + BH_HLR_VENT_SMOKE_RGB_BASE);
                    smoke->color_b = (u8)((Core_Routine_037() % BH_HLR_VENT_SMOKE_RGB_MOD) + BH_HLR_VENT_SMOKE_RGB_BASE);
                    smoke->mode_11 = BH_HLR_VENT_SMOKE_MODE;
                }
            }

            if ((Core_Routine_037() % BH_HLR_VENT_SPARK_CHANCE_MOD) < BH_HLR_VENT_SPARK_CHANCE_MAX) {
                s32 rand_vx = Core_Routine_037() & 0xFFFF;
                s32 rand_vy = Core_Routine_037() & 0xFFFF;
                s32 rand_vz = Core_Routine_037() & 0xFFFF;
                s32 rand_size = Core_Routine_037() & 0xFFFF;
                s32 rand_count = Core_Routine_037() & 0xFFFF;

                HudAnd_033(
                    vent->pos_x,
                    (s16)(vent->pos_y + BH_HLR_VENT_Y_OFFSET),
                    vent->pos_z,
                    (s8)((rand_vx % BH_HLR_VENT_SPARK_VEL_MOD) - BH_HLR_VENT_SPARK_VEL_BIAS),
                    (s8)((rand_vy % BH_HLR_VENT_SPARK_VELY_MOD) + BH_HLR_VENT_SPARK_VELY_BASE),
                    (s8)((rand_vz % BH_HLR_VENT_SPARK_VEL_MOD) - BH_HLR_VENT_SPARK_VEL_BIAS),
                    (u8)((rand_size % BH_HLR_VENT_SPARK_SIZE_MOD) + BH_HLR_VENT_SPARK_SIZE_BASE),
                    BH_HLR_VENT_SPARK_PARAM7,
                    (u8)((rand_count % BH_HLR_VENT_SPARK_COUNT_MOD) + BH_HLR_VENT_SPARK_COUNT_BASE),
                    (u8)((Core_Routine_037() % BH_HLR_VENT_SPARK_LIFE_MOD) + BH_HLR_VENT_SPARK_LIFE_BASE),
                    BH_HLR_VENT_SPARK_R,
                    BH_HLR_VENT_SPARK_G,
                    BH_HLR_VENT_SPARK_B,
                    BH_HLR_VENT_SPARK_A);

                if ((Core_Routine_037() % BH_HLR_VENT_DEBRIS_CHANCE_MOD) < BH_HLR_VENT_DEBRIS_CHANCE_MAX) {
                    s32 rand_debris = Core_Routine_037() & 0xFFFF;

                    HudAnd_018(
                        vent->pos_x,
                        (s16)(vent->pos_y + BH_HLR_VENT_Y_OFFSET),
                        vent->pos_z,
                        (s16)((rand_debris % BH_HLR_VENT_DEBRIS_COUNT_MOD) + BH_HLR_VENT_DEBRIS_COUNT_BASE),
                        BH_HLR_VENT_DEBRIS_VEL_Y,
                        (u16)((Core_Routine_037() % (s32)radius) + (s32)radius),
                        gRspSegment_0140,
                        BH_HLR_VENT_DEBRIS_KIND);
                }
            }
        }

        cur_idx = unit->next_unit;
    }
}

/* Spawns a transient electric beam arc between two world endpoints and returns its unit index. */
s16 HudAnd_090(s16 start_x, s16 start_y, s16 start_z, s16 end_x, s16 end_y, s16 end_z) {
    s16 unit_idx = PlayerControl_072(BH_HLR_SLOT_ARC, BH_HLR_POOL_PERMANENT);

    if (unit_idx != BH_HLR_UNIT_INVALID) {
        BhHlrEffectUnit *units = BhHlr_GetUnits();
        BhHlrEffectUnit *unit = &units[unit_idx];
        BhHlrBeamPayload *beam = &unit->payload.beam;

        unit->scale = BH_HLR_ARC_SCALE;
        beam->start_x = start_x;
        beam->start_y = start_y;
        beam->start_z = start_z;
        beam->end_x = end_x;
        beam->end_y = end_y;
        beam->end_z = end_z;
        beam->age = 0U;
        DestructiblesAnd_015(start_x, start_y, start_z, BH_HLR_ARC_SPARK_KIND, BH_HLR_ARC_SPARK_LIFE);
    }

    return unit_idx;
}

/* Advances electric beam ages and frees beams that have reached their 9-frame lifetime. */
void HudAnd_091(void) {
    BhHlrEffectUnit *units = BhHlr_GetUnits();
    s16 cur_idx = gArenaWork_0389;

    if (!BhHlr_IsUnitValid(cur_idx)) {
        PlayerControl_068(BH_HLR_SLOT_ARC, BH_HLR_POOL_PERMANENT);
        return;
    }

    while (BhHlr_IsUnitValid(cur_idx)) {
        BhHlrEffectUnit *unit = &units[cur_idx];
        s16 next_idx = unit->next_unit;

        if (unit->payload.beam.age == BH_HLR_ARC_MAX_AGE) {
            PlayerControl_076(cur_idx, BH_HLR_SLOT_ARC, BH_HLR_POOL_PERMANENT);
        } else {
            unit->payload.beam.age = (u8)(unit->payload.beam.age + 1U);
        }
        cur_idx = next_idx;
    }
}

/* Emits display list commands and a jittered electric quad segment between two world points. */
void HudAnd_092(s16 x0, s16 y0, s16 z0, s16 x1, s16 y1, s16 z1, u8 alpha) {
    s32 tex_variant = Core_Routine_037() % BH_HLR_ARC_TEX_VARIANTS;
    u32 tex_offset = (u32)tex_variant << BH_HLR_TEX_FRAME_SHIFT;
    u32 tex_phys = BhHlr_PtrToAddr(&gRspSegment_0033[tex_offset]) & BH_HLR_K0_PHYS_MASK;
    void *vtx_raw;
    BhHlrVtx *vtx;
    u32 vtx_phys;
    u8 color_r;
    u8 color_g;
    u8 color_b;

    BhHlr_EmitGfxCmd(BH_HLR_DL_PIPESYNC, 0U);
    BhHlr_EmitGfxCmd(BH_HLR_DL_COMBINE_W0, BH_HLR_DL_COMBINE_W1);
    BhHlr_EmitGfxCmd(BH_HLR_DL_PIPESYNC, 0U);
    BhHlr_EmitIa8QuadTexture(tex_phys);

    color_r = (u8)((Core_Routine_037() % BH_HLR_ARC_COLOR_MOD) + BH_HLR_ARC_R_BASE);
    color_g = (u8)((Core_Routine_037() % BH_HLR_ARC_COLOR_MOD) + BH_HLR_ARC_G_BASE);
    color_b = (u8)((Core_Routine_037() % BH_HLR_ARC_COLOR_MOD) + BH_HLR_ARC_B_BASE);

    vtx_raw = BhHlr_AddrToPtr(gBhState_0040);
    vtx = vtx_raw;
    vtx_phys = gBhState_0040 & BH_HLR_K0_PHYS_MASK;
    gBhState_0040 += (u32)(BH_HLR_QUAD_VTX_COUNT * (s32)sizeof(BhHlrVtx));

    BhHlr_WriteVtx(
        &vtx[0],
        (s16)((Core_Routine_037() % BH_HLR_ARC_JITTER_MOD) + x0 + BH_HLR_ARC_JITTER_OFFSET),
        (s16)((Core_Routine_037() % BH_HLR_ARC_JITTER_MOD) + y0 + BH_HLR_ARC_JITTER_OFFSET),
        (s16)((Core_Routine_037() % BH_HLR_ARC_JITTER_MOD) + z0 + BH_HLR_ARC_JITTER_OFFSET),
        0,
        0,
        color_r,
        color_g,
        color_b,
        alpha);
    BhHlr_WriteVtx(
        &vtx[1],
        (s16)((x0 - (Core_Routine_037() % BH_HLR_ARC_JITTER_MOD)) - BH_HLR_ARC_JITTER_OFFSET),
        (s16)((y0 - (Core_Routine_037() % BH_HLR_ARC_JITTER_MOD)) - BH_HLR_ARC_JITTER_OFFSET),
        (s16)((z0 - (Core_Routine_037() % BH_HLR_ARC_JITTER_MOD)) - BH_HLR_ARC_JITTER_OFFSET),
        0,
        BH_HLR_ARC_TC_MAX,
        color_r,
        color_g,
        color_b,
        alpha);
    BhHlr_WriteVtx(
        &vtx[2],
        (s16)((Core_Routine_037() % BH_HLR_ARC_JITTER_MOD) + x1 + BH_HLR_ARC_JITTER_OFFSET),
        (s16)((Core_Routine_037() % BH_HLR_ARC_JITTER_MOD) + y1 + BH_HLR_ARC_JITTER_OFFSET),
        (s16)((Core_Routine_037() % BH_HLR_ARC_JITTER_MOD) + z1 + BH_HLR_ARC_JITTER_OFFSET),
        BH_HLR_ARC_TC_MAX,
        BH_HLR_ARC_TC_MAX,
        color_r,
        color_g,
        color_b,
        alpha);
    BhHlr_WriteVtx(
        &vtx[3],
        (s16)((x1 - (Core_Routine_037() % BH_HLR_ARC_JITTER_MOD)) - BH_HLR_ARC_JITTER_OFFSET),
        (s16)((y1 - (Core_Routine_037() % BH_HLR_ARC_JITTER_MOD)) - BH_HLR_ARC_JITTER_OFFSET),
        (s16)((z1 - (Core_Routine_037() % BH_HLR_ARC_JITTER_MOD)) - BH_HLR_ARC_JITTER_OFFSET),
        BH_HLR_ARC_TC_MAX,
        0,
        color_r,
        color_g,
        color_b,
        alpha);

    BhHlr_EmitGfxCmd(BH_HLR_DL_VTX_4, vtx_phys);
    BhHlr_EmitGfxCmd(BH_HLR_DL_TRI2, BH_HLR_DL_TRI2_ARC_W1);
}

/* Renders all active electric beams as a main bolt plus two rotated midpoint fork pairs. */
void HudAnd_093(void) {
    BhHlrEffectUnit *units = BhHlr_GetUnits();
    s16 cur_idx = gArenaWork_0389;

    while (BhHlr_IsUnitValid(cur_idx)) {
        BhHlrEffectUnit *unit = &units[cur_idx];
        BhHlrBeamPayload *beam = &unit->payload.beam;
        s16 sx = beam->start_x;
        s16 sy = beam->start_y;
        s16 sz = beam->start_z;
        s16 ex = beam->end_x;
        s16 ey = beam->end_y;
        s16 ez = beam->end_z;
        s16 dx = (s16)(ex - sx);
        s16 dy = (s16)(ey - sy);
        s16 dz = (s16)(ez - sz);
        f64 qx = (f64)(s16)(dx / 4);
        f64 qz = (f64)(s16)(dz / 4);
        s16 qy = (s16)(dy / 4);
        u8 alpha = (u8)((BH_HLR_ARC_ALPHA_MAX - ((s32)beam->age * BH_HLR_ARC_ALPHA_STEP)) & 0xFF);
        s16 fork_pos_x;
        s16 fork_pos_z;
        s16 fork_neg_x;
        s16 fork_neg_z;

        HudAnd_092(sx, sy, sz, ex, ey, ez, alpha);

        BhHlr_RotateQuarterXZ(qx, qz, BH_HLR_ARC_ANGLE_POS, &fork_pos_x, &fork_pos_z);
        HudAnd_092(sx, sy, sz, (s16)(fork_pos_x + sx), (s16)(qy + sy), (s16)(fork_pos_z + sz), alpha);
        HudAnd_092(ex, ey, ez, (s16)(fork_pos_x + sx), (s16)(qy + sy), (s16)(fork_pos_z + sz), alpha);

        BhHlr_RotateQuarterXZ(qx, qz, BH_HLR_ARC_ANGLE_NEG, &fork_neg_x, &fork_neg_z);
        HudAnd_092(sx, sy, sz, (s16)(fork_neg_x + sx), (s16)(qy + sy), (s16)(fork_neg_z + sz), alpha);
        HudAnd_092(ex, ey, ez, (s16)(fork_neg_x + sx), (s16)(qy + sy), (s16)(fork_neg_z + sz), alpha);

        cur_idx = unit->next_unit;
    }
}

/* Allocates a ring-weapon bullet beam anchored at the given world position. */
s16 HudAnd_094(s16 pos_x, s16 pos_y, s16 pos_z) {
    s16 unit_idx = PlayerControl_072(BH_HLR_SLOT_RING_BEAM, BH_HLR_POOL_PERMANENT);

    if (unit_idx != BH_HLR_UNIT_INVALID) {
        BhHlrEffectUnit *units = BhHlr_GetUnits();
        BhHlrEffectUnit *unit = &units[unit_idx];
        BhHlrBeamPayload *beam = &unit->payload.beam;

        unit->scale = BH_HLR_ARC_SCALE;
        beam->start_x = pos_x;
        beam->start_y = pos_y;
        beam->start_z = pos_z;
        beam->end_x = pos_x;
        beam->end_y = pos_y;
        beam->end_z = pos_z;
        beam->age = 0U;
        DestructiblesAnd_015(pos_x, pos_y, pos_z, BH_HLR_ARC_SPARK_KIND, BH_HLR_RING_SPARK_LIFE);
    }

    return unit_idx;
}

/* Releases an active ring-weapon bullet unit back to the permanent effect pool. */
void HudAnd_095(s16 unit_idx) {
    if (unit_idx != BH_HLR_UNIT_INVALID) {
        PlayerControl_076(unit_idx, BH_HLR_SLOT_RING_BEAM, BH_HLR_POOL_PERMANENT);
    }
}

/* Updates the endpoint of an active ring-weapon bullet unit, warning if invalid or inactive. */
void HudAnd_096(s16 unit_idx, s16 end_x, s16 end_y, s16 end_z) {
    if (unit_idx != BH_HLR_UNIT_INVALID) {
        BhHlrEffectUnit *units = BhHlr_GetUnits();
        BhHlrEffectUnit *unit = &units[unit_idx];

        if ((unit->flags & BH_HLR_UNIT_FLAG_ACTIVE) != 0U) {
            unit->payload.beam.end_x = end_x;
            unit->payload.beam.end_y = end_y;
            unit->payload.beam.end_z = end_z;
            return;
        }
    }

    /* Retail debug log stub (original stripped printf in ROM). */
    osSyncPrintf("** WARNING: tried to update a ring weapon bullet that doesn't exist! **\n");
}
