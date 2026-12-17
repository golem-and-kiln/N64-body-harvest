/* Special-effects pool initialization, explosion bursts, smoke/sparks emitters, and debug dumping. */
#include "game_api.h"
#include "world/destructibles_and_props_state.h"

STATIC_ASSERT(sizeof(BhDestructRgbColor) == 0x03, "BhDestructRgbColor must be 3 bytes");
STATIC_ASSERT(sizeof(BhDestructEffectSlot) == 0x0C, "BhDestructEffectSlot must be 12 bytes");
STATIC_ASSERT(sizeof(BhDestructEffectUnit) == 0x1C, "BhDestructEffectUnit must be 28 bytes");
STATIC_ASSERT(sizeof(BhDestructGroundEntry) == 0x18, "BhDestructGroundEntry must be 24 bytes");

/* Resolves the active player/vehicle struct from the 32-bit guest pointer in gBhState_0019. */
static const BhDestructPlayerEntity *BhDestruct_GetPlayerEntity(void) {
    BhDestructAddrConv conv = { 0 };

    conv.addr = (uintptr_t)gBhState_0019;
    return conv.ptr;
}

/* Clamps a damage-spark intensity value into the [1, 15] scale range. */
static s16 BhDestruct_ClampSparkScale(s16 intensity) {
    s16 scale = (s16)(intensity / BH_DESTRUCT_SPARK_INTENSITY_DIV);

    if (scale <= 0) {
        scale = BH_DESTRUCT_SPARK_SCALE_MIN;
    }
    if (scale > BH_DESTRUCT_SPARK_SCALE_MAX) {
        scale = BH_DESTRUCT_SPARK_SCALE_MAX;
    }

    return scale;
}

/* Emits randomized red-orange damage sparks from a world position at a clamped scale. */
static void BhDestruct_EmitDamageSparks(s16 pos_x, s16 pos_y, s16 pos_z, s16 scale, s32 rand_life) {
    u16 rand_vx = (u16)Core_Routine_037();
    u16 rand_vz = (u16)Core_Routine_037();
    u16 rand_count = (u16)Core_Routine_037();
    s8 vel_x = (s8)(((s32)rand_vx % BH_DESTRUCT_SPARK_VEL_MOD) - BH_DESTRUCT_SPARK_VEL_BIAS);
    s8 vel_z = (s8)(((s32)rand_vz % BH_DESTRUCT_SPARK_VEL_MOD) - BH_DESTRUCT_SPARK_VEL_BIAS);
    u8 count = (u8)(((s32)rand_count % (s32)scale) + (s32)scale);
    u8 life = (u8)((rand_life % BH_DESTRUCT_SPARK_LIFE_MOD) + BH_DESTRUCT_SPARK_LIFE_BIAS);

    HudAnd_033(pos_x, pos_y, pos_z, vel_x, BH_DESTRUCT_SPARK_Y_VEL, vel_z,
               (u8)(scale + BH_DESTRUCT_SPARK_SIZE_BIAS), 4U, count, life, 0xC8U, 0U, 0x14U, 0xFFU);
}

/* Spawns a jittered explosion effect using the randomized default palette. */
void DestructiblesAnd_037(s16 pos_x, s16 pos_y, s16 pos_z, u16 radius, u8 param4) {
    gArenaWork_0350 = 1U;
    DestructiblesAnd_035(pos_x, pos_y, pos_z, radius, param4);
    gArenaWork_0350 = 0U;
}

/* Generates a 4-color (12-byte) randomized RGB explosion palette around gGameData_0207. */
void DestructiblesAnd_038(u8 *out_palette) {
    const void *base_raw = &gGameData_0207;
    const u8 *base_palette = base_raw;
    s32 row;

    for (row = 0; row < BH_DESTRUCT_PALETTE_ROWS; row++) {
        s32 ch;

        for (ch = 0; ch < BH_DESTRUCT_PALETTE_CHANNELS; ch++) {
            s32 idx = (row * BH_DESTRUCT_PALETTE_CHANNELS) + ch;
            s16 val = (s16)(((Core_Routine_037() % BH_DESTRUCT_PALETTE_JITTER_MOD) + (s32)base_palette[idx]) -
                            BH_DESTRUCT_PALETTE_JITTER_BIAS);

            if (val < 0) {
                val = 0;
            } else if (val >= (s16)(BH_DESTRUCT_COLOR_MAX + 1U)) {
                val = (s16)BH_DESTRUCT_COLOR_MAX;
            }

            out_palette[idx] = (u8)val;
        }
    }
}

