/* Greece era enemy behavior tasks covering aerial dive attacks, articulated limb animations, boss phases, and shockwaves. */
#include "game_api.h"
#include "eras/era_greece_state.h"

STATIC_ASSERT(sizeof(EraGreeceStateBhGreeceActor) == 0x50, "BhGreeceActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhGreeceGroupSlot) == 0x50, "BhGreeceGroupSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(EraGreeceStateBhGreecePart) == 0x10, "BhGreecePart must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhGreeceAnimFrame) == 0x10, "BhGreeceAnimFrame must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhGreeceActorType) == 0x68, "BhGreeceActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhGreeceRgbColor) == 3, "BhGreeceRgbColor must be 3 bytes");

/* Returns the actor table base pointer from gBhState_0007 without pointer casts. */
static EraGreeceStateBhGreeceActor *BhGreece_GetActors(void) {
    void *raw = &gBhState_0007;
    EraGreeceStateBhGreeceActor *actors = raw;
    return actors;
}

/* Returns the group-controller view of the actor table at gBhState_0007. */
static BhGreeceGroupSlot *BhGreece_GetGroupSlots(void) {
    void *raw = &gBhState_0007;
    BhGreeceGroupSlot *slots = raw;
    return slots;
}

/* Returns the articulated part table base pointer from gArenaWork_0002. */
static EraGreeceStateBhGreecePart *BhGreece_GetParts(void) {
    void *raw = &gArenaWork_0002;
    EraGreeceStateBhGreecePart *parts = raw;
    return parts;
}

/* Returns the actor archetype table base pointer from gArenaWork_0010. */
static BhGreeceActorType *BhGreece_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;
    BhGreeceActorType *types = raw;
    return types;
}

/* Returns the keyframe table base pointer from gGreeceData_0006. */
static BhGreeceAnimFrame *BhGreece_GetAnimFrames(void) {
    void *raw = &gGreeceData_0006;
    BhGreeceAnimFrame *frames = raw;
    return frames;
}

/* Returns the RGB color table base pointer from gGameData_0009. */
static BhGreeceRgbColor *BhGreece_GetRgbPalette(void) {
    void *raw = &gGameData_0009;
    BhGreeceRgbColor *colors = raw;
    return colors;
}

/* Converts the guest address in gBhState_0019 to a player view pointer without pointer casts. */
static EraGreeceStateBhGreecePlayerView *BhGreece_GetActivePlayer(void) {
    BhGreeceAddrConv conv = { 0 };
    EraGreeceStateBhGreecePlayerView *player;

    conv.addr = (uintptr_t)gBhState_0019;
    player = conv.ptr;
    return player;
}

/* Calls CameraAnd_037 and returns its boolean status without function-pointer casts. */
static s32 BhGreece_CheckAngleWindow(u8 actor_idx, s16 part_idx, s32 angle_range) {
    void *fn_raw = CameraAnd_037;
    BhGreeceAngleCheckFn fn = fn_raw;
    return fn(actor_idx, part_idx, angle_range);
}

/* Calls CameraAnd_041 and returns whether the fire check succeeded. */
static s32 BhGreece_CheckFireWindow(u8 actor_idx, s32 mode, s16 yaw_off, s16 pitch_off) {
    void *fn_raw = CameraAnd_041;
    BhGreeceFireCheckFn fn = fn_raw;
    return fn(actor_idx, mode, yaw_off, pitch_off);
}

/* Calls CameraAnd_045 and returns its movement query result. */
static s32 BhGreece_QueryMove(u8 actor_idx, s32 dir, u32 speed) {
    void *fn_raw = CameraAnd_045;
    BhGreeceMoveQueryFn fn = fn_raw;
    return fn(actor_idx, dir, speed);
}

/* Calls CameraAnd_069 and returns the resolved part transform pointer. */
static void *BhGreece_ResolvePartAnim(u8 actor_idx, s16 part_idx) {
    void *fn_raw = CameraAnd_069;
    BhGreecePartAnimFn fn = fn_raw;
    return fn(actor_idx, part_idx);
}

/* Evaluates normalized fixed-16 sine in [-1.0, 1.0]. */
static f32 BhGreece_SinNorm(u16 angle) {
    return (f32)((f64)(f32)sins(angle) / BH_GREECE_FIXED16_SCALE);
}

/* Evaluates normalized fixed-16 cosine in [-1.0, 1.0]. */
static f32 BhGreece_CosNorm(u16 angle) {
    return (f32)((f64)(f32)coss(angle) / BH_GREECE_FIXED16_SCALE);
}

/* Returns the Chebyshev (L-infinity) XZ distance between two 2D points. */
static s16 BhGreece_MaxAxisDistance(s16 x0, s16 z0, s16 x1, s16 z1) {
    s16 dx = (s16)(x0 - x1);
    s16 dz = (s16)(z0 - z1);
    s16 abs_dx = ABS(dx);
    s16 abs_dz = ABS(dz);

    return (abs_dx > abs_dz) ? abs_dx : abs_dz;
}

/* Decrements the actor momentum timer by the frame delta, clamping at zero. */
static void BhGreece_DecayMomentum(EraGreeceStateBhGreeceActor *actor) {
    s16 next = (s16)(actor->timer_12 - gArenaWork_0062);
    actor->timer_12 = (next < 0) ? 0 : next;
}

