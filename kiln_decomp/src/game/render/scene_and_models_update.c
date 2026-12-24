/* Articulated actor animation, spawner hatch attacks, flight banking/altitude control, and beacon activation. */
#include "game_api.h"
#include "render/scene_and_models_update.h"

STATIC_ASSERT(sizeof(SceneAndModelsBhSceneActor) == 0x50, "BhSceneActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhSceneActorType) == 0x68, "BhSceneActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhScenePartNode) == 0x10, "BhScenePartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhScenePartAux) == 0x10, "BhScenePartAux must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhSceneAnimYawEntry) == 0x10, "BhSceneAnimYawEntry must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhSceneKeyframe) == 0x10, "BhSceneKeyframe must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhSceneSlot12) == 0x12, "BhSceneSlot12 must be 0x12 bytes");
STATIC_ASSERT(sizeof(BhSceneRgbColor) == 3, "BhSceneRgbColor must be 3 bytes");
STATIC_ASSERT(sizeof(BhSceneEraProgress) == 8, "BhSceneEraProgress must be 8 bytes");
STATIC_ASSERT(offsetof(SceneAndModelsBhSceneActor, part_root) == 0x0C, "BhSceneActor.part_root must be at 0x0C");
STATIC_ASSERT(offsetof(SceneAndModelsBhSceneActor, type_id) == 0x1A, "BhSceneActor.type_id must be at 0x1A");
STATIC_ASSERT(offsetof(SceneAndModelsBhSceneActor, flags_20) == 0x20, "BhSceneActor.flags_20 must be at 0x20");
STATIC_ASSERT(offsetof(SceneAndModelsBhSceneActor, spawn_type_3C) == 0x3C, "BhSceneActor.spawn_type_3C must be at 0x3C");
STATIC_ASSERT(offsetof(SceneAndModelsBhSceneActor, keyframe_step_4B) == 0x4B, "BhSceneActor.keyframe_step_4B must be at 0x4B");
STATIC_ASSERT(offsetof(BhSceneActorType, slot_1C) == 0x1C, "BhSceneActorType.slot_1C must be at 0x1C");
STATIC_ASSERT(offsetof(BhSceneActorType, max_health_3A) == 0x3A, "BhSceneActorType.max_health_3A must be at 0x3A");
STATIC_ASSERT(offsetof(BhSceneActorType, turn_thresh_42) == 0x42, "BhSceneActorType.turn_thresh_42 must be at 0x42");
STATIC_ASSERT(offsetof(BhSceneActorType, flags_54) == 0x54, "BhSceneActorType.flags_54 must be at 0x54");
STATIC_ASSERT(offsetof(BhScenePartNode, anim_active_0E) == 0x0E, "BhScenePartNode.anim_active_0E must be at 0x0E");
STATIC_ASSERT(offsetof(BhSceneSlot12, state_0C) == 0x0C, "BhSceneSlot12.state_0C must be at 0x0C");

