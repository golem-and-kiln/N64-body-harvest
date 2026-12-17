/* Actor death, explosion, part-splitting, and ground-impact sequence handlers. */
#include "game_api.h"
#include "render/camera_and_projection_handlers.h"

STATIC_ASSERT(sizeof(BhCamHndActor) == 0x50, "BhCamHndActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhCamHndPart) == 0x10, "BhCamHndPart must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhCamHndActorType) == 0x68, "BhCamHndActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhCamHndDamageEntry) == 0x18, "BhCamHndDamageEntry must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhCamHndRgbColor) == 0x03, "BhCamHndRgbColor must be 0x03 bytes");

/* Returns a typed actor slot pointer for actor_idx inside gBhState_0007. */
static BhCamHndActor *BhCamHnd_GetActor(s32 actor_idx) {
    void *raw = &gBhState_0007;
    BhCamHndActor *actors = raw;

    return &actors[(u32)actor_idx & BH_CAM_HND_ACTOR_MASK];
}

/* Returns the base pointer to the actor archetype table at gArenaWork_0010. */
static const BhCamHndActorType *BhCamHnd_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;
    const BhCamHndActorType *types = raw;

    return types;
}

/* Returns the base pointer to the articulated part table at gArenaWork_0002. */
static const BhCamHndPart *BhCamHnd_GetParts(void) {
    void *raw = &gArenaWork_0002;
    const BhCamHndPart *parts = raw;

    return parts;
}

/* Returns the RGB palette entry for the active era from gGameData_0009. */
static const BhCamHndRgbColor *BhCamHnd_GetEraColor(void) {
    void *raw = &gGameData_0009;
    const BhCamHndRgbColor *palette = raw;

    return &palette[gBhState_0004 - 1];
}

/* Converts a 32-bit guest address in gBhState_0019 into an s16 pointer without pointer casts. */
static s16 *BhCamHnd_GetPlayerPtr(void) {
    BhCamHndAddrConv conv = { 0 };

    conv.addr = (uintptr_t)gBhState_0019;
    return conv.ptr;
}

/* Invokes WorldGrid_056 with its true single-argument u8 signature. */
static void BhCamHnd_UpdateActorGrid(u8 actor_idx) {
    void *fn_raw = WorldGrid_056;
    BhCamHndWorldGridUpdateFn update_fn = fn_raw;

    update_fn(actor_idx);
}

/* Invokes CameraAnd_069 and returns its resolved part-transform pointer. */
static void *BhCamHnd_ResolvePartAnim(u8 actor_idx, s16 part_idx) {
    void *fn_raw = CameraAnd_069;
    BhCamHndResolvePartFn resolve_fn = fn_raw;

    return resolve_fn(actor_idx, part_idx);
}

/* Invokes DestructiblesAnd_035 and returns its spawned destructible handle. */
static s16 BhCamHnd_SpawnDestructible(s16 pos_x, s16 pos_y, s16 pos_z, u16 radius, u8 kind) {
    void *fn_raw = DestructiblesAnd_035;
    BhCamHndSpawnDestructFn spawn_fn = fn_raw;

    return spawn_fn(pos_x, pos_y, pos_z, radius, kind);
}

/* Scales an actor radius by 1.5 and converts to an unsigned 16-bit effect parameter. */
static u16 BhCamHnd_ScaleRadius15(s16 radius) {
    f64 scaled = (f64)radius * BH_CAM_HND_RADIUS_MULT_D;

    return (u16)(u32)scaled;
}

