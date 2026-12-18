/* Wave trigger cleanup, terrain steep-slope bitmask generation, shield-wall bounds collision/ray-clipping, and radar sector reveal. */
#include "game_api.h"
#include "world/terrain_collision_logic.h"

STATIC_ASSERT(sizeof(BhLogicTriggerEntry) == 0x10, "BhLogicTriggerEntry must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhLogicWaveSlot) == 0x14, "BhLogicWaveSlot must be 0x14 bytes");
STATIC_ASSERT(sizeof(BhLogicWaveSpawnDesc) == 0x08, "BhLogicWaveSpawnDesc must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhLogicWaveTemplate) == 0x60, "BhLogicWaveTemplate must be 0x60 bytes");
STATIC_ASSERT(sizeof(BhLogicShieldBox) == 0x08, "BhLogicShieldBox must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhLogicStageBounds) == 0x18, "BhLogicStageBounds must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhLogicEraStageTable) == 0x90, "BhLogicEraStageTable must be 0x90 bytes");

/* Converts a 32-bit guest virtual address to a host pointer without plain casts. */
static void *BhLogic_AddrToPtr(u32 addr) {
    BhLogicAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Extracts the 32-bit guest address of the default wave trigger handler TerrainCollision_078. */
static u32 BhLogic_GetDefaultTriggerCallbackAddr(void) {
    BhLogicAddrConv conv = { 0 };

    conv.trigger_fn = TerrainCollision_078;
    return (u32)conv.addr;
}

/* Extracts an s16 passed in the low 16 bits of an f32 ABI slot (TerrainCollision_107). */
static s16 BhLogic_F32BitsToS16(f32 val) {
    BhLogicAddrConv conv = { 0 };

    conv.f32_val = val;
    return (s16)(conv.u32_val & 0xFFFFU);
}

/* Returns the absolute value of a signed 32-bit integer. */
static s32 BhLogic_AbsS32(s32 value) {
    return (value < 0) ? -value : value;
}

/* Deactivates default wave triggers for areas below max_area unless slot 0 uses actor type 0x18. */
s32 TerrainCollision_097(s32 max_area) {
    void *triggers_raw = &gArenaWork_0094;
    BhLogicTriggerEntry *triggers = triggers_raw;
    void *waves_raw = &gArenaWork_0096;
    const BhLogicWaveSlot *waves = waves_raw;
    void *templates_raw = &gBhConst_0211;
    const BhLogicWaveTemplate *templates = templates_raw;
    u32 default_cb = BhLogic_GetDefaultTriggerCallbackAddr();
    s32 count = gArenaWork_0095;
    s32 result = count;
    s32 idx = count - 1;

    if (count != 0) {
        do {
            BhLogicTriggerEntry *trigger = &triggers[idx];
            u32 cb = trigger->callback_addr;

            if ((cb == default_cb) || (cb == 0U)) {
                const BhLogicWaveSlot *wave = &waves[trigger->wave_idx];

                if ((templates[wave->wave_type].spawns[0].actor_type != BH_LOGIC_WAVE_SPECIAL_ACTOR_TYPE) &&
                    ((s32)wave->area_id < max_area)) {
                    trigger->kind = BH_LOGIC_TRIGGER_INACTIVE;
                    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
                    osSyncPrintf("deleting wave %d\n", idx);
                }
            }

            result = idx;
            idx -= 1;
        } while (idx > 0);
    }

    return result;
}

/* Returns the current era beacon/progression count stored in gBhState_0026. */
s32 TerrainCollision_098(void) {
    return gBhState_0026;
}

/* Linearly interpolates between val_a and val_b by (weight / denom). */
s32 TerrainCollision_099(s32 val_a, u8 val_b, s16 weight, s16 denom) {
    return (s32)(((denom - weight) * val_a) + ((s32)val_b * weight)) / denom;
}

/* Returns 1 if any adjacent edge around tile (tile_x, tile_z) has a height step >= 10. */
s32 TerrainCollision_100(s32 tile_x, s32 tile_z) {
    void *grid_raw = BhLogic_AddrToPtr((u32)gBhState_0018);
    const u16 *tile_center = grid_raw;
    s32 row0 = tile_z * BH_LOGIC_TILE_GRID_DIM;
    s32 row1 = (tile_z + 1) * BH_LOGIC_TILE_GRID_DIM;
    s32 h00 = (s32)(tile_center[row0 + tile_x] & BH_LOGIC_TILE_HEIGHT_MASK);
    s32 h10 = (s32)(tile_center[row0 + tile_x + 1] & BH_LOGIC_TILE_HEIGHT_MASK);
    s32 h11 = (s32)(tile_center[row1 + tile_x + 1] & BH_LOGIC_TILE_HEIGHT_MASK);
    s32 h01 = (s32)(tile_center[row1 + tile_x] & BH_LOGIC_TILE_HEIGHT_MASK);

    if (BhLogic_AbsS32(h00 - h10) >= BH_LOGIC_STEEP_HEIGHT_DIFF_MIN) {
        return 1;
    }
    if (BhLogic_AbsS32(h10 - h11) >= BH_LOGIC_STEEP_HEIGHT_DIFF_MIN) {
        return 1;
    }
    if (BhLogic_AbsS32(h11 - h01) >= BH_LOGIC_STEEP_HEIGHT_DIFF_MIN) {
        return 1;
    }
    if (BhLogic_AbsS32(h01 - h00) >= BH_LOGIC_STEEP_HEIGHT_DIFF_MIN) {
        return 1;
    }

    return 0;
}

/* Builds the 256x256 packed steep-slope bitmask at gArenaWork_0330 from the terrain tile grid. */
void TerrainCollision_101(void) {
    void *mask_raw = &gArenaWork_0330;
    u8 *steep_mask = mask_raw;
    s32 row;

    for (row = 0; row < BH_LOGIC_TILE_GRID_DIM; row++) {
        u8 *row_ptr = &steep_mask[row << BH_LOGIC_STEEP_MASK_ROW_SHIFT];
        s32 byte_idx;
        s32 col;

        for (byte_idx = 0; byte_idx < BH_LOGIC_STEEP_MASK_ROW_BYTES; byte_idx++) {
            row_ptr[byte_idx] = 0U;
        }

        for (col = 0; col < BH_LOGIC_TILE_GRID_DIM; col++) {
            if (TerrainCollision_100(col - BH_LOGIC_TILE_GRID_HALF, row - BH_LOGIC_TILE_GRID_HALF) != 0) {
                row_ptr[col >> BH_LOGIC_STEEP_MASK_BYTE_SHIFT] |=
                    (u8)(1U << (col & BH_LOGIC_STEEP_MASK_BIT_MASK));
            }
        }
    }
}

/* Tests whether tile (tile_x, tile_z) is marked steep in the packed bitmask at gArenaWork_0330. */
s32 TerrainCollision_102(s32 tile_x, s32 tile_z) {
    void *mask_raw = &gArenaWork_0330;
    const u8 *steep_mask = mask_raw;
    s32 biased_x = tile_x + BH_LOGIC_TILE_GRID_HALF;
    s32 biased_z = tile_z + BH_LOGIC_TILE_GRID_HALF;

    return (s32)(steep_mask[(biased_z << BH_LOGIC_STEEP_MASK_ROW_SHIFT) +
                            (biased_x >> BH_LOGIC_STEEP_MASK_BYTE_SHIFT)] &
                 (u8)(1U << (biased_x & BH_LOGIC_STEEP_MASK_BIT_MASK)));
}

/* Copies the active era and stage shield-wall bounds from gGameData_0370 into gArenaWork_0326. */
void TerrainCollision_103(void) {
    void *era_raw = &gGameData_0370;
    const BhLogicEraStageTable *era_tables = era_raw;
    void *active_raw = &gArenaWork_0326;
    BhLogicStageBounds *active_bounds = active_raw;

    *active_bounds = era_tables[gBhState_0004 - 1].stages[gBhState_0051];
}

/* Tests a 2D box (x +/- radius, z +/- radius) against the active shield walls (0 = inside, 1 = outer, 2..3 = cutout). */
s32 TerrainCollision_104(s16 x, s16 z, s16 radius) {
    void *active_raw = &gArenaWork_0326;
    const BhLogicStageBounds *bounds = active_raw;
    const BhLogicShieldBox *outer = &bounds->boxes[0];
    s32 min_x;
    s32 max_x;
    s32 min_z;
    s32 max_z;
    s32 i;

    if (gBhState_0039 == BH_LOGIC_ENGINE_STATE_BYPASS) {
        return BH_LOGIC_WALL_HIT_NONE;
    }

    min_x = (s32)x - (s32)radius;
    max_x = (s32)x + (s32)radius;
    min_z = (s32)z - (s32)radius;
    max_z = (s32)z + (s32)radius;

    if ((min_x < (s32)outer->min_x) || ((s32)outer->max_x < max_x) ||
        (min_z < (s32)outer->min_z) || ((s32)outer->max_z < max_z)) {
        return BH_LOGIC_WALL_HIT_OUTER;
    }

    for (i = 0; i < BH_LOGIC_CUTOUT_BOX_COUNT; i++) {
        const BhLogicShieldBox *cutout = &bounds->boxes[i + 1];

        if (cutout->min_x == cutout->max_x) {
            return BH_LOGIC_WALL_HIT_NONE;
        }
        if (((s32)cutout->min_x < max_x) && (min_x < (s32)cutout->max_x) &&
            ((s32)cutout->min_z < max_z) && (min_z < (s32)cutout->max_z)) {
            return i + BH_LOGIC_WALL_HIT_CUTOUT_BASE;
        }
    }

    return BH_LOGIC_WALL_HIT_NONE;
}

/* Returns the inward-facing push-out yaw angle for the shield wall hit by (x, z, radius). */
s16 TerrainCollision_105(s16 x, s16 z, s32 radius, s32 wall_id) {
    void *active_raw = &gArenaWork_0326;
    const BhLogicStageBounds *bounds = active_raw;
    const BhLogicShieldBox *box;
    s32 half_w;
    s32 half_h;
    s32 dx;
    s32 dz;
    s32 pen_x;
    s32 pen_z;

    if (wall_id == BH_LOGIC_WALL_HIT_OUTER) {
        const BhLogicShieldBox *outer = &bounds->boxes[0];

        if (((s32)x - radius) < (s32)outer->min_x) {
            return BH_LOGIC_YAW_POS_X;
        }
        if ((s32)outer->max_x < ((s32)x + radius)) {
            return BH_LOGIC_YAW_NEG_X;
        }
        if (((s32)z - radius) < (s32)outer->min_z) {
            return BH_LOGIC_YAW_NEG_Z;
        }
        if ((s32)outer->max_z < ((s32)z + radius)) {
            return BH_LOGIC_YAW_POS_Z;
        }
    }

    box = &bounds->boxes[wall_id - 1];
    half_w = ((s32)(box->max_x - box->min_x) >> 1) + radius;
    half_h = ((s32)(box->max_z - box->min_z) >> 1) + radius;
    dx = (((s32)x + radius) - (s32)box->min_x) - half_w;
    dz = (((s32)z + radius) - (s32)box->min_z) - half_h;

    pen_x = (dx < 0) ? (dx + half_w) : (half_w - dx);
    pen_z = (dz < 0) ? (dz + half_h) : (half_h - dz);

    if (pen_x < pen_z) {
        return (dx < 0) ? BH_LOGIC_YAW_NEG_X : BH_LOGIC_YAW_POS_X;
    }

    return (dz < 0) ? BH_LOGIC_YAW_POS_Z : BH_LOGIC_YAW_NEG_Z;
}

/* Finds the stage index (0..5) in the current era containing world position (x, z), or 0xFF if none. */
s32 TerrainCollision_106(s16 x, s16 z) {
    void *era_raw = &gGameData_0370;
    const BhLogicEraStageTable *era_tables = era_raw;
    const BhLogicStageBounds *stages = era_tables[gBhState_0004 - 1].stages;
    s32 stage_idx;

    for (stage_idx = 0; stage_idx < BH_LOGIC_STAGES_PER_ERA; stage_idx++) {
        const BhLogicStageBounds *stage = &stages[stage_idx];
        const BhLogicShieldBox *outer = &stage->boxes[0];

        if ((x >= outer->min_x) && (outer->max_x >= x) && (outer->min_z < z) && (z < outer->max_z)) {
            s32 cutout_idx;

            for (cutout_idx = 0; cutout_idx < BH_LOGIC_CUTOUT_BOX_COUNT; cutout_idx++) {
                const BhLogicShieldBox *cutout = &stage->boxes[cutout_idx + 1];

                if (cutout->min_x == cutout->max_x) {
                    return stage_idx & BH_LOGIC_STAGE_INDEX_MASK;
                }
                if ((x < cutout->min_x) || (cutout->max_x < x) || (cutout->min_z >= z) || (z >= cutout->max_z)) {
                    if (cutout_idx == (BH_LOGIC_CUTOUT_BOX_COUNT - 1)) {
                        return stage_idx & BH_LOGIC_STAGE_INDEX_MASK;
                    }
                } else {
                    break;
                }
            }
        }
    }

    return BH_LOGIC_STAGE_NOT_FOUND;
}

/* Resets a clipped ray endpoint back to its starting point and records the output axis tag. */
static void BhLogic_ResetRayEndpoint(s16 start_x, s16 start_y, s16 start_z,
                                     s32 *end_x, s32 *end_y, s32 *end_z,
                                     u8 *out_axis, u8 axis_tag) {
    *end_x = (s32)start_x;
    *end_y = (s32)start_y;
    *end_z = (s32)start_z;
    *out_axis = axis_tag;
}

/* Clips a 3D line segment from (start_x, start_y, start_z) to (*end_x, *end_y, *end_z) against active shield walls. */
s32 TerrainCollision_107(f32 start_x_bits, f32 start_y_bits, s16 start_z,
                         s32 *end_x, s32 *end_y, s32 *end_z, u8 *out_axis) {
    void *active_raw = &gArenaWork_0326;
    const BhLogicStageBounds *bounds = active_raw;
    const BhLogicShieldBox *outer = &bounds->boxes[0];
    s16 start_x = BhLogic_F32BitsToS16(start_x_bits);
    s16 start_y = BhLogic_F32BitsToS16(start_y_bits);
    s32 dx = *end_x - (s32)start_x;
    s32 dy = *end_y - (s32)start_y;
    s32 dz = *end_z - (s32)start_z;
    s32 clipped = 0;
    s32 i;

    *out_axis = BH_LOGIC_CLIP_AXIS_Z;

    if ((*end_x > (s32)outer->max_x) || (*end_x < (s32)outer->min_x)) {
        s32 limit_x = (*end_x > (s32)outer->max_x) ? (s32)outer->max_x : (s32)outer->min_x;
        f32 t;
        f32 step_y;
        f32 step_z;

        if (dx == 0) {
            /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
            osSyncPrintf("ERROR in ClipLineToShieldWalls\n");
            BhLogic_ResetRayEndpoint(start_x, start_y, start_z, end_x, end_y, end_z,
                                     out_axis, BH_LOGIC_CLIP_AXIS_Z);
            return 0;
        }

        t = (f32)(limit_x - (s32)start_x) / (f32)dx;
        step_y = (f32)dy * t;
        step_z = (f32)dz * t;
        *end_x = limit_x;
        *end_y = (s32)((f32)start_y + step_y);
        *end_z = (s32)((f32)start_z + step_z);
        dx = (s32)((f32)dx * t);
        dy = (s32)step_y;
        dz = (s32)step_z;
        *out_axis = BH_LOGIC_CLIP_AXIS_X;
        clipped = 1;
    }

    if ((*end_z > (s32)outer->max_z) || (*end_z < (s32)outer->min_z)) {
        s32 limit_z = (*end_z > (s32)outer->max_z) ? (s32)outer->max_z : (s32)outer->min_z;
        f32 t;
        f32 step_x;
        f32 step_y;

        if (dz == 0) {
            osSyncPrintf("ERROR in ClipLineToShieldWalls\n");
            BhLogic_ResetRayEndpoint(start_x, start_y, start_z, end_x, end_y, end_z,
                                     out_axis, BH_LOGIC_CLIP_AXIS_Z);
            return 0;
        }

        t = (f32)(limit_z - (s32)start_z) / (f32)dz;
        step_x = (f32)dx * t;
        step_y = (f32)dy * t;
        *end_x = (s32)((f32)start_x + step_x);
        *end_y = (s32)((f32)start_y + step_y);
        *end_z = limit_z;
        dx = (s32)step_x;
        dy = (s32)step_y;
        dz = (s32)((f32)dz * t);
        *out_axis = BH_LOGIC_CLIP_AXIS_Z;
        clipped = 1;
    }

    for (i = 0; i < BH_LOGIC_CUTOUT_BOX_COUNT; i++) {
        const BhLogicShieldBox *cutout = &bounds->boxes[i + 1];

        if (cutout->min_x == cutout->max_x) {
            break;
        }

        if (((s32)cutout->min_x < (s32)start_x) && ((s32)start_x < (s32)cutout->max_x) &&
            ((s32)cutout->min_z < (s32)start_z) && ((s32)start_z < (s32)cutout->max_z)) {
            BhLogic_ResetRayEndpoint(start_x, start_y, start_z, end_x, end_y, end_z,
                                     out_axis, BH_LOGIC_CLIP_INSIDE_CUTOUT);
            return 1;
        }

        if (dx != 0) {
            s32 hit_x = (start_x < *end_x) ? (s32)cutout->min_x : (s32)cutout->max_x;
            f32 t = (f32)(hit_x - (s32)start_x) / (f32)dx;

            if ((t > 0.0f) && ((f64)t < 1.0)) {
                f32 step_z = (f32)dz * t;
                s32 cand_z = (s32)((f32)start_z + step_z);

                if (((s32)cutout->min_z < cand_z) && (cand_z < (s32)cutout->max_z)) {
                    f32 step_y = (f32)dy * t;

                    *end_x = hit_x;
                    *end_y = (s32)((f32)start_y + step_y);
                    *end_z = cand_z;
                    dx = (s32)((f32)dx * t);
                    dy = (s32)step_y;
                    dz = (s32)step_z;
                    *out_axis = BH_LOGIC_CLIP_AXIS_X;
                    clipped = 1;
                }
            }
        }

        if (dz != 0) {
            s32 hit_z = (start_z < *end_z) ? (s32)cutout->min_z : (s32)cutout->max_z;
            f32 t = (f32)(hit_z - (s32)start_z) / (f32)dz;

            if ((t > 0.0f) && ((f64)t < 1.0)) {
                f32 step_x = (f32)dx * t;
                s32 cand_x = (s32)((f32)start_x + step_x);

                if (((s32)cutout->min_x < cand_x) && (cand_x < (s32)cutout->max_x)) {
                    f32 step_y = (f32)dy * t;

                    *end_x = cand_x;
                    *end_y = (s32)((f32)start_y + step_y);
                    *end_z = hit_z;
                    dx = (s32)step_x;
                    dy = (s32)step_y;
                    dz = (s32)((f32)dz * t);
                    *out_axis = BH_LOGIC_CLIP_AXIS_Z;
                    clipped = 1;
                }
            }
        }
    }

    return clipped;
}

/* Reveals all 64x64 fog/radar sectors covered by stage_idx in the current era, excluding cutout boxes. */
void TerrainCollision_108(s16 stage_idx) {
    void *era_raw = &gGameData_0370;
    const BhLogicEraStageTable *era_tables = era_raw;
    const BhLogicStageBounds *stage = &era_tables[gBhState_0004 - 1].stages[stage_idx];
    const BhLogicShieldBox *outer = &stage->boxes[0];
    void *sector_raw = &gArenaWork_0089;
    u8 *sector_map = sector_raw;
    s32 min_sec_z = (s32)outer->min_z >> BH_LOGIC_SECTOR_WORLD_SHIFT;
    s32 max_sec_z = (s32)outer->max_z >> BH_LOGIC_SECTOR_WORLD_SHIFT;
    s32 sec_z;

    for (sec_z = min_sec_z; sec_z < max_sec_z; sec_z++) {
        s16 min_x = outer->min_x;
        s16 max_x = outer->max_x;
        s32 cutout_idx;
        s32 min_sec_x;
        s32 max_sec_x;
        s32 sec_x;

        for (cutout_idx = 0; cutout_idx < BH_LOGIC_CUTOUT_BOX_COUNT; cutout_idx++) {
            const BhLogicShieldBox *cutout = &stage->boxes[cutout_idx + 1];
            s32 cut_min_z = (s32)cutout->min_z >> BH_LOGIC_SECTOR_WORLD_SHIFT;
            s32 cut_max_z = (s32)cutout->max_z >> BH_LOGIC_SECTOR_WORLD_SHIFT;

            if ((sec_z >= cut_min_z) && (sec_z < cut_max_z)) {
                if (min_x >= cutout->min_x) {
                    min_x = cutout->max_x;
                } else if (cutout->max_x >= max_x) {
                    max_x = cutout->min_x;
                }
            }
        }

        min_sec_x = (s32)min_x >> BH_LOGIC_SECTOR_WORLD_SHIFT;
        max_sec_x = (s32)max_x >> BH_LOGIC_SECTOR_WORLD_SHIFT;
        for (sec_x = min_sec_x; sec_x < max_sec_x; sec_x++) {
            s32 row = sec_z + BH_LOGIC_SECTOR_GRID_BIAS;
            s32 col = sec_x + BH_LOGIC_SECTOR_GRID_BIAS;

            sector_map[(row << BH_LOGIC_SECTOR_ROW_SHIFT) + col] |= BH_LOGIC_SECTOR_REVEAL_MASK;
        }
    }
}
