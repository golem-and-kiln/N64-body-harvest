/* Siberia era boss turret beam/burst firing, pod scene anchoring, and multi-stage destruction/debris tasks. */
#include "game_api.h"
#include "eras/era_siberia_render.h"

STATIC_ASSERT(sizeof(EraSiberiaRenderBhSiberiaActor) == BH_SIBERIA_ACTOR_STRIDE, "BhSiberiaActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(EraSiberiaRenderBhSiberiaPartNode) == BH_SIBERIA_PART_STRIDE, "BhSiberiaPartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhSiberiaActorTypeInfo) == BH_SIBERIA_TYPE_STRIDE, "BhSiberiaActorTypeInfo must be 0x68 bytes");

/* Returns the base pointer to the 0x50-byte actor table at gBhState_0007. */
static EraSiberiaRenderBhSiberiaActor *BhSiberia_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x10-byte articulated part table at gArenaWork_0002. */
static EraSiberiaRenderBhSiberiaPartNode *BhSiberia_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the base pointer to the 0x68-byte actor archetype table at gArenaWork_0010. */
static BhSiberiaActorTypeInfo *BhSiberia_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Calls CameraAnd_035 with its real s16 pitch return value in $v0. */
static s16 BhSiberia_CalcAimPitch(s16 pos_x, s16 pos_y, s16 pos_z) {
    void *fn_raw = CameraAnd_035;
    BhSiberiaCalcAimPitchFn calc_fn = fn_raw;

    return calc_fn(pos_x, pos_y, pos_z);
}

void Siberia_Task_084(u8 actor_idx) {
    EraSiberiaRenderBhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    const BhSiberiaActorTypeInfo *actor_types = BhSiberia_GetActorTypes();
    EraSiberiaRenderBhSiberiaPartNode *parts = BhSiberia_GetParts();
    s16 part_idx = actor->root_part_idx;
    u8 type_id = actor->type_id;
    EraSiberiaRenderBhSiberiaPartNode *part = &parts[part_idx];
    const BhSiberiaActorTypeInfo *actor_type = &actor_types[type_id];
    s16 aim_pitch;
    s32 world_x;
    s32 world_y;
    s32 world_z;

    aim_pitch = BhSiberia_CalcAimPitch(actor->pos_x, actor->pos_y, actor->pos_z);
    part->rot_y = CameraAnd_028(
        part->rot_y,
        aim_pitch,
        BH_SIBERIA_AIM_PITCH_MAX,
        BH_SIBERIA_AIM_PITCH_MIN,
        actor_type->turn_rate_42
    );
    CameraAnd_034(actor_idx, part_idx, BH_SIBERIA_TURRET_RANGE);

    if ((actor->beam_timer != 0) && (actor->timer_1e == 0)) {
        s32 ground_y;

        actor->rot_y = (s16)((actor->beam_timer % 2) * BH_SIBERIA_BEAM_ROT_STEP);
        WeaponsAnd_070(
            &actor->pos_x,
            actor_type->muzzle_offset.x,
            (s16)(actor_type->muzzle_offset.y + BH_SIBERIA_BEAM_Y_OFFSET),
            (s16)(actor_type->muzzle_offset.z + BH_SIBERIA_BEAM_Z_OFFSET),
            &world_x,
            &world_y,
            &world_z
        );
        ground_y = PlayerControl_012((s16)world_x, (s16)world_z) >> 8;
        HudAnd_078(
            (s16)world_x,
            (s16)world_y,
            (s16)world_z,
            (s16)world_x,
            (s16)ground_y,
            (s16)world_z,
            BH_SIBERIA_BEAM_STYLE_GROUND
        );
        WaveAnd_062(actor_idx, BH_SIBERIA_BEAM_SFX_ID);

        if ((Core_Routine_037() % BH_SIBERIA_BEAM_SCATTER_CHANCE_MOD) == 0) {
            u16 rand_x = (u16)Core_Routine_037();
            s32 scatter_x = (((s32)rand_x % BH_SIBERIA_BEAM_SCATTER_MOD) + world_x) - BH_SIBERIA_BEAM_SCATTER_BIAS;
            s32 scatter_z = ((Core_Routine_037() % BH_SIBERIA_BEAM_SCATTER_MOD) + world_z) - BH_SIBERIA_BEAM_SCATTER_BIAS;

            HudAnd_078(
                (s16)world_x,
                (s16)world_y,
                (s16)world_z,
                (s16)scatter_x,
                BH_SIBERIA_BEAM_SCATTER_Y,
                (s16)scatter_z,
                BH_SIBERIA_BEAM_STYLE_SCATTER
            );
        }

        actor->beam_timer = (s8)(actor->beam_timer - 1);
        return;
    }

    if (actor->burst_count != 0U) {
        s16 cooldown = actor->timer_1e;

        actor->rot_y = 0;
        if (cooldown != 0) {
            actor->timer_1e = (s16)(cooldown - 1);
            if (actor->rot_y != 0) {
                actor->rot_y = (s16)(actor->rot_y + BH_SIBERIA_RECOIL_ROT_STEP);
            }
        } else {
            u16 fire_angle = (u16)((actor->yaw + BH_SIBERIA_ANGLE_90_DEG) & BH_SIBERIA_ANGLE_MASK);
            f32 dir_x = (f32)((f64)(f32)sins(fire_angle) / BH_SIBERIA_FIXED16_SCALE);
            f32 dir_z = (f32)(-((f64)(f32)coss(fire_angle) / BH_SIBERIA_FIXED16_SCALE));

            CameraAnd_041(actor_idx, 0, (s16)(-part->rot_z), part->rot_y);
            WaveAnd_046(actor->pos_x, actor->pos_y, actor->pos_z, BH_SIBERIA_SHOT_WAVE_SPEED);
            WeaponsAnd_070(
                &actor->pos_x,
                actor_type->muzzle_offset.x,
                actor_type->muzzle_offset.y,
                actor_type->muzzle_offset.z,
                &world_x,
                &world_y,
                &world_z
            );
            HudAnd_011(
                (s16)world_x,
                (s16)world_y,
                (s16)world_z,
                (s8)(s32)(dir_x * BH_SIBERIA_PARTICLE_VEL_SCALE),
                BH_SIBERIA_PARTICLE_VEL_Y,
                (s8)(s32)(dir_z * BH_SIBERIA_PARTICLE_VEL_SCALE),
                BH_SIBERIA_PARTICLE_RADIUS,
                BH_SIBERIA_PARTICLE_COUNT,
                BH_SIBERIA_PARTICLE_LIFE,
                BH_SIBERIA_PARTICLE_KIND,
                BH_SIBERIA_PARTICLE_COLOR_WHITE,
                BH_SIBERIA_PARTICLE_COLOR_WHITE,
                BH_SIBERIA_PARTICLE_COLOR_WHITE
            );
            WaveAnd_062(actor_idx, BH_SIBERIA_SHOT_SFX_ID);
            actor->burst_count = (u8)(actor->burst_count - 1U);
            actor->timer_1e = BH_SIBERIA_BURST_COOLDOWN;
            actor->rot_y = BH_SIBERIA_RECOIL_ROT_Y;
        }
    } else {
        actor->beam_timer = BH_SIBERIA_BEAM_DURATION;
        actor->burst_count = BH_SIBERIA_BURST_SHOTS;
        actor->timer_1e = BH_SIBERIA_CYCLE_DELAY;
    }
}