void CameraAnd_073(s32 actor_arg) {
    BhCamHndActor *actor = BhCamHnd_GetActor(actor_arg);
    u32 flags = actor->flags_20;
    u8 parent_idx;

    if ((flags & BH_CAM_HND_FLAG_DEAD_OR_DYING) != 0U) {
        return;
    }

    if (((flags & BH_CAM_HND_FLAG_ACTIVE_MASK) != 0U) && ((gBhConst_0001 & 3) != 0)) {
        u16 rand_x = (u16)Core_Routine_037();
        u16 rand_z = (u16)Core_Routine_037();
        u16 rand_size = (u16)Core_Routine_037();
        s32 rand_alpha = Core_Routine_037();
        s8 vel_x = (s8)(((s32)rand_x % 50) - 0x19);
        s8 vel_z = (s8)(((s32)rand_z % 50) - 0x19);
        u8 scale = (u8)(((s32)rand_size % 8) + 0x0C);
        u8 alpha = (u8)((rand_alpha % 35) + 0x69);

        HudAnd_033(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            vel_x,
            0x50,
            vel_z,
            0x19U,
            5U,
            scale,
            alpha,
            0U,
            0xFFU,
            0U,
            0xFFU
        );
    }

    parent_idx = actor->parent_idx;
    actor->timer_2C = 0;
    if (parent_idx != BH_CAM_HND_INVALID_IDX) {
        BhCamHndActor *parent = BhCamHnd_GetActor((s32)parent_idx);
        BhCamHndActor *grandparent;

        parent->stage_26 = (u8)(parent->stage_26 + 1U);
        if (((parent->flags_20 & (BH_CAM_HND_FLAG_DEAD_OR_DYING | BH_CAM_HND_FLAG_SKIP_TIMER_200K | BH_CAM_HND_FLAG_ALERT_8000)) == 0U) &&
            (gBhState_0453 == 0)) {
            parent->timer_2C = BH_CAM_HND_PARENT_RESET_TIMER;
        }

        grandparent = BhCamHnd_GetActor((s32)parent->parent_idx);
        grandparent->health_1C = (s16)(grandparent->health_1C - 1);
        if (grandparent->health_1C == 0) {
            grandparent->flags_20 |= BH_CAM_HND_FLAG_TRIGGER_4000;
            CameraAnd_054(parent_idx);
        }
    }
}

void CameraAnd_074(s32 actor_arg) {
    BhCamHndActor *actor = BhCamHnd_GetActor(actor_arg);

    if ((actor->flags_20 & BH_CAM_HND_FLAG_DEAD_OR_DYING) == 0U) {
        if ((actor->state_47 & BH_CAM_HND_STATE_PLAYER_HIT) != 0U) {
            void *dmg_raw = &gGameData_0358;
            const BhCamHndDamageEntry *damage_table = dmg_raw;

            WeaponsAnd_053(BhCamHnd_GetPlayerPtr(), damage_table[actor->stage_26].amount);
        }
        DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, BH_CAM_HND_DESTRUCT_RADIUS_DEF, 0U);
        actor->timer_2C = BH_CAM_HND_TIMER_ONE;
        return;
    }

    DestructiblesAnd_050(actor->pos_x, actor->pos_y, actor->pos_z, 0U);
}

void CameraAnd_075(u8 actor_idx) {
    BhCamHndActor *actor = BhCamHnd_GetActor((s32)actor_idx);

    AlienHarvesters_030(&actor->pos_x);
    if ((actor->flags_20 & BH_CAM_HND_FLAG_DEAD_OR_DYING) == 0U) {
        if (gBhState_0004 != BH_CAM_HND_ERA_COMET) {
            actor->timer_2C = BH_CAM_HND_TIMER_ONE;
            return;
        }

        actor->timer_2C = BH_CAM_HND_TIMER_BOSS_IDLE;
        actor->count_24 = 7U;
        if ((actor->stage_26 == 0U) && ((gBhConst_0001 & 3) != 0)) {
            HudAnd_033(
                actor->pos_x,
                (s16)(actor->pos_y + 0x28),
                actor->pos_z,
                0,
                0x7F,
                0,
                0x32U,
                3U,
                0x14U,
                0xFFU,
                0U,
                0xFFU,
                0U,
                0xFFU
            );
        }
        WaveAnd_062(actor_idx, BH_CAM_HND_WAVE_OP_BOSS);
        TerrainCollision_091();
        return;
    }

    if (actor->timer_2C == BH_CAM_HND_TIMER_BOSS_TRIGGER) {
        PlayerControl_044();
    }

    if (((gBhState_0017 & 7U) == 0U) && ((gBhConst_0001 & 3) != 0)) {
        HudAnd_033(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            0,
            0x7F,
            0,
            5U,
            6U,
            8U,
            0xFFU,
            0U,
            0xFFU,
            0U,
            0xFFU
        );
    }
}