/* Verifies that all eight surrounding terrain grid cells are clear for takeoff. */
static s32 BhGreece_AreNeighborCellsClear(s8 cell_x, s8 cell_z) {
    if (TerrainCollision_117((s8)(cell_x - 1), (s8)(cell_z - 1), BH_GREECE_TERRAIN_CLEAR_MASK) == 0) {
        return FALSE;
    }
    if (TerrainCollision_117((s8)(cell_x - 1), cell_z, BH_GREECE_TERRAIN_CLEAR_MASK) == 0) {
        return FALSE;
    }
    if (TerrainCollision_117((s8)(cell_x - 1), (s8)(cell_z + 1), BH_GREECE_TERRAIN_CLEAR_MASK) == 0) {
        return FALSE;
    }
    if (TerrainCollision_117((s8)(cell_x + 1), (s8)(cell_z - 1), BH_GREECE_TERRAIN_CLEAR_MASK) == 0) {
        return FALSE;
    }
    if (TerrainCollision_117((s8)(cell_x + 1), cell_z, BH_GREECE_TERRAIN_CLEAR_MASK) == 0) {
        return FALSE;
    }
    if (TerrainCollision_117((s8)(cell_x + 1), (s8)(cell_z + 1), BH_GREECE_TERRAIN_CLEAR_MASK) == 0) {
        return FALSE;
    }
    if (TerrainCollision_117(cell_x, (s8)(cell_z - 1), BH_GREECE_TERRAIN_CLEAR_MASK) == 0) {
        return FALSE;
    }
    if (TerrainCollision_117(cell_x, (s8)(cell_z + 1), BH_GREECE_TERRAIN_CLEAR_MASK) == 0) {
        return FALSE;
    }
    return TRUE;
}

/* Renders an articulated wing/limb part relative to the actor and applies pitch/roll orientation. */
static void BhGreece_RenderWingPart(
    u8 actor_idx,
    EraGreeceStateBhGreeceActor *actor,
    const BhGreeceActorType *types,
    s16 part_idx,
    s16 off_x,
    s16 off_y,
    s16 off_z,
    s8 vel_x,
    s8 vel_z
) {
    void *part_anim = BhGreece_ResolvePartAnim(actor_idx, part_idx);
    s32 world_x;
    s32 world_y;
    s32 world_z;
    s16 handle;

    WeaponsAnd_070(&actor->pos_x, off_x, off_y, off_z, &world_x, &world_y, &world_z);
    handle = HudAnd_018(
        (s16)world_x,
        (s16)world_y,
        (s16)world_z,
        0x40,
        -8,
        (u16)types[actor->type_id].debris_id,
        part_anim,
        1U
    );
    HudAnd_020((s32)((BH_GREECE_ANGLE_QUARTER - (u16)actor->rot_y) & 0xFFFFU), 0, 0, handle);
    HudAnd_022(0, 0, 0, handle);
    HudAnd_021(vel_x, 3, vel_z, handle);
}

/* Applies angular knockback to the active player/vehicle using a scaled random offset. */
static void BhGreece_ApplyScaledPlayerShake(EraGreeceStateBhGreecePlayerView *player) {
    s32 rx = (Core_Routine_037() * 0x7D0) / 0x10000;
    s32 ry = (Core_Routine_037() * 0x7D0) / 0x10000;
    s32 rz = (Core_Routine_037() * 0x7D0) / 0x10000;

    player->shake_x = (s16)(0x3E8 - rx);
    player->shake_y = (s16)(0x3E8 - ry);
    player->shake_z = (s16)(0x3E8 - rz);
}

void Greece_Task_036(u8 actor_idx) {
    EraGreeceStateBhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];
    BhGreeceActorType *types = BhGreece_GetActorTypes();
    u32 flags = actor->flags;
    s32 ground_y;

    if ((flags & BH_GREECE_FLAG_ACTIVE_MASK) == 0U) {
        return;
    }

    if ((flags & BH_GREECE_FLAG_INITIALIZED) == 0U) {
        u16 radius = (u16)(u32)((f64)types[actor->type_id].debris_id * 0.75);

        actor->state_timer = 0x7FFF;
        actor->vel_y = 0;
        actor->flags = flags | BH_GREECE_FLAG_AIRBORNE;
        actor->roll_rate = 0;
        actor->home_x = (s16)(actor_idx & 1U);
        DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, radius, 0U);
        return;
    }

    if ((flags & BH_GREECE_FLAG_AIRBORNE) != 0U) {
        ground_y = gArenaWork_0009;
        if (ground_y < actor->pos_y) {
            if ((actor->home_x != 0) && (actor->roll_rate >= -9)) {
                actor->roll_rate = (s16)(actor->roll_rate - 1);
            } else if ((actor->home_x == 0) && (actor->roll_rate < 0xA)) {
                actor->roll_rate = (s16)(actor->roll_rate + 1);
            }
            actor->angle_0e = (s16)(actor->angle_0e + (actor->roll_rate * 0xC8));
            actor->rot_y = (s16)(actor->rot_y + (actor->roll_rate * 0xC8));
            actor->vel_y = (s16)(actor->vel_y + 0x60);
            actor->timer_12 = (s16)(actor->timer_12 + 0x10);
        }

        actor->rot_x = (s16)(actor->roll_rate << 8);
        actor->rot_z = (s16)(actor->vel_y * -4);
        if ((actor->state_timer & 3) == 0) {
            DestructiblesAnd_028(
                actor->pos_x,
                actor->pos_y,
                actor->pos_z,
                0xFA,
                2,
                2,
                0x1EU,
                0xC8U,
                0x82U,
                0x82U,
                0x82U
            );
        }

        if ((ground_y < actor->water_level_30) && (actor->pos_y < ground_y)) {
            actor->roll_rate = 0;
            actor->timer_12 = (s16)(actor->timer_12 >> 1);
            actor->vel_y = (s16)(actor->vel_y >> 1);
        } else {
            WaveAnd_062(actor_idx, 0x66);
        }
    }

    CameraAnd_080(actor_idx, (s32)types[actor->type_id].debris_id, 3);
}

void Greece_Task_037(u8 actor_idx) {
    EraGreeceStateBhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];
    EraGreeceStateBhGreecePart *parts = BhGreece_GetParts();
    s8 child_part = parts[actor->part_root].child_idx;
    s16 sibling_part = parts[child_part].sibling_idx;
    s32 moved;
    s16 max_dist;

    CameraAnd_037(actor_idx, child_part, BH_GREECE_ANGLE_QUARTER);
    moved = CameraAnd_052(actor_idx, 0x12C, 0x190);
    max_dist = BhGreece_MaxAxisDistance(actor->pos_x, actor->pos_z, actor->home_x, actor->home_z);

    if (moved != 0) {
        if ((CameraAnd_014(actor_idx, 0x800U) != 0) &&
            (max_dist < 0x3E8) &&
            ((actor->flags & BH_GREECE_FLAG_ALERT_8000) == 0U)) {
            if (CameraAnd_046(actor_idx, 0, 0x28U) != 0) {
                actor->slot_4b = 0U;
                actor->flags |= BH_GREECE_FLAG_ALERT_8000;
                actor->cooldown_1e = 0x14;
            }
        }
    }

    SceneAnd_049(actor_idx, sibling_part, 2, &gGreeceData_0005);
    if (actor->cooldown_1e != 0) {
        actor->cooldown_1e = (s16)(actor->cooldown_1e - 1);
    }
}