void Siberia_Task_085(u8 actor_idx) {
    SceneAnd_081((s32)actor_idx, BH_SIBERIA_LEFT_POD_OFF_X, BH_SIBERIA_LEFT_POD_OFF_Y, BH_SIBERIA_LEFT_POD_OFF_Z);
    Siberia_Task_084(actor_idx);
}

void Siberia_Task_086(s32 actor_id) {
    SceneAnd_081((s32)((u32)actor_id & BH_SIBERIA_ACTOR_INDEX_MASK), BH_SIBERIA_LEFT_POD_OFF_X, BH_SIBERIA_LEFT_POD_OFF_Y, BH_SIBERIA_LEFT_POD_OFF_Z);
}

void Siberia_Task_087(u8 actor_idx) {
    SceneAnd_081((s32)actor_idx, BH_SIBERIA_RIGHT_POD_OFF_X, BH_SIBERIA_RIGHT_POD_OFF_Y, BH_SIBERIA_RIGHT_POD_OFF_Z);
    Siberia_Task_084(actor_idx);
}

void Siberia_Task_088(s32 actor_id) {
    SceneAnd_081((s32)((u32)actor_id & BH_SIBERIA_ACTOR_INDEX_MASK), BH_SIBERIA_RIGHT_POD_OFF_X, BH_SIBERIA_RIGHT_POD_OFF_Y, BH_SIBERIA_RIGHT_POD_OFF_Z);
}

void Siberia_Task_089(u8 actor_idx) {
    EraSiberiaRenderBhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    u32 flags = actor->flags;

    if ((flags & BH_SIBERIA_FLAG_DEAD) == 0U) {
        actor->flags = flags | BH_SIBERIA_FLAG_SPAWN_40000000 | BH_SIBERIA_FLAG_DEAD;
        CameraAnd_061((s16)actor_idx);
        WeaponsAnd_079();
        SceneAnd_078();
        actor->phase_timer = BH_SIBERIA_COLLAPSE_TIMER;
        WaveAnd_062(actor_idx, BH_SIBERIA_SFX_EXPLODE_11);
        return;
    }

    if ((flags & BH_SIBERIA_FLAG_SPAWN_40000000) == 0U) {
        actor->pos_y = (s16)((PlayerControl_012(actor->pos_x, actor->pos_z) + BH_SIBERIA_COLLAPSE_HEIGHT_BIAS) >> 8);
        SceneAnd_090((s32)actor_idx);
    }
}

