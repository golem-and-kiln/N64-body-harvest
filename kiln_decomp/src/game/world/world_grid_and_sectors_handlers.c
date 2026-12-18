/* Articulated part keyframe interpolation/sequencing and tile-grid proximity/collision queries. */
#include "game_api.h"
#include "world/world_grid_and_sectors_handlers.h"

STATIC_ASSERT(sizeof(BhWgPartPose) == 0x10, "BhWgPartPose must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhWgActorSlot) == 0x50, "BhWgActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhWgActorSpec) == 0x68, "BhWgActorSpec must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhWgEraRangeScales) == 0x0C, "BhWgEraRangeScales must be 0x0C bytes");

/* Resolves a 32-bit guest virtual address into an opaque host pointer without casts. */
static void *BhWg_ResolveGuestAddr(u32 addr) {
    BhWgAddrBridge bridge = { 0 };

    bridge.addr = (uintptr_t)addr;
    return bridge.ptr;
}

/* Returns the base pointer to the 0x50-byte dynamic actor table at gBhState_0007. */
static BhWgActorSlot *BhWg_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x10-byte active articulated part array at gArenaWork_0002. */
static BhWgPartPose *BhWg_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the base pointer to the 0x10-byte target articulated part array at gArenaWork_0226. */
static BhWgPartPose *BhWg_GetTargetParts(void) {
    void *raw = &gArenaWork_0226;

    return raw;
}

/* Returns the 0x68-byte actor species descriptor table at gArenaWork_0810. */
static const BhWgActorSpec *BhWg_GetActorSpecs(void) {
    void *raw = &gArenaWork_0810;

    return raw;
}

/* Computes 2D Chebyshev (L-infinity) distance between two world XZ points. */
static s32 BhWg_ChebyshevDist2D(s16 ax, s16 az, s16 bx, s16 bz) {
    s32 dx = (s32)ax - (s32)bx;
    s32 dz = (s32)az - (s32)bz;
    s32 abs_dx = ABS(dx);
    s32 abs_dz = ABS(dz);

    return MAX(abs_dx, abs_dz);
}

/* Shared multi-part keyframe stepper driving WorldGrid_075 (step 0x36) and WorldGrid_076 (phase 0x4B). */
static s8 BhWg_StepPartAnimSequence(
    u8 actor_idx,
    u8 part_count,
    s32 end_step,
    const s16 *part_indices,
    void *anim_table_raw,
    s32 use_alt_phase
) {
    const BhWgPartPose *parts = BhWg_GetParts();
    BhWgActorSlot *actor = &BhWg_GetActors()[actor_idx];
    BhWgPartPose *const *anim_table = anim_table_raw;
    u8 target_step = (u8)((u32)end_step & BH_WG_BYTE_MASK);
    s8 started_step = -1;
    s32 i;

    if (parts[part_indices[0]].anim_steps == 0) {
        u8 *step_ptr = use_alt_phase ? &actor->anim_phase_4B : &actor->anim_step_36;
        u8 cur_step = *step_ptr;

        if (target_step == cur_step) {
            return (s8)target_step;
        }

        for (i = 0; i < (s32)part_count; i = (i + 1) & (s32)BH_WG_BYTE_MASK) {
            s16 part_idx = part_indices[i];

            if (part_idx != BH_WG_PART_INVALID) {
                WorldGrid_072((u8)((u32)(s32)part_idx & BH_WG_BYTE_MASK), &anim_table[i][cur_step]);
                cur_step = *step_ptr;
            }
        }

        started_step = (s8)cur_step;
        *step_ptr = (u8)(cur_step + 1U);
    }

    for (i = 0; i < (s32)part_count; i = (i + 1) & (s32)BH_WG_BYTE_MASK) {
        s16 part_idx = part_indices[i];

        if (part_idx != BH_WG_PART_INVALID) {
            WorldGrid_074(part_idx);
        }
    }

    return started_step;
}