void CameraAnd_076(u8 actor_idx, s32 timer_val, s32 hit_kind, s32 end_kind) {
    BhCamHndActor *actor = BhCamHnd_GetActor((s32)actor_idx);
    const BhCamHndActorType *types = BhCamHnd_GetActorTypes();
    u32 flags = actor->flags_20;
    u8 type_id = actor->type_id;

    if ((flags & BH_CAM_HND_FLAG_DEAD_OR_DYING) == 0U) {
        if ((flags & BH_CAM_HND_FLAG_ACTIVE_MASK) != 0U) {
            DestructiblesAnd_035(
                actor->pos_x,
                actor->pos_y,
                actor->pos_z,
                (u16)types[type_id].radius_0C,
                (u8)hit_kind
            );
        }
        actor->timer_2C = (s16)timer_val;
        return;
    }

    if ((actor->timer_2C == BH_CAM_HND_TIMER_ONE) && ((flags & BH_CAM_HND_FLAG_ACTIVE_MASK) != 0U)) {
        DestructiblesAnd_035(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            (u16)types[type_id].radius_0C,
            (u8)end_kind
        );
    }
}

void CameraAnd_077(u8 actor_idx) {
    BhCamHndActor *actor = BhCamHnd_GetActor((s32)actor_idx);
    const BhCamHndActorType *types = BhCamHnd_GetActorTypes();
    u8 type_id = actor->type_id;

    if ((actor->flags_20 & BH_CAM_HND_FLAG_DEAD_OR_DYING) == 0U) {
        WaveAnd_062(actor_idx, BH_CAM_HND_WAVE_OP_0D);
        if ((actor->flags_20 & BH_CAM_HND_FLAG_ACTIVE_MASK) != 0U) {
            s16 radius = types[type_id].radius_0C;

            DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, (u16)(radius * 2), 0U);
            if ((actor->flags_20 & BH_CAM_HND_FLAG_SKIP_HUD_1000) == 0U) {
                u16 effect_scale = BhCamHnd_ScaleRadius15(radius);

                actor->hud_handle_38 = HudAnd_001(
                    actor->pos_x,
                    (s16)(actor->pos_y + 0x1E),
                    actor->pos_z,
                    effect_scale,
                    0x3CU,
                    0xF0U,
                    0x78U,
                    0U
                );
            }
            actor->timer_2C = BH_CAM_HND_TIMER_EXPLODE_DELAY;
            actor->desired_yaw_2A = (s16)(actor->move_yaw + BH_CAM_HND_ANGLE_HALF);
            actor->speed_fixed = -0x100;
            actor->flags_20 &= ~BH_CAM_HND_FLAG_CLEAR_40;
            actor->move_yaw = actor->heading_yaw;
        }
    } else {
        s16 timer = actor->timer_2C;

        if (timer >= BH_CAM_HND_TIMER_FALL_MIN) {
            WorldGrid_060(actor_idx, &actor->move_yaw);
        } else if (timer == BH_CAM_HND_TIMER_SPEED_STAGE) {
            actor->speed_fixed = -0x20;
        } else {
            actor->move_yaw = (s16)(actor->move_yaw - BH_CAM_HND_YAW_SPIN_STEP);
            actor->heading_yaw = actor->move_yaw;
            CameraAnd_057(actor_idx);
            if (actor->timer_2C == BH_CAM_HND_TIMER_ONE) {
                actor->hud_handle_38 = -1;
                if ((actor->flags_20 & BH_CAM_HND_FLAG_ACTIVE_MASK) != 0U) {
                    DestructiblesAnd_035(
                        actor->pos_x,
                        actor->pos_y,
                        actor->pos_z,
                        (u16)types[type_id].radius_0C,
                        2U
                    );
                }
            }
        }
    }

    if ((actor->timer_2C == BH_CAM_HND_TIMER_ONE) && ((gBhConst_0001 & 3) != 0)) {
        const BhCamHndRgbColor *rgb = BhCamHnd_GetEraColor();

        HudAnd_033(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            0,
            1,
            0,
            0x50U,
            4U,
            0x14U,
            0x80U,
            rgb->r,
            rgb->g,
            rgb->b,
            0xFFU
        );
    }

    if (actor->hud_handle_38 != BH_CAM_HND_HUD_NONE) {
        HudAnd_002(actor->pos_x, (s16)(actor->pos_y + 0x1E), actor->pos_z, actor->hud_handle_38);
    }

    WaveAnd_062(actor_idx, BH_CAM_HND_WAVE_OP_1F);
    BhCamHnd_UpdateActorGrid(actor_idx);
}