void Greece_Task_038(s32 actor_id) {
    u8 actor_idx = (u8)(actor_id & 0xFF);
    EraGreeceStateBhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];
    EraGreeceStateBhGreecePart *parts = BhGreece_GetParts();
    BhGreeceActorType *types = BhGreece_GetActorTypes();
    s8 child_part = parts[actor->part_root].child_idx;
    EraGreeceStateBhGreecePart *body_part = &parts[child_part];
    s16 sibling_part = body_part->sibling_idx;

    if ((actor->flags & BH_GREECE_FLAG_INITIALIZED) == 0U) {
        WaveAnd_062(actor_idx, 0xF);
        if ((actor->flags & BH_GREECE_FLAG_ACTIVE_MASK) != 0U) {
            actor->state_timer = 0x32;
            CameraAnd_066(
                actor_idx,
                (s16)child_part,
                body_part->offset_x,
                body_part->offset_y,
                body_part->offset_z,
                0,
                0xA,
                0
            );
            CameraAnd_056((s32)actor_idx);
        }
    } else {
        CameraAnd_057(actor_idx);
        if ((actor->state_timer % 6) == 0) {
            s32 spark_x;
            s32 spark_y;
            s32 spark_z;

            WeaponsAnd_070(
                &actor->pos_x,
                body_part->offset_x,
                (s16)(body_part->offset_y - 0x8000),
                body_part->offset_z,
                &spark_x,
                &spark_y,
                &spark_z
            );
            if ((gBhConst_0001 & 3) != 0) {
                HudAnd_033(
                    (s16)spark_x,
                    (s16)spark_y,
                    (s16)spark_z,
                    0,
                    1,
                    0,
                    0x32U,
                    5U,
                    6U,
                    0x80U,
                    0U,
                    (u8)(0xB4 - (Core_Routine_037() % 80)),
                    0U,
                    0xFFU
                );
            }
        }

        if ((CameraAnd_014(actor_idx, 0x800U) == 0) &&
            ((actor->flags & BH_GREECE_FLAG_ALERT_8000) == 0U) &&
            (BhGreece_QueryMove(actor_idx, 0, 0x28U) != 0)) {
            actor->slot_4b = 0U;
            actor->flags |= BH_GREECE_FLAG_ALERT_8000;
            actor->cooldown_1e = (s16)((Core_Routine_037() % 10) + 8);
        }

        SceneAnd_049(actor_idx, sibling_part, 2, &gGreeceData_0005);
        if (actor->state_timer == 1) {
            u16 radius = (u16)(u32)((f64)types[actor->type_id].debris_id * 1.5);
            DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, radius, 4U);
        }
    }

    if (actor->cooldown_1e != 0) {
        actor->cooldown_1e = (s16)(actor->cooldown_1e - 1);
    }
}

void Greece_Task_039(s32 actor_id) {
    u8 actor_idx = (u8)(actor_id & 0xFF);
    EraGreeceStateBhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];

    actor->flags &= ~(BH_GREECE_FLAG_ATTACK_1000 | BH_GREECE_FLAG_AIRBORNE);
    CameraAnd_048(actor_idx);
}

void Greece_Task_040(u8 actor_idx) {
    EraGreeceStateBhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];
    EraGreeceStateBhGreecePart *parts = BhGreece_GetParts();
    EraGreeceStateBhGreecePart *wing_a;
    EraGreeceStateBhGreecePart *wing_b;
    s32 dx;
    s32 dz;
    s32 dist_sq;
    u32 flags;
    s16 wing_rot;

    if ((actor->status_47 & BH_GREECE_STATUS_RETREAT) != 0U) {
        WorldGrid_057(actor_idx);
    } else {
        WorldGrid_058(actor_idx);
    }

    dx = actor->pos_x - actor->home_x;
    dz = actor->pos_z - actor->home_z;
    dist_sq = (dx * dx) + (dz * dz);

    if ((dist_sq >= BH_GREECE_DIST_SQ_FAR) || ((actor->status_47 & BH_GREECE_STATUS_RETREAT) != 0U)) {
        actor->flags = (actor->flags | BH_GREECE_FLAG_MODE_0100) & ~(BH_GREECE_FLAG_MODE_0800 | BH_GREECE_FLAG_MODE_0040);
    } else if (dist_sq >= BH_GREECE_DIST_SQ_MID) {
        actor->flags = (actor->flags | BH_GREECE_FLAG_MODE_0800) & ~(BH_GREECE_FLAG_MODE_0100 | BH_GREECE_FLAG_MODE_0040);
    } else {
        actor->flags = (actor->flags | BH_GREECE_FLAG_MODE_0100 | BH_GREECE_FLAG_MODE_0040) & ~BH_GREECE_FLAG_MODE_0800;
    }

    flags = actor->flags;
    if ((flags & BH_GREECE_FLAG_ATTACK_1000) != 0U) {
        if (actor->state_timer != 0) {
            actor->state_timer = (s16)(actor->state_timer - 1);
        } else {
            actor->vel_y = (s16)(actor->vel_y + 0x40);
        }

        if ((actor->vel_y < 0) && (gArenaWork_0009 < actor->pos_y)) {
            actor->cooldown_1e = 0;
            if ((actor->flags & BH_GREECE_FLAG_ALT_ATTACK) != 0U) {
                CameraAnd_046(actor_idx, 0, 0x18U);
            } else {
                WeaponsAnd_074(&actor->pos_x, 0, actor->home_x, actor->home_y, (s32)actor->home_z);
            }
            actor->flags &= ~BH_GREECE_FLAG_ATTACK_1000;
        }

        if ((actor->flags & BH_GREECE_FLAG_AIRBORNE) == 0U) {
            actor->flags |= BH_GREECE_FLAG_AIRBORNE;
            actor->state_timer = 0;
        }
    } else if ((flags & BH_GREECE_FLAG_AIRBORNE) != 0U) {
        if ((actor->pos_y < gArenaWork_0009) && (actor->vel_y < -0x60)) {
            actor->vel_y = (s16)(actor->vel_y + 0x40);
        }
        if (actor->pos_y < (gArenaWork_0009 - 0x14)) {
            actor->flags &= ~BH_GREECE_FLAG_AIRBORNE;
        }
    } else if (((Core_Routine_037() % 100) == 0) && (actor->cooldown_1e == 0)) {
        s8 cell_x = (s8)(actor->pos_x >> 8);
        s8 cell_z = (s8)(actor->pos_z >> 8);

        if (BhGreece_AreNeighborCellsClear(cell_x, cell_z) != 0) {
            actor->flags |= BH_GREECE_FLAG_AIRBORNE | BH_GREECE_FLAG_ATTACK_1000;
            actor->state_timer = 6;
            actor->vel_y = 0;
        }
    } else {
        actor->vel_y = 0;
    }

    if (actor->pos_y < (gArenaWork_0009 + 5)) {
        DestructiblesAnd_058(actor_idx);
    }

    wing_a = &parts[parts[actor->part_root].child_idx];
    actor->rot_z = (s16)(actor->vel_y * -8);
    wing_b = &parts[wing_a->sibling_idx];
    wing_b->rot_z = actor->rot_z;

    wing_rot = (s16)((f64)BhGreece_SinNorm((u16)(((actor_idx + gBhState_0017) * 0x7D0U) & 0xFFFFU)) * 4000.0);
    wing_a->rot_x = wing_rot;
    wing_b->rot_x = wing_rot;

    if (actor->cooldown_1e != 0) {
        actor->cooldown_1e = (s16)(actor->cooldown_1e - 1);
    }
}