void WorldGrid_073(void *cur_part_raw, void *target_part_raw, s16 steps_remaining) {
    BhWgPartPose *cur = cur_part_raw;
    const BhWgPartPose *target = target_part_raw;

    if (target->move_pos_flag != 0U) {
        s16 cur_x = cur->pos_x;
        s16 cur_y = cur->pos_y;
        s16 cur_z = cur->pos_z;

        cur->pos_x = (s16)(cur_x + (((s32)target->pos_x - (s32)cur_x) / (s32)steps_remaining));
        cur->pos_y = (s16)(cur_y + (((s32)target->pos_y - (s32)cur_y) / (s32)steps_remaining));
        cur->pos_z = (s16)(cur_z + (((s32)target->pos_z - (s32)cur_z) / (s32)steps_remaining));
    }

    if (target->move_rot_flag != 0U) {
        s16 cur_ry = cur->rot_y;
        s16 cur_rz = cur->rot_z;

        cur->rot_y = (s16)(cur_ry + (((s32)target->rot_y - (s32)cur_ry) / (s32)steps_remaining));
        cur->rot_z = (s16)(cur_rz + (((s32)target->rot_z - (s32)cur_rz) / (s32)steps_remaining));
    }
}

void WorldGrid_074(s16 part_idx) {
    BhWgPartPose *cur = &BhWg_GetParts()[part_idx];
    s16 steps = cur->anim_steps;

    if (steps != 0) {
        BhWgPartPose *target = &BhWg_GetTargetParts()[part_idx];
        u16 cur_rx;

        WorldGrid_073(cur, target, steps);
        cur_rx = (u16)cur->rot_x;
        cur->rot_x = (s16)((s32)cur_rx + (((s32)target->rot_x - (s32)(s16)cur_rx) / (s32)steps));
        cur->anim_steps = (s16)(cur->anim_steps - 1);
    }
}

s8 WorldGrid_075(u8 actor_idx, u8 part_count, s32 end_step, s16 *part_indices, void *anim_table_raw) {
    return BhWg_StepPartAnimSequence(actor_idx, part_count, end_step, part_indices, anim_table_raw, 0);
}

s8 WorldGrid_076(s32 actor_idx, u8 part_count, s32 end_step, s16 *part_indices, s32 anim_table_addr) {
    void *anim_table_raw = BhWg_ResolveGuestAddr((u32)anim_table_addr);

    return BhWg_StepPartAnimSequence(
        (u8)((u32)actor_idx & BH_WG_BYTE_MASK),
        part_count,
        end_step,
        part_indices,
        anim_table_raw,
        1
    );
}

void WorldGrid_077(s32 actor_idx, s16 part_idx, s32 frame_count, void *keyframes_raw) {
    const BhWgPartPose *parts = BhWg_GetParts();

    WorldGrid_074(part_idx);
    if (parts[part_idx].anim_steps == 0) {
        BhWgActorSlot *actor = &BhWg_GetActors()[actor_idx];
        BhWgPartPose *keyframes = keyframes_raw;
        s32 next_frame;

        do {
            next_frame = Core_Routine_037() % frame_count;
        } while (next_frame == (s32)actor->anim_step_36);

        actor->anim_step_36 = (u8)next_frame;
        WorldGrid_072((u8)part_idx, &keyframes[next_frame]);
    }
}

void WorldGrid_078(s32 actor_idx, s16 part_idx, s32 frame_count, void *keyframes_a_raw, void *keyframes_b_raw) {
    const BhWgPartPose *parts = BhWg_GetParts();

    WorldGrid_074(part_idx);
    if (parts[part_idx].anim_steps == 0) {
        BhWgActorSlot *actor = &BhWg_GetActors()[actor_idx];
        BhWgPartPose *selected;
        s32 frame_idx;

        if (actor->anim_step_36 != 0U) {
            selected = keyframes_a_raw;
            actor->anim_step_36 = 0U;
        } else {
            selected = keyframes_b_raw;
            actor->anim_step_36 = 1U;
        }

        frame_idx = Core_Routine_037() % frame_count;
        WorldGrid_072((u8)part_idx, &selected[frame_idx]);
    }
}