/* Spawns a primary explosion followed by staggered secondary sub-blasts across the radius. */
void DestructiblesAnd_039(s16 pos_x, s16 pos_y, s16 pos_z, s32 radius, u8 count) {
    s32 clamped_radius = radius & 0xFFFF;
    s32 i;

    DestructiblesAnd_034(pos_x, pos_y, pos_z, (u16)clamped_radius, 0U, &gGameData_0207);
    WaveAnd_046(pos_x, pos_y, pos_z, BH_DESTRUCT_BURST_WAVE_POWER);

    if ((s32)count >= 2) {
        s32 half_radius = clamped_radius / 2;
        s32 quarter_radius = clamped_radius / 4;

        for (i = 1; i < (s32)count; i++) {
            u8 palette[BH_DESTRUCT_PALETTE_BYTES];
            s32 rand_radius;
            s32 rand_x;
            s32 rand_y;
            s32 rand_z;
            s16 sub_x;
            s16 sub_y;
            s16 sub_z;
            s32 sub_radius;

            DestructiblesAnd_038(palette);
            WaveAnd_058(NULL, BH_DESTRUCT_BURST_WAVE_ID, pos_x, pos_y, pos_z, BH_DESTRUCT_BURST_SUB_POWER);

            rand_radius = Core_Routine_037();
            rand_x = Core_Routine_037() & 0xFFFF;
            rand_y = Core_Routine_037() & 0xFFFF;
            rand_z = Core_Routine_037() & 0xFFFF;

            sub_x = (s16)((((rand_x % clamped_radius) * 2) + (s32)pos_x) - clamped_radius);
            sub_y = (s16)((((rand_y % clamped_radius) * 2) + (s32)pos_y) - clamped_radius);
            sub_z = (s16)((((rand_z % clamped_radius) * 2) + (s32)pos_z) - clamped_radius);
            sub_radius = (((rand_radius % half_radius) + clamped_radius) - quarter_radius) & 0xFFFF;

            DestructiblesAnd_036(sub_x, sub_y, sub_z, sub_radius, 0U, palette);
        }
    }
}

/* Emits a small pale-white smoke puff at the given world position. */
void DestructiblesAnd_040(s16 pos_x, s16 pos_y, s16 pos_z) {
    DestructiblesAnd_028(pos_x, pos_y, pos_z, 0x0F, 2, 1, 0x14U, 0xFFU, 0xFFU, 0xFAU, 0xDCU);
}

/* Emits a small pale-white smoke puff paired with a rising shockwave ring. */
void DestructiblesAnd_041(s16 pos_x, s16 pos_y, s16 pos_z) {
    DestructiblesAnd_040(pos_x, pos_y, pos_z);
    HudAnd_011(pos_x, pos_y, pos_z, 0, 0x7F, 0, 0x32U, 0xFAU,
               (u8)(Core_Routine_037() % 4), 3U, 0xFFU, 0xFFU, 0xDCU);
}

/* Emits era-tinted debris smoke and spark particles when the 2-bit frame counter is nonzero. */
void DestructiblesAnd_042(s16 pos_x, s16 pos_y, s16 pos_z) {
    if ((gBhConst_0001 & BH_DESTRUCT_FRAME_MASK_2BIT) != 0) {
        const void *colors_raw = &gGameData_0009;
        const BhDestructRgbColor *era_colors = colors_raw;
        const BhDestructRgbColor *color = &era_colors[gBhState_0004 - 1];
        u8 spark_mode;

        DestructiblesAnd_028(pos_x, pos_y, pos_z, 0x28, 8, 4, 0x14U, 0xC8U, color->r, color->g, color->b);
        spark_mode = (u8)(Core_Routine_037() % 4);
        HudAnd_033(pos_x, pos_y, pos_z, 0, 0x7F, 0, 0x32U, 4U, spark_mode, 0xFFU, color->r, color->g, color->b, 0xFFU);
    }
}