void Greece_Task_041(u8 actor_idx, s16 part_a, s16 part_b) {
    EraGreeceStateBhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];

    actor->flags |= BH_GREECE_FLAG_ATTACK_1000;
    if (((Core_Routine_037() & 1) != 0) && (part_b != BH_GREECE_PART_NONE)) {
        actor->active_part = (u8)part_b;
    } else {
        actor->active_part = (u8)part_a;
    }
    actor->anim_step = 0U;
}

void Greece_Task_042(u8 actor_idx, s16 part_a, s16 part_b) {
    EraGreeceStateBhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];
    EraGreeceStateBhGreecePart *parts = BhGreece_GetParts();
    BhGreeceActorType *types = BhGreece_GetActorTypes();
    BhGreeceAnimFrame *frames = BhGreece_GetAnimFrames();
    EraGreeceStateBhGreecePlayerView *player = BhGreece_GetActivePlayer();
    u8 target_part = actor->active_part;
    u8 type_id = actor->type_id;

    if ((actor->flags & BH_GREECE_FLAG_ATTACK_1000) == 0U) {
        return;
    }

    if (part_a == (s16)target_part) {
        actor->angle_2a = (s16)(actor->angle_2a + 0x1000);
    } else {
        actor->angle_2a = (s16)(actor->angle_2a - 0x1000);
    }

    WorldGrid_074((s16)target_part);
    if (parts[target_part].active_flag == 0) {
        u8 step = actor->anim_step;

        if (step == BH_GREECE_ANIM_STEP_FIRE) {
            actor->flags &= ~BH_GREECE_FLAG_ATTACK_1000;
            return;
        }

        WorldGrid_072(target_part, &frames[step]);
        actor->anim_step = (u8)(actor->anim_step + 1U);
        if (actor->anim_step == BH_GREECE_ANIM_STEP_FIRE) {
            s32 hit_player = 0;
            BhGreeceActorType *archetype;
            s16 muzzle_x;
            s32 world_x;
            s32 world_y;
            s32 world_z;

            WaveAnd_062(actor_idx, 0x64);
            if (part_a == (s16)actor->active_part) {
                hit_player = CameraAnd_053(actor_idx, 0, 1U);
            }
            archetype = &types[type_id];
            if (part_b == (s16)actor->active_part) {
                archetype->muzzle_x = (s16)(-archetype->muzzle_x);
                hit_player = CameraAnd_053(actor_idx, 0x96, 1U);
                archetype->muzzle_x = (s16)(-archetype->muzzle_x);
            }

            if (hit_player != 0) {
                WeaponsAnd_046(&player->pos_x, 0x190, actor->pos_x, actor->pos_z);
            }

            muzzle_x = (part_b == (s16)actor->active_part) ? (s16)(-archetype->muzzle_x) : archetype->muzzle_x;
            WeaponsAnd_070(&actor->pos_x, muzzle_x, archetype->muzzle_y, archetype->muzzle_z, &world_x, &world_y, &world_z);
            DestructiblesAnd_031((s16)world_x, (s16)(world_y + 5), (s16)world_z, 0x50, 0x14);
            HudAnd_011((s16)world_x, (s16)world_y, (s16)world_z, 0, -1, 0, 0x64U, 0xFFU, 0x28U, 0x14U, 0xFFU, 0xFFU, 0x80U);
            DestructiblesAnd_028((s16)world_x, (s16)world_y, (s16)world_z, 0x96, 8, 6, 0x28U, 0xC8U, 0xA6U, 0x85U, 0x2FU);
            WaveAnd_046((s16)world_x, (s16)world_y, (s16)world_z, 3.0f);
        }

        if (actor->anim_step == BH_GREECE_ANIM_STEP_DONE) {
            actor->flags &= ~BH_GREECE_FLAG_ATTACK_1000;
        }
    }
}