void CameraAnd_078(s32 actor_arg) {
    u8 actor_idx = (u8)((u32)actor_arg & BH_CAM_HND_ACTOR_MASK);
    BhCamHndActor *actor = BhCamHnd_GetActor((s32)actor_idx);

    if ((actor->flags_20 & BH_CAM_HND_FLAG_ACTIVE_MASK) != 0U) {
        BhCamHndActor *parent;

        WaveAnd_062(actor_idx, BH_CAM_HND_WAVE_OP_10);
        actor->timer_2C = BH_CAM_HND_TIMER_FALL_START;
        parent = BhCamHnd_GetActor((s32)actor->parent_idx);
        if (parent->sub_actor_1B != BH_CAM_HND_INVALID_IDX) {
            WorldGrid_018(parent->sub_actor_1B);
        }
        if (parent->sub_actor_1E != BH_CAM_HND_INVALID_IDX) {
            WorldGrid_018(parent->sub_actor_1E);
        }
        parent->flags_20 |= BH_CAM_HND_FLAG_TRIGGER_4000;
    }
}

void CameraAnd_079(u8 actor_idx) {
    BhCamHndActor *actor = BhCamHnd_GetActor((s32)actor_idx);
    const BhCamHndPart *parts = BhCamHnd_GetParts();
    const BhCamHndActorType *types = BhCamHnd_GetActorTypes();
    s16 part_idx = (s16)parts[actor->part_root].child_idx;
    s32 world_x = 0;
    s32 world_y = 0;
    s32 world_z = 0;

    if ((actor->flags_20 & BH_CAM_HND_FLAG_DEAD_OR_DYING) == 0U) {
        u16 rot_angle;
        f32 vel_x_f;
        f64 cos_norm;
        const BhCamHndPart *part;

        CameraAnd_078((s32)actor_idx);
        if ((actor->flags_20 & BH_CAM_HND_FLAG_ACTIVE_MASK) != 0U) {
            u16 rand_b = (u16)Core_Routine_037();
            s32 rand_a = Core_Routine_037();
            s32 bit_mask = (1 << (rand_a % 3)) | (1 << (((s32)rand_b % 3) + 3));

            AlienHarvesters_054((s32)(actor->flags_20 & BH_CAM_HND_FLAG_GROUP_ID_MASK), bit_mask & 0xFF);
        }

        rot_angle = (u16)(actor->heading_yaw + BH_CAM_HND_ANGLE_QUARTER);
        vel_x_f = (f32)(((f64)(f32)sins(rot_angle) / BH_CAM_HND_TRIG_SCALE_D) * BH_CAM_HND_VEL_SCALE_D);
        cos_norm = (f64)(f32)coss(rot_angle) / BH_CAM_HND_TRIG_SCALE_D;
        part = &parts[part_idx];
        CameraAnd_066(
            actor_idx,
            part_idx,
            part->offset_x,
            part->offset_y,
            part->offset_z,
            (s8)(s32)vel_x_f,
            5,
            (s8)(s32)(f32)(cos_norm * -BH_CAM_HND_VEL_SCALE_D)
        );
        WeaponsAnd_070(
            &actor->pos_x,
            part->offset_x,
            (s16)(part->offset_y - BH_CAM_HND_ANGLE_HALF),
            part->offset_z,
            &world_x,
            &world_y,
            &world_z
        );
        DestructiblesAnd_049((s16)world_x, (s16)world_y, (s16)world_z, 0U);
        return;
    }

    WaveAnd_062(actor_idx, BH_CAM_HND_WAVE_OP_12);
    if ((actor->timer_2C % 6) == 0) {
        const BhCamHndRgbColor *rgb = BhCamHnd_GetEraColor();
        u16 rand_x;
        u16 rand_y;
        u16 rand_z;
        s32 rand_scale;

        if ((gBhConst_0001 & 3) != 0) {
            const BhCamHndPart *part = &parts[part_idx];
            u16 rot_angle = (u16)(actor->heading_yaw + BH_CAM_HND_ANGLE_QUARTER);
            f32 sin_norm = (f32)((f64)(f32)sins(rot_angle) / BH_CAM_HND_TRIG_SCALE_D);
            f32 neg_cos_norm = (f32)(-((f64)(f32)coss(rot_angle) / BH_CAM_HND_TRIG_SCALE_D));

            WeaponsAnd_070(
                &actor->pos_x,
                part->offset_x,
                (s16)(part->offset_y - BH_CAM_HND_ANGLE_HALF),
                part->offset_z,
                &world_x,
                &world_y,
                &world_z
            );
            HudAnd_033(
                (s16)world_x,
                (s16)world_y,
                (s16)world_z,
                (s8)(s32)(sin_norm * BH_CAM_HND_SMOKE_DIR_SCALE_F),
                0,
                (s8)(s32)(neg_cos_norm * BH_CAM_HND_SMOKE_DIR_SCALE_F),
                0x28U,
                0x0AU,
                0x14U,
                0x32U,
                rgb->r,
                rgb->g,
                rgb->b,
                0xFFU
            );
        }

        rand_x = (u16)Core_Routine_037();
        rand_y = (u16)Core_Routine_037();
        rand_z = (u16)Core_Routine_037();
        rand_scale = Core_Routine_037();
        DestructiblesAnd_028(
            (s16)((((s32)rand_x >> 8) + actor->pos_x) - 0x80),
            (s16)(((s32)rand_y >> 10) + actor->pos_y),
            (s16)((((s32)rand_z >> 8) + actor->pos_z) - 0x80),
            (s16)((rand_scale + 0xFA) >> 9),
            8,
            6,
            0x28U,
            0xC8U,
            rgb->r,
            rgb->g,
            rgb->b
        );
    }

    if (actor->tilt_0A < BH_CAM_HND_TILT_MAX) {
        actor->tilt_0A = (s16)(actor->tilt_0A + BH_CAM_HND_TILT_STEP);
        if (actor->timer_2C >= BH_CAM_HND_TIMER_FALL_MIN) {
            actor->pos_y = (s16)(actor->pos_y - 1);
        }
    }

    if ((actor->timer_2C == BH_CAM_HND_TIMER_DROP_STAGE) && ((actor->flags_20 & BH_CAM_HND_FLAG_ACTIVE_MASK) != 0U)) {
        s16 radius = types[actor->type_id].radius_0C;
        s16 debris_id = BhCamHnd_SpawnDestructible(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            (u16)(radius / 2),
            0U
        );
        s32 i;

        for (i = 0; i < (s32)actor->count_24; i++) {
            u16 effect_scale = BhCamHnd_ScaleRadius15(types[actor->type_id].radius_0C);

            HudAnd_018(
                actor->pos_x,
                actor->pos_y,
                actor->pos_z,
                0x10,
                debris_id,
                effect_scale,
                &gRspSegment_0013,
                1U
            );
        }
    } else if ((actor->timer_2C == BH_CAM_HND_TIMER_ONE) && ((actor->flags_20 & BH_CAM_HND_FLAG_ACTIVE_MASK) != 0U)) {
        DestructiblesAnd_035(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            (u16)types[actor->type_id].radius_0C,
            6U
        );
        if ((actor->flags_20 & BH_CAM_HND_FLAG_HARVESTER_CALL) != 0U) {
            AlienHarvesters_052((s8)(actor->flags_20 & BH_CAM_HND_FLAG_GROUP_ID_MASK));
            actor->flags_20 &= ~BH_CAM_HND_FLAG_HARVESTER_CALL;
        }
    }
}