/* Initializes a single permanent effect slot header in gArenaWork_0370 as empty. */
void DestructiblesAnd_043(s8 effect_type, s32 slot_idx) {
    void *slots_raw = &gArenaWork_0370;
    BhDestructEffectSlot *slots = slots_raw;
    BhDestructEffectSlot *slot = &slots[slot_idx & BH_DESTRUCT_SLOT_IDX_MASK];

    slot->effect_type = (u8)effect_type;
    slot->flags = 0U;
    slot->unit_count = 0U;
    slot->head_unit = BH_DESTRUCT_UNIT_LIST_EMPTY;
    slot->tail_unit = BH_DESTRUCT_UNIT_LIST_EMPTY;
}

/* Resets all special-effects pools, permanent slots, ground marks, and era-specific particle modes. */
void DestructiblesAnd_044(void) {
    static const BhDestructPermSlotInit kPermSlotInits[BH_DESTRUCT_PERM_SLOT_COUNT] = {
        { 0x0A, 0x00 }, { 0x0B, 0x01 }, { 0x0C, 0x02 }, { 0x0D, 0x03 },
        { 0x0E, 0x04 }, { 0x0F, 0x05 }, { 0x10, 0x06 }, { 0x13, 0x09 },
        { 0x12, 0x08 }, { 0x14, 0x0A }, { 0x11, 0x07 }, { 0x15, 0x0B },
        { 0x16, 0x0C }, { 0x17, 0x0D }, { 0x18, 0x0E }, { 0x19, 0x0F },
        { 0x1A, 0x10 }, { 0x1B, 0x11 }, { 0x1C, 0x12 }, { 0x1D, 0x13 },
        { 0x1E, 0x14 }, { 0x1F, 0x15 },
    };
    void *white_raw = &gArenaWork_0348;
    void *gray_raw = &gArenaWork_0349;
    void *dyn_raw = &gArenaWork_0364;
    void *perm_raw = &gArenaWork_0370;
    void *units_raw = &gArenaWork_0024;
    void *ground_raw = &gArenaWork_0340;
    BhDestructRgbColor *white_rgb = white_raw;
    BhDestructRgbColor *gray_rgb = gray_raw;
    BhDestructEffectSlot *dyn_slots = dyn_raw;
    BhDestructEffectSlot *perm_slots = perm_raw;
    BhDestructEffectUnit *units = units_raw;
    BhDestructGroundEntry *ground_entries = ground_raw;
    s32 i;

    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
    osSyncPrintf("Initialise special effects\n");

    gArenaWork_0343 = 0U;
    gArenaWork_0350 = 0U;
    gArenaWork_0411 = 0U;

    white_rgb->r = BH_DESTRUCT_COLOR_MAX;
    white_rgb->g = BH_DESTRUCT_COLOR_MAX;
    white_rgb->b = BH_DESTRUCT_COLOR_MAX;

    gray_rgb->r = BH_DESTRUCT_DEFAULT_FOG_GRAY;
    gray_rgb->g = BH_DESTRUCT_DEFAULT_FOG_GRAY;
    gray_rgb->b = BH_DESTRUCT_DEFAULT_FOG_GRAY;

    SceneAnd_036();
    DestructiblesAnd_059();
    DestructiblesAnd_014();

    for (i = 0; i < BH_DESTRUCT_DYN_SLOT_COUNT; i++) {
        dyn_slots[i].effect_type = BH_DESTRUCT_SLOT_UNUSED;
        dyn_slots[i].unit_count = 0U;
    }

    for (i = 0; i < BH_DESTRUCT_PERM_SLOT_COUNT; i++) {
        perm_slots[i].effect_type = BH_DESTRUCT_SLOT_UNUSED;
        perm_slots[i].unit_count = 0U;
    }

    for (i = 0; i < BH_DESTRUCT_UNIT_POOL_COUNT; i++) {
        units[i].flags = 0U;
        units[i].effect_id = BH_DESTRUCT_UNIT_UNASSIGNED;
    }

    for (i = 0; i < BH_DESTRUCT_GROUND_SLOT_COUNT; i++) {
        ground_entries[i].state = 0;
    }

    gArenaWork_0401 = 0;
    gArenaWork_0400 = 0;
    gArenaWork_0397 = 0U;

    for (i = 0; i < (s32)ARRAY_COUNT(kPermSlotInits); i++) {
        DestructiblesAnd_043(kPermSlotInits[i].effect_type, kPermSlotInits[i].slot_idx);
    }

    gArenaWork_0399 = 0;
    if (gBhState_0004 == BH_DESTRUCT_ERA_1) {
        VehiclePhysics_140(0);
    } else if (gBhState_0004 == BH_DESTRUCT_ERA_2) {
        VehiclePhysics_140(1);
    }

    DestructiblesAnd_077();
}