void Siberia_Task_090(u8 actor_idx) {
    EraSiberiaRenderBhSiberiaActor *actors = BhSiberia_GetActors();
    const BhSiberiaActorTypeInfo *actor_types = BhSiberia_GetActorTypes();
    EraSiberiaRenderBhSiberiaActor *actor = &actors[actor_idx];
    u32 flags = actor->flags;
    u8 type_id = actor->type_id;
    s16 phase_timer;
    s32 blast_radius;

    if ((flags & BH_SIBERIA_FLAG_DEAD) == 0U) {
        actor->flags = flags | BH_SIBERIA_FLAG_SPAWN_40000000 | BH_SIBERIA_FLAG_DIVE_4000;
        DestructiblesAnd_035(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            (u16)actor_types[type_id].explosion_scale,
            BH_SIBERIA_BLAST_KIND_2
        );
        actor->phase_timer = BH_SIBERIA_DEBRIS_TIMER_START;
        WaveAnd_062(actor_idx, BH_SIBERIA_SFX_EXPLODE_11);
    }

    phase_timer = actor->phase_timer;
    if ((phase_timer < BH_SIBERIA_DEBRIS_TIMER_LIMIT) && ((phase_timer & 1) != 0)) {
        u8 spawn_idx = WorldGrid_016(BH_SIBERIA_SPAWN_KIND_DEBRIS);

        if (spawn_idx != BH_SIBERIA_ACTOR_NONE) {
            EraSiberiaRenderBhSiberiaActor *spawned = &actors[spawn_idx];

            spawned->pos_x = actor->pos_x;
            spawned->pos_y = actor->pos_y;
            spawned->pos_z = actor->pos_z;
            spawned->base_yaw = (s16)Core_Routine_037();
            spawned->speed = gArenaWork_0074;
        }
    }

    if ((actor->flags & BH_SIBERIA_FLAG_DIVE_4000) != 0U) {
        blast_radius = (s32)((f64)actor_types[type_id].explosion_scale * BH_SIBERIA_BLAST_SCALE_MULT);
        if (CameraAnd_080(actor_idx, blast_radius, BH_SIBERIA_CAM_SHAKE_DURATION) != 0) {
            actor->phase_timer = BH_SIBERIA_DEBRIS_TIMER_END;
            actor->flags &= ~BH_SIBERIA_FLAG_DIVE_4000;
        }
    }
}

void Siberia_Task_091(u8 actor_idx) {
    EraSiberiaRenderBhSiberiaActor *actors = BhSiberia_GetActors();
    const BhSiberiaActorTypeInfo *actor_types = BhSiberia_GetActorTypes();
    EraSiberiaRenderBhSiberiaActor *actor = &actors[actor_idx];
    u32 flags = actor->flags;
    EraSiberiaRenderBhSiberiaActor *parent = &actors[actor->parent_idx];
    EraSiberiaRenderBhSiberiaActor *grandparent = &actors[parent->parent_idx];
    s32 blast_radius;

    if ((flags & BH_SIBERIA_FLAG_DEAD) == 0U) {
        u16 burst_scale = (u16)((f64)actor_types[actor->type_id].explosion_scale * BH_SIBERIA_BLAST_SCALE_MULT);

        actor->flags = flags | BH_SIBERIA_FLAG_SPAWN_40000000;
        DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, burst_scale, BH_SIBERIA_BLAST_KIND_2);
        WaveAnd_062(actor_idx, BH_SIBERIA_SFX_EXPLODE_11);
    }

    blast_radius = (s32)((f64)actor_types[actor->type_id].explosion_scale * BH_SIBERIA_BLAST_SCALE_MULT);
    CameraAnd_080(actor_idx, blast_radius, BH_SIBERIA_CAM_SHAKE_DURATION);
    if (actor->phase_timer == 1) {
        grandparent->flags |= BH_SIBERIA_FLAG_DIVE_4000;
        parent->phase_timer = BH_SIBERIA_PARENT_TIMER_RESET;
    }
}

void Siberia_Task_092(s32 actor_id) {
    Siberia_Task_091((u8)((u32)actor_id & BH_SIBERIA_ACTOR_INDEX_MASK));
}

void Siberia_Task_093(s32 actor_id) {
    Siberia_Task_091((u8)((u32)actor_id & BH_SIBERIA_ACTOR_INDEX_MASK));
}

void Siberia_Task_094(u8 actor_idx) {
    EraSiberiaRenderBhSiberiaActor *actors = BhSiberia_GetActors();
    EraSiberiaRenderBhSiberiaActor *actor = &actors[actor_idx];

    if ((actor->flags & BH_SIBERIA_FLAG_DEAD) == 0U) {
        EraSiberiaRenderBhSiberiaActor *parent = &actors[actor->parent_idx];

        if (parent->type_id == BH_SIBERIA_ACTOR_TYPE_PERSON) {
            parent->beam_timer = (s8)(parent->beam_timer - 1);
        }
        if ((actor->flags & BH_SIBERIA_FLAG_SPAWN_40000000) != 0U) {
            WorldGrid_017((s32)actor_idx, BH_SIBERIA_GRID_MODE_DEATH);
        }
    }

    CameraAnd_084((s32)actor_idx);
}