s16 WorldGrid_079(s16 pos_x, s16 pos_z, s32 max_dist_tiles) {
    const BhWgActorSlot *actors = BhWg_GetActors();
    void *scales_raw = &gGameData_0054;
    const BhWgEraRangeScales *scales_src = scales_raw;
    BhWgEraRangeScales era_scales = *scales_src;
    const u8 *active_actors = &gArenaWork_0069;
    s32 active_count = (s32)gArenaWork_0070;
    s32 best_dist = max_dist_tiles << BH_WG_TILE_SHIFT;
    s16 best_actor = BH_WG_ACTOR_NONE;
    const BhWgActorSlot *player;
    s32 i;

    for (i = 0; i < active_count; i++) {
        u8 actor_idx = active_actors[i];
        const BhWgActorSlot *actor = &actors[actor_idx];

        if (actor->type_id == BH_WG_ACTOR_TYPE_HUMAN) {
            u8 subtype = actor->subtype_24;

            if ((subtype != BH_WG_SUBTYPE_EXCLUDED_3) &&
                (subtype != BH_WG_SUBTYPE_EXCLUDED_4) &&
                (subtype != BH_WG_SUBTYPE_EXCLUDED_1D) &&
                (subtype != BH_WG_SUBTYPE_EXCLUDED_13)) {
                s32 dist = BhWg_ChebyshevDist2D(pos_x, pos_z, actor->pos_x, actor->pos_z);

                if (dist < best_dist) {
                    best_actor = (s16)actor_idx;
                    best_dist = dist;
                }
            }
        }
    }

    player = BhWg_ResolveGuestAddr(gBhState_0019);
    if ((player->type_id == BH_WG_ACTOR_TYPE_NONE) && (gBhState_0431 == 0)) {
        s32 player_dist;

        if ((gBhState_0004 > 0) && (gBhState_0004 < BH_WG_ERA_RANGE_CAP)) {
            best_dist = (s32)((f32)best_dist * era_scales.scale[gBhState_0004 - 1]);
        }

        player_dist = BhWg_ChebyshevDist2D(pos_x, pos_z, player->pos_x, player->pos_z);
        if (player_dist < best_dist) {
            return BH_WG_ACTOR_PLAYER_TARGET;
        }
    }

    return best_actor;
}

s32 WorldGrid_080(s16 pos_x, s16 pos_z, s32 *best_dist_sq) {
    const BhWgActorSlot *actors = BhWg_GetActors();
    const u8 *active_actors = &gArenaWork_0069;
    s32 best_actor = BH_WG_ACTOR_NONE;
    u8 idx = gArenaWork_0070;

    while ((s32)idx < (s32)gArenaWork_0222) {
        u8 actor_idx = active_actors[idx];
        const BhWgActorSlot *actor = &actors[actor_idx];
        s16 dx = (s16)(pos_x - actor->pos_x);
        s16 dz = (s16)(pos_z - actor->pos_z);
        s32 dist_sq = ((s32)dx * (s32)dx) + ((s32)dz * (s32)dz);

        idx = (u8)(idx + 1U);
        if (dist_sq < *best_dist_sq) {
            *best_dist_sq = dist_sq;
            best_actor = (s32)actor_idx;
        }
    }

    return best_actor;
}

