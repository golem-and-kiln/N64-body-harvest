/* Building doorway transitions, interior table lookups, visibility culling bounds, and Greece zone level checks. */
#include "game_api.h"
#include "vehicles/vehicle_physics_and_turrets_control.h"

STATIC_ASSERT(sizeof(BhVehCtrlBuildingMeta) == 0x18, "BhVehCtrlBuildingMeta must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhVehCtrlInteriorEntry) == 0x08, "BhVehCtrlInteriorEntry must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhVehCtrlHitboxIdSlot) == 0x30, "BhVehCtrlHitboxIdSlot must be 0x30 bytes");
STATIC_ASSERT(sizeof(BhVehCtrlBuildingSlot) == 0x18, "BhVehCtrlBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhVehCtrlBuildingType) == 0x20, "BhVehCtrlBuildingType must be 0x20 bytes");

/* Converts a 32-bit guest virtual address to a host void pointer without pointer casts. */
static void *BhVehCtrl_AddrToPtr(u32 addr) {
    BhVehCtrlAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Invokes BhWorld_TestBitmaskPair using its real two-argument s32 return ABI. */
static s32 BhVehCtrl_TestBitmaskPair(s32 group_idx, s32 bit_idx) {
    BhVehCtrlBitmaskBridge bridge;

    bridge.void_fn = BhWorld_TestBitmaskPair;
    return bridge.test_fn(group_idx, bit_idx);
}

void VehiclePhysics_133(void) {
    s16 door_x;
    s16 door_y;
    s16 door_z;
    s16 door_yaw;
    s16 spawn_dist;
    u16 exit_yaw;
    void *door_raw = VehiclePhysics_120(gBhState_0474, gBhState_0477);
    const BhVehCtrlDoorLink *door_link = door_raw;
    void *meta_raw = &gGameData_0373;
    const BhVehCtrlBuildingMeta *meta_entries = meta_raw;
    void *player_raw = BhVehCtrl_AddrToPtr(gBhState_0019);
    BhVehCtrlPlayerView *player = player_raw;
    s16 *player_words = player_raw;
    f64 spawn_dist_f64;

    VehiclePhysics_122(gBhState_0475, gBhState_0478, &door_x, &door_y, &door_z, &door_yaw);
    VehiclePhysics_132();
    if (door_yaw == BH_VEH_CTRL_DOOR_YAW_INVALID) {
        Core_Routine_044("Yaw != -1", "src/buildings.c", BH_VEH_CTRL_ASSERT_LINE_DOOR_YAW);
    }

    spawn_dist = (s16)(meta_entries[door_link->building_type].exit_offset + BH_VEH_CTRL_EXIT_DIST_OFFSET);
    exit_yaw = (u16)(BH_VEH_CTRL_DOOR_EXIT_YAW_BASE - (s32)door_yaw);
    player->yaw = exit_yaw;
    player->move_yaw = exit_yaw;

    spawn_dist_f64 = (f64)spawn_dist;
    AlienHarvesters_112(
        player_words,
        (f32)((((f64)(f32)coss(player->move_yaw) / BH_VEH_CTRL_TRIG_SCALE) * spawn_dist_f64) + (f64)door_x)
    );
    AlienHarvesters_113(player_words, (f32)door_y);
    AlienHarvesters_114(
        player_words,
        (f32)((((f64)(f32)sins(player->move_yaw) / BH_VEH_CTRL_TRIG_SCALE) * spawn_dist_f64) + (f64)door_z)
    );

    if (gBhState_0476 == 0) {
        s16 *interior_entry = VehiclePhysics_129();

        if (interior_entry != NULL) {
            VehiclePhysics_131(interior_entry);
        }
    }
    gBhState_0481 = 1;
}

s32 VehiclePhysics_134(s16 building_idx) {
    void *tail_raw = &gGameData_0375;
    const BhVehCtrlInteriorEntry *entry = tail_raw;
    s32 i;

    for (i = BH_VEH_CTRL_INTERIOR_LAST_IDX; i >= 0; i--) {
        if (entry->building_idx == building_idx) {
            return 1;
        }
        entry--;
    }
    return 0;
}

void VehiclePhysics_135(void *actor_raw, s16 hitbox_idx, s32 trigger_mode) {
    const BhVehCtrlPlayerView *actor = actor_raw;
    void *hitbox_raw = &gArenaWork_0739;
    const BhVehCtrlHitboxIdSlot *hitbox_slots = hitbox_raw;
    void *buildings_raw = &gBhState_0015;
    const BhVehCtrlBuildingSlot *buildings = buildings_raw;
    s16 packed_door = hitbox_slots[hitbox_idx].box_id;
    s16 building_idx;
    const BhVehCtrlBuildingSlot *building;
    u32 mode_bits;
    s16 *interior_entry;
    s16 door_idx;

    if ((actor->type_id != 0U) || ((f64)gBhConstFlt_0152 != 0.0)) {
        return;
    }

    building_idx = (s16)(packed_door >> BH_VEH_CTRL_DOOR_STRIDE_SHIFT);
    building = &buildings[building_idx];
    mode_bits = building->flags_08 >> BH_VEH_CTRL_FLAGS_MODE_SHIFT;
    if (((mode_bits & BH_VEH_CTRL_FLAG_DISABLED_A) != 0U) ||
        ((mode_bits & BH_VEH_CTRL_FLAG_DISABLED_B) != 0U)) {
        return;
    }

    gBhState_0204 = (s32)building_idx;
    interior_entry = VehiclePhysics_129();
    gBhState_0204 = BH_VEH_CTRL_BUILDING_SENTINEL;
    door_idx = (s16)(packed_door & BH_VEH_CTRL_DOOR_IDX_MASK);

    if ((interior_entry == NULL) || (door_idx == 0)) {
        u32 key_id = (building->flags_08 << BH_VEH_CTRL_KEY_SHIFT_LEFT) >> BH_VEH_CTRL_KEY_SHIFT_RIGHT;

        if (BhVehCtrl_TestBitmaskPair(0, (s32)key_id) == 0) {
            if (gArenaWork_0715 == 0) {
                if ((gBhState_0004 != BH_VEH_CTRL_ERA_GREECE) ||
                    (key_id != BH_VEH_CTRL_GREECE_SPECIAL_KEY) ||
                    (BhVehCtrl_TestBitmaskPair(0, BH_VEH_CTRL_GREECE_ALT_BIT) == 0)) {
                    Comms_Routine_041(0);
                }
                gArenaWork_0715 = BH_VEH_CTRL_LOCK_MSG_COOLDOWN;
                /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
                osSyncPrintf("This building needs key %d\n", (s32)key_id);
            }
            return;
        }
    }

    gBhState_0204 = (s32)building_idx;
    gBhState_0476 = (s32)door_idx;
    gBhState_0395 = (s32)building->door_rooms_12[door_idx];
    if (gBhState_0395 == BH_VEH_CTRL_ROOM_ABORT) {
        return;
    }

    gBhState_0038 = (gBhState_0204 << BH_VEH_CTRL_DOOR_STRIDE_SHIFT) + gBhState_0476;
    if ((interior_entry != NULL) && (door_idx == 0)) {
        gArenaWork_0716 = 1;
    }

    if ((gBhState_0395 == BH_VEH_CTRL_ROOM_UNMAPPED) && (interior_entry == NULL)) {
        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
        osSyncPrintf("********** ERROR: Unmapped door **********\n");
        return;
    }

    if (trigger_mode != 0) {
        s32 has_access = (gBhState_0444 == 0);

        if (!has_access) {
            u32 key_id = (building->flags_08 << BH_VEH_CTRL_KEY_SHIFT_LEFT) >> BH_VEH_CTRL_KEY_SHIFT_RIGHT;

            has_access = (BhVehCtrl_TestBitmaskPair(0, (s32)key_id) != 0);
        }
        AlienHarvesters_019(has_access);
        return;
    }

    gBhState_0068 = BH_VEH_CTRL_GAME_STATE_BUILDING;
}

/* Matches s16 signature in bh_prototypes.h; binary hitbox callbacks pass (actor, hitbox_idx) in $a0/$a1. */
void VehiclePhysics_136(s16 hitbox_idx) {
    VehiclePhysics_135(BhVehCtrl_AddrToPtr(gBhState_0019), hitbox_idx, 0);
}

/* Matches s16 signature in bh_prototypes.h; binary hitbox callbacks pass (actor, hitbox_idx) in $a0/$a1. */
void VehiclePhysics_137(s16 hitbox_idx) {
    if ((gBhState_0025 & BH_VEH_CTRL_INTERACT_BTN_MASK) != 0U) {
        VehiclePhysics_135(BhVehCtrl_AddrToPtr(gBhState_0019), hitbox_idx, 1);
    }
}

void VehiclePhysics_138(s32 unused_0, s32 unused_1) {
    (void)unused_0;
    (void)unused_1;
}

s32 VehiclePhysics_139(s16 x0, s16 z0, s16 x1, s16 z1) {
    s32 dx_sq = AlienHarvesters_079((s32)x0 - (s32)x1);
    s32 dz_sq = AlienHarvesters_079((s32)z0 - (s32)z1);
    u32 dist_sq = (u32)(dx_sq + dz_sq);

    return (s32)sqrtf((f32)dist_sq);
}

void VehiclePhysics_140(s8 mode) {
    gArenaWork_0675 = mode;
}

s32 VehiclePhysics_141(s16 *building_words) {
    void *building_raw = building_words;
    const BhVehCtrlBuildingSlot *building = building_raw;
    void *types_raw = &gArenaWork_0105;
    const BhVehCtrlBuildingType *building_types = types_raw;
    const BhVehCtrlBuildingType *btype = &building_types[building->type_id];

    if ((btype->half_extent_x >= BH_VEH_CTRL_LARGE_EXTENT_MIN) ||
        (btype->half_extent_z >= BH_VEH_CTRL_LARGE_EXTENT_MIN)) {
        return 1;
    }
    return 0;
}

s32 VehiclePhysics_142(s16 *building_words, s16 cam_x) {
    void *building_raw = building_words;
    const BhVehCtrlBuildingSlot *building = building_raw;

    if (building == NULL) {
        return 0;
    }

    if (VehiclePhysics_141(building_words) != 0) {
        s32 min_x = (s32)cam_x - BH_VEH_CTRL_LARGE_X_BACK_MARGIN;
        s32 max_x = (s32)cam_x + BH_VEH_CTRL_LARGE_POS_FORWARD_SPAN;

        if (min_x < BH_VEH_CTRL_MIN_COORD_CLAMP) {
            min_x = BH_VEH_CTRL_MIN_COORD_CLAMP;
        }
        if (max_x > BH_VEH_CTRL_MAX_COORD_CLAMP) {
            max_x = BH_VEH_CTRL_MAX_COORD_CLAMP;
        }
        if (((s32)building->pos_x >= min_x) && ((s32)building->pos_x < max_x)) {
            return 1;
        }
        return 0;
    }

    if (((s32)building->pos_x >= (s32)cam_x) &&
        ((s32)building->pos_x < ((s32)cam_x + BH_VEH_CTRL_STD_X_FORWARD_SPAN))) {
        return 1;
    }
    return 0;
}

s32 VehiclePhysics_143(s16 *building_words, s16 cam_z) {
    void *building_raw = building_words;
    const BhVehCtrlBuildingSlot *building = building_raw;
    void *buildings_raw = &gBhState_0015;
    const BhVehCtrlBuildingSlot *buildings = buildings_raw;
    s32 max_z;

    if (building == NULL) {
        return 0;
    }

    if ((s32)(building - buildings) >= BH_VEH_CTRL_MAX_BUILDINGS) {
        return 0;
    }

    max_z = (s32)cam_z + BH_VEH_CTRL_LARGE_POS_FORWARD_SPAN;
    if (max_z > BH_VEH_CTRL_MAX_COORD_CLAMP) {
        max_z = BH_VEH_CTRL_MAX_COORD_CLAMP;
    }
    if ((s32)building->pos_z < max_z) {
        return 1;
    }
    return 0;
}

s16 VehiclePhysics_144(s16 tile_x, s16 tile_z) {
    if (gBhState_0004 != BH_VEH_CTRL_ERA_GREECE) {
        return BH_VEH_CTRL_ZONE_DEFAULT_LEVEL;
    }

    if (VehiclePhysics_139(tile_x, tile_z, BH_VEH_CTRL_ZONE_A_TILE_X, BH_VEH_CTRL_ZONE_A_TILE_Z) < BH_VEH_CTRL_ZONE_RADIUS) {
        if (BhVehCtrl_TestBitmaskPair(0, BH_VEH_CTRL_ZONE_A_BIT) != 0) {
            return BH_VEH_CTRL_ZONE_A_LEVEL;
        }
        return BH_VEH_CTRL_ZONE_DEFAULT_LEVEL;
    }

    if (VehiclePhysics_139(tile_x, tile_z, BH_VEH_CTRL_ZONE_B_TILE_X, BH_VEH_CTRL_ZONE_B_TILE_Z) < BH_VEH_CTRL_ZONE_RADIUS) {
        if (BhVehCtrl_TestBitmaskPair(0, BH_VEH_CTRL_ZONE_B_BIT) != 0) {
            return BH_VEH_CTRL_ZONE_B_LEVEL;
        }
        return BH_VEH_CTRL_ZONE_DEFAULT_LEVEL;
    }

    if (VehiclePhysics_139(tile_x, tile_z, BH_VEH_CTRL_ZONE_C_TILE_X, BH_VEH_CTRL_ZONE_C_TILE_Z) < BH_VEH_CTRL_ZONE_RADIUS) {
        if (BhVehCtrl_TestBitmaskPair(0, BH_VEH_CTRL_ZONE_C_BIT) != 0) {
            return BH_VEH_CTRL_ZONE_DEFAULT_LEVEL;
        }
        return BH_VEH_CTRL_ZONE_C_LEVEL;
    }

    return BH_VEH_CTRL_ZONE_DEFAULT_LEVEL;
}
