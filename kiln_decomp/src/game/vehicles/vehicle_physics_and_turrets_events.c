/* Building door transforms, level building/zone initialization, Z-order lookup, and garage vehicle spawn events. */
#include "game_api.h"
#include "vehicles/vehicle_physics_and_turrets_events.h"

STATIC_ASSERT(sizeof(BhVeDoorDef) == 0x08, "BhVeDoorDef must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhVeBuilding) == 0x18, "BhVeBuilding must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhVeBuildingType) == 0x20, "BhVeBuildingType must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhVeDoorEntry) == 0x14, "BhVeDoorEntry must be 0x14 bytes");
STATIC_ASSERT(sizeof(BhVePropEntry) == 0x0C, "BhVePropEntry must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhVeSpecialEntry) == 0x08, "BhVeSpecialEntry must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhVeExtraTypeEntry) == 0x14, "BhVeExtraTypeEntry must be 0x14 bytes");
STATIC_ASSERT(sizeof(BhVeEraZoneEntry) == 0x10, "BhVeEraZoneEntry must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhVeEraZoneTable) == 0x200, "BhVeEraZoneTable must be 0x200 bytes");
STATIC_ASSERT(sizeof(BhVeActorSlot) == 0x50, "BhVeActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhVeActorType) == 0x68, "BhVeActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhVeVehicleSlot) == 0x5C, "BhVeVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhVeVehicleType) == 0x70, "BhVeVehicleType must be 0x70 bytes");

/* Converts the segmented RSP address symbol gRspSegment_0078 into a 32-bit segment ID. */
static u32 BhVe_SegmentToId(void) {
    BhVeAddrConv conv = { 0 };

    conv.ptr = gRspSegment_0078;
    return (u32)conv.addr;
}

/* Starts a cutscene sequence via AlienHarvesters_035 with its full 3-argument ABI. */
static void BhVe_StartCutscene(void *callback, u32 mode, s32 flag) {
    BhVeFnBridge bridge;

    bridge.void_fn = AlienHarvesters_035;
    bridge.start_cutscene_fn(callback, mode, flag);
}

/* Marks the nearest aligned neighbor building along the X or Z axis as a hidden pair. */
static void BhVe_HideNearestAlignedBuilding(
    BhVeBuilding *buildings,
    const BhVeBuilding *origin,
    s32 match_z_tile
) {
    s32 best_delta = BH_VE_NEG_65536;
    s32 best_idx = (s32)BH_VE_INDEX_NONE;
    s32 other_idx;

    for (other_idx = BH_VE_BUILDING_LAST_IDX; other_idx >= 0; other_idx--) {
        const BhVeBuilding *cand = &buildings[other_idx];

        if (match_z_tile != 0) {
            if ((origin->pos_z >> BH_VE_TILE_SHIFT) == (cand->pos_z >> BH_VE_TILE_SHIFT)) {
                s16 dx = (s16)(origin->pos_x - cand->pos_x);

                if ((dx < 0) && ((s32)dx > best_delta)) {
                    best_delta = (s32)dx;
                    best_idx = other_idx;
                }
            }
        } else {
            if ((origin->pos_x >> BH_VE_TILE_SHIFT) == (cand->pos_x >> BH_VE_TILE_SHIFT)) {
                s16 dz = (s16)(origin->pos_z - cand->pos_z);

                if ((dz < 0) && ((s32)dz > best_delta)) {
                    best_delta = (s32)dz;
                    best_idx = other_idx;
                }
            }
        }
    }

    if (best_idx != (s32)BH_VE_INDEX_NONE) {
        buildings[best_idx].type_id = BH_VE_BLD_TYPE_HIDDEN_PAIR;
    }
}

/* Returns true if building type btype_idx receives the special capability flag in the current era. */
static s32 BhVe_IsEraSpecialBuildingType(s32 era_id, s32 btype_idx) {
    switch (era_id) {
    case BH_VE_ERA_1:
        return (btype_idx == (s32)gArenaWork_0685) || (btype_idx == 4) || (btype_idx == 6) || (btype_idx == 0x14);
    case BH_VE_ERA_2:
        return (btype_idx == (s32)gArenaWork_0685) || (btype_idx == 6) || (btype_idx == 0x0D) ||
               (btype_idx == 0x0E) || (btype_idx == 0x10) || (btype_idx == 0x16);
    case BH_VE_ERA_3:
        return (btype_idx == 7) || (btype_idx == 0x12) || (btype_idx == 0x0C) || (btype_idx == 0x15);
    case BH_VE_ERA_4:
        return (btype_idx == 4) || (btype_idx == 5) || (btype_idx == 0x10) || (btype_idx == 0x14);
    default:
        return 0;
    }
}

/* Rotates a 2D (x, z) local offset by 90-degree quadrant steps (rot & 3). */
void VehiclePhysics_121(s16 rot_quadrant, s16 *out_x, s16 *out_z) {
    s16 rot_x = *out_x;
    s16 rot_z = *out_z;

    switch (rot_quadrant & BH_VE_BLD_FLAG_ROT_MASK) {
    case BH_VE_ROT_0:
        break;
    case BH_VE_ROT_90:
        rot_x = *out_z;
        rot_z = (s16)(-*out_x);
        break;
    case BH_VE_ROT_180:
        rot_x = (s16)(-*out_x);
        rot_z = (s16)(-*out_z);
        break;
    case BH_VE_ROT_270:
        rot_x = (s16)(-*out_z);
        rot_z = *out_x;
        break;
    default:
        break;
    }

    *out_x = rot_x;
    *out_z = rot_z;
}

/* Computes world position and facing yaw of a building's door; returns 1 on success, 0 if missing. */
s32 VehiclePhysics_122(u8 bldg_idx, u8 door_idx, s16 *out_x, s16 *out_y, s16 *out_z, s16 *out_yaw) {
    void *door_raw = VehiclePhysics_120((s16)bldg_idx, (s16)door_idx);
    const BhVeDoorDef *door = door_raw;
    void *blds_raw = &gBhState_0015;
    const BhVeBuilding *buildings = blds_raw;
    const BhVeBuilding *bld;
    s16 local_x;
    s16 local_z;

    if (door == NULL) {
        *out_yaw = -1;
        return 0;
    }

    local_x = door->offset_x;
    local_z = door->offset_z;
    bld = &buildings[bldg_idx];
    VehiclePhysics_121((s16)(bld->flags & BH_VE_BLD_FLAG_ROT_MASK), &local_x, &local_z);

    *out_x = (s16)(bld->pos_x + local_x);
    *out_y = (s16)(bld->pos_y + door->offset_y);
    *out_z = (s16)(bld->pos_z + local_z);
    *out_yaw = (s16)(((s32)bld->flags + (s32)door->rot_quadrant) << BH_VE_DOOR_YAW_SHIFT);

    if (gArenaWork_0716 != 0) {
        gArenaWork_0716 = 0;
        *out_yaw = (s16)((u16)*out_yaw + BH_VE_ANGLE_180);
    }

    return 1;
}

/* Finds the exterior building and door slot linked to the active interior room gBhState_0395. */
void VehiclePhysics_123(void) {
    void *blds_raw = &gBhState_0015;
    const BhVeBuilding *buildings = blds_raw;
    s32 bldg_idx;

    for (bldg_idx = 1; bldg_idx < BH_VE_BUILDING_COUNT; bldg_idx++) {
        s32 door_slot;

        for (door_slot = BH_VE_DOOR_SLOT_COUNT - 1; door_slot >= 0; door_slot--) {
            if ((u32)gBhState_0395 == (u32)buildings[bldg_idx].door_rooms[door_slot]) {
                gBhState_0204 = bldg_idx;
                gBhState_0476 = door_slot;
                return;
            }
        }
    }
}

/* Resolves special building/garage entries in gGameData_0374 to nearest building indices for the current era. */
void VehiclePhysics_124(void) {
    void *specials_raw = &gGameData_0374;
    BhVeSpecialEntry *entries = specials_raw;
    void *blds_raw = &gBhState_0015;
    const BhVeBuilding *buildings = blds_raw;
    s32 i;

    gArenaWork_0702 = 0U;

    for (i = 0; i < BH_VE_SPECIAL_ENTRY_COUNT; i++) {
        BhVeSpecialEntry *entry = &entries[i];

        if (gBhState_0004 == (s32)entry->era_id) {
            u32 best_dist = (u32)(-1);
            s32 best_idx = 0;
            s32 bldg_idx;

            for (bldg_idx = BH_VE_BUILDING_LAST_IDX; bldg_idx >= 0; bldg_idx--) {
                const BhVeBuilding *bld = &buildings[bldg_idx];
                s32 dx = Render_Routine_012((s16)(entry->bldg_idx_or_x - (bld->pos_x >> BH_VE_TILE_SHIFT)));
                s32 dz = Render_Routine_012((s16)(entry->zero_or_z - (bld->pos_z >> BH_VE_TILE_SHIFT)));
                u32 dist = (u32)(dx + dz);

                if (dist < best_dist) {
                    best_dist = dist;
                    best_idx = bldg_idx;
                }
            }

            entry->bldg_idx_or_x = (s16)best_idx;
            entry->zero_or_z = 0;
        } else {
            entry->bldg_idx_or_x = BH_VE_SENTINEL_1000;
        }
    }

    gArenaWork_0673 = BH_VE_INIT_WORK_VAL_673;
    gArenaWork_0674 = BH_VE_INIT_WORK_VAL_674;
    gArenaWork_0698 = 0;
    gArenaWork_0032 = (u8)BH_VE_INDEX_NONE;
    gArenaWork_0716 = 0;
}

/* Returns 1 if building type btype_idx has a door entry at ordinal target_ordinal, else 0. */
s32 VehiclePhysics_125(s16 btype_idx, s16 target_ordinal) {
    void *doors_raw = &gBhState_0203;
    const BhVeDoorEntry *doors = doors_raw;
    s32 match_ordinal = 0;
    s32 i;

    for (i = BH_VE_DOOR_ENTRY_COUNT - 1; i >= 0; i--) {
        if ((s32)btype_idx == doors[i].building_type) {
            if ((s32)target_ordinal == match_ordinal) {
                return 1;
            }
            match_ordinal++;
        }
    }

    return 0;
}

/* Initializes building types, doors, props, terrain grid, paired garage buildings, and era zone counts. */
void VehiclePhysics_126(void) {
    void *doors_raw = &gBhState_0203;
    BhVeDoorEntry *doors = doors_raw;
    void *btypes_raw = &gArenaWork_0105;
    BhVeBuildingType *btypes = btypes_raw;
    void *props_end_raw = &gBhState_0480;
    BhVePropEntry *prop_cursor = props_end_raw;
    void *blds_raw = &gBhState_0015;
    BhVeBuilding *buildings = blds_raw;
    void *era_bldg_ids_raw = &gGameData_0279;
    const u32 *era_bldg_ids = era_bldg_ids_raw;
    void *extra_types_raw = &gGameData_0376;
    const BhVeExtraTypeEntry *extra_types = extra_types_raw;
    void *zone_counts_raw = &gGameData_0362;
    const s8 *zone_counts = zone_counts_raw;
    void *zone_tables_raw = &gGameData_0364;
    BhVeEraZoneTable *zone_tables = zone_tables_raw;
    void *recent_a_raw = &gArenaWork_0706;
    u8 *recent_a = recent_a_raw;
    void *recent_b_raw = &gArenaWork_0712;
    u8 *recent_b = recent_b_raw;
    void *bldg_order_raw = &gArenaWork_0703;
    u8 *bldg_order = bldg_order_raw;
    u32 target_bldg_id;
    u32 target_seg_id;
    s32 cur_era;
    s32 zone_count;
    s32 total_val;
    s32 i;
    s32 j;

    gArenaWork_0717 = 0;

    for (i = BH_VE_DOOR_ENTRY_COUNT - 1; i >= 0; i--) {
        if (doors[i].enabled_13 != 0U) {
            for (j = BH_VE_BUILDING_TYPE_COUNT - 1; j >= 0; j--) {
                if (btypes[j].type_id == (u32)doors[i].building_type) {
                    doors[i].building_type = j;
                }
            }
        } else {
            doors[i].building_type = BH_VE_SENTINEL_1000;
        }
    }

    for (i = BH_VE_BUILDING_TYPE_COUNT - 1; i >= 0; i--) {
        btypes[i].prop_count_1D = 0U;
        btypes[i].first_prop_1C = (u8)BH_VE_INDEX_NONE;
    }

    for (i = BH_VE_PROP_ENTRY_COUNT - 1; i >= 0; i--) {
        if (prop_cursor->val_0A != prop_cursor->val_08) {
            for (j = BH_VE_BUILDING_TYPE_COUNT - 1; j >= 0; j--) {
                if (btypes[j].type_id == prop_cursor->building_type) {
                    prop_cursor->building_type = (u32)j;
                    btypes[j].prop_count_1D = (u8)(btypes[j].prop_count_1D + 1U);
                    if (btypes[j].first_prop_1C == (u8)BH_VE_INDEX_NONE) {
                        btypes[j].first_prop_1C = (u8)i;
                    }
                }
            }
        } else {
            prop_cursor->building_type = (u32)BH_VE_SENTINEL_1000;
        }
        prop_cursor--;
    }

    VehiclePhysics_124();

    gArenaWork_0691 = BH_VE_INIT_WORK_VAL_691;
    gArenaWork_0692 = 0;
    gArenaWork_0693 = 0;
    gArenaWork_0694 = 1;
    gArenaWork_0695 = 0;
    gArenaWork_0696 = 0;
    gArenaWork_0697 = 0;
    gBhState_0050 = (gBhState_0004 == BH_VE_ERA_1) ? BH_VE_INIT_WORK_VAL_50 : 0;
    gArenaWork_0715 = 0;
    gBhState_0038 = -1;
    gBhConstFlt_0151 = BH_VE_CAM_PITCH_RESET;
    gBhConstFlt_0152 = BH_VE_CAM_PITCH_RESET;

    for (i = BH_VE_GRID_DIM - 1; i >= 0; i--) {
        for (j = BH_VE_GRID_DIM - 1; j >= 0; j--) {
            TerrainCollision_115((s8)i, (s8)j, BH_VE_TERRAIN_INIT_PARAM, 0);
        }
    }

    gArenaWork_0685 = (u8)BH_VE_INDEX_NONE;
    target_bldg_id = era_bldg_ids[gBhState_0004];
    target_seg_id = BhVe_SegmentToId();

    for (i = BH_VE_BUILDING_TYPE_COUNT - 1; i >= 0; i--) {
        u32 type_id = btypes[i].type_id;

        if (type_id == target_bldg_id) {
            gArenaWork_0685 = (u8)i;
        }
        if (target_seg_id == type_id) {
            gArenaWork_0686 = (u8)i;
        }
    }

    for (i = BH_VE_BUILDING_TYPE_COUNT - 1; i >= 0; i--) {
        if (BhVe_IsEraSpecialBuildingType(gBhState_0004, i) != 0) {
            btypes[i].flags_1A = (u8)(btypes[i].flags_1A | BH_VE_BTYPE_FLAG_SPECIAL);
        }
    }

    for (i = BH_VE_BUILDING_LAST_IDX; i >= 0; i--) {
        if (gArenaWork_0685 == buildings[i].type_id) {
            buildings[i].pos_x = (s16)((buildings[i].pos_x & BH_VE_TILE_MASK_HI) + BH_VE_TILE_CENTER_OFFSET);
            buildings[i].pos_z = (s16)((buildings[i].pos_z & BH_VE_TILE_MASK_HI) + BH_VE_TILE_CENTER_OFFSET);
        }
    }

    for (i = BH_VE_BUILDING_LAST_IDX; i >= 0; i--) {
        const BhVeBuilding *bld = &buildings[i];

        if (gArenaWork_0685 == bld->type_id) {
            u32 rot = bld->flags & BH_VE_BLD_FLAG_ROT_MASK;

            if (rot == BH_VE_ROT_0) {
                BhVe_HideNearestAlignedBuilding(buildings, bld, 1);
            } else if (rot == BH_VE_ROT_270) {
                BhVe_HideNearestAlignedBuilding(buildings, bld, 0);
            }
        }
    }

    btypes[gArenaWork_0685].half_extent_x = BH_VE_BTYPE_DEFAULT_EXTENT;
    btypes[gArenaWork_0685].half_extent_z = BH_VE_BTYPE_DEFAULT_EXTENT;
    btypes[gArenaWork_0685].half_extent_y = BH_VE_BTYPE_DEFAULT_EXTENT;
    btypes[gArenaWork_0685].armor_18 = 0U;
    btypes[gArenaWork_0685].max_hp_19 = BH_VE_BTYPE_DEFAULT_HP;

    btypes[BH_VE_BLD_TYPE_LAST_SLOT].half_extent_z = BH_VE_BTYPE_LAST_Z_EXTENT;
    btypes[BH_VE_BLD_TYPE_LAST_SLOT].half_extent_x = BH_VE_BTYPE_DEFAULT_EXTENT;
    btypes[BH_VE_BLD_TYPE_LAST_SLOT].half_extent_y = BH_VE_BTYPE_DEFAULT_EXTENT;
    btypes[BH_VE_BLD_TYPE_LAST_SLOT].armor_18 = 0U;
    btypes[BH_VE_BLD_TYPE_LAST_SLOT].max_hp_19 = BH_VE_BTYPE_DEFAULT_HP;
    btypes[BH_VE_BLD_TYPE_LAST_SLOT].flags_1A =
        (u8)(btypes[BH_VE_BLD_TYPE_LAST_SLOT].flags_1A | BH_VE_BTYPE_FLAG_SPECIAL);

    gBhState_0426 = 0;
    gArenaWork_0709 = 0;
    gArenaWork_0710 = 0;
    gArenaWork_0708 = 0;
    gArenaWork_0711 = (s16)BH_VE_INDEX_NONE;

    for (i = BH_VE_RECENT_LIST_COUNT - 1; i >= 0; i--) {
        recent_a[i] = (u8)BH_VE_INDEX_NONE;
    }
    for (i = BH_VE_RECENT_LIST_COUNT - 1; i >= 0; i--) {
        recent_b[i] = (u8)BH_VE_INDEX_NONE;
    }

    for (i = 0; i < BH_VE_BUILDING_COUNT; i++) {
        BhVeBuilding *bld = &buildings[i];
        const BhVeBuildingType *btype = &btypes[bld->type_id];

        bldg_order[i] = (u8)i;

        if (((btype->flags_1A & BH_VE_BTYPE_FLAG_COLLIDE) != 0U) ||
            (((bld->flags << BH_VE_BLD_SUBTYPE_LSHIFT) >> BH_VE_BLD_SUBTYPE_RSHIFT) != BH_VE_BLD_SUBTYPE_ALL) ||
            (VehiclePhysics_134((s16)i) != 0)) {
            bld->flags |= BH_VE_BLD_FLAG_BIT24;
        }

        if (btype->armor_18 == 0U) {
            bld->flags |= BH_VE_BLD_FLAG_BIT15;
        } else {
            bld->flags |= BH_VE_BLD_FLAG_BIT27;
        }

        if ((bld->flags & BH_VE_BLD_FLAG_ACTIVE) == 0U) {
            bld->pos_z = BH_VE_SENTINEL_7FFF;
        } else {
            gBhState_0426 = (s16)(gBhState_0426 + 1);
        }

        bld->data_0E = (u8)BH_VE_INDEX_NONE;
        bld->zone_11 = VehiclePhysics_162(i);
    }

    for (i = BH_VE_BUILDING_TYPE_COUNT - 1; i >= 0; i--) {
        btypes[i].entry_1B = (s8)BH_VE_INDEX_NONE;
    }

    for (i = BH_VE_EXTRA_TYPE_COUNT - 1; i >= 0; i--) {
        u32 extra_id = extra_types[i].type_id;

        for (j = BH_VE_BUILDING_TYPE_COUNT - 1; j >= 0; j--) {
            if (extra_id == btypes[j].type_id) {
                btypes[j].entry_1B = (s8)i;
            }
        }
    }

    total_val = VehiclePhysics_161();
    gArenaWork_0680 = total_val;
    gArenaWork_0681 = total_val;

    cur_era = gBhState_0004;
    zone_count = (s32)zone_counts[cur_era];
    if (zone_count > 0) {
        BhVeEraZoneTable *era_zones = &zone_tables[cur_era - 1];

        for (i = 0; i < (s32)zone_counts[gBhState_0004]; i++) {
            BhVeEraZoneEntry *zone = &era_zones->entries[i];

            zone->val_08 = VehiclePhysics_160(zone);
            zone->val_0A = zone->val_08;
            zone->kill_count_0C = 0;
            zone->val_0E = (u8)BH_VE_INDEX_NONE;
            era_zones = &zone_tables[gBhState_0004 - 1];
        }
    }

    VehiclePhysics_171();

    for (i = BH_VE_BUILDING_LAST_IDX; i >= 0; i--) {
        BhVeBuilding *bld = &buildings[i];

        if (gArenaWork_0685 == bld->type_id) {
            switch (bld->flags & BH_VE_BLD_FLAG_ROT_MASK) {
            case BH_VE_ROT_0:
                VehiclePhysics_119(bld, 1, 0);
                break;
            case BH_VE_ROT_270:
                VehiclePhysics_119(bld, 0, 1);
                break;
            default:
                break;
            }
        }
    }

    if (gBhState_0004 == BH_VE_ERA_1) {
        gArenaWork_0699 = (u8)VehiclePhysics_174(BH_VE_ERA1_DOOR_KEY_A, BH_VE_ERA1_DOOR_PARAM);
        gArenaWork_0700 = (s8)VehiclePhysics_174(BH_VE_ERA1_DOOR_KEY_B, BH_VE_ERA1_DOOR_PARAM);
        gArenaWork_0701 = (s8)VehiclePhysics_174(BH_VE_ERA1_DOOR_KEY_C, BH_VE_ERA1_DOOR_PARAM);
    } else if (gBhState_0004 == BH_VE_ERA_5) {
        for (i = BH_VE_BUILDING_LAST_IDX; i >= 0; i--) {
            buildings[i].scale_0F = (s8)(buildings[i].scale_0F * 3);
        }
    }

    for (i = BH_VE_BUILDING_LAST_IDX; i >= 0; i--) {
        const BhVeBuilding *bld = &buildings[i];

        if ((bld->flags & BH_VE_BLD_FLAG_ACTIVE) != 0U) {
            for (j = BH_VE_DOOR_SLOT_COUNT - 1; j >= 0; j--) {
                if ((bld->door_rooms[j] != (u8)BH_VE_INDEX_NONE) &&
                    (VehiclePhysics_125((s16)bld->type_id, (s16)j) == 0)) {
                    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
                    osSyncPrintf(
                        "**** SERIOUS WARNING: Room behind door %d on building %d, (%d,%d).This type hasn't got door %d\n",
                        j + 1,
                        i,
                        bld->pos_x >> BH_VE_TILE_SHIFT,
                        bld->pos_z >> BH_VE_TILE_SHIFT,
                        j + 1
                    );
                }
            }
        }
    }
}

/* Returns 1 if building bldg_idx falls inside the active 16x16 view-tile window, else 0. */
s32 VehiclePhysics_127(u8 bldg_idx) {
    void *blds_raw = &gBhState_0015;
    const BhVeBuilding *buildings = blds_raw;
    const BhVeBuilding *bld = &buildings[bldg_idx];
    s16 min_tile_x = (s16)((s32)(gArenaWork_0159 - BH_VE_VIEW_ORIGIN_OFFSET) >> BH_VE_TILE_SHIFT);
    s16 min_tile_z = (s16)((s32)(gArenaWork_0160 - BH_VE_VIEW_ORIGIN_OFFSET) >> BH_VE_TILE_SHIFT);
    s32 bld_tile_x = bld->pos_x >> BH_VE_TILE_SHIFT;

    if ((bld_tile_x >= (s32)min_tile_x) && (bld_tile_x < ((s32)min_tile_x + BH_VE_VIEW_WINDOW_TILES))) {
        s32 bld_tile_z = bld->pos_z >> BH_VE_TILE_SHIFT;

        if ((bld_tile_z >= (s32)min_tile_z) && (bld_tile_z < ((s32)min_tile_z + BH_VE_VIEW_WINDOW_TILES))) {
            return 1;
        }
    }

    return 0;
}

/* Binary-searches the Z-sorted building index table gArenaWork_0703 for the earliest entry nearest target_z. */
s8 VehiclePhysics_128(s16 target_z) {
    void *order_raw = &gArenaWork_0703;
    const u8 *bldg_order = order_raw;
    void *blds_raw = &gBhState_0015;
    const BhVeBuilding *buildings = blds_raw;
    s32 mid = BH_VE_BSEARCH_INIT_MID;
    s32 step = BH_VE_BSEARCH_INIT_STEP;
    u8 cur_bldg = bldg_order[BH_VE_BSEARCH_INIT_MID];
    s32 dist_prev;
    s32 dist_cur;
    s32 dist_next;
    u8 best_bldg;

    do {
        const BhVeBuilding *bld = &buildings[cur_bldg];
        s32 next_step = step >> 1;

        if ((bld->pos_z < target_z) && ((bld->flags & BH_VE_BLD_FLAG_ACTIVE) != 0U)) {
            mid += step;
        } else {
            mid -= step;
        }

        cur_bldg = bldg_order[mid];
        step = next_step;
    } while (step != 0);

    dist_prev = (mid > 0) ? ((s32)target_z - (s32)buildings[bldg_order[mid - 1]].pos_z) : BH_VE_DIST_INF;
    dist_cur = (s32)target_z - (s32)buildings[cur_bldg].pos_z;

    if ((mid < BH_VE_BUILDING_LAST_IDX) && ((buildings[bldg_order[mid + 1]].flags & BH_VE_BLD_FLAG_ACTIVE) != 0U)) {
        dist_next = (s32)target_z - (s32)buildings[bldg_order[mid + 1]].pos_z;
    } else {
        dist_next = BH_VE_DIST_INF;
    }

    dist_prev = ABS(dist_prev);
    dist_cur = ABS(dist_cur);
    dist_next = ABS(dist_next);

    if (dist_prev < dist_cur) {
        best_bldg = (dist_prev < dist_next) ? bldg_order[mid - 1] : bldg_order[mid + 1];
    } else if (dist_cur < dist_next) {
        best_bldg = cur_bldg;
    } else {
        best_bldg = bldg_order[mid + 1];
    }

    while ((best_bldg > 0U) && (buildings[best_bldg - 1U].pos_z == buildings[best_bldg].pos_z)) {
        best_bldg--;
    }

    return (s8)best_bldg;
}

/* Finds the special-building entry in gGameData_0374..gGameData_0375 matching gBhState_0204, or NULL. */
s16 *VehiclePhysics_129(void) {
    void *end_raw = &gGameData_0375;
    BhVeSpecialEntry *entry = end_raw;
    s32 i;

    for (i = BH_VE_SPECIAL_ENTRY_COUNT - 1; i >= 0; i--) {
        if (gBhState_0204 == (s32)entry->bldg_idx_or_x) {
            void *ret_raw = entry;

            return ret_raw;
        }
        entry--;
    }

    return NULL;
}

/* Activates/updates nearby world-grid actors inside the doorway clearance box of a spawned vehicle. */
void VehiclePhysics_130(u8 bldg_idx, s32 door_idx, u8 veh_slot_idx) {
    void *vehicles_raw = &gBhState_0011;
    const BhVeVehicleSlot *vehicles = vehicles_raw;
    void *vtypes_raw = &gArenaWork_0017;
    const BhVeVehicleType *vtypes = vtypes_raw;
    const BhVeVehicleType *vtype = &vtypes[vehicles[veh_slot_idx].type_id];
    void *actors_raw = &gBhState_0007;
    const BhVeActorSlot *actors = actors_raw;
    void *atypes_raw = &gArenaWork_0010;
    const BhVeActorType *actor_types = atypes_raw;
    s32 forward_len = (s32)vtype->half_length_36 + BH_VE_DOOR_BOX_MARGIN;
    s32 half_width = ((s32)vtype->half_width_34 + BH_VE_DOOR_BOX_MARGIN) / 2;
    s16 door_x;
    s16 door_y;
    s16 door_z;
    s16 door_yaw;
    f64 half_width_d;
    f64 forward_len_d;
    s32 start_x;
    s32 start_z;
    s32 end_x;
    s32 end_z;
    s32 min_x;
    s32 max_x;
    s32 min_z;
    s32 max_z;
    s32 actor_idx;

    VehiclePhysics_122(bldg_idx, (u8)door_idx, &door_x, &door_y, &door_z, &door_yaw);
    (void)door_y;

    half_width_d = (f64)half_width;
    start_x = (s32)((f64)door_x - (((f64)(f32)coss((u16)door_yaw) / BH_VE_TRIG_SCALE) * half_width_d));
    start_z = (s32)((f64)door_z - (((f64)(f32)sins((u16)door_yaw) / BH_VE_TRIG_SCALE) * half_width_d));

    forward_len_d = (f64)forward_len;
    end_x = (s32)((((f64)(f32)coss((u16)door_yaw) / BH_VE_TRIG_SCALE) * half_width_d) +
                  ((f64)door_x + (forward_len_d * ((f64)(f32)sins((u16)door_yaw) / BH_VE_TRIG_SCALE))));
    end_z = (s32)((((f64)(f32)sins((u16)door_yaw) / BH_VE_TRIG_SCALE) * half_width_d) +
                  ((f64)door_z + (forward_len_d * ((f64)(f32)coss((u16)door_yaw) / BH_VE_TRIG_SCALE))));

    min_x = MIN(end_x, start_x);
    max_x = MAX(end_x, start_x);
    min_z = MIN(end_z, start_z);
    max_z = MAX(end_z, start_z);

    for (actor_idx = 0; actor_idx < BH_VE_ACTOR_COUNT; actor_idx++) {
        const BhVeActorSlot *actor = &actors[actor_idx];
        u8 actor_type = actor->type_id;

        if (((s32)actor_type >= BH_VE_ACTOR_MIN_TYPE) && (actor_type != BH_VE_ACTOR_SKIP_TYPE)) {
            s16 radius = actor_types[actor_type].radius_0C;

            if (((s32)actor->pos_x < (max_x + (s32)radius)) &&
                ((min_x - (s32)radius) < (s32)actor->pos_x) &&
                ((s32)actor->pos_z < (max_z + (s32)radius)) &&
                ((min_z - (s32)radius) < (s32)actor->pos_z) &&
                ((actor->flags_20 & BH_VE_ACTOR_FLAG_IGNORE) == 0U)) {
                WorldGrid_018((u8)actor_idx);
            }
        }
    }
}

/* Spawns a vehicle out of a special building/garage door, updates camera/FX, and triggers cutscene mode 3. */
void VehiclePhysics_131(s16 *entry_ptr) {
    void *entry_raw = entry_ptr;
    const BhVeSpecialEntry *entry = entry_raw;
    void *specials_raw = &gGameData_0374;
    const BhVeSpecialEntry *specials = specials_raw;
    void *vehicles_raw = &gBhState_0011;
    BhVeVehicleSlot *vehicles = vehicles_raw;
    BhVeVehicleSlot *veh = &vehicles[entry->veh_slot_05];
    void *veh_raw = veh;
    s16 *veh_words = veh_raw;
    void *vtypes_raw = &gArenaWork_0017;
    const BhVeVehicleType *vtypes = vtypes_raw;
    void *slot_flags_raw = &gArenaWork_0056;
    u8 *slot_flags = slot_flags_raw;
    s16 door_x;
    s16 door_y;
    s16 door_z;
    s16 door_yaw;
    u16 spawn_angle;
    s16 spawn_len;
    s16 cos_spawn;

    veh->type_id = entry->veh_type_04;
    AlienHarvesters_138((s16)entry->veh_slot_05);
    AlienHarvesters_099(veh_words);
    veh->flags_20 = (u16)(veh->flags_20 | BH_VE_VEH_FLAG_SPAWNED);

    VehiclePhysics_122(gBhState_0475, 0U, &door_x, &door_y, &door_z, &door_yaw);

    spawn_len = vtypes[veh->type_id].half_length_36;
    spawn_angle = (u16)(BH_VE_ANGLE_NEG_90 - door_yaw) & BH_VE_ANGLE_U16_MASK;

    AlienHarvesters_112(
        veh_words,
        (f32)(((f64)spawn_len * ((f64)(f32)coss(spawn_angle) / BH_VE_TRIG_SCALE)) + (f64)door_x)
    );
    AlienHarvesters_113(veh_words, (f32)door_y);
    AlienHarvesters_114(
        veh_words,
        (f32)(((f64)spawn_len * ((f64)(f32)sins(spawn_angle) / BH_VE_TRIG_SCALE)) + (f64)door_z)
    );

    veh->yaw_06 = (s16)(BH_VE_ANGLE_90 - door_yaw);

    AlienHarvesters_133(0, (s16)entry->veh_slot_05);
    AlienHarvesters_138(0);

    gBhConstFlt_0151 = BH_VE_CAM_TILT_DEFAULT;
    gBhConstFlt_0152 = BH_VE_CAM_PITCH_RESET;
    gArenaWork_0603 = BH_VE_INIT_WORK_VAL_603;
    gArenaWork_0633 = 1;
    gArenaWork_0604 = 0;
    gBhState_0038 &= BH_VE_DOOR_RING_CLEAR_MASK;
    slot_flags[entry->veh_slot_05] = 0U;

    cos_spawn = coss(spawn_angle);
    if (gBhState_0004 == BH_VE_ERA_3) {
        VehiclePhysics_104(
            (s32)((((f64)(f32)cos_spawn / BH_VE_TRIG_SCALE) * BH_VE_SPAWN_PROJ_ERA3) + (f64)door_x),
            (s32)((((f64)(f32)sins(spawn_angle) / BH_VE_TRIG_SCALE) * BH_VE_SPAWN_PROJ_ERA3) + (f64)door_z),
            BH_VE_SPAWN_FX_ERA3
        );
    } else {
        VehiclePhysics_104(
            (s32)((((f64)(f32)cos_spawn / BH_VE_TRIG_SCALE) * BH_VE_SPAWN_PROJ_DEFAULT) + (f64)door_x),
            (s32)((((f64)(f32)sins(spawn_angle) / BH_VE_TRIG_SCALE) * BH_VE_SPAWN_PROJ_DEFAULT) + (f64)door_z),
            BH_VE_SPAWN_FX_DEFAULT
        );
    }

    VehiclePhysics_130(gBhState_0475, 0, entry->veh_slot_05);

    if ((gBhState_0004 == BH_VE_ERA_1) && ((entry - specials) == BH_VE_ERA1_SPECIAL_SLOT_IDX)) {
        gArenaWork_0604 = 1;
        AlienHarvesters_112(
            veh_words,
            (f32)((f64)door_x - (((f64)(f32)coss(spawn_angle) / BH_VE_TRIG_SCALE) * BH_VE_SPAWN_BACKUP_ERA1))
        );
        AlienHarvesters_114(
            veh_words,
            (f32)((f64)door_z - (((f64)(f32)sins(spawn_angle) / BH_VE_TRIG_SCALE) * BH_VE_SPAWN_BACKUP_ERA1))
        );
    }

    BhVe_StartCutscene(NULL, BH_VE_CUTSCENE_MODE_3, 0);
}

/* Sets camera pitch/tilt constants for the vehicle spawn/door event state. */
void VehiclePhysics_132(void) {
    gBhConstFlt_0152 = BH_VE_CAM_PITCH_EVENT;
    gBhConstFlt_0151 = BH_VE_CAM_TILT_DEFAULT;
}