s32 CameraAnd_080(u8 actor_idx, s32 radius, s32 kind) {
    BhCamHndActor *actor = BhCamHnd_GetActor((s32)actor_idx);
    u8 type_id = actor->type_id;
    u32 flags;

    if (type_id == BH_CAM_HND_TYPE_SPECIAL_A) {
        kind = 0;
    }

    flags = actor->flags_20;
    if ((((flags & BH_CAM_HND_FLAG_FALLING) == 0U) ||
         ((actor->state_47 & BH_CAM_HND_STATE_GROUND_HIT) != 0U) ||
         (actor->pos_y < gArenaWork_0009)) &&
        (actor->timer_2C >= BH_CAM_HND_TIMER_DETACH_MIN)) {
        if ((flags & BH_CAM_HND_FLAG_ACTIVE_MASK) != 0U) {
            s16 pos_y = actor->pos_y;

            if (pos_y < gArenaWork_0009) {
                DestructiblesAnd_034(
                    actor->pos_x,
                    pos_y,
                    actor->pos_z,
                    (u16)(radius * 3),
                    (u8)kind,
                    &gGameData_0040
                );
                DestructiblesAnd_033(actor->pos_x, actor->pos_y, actor->pos_z, 0xFF, 2U);
            } else if (type_id == BH_CAM_HND_TYPE_SPECIAL_A) {
                DestructiblesAnd_037(actor->pos_x, pos_y, actor->pos_z, (u16)radius, (u8)kind);
            } else {
                DestructiblesAnd_035(actor->pos_x, pos_y, actor->pos_z, (u16)radius, (u8)kind);
            }
            actor->timer_2C = BH_CAM_HND_TIMER_ONE;
        }
        return 1;
    }

    return 0;
}