void Greece_Task_043(u8 actor_idx) {
    EraGreeceStateBhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];
    EraGreeceStateBhGreecePart *parts = BhGreece_GetParts();
    EraGreeceStateBhGreecePlayerView *player = BhGreece_GetActivePlayer();
    s8 root_child = parts[actor->part_root].child_idx;
    s8 part_a = parts[root_child].sibling_idx;
    s8 part_b = parts[part_a].sibling_idx;

    Greece_Task_042(actor_idx, (s16)part_a, (s16)part_b);
    if (player->vehicle_type == 0U) {
        CameraAnd_052(actor_idx, 0x73, 0x78);
    } else {
        CameraAnd_052(actor_idx, 0x2BC, 0x320);
    }

    if (((actor->flags & BH_GREECE_FLAG_ATTACK_1000) == 0U) &&
        ((actor->status_47 & BH_GREECE_STATUS_RETREAT) == 0U)) {
        s16 max_dist = BhGreece_MaxAxisDistance(actor->pos_x, actor->pos_z, player->pos_x, player->pos_z);

        if ((BhGreece_CheckAngleWindow(actor_idx, (s16)root_child, BH_GREECE_ANGLE_OCTANT_1) == 0) &&
            (max_dist >= 0x79) &&
            (actor->attack_ready != 0U) &&
            (BhGreece_QueryMove(actor_idx, 0, 0x20U) != 0)) {
            actor->cooldown_1e = 8;
        }

        if ((max_dist < 0x79) && (max_dist >= 0x73)) {
            Greece_Task_041(actor_idx, (s16)part_a, (s16)part_b);
        }

        BuildingsAnd_044((s32)actor_idx, (s16)part_b, 0xBB8U);
        BuildingsAnd_044((s32)actor_idx, (s16)part_a, 0xBB8U);
    }

    if (actor->cooldown_1e != 0) {
        actor->cooldown_1e = (s16)(actor->cooldown_1e - 1);
    }
}

void Greece_Task_044(u8 actor_idx) {
    EraGreeceStateBhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];
    EraGreeceStateBhGreecePart *parts = BhGreece_GetParts();
    BhGreeceActorType *types = BhGreece_GetActorTypes();
    s8 part_0;
    s8 part_1;
    s8 part_2;
    s8 sub_1;
    s8 sub_2;
    EraGreeceStateBhGreecePart *node_0;
    EraGreeceStateBhGreecePart *node_1;
    EraGreeceStateBhGreecePart *node_2;
    void *anim_0;
    s32 world_x;
    s32 world_y;
    s32 world_z;
    s16 handle_0;
    u16 yaw;
    s32 cos_off;
    s32 sin_off;

    if ((actor->flags & BH_GREECE_FLAG_ACTIVE_MASK) == 0U) {
        return;
    }

    part_0 = parts[actor->part_root].child_idx;
    node_0 = &parts[part_0];
    part_1 = node_0->sibling_idx;
    node_1 = &parts[part_1];
    part_2 = node_1->sibling_idx;
    node_2 = &parts[part_2];
    sub_1 = node_1->child_idx;
    sub_2 = node_2->child_idx;

    anim_0 = BhGreece_ResolvePartAnim(actor_idx, (s16)part_0);
    WeaponsAnd_070(&actor->pos_x, node_0->offset_x, node_0->offset_y, node_0->offset_z, &world_x, &world_y, &world_z);
    handle_0 = HudAnd_018(
        (s16)world_x,
        (s16)world_y,
        (s16)world_z,
        0x40,
        -8,
        (u16)types[actor->type_id].debris_id,
        anim_0,
        1U
    );
    HudAnd_020(((-(s32)node_0->rot_x - (s32)actor->rot_y) + (s32)BH_GREECE_ANGLE_QUARTER) & 0xFFFF, 0, 0, handle_0);
    DestructiblesAnd_049((s16)world_x, (s16)world_y, (s16)world_z, 0U);
    DestructiblesAnd_049((s16)world_x, (s16)world_y, (s16)world_z, 0x1EU);

    yaw = (u16)actor->rot_y;
    actor->home_x = (s16)world_x;
    actor->home_y = (s16)world_y;
    actor->home_z = (s16)world_z;

    cos_off = (s32)((f64)BhGreece_CosNorm(yaw) * 6.0);
    sin_off = (s32)((f64)BhGreece_SinNorm(yaw) * 6.0);

    BhGreece_RenderWingPart(
        actor_idx,
        actor,
        types,
        (s16)part_1,
        node_1->offset_x,
        node_1->offset_y,
        node_1->offset_z,
        (s8)sin_off,
        (s8)(-cos_off)
    );
    if (sub_1 != BH_GREECE_PART_NONE) {
        EraGreeceStateBhGreecePart *sub_node_1 = &parts[sub_1];
        BhGreece_RenderWingPart(
            actor_idx,
            actor,
            types,
            (s16)sub_1,
            (s16)(sub_node_1->offset_x + node_1->offset_x),
            (s16)(sub_node_1->offset_y + node_1->offset_y),
            (s16)(sub_node_1->offset_z + node_1->offset_z),
            (s8)sin_off,
            (s8)(-cos_off)
        );
    }

    BhGreece_RenderWingPart(
        actor_idx,
        actor,
        types,
        (s16)part_2,
        node_2->offset_x,
        node_2->offset_y,
        node_2->offset_z,
        (s8)(-sin_off),
        (s8)cos_off
    );
    if (sub_2 != BH_GREECE_PART_NONE) {
        EraGreeceStateBhGreecePart *sub_node_2 = &parts[sub_2];
        BhGreece_RenderWingPart(
            actor_idx,
            actor,
            types,
            (s16)sub_2,
            (s16)(sub_node_2->offset_x + node_2->offset_x),
            (s16)(sub_node_2->offset_y + node_2->offset_y),
            (s16)(sub_node_2->offset_z + node_2->offset_z),
            (s8)(-sin_off),
            (s8)cos_off
        );
    }

    CameraAnd_065((s16)part_0);
    CameraAnd_065((s16)part_1);
    CameraAnd_065((s16)part_2);
}

void Greece_Task_045(u8 actor_idx) {
    EraGreeceStateBhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];

    if ((actor->flags & BH_GREECE_FLAG_INITIALIZED) == 0U) {
        WaveAnd_062(actor_idx, 0xF);
        Greece_Task_044(actor_idx);
    }
    CameraAnd_076(actor_idx, 0x3C, 0, 6);
}

