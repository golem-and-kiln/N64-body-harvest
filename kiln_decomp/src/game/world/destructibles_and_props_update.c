/* Delayed spurt emitters, explosion dispatch, engine smoke, water wakes, and fog tint updates. */
#include "game_api.h"
#include "world/destructibles_and_props_update.h"

STATIC_ASSERT(sizeof(BhDestructUpdRgbColor) == 3, "BhDestructUpdRgbColor must be 3 bytes");
STATIC_ASSERT(sizeof(BhDestructUpdPalette4) == 0x0C, "BhDestructUpdPalette4 must be 12 bytes");
STATIC_ASSERT(sizeof(BhDestructUpdEffectSlot) == 0x0C, "BhDestructUpdEffectSlot must be 12 bytes");
STATIC_ASSERT(sizeof(BhDestructUpdEffectUnit) == 0x1C, "BhDestructUpdEffectUnit must be 28 bytes");
STATIC_ASSERT(sizeof(BhDestructUpdExplosionDef) == 0x10, "BhDestructUpdExplosionDef must be 16 bytes");
STATIC_ASSERT(sizeof(BhDestructUpdVehicle) == 0x5C, "BhDestructUpdVehicle must be 92 bytes");
STATIC_ASSERT(sizeof(BhDestructUpdActor) == 0x50, "BhDestructUpdActor must be 80 bytes");
STATIC_ASSERT(sizeof(BhDestructUpdActorTypeTail) == 0x68, "BhDestructUpdActorTypeTail must be 104 bytes");
STATIC_ASSERT(sizeof(BhDestructUpdVehicleSpecTail) == 0x70, "BhDestructUpdVehicleSpecTail must be 112 bytes");
STATIC_ASSERT(sizeof(BhDestructUpdSmokeEraRow) == 0x5C, "BhDestructUpdSmokeEraRow must be 92 bytes");