void CameraAnd_081(u8 actor_idx) {
    BhCamHndActor *actor = BhCamHnd_GetActor((s32)actor_idx);

    if ((actor->flags_20 & BH_CAM_HND_FLAG_ACTIVE_MASK) != 0U) {
        const BhCamHndPart *parts = BhCamHnd_GetParts();
        s32 pitch_step = 0x0F;
        s8 part_idx = parts[actor->part_root].child_idx;
        s16 vel_z = (s16)(s32)(((f64)(f32)coss((u16)actor->heading_yaw) / BH_CAM_HND_TRIG_SCALE_D) * BH_CAM_HND_SPLIT_VEL_D);
        s16 vel_x = (s16)(s32)(((f64)(f32)sins((u16)actor->heading_yaw) / BH_CAM_HND_TRIG_SCALE_D) * BH_CAM_HND_SPLIT_VEL_D);
        s32 iter = 0;

        WaveAnd_062(actor_idx, BH_CAM_HND_WAVE_OP_0F);
        do {
            const BhCamHndPart *part = &parts[part_idx];
            void *part_anim = BhCamHnd_ResolvePartAnim(actor_idx, (s16)part_idx);
            s32 world_x = 0;
            s32 world_y = 0;
            s32 world_z = 0;
            s16 hud_idx;

            WeaponsAnd_070(
                &actor->pos_x,
                part->offset_x,
                part->offset_y,
                part->offset_z,
                &world_x,
                &world_y,
                &world_z
            );
            hud_idx = HudAnd_018((s16)world_x, (s16)world_y, (s16)world_z, 0x40, -8, 2U, part_anim, 1U);
            HudAnd_020((BH_CAM_HND_ANGLE_QUARTER - actor->heading_yaw) & 0xFFFF, 0, 0, hud_idx);
            pitch_step = -pitch_step;
            HudAnd_022((s8)pitch_step, 0, 0, hud_idx);
            HudAnd_021((s8)(-vel_x), 1, (s8)vel_z, hud_idx);
            CameraAnd_065((s16)part_idx);

            part_idx = part->sibling_idx;
            if (part_idx == BH_CAM_HND_PART_NONE) {
                break;
            }
            if (iter == 1) {
                vel_z = (s16)(-vel_z);
                vel_x = (s16)(-vel_x);
            }
            iter++;
        } while (iter != 2);

        actor->timer_2C = BH_CAM_HND_TIMER_SPLIT_START;
        actor->speed_fixed = 0;
        actor->pitch_10 = 0;
    }
}