s32 WorldGrid_081(s32 actor_idx, s32 required_flags, u16 forbidden_flags) {
    const BhWgActorSlot *actor = &BhWg_GetActors()[(u32)actor_idx & BH_WG_BYTE_MASK];
    const BhWgActorSpec *specs = BhWg_GetActorSpecs();
    s16 pos_x = actor->pos_x;
    s16 pos_z = actor->pos_z;
    u32 hit_radius_sq = specs[actor->type_id].hit_radius_sq;
    s32 sub_x = (s32)pos_x & (s32)BH_WG_BYTE_MASK;
    s32 sub_z = (s32)pos_z & (s32)BH_WG_BYTE_MASK;
    s32 inv_x = (~(s32)pos_x) & (s32)BH_WG_BYTE_MASK;
    s32 inv_z = (~(s32)pos_z) & (s32)BH_WG_BYTE_MASK;
    s32 dx_sq[BH_WG_NEIGHBOR_GRID_DIM];
    s32 dz_sq[BH_WG_NEIGHBOR_GRID_DIM];
    s16 base_tile_x = (s16)((pos_x >> BH_WG_TILE_SHIFT) - 1);
    s16 base_tile_z = (s16)((pos_z >> BH_WG_TILE_SHIFT) - 1);
    u16 req_mask = (u16)((u32)required_flags & BH_WG_WORD_MASK);
    s32 hit_mask = 0;
    s32 bit = 1;
    s32 dz;

    dx_sq[0] = sub_x * sub_x;
    dx_sq[1] = 0;
    dx_sq[2] = inv_x * inv_x;
    dz_sq[0] = sub_z * sub_z;
    dz_sq[1] = 0;
    dz_sq[2] = inv_z * inv_z;

    for (dz = 0; dz < BH_WG_NEIGHBOR_GRID_DIM; dz++) {
        s32 dx;

        for (dx = 0; dx < BH_WG_NEIGHBOR_GRID_DIM; dx++, bit <<= 1) {
            u32 cell_dist_sq = (u32)(dx_sq[dx] + dz_sq[dz]);

            if (cell_dist_sq < hit_radius_sq) {
                s8 tile_x = (s8)(base_tile_x + dx);
                s8 tile_z = (s8)(base_tile_z + dz);

                if (((TerrainCollision_117(tile_x, tile_z, req_mask) != 0) || (req_mask == 0U)) &&
                    (TerrainCollision_117(tile_x, tile_z, forbidden_flags) == 0)) {
                    hit_mask |= bit;
                }
            }
        }
    }

    return hit_mask;
}

s32 WorldGrid_082(u8 actor_idx, u16 required_flags, u16 forbidden_flags) {
    const BhWgActorSlot *actor = &BhWg_GetActors()[actor_idx];
    s8 tile_x = (s8)((s32)actor->pos_x >> BH_WG_TILE_SHIFT);
    s8 tile_z = (s8)((s32)actor->pos_z >> BH_WG_TILE_SHIFT);

    if ((TerrainCollision_117(tile_x, tile_z, required_flags) != 0) &&
        (TerrainCollision_117(tile_x, tile_z, forbidden_flags) == 0)) {
        return 1;
    }

    return 0;
}

s32 WorldGrid_083(s16 sub_x, s16 sub_z) {
    /* Diagonal split selects East/North (0x88) vs South/West (0x22), then clears the opposite half. */
    s32 mask = (sub_z < sub_x) ? BH_WG_DIAG_EAST_OR_NORTH_MASK : BH_WG_DIAG_SOUTH_OR_WEST_MASK;

    if ((BH_WG_SUBTILE_MAX - sub_z) < sub_x) {
        return mask & ~BH_WG_DIAG_CLEAR_NW_MASK;
    }

    return mask & ~BH_WG_DIAG_CLEAR_SE_MASK;
}

s16 WorldGrid_084(u8 actor_idx, s32 neighbor_mask) {
    BhWgActorSlot *actor = &BhWg_GetActors()[actor_idx];
    void *angles_raw = &gGameData_0055;
    const s16 *dir_angles = angles_raw;
    s32 bit = 1;
    s32 dz;

    for (dz = 0; dz < BH_WG_NEIGHBOR_GRID_DIM; dz++) {
        s32 dx;

        for (dx = 0; dx < BH_WG_NEIGHBOR_GRID_DIM; dx++, bit <<= 1) {
            if ((neighbor_mask & bit) != 0) {
                actor->target_tile_x_28 = (s8)((((s32)actor->pos_x >> BH_WG_TILE_SHIFT) + dx) - 1);
                actor->target_tile_z_29 = (s8)((((s32)actor->pos_z >> BH_WG_TILE_SHIFT) + dz) - 1);
                return dir_angles[(dz * BH_WG_NEIGHBOR_GRID_DIM) + dx];
            }
        }
    }

    return -1;
}