void Greece_Task_046(u8 actor_idx) {
    EraGreeceStateBhGreeceActor *actors = BhGreece_GetActors();
    BhGreeceGroupSlot *groups = BhGreece_GetGroupSlots();
    EraGreeceStateBhGreecePart *parts = BhGreece_GetParts();
    EraGreeceStateBhGreecePlayerView *player = BhGreece_GetActivePlayer();
    BhGreeceRgbColor *palette = BhGreece_GetRgbPalette();
    EraGreeceStateBhGreeceActor *actor = &actors[actor_idx];
    BhGreeceGroupSlot *group = &groups[actor->parent_actor_idx];
    s32 rage_mode = 0;
    s32 dist;
    s32 dx;
    s32 dz;
    s8 head_part;
    s8 neck_part;
    EraGreeceStateBhGreecePart *jaw_left;
    EraGreeceStateBhGreecePart *jaw_right;
    EraGreeceStateBhGreecePart *wing_a;
    EraGreeceStateBhGreecePart *wing_b;

    if ((group->flags & BH_GREECE_FLAG_DISABLED_10000) != 0U) {
        return;
    }

    WaveAnd_062(actor_idx, (actor->timer_12 != 0) ? 0x25E : 0x25D);
    dx = actor->pos_x - player->pos_x;
    dz = actor->pos_z - player->pos_z;
    dist = (s32)sqrtf((f32)((dx * dx) + (dz * dz)));

    if ((actor->flags & BH_GREECE_FLAG_RAGE_MASK) == BH_GREECE_FLAG_RAGE_MASK) {
        rage_mode = 1;
    }

    if (dist < 0x212) {
        u32 mask = BH_GREECE_FLAG_INITIALIZED | BH_GREECE_FLAG_ATTACK_1000;
        if (((actors[group->sub_actors[0]].flags & mask) == BH_GREECE_FLAG_ATTACK_1000) ||
            ((actors[group->sub_actors[1]].flags & mask) == BH_GREECE_FLAG_ATTACK_1000)) {
            actor->angle_2a = (s16)(actor->angle_2a - 0x400);
        } else if (((actors[group->sub_actors[2]].flags & mask) == BH_GREECE_FLAG_ATTACK_1000) ||
                   ((actors[group->sub_actors[3]].flags & mask) == BH_GREECE_FLAG_ATTACK_1000)) {
            actor->angle_2a = (s16)(actor->angle_2a + 0x400);
        }
    }

    head_part = parts[actor->part_root].child_idx;
    BuildingsAnd_043((s16)head_part, 0x7D0U);
    neck_part = parts[head_part].sibling_idx;
    BuildingsAnd_043((s16)neck_part, 0x7D0U);

    jaw_left = &parts[parts[neck_part].sibling_idx];
    jaw_right = &parts[jaw_left->sibling_idx];
    wing_a = &parts[jaw_right->sibling_idx];
    wing_b = &parts[wing_a->sibling_idx];

    if ((actor->state_timer < 2) || ((group->flags & BH_GREECE_FLAG_ALERT_8000) != 0U)) {
        if (actor->state_timer <= 0) {
            if (rage_mode != 0) {
                actor->state_timer = (s16)((Core_Routine_037() % 10) + 3);
            } else {
                actor->state_timer = (s16)((Core_Routine_037() % 30) + 0x32);
            }
            if ((group->flags & BH_GREECE_FLAG_ALERT_8000) != 0U) {
                jaw_left->rot_x = 0;
                jaw_right->rot_x = 0;
            }
            group->flags &= ~BH_GREECE_FLAG_ALERT_8000;
            SceneAnd_083((s32)actor_idx, 0x400000);
            WaveAnd_062(actor_idx, 0x17);
        }
        wing_a->offset_y = 0;
        wing_b->offset_y = 0;
    } else {
        wing_a->offset_y = 0x7D00;
        wing_b->offset_y = 0x7D00;
    }

    actor->state_timer = (s16)(actor->state_timer - 1);

    if ((dist < 0x258) &&
        (CameraAnd_014(actor_idx, 0x3E8U) != 0) &&
        (actor->active_part == 0U) &&
        (actor->cooldown_1e == 0) &&
        ((group->flags & BH_GREECE_FLAG_ALERT_8000) == 0U)) {
        actor->active_part = 0x19U;
        actor->rot_z = 0;
        jaw_left->rot_x = 0;
        jaw_right->rot_x = 0;
    }

    if (actor->active_part != 0U) {
        s8 phase_off;

        BhGreece_DecayMomentum(actor);
        wing_a->offset_y = 0;
        wing_b->offset_y = 0;
        phase_off = (s8)(actor->active_part - 0x10U);
        if (actor->active_part >= 0x10U) {
            if (phase_off >= 4) {
                s16 scale = (s16)(9 - phase_off);
                actor->rot_z = (s16)(scale * -0x1F4);
                jaw_left->rot_x = (s16)(-scale * 0x3E8);
                jaw_right->rot_x = (s16)(scale * 0x3E8);
            } else {
                actor->rot_z = (s16)(-phase_off * 0x3E8);
            }

            if (phase_off == 1) {
                s32 fx_x;
                s32 fx_y;
                s32 fx_z;

                WeaponsAnd_071(&actor->pos_x, 1, &fx_x, &fx_y, &fx_z);
                if (BhGreece_CheckFireWindow(actor_idx, 1, 0, 0) != 0) {
                    u16 yaw = (u16)actor->rot_y;
                    s16 cos_val = coss(yaw);
                    s16 sin_val = sins(yaw);
                    s8 burst_vx = (s8)(s32)(((f64)(f32)cos_val / BH_GREECE_FIXED16_SCALE) * 100.0);
                    s8 burst_vz = (s8)(s32)(((f64)(f32)sin_val / BH_GREECE_FIXED16_SCALE) * 100.0);

                    WaveAnd_062(actor_idx, 0x273);
                    DestructiblesAnd_028((s16)fx_x, (s16)fx_y, (s16)fx_z, 0xB4, 0xA, 0, 0x1EU, 0xC8U, 0xA0U, 0x96U, 0U);
                    HudAnd_033(
                        (s16)fx_x,
                        (s16)fx_y,
                        (s16)fx_z,
                        burst_vx,
                        -0x14,
                        burst_vz,
                        0xB4U,
                        0x19U,
                        0x1EU,
                        0x14U,
                        0xA0U,
                        0x96U,
                        0U,
                        0xC8U
                    );
                    actor->cooldown_1e = 0x28;
                }
            }
        } else {
            f32 angle_f = ((f32)((s32)actor->active_part % 4) / 4.0f) * 65535.0f;
            u16 anim_angle = (u16)(u32)angle_f;

            actor->rot_z = (s16)(s32)(((f64)BhGreece_CosNorm(anim_angle) + 1.0) * 500.0);
            jaw_left->rot_x = (s16)(-(s32)actor->active_part * 0x177);
            jaw_right->rot_x = (s16)(actor->active_part * 0x177);
        }
        actor->active_part = (u8)(actor->active_part - 1U);
    } else {
        if ((actor->sub_timer == 0) && ((Core_Routine_037() % 150) == 0) && (dist < 0xBB8)) {
            actor->sub_timer = (s8)((Core_Routine_037() % 50) + 0x32);
        }
        if (actor->sub_timer != 0) {
            BhGreece_DecayMomentum(actor);
            WorldGrid_060(actor_idx, &actor->angle_0e);
        } else if ((actor->flags & (BH_GREECE_FLAG_PHASE_4000 | BH_GREECE_FLAG_ATTACK_1000)) ==
                   (BH_GREECE_FLAG_PHASE_4000 | BH_GREECE_FLAG_ATTACK_1000)) {
            CameraAnd_050(actor_idx, 0x28A, 0x2EE);
        } else {
            CameraAnd_050(actor_idx, 0x1F4, 0x212);
        }
        if (actor->sub_timer != 0) {
            actor->sub_timer = (s8)(actor->sub_timer - 1);
        }
    }

    if (actor->cooldown_1e != 0) {
        actor->cooldown_1e = (s16)(actor->cooldown_1e - 1);
    } else if ((actor->active_part == 0U) &&
               ((dist >= 0x321) || (rage_mode != 0) || ((group->flags & BH_GREECE_FLAG_ALERT_8000) != 0U))) {
        if (CameraAnd_014(actor_idx, 0x400U) != 0) {
            CameraAnd_046(actor_idx, 0, 0x1EU);
        } else {
            CameraAnd_045(actor_idx, 0, (u32)(Core_Routine_037() % 100));
        }
        actor->cooldown_1e = ((rage_mode != 0) || ((group->flags & BH_GREECE_FLAG_ALERT_8000) != 0U))
            ? 5
            : (s16)((Core_Routine_037() % 15) + 0xF);
    }

    if ((rage_mode != 0) || ((group->flags & BH_GREECE_FLAG_ALERT_8000) != 0U)) {
        if (actor->active_part == 0U) {
            f64 jaw_sweep = ((f64)BhGreece_CosNorm((u16)((gBhState_0017 * 0x3A98U) & 0xFFFFU)) + 1.0) * 2000.0;

            actor->rot_z = (s16)(s32)((f64)BhGreece_CosNorm((u16)((gBhState_0017 * 0x5CC60U) & 0xFFFFU)) * 300.0);
            jaw_left->rot_x = (s16)(u32)(65535.0 - jaw_sweep);
            jaw_right->rot_x = (s16)(u32)jaw_sweep;
        }

        if ((group->flags & BH_GREECE_FLAG_ALERT_8000) != 0U) {
            BhGreece_DecayMomentum(actor);
        } else {
            gArenaWork_0041 = 0x280;
            gArenaWork_0060 = 0;
            gArenaWork_0061 = 0;
        }

        if ((rage_mode != 0) &&
            (actor->health < ((s32)gArenaWork_0040 >> 1)) &&
            ((gBhState_0017 & 1U) == 0U) &&
            ((gBhConst_0001 & 3) != 0)) {
            BhGreeceRgbColor *rgb = &palette[gBhState_0004 - 1];
            HudAnd_033(
                actor->pos_x,
                actor->pos_y,
                actor->pos_z,
                0,
                -0x7F,
                0,
                0x14U,
                0xCU,
                8U,
                0xFFU,
                rgb->r,
                rgb->g,
                rgb->b,
                0xFFU
            );
        }

        if (((actor->flags & BH_GREECE_FLAG_BOSS_ACTIVE) != 0U) && ((gBhConst_0001 & 3) != 0)) {
            BhGreeceRgbColor *rgb = &palette[gBhState_0004 - 1];
            HudAnd_033(
                actor->pos_x,
                actor->pos_y,
                actor->pos_z,
                0,
                0x7F,
                0,
                0x78U,
                0xAU,
                0xAU,
                0xFFU,
                rgb->r,
                rgb->g,
                rgb->b,
                0xFFU
            );
        }
    }

    if (((group->flags & BH_GREECE_FLAG_ALERT_8000) != 0U) && ((actor->state_timer % 3) == 0)) {
        SceneAnd_082((s32)actor_idx, (s32)BH_GREECE_FLAG_BOSS_ACTIVE);
    }

    SceneAnd_079((s32)actor_idx, 0xF000);
    SceneAnd_089(actor_idx);
}