/* Converts a 32-bit guest address into an opaque host pointer without pointer casts. */
static void *BhDestructUpd_AddrToPtr(u32 addr) {
    BhDestructUpdAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a HudAnd_033 s16* slot-ID return value into an integer slot index without pointer casts. */
static s32 BhDestructUpd_SlotPtrToIndex(s16 *slot_ret) {
    BhDestructUpdAddrConv conv = { 0 };

    conv.ptr = slot_ret;
    return (s32)conv.addr;
}

/* Returns the dynamic effect slot array anchored at gArenaWork_0364. */
static BhDestructUpdEffectSlot *BhDestructUpd_GetDynSlots(void) {
    void *raw = &gArenaWork_0364;

    return raw;
}

/* Returns the shared 400-entry effect unit pool anchored at gArenaWork_0024. */
static BhDestructUpdEffectUnit *BhDestructUpd_GetUnits(void) {
    void *raw = &gArenaWork_0024;

    return raw;
}

/* Returns the active era's 3-byte RGB color from the 1-based palette at gGameData_0009. */
static const BhDestructUpdRgbColor *BhDestructUpd_GetActiveEraColor(void) {
    void *raw = &gGameData_0009;
    const BhDestructUpdRgbColor *palette = raw;

    return &palette[gBhState_0004 - 1];
}

/* Emits an era-tinted spurt burst with a startup emission delay when the 2-bit frame mask is non-zero. */
static void BhDestructUpd_EmitDelayedEraSpurt(
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    u16 delay_ticks,
    s8 vel_y,
    u8 speed,
    u16 scale,
    s32 count_mod,
    s32 count_base,
    s32 life_mod,
    s32 life_base
) {
    if ((gBhConst_0001 & BH_DESTRUCT_UPD_FRAME_MASK_2BIT) != 0) {
        u16 rand_vx = (u16)(s16)Core_Routine_037();
        u16 rand_vz = (u16)(s16)Core_Routine_037();
        u16 rand_count = (u16)(s16)Core_Routine_037();
        s32 rand_life = Core_Routine_037();
        const BhDestructUpdRgbColor *color = BhDestructUpd_GetActiveEraColor();
        s8 vel_x = (s8)(((s32)rand_vx % BH_DESTRUCT_UPD_SPURT_VEL_MOD) - BH_DESTRUCT_UPD_SPURT_VEL_BIAS);
        s8 vel_z = (s8)(((s32)rand_vz % BH_DESTRUCT_UPD_SPURT_VEL_MOD) - BH_DESTRUCT_UPD_SPURT_VEL_BIAS);
        u8 burst_count = (u8)(((s32)rand_count % count_mod) + count_base);
        u8 spread = (u8)((rand_life % life_mod) + life_base);
        s32 slot_idx = BhDestructUpd_SlotPtrToIndex(HudAnd_033(
            pos_x, pos_y, pos_z, vel_x, vel_y, vel_z, speed, scale,
            burst_count, spread, color->r, color->g, color->b, 0xFFU));

        if (slot_idx != BH_DESTRUCT_UPD_SLOT_NONE) {
            BhDestructUpdEffectSlot *slots = BhDestructUpd_GetDynSlots();
            BhDestructUpdEffectUnit *units = BhDestructUpd_GetUnits();
            s16 tail_idx = slots[slot_idx & BH_DESTRUCT_UPD_SLOT_IDX_MASK].tail_unit;

            units[tail_idx].payload.spurt_emit.delay_ticks = delay_ticks;
        }
    }
}

/* Emits a vertical shockwave ring used by explosion presets 4 and 5. */
static void BhDestructUpd_EmitShockwaveRing(s16 pos_x, s16 pos_y, s16 pos_z, u8 ring_mode) {
    HudAnd_006(pos_x, pos_y, pos_z, ring_mode, BH_DESTRUCT_UPD_RING_ALPHA_SCALE);
    HudAnd_011(pos_x, pos_y, pos_z, 0, 0x7F, 0, 0x32U, 0xFAU,
               (u8)((Core_Routine_037() % 4) + 4), 3U, 0xBEU, 0xFFU, 0xE6U);
}

/* Emits a medium underwater splash column and expanding water ring. */
static void BhDestructUpd_EmitSplashSet(s16 pos_x, s16 pos_z, s16 y_col, s16 y_ring, u16 radius, u8 wave_mode) {
    DestructiblesAnd_015(pos_x, (s16)(gArenaWork_0009 + y_col), pos_z, 0U, radius);
    DestructiblesAnd_033(pos_x, (s16)(gArenaWork_0009 + y_ring), pos_z, 0x32, wave_mode);
}

/* Emits a randomized primary fireball using the default explosion palette buffer. */
static void BhDestructUpd_EmitRandomBlast(s16 pos_x, s16 pos_y, s16 pos_z, void *palette_buf) {
    u16 radius = (u16)((Core_Routine_037() % BH_DESTRUCT_UPD_RING_RAD_MOD) + BH_DESTRUCT_UPD_RING_RAD_BASE);

    DestructiblesAnd_034(pos_x, pos_y, pos_z, radius, 0U, palette_buf);
}

/* Emits a randomized burst explosion using gGameData_0231. */
static void BhDestructUpd_EmitRandomBurst(s16 pos_x, s16 pos_y, s16 pos_z) {
    s32 radius = ((Core_Routine_037() % BH_DESTRUCT_UPD_BURST_RAD_MOD) + BH_DESTRUCT_UPD_BURST_RAD_BASE) & 0xFFFF;

    DestructiblesAnd_036(pos_x, pos_y, pos_z, radius, 0U, &gGameData_0231);
}

/* Emits a randomized water-wake ripple around a moving vehicle at the water surface. */
static void BhDestructUpd_EmitVehicleWake(
    const BhDestructUpdVehicle *vehicle,
    s16 wake_spread,
    s32 size_mod,
    s32 full_spread,
    u8 speed_byte
) {
    u16 rand_x = (u16)(s16)Core_Routine_037();
    u16 rand_z = (u16)(s16)Core_Routine_037();
    u16 rand_size = (u16)(s16)Core_Routine_037();
    s32 rand_life = Core_Routine_037();
    s32 base_size = (full_spread != 0) ? (s32)wake_spread : ((s32)wake_spread / 2);
    s16 wake_x = (s16)((((s32)rand_x % BH_DESTRUCT_UPD_VEH_WAKE_XY_MOD) + (s32)vehicle->pos_x) -
                       BH_DESTRUCT_UPD_VEH_WAKE_XY_BIAS);
    s16 wake_y = (s16)(gArenaWork_0009 + 3);
    s16 wake_z = (s16)((((s32)rand_z % BH_DESTRUCT_UPD_VEH_WAKE_XY_MOD) + (s32)vehicle->pos_z) -
                       BH_DESTRUCT_UPD_VEH_WAKE_XY_BIAS);
    u8 size = (u8)(((s32)rand_size % size_mod) + base_size);
    u8 life = (u8)((rand_life % 10) + ((s32)speed_byte / 2) + BH_DESTRUCT_UPD_VEH_WAKE_LIFE_BASE);

    DestructiblesAnd_032(wake_x, wake_y, wake_z, size, life);
}

/* Emits a heavy era-tinted upward debris spurt with a configurable startup delay. */
void DestructiblesAnd_049(s16 pos_x, s16 pos_y, s16 pos_z, u16 delay_ticks) {
    BhDestructUpd_EmitDelayedEraSpurt(
        pos_x,
        pos_y,
        pos_z,
        delay_ticks,
        BH_DESTRUCT_UPD_SPURT49_VEL_Y,
        BH_DESTRUCT_UPD_SPURT49_SPEED,
        BH_DESTRUCT_UPD_SPURT49_SCALE,
        BH_DESTRUCT_UPD_SPURT49_CNT_MOD,
        BH_DESTRUCT_UPD_SPURT49_CNT_BASE,
        BH_DESTRUCT_UPD_SPURT49_LIFE_MOD,
        BH_DESTRUCT_UPD_SPURT49_LIFE_BASE
    );
}

/* Emits a lighter era-tinted debris spurt with a configurable startup delay. */
void DestructiblesAnd_050(s16 pos_x, s16 pos_y, s16 pos_z, u16 delay_ticks) {
    BhDestructUpd_EmitDelayedEraSpurt(
        pos_x,
        pos_y,
        pos_z,
        delay_ticks,
        BH_DESTRUCT_UPD_SPURT50_VEL_Y,
        BH_DESTRUCT_UPD_SPURT50_SPEED,
        BH_DESTRUCT_UPD_SPURT50_SCALE,
        BH_DESTRUCT_UPD_SPURT50_CNT_MOD,
        BH_DESTRUCT_UPD_SPURT50_CNT_BASE,
        BH_DESTRUCT_UPD_SPURT50_LIFE_MOD,
        BH_DESTRUCT_UPD_SPURT50_LIFE_BASE
    );
}

/* Emits a golden directional spark burst with fixed speed and randomized burst count. */
void DestructiblesAnd_051(s16 pos_x, s16 pos_y, s16 pos_z, s8 vel_x, s8 vel_y, s8 vel_z) {
    u8 burst_count = (u8)((Core_Routine_037() % 9) + 0x0A);

    HudAnd_033(pos_x, pos_y, pos_z, vel_x, vel_y, vel_z, 0x37U, 7U, burst_count, 0x64U, 0xDCU, 0xBEU, 0x2DU, 0xFFU);
}

/* Spawns or refreshes a continuous water/fountain spurt emitter anchored at the given world position. */
void DestructiblesAnd_052(s16 pos_x, s16 pos_y, s16 pos_z) {
    BhDestructUpdEffectSlot *slots = BhDestructUpd_GetDynSlots();
    BhDestructUpdEffectUnit *units = BhDestructUpd_GetUnits();
    s32 slot_idx;
    s32 new_slot_idx;

    for (slot_idx = 0; slot_idx < BH_DESTRUCT_UPD_DYN_SLOT_COUNT; slot_idx++) {
        if (slots[slot_idx].effect_type == BH_DESTRUCT_UPD_EFFECT_TYPE_SPURT) {
            const BhDestructUpdSpurtHead *head = &units[slots[slot_idx].head_unit].payload.spurt_head;

            if ((head->splat_flag == BH_DESTRUCT_UPD_SPURT_SPLAT_OFF) &&
                (pos_x == head->pos_x) &&
                (pos_y == head->pos_y) &&
                (pos_z == head->pos_z)) {
                DestructiblesAnd_004(slot_idx & BH_DESTRUCT_UPD_SLOT_IDX_MASK);
                return;
            }
        }
    }

    new_slot_idx = BhDestructUpd_SlotPtrToIndex(HudAnd_033(
        pos_x, pos_y, pos_z, 1, 0x78, 1, 0x28U, 3U, 0U, 0x5AU, 0x96U, 0xB4U, 0xFFU, 0x6EU));
    if (new_slot_idx != BH_DESTRUCT_UPD_SLOT_NONE) {
        s16 head_idx = slots[new_slot_idx].head_unit;

        units[head_idx].payload.spurt_head.splat_flag = BH_DESTRUCT_UPD_SPURT_SPLAT_OFF;
    }
}

/* Emits a water impact splash column, expanding surface ring, and water disturbance wave. */
void DestructiblesAnd_053(s16 pos_x, s16 pos_z, u16 radius) {
    DestructiblesAnd_015(pos_x, (s16)(((s32)radius / 2) + gArenaWork_0009), pos_z, 0U, radius);
    DestructiblesAnd_033(pos_x, (s16)(gArenaWork_0009 + 4), pos_z, 0x64, 2U);
    WaveAnd_060(pos_x, (s16)(gArenaWork_0009 + 4), pos_z, 1);
}

/* Dispatches an explosion, splash, smoke puff, or shockwave effect with optional point flash. */
void DestructiblesAnd_054(s16 pos_x, s16 pos_y, s16 pos_z, s32 explosion_type) {
    const void *palette_src_raw = &gGameData_0233;
    const BhDestructUpdPalette4 *palette_src = palette_src_raw;
    const void *defs_raw = &gGameData_0204;
    const BhDestructUpdExplosionDef *defs = defs_raw;
    BhDestructUpdPalette4 palette_buf = *palette_src;
    u8 flash_radius;

    if (explosion_type < BH_DESTRUCT_UPD_SFX_CUTOFF_LOW) {
        WaveAnd_059(BH_DESTRUCT_UPD_SFX_EXPLOSION_LOW, pos_x, pos_y, pos_z);
    } else if (explosion_type >= BH_DESTRUCT_UPD_SFX_CUTOFF_HIGH) {
        WaveAnd_059(BH_DESTRUCT_UPD_SFX_EXPLOSION_HIGH, pos_x, pos_y, pos_z);
    } else {
        WaveAnd_059(BH_DESTRUCT_UPD_SFX_EXPLOSION_MID, pos_x, pos_y, pos_z);
    }

    switch (explosion_type) {
    case BH_DESTRUCT_UPD_FX_PUFF_SMALL:
        DestructiblesAnd_040(pos_x, pos_y, pos_z);
        break;
    case BH_DESTRUCT_UPD_FX_PUFF_RING_A:
    case BH_DESTRUCT_UPD_FX_PUFF_RING_B:
        DestructiblesAnd_041(pos_x, pos_y, pos_z);
        break;
    case BH_DESTRUCT_UPD_FX_SPLASH_SMALL:
        BhDestructUpd_EmitSplashSet(pos_x, pos_z, 0x0D, 4, 0x19U, 1U);
        break;
    case BH_DESTRUCT_UPD_FX_RING_A:
        BhDestructUpd_EmitShockwaveRing(pos_x, pos_y, pos_z, 0U);
        break;
    case BH_DESTRUCT_UPD_FX_RING_B:
        BhDestructUpd_EmitShockwaveRing(pos_x, pos_y, pos_z, 1U);
        break;
    case BH_DESTRUCT_UPD_FX_ERA_DEBRIS_A:
    case BH_DESTRUCT_UPD_FX_ERA_DEBRIS_B:
    case BH_DESTRUCT_UPD_FX_ERA_DEBRIS_C:
        DestructiblesAnd_042(pos_x, pos_y, pos_z);
        break;
    case BH_DESTRUCT_UPD_FX_BLAST_A:
    case BH_DESTRUCT_UPD_FX_BLAST_B:
    case BH_DESTRUCT_UPD_FX_BLAST_C:
        BhDestructUpd_EmitRandomBlast(pos_x, pos_y, pos_z, &palette_buf);
        break;
    case BH_DESTRUCT_UPD_FX_SPLASH_MED_A:
    case BH_DESTRUCT_UPD_FX_SPLASH_MED_B:
        BhDestructUpd_EmitSplashSet(pos_x, pos_z, 0x12, 3, 0x23U, 2U);
        break;
    case BH_DESTRUCT_UPD_FX_BLAST_RING_A:
        BhDestructUpd_EmitRandomBlast(pos_x, pos_y, pos_z, &palette_buf);
        HudAnd_006(pos_x, pos_y, pos_z, 0U, BH_DESTRUCT_UPD_RING_ALPHA_SCALE);
        break;
    case BH_DESTRUCT_UPD_FX_BLAST_RING_B:
        BhDestructUpd_EmitRandomBlast(pos_x, pos_y, pos_z, &palette_buf);
        HudAnd_006(pos_x, pos_y, pos_z, 1U, BH_DESTRUCT_UPD_RING_ALPHA_SCALE);
        break;
    case BH_DESTRUCT_UPD_FX_BURST_A:
    case BH_DESTRUCT_UPD_FX_BURST_B:
    case BH_DESTRUCT_UPD_FX_BURST_C:
        BhDestructUpd_EmitRandomBurst(pos_x, pos_y, pos_z);
        break;
    case BH_DESTRUCT_UPD_FX_BURST_RING_A:
        BhDestructUpd_EmitRandomBurst(pos_x, pos_y, pos_z);
        HudAnd_006(pos_x, pos_y, pos_z, 0U, BH_DESTRUCT_UPD_RING_ALPHA_SCALE);
        break;
    case BH_DESTRUCT_UPD_FX_BURST_RING_B:
        BhDestructUpd_EmitRandomBurst(pos_x, pos_y, pos_z);
        HudAnd_006(pos_x, pos_y, pos_z, 1U, BH_DESTRUCT_UPD_RING_ALPHA_SCALE);
        break;
    default:
        if ((pos_y < gArenaWork_0009) && (gArenaWork_0009 < (pos_y + BH_DESTRUCT_UPD_UNDERWATER_DEPTH))) {
            DestructiblesAnd_053(pos_x, pos_z, (u16)(defs[explosion_type].splash_scale_0A * 4));
        } else if ((explosion_type >= BH_DESTRUCT_UPD_FX_TABLE_MIN) &&
                   (explosion_type < BH_DESTRUCT_UPD_FX_TABLE_END)) {
            DestructiblesAnd_034(pos_x, pos_y, pos_z, (u16)defs[explosion_type].radius_08, 0U, NULL);
        } else if (explosion_type == BH_DESTRUCT_UPD_FX_PLASMA_BLAST) {
            DestructiblesAnd_034(pos_x, pos_y, pos_z, 0x96U, 0U, &gGameData_0232);
        } else if (explosion_type == BH_DESTRUCT_UPD_FX_WATER_SURFACE) {
            DestructiblesAnd_015(pos_x, pos_y, pos_z, 0x0EU, 0x18U);
        } else {
            if (explosion_type != BH_DESTRUCT_UPD_FX_NOOP) {
                /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
                osSyncPrintf("EFFECTS WARNING : Call to CreateExplosion with an unknown type %d.\n", explosion_type);
            }
            return;
        }
        break;
    }

    flash_radius = defs[explosion_type].flash_09;
    if ((flash_radius != 0U) && (gArenaWork_0009 < pos_y)) {
        u16 flash_life = (u16)((Core_Routine_037() % BH_DESTRUCT_UPD_FLASH_LIFE_MOD) + BH_DESTRUCT_UPD_FLASH_LIFE_BASE);

        HudAnd_001(pos_x, pos_y, pos_z, (u16)flash_radius, flash_life, 0xFFU, 0xAAU, 0x1EU);
    }
}

/* Updates camera/player frame deltas, steps active particle pools, and tracks peak pool watermarks. */
void DestructiblesAnd_055(void) {
    void *cam_delta_raw = &gArenaWork_0352;
    void *cam_pos_raw = &gArenaWork_0353;
    void *prev_player_raw = &gArenaWork_0413;
    void *player_delta_raw = &gArenaWork_0414;
    void *peak_slots_raw = &gGameData_0234;
    void *peak_units_raw = &gGameData_0235;
    Vec3f *cam_delta = cam_delta_raw;
    const Vec3f *cam_pos = cam_pos_raw;
    Vec3s *prev_player = prev_player_raw;
    Vec3s *player_delta = player_delta_raw;
    s16 *peak_slots = peak_slots_raw;
    s16 *peak_units = peak_units_raw;
    void *player_raw = BhDestructUpd_AddrToPtr(gBhState_0019);
    const BhDestructUpdVehicle *player = player_raw;

    cam_delta->x = (f32)gArenaWork_0354 - cam_pos->x;
    cam_delta->y = (f32)gArenaWork_0355 - cam_pos->y;
    cam_delta->z = (f32)gArenaWork_0356 - cam_pos->z;

    player_delta->x = (s16)(player->pos_x - prev_player->x);
    player_delta->y = (s16)(player->pos_y - prev_player->y);
    player_delta->z = (s16)(player->pos_z - prev_player->z);

    DestructiblesAnd_003();
    DestructiblesAnd_025();

    if ((s32)(*peak_slots) < (s32)gArenaWork_0397) {
        *peak_slots = (s16)gArenaWork_0397;
    }
    if (*peak_units < gArenaWork_0400) {
        *peak_units = gArenaWork_0400;
    }

    prev_player->x = player->pos_x;
    prev_player->y = player->pos_y;
    prev_player->z = player->pos_z;
}

/* Emits engine damage smoke from the active vehicle based on speed, remaining health, and vehicle type. */
void DestructiblesAnd_056(u16 speed, u8 health_scaled) {
    void *player_raw = BhDestructUpd_AddrToPtr(gBhState_0019);
    const BhDestructUpdVehicle *player = player_raw;

    if (player->smoke_flag_3C != 0) {
        s32 rand_val = Core_Routine_037();

        if ((rand_val % BH_DESTRUCT_UPD_SMOKE_CHANCE_MOD) < ((s32)speed + BH_DESTRUCT_UPD_SMOKE_CHANCE_BIAS)) {
            s32 wide_emitter = 0;
            s32 single_side = 0;
            u8 type_id = player->type_id;

            switch (gBhState_0004) {
            case BH_DESTRUCT_UPD_ERA_GREECE:
                if ((type_id == BH_DESTRUCT_UPD_VEH_TYPE_04) ||
                    (type_id == BH_DESTRUCT_UPD_VEH_TYPE_07) ||
                    (type_id == BH_DESTRUCT_UPD_VEH_TYPE_08) ||
                    (type_id == BH_DESTRUCT_UPD_VEH_TYPE_10)) {
                    wide_emitter = 1;
                }
                break;
            case BH_DESTRUCT_UPD_ERA_JAVA:
                switch (type_id) {
                case BH_DESTRUCT_UPD_VEH_TYPE_05:
                    return;
                case BH_DESTRUCT_UPD_VEH_TYPE_07:
                case BH_DESTRUCT_UPD_VEH_TYPE_08:
                case BH_DESTRUCT_UPD_VEH_TYPE_0E:
                case BH_DESTRUCT_UPD_VEH_TYPE_10:
                    wide_emitter = 1;
                    break;
                default:
                    break;
                }
                break;
            case BH_DESTRUCT_UPD_ERA_AMERICA:
                if ((type_id == BH_DESTRUCT_UPD_VEH_TYPE_01) ||
                    (type_id == BH_DESTRUCT_UPD_VEH_TYPE_05) ||
                    (type_id == BH_DESTRUCT_UPD_VEH_TYPE_0E)) {
                    wide_emitter = 1;
                }
                break;
            case BH_DESTRUCT_UPD_ERA_SIBERIA:
                if (type_id == BH_DESTRUCT_UPD_VEH_TYPE_02) {
                    single_side = 1;
                    wide_emitter = 1;
                } else if (type_id == BH_DESTRUCT_UPD_VEH_TYPE_11) {
                    wide_emitter = 1;
                }
                break;
            default:
                break;
            }

            if ((wide_emitter != 0) && ((s32)health_scaled >= BH_DESTRUCT_UPD_SMOKE_HP_LIMIT_WIDE)) {
                health_scaled = BH_DESTRUCT_UPD_SMOKE_HP_CLAMP_WIDE;
            }

            if (((wide_emitter == 0) && ((s32)health_scaled < BH_DESTRUCT_UPD_SMOKE_HP_LIMIT_STD)) ||
                ((wide_emitter != 0) && ((s32)health_scaled < BH_DESTRUCT_UPD_SMOKE_HP_LIMIT_WIDE))) {
                const void *rows_raw = &gGameData_0180;
                const BhDestructUpdSmokeEraRow *era_rows = rows_raw;
                s8 lateral_offset = era_rows[gBhState_0004].vehicles[player->type_id].lateral_offset;

                DestructiblesAnd_030(speed, health_scaled, (s16)lateral_offset);
                if ((lateral_offset != 0) && (single_side == 0)) {
                    DestructiblesAnd_030(speed, health_scaled, (s16)(-lateral_offset));
                }
            }
        }
    }
}

/* Emits water-wake ripples around the on-foot player or a waterborne vehicle based on speed. */
void DestructiblesAnd_057(s16 *vehicle_ptr) {
    void *vehicle_raw = vehicle_ptr;
    const BhDestructUpdVehicle *vehicle = vehicle_raw;
    f32 raw_speed = vehicle->forward_speed;
    f32 abs_speed = (raw_speed < 0.0f) ? -raw_speed : raw_speed;
    u8 speed_byte = (u8)(u32)abs_speed;

    if (vehicle->type_id == 0U) {
        if ((Core_Routine_037() % BH_DESTRUCT_UPD_FOOT_WAKE_MOD) <
            ((s32)speed_byte + BH_DESTRUCT_UPD_WAKE_CHANCE_BIAS)) {
            u16 rand_x = (u16)(s16)Core_Routine_037();
            u16 rand_z = (u16)(s16)Core_Routine_037();
            u16 rand_size = (u16)(s16)Core_Routine_037();
            s32 rand_life = Core_Routine_037();
            void *player_raw = BhDestructUpd_AddrToPtr(gBhState_0019);
            const BhDestructUpdVehicle *player = player_raw;
            s16 wake_x = (s16)((((s32)rand_x % BH_DESTRUCT_UPD_FOOT_WAKE_XY_MOD) + (s32)player->pos_x) -
                               BH_DESTRUCT_UPD_FOOT_WAKE_XY_BIAS);
            s16 wake_y = (s16)(gArenaWork_0009 + 3);
            s16 wake_z = (s16)((((s32)rand_z % BH_DESTRUCT_UPD_FOOT_WAKE_XY_MOD) + (s32)player->pos_z) -
                               BH_DESTRUCT_UPD_FOOT_WAKE_XY_BIAS);
            u8 size = (u8)(((s32)rand_size % BH_DESTRUCT_UPD_FOOT_WAKE_SZ_MOD) +
                           (s32)speed_byte + BH_DESTRUCT_UPD_FOOT_WAKE_SZ_BASE);
            u8 life = (u8)((rand_life % BH_DESTRUCT_UPD_FOOT_WAKE_LIFE_MOD) +
                           (s32)speed_byte + BH_DESTRUCT_UPD_FOOT_WAKE_LIFE_BASE);

            DestructiblesAnd_032(wake_x, wake_y, wake_z, size, life);
        }
    } else if ((Core_Routine_037() % BH_DESTRUCT_UPD_VEH_WAKE_MOD) <
               ((s32)speed_byte + BH_DESTRUCT_UPD_WAKE_CHANCE_BIAS)) {
        const void *specs_raw = &gArenaWork_0018;
        const BhDestructUpdVehicleSpecTail *specs = specs_raw;
        const BhDestructUpdVehicleSpecTail *spec = &specs[vehicle->type_id];

        if ((spec->flags_40 & BH_DESTRUCT_UPD_VEH_WAKE_FLAG_LARGE) != 0U) {
            BhDestructUpd_EmitVehicleWake(vehicle, spec->wake_spread_00, BH_DESTRUCT_UPD_VEH_WAKE_XY_MOD, 1, speed_byte);
        } else {
            BhDestructUpd_EmitVehicleWake(vehicle, spec->wake_spread_00, BH_DESTRUCT_UPD_VEH_WAKE_SZ_STD_MOD, 0, speed_byte);
        }
    }
}

/* Emits water-wake ripples around a moving enemy or NPC actor based on its speed and archetype. */
void DestructiblesAnd_058(u8 actor_idx) {
    s32 rand_chance = Core_Routine_037();
    const void *actors_raw = &gBhState_0007;
    const BhDestructUpdActor *actors = actors_raw;
    const BhDestructUpdActor *actor = &actors[actor_idx];
    s32 scaled_speed = (s32)actor->speed >> BH_DESTRUCT_UPD_WAKE_SPEED_SHIFT;
    s32 abs_speed = (scaled_speed < 0) ? -scaled_speed : scaled_speed;

    if ((rand_chance % BH_DESTRUCT_UPD_ACT_WAKE_MOD) < (abs_speed + BH_DESTRUCT_UPD_WAKE_CHANCE_BIAS)) {
        u16 rand_x = (u16)(s16)Core_Routine_037();
        u16 rand_z = (u16)(s16)Core_Routine_037();
        u16 rand_size = (u16)(s16)Core_Routine_037();
        s32 rand_life = Core_Routine_037();
        const void *types_raw = &gArenaWork_0011;
        const BhDestructUpdActorTypeTail *actor_types = types_raw;
        s16 wake_x = (s16)((((s32)rand_x % BH_DESTRUCT_UPD_ACT_WAKE_XY_MOD) + (s32)actor->pos_x) -
                           BH_DESTRUCT_UPD_ACT_WAKE_XY_BIAS);
        s16 wake_y = (s16)(gArenaWork_0009 + 5);
        s16 wake_z = (s16)((((s32)rand_z % BH_DESTRUCT_UPD_ACT_WAKE_XY_MOD) + (s32)actor->pos_z) -
                           BH_DESTRUCT_UPD_ACT_WAKE_XY_BIAS);
        u8 size = (u8)(((s32)rand_size % BH_DESTRUCT_UPD_ACT_WAKE_SZ_MOD) +
                       ((s32)actor_types[actor->type_id].wake_radius_00 / 2));
        u8 life = (u8)((rand_life % 10) + BH_DESTRUCT_UPD_ACT_WAKE_LIFE_BASE);

        DestructiblesAnd_032(wake_x, wake_y, wake_z, size, life);
    }
}

/* Resets era-specific ambient/fog RGB defaults and clears weather particle timers. */
void DestructiblesAnd_059(void) {
    void *target_fog_raw = &gArenaWork_0369;
    void *active_fog_raw = &gArenaWork_0363;
    BhDestructUpdRgbColor *target_fog = target_fog_raw;
    BhDestructUpdRgbColor *active_fog = active_fog_raw;

    if (gBhState_0004 == BH_DESTRUCT_UPD_ERA_JAVA) {
        target_fog->r = BH_DESTRUCT_UPD_FOG_JAVA_R;
        target_fog->g = BH_DESTRUCT_UPD_FOG_JAVA_G;
        target_fog->b = BH_DESTRUCT_UPD_FOG_JAVA_B;
        active_fog->r = BH_DESTRUCT_UPD_FOG_JAVA_R;
        active_fog->g = BH_DESTRUCT_UPD_FOG_JAVA_G;
        active_fog->b = BH_DESTRUCT_UPD_FOG_JAVA_B;
    } else if (gBhState_0004 == BH_DESTRUCT_UPD_ERA_SIBERIA) {
        target_fog->r = BH_DESTRUCT_UPD_FOG_SIBERIA_RGB;
        target_fog->g = BH_DESTRUCT_UPD_FOG_SIBERIA_RGB;
        target_fog->b = BH_DESTRUCT_UPD_FOG_SIBERIA_RGB;
        active_fog->r = BH_DESTRUCT_UPD_FOG_SIBERIA_RGB;
        active_fog->g = BH_DESTRUCT_UPD_FOG_SIBERIA_RGB;
        active_fog->b = BH_DESTRUCT_UPD_FOG_SIBERIA_RGB;
    }

    gArenaWork_0072 = 0;
    gArenaWork_0398 = BH_DESTRUCT_UPD_WEATHER_RESET_VAL;
}

/* Sets the active ambient/fog RGB color channels directly. */
void DestructiblesAnd_060(s8 red, s8 green, s8 blue) {
    void *active_fog_raw = &gArenaWork_0363;
    BhDestructUpdRgbColor *active_fog = active_fog_raw;

    active_fog->r = (u8)red;
    active_fog->g = (u8)green;
    active_fog->b = (u8)blue;
}
