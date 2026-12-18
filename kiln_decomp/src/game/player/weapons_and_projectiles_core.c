/* Building surface/bounds queries, destructible props, rotating fan hazards, sliding doors, and drawbridge rendering. */
#include "game_api.h"
#include "player/weapons_and_projectiles_core.h"

STATIC_ASSERT(sizeof(BhWaGfxCmd) == 8, "BhWaGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhWaVec3s) == 6, "BhWaVec3s must be 6 bytes");
STATIC_ASSERT(sizeof(BhWaBuildingEntry) == 0x18, "BhWaBuildingEntry must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhWaBuildingTypeEntry) == 0x20, "BhWaBuildingTypeEntry must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhWaHitboxIdSlot) == 0x30, "BhWaHitboxIdSlot must be 0x30 bytes");
STATIC_ASSERT(sizeof(BhWaHitboxKindSlot) == 0x30, "BhWaHitboxKindSlot must be 0x30 bytes");
STATIC_ASSERT(sizeof(BhWaWeaponEntry) == 0x18, "BhWaWeaponEntry must be 0x18 bytes");

/* Converts a 32-bit guest virtual address or integer handle into a generic pointer without plain casts. */
static void *WeaponsAnd_ResolveGuestAddr(u32 addr) {
    BhWaAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest/segment address without plain casts. */
static u32 WeaponsAnd_EncodeGuestAddr(const void *ptr) {
    BhWaAddrConv conv = { 0 };

    conv.addr = (uintptr_t)ptr;
    return (u32)conv.addr;
}

/* Appends an 8-byte F3DEX display list command to the global display list cursor. */
static void WeaponsAnd_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = WeaponsAnd_ResolveGuestAddr(gBhState_0023);
    BhWaGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhWaGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Emits a model matrix from gBhState_0024 and advances the matrix buffer cursor. */
static void WeaponsAnd_PushRenderMatrix(
    BhWaVec3s *pos,
    BhWaVec3s *rot,
    BhWaVec3s *scale,
    u32 mtx_cmd_word0
) {
    void *pos_raw = pos;
    s16 *pos_ptr = pos_raw;
    void *rot_raw = rot;
    void *scale_raw = scale;
    s16 *scale_ptr = scale_raw;
    void *mtx_raw = WeaponsAnd_ResolveGuestAddr((u32)gBhState_0024);
    s32 *mtx_ptr = mtx_raw;

    Render_Routine_003(pos_ptr, rot_raw, scale_ptr, mtx_ptr);
    WeaponsAnd_EmitGfxCmd(mtx_cmd_word0, (u32)gBhState_0024 & BH_WA_PHYS_ADDR_MASK);
    gBhState_0024 += BH_WA_MTX_SIZE_BYTES;
}

/* Invokes BhWorld_TestBitmaskPair with its real two-argument ABI. */
static s32 WeaponsAnd_TestWorldBitmask(s32 high_word, u32 bit_index) {
    BhWaFnBridge bridge;

    bridge.void_fn = BhWorld_TestBitmaskPair;
    return bridge.bitmask_test_fn(high_word, bit_index);
}

/* Registers a collision hitbox via WeaponsAnd_084's 13-argument signature. */
static s32 WeaponsAnd_RegisterHitbox(
    u8 kind,
    u16 hitbox_id,
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s32 vel_x,
    s32 vel_y,
    s32 vel_z,
    s16 half_x,
    s16 half_y,
    s16 half_z,
    void (*on_hit)(s16, s16),
    void (*on_tick)(s32, s16)
) {
    BhWaFnBridge bridge;

    bridge.void_fn = WeaponsAnd_084;
    return bridge.register_hitbox_fn(
        kind,
        hitbox_id,
        pos_x,
        pos_y,
        pos_z,
        vel_x,
        vel_y,
        vel_z,
        half_x,
        half_y,
        half_z,
        on_hit,
        on_tick
    );
}

/* Queries the building zone index and floor height at (pos_x, pos_z), falling back to terrain height. */
static s16 WeaponsAnd_QueryZoneHeightImpl(s16 pos_x, s16 pos_z, s16 *out_height) {
    s16 zone_idx = VehiclePhysics_174(
        (s8)(pos_x >> BH_WA_TILE_COORD_SHIFT),
        (s8)(pos_z >> BH_WA_TILE_COORD_SHIFT)
    );

    if (zone_idx == BH_WA_ZONE_NONE) {
        *out_height = (s16)(PlayerControl_012(pos_x, pos_z) >> BH_WA_TILE_COORD_SHIFT);
        return BH_WA_ZONE_NONE;
    }

    return VehiclePhysics_180(pos_x, pos_z, out_height, zone_idx);
}

/* Snaps (pos_x, pos_z) to the nearest building boundary edge if inside a zone footprint. */
static s16 WeaponsAnd_SnapToBuildingImpl(
    s16 pos_x,
    s16 pos_z,
    s16 *out_height,
    s16 *out_snap_x,
    s16 *out_snap_z
) {
    s32 zone_idx = WeaponsAnd_QueryZoneHeightImpl(pos_x, pos_z, out_height);
    void *buildings_raw = &gBhState_0015;
    const BhWaBuildingEntry *buildings = buildings_raw;
    const BhWaBuildingEntry *building;
    void *types_raw = &gArenaWork_0105;
    const BhWaBuildingTypeEntry *building_types = types_raw;
    const BhWaBuildingTypeEntry *btype;
    s16 min_x;
    s16 max_x;
    s16 min_z;
    s16 max_z;

    if (zone_idx == BH_WA_ZONE_NONE) {
        return BH_WA_ZONE_NONE;
    }

    building = &buildings[zone_idx];
    if (building->type_id == BH_WA_BUILDING_TYPE_GRID_ALIGN) {
        if ((building->flags & BH_WA_BUILDING_FLAG_ROTATED) != 0U) {
            *out_snap_x = pos_x;
            *out_snap_z = (s16)(pos_z & BH_WA_GRID_SNAP_MASK);
        } else {
            *out_snap_x = (s16)(pos_x & BH_WA_GRID_SNAP_MASK);
            *out_snap_z = pos_z;
        }
        return (s16)zone_idx;
    }

    btype = &building_types[building->type_id];
    if ((building->flags & BH_WA_BUILDING_FLAG_ROTATED) != 0U) {
        min_z = (s16)(building->pos_z - btype->half_extent_x);
        max_z = (s16)(building->pos_z + btype->half_extent_x);
        min_x = (s16)(building->pos_x - btype->half_extent_z);
        max_x = (s16)(building->pos_x + btype->half_extent_z);
    } else {
        min_z = (s16)(building->pos_z - btype->half_extent_z);
        max_z = (s16)(building->pos_z + btype->half_extent_z);
        min_x = (s16)(building->pos_x - btype->half_extent_x);
        max_x = (s16)(building->pos_x + btype->half_extent_x);
    }

    if ((pos_x >= min_x) && (pos_x <= max_x) && (pos_z >= min_z) && (pos_z <= max_z)) {
        s32 dist_min_x = ABS((s32)pos_x - (s32)min_x);
        s32 dist_max_x = ABS((s32)pos_x - (s32)max_x);
        s32 dist_min_z = ABS((s32)pos_z - (s32)min_z);
        s32 dist_max_z = ABS((s32)pos_z - (s32)max_z);
        s16 nearest_x = (dist_max_x < dist_min_x) ? max_x : min_x;
        s16 nearest_z = (dist_min_z < dist_max_z) ? min_z : max_z;

        if (ABS((s32)pos_x - (s32)nearest_x) < ABS((s32)pos_z - (s32)nearest_z)) {
            *out_snap_x = nearest_x;
            *out_snap_z = pos_z;
        } else {
            *out_snap_x = pos_x;
            *out_snap_z = nearest_z;
        }
        return (s16)zone_idx;
    }

    return BH_WA_ZONE_NONE;
}

u8 WeaponsAnd_001(s16 pos_x, s16 pos_z, s16 *out_height) {
    return (u8)WeaponsAnd_QueryZoneHeightImpl(pos_x, pos_z, out_height);
}

/* Matches 4-arg signature in bh_prototypes.h; binary callers pass (pos_x, pos_z, out_height, out_snap_x, out_snap_z). */
s16 WeaponsAnd_002(s16 pos_x, s16 pos_z, s16 *out_snap_x, s16 *out_snap_z) {
    s16 unused_height = 0;

    return WeaponsAnd_SnapToBuildingImpl(pos_x, pos_z, &unused_height, out_snap_x, out_snap_z);
}

void WeaponsAnd_003(s16 unused_p0, s16 hitbox_idx) {
    void *slots_raw = &gArenaWork_0742;
    const BhWaHitboxKindSlot *slots = slots_raw;

    (void)unused_p0;
    if (slots[hitbox_idx].kind_00 == BH_WA_HITBOX_KIND_6) {
        gArenaWork_0031 |= BH_WA_ARENA_FLAG_HIT_TRIGGER;
    }
}

void WeaponsAnd_004(s16 *building_ptr) {
    if (gBhState_0068 == BH_WA_GAME_STATE_PLAYING) {
        void *bld_raw = building_ptr;
        const BhWaBuildingEntry *building = bld_raw;

        DestructiblesAnd_052(
            (s16)(building->pos_x + gArenaWork_0669),
            (s16)(building->pos_y + gArenaWork_0670),
            (s16)(building->pos_z + gArenaWork_0671)
        );
    }
}

void WeaponsAnd_005(void *actor_ptr, s16 unused_hitbox_idx) {
    void *actor_raw = actor_ptr;
    const BhWaActorHitView *actor = actor_raw;

    (void)unused_hitbox_idx;
    if (actor->hit_flag != 0U) {
        gArenaWork_0694 = BH_WA_FAN_STATE_DECEL;
        World_ClearBitmaskPair(0, BH_WA_BITMASK_INDEX_13);
    }
}

void WeaponsAnd_006(s32 unused_p0, s16 unused_hitbox_idx) {
    (void)unused_p0;
    (void)unused_hitbox_idx;
    if (gArenaWork_0694 == BH_WA_FAN_STATE_SPINNING) {
        World_ClearBitmaskPair(0, BH_WA_BITMASK_INDEX_13);
        gArenaWork_0694 = BH_WA_FAN_STATE_FALLING;
    }
}

void WeaponsAnd_007(s16 *building_ptr) {
    void *bld_raw = building_ptr;
    const BhWaBuildingEntry *building = bld_raw;
    void *blds_raw = &gBhState_0015;
    const BhWaBuildingEntry *buildings = blds_raw;
    void *pos_raw = &gBhState_0020;
    BhWaVec3s *pos = pos_raw;
    void *rot_raw = &gBhState_0021;
    BhWaVec3s *rot = rot_raw;
    s32 blade_idx;

    WeaponsAnd_EmitGfxCmd(BH_WA_GFX_SET_GEOM_MODE, BH_WA_GEOM_LIGHTING);
    pos->x = (s16)(gArenaWork_0669 + gArenaWork_0695);
    pos->y = (s16)(gArenaWork_0670 + gArenaWork_0696);
    pos->z = (s16)(gArenaWork_0671 + gArenaWork_0697);
    rot->x = 0;
    rot->y = gArenaWork_0693;
    rot->z = 0;
    WeaponsAnd_PushRenderMatrix(pos, rot, NULL, BH_WA_GFX_MTX_MODEL_NOPUSH);
    WeaponsAnd_EmitGfxCmd(BH_WA_GFX_DL_CALL, (u32)gArenaWork_0668 & BH_WA_PHYS_ADDR_MASK);
    WeaponsAnd_EmitGfxCmd(
        BH_WA_GFX_MTX_MODEL_LOAD,
        WeaponsAnd_EncodeGuestAddr(&gBhConst_0179) & BH_WA_PHYS_ADDR_MASK
    );

    if (gBhState_0068 == BH_WA_GAME_STATE_PAUSED) {
        return;
    }

    if (gArenaWork_0694 < BH_WA_FAN_STATE_FALLING) {
        if ((gArenaWork_0694 == BH_WA_FAN_STATE_DECEL) && (gArenaWork_0691 > 0)) {
            gArenaWork_0691 = (s16)(gArenaWork_0691 - BH_WA_FAN_SPEED_DECAY);
        }
        gArenaWork_0693 = (s16)(gArenaWork_0693 + gArenaWork_0691);
    }

    gArenaWork_0718 = (u16)(gArenaWork_0693 + BH_WA_FAN_BLADE_PHASE_OFFSET);
    switch (gArenaWork_0694) {
    case BH_WA_FAN_STATE_STOPPED:
        break;
    case BH_WA_FAN_STATE_FALLING:
        gArenaWork_0692 = (s16)(gArenaWork_0692 + 1);
        gArenaWork_0696 = (s16)(gArenaWork_0696 - gArenaWork_0692);
        if (gArenaWork_0696 < BH_WA_FAN_MIN_Y_OFFSET) {
            gArenaWork_0694 = BH_WA_FAN_STATE_STOPPED;
            gArenaWork_0696 = BH_WA_FAN_MIN_Y_OFFSET;
        }
        break;
    default:
        break;
    }

    if (gArenaWork_0694 == BH_WA_FAN_STATE_SPINNING) {
        s32 building_idx = (s32)(building - buildings);
        BhWaHitCallbackConv hit_cb;

        hit_cb.actor_hit_fn = WeaponsAnd_005;
        for (blade_idx = BH_WA_FAN_BLADE_COUNT - 1; blade_idx >= 0; blade_idx--) {
            s16 sin_val = sins(gArenaWork_0718);
            s16 cos_val = coss(gArenaWork_0718);
            s16 blade_x = (s16)((building->pos_x + gArenaWork_0669) - BH_WA_FAN_BLADE_X_OFFSET);
            s16 blade_y = (s16)(s32)(
                (((f64)(f32)sin_val / BH_WA_TRIG_SCALE) * BH_WA_FAN_BLADE_RADIUS) +
                (f64)(building->pos_y + gArenaWork_0670 + BH_WA_FAN_BLADE_Y_OFFSET)
            );
            s16 blade_z = (s16)(s32)(
                (((f64)(f32)cos_val / BH_WA_TRIG_SCALE) * BH_WA_FAN_BLADE_RADIUS) +
                (f64)((building->pos_z + gArenaWork_0671) - BH_WA_FAN_BLADE_Z_OFFSET)
            );

            WeaponsAnd_RegisterHitbox(
                BH_WA_HITBOX_KIND_1,
                (u16)((building_idx * BH_WA_BUILDING_HITBOX_STRIDE) + blade_idx),
                blade_x,
                blade_y,
                blade_z,
                0,
                0,
                0,
                BH_WA_FAN_BLADE_HALF_X,
                BH_WA_FAN_BLADE_HALF_Y,
                BH_WA_FAN_BLADE_HALF_Z,
                hit_cb.hitbox_hit_fn,
                NULL
            );
            gArenaWork_0718 = (u16)(gArenaWork_0718 + BH_WA_FAN_BLADE_STEP_ANGLE);
        }

        WeaponsAnd_RegisterHitbox(
            BH_WA_HITBOX_KIND_1,
            (u16)((building_idx * BH_WA_BUILDING_HITBOX_STRIDE) + BH_WA_FAN_HUB_SLOT_OFFSET),
            (s16)(building->pos_x - BH_WA_FAN_HUB_X_OFFSET),
            (s16)(building->pos_y + gArenaWork_0670),
            (s16)(building->pos_z - BH_WA_FAN_HUB_Z_OFFSET),
            0,
            0,
            0,
            BH_WA_FAN_HUB_HALF_X,
            BH_WA_FAN_HUB_HALF_Y,
            BH_WA_FAN_HUB_HALF_Z,
            NULL,
            WeaponsAnd_006
        );
    }
}

void WeaponsAnd_008(s32 weapon_addr, s16 hitbox_idx) {
    void *entry_raw = WeaponsAnd_ResolveGuestAddr((u32)weapon_addr);
    const BhWaWeaponEntry *entry = entry_raw;
    void *table_raw = &gGameData_0348;
    const BhWaWeaponEntry *weapon_table = table_raw;
    void *box_ids_raw = &gArenaWork_0739;
    const BhWaHitboxIdSlot *box_ids = box_ids_raw;
    void *blds_raw = &gBhState_0015;
    BhWaBuildingEntry *buildings = blds_raw;
    s32 building_idx = (s32)box_ids[hitbox_idx].box_id >> 4;
    BhWaBuildingEntry *building = &buildings[building_idx];

    if ((s32)(entry - weapon_table) == BH_WA_WEAPON_ENTRY_HIT_INDEX) {
        if (building->state != BH_WA_CRATE_STATE_DESTROYED) {
            building->state = BH_WA_CRATE_STATE_TRIGGERED;
        }
        if (WeaponsAnd_TestWorldBitmask(0, BH_WA_BITMASK_INDEX_12) == 0) {
            void *player_raw = WeaponsAnd_ResolveGuestAddr(gBhState_0019);
            const BhWaPlayerPosView *player = player_raw;

            WaveAnd_058(
                NULL,
                BH_WA_CRATE_SFX_TRIGGER,
                player->pos_x,
                player->pos_y,
                player->pos_z,
                BH_WA_CRATE_SFX_PITCH
            );
        }
        World_ClearBitmaskPair(0, BH_WA_BITMASK_INDEX_12);
    }
}

void WeaponsAnd_009(s16 *building_ptr) {
    void *bld_raw = building_ptr;
    BhWaBuildingEntry *building = bld_raw;
    void *blds_raw = &gBhState_0015;
    const BhWaBuildingEntry *buildings = blds_raw;
    s16 zone_idx = VehiclePhysics_174(BH_WA_CRATE_PROBE_TILE_X, BH_WA_CRATE_PROBE_TILE_Z);

    if ((zone_idx >= 0) &&
        (building == &buildings[zone_idx]) &&
        (building->state != BH_WA_CRATE_STATE_DESTROYED)) {
        building->state = BH_WA_CRATE_STATE_TRIGGERED;
    }

    switch (building->state) {
    case BH_WA_CRATE_STATE_INTACT:
        WeaponsAnd_RegisterHitbox(
            BH_WA_HITBOX_KIND_D,
            (u16)((s32)(building - buildings) * BH_WA_BUILDING_HITBOX_STRIDE),
            (s16)(building->pos_x + gArenaWork_0669),
            (s16)((building->pos_y + gArenaWork_0670) - BH_WA_CRATE_HITBOX_Y_OFFSET),
            (s16)(building->pos_z + gArenaWork_0671),
            0,
            0,
            0,
            BH_WA_CRATE_HALF_X,
            BH_WA_CRATE_HALF_Y,
            BH_WA_CRATE_HALF_Z,
            NULL,
            WeaponsAnd_008
        );
        break;
    case BH_WA_CRATE_STATE_TRIGGERED:
        HudAnd_001(
            (s16)(building->pos_x + gArenaWork_0669),
            (s16)(building->pos_y + gArenaWork_0670),
            (s16)(building->pos_z + gArenaWork_0671),
            BH_WA_EXPLOSION_PARAM_4E,
            BH_WA_EXPLOSION_MASK_FFFF,
            BH_WA_EXPLOSION_COLOR_R,
            BH_WA_EXPLOSION_COLOR_G,
            BH_WA_EXPLOSION_COLOR_B
        );
        building->state = BH_WA_CRATE_STATE_DESTROYED;
        break;
    default:
        break;
    }
}

void WeaponsAnd_010(s16 unused_p0, s16 unused_p1) {
    (void)unused_p0;
    (void)unused_p1;
    gArenaWork_0698 = BH_WA_DOOR_KEEP_OPEN_TICKS;
}

/* Advances sliding door travel one step toward open or closed and plays movement/stop SFX. */
static s32 WeaponsAnd_StepDoorTravel(BhWaBuildingEntry *building, s32 opening) {
    void *sfx_key_raw = WeaponsAnd_ResolveGuestAddr(BH_WA_DOOR_SFX_KEY);
    s16 *sfx_key = sfx_key_raw;
    u8 limit = (opening != 0) ? BH_WA_DOOR_MAX_OPEN : 0U;
    s32 step = (opening != 0) ? BH_WA_DOOR_MOVE_STEP : -BH_WA_DOOR_MOVE_STEP;

    if (((opening != 0) && ((s32)building->state >= BH_WA_DOOR_MAX_OPEN)) ||
        ((opening == 0) && ((s32)building->state <= 0))) {
        return 0;
    }

    building->state = (u8)((s32)building->state + step);
    WaveAnd_058(
        sfx_key,
        BH_WA_DOOR_SFX_MOVE,
        building->pos_x,
        building->pos_y,
        building->pos_z,
        BH_WA_DOOR_SFX_PITCH
    );
    if (building->state == limit) {
        WaveAnd_058(
            NULL,
            BH_WA_DOOR_SFX_STOP,
            building->pos_x,
            building->pos_y,
            building->pos_z,
            BH_WA_DOOR_SFX_PITCH
        );
    }

    return (opening != 0) ? BH_WA_DOOR_VEL_OPEN : -BH_WA_DOOR_VEL_OPEN;
}

void WeaponsAnd_011(s16 *building_ptr) {
    void *bld_raw = building_ptr;
    BhWaBuildingEntry *building = bld_raw;
    void *blds_raw = &gBhState_0015;
    const BhWaBuildingEntry *buildings = blds_raw;
    void *pos_raw = &gBhState_0020;
    BhWaVec3s *pos = pos_raw;
    void *scale_raw = &gBhState_0022;
    BhWaVec3s *scale = scale_raw;
    s32 door_vel = 0;

    pos->x = (s16)(building->state + BH_WA_DOOR_HALF_GAP);
    pos->y = BH_WA_DOOR_RENDER_Y;
    pos->z = 0;
    WeaponsAnd_PushRenderMatrix(pos, NULL, NULL, BH_WA_GFX_MTX_MODEL_PUSH);
    WeaponsAnd_EmitGfxCmd(BH_WA_GFX_DL_CALL, (u32)gArenaWork_0668 & BH_WA_PHYS_ADDR_MASK);
    WeaponsAnd_EmitGfxCmd(BH_WA_GFX_POP_MTX, 0U);

    pos->x = (s16)(-BH_WA_DOOR_HALF_GAP - (s32)building->state);
    scale->x = -BH_WA_DOOR_SCALE_UNIT;
    scale->y = BH_WA_DOOR_SCALE_UNIT;
    scale->z = BH_WA_DOOR_SCALE_UNIT;
    WeaponsAnd_PushRenderMatrix(pos, NULL, scale, BH_WA_GFX_MTX_MODEL_NOPUSH);
    WeaponsAnd_EmitGfxCmd(BH_WA_GFX_SET_GEOM_MODE, BH_WA_GEOM_ZBUFFER);
    WeaponsAnd_EmitGfxCmd(BH_WA_GFX_CLR_GEOM_MODE, BH_WA_GEOM_CULL_BACK);
    WeaponsAnd_EmitGfxCmd(BH_WA_GFX_DL_CALL, (u32)gArenaWork_0668 & BH_WA_PHYS_ADDR_MASK);
    WeaponsAnd_EmitGfxCmd(BH_WA_GFX_SET_GEOM_MODE, BH_WA_GEOM_CULL_BACK);
    WeaponsAnd_EmitGfxCmd(BH_WA_GFX_CLR_GEOM_MODE, BH_WA_GEOM_ZBUFFER);

    if (gBhState_0068 != BH_WA_GAME_STATE_PLAYING) {
        return;
    }

    if (gArenaWork_0698 != 0) {
        gArenaWork_0698 = (s16)(gArenaWork_0698 - 1);
    }

    if (WeaponsAnd_TestWorldBitmask(0, BH_WA_BITMASK_INDEX_14) != 0) {
        void *player_raw = WeaponsAnd_ResolveGuestAddr(gBhState_0019);
        const BhWaPlayerPosView *player = player_raw;
        s32 player_near = 0;

        if (gArenaWork_0698 != 0) {
            player_near = 1;
        } else {
            s32 dx = AlienHarvesters_079((s32)player->pos_x - (s32)building->pos_x);
            s32 dz = AlienHarvesters_079((s32)player->pos_z - (s32)building->pos_z);

            if ((u32)(dz + dx) < BH_WA_DOOR_PROXIMITY_LIMIT) {
                player_near = 1;
            }
        }

        door_vel = WeaponsAnd_StepDoorTravel(building, player_near);
    }

    {
        s32 base_hitbox_id = (s32)(building - buildings) * BH_WA_BUILDING_HITBOX_STRIDE;
        s16 door_y = (s16)(building->pos_y + BH_WA_DOOR_HITBOX_Y_OFFSET);

        if ((building->flags & BH_WA_BUILDING_FLAG_ROTATED) != 0U) {
            WeaponsAnd_RegisterHitbox(
                BH_WA_HITBOX_KIND_1,
                (u16)(base_hitbox_id + 2),
                building->pos_x,
                door_y,
                (s16)(building->pos_z + building->state + BH_WA_DOOR_LEAF_OFFSET),
                0,
                0,
                door_vel,
                BH_WA_DOOR_HALF_THICK,
                BH_WA_DOOR_HALF_WIDTH,
                BH_WA_DOOR_HALF_HEIGHT,
                WeaponsAnd_010,
                WaveAnd_003
            );
            WeaponsAnd_RegisterHitbox(
                BH_WA_HITBOX_KIND_1,
                (u16)(base_hitbox_id + 1),
                building->pos_x,
                door_y,
                (s16)((building->pos_z - building->state) - BH_WA_DOOR_LEAF_OFFSET),
                0,
                0,
                -door_vel,
                BH_WA_DOOR_HALF_THICK,
                BH_WA_DOOR_HALF_WIDTH,
                BH_WA_DOOR_HALF_HEIGHT,
                WeaponsAnd_010,
                WaveAnd_003
            );
        } else {
            WeaponsAnd_RegisterHitbox(
                BH_WA_HITBOX_KIND_1,
                (u16)base_hitbox_id,
                (s16)(building->pos_x + building->state + BH_WA_DOOR_LEAF_OFFSET),
                door_y,
                building->pos_z,
                door_vel,
                0,
                0,
                BH_WA_DOOR_HALF_WIDTH,
                BH_WA_DOOR_HALF_THICK,
                BH_WA_DOOR_HALF_HEIGHT,
                WeaponsAnd_010,
                WaveAnd_003
            );
            WeaponsAnd_RegisterHitbox(
                BH_WA_HITBOX_KIND_1,
                (u16)(base_hitbox_id + 1),
                (s16)((building->pos_x - building->state) - BH_WA_DOOR_LEAF_OFFSET),
                door_y,
                building->pos_z,
                -door_vel,
                0,
                0,
                BH_WA_DOOR_HALF_WIDTH,
                BH_WA_DOOR_HALF_THICK,
                BH_WA_DOOR_HALF_HEIGHT,
                WeaponsAnd_010,
                WaveAnd_003
            );
        }
    }
}

void WeaponsAnd_012(void *building_ptr) {
    void *bld_raw = building_ptr;
    BhWaBuildingEntry *building = bld_raw;
    void *blds_raw = &gBhState_0015;
    const BhWaBuildingEntry *buildings = blds_raw;
    void *pos_raw = &gBhState_0020;
    BhWaVec3s *pos = pos_raw;
    void *rot_raw = &gBhState_0021;
    BhWaVec3s *rot = rot_raw;
    s32 bit_idx = ((s32)(building - buildings) - (s32)gArenaWork_0699) + BH_WA_BRIDGE_BITMASK_BASE;

    if (WeaponsAnd_TestWorldBitmask(bit_idx >> 31, (u32)(u8)bit_idx) != 0) {
        if ((s32)building->state < BH_WA_DRAWBRIDGE_MAX_OPEN) {
            building->state = (u8)(building->state + 1U);
        }
    } else if ((s32)building->state > 0) {
        building->state = (u8)(building->state - 1U);
    }

    pos->x = gArenaWork_0669;
    pos->y = gArenaWork_0670;
    pos->z = gArenaWork_0671;
    rot->x = 0;
    rot->y = 0;
    rot->z = (s16)((s32)building->state * BH_WA_DRAWBRIDGE_ANGLE_STEP);
    WeaponsAnd_PushRenderMatrix(pos, rot, NULL, BH_WA_GFX_MTX_MODEL_NOPUSH);
    WeaponsAnd_EmitGfxCmd(BH_WA_GFX_DL_CALL, WeaponsAnd_EncodeGuestAddr(gRspSegment_0136));
    WeaponsAnd_EmitGfxCmd(
        BH_WA_GFX_MTX_MODEL_LOAD,
        WeaponsAnd_EncodeGuestAddr(&gBhConst_0179) & BH_WA_PHYS_ADDR_MASK
    );
}