s32 Greece_Task_047(u8 actor_idx, void *seq_a, void *seq_b) {
    EraGreeceStateBhGreeceActor *actors = BhGreece_GetActors();
    EraGreeceStateBhGreecePart *parts = BhGreece_GetParts();
    EraGreeceStateBhGreecePlayerView *player = BhGreece_GetActivePlayer();
    EraGreeceStateBhGreeceActor *actor = &actors[actor_idx];
    s16 part_chain[3];
    u8 type_id = actor->type_id;
    u32 flags = actor->flags;

    part_chain[2] = actor->part_root;
    part_chain[0] = parts[part_chain[2]].child_idx;
    part_chain[1] = parts[part_chain[0]].child_idx;

    if ((flags & BH_GREECE_FLAG_PHASE_4000) != 0U) {
        if ((u8)WorldGrid_075(actor_idx, 3U, BH_GREECE_GRID_STEP_4, part_chain, seq_a) == BH_GREECE_GRID_STEP_4) {
            actor->flags &= ~BH_GREECE_FLAG_PHASE_4000;
        }
        if ((actor->anim_step == 2U) && (parts[part_chain[0]].active_flag == 0)) {
            s32 fx_x;
            s32 fx_y;
            s32 fx_z;

            WeaponsAnd_071(&actor->pos_x, 1, &fx_x, &fx_y, &fx_z);
            DestructiblesAnd_031((s16)fx_x, (s16)(fx_y + 5), (s16)fx_z, 0x50, 0xA);
            DestructiblesAnd_028((s16)fx_x, (s16)fx_y, (s16)fx_z, 0x1C2, 8, 6, 0x28U, 0xDCU, 0xA6U, 0x85U, 0x2FU);
            HudAnd_011((s16)fx_x, (s16)fx_y, (s16)fx_z, 0, 0x7F, 0, 0x78U, 0xFFU, 0x3CU, 0x14U, 0x6AU, 0x53U, 0U);
            WaveAnd_062(actor_idx, 0x259);
            WaveAnd_046((s16)fx_x, (s16)fx_y, (s16)fx_z, 5.0f);

            if (CameraAnd_053(actor_idx, 0x50, 1U) != 0) {
                WeaponsAnd_046(&player->pos_x, 0x7D0, actor->pos_x, actor->pos_z);
                if (player->vehicle_type != 0U) {
                    u16 push_angle = (u16)((actor->rot_y + BH_GREECE_ANGLE_QUARTER) & 0xFFFF);
                    s8 push_x = (s8)(s32)(BhGreece_SinNorm(push_angle) * 127.0f);
                    s8 push_z = (s8)(s32)(-BhGreece_CosNorm(push_angle) * 127.0f);

                    WaveAnd_062(actor_idx, 0x258);
                    HudAnd_011(
                        player->pos_x,
                        player->pos_y,
                        player->pos_z,
                        push_x,
                        -0x50,
                        push_z,
                        0xB4U,
                        0xFFU,
                        0x28U,
                        0x14U,
                        0xFFU,
                        0xFFU,
                        0xC8U
                    );
                    return 1;
                }
            } else {
                s16 px = player->pos_x;
                s16 pz = player->pos_z;
                s32 dx = px - fx_x;
                s32 dz = pz - fx_z;
                s32 dist_sq = (dx * dx) + (dz * dz);

                if (dist_sq < BH_GREECE_DIST_SQ_SHOCKWAVE) {
                    s32 falloff = BH_GREECE_DIST_SQ_SHOCKWAVE - dist_sq;
                    if ((player->flags & BH_GREECE_PLAYER_PROTECTED) == 0U) {
                        EraGreeceStateBhGreeceActor *parent = &actors[actor->parent_actor_idx];
                        u16 knock_dir = (u16)Core_Routine_035(
                            (f32)(-(parent->pos_x - px)),
                            (f32)(-(parent->pos_z - pz))
                        );

                        VehiclePhysics_035(
                            &player->pos_x,
                            knock_dir,
                            (s16)(s32)(((f32)falloff / 295.41016f) + 8192.0f),
                            (f32)(falloff * 0x32) / 1210000.0f
                        );
                        player->shake_x = (s16)(0x3E8 - (Core_Routine_037() % 2000));
                        player->shake_y = (s16)(0x3E8 - (Core_Routine_037() % 2000));
                        player->shake_z = (s16)(0x3E8 - (Core_Routine_037() % 2000));
                    }
                }
            }
        }
        return 1;
    }

    if ((flags & BH_GREECE_FLAG_ATTACK_1000) != 0U) {
        u8 step = (u8)WorldGrid_075(actor_idx, 3U, BH_GREECE_GRID_STEP_3, part_chain, seq_a);
        if (step == BH_GREECE_GRID_STEP_3) {
            actor->flags &= ~BH_GREECE_FLAG_ATTACK_1000;
        }
        if (step == BH_GREECE_GRID_STEP_2) {
            WaveAnd_062(actor_idx, 0x131);
            if (((player->flags & BH_GREECE_PLAYER_PROTECTED) == 0U) && (CameraAnd_053(actor_idx, 0x50, 0U) != 0)) {
                s16 ax = actor->pos_x;
                s16 az = actor->pos_z;
                s32 dx = player->pos_x - ax;
                s32 dz = player->pos_z - az;
                s32 launch_y = ((type_id == BH_GREECE_TYPE_HEAVY_A) || (type_id == BH_GREECE_TYPE_HEAVY_B)) ? 0x3C : 0x2A;
                u16 push_angle = (u16)((actor->rot_y + BH_GREECE_ANGLE_QUARTER) & 0xFFFF);
                s8 push_x = (s8)(s32)(BhGreece_SinNorm(push_angle) * 127.0f);
                s8 push_z = (s8)(s32)(-BhGreece_CosNorm(push_angle) * 127.0f);

                if (player->vehicle_type == 0U) {
                    WeaponsAnd_051(&player->pos_x);
                } else {
                    WeaponsAnd_046(&player->pos_x, 0x3E8, ax, az);
                }

                WaveAnd_062(actor_idx, 0x258);
                VehiclePhysics_034(&player->pos_x, (f32)dx / 20.0f, (f32)launch_y, (f32)dz / 20.0f);
                HudAnd_011(
                    player->pos_x,
                    player->pos_y,
                    player->pos_z,
                    push_x,
                    -0x50,
                    push_z,
                    0xB4U,
                    0xFFU,
                    0x28U,
                    0x14U,
                    0xFFU,
                    0xFFU,
                    0xC8U
                );
                BhGreece_ApplyScaledPlayerShake(player);
                actor->flags = (actor->flags & ~BH_GREECE_FLAG_ATTACK_1000) | BH_GREECE_FLAG_PHASE_2000;
                actor->anim_step = 0U;
                parts[part_chain[0]].active_flag = 0;
            }
        }
        return 1;
    }

    if ((flags & BH_GREECE_FLAG_PHASE_2000) != 0U) {
        if ((u8)WorldGrid_075(actor_idx, 3U, BH_GREECE_GRID_STEP_2, part_chain, seq_b) == BH_GREECE_GRID_STEP_2) {
            actor->flags &= ~BH_GREECE_FLAG_PHASE_2000;
        }
        return 1;
    }

    return 0;
}