/* Logs active dynamic special-effects slots and their unit counts for debugging. */
void DestructiblesAnd_045(void) {
    const void *dyn_raw = &gArenaWork_0364;
    const BhDestructEffectSlot *dyn_slots = dyn_raw;
    s32 i;

    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
    osSyncPrintf("\n\nDUMP SPECIAL EFFECTS INFO\n\n");

    for (i = 0; i < BH_DESTRUCT_DYN_SLOT_COUNT; i++) {
        u8 effect_type = dyn_slots[i].effect_type;

        if (effect_type != BH_DESTRUCT_SLOT_UNUSED) {
            /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
            osSyncPrintf("Effect %d :  Type %d  numUints %d\n", i, (s32)effect_type, (s32)dyn_slots[i].unit_count);
        }
    }
}

/* Emits a light-blue drifting mist particle burst at the given world coordinates. */
void DestructiblesAnd_046(s16 pos_x, s16 pos_y, s16 pos_z) {
    u16 rand_vx = (u16)Core_Routine_037();
    u16 rand_vz = (u16)Core_Routine_037();
    s32 rand_count = Core_Routine_037();
    s8 vel_x = (s8)(((s32)rand_vx % BH_DESTRUCT_PUFF_VEL_MOD) - BH_DESTRUCT_PUFF_VEL_BIAS);
    s8 vel_z = (s8)(((s32)rand_vz % BH_DESTRUCT_PUFF_VEL_MOD) - BH_DESTRUCT_PUFF_VEL_BIAS);
    u8 count = (u8)((rand_count % 3) + 3);

    HudAnd_033(pos_x, pos_y, pos_z, vel_x, BH_DESTRUCT_SPARK_Y_VEL, vel_z,
               0x28U, 6U, count, 0xA0U, 0xB4U, 0xBEU, 0xFFU, 0xC8U);
}

/* Emits red-orange damage sparks at a given world position every fourth frame. */
void DestructiblesAnd_047(s16 pos_x, s16 pos_y, s16 pos_z, s16 intensity) {
    if ((gBhConst_0001 & BH_DESTRUCT_FRAME_MASK_2BIT) == BH_DESTRUCT_FRAME_MASK_2BIT) {
        s16 scale = BhDestruct_ClampSparkScale(intensity);
        s32 rand_life = Core_Routine_037();

        BhDestruct_EmitDamageSparks(pos_x, pos_y, pos_z, scale, rand_life);
    }
}

/* Emits red-orange damage sparks from the active player/vehicle position every fourth frame. */
void DestructiblesAnd_048(s16 intensity) {
    if ((gBhConst_0001 & BH_DESTRUCT_FRAME_MASK_2BIT) == BH_DESTRUCT_FRAME_MASK_2BIT) {
        s16 scale = BhDestruct_ClampSparkScale(intensity);
        s32 rand_life = Core_Routine_037();
        u16 rand_y = (u16)Core_Routine_037();
        const BhDestructPlayerEntity *player = BhDestruct_GetPlayerEntity();
        s16 spark_y = (s16)(((s32)rand_y % BH_DESTRUCT_PLAYER_Y_MOD) + (s32)player->pos_y + BH_DESTRUCT_PLAYER_Y_BIAS);

        BhDestruct_EmitDamageSparks(player->pos_x, spark_y, player->pos_z, scale, rand_life);
    }
}
