/* Interior prop interactions, switch triggers, swept-circle tile/prop collision, and angular/AABB visibility checks. */
#include "game_api.h"
#include "cutscene/actor_choreography_ops.h"

STATIC_ASSERT(sizeof(BhCsProp) == 0x30, "BhCsProp must be 0x30 bytes");
STATIC_ASSERT(offsetof(BhCsProp, switch_spec) == 0x2C, "BhCsProp.switch_spec must be at 0x2C");
STATIC_ASSERT(sizeof(BhCsPropType) == 0x48, "BhCsPropType must be 0x48 bytes");
STATIC_ASSERT(offsetof(BhCsPropType, flags) == 0x40, "BhCsPropType.flags must be at 0x40");
STATIC_ASSERT(offsetof(ActorChoreographyOpsBhCsActorState, position) == 0x4C, "BhCsActorState.position must be at 0x4C");
STATIC_ASSERT(sizeof(BhCsCollisionHit) == 0x20, "BhCsCollisionHit must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhCsSwitchClearEntry) == 4, "BhCsSwitchClearEntry must be 4 bytes");

/* Converts a 32-bit guest virtual address stored in a global into a pointer. */
static void *Cs_AddrToPtr(u32 addr) {
    BhCsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Tests a world bitmask flag via BhWorld_TestBitmaskPair's two-argument ABI. */
static s32 Cs_TestBitmaskPair(s32 high_word, s32 bit_index) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhCsBitmaskTestFn test_fn = fn_raw;

    return test_fn(high_word, bit_index);
}

/* Records a prop collision contact into the collision result and global state. */
static void Cs_RecordPropHit(BhCsCollisionHit *hit, u8 prop_idx, u8 prop_type, u8 side) {
    gCsData_0165 = 0;
    gCsData_0164 = 1;
    hit->hit_tile = 0;
    hit->hit_prop = 1;
    gCsData_0167 = prop_idx;
    hit->hit_side = side;
    hit->prop_type = prop_type;
    gCsData_0166 = side;
}

void Cs_Task_081(void) {
    void *props_raw = &gCsData_0169;
    BhCsProp *props = props_raw;
    void *types_raw = Cs_AddrToPtr(gCsData_0121);
    const BhCsPropType *prop_types = types_raw;
    BhCsProp *prop;
    s32 bit_index;
    s32 prop_type_id;

    osSyncPrintf("Get Contents\n");
    if (gCsData_0116 & BH_CS_FLAG_0400) {
        gCsData_0116 &= ~BH_CS_FLAG_0400;
        return;
    }

    if (Comms_Routine_003() != 0) {
        osSyncPrintf("Going Into Cutscene\n");
        gCsData_0116 |= BH_CS_FLAG_0100;
        gCsData_0120 = 1;
    }

    prop = &props[gCsData_0148];
    bit_index = (s32)(prop->bitmask_ref & 0x3FU);
    prop_type_id = (s32)prop->type_id;

    if (Cs_TestBitmaskPair(0, bit_index) != 0) {
        s32 flags = gCsData_0116;

        if (!(flags & BH_CS_FLAG_10000)) {
            /* Area 5 special prop 0x1F enters state 6 and starts the dual-spawn sequence. */
            if ((gBhState_0004 == BH_CS_AREA_5) && (prop_type_id == (s32)BH_CS_PROP_TYPE_1F) &&
                (gCsData_0149 == 1U)) {
                flags |= BH_CS_FLAG_8000;
                gCsData_0119 = 6;
                gCsData_0116 = flags;
                flags |= BH_CS_FLAG_10000;
                gCsData_0116 = flags;
                flags &= ~BH_CS_FLAG_0004;
                gCsData_0116 = flags;
            }
        } else {
            s32 base_x = (s32)prop->pos_x - BH_CS_WORLD_ORIGIN_OFFSET;
            s16 base_z = (s16)((s32)prop->pos_z - BH_CS_WORLD_ORIGIN_OFFSET);
            s16 spawn_y = (s16)((s32)(prop->offset_y + (f32)prop->pos_y) + 0x3C);

            (void)Cs_Task_201((s16)(base_x + 0x14), spawn_y, base_z, 0xA, 0, 0, 2U);
            (void)Cs_Task_201((s16)(base_x - 0x14), spawn_y, base_z, -0xA, 0, 0, 2U);
            flags = gCsData_0116 & ~BH_CS_FLAG_10000;
            gCsData_0116 = flags;
        }

        if (prop_types[prop_type_id].flags & BH_CS_PROP_TYPE_FLAG_TOGGLE) {
            if (!(prop->state_flags & BH_CS_PROP_STATE_OPEN)) {
                prop->state_flags = (u8)(prop->state_flags | BH_CS_PROP_STATE_OPEN | BH_CS_PROP_STATE_CHANGED);
            }
        } else {
            prop->state_flags = (u8)((prop->state_flags ^ BH_CS_PROP_STATE_OPEN) | BH_CS_PROP_STATE_CHANGED);
        }

        gCsData_0116 = flags | BH_CS_FLAG_0020;
        return;
    }

    if (prop_type_id != (s32)BH_CS_PROP_TYPE_1F) {
        Audio_Routine_055(NULL, BH_CS_SFX_LOCKED_PROP, 0.0f, 0, 0.4f);
    }
}

void Cs_Task_082(s32 prop_idx) {
    void *props_raw = &gCsData_0169;
    const BhCsProp *props = props_raw;

    if ((props[gCsData_0148].type_id == BH_CS_PROP_TYPE_1F) && !(gCsData_0116 & BH_CS_FLAG_10000)) {
        const BhCsProp *prop = &props[prop_idx];

        gCsData_0116 |= BH_CS_FLAG_0008;
        gCsData_0128 = 1;
        Cs_Task_119((u16)prop->pos_x, (u16)prop->pos_z, (s16)prop->facing);
        Cs_Task_143();
        Comms_Routine_027((u16)Comms_Routine_004(gCsData_0150));
        return;
    }

    Cs_Task_081();
}

void Cs_Task_083(s32 prop_idx) {
    void *props_raw = &gCsData_0169;
    const BhCsProp *props = props_raw;
    const BhCsProp *prop = &props[prop_idx];
    void *target_raw = &gCsData_0157;
    Vec3f *target_pos = target_raw;
    void *step_raw = &gCsData_0154;
    Vec3f *step_vel = step_raw;
    void *actor_raw = &gCsData_0193;
    const ActorChoreographyOpsBhCsActorState *actor = actor_raw;
    s16 pos_x = prop->pos_x;
    s16 pos_y = prop->pos_y;
    s16 pos_z = prop->pos_z;

    target_pos->x = (f32)(pos_x - BH_CS_WORLD_ORIGIN_OFFSET);
    target_pos->y = (f32)pos_y;
    target_pos->z = (f32)(pos_z - BH_CS_WORLD_ORIGIN_OFFSET);

    step_vel->x = (actor->position.x - (f32)pos_x) / (f32)BH_CS_CAMERA_STEP_COUNT;
    step_vel->y = (f32)((BH_CS_CAMERA_TARGET_Y - (s32)pos_y) / BH_CS_CAMERA_STEP_COUNT);
    step_vel->z = (actor->position.z - (f32)pos_z) / (f32)BH_CS_CAMERA_STEP_COUNT;

    gCsData_0155 = BH_CS_CAMERA_STEP_COUNT;
    gCsData_0156 = prop->switch_spec;
    gCsData_0152 = 0;
    gCsData_0153 = 0;
}

s32 Cs_Task_084(s32 prop_idx) {
    void *props_raw = &gCsData_0169;
    const BhCsProp *props = props_raw;
    void *mask_raw = &gBhState_0151;
    s16 *area_masks = mask_raw;
    u8 switch_spec = props[prop_idx].switch_spec;
    s32 op = (s32)(switch_spec & 0xE0U) >> 5;
    s32 bit_index = ((s32)(switch_spec & 0x1CU) >> 2) + BH_CS_SWITCH_BIT_BASE;
    s32 result = 1;

    switch (op) {
    case BH_CS_SWITCH_OP_SYNC:
        if (Cs_TestBitmaskPair(0, bit_index) != 0) {
            World_SetBitmaskPair(0, bit_index);
        } else {
            World_ClearBitmaskPair(0, bit_index);
        }
        break;
    case BH_CS_SWITCH_OP_CLEAR:
        World_ClearBitmaskPair(0, bit_index);
        result = Cs_Task_085(bit_index);
        break;
    case BH_CS_SWITCH_OP_SET:
        World_SetBitmaskPair(0, bit_index);
        break;
    case BH_CS_SWITCH_OP_CLEAR_ONCE:
        if (!(area_masks[gBhState_0395] & (1 << gCsData_0148))) {
            World_ClearBitmaskPair(0, bit_index);
        }
        break;
    case BH_CS_SWITCH_OP_SET_ONCE:
        if (!(area_masks[gBhState_0395] & (1 << gCsData_0148))) {
            World_SetBitmaskPair(0, bit_index);
        }
        break;
    default:
        osSyncPrintf("Invalid Switch ID\n");
        break;
    }

    area_masks[gBhState_0395] = (s16)(area_masks[gBhState_0395] | (1 << prop_idx));
    return result;
}

s32 Cs_Task_085(s32 bit_index) {
    if ((gBhState_0004 == BH_CS_AREA_4) && (gBhState_0395 == BH_CS_SUBAREA_20) &&
        (bit_index >= BH_CS_PUZZLE_BIT_START) && (bit_index < BH_CS_PUZZLE_BIT_END)) {
        if ((gCsData_0118 != 0) && (Cs_TestBitmaskPair(0, 2) == 0)) {
            s32 check_bit;

            for (check_bit = bit_index; check_bit >= BH_CS_PUZZLE_BIT_START; check_bit--) {
                if (Cs_TestBitmaskPair(0, check_bit) == 0) {
                    gCsData_0118 = 0;
                    break;
                }
            }

            if ((gCsData_0118 != 0) && (bit_index == (BH_CS_PUZZLE_BIT_END - 1))) {
                void *clear_raw = &gCsData_0005;
                const BhCsSwitchClearEntry *clear_entries = clear_raw;
                s32 i;

                World_ClearBitmaskPair(0, 2);
                World_SetBitmaskPair(0, 1);
                gCsData_0147 &= ~BH_CS_FLAG_0008;
                for (i = 0; i < BH_CS_SWITCH_CLEAR_COUNT; i++) {
                    Cs_Task_189(clear_entries[i].actor_id);
                }
            }
        }
        return 0;
    }

    return 1;
}

void Cs_Task_086(void *p0, f32 *p1, f32 p2, f32 *p3) {
    void *pos_raw = p0;
    const Vec3f *pos = pos_raw;
    void *vel_raw = p1;
    const Vec3f *vel = vel_raw;
    void *hit_raw = p3;
    BhCsCollisionHit *hit = hit_raw;
    void *grid_raw = &gCsData_0112;
    const u8 *grid = grid_raw;
    void *props_raw = &gCsData_0169;
    const BhCsProp *props = props_raw;
    void *types_raw = Cs_AddrToPtr(gCsData_0121);
    const BhCsPropType *prop_types = types_raw;
    f32 min_x;
    f32 max_x;
    f32 min_z;
    f32 max_z;
    s32 cell_x0;
    s32 cell_x1;
    s32 cell_z0;
    s32 cell_z1;
    s32 max_cell_x;
    s32 max_cell_z;
    s32 cx;
    s32 cz;
    s32 idx;

    hit->hit_prop = 0;
    hit->hit_tile = 0;

    min_x = pos->x - p2;
    max_x = pos->x + p2;
    if (vel->x < 0.0f) {
        min_x += vel->x;
    } else {
        max_x += vel->x;
    }

    min_z = pos->z - p2;
    max_z = pos->z + p2;
    if (vel->z < 0.0f) {
        min_z += vel->z;
    } else {
        max_z += vel->z;
    }

    cell_x0 = (s32)min_x / BH_CS_TILE_SIZE;
    cell_x1 = (s32)max_x / BH_CS_TILE_SIZE;
    cell_z0 = (s32)min_z / BH_CS_TILE_SIZE;
    cell_z1 = (s32)max_z / BH_CS_TILE_SIZE;

    if (cell_x0 < 0) {
        cell_x0 = 0;
    }
    max_cell_x = gCsData_0110 + 2;
    if (cell_x1 >= max_cell_x) {
        cell_x1 = max_cell_x;
    }
    if (cell_z0 < 0) {
        cell_z0 = 0;
    }
    max_cell_z = gCsData_0111 + 2;
    if (cell_z1 >= max_cell_z) {
        cell_z1 = max_cell_z;
    }

    hit->hit_side = BH_CS_HIT_SIDE_NONE;
    hit->best_dist_sq = (vel->x * vel->x) + (vel->z * vel->z);

    for (cx = cell_x0; cx <= cell_x1; cx++) {
        for (cz = cell_z0; cz <= cell_z1; cz++) {
            if (grid[(cz * max_cell_x) + cx] != BH_CS_TILE_EMPTY) {
                u8 side = Cs_Task_088(p0, p1, p2, BH_CS_TILE_SIZE, BH_CS_TILE_SIZE,
                                      cx * BH_CS_TILE_SIZE, cz * BH_CS_TILE_SIZE, p3);

                if (side != BH_CS_HIT_SIDE_NONE) {
                    gCsData_0164 = 0;
                    gCsData_0165 = 1;
                    hit->hit_prop = 0;
                    hit->hit_tile = 1;
                    hit->hit_side = side;
                    hit->cell_x = (s8)cx;
                    hit->cell_z = (s8)cz;
                    gCsData_0166 = side;
                }
            }
        }
    }

    for (idx = 0; idx < gCsData_0161; idx++) {
        const BhCsProp *prop = &props[idx];
        f32 height = (f32)prop->pos_y;

        if (prop->type_id == BH_CS_PROP_TYPE_1E) {
            height += prop->offset_y;
        }
        if ((height < BH_CS_PROP_HEIGHT_LIMIT) &&
            (prop_types[prop->type_id].flags & BH_CS_PROP_TYPE_FLAG_SOLID)) {
            f32 box_w = 0.0f;
            f32 box_d = 0.0f;
            s16 prop_x = prop->pos_x;
            s16 prop_z = prop->pos_z;
            u8 side;

            Cs_Task_051((u8)idx, &box_w, &box_d);
            if (!(prop_types[prop->type_id].flags & BH_CS_PROP_TYPE_FLAG_NO_OFFSET)) {
                prop_x = (s16)(s32)((f32)prop_x + prop->offset_x);
                prop_z = (s16)(s32)((f32)prop_z + prop->offset_z);
            }

            side = Cs_Task_088(p0, p1, p2, (s32)box_w, (s32)box_d,
                               (s32)((f32)prop_x - (box_w / 2.0f)),
                               (s32)((f32)prop_z - (box_d / 2.0f)), p3);
            if (side != BH_CS_HIT_SIDE_NONE) {
                Cs_RecordPropHit(hit, (u8)idx, prop->type_id, side);
            }

            if ((prop_types[prop->type_id].flags & BH_CS_PROP_TYPE_FLAG_EXTENDED) &&
                (prop->state_flags & BH_CS_PROP_STATE_OPEN)) {
                s32 ext_x = 0;
                s32 ext_z = 0;

                Cs_Task_087(idx & 0xFF, &box_w, &box_d, &ext_x, &ext_z);
                side = Cs_Task_088(p0, p1, p2, (s32)box_w, (s32)box_d,
                                   (s32)((f32)(prop_x + ext_x) - (box_w / 2.0f)),
                                   (s32)((f32)(prop_z + ext_z) - (box_d / 2.0f)), p3);
                if (side != BH_CS_HIT_SIDE_NONE) {
                    Cs_RecordPropHit(hit, (u8)idx, prop->type_id, side);
                }
            }
        }
    }
}

void Cs_Task_087(s32 prop_idx, f32 *out_w, f32 *out_d, s32 *out_dx, s32 *out_dz) {
    void *props_raw = &gCsData_0169;
    const BhCsProp *props = props_raw;
    const BhCsProp *prop = &props[prop_idx & 0xFF];
    void *types_raw = Cs_AddrToPtr(gCsData_0121);
    const BhCsPropType *prop_types = types_raw;
    const BhCsPropType *ptype = &prop_types[prop->type_id];

    switch (prop->facing) {
    case BH_CS_FACING_0:
        *out_dx = (s32)ptype->ext_offset_x;
        *out_dz = (s32)ptype->ext_offset_z;
        *out_w = (f32)ptype->ext_size_x;
        *out_d = (f32)ptype->ext_size_z;
        return;
    case BH_CS_FACING_1:
        *out_dx = (s32)ptype->ext_offset_z;
        *out_dz = -(s32)ptype->ext_offset_x;
        *out_w = (f32)ptype->ext_size_z;
        *out_d = (f32)ptype->ext_size_x;
        return;
    case BH_CS_FACING_2:
        *out_dx = -(s32)ptype->ext_offset_x;
        *out_dz = -(s32)ptype->ext_offset_z;
        *out_w = (f32)ptype->ext_size_x;
        *out_d = (f32)ptype->ext_size_z;
        return;
    case BH_CS_FACING_3:
        *out_dx = -(s32)ptype->ext_offset_z;
        *out_dz = (s32)ptype->ext_offset_x;
        *out_w = (f32)ptype->ext_size_z;
        *out_d = (f32)ptype->ext_size_x;
        return;
    default:
        return;
    }
}

u8 Cs_Task_088(void *p0, f32 *p1, f32 p2, s32 box_w, s32 box_d, s32 box_x, s32 box_z, f32 *p7) {
    void *pos_raw = p0;
    const Vec3f *pos = pos_raw;
    void *vel_raw = p1;
    const Vec3f *vel = vel_raw;
    void *hit_raw = p7;
    BhCsCollisionHit *hit = hit_raw;
    void *orig_raw = &gCsData_0158;
    Vec3f *ray_orig = orig_raw;
    void *ray_hit_raw = &gCsData_0159;
    const Vec3f *ray_hit = ray_hit_raw;
    void *ray_vel_raw = &gCsData_0160;
    Vec3f *ray_vel = ray_vel_raw;

    if (vel->x < 0.0f) {
        ray_orig->x = pos->z;
        ray_orig->z = -pos->x;
        ray_vel->x = vel->z;
        ray_vel->z = -vel->x;
        if (Cs_Task_089((f32)box_z, (f32)(box_d + box_z), (f32)-(box_w + box_x), p2, p7) != 0) {
            hit->resolved_pos.x = -ray_hit->z;
            hit->resolved_pos.z = ray_hit->x;
            return BH_CS_HIT_SIDE_POS_X;
        }
    }

    if (vel->x > 0.0f) {
        ray_orig->x = -pos->z;
        ray_orig->z = pos->x;
        ray_vel->x = -vel->z;
        ray_vel->z = vel->x;
        if (Cs_Task_089((f32)-(box_d + box_z), (f32)-box_z, (f32)box_x, p2, p7) != 0) {
            hit->resolved_pos.x = ray_hit->z;
            hit->resolved_pos.z = -ray_hit->x;
            return BH_CS_HIT_SIDE_NEG_X;
        }
    }

    if (vel->z > 0.0f) {
        ray_orig->x = pos->x;
        ray_orig->z = pos->z;
        ray_vel->x = vel->x;
        ray_vel->z = vel->z;
        if (Cs_Task_089((f32)box_x, (f32)(box_w + box_x), (f32)box_z, p2, p7) != 0) {
            hit->resolved_pos.x = ray_hit->x;
            hit->resolved_pos.z = ray_hit->z;
            return BH_CS_HIT_SIDE_NEG_Z;
        }
    }

    if (vel->z < 0.0f) {
        ray_orig->x = -pos->x;
        ray_orig->z = -pos->z;
        ray_vel->x = -vel->x;
        ray_vel->z = -vel->z;
        if (Cs_Task_089((f32)-(box_w + box_x), (f32)-box_x, (f32)-(box_d + box_z), p2, p7) != 0) {
            hit->resolved_pos.x = -ray_hit->x;
            hit->resolved_pos.z = -ray_hit->z;
            return BH_CS_HIT_SIDE_POS_Z;
        }
    }

    return BH_CS_HIT_SIDE_NONE;
}

s32 Cs_Task_089(f32 edge_min, f32 edge_max, f32 edge_plane, f32 radius, f32 *p4) {
    void *orig_raw = &gCsData_0158;
    const Vec3f *ray_orig = orig_raw;
    void *ray_hit_raw = &gCsData_0159;
    Vec3f *ray_hit = ray_hit_raw;
    void *vel_raw = &gCsData_0160;
    const Vec3f *ray_vel = vel_raw;
    void *hit_raw = p4;
    BhCsCollisionHit *hit = hit_raw;
    f32 dz;

    ray_hit->z = edge_plane - radius;
    if (ray_vel->z == 0.0f) {
        return 0;
    }

    dz = ray_hit->z - ray_orig->z;
    ray_hit->x = ((dz / ray_vel->z) * ray_vel->x) + ray_orig->x;

    if ((ray_orig->z <= ray_hit->z) &&
        (ray_hit->x < (edge_max + radius)) &&
        ((edge_min - radius) < ray_hit->x)) {
        f32 dx = ray_hit->x - ray_orig->x;
        f32 dist_sq = (dx * dx) + (dz * dz);

        if (dist_sq <= hit->best_dist_sq) {
            hit->best_dist_sq = dist_sq;
            return 1;
        }
    }

    return 0;
}

s32 Cs_Task_090(s16 x1, s16 z1, s16 x2, s16 z2, s32 target_angle, s32 arc_width) {
    s32 angle;
    s32 half_arc;
    s32 max_angle;
    s32 min_angle;

    if (arc_width < 0) {
        arc_width = -arc_width;
    }

    angle = (s32)((u16)Core_Routine_035((f32)(x1 - x2), (f32)(z1 - z2)) & 0xFFFFU);
    half_arc = arc_width / 2;
    max_angle = (target_angle + half_arc) & 0xFFFF;
    min_angle = (target_angle - half_arc) & 0xFFFF;

    if (min_angle >= max_angle) {
        if ((angle >= min_angle) || (angle <= max_angle)) {
            return 1;
        }
        return 0;
    }

    if ((angle >= min_angle) && (angle <= max_angle)) {
        return 1;
    }
    return 0;
}

s32 Cs_Task_091(f32 x, f32 z, f32 min_x, f32 max_x, f32 min_z, f32 max_z) {
    if ((x <= max_x) && (min_x <= x) && (z <= max_z) && (min_z <= z)) {
        return 1;
    }
    return 0;
}

void Cs_Task_092(void) {
}