void CameraAnd_082(s32 actor_arg) {
    u8 actor_idx = (u8)((u32)actor_arg & BH_CAM_HND_ACTOR_MASK);
    BhCamHndActor *actor = BhCamHnd_GetActor((s32)actor_idx);
    u32 flags = actor->flags_20;

    if ((flags & BH_CAM_HND_FLAG_DEAD_OR_DYING) == 0U) {
        CameraAnd_081(actor_idx);
        return;
    }

    if ((actor->timer_2C == BH_CAM_HND_TIMER_FALL_START) ||
        (((flags & BH_CAM_HND_FLAG_FALLING) == 0U) && ((actor->state_47 & BH_CAM_HND_STATE_GROUND_HIT) != 0U))) {
        flags |= BH_CAM_HND_FLAG_FALLING;
        actor->flags_20 = flags;
    }

    if (((flags & BH_CAM_HND_FLAG_FALLING) != 0U) || (actor->timer_2C < BH_CAM_HND_TIMER_FALL_START)) {
        const BhCamHndActorType *types = BhCamHnd_GetActorTypes();

        CameraAnd_080(actor_idx, (s32)types[actor->type_id].radius_0C, 2);
    }
}

void CameraAnd_083(u8 actor_idx) {
    BhCamHndActor *actor = BhCamHnd_GetActor((s32)actor_idx);
    const BhCamHndActorType *types = BhCamHnd_GetActorTypes();
    u32 flags = actor->flags_20;

    if ((flags & BH_CAM_HND_FLAG_ACTIVE_MASK) != 0U) {
        if ((flags & BH_CAM_HND_FLAG_DEAD_OR_DYING) == 0U) {
            DestructiblesAnd_035(
                actor->pos_x,
                actor->pos_y,
                actor->pos_z,
                (u16)types[actor->type_id].radius_0C,
                0U
            );
            actor->timer_2C = BH_CAM_HND_TIMER_LONG_WAIT;
            actor->flags_20 |= BH_CAM_HND_FLAG_FALLING;
        }
        CameraAnd_080(actor_idx, (s32)types[actor->type_id].radius_0C, 3);
    }
}

void CameraAnd_084(s32 actor_arg) {
    u8 actor_idx = (u8)((u32)actor_arg & BH_CAM_HND_ACTOR_MASK);
    BhCamHndActor *actor = BhCamHnd_GetActor((s32)actor_idx);
    u8 parent_idx = actor->parent_idx;

    if (((actor->flags_20 & BH_CAM_HND_FLAG_DEAD_OR_DYING) == 0U) && (parent_idx != BH_CAM_HND_INVALID_IDX)) {
        BhCamHndActor *parent = BhCamHnd_GetActor((s32)parent_idx);

        if (parent->type_id == BH_CAM_HND_TYPE_PARENT_1A) {
            parent->count_24 = (u8)(parent->count_24 - 1U);
        }
    }

    CameraAnd_083(actor_idx);
}
