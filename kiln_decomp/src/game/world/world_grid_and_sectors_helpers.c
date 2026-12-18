/* Actor and articulated part pool allocation/teardown, ground placement, debris burst spawning, and falling prop slope setup. */
#include "game_api.h"
#include "world/world_grid_and_sectors_helpers.h"

STATIC_ASSERT(sizeof(BhGridPropVtx) == 0x10, "BhGridPropVtx must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhGridPropSlot) == 0x50, "BhGridPropSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhGridActorSlot) == 0x50, "BhGridActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhGridActorType) == 0x68, "BhGridActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhGridWaveEntry) == 0x14, "BhGridWaveEntry must be 0x14 bytes");
STATIC_ASSERT(sizeof(BhGridDebrisPack) == 2, "BhGridDebrisPack must be 2 bytes");
STATIC_ASSERT(sizeof(BhGridPartNode) == 0x10, "BhGridPartNode must be 0x10 bytes");

/* Converts a 32-bit guest virtual address into an opaque host pointer without pointer casts. */
static void *BhGrid_AddrToPtr(u32 addr) {
    BhGridAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Returns the base pointer to the 0x50-byte dynamic actor table at gBhState_0007. */
static BhGridActorSlot *BhGrid_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x68-byte actor archetype table at gArenaWork_0010. */
static const BhGridActorType *BhGrid_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Returns the base pointer to the 0x10-byte articulated part table at gArenaWork_0002. */
static BhGridPartNode *BhGrid_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Invokes WorldGrid_056 using its single-argument u8 ABI. */
static void BhGrid_UpdateActorGrid(u8 actor_idx) {
    void *fn_raw = WorldGrid_056;
    BhGridActorUpdateFn update_fn = fn_raw;

    update_fn(actor_idx);
}

/* Computes the terrain fall angle from a prop quad vertex along the given fall yaw. */
static s32 BhGrid_ProbeFallAngle(const BhGridPropVtx *vtx, u16 fall_yaw) {
    s16 cos_val = coss(fall_yaw);
    s16 sin_val = sins(fall_yaw);
    s16 probe_x = (s16)(s32)((((f64)(f32)cos_val / BH_GRID_TRIG_SCALE) * BH_GRID_PROBE_DIST_D) + (f64)vtx->x);
    s16 probe_z = (s16)(s32)((((f64)(f32)sin_val / BH_GRID_TRIG_SCALE) * BH_GRID_PROBE_DIST_D) + (f64)vtx->z);
    s32 ground_y = PlayerControl_012(probe_x, probe_z) >> BH_GRID_TERRAIN_Y_SHIFT;

    return BH_GRID_ANGLE_QUARTER_TURN - (s32)Core_Routine_035(BH_GRID_PROBE_DIST_F, (f32)(ground_y - (s32)vtx->y));
}

s32 WorldGrid_013(s32 *prop_words, u16 fall_yaw) {
    void *pool_raw = &gArenaWork_0851;
    const BhGridPropSlot *prop_pool = pool_raw;
    void *prop_raw = prop_words;
    const BhGridPropSlot *prop = prop_raw;
    s32 angle_a = BhGrid_ProbeFallAngle(&prop->vtx[1], fall_yaw);
    s32 angle_b = BhGrid_ProbeFallAngle(&prop->vtx[3], fall_yaw);
    s32 fall_angle = MIN(angle_a, angle_b);

    GameLoop_083((s32)(prop - prop_pool), (s32)fall_yaw, fall_angle, BH_GRID_PROP_ANIM_FALL_KIND);
    WorldGrid_006(prop_words);
    return 1;
}

s32 WorldGrid_014(s16 *unused_a, s16 unused_b) {
    (void)unused_a;
    (void)unused_b;
    return 0;
}

void WorldGrid_015(s32 actor_idx) {
    BhGridActorSlot *actors = BhGrid_GetActors();
    BhGridActorSlot *actor = &actors[(u32)actor_idx & BH_GRID_ACTOR_POOL_LIMIT];
    BhGridActorSlot *linked = &actors[actor->linked_idx_25];

    linked->slot_08 = 0;
    linked->root_part_idx = 0;
    linked->move_yaw = 0;
    linked->pitch_10 = 0;
    linked->speed_fixed = 0;
    linked->slot_14 = 0;
    linked->type_id = 0U;
    linked->health = BH_GRID_LINKED_DEFAULT_HEALTH;
    linked->era_zone_1B = BH_GRID_ZONE_NONE;
    linked->slot_1E = BH_GRID_SLOT_NONE;
}

u8 WorldGrid_016(u8 actor_type) {
    BhGridActorSlot *actors = BhGrid_GetActors();
    const BhGridActorType *actor_types = BhGrid_GetActorTypes();
    void *free_raw = &gArenaWork_0219;
    u8 *free_stack = free_raw;
    void *tmpl_raw = &gGameData_0044;
    const BhGridActorSlot *actor_tmpl = tmpl_raw;
    u32 active_count = gArenaWork_0229;
    u8 slot_idx;
    BhGridActorSlot *actor;
    const BhGridActorType *type_info;
    u32 type_flags;

    if ((active_count == BH_GRID_ACTOR_POOL_LIMIT) ||
        ((active_count >= BH_GRID_ACTOR_PAIR_RESERVE) &&
         ((actor_type == BH_GRID_ACTOR_TYPE_PAIR_A) || (actor_type == BH_GRID_ACTOR_TYPE_PAIR_B)))) {
        return BH_GRID_ACTOR_INVALID;
    }

    if ((gBhState_0004 == BH_GRID_ERA_COMET) && (actor_type == BH_GRID_ACTOR_TYPE_SPAWN_20)) {
        CameraAnd_061(-1);
        active_count = gArenaWork_0229;
    }

    slot_idx = free_stack[active_count];
    actor = &actors[slot_idx];
    if ((actor->flags_20 & BH_GRID_ACTOR_FLAG_SPAWN_PAIR_MASK) != 0U) {
        u8 swap_idx;

        if (active_count == BH_GRID_ACTOR_PAIR_RESERVE) {
            return BH_GRID_ACTOR_INVALID;
        }
        swap_idx = free_stack[active_count + 1U];
        free_stack[active_count + 1U] = slot_idx;
        slot_idx = swap_idx;
        actor = &actors[slot_idx];
    }

    *actor = *actor_tmpl;

    type_info = &actor_types[actor_type];
    type_flags = type_info->flags_54;
    actor->type_id = actor_type;
    actor->health = (s16)type_info->initial_health_3A;

    if ((type_flags & BH_GRID_TYPE_FLAG_INIT_FLAG_A) != 0U) {
        actor->flags_20 |= BH_GRID_ACTOR_FLAG_TYPE_BIT_27 | BH_GRID_ACTOR_FLAG_TYPE_BIT_8;
    }
    if ((type_flags & BH_GRID_TYPE_FLAG_INIT_FLAG_B) != 0U) {
        actor->flags_20 |= BH_GRID_ACTOR_FLAG_TYPE_BIT_18;
    }
    if ((type_flags & BH_GRID_TYPE_FLAG_INIT_FLAG_C) != 0U) {
        actor->flags_20 |= BH_GRID_ACTOR_FLAG_TYPE_BIT_22;
    }

    gArenaWork_0229 = active_count + 1U;

    if ((actor_type == BH_GRID_ACTOR_TYPE_PAIR_A) || (actor_type == BH_GRID_ACTOR_TYPE_PAIR_B)) {
        actor->linked_idx_25 = WorldGrid_016(0U);
        WorldGrid_015((s32)slot_idx);
    }

    if ((gBhState_0004 == BH_GRID_ERA_SPACE_STATION) &&
        ((actor_type == BH_GRID_ACTOR_TYPE_ERA3_B) || (actor_type == BH_GRID_ACTOR_TYPE_ERA3_A))) {
        gGameData_0004 = (u8)(gGameData_0004 + 1U);
    }

    return slot_idx;
}

void WorldGrid_017(s32 actor_idx, u8 debris_group) {
    BhGridActorSlot *actors = BhGrid_GetActors();
    void *packs_raw = &gGameData_0043;
    const BhGridDebrisPack *debris_packs = packs_raw;
    void *parts_raw = &gGameData_0042;
    const u8 *debris_part_ids = parts_raw;
    s32 group = (s32)debris_group;
    s16 nibble_idx;

    if ((group == 0) || (group >= BH_GRID_DEBRIS_GROUP_MAX)) {
        return;
    }

    for (nibble_idx = 0; nibble_idx < BH_GRID_DEBRIS_NIBBLE_COUNT; nibble_idx++) {
        s16 debris_id = 0;

        switch ((BhGridDebrisNibbleSlot)nibble_idx) {
        case BH_GRID_DEBRIS_NIBBLE_0:
            debris_id = (s16)(debris_packs[group].pair_0 >> BH_GRID_DEBRIS_NIBBLE_SHIFT);
            break;
        case BH_GRID_DEBRIS_NIBBLE_1:
            debris_id = (s16)((u32)debris_packs[group].pair_0 & BH_GRID_DEBRIS_NIBBLE_MASK);
            break;
        case BH_GRID_DEBRIS_NIBBLE_2:
            debris_id = (s16)(debris_packs[group].pair_1 >> BH_GRID_DEBRIS_NIBBLE_SHIFT);
            break;
        case BH_GRID_DEBRIS_NIBBLE_3:
            debris_id = (s16)((u32)debris_packs[group].pair_1 & BH_GRID_DEBRIS_NIBBLE_MASK);
            break;
        }

        if (debris_id != 0) {
            const BhGridActorSlot *actor = &actors[actor_idx];

            SceneAnd_074(actor->pos_x, actor->pos_y, actor->pos_z, (s32)debris_part_ids[debris_id]);
        }
    }
}

void WorldGrid_018(u8 actor_idx) {
    BhGridActorSlot *actors = BhGrid_GetActors();
    const BhGridActorType *actor_types = BhGrid_GetActorTypes();
    void *waves_raw = &gArenaWork_0096;
    BhGridWaveEntry *waves = waves_raw;
    void *free_raw = &gArenaWork_0219;
    u8 *free_stack = free_raw;
    BhGridActorSlot *actor = &actors[actor_idx];
    u8 type_id = actor->type_id;
    u32 flags;

    if (actor_idx == BH_GRID_ACTOR_INVALID) {
        return;
    }

    if (type_id == BH_GRID_ACTOR_TYPE_PLAYER) {
        VehiclePhysics_164(actor_idx);
        if ((actor->subtype_24 >= BH_GRID_SUBTYPE_RANGE_LO) &&
            (actor->subtype_24 < BH_GRID_SUBTYPE_RANGE_HI)) {
            gBhState_0435 -= 1;
        }
    }

    if ((type_id >= BH_GRID_ACTOR_TYPE_MIN_WAVE) &&
        (type_id != BH_GRID_ACTOR_TYPE_SPECIAL_20) &&
        ((actor->flags_20 & BH_GRID_ACTOR_FLAG_DEBRIS_ON_FREE) == 0U)) {
        u8 wave_idx = actor->wave_idx_3E;

        if (wave_idx != BH_GRID_WAVE_NONE) {
            waves[wave_idx].remaining_10 = (u8)(waves[wave_idx].remaining_10 - 1U);
            if ((waves[wave_idx].remaining_10 == 0U) && (gBhState_0039 != BH_GRID_GAME_SUBSTATE_PAUSE)) {
                TerrainCollision_065((s32)wave_idx);
            }
        }
    }

    flags = actor->flags_20;
    if ((flags & BH_GRID_ACTOR_FLAG_WALKER_ACTIVE) != 0U) {
        if (actor->health > 0) {
            AlienHarvesters_059((s8)(flags & BH_GRID_ACTOR_FLAG_HARVESTER_ID_MASK));
        } else {
            osSyncPrintf("explode walker\n");
            AlienHarvesters_052((s8)(actor->flags_20 & BH_GRID_ACTOR_FLAG_HARVESTER_ID_MASK));
        }
        flags = actor->flags_20 & ~BH_GRID_ACTOR_FLAG_WALKER_ACTIVE;
        actor->flags_20 = flags;
    }

    if (((flags & BH_GRID_ACTOR_FLAG_DEBRIS_ON_FREE) != 0U) &&
        ((flags & BH_GRID_ACTOR_FLAG_NO_DEBRIS) == 0U)) {
        WorldGrid_017((s32)actor_idx, actor_types[type_id].debris_group_60);
    }

    actor->type_id = 0U;
    gArenaWork_0229 -= 1U;
    free_stack[gArenaWork_0229] = actor_idx;

    if ((type_id == BH_GRID_ACTOR_TYPE_PAIR_A) || (type_id == BH_GRID_ACTOR_TYPE_PAIR_B)) {
        WorldGrid_018(actor->linked_idx_25);
    }

    if ((gBhState_0004 == BH_GRID_ERA_SPACE_STATION) &&
        ((type_id == BH_GRID_ACTOR_TYPE_ERA3_B) || (type_id == BH_GRID_ACTOR_TYPE_ERA3_A))) {
        gGameData_0004 = (u8)(gGameData_0004 - 1U);
    }
}

s8 WorldGrid_019(void *src_part_raw) {
    BhGridPartNode *parts = BhGrid_GetParts();
    void *free_raw = &gArenaWork_0228;
    const s8 *free_parts = free_raw;
    BhGridPartNode *src_nodes = src_part_raw;
    s8 part_idx;
    BhGridPartNode *dst;

    if (gArenaWork_0231 == BH_GRID_PART_POOL_CAPACITY) {
        gArenaWork_0217 = 1;
        return BH_GRID_PART_NONE;
    }

    part_idx = free_parts[gArenaWork_0231];
    dst = &parts[part_idx];
    gArenaWork_0231 += 1;

    dst->anim_active_0E = 0;
    bcopy(src_part_raw, dst, sizeof(BhGridPartNode));

    if (src_nodes[0].child_idx != BH_GRID_PART_NONE) {
        void *next_child = &src_nodes[1];

        dst->child_idx = WorldGrid_019(next_child);
    }

    if (src_nodes[0].sibling_idx != BH_GRID_PART_NONE) {
        void *next_sibling = &src_nodes[dst->sibling_idx];

        dst->sibling_idx = WorldGrid_019(next_sibling);
    }

    return part_idx;
}

s32 WorldGrid_020(u8 actor_idx) {
    BhGridActorSlot *actors = BhGrid_GetActors();
    const BhGridActorType *actor_types = BhGrid_GetActorTypes();
    BhGridPartNode *parts = BhGrid_GetParts();
    void *free_raw = &gArenaWork_0228;
    const s8 *free_parts = free_raw;
    BhGridActorSlot *actor = &actors[actor_idx];
    u8 type_id = actor->type_id;
    s8 root_part_idx;
    BhGridPartNode *root_part;
    u32 tree_addr;

    gArenaWork_0217 = 0;
    if (gArenaWork_0231 == BH_GRID_PART_POOL_CAPACITY) {
        actor->root_part_idx = BH_GRID_PART_NONE;
        osSyncPrintf("No mode active components\n");
        return 0;
    }

    root_part_idx = free_parts[gArenaWork_0231];
    root_part = &parts[root_part_idx];
    gArenaWork_0231 += 1;

    root_part->pos_x = 0;
    root_part->pos_y = 0;
    root_part->pos_z = 0;
    root_part->rot_x = 0;
    root_part->rot_y = 0;
    root_part->rot_z = 0;
    root_part->sibling_idx = BH_GRID_PART_NONE;
    root_part->anim_active_0E = 0;

    tree_addr = actor_types[type_id].part_tree_addr_44;
    if (tree_addr != 0U) {
        root_part->child_idx = WorldGrid_019(BhGrid_AddrToPtr(tree_addr));
    } else {
        root_part->child_idx = BH_GRID_PART_NONE;
    }

    if (gArenaWork_0217 != 0) {
        actor->root_part_idx = BH_GRID_PART_NONE;
        WorldGrid_021(root_part_idx);
        return 0;
    }

    actor->root_part_idx = (s16)root_part_idx;
    return 1;
}

void WorldGrid_021(s8 part_idx) {
    BhGridPartNode *parts = BhGrid_GetParts();
    void *free_raw = &gArenaWork_0228;
    s8 *free_parts = free_raw;
    s8 cur_idx = part_idx;

    while (cur_idx != BH_GRID_PART_NONE) {
        BhGridPartNode *part = &parts[cur_idx];
        s8 child_idx = part->child_idx;
        s32 free_top;

        if (child_idx != BH_GRID_PART_NONE) {
            WorldGrid_021(child_idx);
        }

        free_top = gArenaWork_0231 - 1;
        free_parts[free_top] = cur_idx;
        cur_idx = part->sibling_idx;
        gArenaWork_0231 = free_top;
    }
}

s32 *WorldGrid_022(u8 actor_idx) {
    BhGridActorSlot *actors = BhGrid_GetActors();
    BhGridActorSlot *actor = &actors[actor_idx];

    if (actor->type_id == BH_GRID_ACTOR_TYPE_PLAYER) {
        u8 subtype;

        if ((actor->flags_20 & BH_GRID_ACTOR_FLAG_LOCKED_1000) == 0U) {
            subtype = actor->subtype_24;
            if (subtype == BH_GRID_SUBTYPE_ALT_A) {
                actor->timer_48 = BH_GRID_TIMER_PRESET_LONG;
            } else if ((subtype == BH_GRID_SUBTYPE_ALT_B) || (subtype == BH_GRID_SUBTYPE_ALT_C)) {
                actor->timer_48 = 0;
            } else {
                actor->timer_48 = BH_GRID_TIMER_PRESET_DEFAULT;
            }
        }

        subtype = actor->subtype_24;
        if ((subtype == BH_GRID_SUBTYPE_1) || (subtype == BH_GRID_SUBTYPE_ALT_D)) {
            gBhState_0436 += 1;
            return &gBhState_0436;
        }
    }

    return NULL;
}

s32 WorldGrid_023(s32 actor_idx) {
    BhGridActorSlot *actors = BhGrid_GetActors();
    const BhGridActorType *actor_types = BhGrid_GetActorTypes();
    BhGridActorSlot *actor = &actors[actor_idx];
    u8 type_id = actor->type_id;

    if (((type_id == BH_GRID_ACTOR_TYPE_WALKER_D) && (actor->timer_48 > 0)) ||
        ((type_id == BH_GRID_ACTOR_TYPE_NPC_12) && (actor->subtype_24 == BH_GRID_SUBTYPE_NPC_SKIP_Y))) {
        return 0;
    }

    if ((actor->flags_20 & BH_GRID_ACTOR_FLAG_SKIP_GROUND) == 0U) {
        const BhGridActorType *type_info = &actor_types[type_id];
        u32 type_flags = type_info->flags_54;
        s16 ground_y = (s16)(PlayerControl_012(actor->pos_x, actor->pos_z) >> BH_GRID_TERRAIN_Y_SHIFT);
        s16 surface_y = 0;
        u8 surface_type;
        s16 target_y;

        if ((type_flags & (BH_GRID_TYPE_FLAG_SURFACE_SNAP | BH_GRID_TYPE_FLAG_GROUND_CLAMP)) != 0U) {
            VehiclePhysics_179(1);
        }

        surface_type = WeaponsAnd_001(actor->pos_x, actor->pos_z, &surface_y);
        type_flags = type_info->flags_54;

        if ((type_flags & (BH_GRID_TYPE_FLAG_SURFACE_SNAP | BH_GRID_TYPE_FLAG_GROUND_CLAMP)) != 0U) {
            VehiclePhysics_179(0);
        }

        if (((type_flags & BH_GRID_TYPE_FLAG_SURFACE_SNAP) != 0U) &&
            (surface_type != BH_GRID_SURFACE_NONE) &&
            (actor->pos_y >= surface_y)) {
            ground_y = surface_y;
        }

        if (((type_flags & (BH_GRID_TYPE_FLAG_WATER_CLAMP | BH_GRID_TYPE_FLAG_GROUND_CLAMP)) != 0U) &&
            ((gBhState_0004 != BH_GRID_ERA_JAVA) || (type_id != BH_GRID_ACTOR_TYPE_ERA4_EXEMPT)) &&
            (ground_y < gArenaWork_0009)) {
            ground_y = (s16)gArenaWork_0009;
        }

        target_y = (s16)(ground_y + type_info->ground_offset_58);
        if ((((type_flags & BH_GRID_TYPE_FLAG_NO_RAISE_Y) == 0U) && (actor->pos_y < target_y)) ||
            ((type_flags & (BH_GRID_TYPE_FLAG_SNAP_LOCK | BH_GRID_TYPE_FLAG_NO_RAISE_Y | BH_GRID_TYPE_FLAG_GROUND_CLAMP)) == 0U)) {
            actor->pos_y = target_y;
        }

        if ((surface_type != BH_GRID_SURFACE_NONE) &&
            ((type_flags & BH_GRID_TYPE_FLAG_SURFACE_DROP) != 0U) &&
            ((actor->pos_y < (s16)(surface_y - BH_GRID_SURFACE_DROP_MARGIN)) ||
             ((type_flags & (BH_GRID_TYPE_FLAG_SURFACE_SNAP | BH_GRID_TYPE_FLAG_GROUND_CLAMP)) == 0U)) &&
            ((gBhState_0004 != BH_GRID_ERA_SPACE_STATION) ||
             ((type_id != BH_GRID_ACTOR_TYPE_ERA3_B) && (type_id != BH_GRID_ACTOR_TYPE_ERA3_A)))) {
            return 1;
        }
    }

    actor->pitch_10 = 0;
    return 0;
}

s32 WorldGrid_024(u8 actor_idx) {
    BhGridActorSlot *actors = BhGrid_GetActors();
    const BhGridActorType *actor_types = BhGrid_GetActorTypes();
    void *active_raw = &gArenaWork_0223;
    u8 *active_actors = active_raw;
    BhGridActorSlot *actor = &actors[actor_idx];
    u8 type_id = actor->type_id;
    s8 harvester_slot;
    u32 insert_idx;

    WorldGrid_023((s32)actor_idx);
    BhGrid_UpdateActorGrid(actor_idx);

    harvester_slot = actor_types[type_id].harvester_slot_50;
    if (harvester_slot != BH_GRID_HARVESTER_NONE) {
        s8 slot_bits = AlienHarvesters_061((s32)actor_idx, (u8)harvester_slot);
        u32 masked_flags = actor->flags_20 & ~BH_GRID_ACTOR_FLAG_HARVESTER_ID_MASK;

        actor->flags_20 = masked_flags | ((u32)(s32)slot_bits | BH_GRID_ACTOR_FLAG_WALKER_ACTIVE);
    }

    WorldGrid_020(actor_idx);
    WorldGrid_022(actor_idx);

    actor->flags_20 = (actor->flags_20 | BH_GRID_ACTOR_FLAG_SPAWN_PAIR_MASK) & ~BH_GRID_ACTOR_FLAG_SPAWN_BIT_9;
    insert_idx = gArenaWork_0230;
    active_actors[insert_idx] = actor_idx;
    gArenaWork_0230 = insert_idx + 1U;

    return (s32)insert_idx;
}