/* Converts a 32-bit guest virtual address into an opaque host pointer without casts. */
static void *BhScene_AddrToPtr(u32 addr) {
    BhSceneAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Returns the base pointer to the 0x50-byte actor slot table at gBhState_0007. */
static SceneAndModelsBhSceneActor *BhScene_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x68-byte actor archetype table at gArenaWork_0010. */
static BhSceneActorType *BhScene_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Returns the base pointer to the 0x10-byte articulated part table at gArenaWork_0002. */
static BhScenePartNode *BhScene_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the base pointer to the 0x10-byte auxiliary part table at gArenaWork_0227. */
static BhScenePartAux *BhScene_GetPartAux(void) {
    void *raw = &gArenaWork_0227;

    return raw;
}

/* Returns the active player or vehicle entity referenced by gBhState_0019. */
static const SceneAndModelsBhScenePlayerEntity *BhScene_GetActivePlayer(void) {
    return BhScene_AddrToPtr(gBhState_0019);
}

/* Returns the RGB palette entry for the active era from gGameData_0009. */
static const BhSceneRgbColor *BhScene_GetEraColor(void) {
    void *raw = &gGameData_0009;
    const BhSceneRgbColor *palette = raw;

    return &palette[gBhState_0004 - 1];
}

/* Invokes WorldGrid_056 with its true single-argument u8 signature. */
static void BhScene_UpdateActorGrid(u8 actor_idx) {
    void *fn_raw = WorldGrid_056;
    BhSceneWorldGridUpdateFn update_fn = fn_raw;

    update_fn(actor_idx);
}

/* Emits one rising hatch smoke puff along the spawner's facing direction. */
static void BhScene_SpawnHatchSmoke(
    const SceneAndModelsBhSceneActor *actor,
    s16 y_offset,
    s8 dir_x,
    s8 dir_z,
    f32 off_x,
    f32 off_z,
    s8 param_y,
    u8 life
) {
    u16 rand_a = (u16)(s16)Core_Routine_037();
    s32 rand_b = Core_Routine_037();

    HudAnd_033((s16)(s32)((f32)actor->pos_x + off_x),
               (s16)(actor->pos_y + y_offset),
               (s16)(s32)((f32)actor->pos_z + off_z),
               dir_x, param_y, dir_z, life, 4U,
               (u8)(((s32)rand_a % BH_SCENE_SMOKE_MOD_A) + BH_SCENE_SMOKE_BASE_A),
               (u8)((rand_b % BH_SCENE_SMOKE_MOD_B) + BH_SCENE_SMOKE_BASE_B),
               BH_SCENE_SMOKE_COLOR_R, BH_SCENE_SMOKE_COLOR_G, BH_SCENE_SMOKE_COLOR_B,
               BH_SCENE_SMOKE_COLOR_A);
}

/* Steps an actor's roll angle back toward zero by |roll_step|. */
static void BhScene_DecayRoll(SceneAndModelsBhSceneActor *actor, s16 roll_step) {
    s16 abs_step = ((s16)(-roll_step) < roll_step) ? roll_step : (s16)(-roll_step);
    s16 cur_roll = actor->roll_08;
    s32 sign = (cur_roll > 0) ? 1 : ((cur_roll < 0) ? -1 : 0);

    actor->roll_08 = (s16)(cur_roll - (sign * abs_step));
}

/* Steps an articulated part through its keyframe sequence, clearing the alert flag once done. */
void SceneAnd_049(u8 actor_idx, s16 part_idx, s16 end_step, void *keyframes_raw) {
    SceneAndModelsBhSceneActor *actor = &BhScene_GetActors()[actor_idx];
    BhScenePartNode *parts = BhScene_GetParts();
    BhSceneKeyframe *keyframes = keyframes_raw;

    if ((actor->flags_20 & BH_SCENE_FLAG_ALERT) != 0U) {
        WorldGrid_074(part_idx);
        if (parts[part_idx].anim_active_0E == 0) {
            u8 step = actor->keyframe_step_4B;

            if (end_step == (s16)step) {
                actor->flags_20 &= ~BH_SCENE_FLAG_ALERT;
                return;
            }
            WorldGrid_072((u8)part_idx, &keyframes[step]);
            actor->keyframe_step_4B = (u8)(step + 1U);
        }
    }
}

/* Finds an active spawner actor with remaining spawn quota and consumes one unit. */
u8 SceneAnd_050(void) {
    SceneAndModelsBhSceneActor *actors = BhScene_GetActors();
    const u8 *active_indices = &gArenaWork_0069;
    s32 i;

    for (i = (s32)gArenaWork_0221; i < (s32)gArenaWork_0222; i++) {
        u8 candidate_idx = active_indices[i];
        SceneAndModelsBhSceneActor *candidate = &actors[candidate_idx];

        if ((candidate->type_id == BH_SCENE_SPAWNER_TYPE_ID) && (candidate->spawn_type_3C != 0)) {
            candidate->spawn_type_3C = (s8)(candidate->spawn_type_3C - 1);
            /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
            return candidate_idx;
        }
    }
    return (u8)BH_SCENE_ACTOR_NONE;
}

/* Spawns a child alien actor in front of the spawner and assigns its initial heading and target. */
s32 SceneAnd_051(u8 spawner_idx) {
    SceneAndModelsBhSceneActor *actors = BhScene_GetActors();
    SceneAndModelsBhSceneActor *spawner = &actors[spawner_idx];
    SceneAndModelsBhSceneActor *child;
    const BhSceneActorType *actor_types = BhScene_GetActorTypes();
    s32 spawn_type = (s32)spawner->spawn_type_3C;
    u8 child_idx;
    s16 spawn_yaw;
    s16 ground_y;

    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
    child_idx = WorldGrid_016((u8)spawn_type);
    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
    if (child_idx == BH_SCENE_ACTOR_NONE) {
        return 0;
    }

    child = &actors[child_idx];
    child->flags_20 |= BH_SCENE_FLAG_SPAWNED_CHILD;
    if (spawn_type == BH_SCENE_TYPE_SPECIAL_A) {
        child->timer_3A = BH_SCENE_SPECIAL_A_TIMER;
    }

    if (spawn_type == BH_SCENE_TYPE_SPECIAL_D) {
        spawn_yaw = (s16)(((Core_Routine_037() % BH_SCENE_SPAWN_YAW_MOD) + spawner->heading_yaw) -
                          BH_SCENE_SPAWN_YAW_BIAS);
    } else {
        spawn_yaw = spawner->heading_yaw;
    }

    child->move_yaw = spawn_yaw;
    child->heading_yaw = spawn_yaw;
    child->pos_x = (s16)(s32)((((f64)(f32)coss((u16)spawner->heading_yaw) / BH_SCENE_FIXED16_SCALE) *
                               BH_SCENE_SPAWN_OFFSET_D) + (f64)spawner->pos_x);
    child->spawner_idx_25 = spawner_idx;
    child->pos_z = (s16)(s32)((((f64)(f32)sins((u16)spawner->heading_yaw) / BH_SCENE_FIXED16_SCALE) *
                               BH_SCENE_SPAWN_OFFSET_D) + (f64)spawner->pos_z);
    child->timer_26 = SceneAnd_050();
    child->speed_fixed = BH_SCENE_SPAWN_INIT_SPEED;
    child->target_x = (s16)(s32)((((f64)(f32)coss((u16)spawn_yaw) / BH_SCENE_FIXED16_SCALE) *
                                  BH_SCENE_SPAWN_TARGET_DIST_D) + (f64)spawner->pos_x);
    child->target_y = spawner->pos_y;
    child->timer_2C = BH_SCENE_SPAWN_INIT_TIMER;
    child->target_z = (s16)(s32)((((f64)(f32)sins((u16)spawn_yaw) / BH_SCENE_FIXED16_SCALE) *
                                  BH_SCENE_SPAWN_TARGET_DIST_D) + (f64)spawner->pos_z);

    if ((actor_types[child->type_id].flags_54 & BH_SCENE_TYPE_FLAG_GROUND_SNAP) != 0U) {
        ground_y = (s16)(PlayerControl_012(child->pos_x, child->pos_z) >> BH_SCENE_TERRAIN_SHIFT);
        WeaponsAnd_001(child->pos_x, child->pos_z, &ground_y);
        child->pos_y = (s16)(ground_y + BH_SCENE_PLAYER_GROUND_OFFSET);
    } else {
        BhScene_UpdateActorGrid(child_idx);
    }
    return 1;
}

/* Transitions an active spawner into its hatch-closing phase once its burst is exhausted. */
void SceneAnd_052(u8 actor_idx) {
    SceneAndModelsBhSceneActor *actor = &BhScene_GetActors()[actor_idx];
    u32 flags = actor->flags_20;

    if (((flags & BH_SCENE_FLAG_DEAD) == 0U) &&
        (actor->spawn_burst_3D == 0) &&
        ((flags & BH_SCENE_FLAG_ATTACK_CLOSING) == 0U) &&
        ((flags & BH_SCENE_FLAG_ATTACK_ACTIVE) != 0U)) {
        actor->flags_20 = flags | BH_SCENE_FLAG_ATTACK_CLOSING;
        actor->timer_2C = 0;
    }
}

/* Animates spawner hatch doors, emits burst smoke/spawns, and fires periodic era-tinted shots. */
void SceneAnd_053(u8 actor_idx, s8 unused_part) {
    SceneAndModelsBhSceneActor *actor = &BhScene_GetActors()[actor_idx];
    const BhSceneActorType *actor_types = BhScene_GetActorTypes();
    BhScenePartNode *parts = BhScene_GetParts();
    s16 root_part = actor->part_root;
    u8 type_id = actor->type_id;
    s8 hatch_a = 0;
    s8 hatch_b = 0;
    u32 flags;

    (void)unused_part;

    if (root_part != BH_SCENE_PART_NONE) {
        s8 child_part = parts[root_part].child_idx;

        if (gBhState_0004 < BH_SCENE_ERA_GREECE) {
            s8 sib_1 = parts[parts[child_part].sibling_idx].sibling_idx;
            s8 sib_2 = parts[sib_1].sibling_idx;
            s8 sib_3 = parts[sib_2].sibling_idx;

            if (sib_3 == BH_SCENE_PART_NONE) {
                hatch_a = sib_1;
                hatch_b = sib_2;
            } else {
                hatch_a = sib_3;
                hatch_b = parts[sib_3].sibling_idx;
            }
        } else {
            hatch_a = parts[parts[child_part].sibling_idx].sibling_idx;
            hatch_b = parts[hatch_a].sibling_idx;
        }
    }

    flags = actor->flags_20;
    if ((flags & BH_SCENE_FLAG_ATTACK_ACTIVE) != 0U) {
        actor->timer_2C = (s16)(actor->timer_2C + 1);
        if ((flags & BH_SCENE_FLAG_ATTACK_CLOSING) != 0U) {
            if (root_part != BH_SCENE_PART_INVALID_U8) {
                s16 close_angle = (s16)((actor->timer_2C * BH_SCENE_HATCH_CLOSE_STEP) + BH_SCENE_HATCH_OPEN_MAX);

                parts[hatch_a].rot_z_06 = (u16)close_angle;
                parts[hatch_b].rot_z_06 = (u16)(s16)(-close_angle);
            }
            if (actor->timer_2C >= BH_SCENE_HATCH_CLOSE_TICKS) {
                flags &= ~BH_SCENE_FLAG_ATTACK_MASK;
                actor->flags_20 = flags;
            }
        } else {
            s16 open_ticks = actor->timer_2C;
            s32 burst_interval;

            if (root_part != BH_SCENE_PART_INVALID_U8) {
                if (open_ticks < BH_SCENE_HATCH_MID_TICKS) {
                    s16 open_angle = (s16)(open_ticks << BH_SCENE_HATCH_OPEN_SHIFT);

                    parts[hatch_a].rot_z_06 = (u16)open_angle;
                    parts[hatch_b].rot_z_06 = (u16)(s16)(-open_angle);
                } else {
                    parts[hatch_a].rot_z_06 = BH_SCENE_HATCH_OPEN_MAX;
                    parts[hatch_b].rot_z_06 = (u16)(s16)(-BH_SCENE_HATCH_OPEN_MAX);
                }
            }

            burst_interval = ((gBhState_0004 == BH_SCENE_ERA_AMERICA) || (gBhState_0004 == BH_SCENE_ERA_SIBERIA))
                                 ? BH_SCENE_BURST_INT_SLOW
                                 : BH_SCENE_BURST_INT_DEFAULT;

            if ((open_ticks >= BH_SCENE_HATCH_OPEN_TICKS) &&
                (((s32)actor_types[type_id].max_health_3A / BH_SCENE_HEALTH_DIVISOR) < actor->health) &&
                ((open_ticks % burst_interval) == 0) &&
                (actor->spawn_burst_3D != 0)) {
                f32 cos_yaw;
                f32 sin_yaw;
                f32 off_x;
                f32 off_z;
                s8 dir_x;
                s8 dir_z;

                WaveAnd_062(actor_idx, BH_SCENE_WAVE_OP_SPAWN);
                cos_yaw = (f32)((f64)(f32)coss((u16)actor->heading_yaw) / BH_SCENE_FIXED16_SCALE);
                sin_yaw = (f32)((f64)(f32)sins((u16)actor->heading_yaw) / BH_SCENE_FIXED16_SCALE);
                off_x = BH_SCENE_SMOKE_OFFSET_F * cos_yaw;
                off_z = BH_SCENE_SMOKE_OFFSET_F * sin_yaw;
                dir_x = (s8)(s32)(BH_SCENE_SMOKE_DIR_SCALE_F * cos_yaw);
                dir_z = (s8)(s32)(BH_SCENE_SMOKE_DIR_SCALE_F * sin_yaw);

                BhScene_SpawnHatchSmoke(actor, BH_SCENE_SMOKE_Y_STEP_1, dir_x, dir_z, off_x, off_z,
                                        BH_SCENE_SMOKE_PARAM_A, BH_SCENE_SMOKE_LIFE_1);
                BhScene_SpawnHatchSmoke(actor, BH_SCENE_SMOKE_Y_STEP_2, dir_x, dir_z, off_x, off_z,
                                        BH_SCENE_SMOKE_PARAM_B, BH_SCENE_SMOKE_LIFE_2);
                BhScene_SpawnHatchSmoke(actor, BH_SCENE_SMOKE_Y_STEP_3, dir_x, dir_z, off_x, off_z,
                                        BH_SCENE_SMOKE_PARAM_C, BH_SCENE_SMOKE_LIFE_2);

                if (actor->spawn_burst_3D != 0) {
                    actor->spawn_burst_3D = (s8)(actor->spawn_burst_3D - 1);
                }
                if (SceneAnd_051(actor_idx) == 0) {
                    SceneAnd_052(actor_idx);
                    flags = actor->flags_20;
                } else {
                    flags = actor->flags_20;
                    actor->spawn_count_24 = (u8)(actor->spawn_count_24 + 1U);
                }
            }
        }
    } else if (actor->timer_26 != 0U) {
        actor->timer_26 = (u8)(actor->timer_26 - 1U);
        flags = actor->flags_20;
    }

    if (((flags & BH_SCENE_FLAG_CAN_ATTACK) != 0U) &&
        (((s32)actor_types[type_id].max_health_3A / BH_SCENE_HEALTH_DIVISOR) < actor->health) &&
        ((gBhState_0004 != BH_SCENE_ERA_GREECE) || (actor->variant_1B != BH_SCENE_BOSS_VARIANT_ALT)) &&
        (((gBhState_0004 < BH_SCENE_ERA_SIBERIA) && ((s32)actor->spawn_count_24 < BH_SCENE_CHILD_SPAWN_CAP_LO)) ||
         ((gBhState_0004 >= BH_SCENE_ERA_SIBERIA) && ((s32)actor->spawn_count_24 < BH_SCENE_CHILD_SPAWN_CAP_HI)))) {
        if ((actor->timer_26 == 0U) && ((flags & BH_SCENE_FLAG_ATTACK_ACTIVE) == 0U)) {
            actor->flags_20 = (flags | BH_SCENE_FLAG_ATTACK_ACTIVE) & ~BH_SCENE_FLAG_ATTACK_CLOSING;
            actor->timer_2C = 0;
            actor->timer_26 = (u8)((Core_Routine_037() % BH_SCENE_SPAWN_COOLDOWN_MOD) + BH_SCENE_SPAWN_COOLDOWN_BASE);
            switch (gBhState_0004) {
            case BH_SCENE_ERA_AMERICA:
                actor->spawn_type_3C = BH_SCENE_TYPE_SPECIAL_D;
                actor->spawn_burst_3D = 6;
                break;
            case BH_SCENE_ERA_JAVA:
                actor->spawn_type_3C = BH_SCENE_TYPE_SPECIAL_A;
                actor->spawn_burst_3D = 3;
                break;
            case BH_SCENE_ERA_SIBERIA:
                actor->spawn_type_3C = BH_SCENE_TYPE_SPECIAL_A;
                actor->spawn_burst_3D = 3;
                break;
            case BH_SCENE_ERA_GREECE:
                if (actor->variant_1B == BH_SCENE_BOSS_VARIANT_ALT) {
                    actor->spawn_type_3C = 7;
                    actor->spawn_burst_3D = 2;
                } else {
                    actor->spawn_type_3C = BH_SCENE_TYPE_SPECIAL_A;
                    actor->spawn_burst_3D = 3;
                }
                break;
            }
        }

        if (actor->attack_cd_46 == 0U) {
            u16 perp_angle = (u16)(actor->heading_yaw + BH_SCENE_QUARTER_TURN);
            f32 sin_perp = (f32)((f64)(f32)sins(perp_angle) / BH_SCENE_FIXED16_SCALE);
            f32 neg_cos_perp = (f32)(-((f64)(f32)coss(perp_angle) / BH_SCENE_FIXED16_SCALE));
            s32 shot_dist;
            s16 shot_x;
            s16 shot_y;
            s16 shot_z;

            if (gBhState_0004 == BH_SCENE_ERA_AMERICA) {
                shot_dist = BH_SCENE_SHOT_DIST_ERA1;
            } else if (gBhState_0004 == BH_SCENE_ERA_GREECE) {
                shot_dist = BH_SCENE_SHOT_DIST_ERA4;
            } else {
                shot_dist = BH_SCENE_SHOT_DIST_DEFAULT;
            }

            shot_x = (s16)(s32)((f32)actor->pos_x + (sin_perp * (f32)shot_dist));
            shot_y = (s16)(actor->pos_y + BH_SCENE_SHOT_Y_OFFSET);
            shot_z = (s16)(s32)((f32)actor->pos_z + (neg_cos_perp * (f32)shot_dist));

            if ((actor->flags_20 & BH_SCENE_FLAG_SHOOT_MASK) != 0U) {
                const BhSceneRgbColor *era_color = BhScene_GetEraColor();

                if ((gBhConst_0001 & BH_SCENE_FRAME_PHASE_MASK) != 0) {
                    HudAnd_033(shot_x, shot_y, shot_z,
                               (s8)(s32)(sin_perp * BH_SCENE_SMOKE_DIR_SCALE_F),
                               0,
                               (s8)(s32)(neg_cos_perp * BH_SCENE_SMOKE_DIR_SCALE_F),
                               BH_SCENE_SMOKE_LIFE_2, 7U,
                               BH_SCENE_SHOT_FX_SIZE, BH_SCENE_SHOT_FX_LIFE,
                               era_color->r, era_color->g, era_color->b, BH_SCENE_SMOKE_COLOR_A);
                }

                DestructiblesAnd_028(shot_x, shot_y, shot_z,
                                     (s16)((Core_Routine_037() + BH_SCENE_SHOT_DEBRIS_BIAS) >>
                                           BH_SCENE_SHOT_DEBRIS_SHIFT),
                                     BH_SCENE_SHOT_DEBRIS_KIND, BH_SCENE_SHOT_DEBRIS_COUNT,
                                     BH_SCENE_SHOT_DEBRIS_RAD, BH_SCENE_SMOKE_COLOR_A,
                                     era_color->r, era_color->g, era_color->b);
                actor->attack_cd_46 = BH_SCENE_SHOT_COOLDOWN;
            }
        }
    }

    if (actor->attack_cd_46 != 0U) {
        actor->attack_cd_46 = (u8)(actor->attack_cd_46 - 1U);
    }
}

/* Coordinates multi-part boss aiming, engagement bursts, and spawner updates for the actor. */
void SceneAnd_054(u8 actor_idx) {
    SceneAndModelsBhSceneActor *actor = &BhScene_GetActors()[actor_idx];
    BhSceneActorType *actor_types = BhScene_GetActorTypes();
    BhScenePartNode *parts = BhScene_GetParts();
    BhScenePartAux *part_aux = BhScene_GetPartAux();
    void *anim_yaws_raw = &gGameData_0147;
    BhSceneAnimYawEntry *anim_yaws = anim_yaws_raw;
    u8 type_id = actor->type_id;
    s8 root_sib = 0;
    s8 child_part_idx;
    BhScenePartNode *child_part;
    s8 grandchild_idx = 0;
    s8 sib_a;
    s8 sib_b;
    u16 part_yaw = 0U;

    if (gBhState_0004 < BH_SCENE_ERA_GREECE) {
        child_part_idx = parts[actor->part_root].child_idx;
        child_part = &parts[child_part_idx];
        grandchild_idx = child_part->child_idx;
        sib_a = parts[child_part->sibling_idx].sibling_idx;
        sib_b = parts[sib_a].sibling_idx;
    } else {
        s8 sub_sib;

        /* On big-endian N64, byte +0x0D is the low byte of the s16 at +0x0C. */
        root_sib = (s8)actor->part_root;
        child_part_idx = parts[root_sib].child_idx;
        child_part = &parts[child_part_idx];
        sub_sib = parts[child_part->sibling_idx].sibling_idx;
        sib_a = parts[sub_sib].sibling_idx;
        sib_b = parts[sib_a].sibling_idx;
        CameraAnd_037(actor_idx, (s16)sib_a, BH_SCENE_CAM_ANGLE_2000);
        CameraAnd_037(actor_idx, (s16)sib_b, BH_SCENE_CAM_ANGLE_2000);
    }

    if (parts[sib_b].sibling_idx != BH_SCENE_PART_NONE) {
        BuildingsAnd_043((s16)sib_a, BH_SCENE_BUILDING_RANGE_2000);
        BuildingsAnd_043((s16)sib_b, BH_SCENE_BUILDING_RANGE_2000);
    } else if (gBhState_0004 != BH_SCENE_ERA_GREECE) {
        sib_a = BH_SCENE_PART_NONE;
        sib_b = BH_SCENE_PART_NONE;
    }

    CameraAnd_033(actor_idx, (s16)child_part_idx, BH_SCENE_CAM_ANGLE_4000);

    if ((actor->flags_20 & BH_SCENE_FLAG_ENGAGE_ACTIVE) != 0U) {
        if (gBhState_0004 < BH_SCENE_ERA_GREECE) {
            s16 part_pair[2];
            s8 grid_state;

            part_pair[0] = (s16)child_part_idx;
            part_pair[1] = (s16)grandchild_idx;
            part_yaw = child_part->rot_z_06;
            if (child_part->anim_active_0E == 0) {
                u8 step = actor->anim_step_36;

                if ((s32)step < BH_SCENE_ANIM_YAW_CAP) {
                    anim_yaws[step].yaw_00 = part_yaw;
                }
            }
            part_aux[child_part_idx].saved_yaw_00 = part_yaw;

            grid_state = WorldGrid_075(actor_idx, 2U, BH_SCENE_GRID_EVAL_CLEAR, part_pair, &gGameData_0148);

            if (actor->anim_step_36 == BH_SCENE_GRID_ANIM_STEP) {
                BhSceneActorType *type_entry = &actor_types[type_id];
                f64 radius = (f64)type_entry->attach_z_24;
                s16 sin_yaw = sins(part_yaw);
                s16 local_x = (s16)(s32)(((f64)(f32)sin_yaw / BH_SCENE_FIXED16_SCALE) * radius);
                s16 local_z = (s16)(s32)((((f64)(f32)coss(part_yaw) / BH_SCENE_FIXED16_SCALE) * radius) +
                                         (f64)child_part->pos_z);
                s32 world_x = 0;
                s32 world_y = 0;
                s32 world_z = 0;

                WeaponsAnd_070(&actor->pos_x, local_x, type_entry->attach_y_22, local_z,
                               &world_x, &world_y, &world_z);
                HudAnd_012((s16)world_x, (s16)world_y, (s16)world_z,
                           BH_SCENE_HUD_FX_PARAM, BH_SCENE_HUD_FX_TIMER, 3U, BH_SCENE_HUD_FX_SCALE);
            }

            if (grid_state == BH_SCENE_GRID_EVAL_DONE) {
                BhSceneActorType *type_entry = &actor_types[type_id];
                s16 saved_z = type_entry->attach_z_24;
                f64 radius = (f64)(s32)saved_z;

                actor->cooldown_1E = 0;
                type_entry->attach_x_20 = (s16)(s32)(((f64)(f32)sins(part_yaw) / BH_SCENE_FIXED16_SCALE) * radius);
                type_entry->attach_z_24 = (s16)(s32)((((f64)(f32)coss(part_yaw) / BH_SCENE_FIXED16_SCALE) * radius) +
                                                     (f64)child_part->pos_z);
                if (CameraAnd_014(actor_idx, BH_SCENE_CONE_QUARTER) == 0) {
                    CameraAnd_043(actor_idx, 0, (s16)(-(s32)part_yaw));
                } else {
                    CameraAnd_046(actor_idx, 0, 0U);
                }
                type_entry->attach_z_24 = saved_z;
                if (actor->timer_3A != 0) {
                    actor->anim_step_36 = 2U;
                }
            }

            if (grid_state == BH_SCENE_GRID_EVAL_CLEAR) {
                actor->flags_20 &= ~BH_SCENE_FLAG_CLEAR_ON_GRID_6;
            }
        } else {
            s16 probe[3];
            s32 world_out[3] = { 0, 0, 0 };
            BhSceneActorType *type_entry = &actor_types[type_id];

            probe[1] = BH_SCENE_PROBE_Y;
            probe[2] = BH_SCENE_PROBE_Z;
            if (gGameData_0149 != 0U) {
                probe[0] = -BH_SCENE_PROBE_X;
                SceneAnd_080(sib_a, probe, world_out);
            } else {
                probe[0] = BH_SCENE_PROBE_X;
                SceneAnd_080(sib_b, probe, world_out);
            }

            probe[0] = (s16)world_out[0];
            probe[1] = (s16)world_out[1];
            probe[2] = (s16)world_out[2];
            SceneAnd_080(root_sib, probe, world_out);

            type_entry->attach_x_20 = (s16)world_out[0];
            type_entry->attach_y_22 = (s16)world_out[1];
            type_entry->attach_z_24 = (s16)world_out[2];
            type_entry->slot_1C = (gBhState_0051 == 2)
                                      ? BH_SCENE_GREECE_SLOT1C_ALT
                                      : BH_SCENE_GREECE_SLOT1C_DEFAULT;

            if (((actor->flags_20 & BH_SCENE_FLAG_ATTACK_MASK) == 0U) &&
                (CameraAnd_014(actor_idx, BH_SCENE_CONE_ENGAGE) != 0) &&
                (CameraAnd_046(actor_idx, 0, 0U) != 0)) {
                actor->cooldown_1E = BH_SCENE_ENGAGE_DELAY_TICKS;
                actor->keyframe_step_4B = 0U;
                actor->flags_20 |= BH_SCENE_FLAG_ALERT;
                gGameData_0149 = (gGameData_0149 == 0U) ? 1U : 0U;
            }

            if (actor->cooldown_1E != 0) {
                actor->cooldown_1E = (s16)(actor->cooldown_1E - 1);
            }
        }
    } else if ((CameraAnd_014(actor_idx, BH_SCENE_CONE_QUARTER) != 0) &&
               ((actor->flags_20 & BH_SCENE_FLAG_ATTACK_ACTIVE) == 0U)) {
        actor->flags_20 |= BH_SCENE_FLAG_ENGAGE_ACTIVE;
        actor->anim_step_36 = 0U;
        actor->timer_3A = (s16)(gBhState_0004 * BH_SCENE_ENGAGE_COOLDOWN_MULT);
        anim_yaws[0].yaw_00 = part_yaw;
        WaveAnd_062(actor_idx, BH_SCENE_WAVE_OP_ENGAGE);
    } else if (actor->timer_3A != 0) {
        actor->timer_3A = (s16)(actor->timer_3A - 1);
    }

    SceneAnd_053(actor_idx, 0);
    if ((actor->flags_20 & BH_SCENE_FLAG_CLEAR_800000) != 0U) {
        actor->flags_20 &= ~BH_SCENE_FLAG_CLEAR_800000;
    }
}

/* Adjusts an actor's vertical climb pitch toward target_y within +/- max_pitch bounds. */
s32 SceneAnd_055(s32 actor_idx, s32 pitch_step, s32 max_pitch, s32 target_y) {
    SceneAndModelsBhSceneActor *actor = &BhScene_GetActors()[(u8)actor_idx];
    s16 cur_pitch = actor->pitch_10;
    s32 delta = 0;

    if (cur_pitch < -max_pitch) {
        delta = pitch_step;
    } else if (cur_pitch < max_pitch) {
        s32 step_4 = pitch_step * 4;
        s32 height_diff = target_y - actor->pos_y;

        if (cur_pitch < 0) {
            height_diff -= cur_pitch;
        }
        if (step_4 < height_diff) {
            delta = pitch_step;
        } else if (height_diff >= 0) {
            delta = (s32)((f32)(((step_4 - height_diff) * BH_SCENE_PITCH_BLEND_NUM) + (pitch_step * height_diff)) /
                          (f32)step_4);
        }
    }

    actor->pitch_10 = (s16)(cur_pitch + delta);
    return delta;
}

/* Ramps and clamps an actor's roll angle based on steering yaw delta or decay mode. */
void SceneAnd_056(u8 actor_idx, s16 roll_step, s16 max_roll) {
    SceneAndModelsBhSceneActor *actor = &BhScene_GetActors()[actor_idx];
    const BhSceneActorType *actor_types = BhScene_GetActorTypes();
    s16 cur_roll;
    s16 neg_limit;

    if ((actor->flags_20 & BH_SCENE_FLAG_BANK_DECAY) != 0U) {
        BhScene_DecayRoll(actor, roll_step);
    } else {
        s16 turn_thresh = actor_types[actor->type_id].turn_thresh_42;
        s16 yaw_diff = (s16)(actor->desired_yaw_2A - actor->move_yaw);

        if ((s16)(-turn_thresh) >= yaw_diff) {
            actor->roll_08 = (s16)(actor->roll_08 - roll_step);
        } else if (turn_thresh < yaw_diff) {
            actor->roll_08 = (s16)(actor->roll_08 + roll_step);
        } else {
            BhScene_DecayRoll(actor, roll_step);
        }
    }

    cur_roll = actor->roll_08;
    neg_limit = (s16)(-max_roll);
    if (max_roll < cur_roll) {
        actor->roll_08 = max_roll;
    } else if (cur_roll < neg_limit) {
        actor->roll_08 = neg_limit;
    }
}

/* Updates airborne unit banking, rotor tilt, terrain-relative altitude, and rotor spin. */
void SceneAnd_057(u8 actor_idx, s32 hover_offset, s32 unused_param, s16 rotor_part_idx) {
    SceneAndModelsBhSceneActor *actor = &BhScene_GetActors()[actor_idx];
    const BhSceneActorType *actor_types = BhScene_GetActorTypes();
    BhScenePartNode *parts = BhScene_GetParts();
    const SceneAndModelsBhScenePlayerEntity *player = BhScene_GetActivePlayer();
    u8 type_id = actor->type_id;
    s32 follow_player_y = 0;
    s16 cur_speed;
    s16 cruise_speed;
    s32 tilt_delta;
    s32 floor_y;
    s16 target_y;
    s16 cur_y;

    (void)unused_param;

    WaveAnd_062(actor_idx, BH_SCENE_WAVE_OP_FLIGHT);
    WorldGrid_058(actor_idx);
    SceneAnd_056(actor_idx, BH_SCENE_ROLL_STEP, BH_SCENE_ROLL_LIMIT);

    if ((actor->flags_20 & BH_SCENE_FLAG_HOVER_PLAYER) != 0U) {
        follow_player_y = (s32)(player->flags_20 & BH_SCENE_PLAYER_FLAG_AIRBORNE);
        if ((follow_player_y != 0) && (gArenaWork_0009 >= player->pos_y)) {
            follow_player_y = 0;
        }
    }

    cur_speed = actor->speed_fixed;
    cruise_speed = actor_types[type_id].move_speed_40;
    tilt_delta = (s32)(((f32)(cur_speed - actor->timer_2C) / (f32)cruise_speed) * BH_SCENE_TILT_SCALE_F * 2.0f);
    if ((tilt_delta == 0) || (cur_speed >= (cruise_speed - (actor_types[type_id].speed_step_3E * 2)))) {
        if (actor->tilt_0A >= (BH_SCENE_TILT_MIN + 1)) {
            actor->tilt_0A = (s16)(actor->tilt_0A - BH_SCENE_TILT_DECAY);
        }
    } else {
        actor->tilt_0A = (s16)(actor->tilt_0A + tilt_delta);
    }

    if (actor->tilt_0A < (BH_SCENE_TILT_MIN + 1)) {
        actor->tilt_0A = BH_SCENE_TILT_MIN;
    }
    if (actor->tilt_0A >= BH_SCENE_TILT_MAX) {
        actor->tilt_0A = BH_SCENE_TILT_MAX;
    }

    floor_y = PlayerControl_012(actor->pos_x, actor->pos_z) >> BH_SCENE_TERRAIN_SHIFT;
    if (floor_y < gArenaWork_0009) {
        floor_y = gArenaWork_0009;
    }
    if (actor->target_y >= floor_y) {
        floor_y = (s32)actor->target_y;
    }

    target_y = (s16)(hover_offset + floor_y);
    if (follow_player_y != 0) {
        target_y = (s16)(player->pos_y + BH_SCENE_PLAYER_HOVER_OFFSET);
    }

    cur_y = actor->pos_y;
    if (target_y < cur_y) {
        s16 min_y = (s16)(cur_y - BH_SCENE_ALTITUDE_STEP);

        actor->pos_y = (min_y < target_y) ? target_y : min_y;
    } else if (cur_y < target_y) {
        s16 max_y = (s16)(cur_y + BH_SCENE_ALTITUDE_STEP);

        actor->pos_y = (target_y < max_y) ? target_y : max_y;
    }

    actor->timer_2C = actor->speed_fixed;
    parts[rotor_part_idx].rot_z_06 = (u16)(parts[rotor_part_idx].rot_z_06 + BH_SCENE_SPIN_DELTA);
}

/* Steers an airborne unit around the player's flank when facing them, or pursues at range. */
void SceneAnd_058(u8 actor_idx) {
    SceneAndModelsBhSceneActor *actor = &BhScene_GetActors()[actor_idx];
    const SceneAndModelsBhScenePlayerEntity *player = BhScene_GetActivePlayer();
    s16 dx = (s16)(actor->pos_x - player->pos_x);
    s16 dz = (s16)(actor->pos_z - player->pos_z);
    s16 rel_angle = (s16)(Core_Routine_035((f32)dx, (f32)dz) - player->heading_yaw);
    s16 abs_angle;

    if ((actor->state_47 & BH_SCENE_STATE_PATROL_LOCK) == 0U) {
        abs_angle = ((s16)(-rel_angle) < rel_angle) ? rel_angle : (s16)(-rel_angle);
        if (abs_angle < BH_SCENE_QUARTER_TURN) {
            s16 orbit_angle;

            actor->flags_20 &= ~(BH_SCENE_FLAG_HOVER_PLAYER | BH_SCENE_FLAG_ALERT);
            if (rel_angle > 0) {
                orbit_angle = (s16)(player->heading_yaw + BH_SCENE_ORBIT_OFFSET_ANGLE);
            } else {
                orbit_angle = (s16)(player->heading_yaw - BH_SCENE_ORBIT_OFFSET_ANGLE);
            }

            actor->target_x = (s16)(s32)((((f64)(f32)coss((u16)orbit_angle) / BH_SCENE_FIXED16_SCALE) *
                                          BH_SCENE_ORBIT_RADIUS_D) + (f64)player->pos_x);
            actor->target_z = (s16)(s32)((((f64)(f32)sins((u16)orbit_angle) / BH_SCENE_FIXED16_SCALE) *
                                          BH_SCENE_ORBIT_RADIUS_D) + (f64)player->pos_z);
            actor->target_y = player->pos_y;
        }
    }

    abs_angle = ((s16)(-rel_angle) < rel_angle) ? rel_angle : (s16)(-rel_angle);
    if (abs_angle >= BH_SCENE_CONE_FLEE_MIN) {
        actor->flags_20 |= BH_SCENE_FLAG_ALERT;
    }

    if ((actor->flags_20 & BH_SCENE_FLAG_ALERT) != 0U) {
        CameraAnd_050(actor_idx, BH_SCENE_ORBIT_PARAM_A, BH_SCENE_ORBIT_PARAM_B);
        actor->flags_20 |= BH_SCENE_FLAG_HOVER_PLAYER;
        return;
    }

    WorldGrid_057(actor_idx);
}

/* Scans the 15-entry auxiliary slot table backwards from gArenaWork_0290 for an unused entry. */
void *SceneAnd_059(void) {
    void *raw = &gArenaWork_0290;
    BhSceneSlot12 *slot = raw;
    s32 remaining;

    for (remaining = BH_SCENE_SLOT12_SCAN_COUNT; remaining != 0; remaining--) {
        if (slot->state_0C == BH_SCENE_PART_NONE) {
            return slot;
        }
        slot--;
    }
    return NULL;
}

/* Activates an era beacon, updates stage completion records, or dispatches alternate beacon mode. */
void SceneAnd_060(s32 beacon_idx, s32 mode_arg) {
    gArenaWork_0296 = 1;
    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
    if (gArenaWork_0331 == 0U) {
        s32 result;

        gBhState_0027 = beacon_idx + 1;
        result = Render_Routine_051(mode_arg);
        VehiclePhysics_124();

        if (result == BH_SCENE_BEACON_RES_CLEAR) {
            void *eras_raw = &gBhState_0207;
            BhSceneEraProgress *eras = eras_raw;
            const BhScenePlayerScore *player = BhScene_AddrToPtr(gBhState_0214);
            BhSceneEraProgress *era = &eras[gBhState_0004 - 1];

            era->score = player->score;
            era->humans_saved = (u16)gBhState_0180;
            era->time_seconds = (u16)(gBhState_0206 / BH_SCENE_BEACON_TIMER_DIV);
            gBhState_0127 = 1;
            return;
        }

        if (result == BH_SCENE_BEACON_RES_ALT) {
            SceneAnd_066(beacon_idx);
        }
    }
}
