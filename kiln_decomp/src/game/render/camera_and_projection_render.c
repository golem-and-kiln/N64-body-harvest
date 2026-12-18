/* Enemy crash sequences, boss death stages, area-wipe shockwaves, and detached falling limb/debris effects. */
#include "game_api.h"
#include "render/camera_and_projection_render.h"

STATIC_ASSERT(sizeof(BhCamRenderActorSlot) == 0x50, "BhCamRenderActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhCamRenderVehicleSlot) == 0x5C, "BhCamRenderVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhCamRenderPartNode) == 0x10, "BhCamRenderPartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhCamRenderActorType) == 0x68, "BhCamRenderActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhCamRenderRgbColor) == 3, "BhCamRenderRgbColor must be 3 bytes");
STATIC_ASSERT(offsetof(BhCamRenderActorSlot, part_root) == 0x0C, "BhCamRenderActorSlot.part_root must be at 0x0C");
STATIC_ASSERT(offsetof(BhCamRenderActorSlot, type_id) == 0x1A, "BhCamRenderActorSlot.type_id must be at 0x1A");
STATIC_ASSERT(offsetof(BhCamRenderActorSlot, flags) == 0x20, "BhCamRenderActorSlot.flags must be at 0x20");
STATIC_ASSERT(offsetof(BhCamRenderActorSlot, state_timer) == 0x2C, "BhCamRenderActorSlot.state_timer must be at 0x2C");
STATIC_ASSERT(offsetof(BhCamRenderActorSlot, anim_step) == 0x36, "BhCamRenderActorSlot.anim_step must be at 0x36");
STATIC_ASSERT(offsetof(BhCamRenderActorSlot, attached_id_3C) == 0x3C, "BhCamRenderActorSlot.attached_id_3C must be at 0x3C");
STATIC_ASSERT(offsetof(BhCamRenderActorSlot, status_47) == 0x47, "BhCamRenderActorSlot.status_47 must be at 0x47");
STATIC_ASSERT(offsetof(BhCamRenderVehicleSlot, type_id) == 0x1A, "BhCamRenderVehicleSlot.type_id must be at 0x1A");
STATIC_ASSERT(offsetof(BhCamRenderPartNode, rot_z) == 0x0A, "BhCamRenderPartNode.rot_z must be at 0x0A");
STATIC_ASSERT(offsetof(BhCamRenderPartNode, child_idx) == 0x0C, "BhCamRenderPartNode.child_idx must be at 0x0C");
STATIC_ASSERT(offsetof(BhCamRenderActorType, effect_scale_0C) == 0x0C, "BhCamRenderActorType.effect_scale_0C must be at 0x0C");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *BhCamRender_AddrToPtr(u32 addr) {
    BhCamRenderAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Returns the base pointer to the 0x50-byte actor slot table at gBhState_0007. */
static BhCamRenderActorSlot *BhCamRender_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x5C-byte vehicle slot table at gBhState_0011. */
static BhCamRenderVehicleSlot *BhCamRender_GetVehicles(void) {
    void *raw = &gBhState_0011;

    return raw;
}

/* Returns the base pointer to the 0x10-byte articulated part table at gArenaWork_0002. */
static BhCamRenderPartNode *BhCamRender_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the base pointer to the 0x68-byte actor archetype table at gArenaWork_0010. */
static const BhCamRenderActorType *BhCamRender_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Returns the base pointer to the 3-byte era RGB palette table at gGameData_0009. */
static const BhCamRenderRgbColor *BhCamRender_GetEraColors(void) {
    void *raw = &gGameData_0009;

    return raw;
}

/* Computes terrain slope pitch across a +/-25 unit span along the actor's facing yaw. */
static s16 BhCamRender_ComputeTerrainSlope(s16 pos_x, s16 pos_z, u16 yaw) {
    f64 cos_norm = (f64)(f32)coss(yaw) / BH_CAM_RENDER_TRIG_SCALE_D;
    f64 sin_norm = (f64)(f32)sins(yaw) / BH_CAM_RENDER_TRIG_SCALE_D;
    f64 base_x = (f64)pos_x;
    f64 base_z = (f64)pos_z;
    s16 front_x = (s16)(s32)((cos_norm * BH_CAM_RENDER_SLOPE_PROBE_DIST_D) + base_x);
    s16 front_z = (s16)(s32)((sin_norm * BH_CAM_RENDER_SLOPE_PROBE_DIST_D) + base_z);
    s32 front_y = PlayerControl_012(front_x, front_z) >> BH_CAM_RENDER_TERRAIN_SHIFT;
    s16 back_x = (s16)(s32)(base_x - (cos_norm * BH_CAM_RENDER_SLOPE_PROBE_DIST_D));
    s16 back_z = (s16)(s32)(base_z - (sin_norm * BH_CAM_RENDER_SLOPE_PROBE_DIST_D));
    s32 back_y = PlayerControl_012(back_x, back_z) >> BH_CAM_RENDER_TERRAIN_SHIFT;

    return Core_Routine_035(BH_CAM_RENDER_SLOPE_SPAN_F, (f32)(front_y - back_y));
}

void CameraAnd_085(u8 actor_idx) {
    BhCamRenderActorSlot *actor = &BhCamRender_GetActors()[actor_idx];
    const BhCamRenderActorType *actor_types = BhCamRender_GetActorTypes();
    BhCamRenderPartNode *parts = BhCamRender_GetParts();
    const BhCamRenderRgbColor *era_colors = BhCamRender_GetEraColors();
    u8 type_id = actor->type_id;

    if ((actor->flags & BH_CAM_RENDER_FLAG_GROUP_MASK) == 0U) {
        return;
    }

    CameraAnd_076(actor_idx, BH_CAM_RENDER_CAM_DIST_60, 0, 0);

    if ((actor->flags & BH_CAM_RENDER_FLAG_INITIALIZED) == 0U) {
        WaveAnd_062(actor_idx, BH_CAM_RENDER_WAVE_CRASH_INIT);
        actor->flags |= BH_CAM_RENDER_FLAG_AIRBORNE;
        actor->pitch = BH_CAM_RENDER_CRASH_PITCH_INIT;
        actor->flags &= ~BH_CAM_RENDER_FLAG_HARVESTER;
        actor->slope_or_burst_timer = BhCamRender_ComputeTerrainSlope(actor->pos_x, actor->pos_z, (u16)actor->yaw);
        actor->speed = BH_CAM_RENDER_CRASH_SPEED_INIT;
        AlienHarvesters_055((s8)(actor->flags & BH_CAM_RENDER_FLAG_GROUP_ID_MASK));
        actor->attached_id_3C = PlayerControl_081(
            actor->pos_x,
            (s16)(actor->pos_y + BH_CAM_RENDER_ATTACH_HEIGHT_PAD),
            actor->pos_z,
            BH_CAM_RENDER_ATTACH_MODE_2
        );
        DestructiblesAnd_035(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            (u16)actor_types[type_id].effect_scale_0C,
            0U
        );
    } else if ((actor->flags & BH_CAM_RENDER_FLAG_AIRBORNE) != 0U) {
        PlayerControl_079(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            actor->attached_id_3C,
            BH_CAM_RENDER_ATTACH_MODE_2
        );
        if ((actor->flags & BH_CAM_RENDER_FLAG_GROUP_MASK) != 0U) {
            BhCamRenderPartNode *part = &parts[actor->part_root];

            part->pos_y = (s16)(part->pos_y + BH_CAM_RENDER_PART_RISE_STEP);
            if (actor->state_timer >= BH_CAM_RENDER_TILT_START_TIMER) {
                s32 tilt_step = ((s32)actor->slope_or_burst_timer + BH_CAM_RENDER_ANGLE_HALF_TURN) /
                                BH_CAM_RENDER_TILT_DIVISOR;
                part->rot_z = (u16)(part->rot_z - (u16)tilt_step);
            }
        }
        if (((actor->status_47 & BH_CAM_RENDER_STATUS_GROUNDED) != 0U) &&
            (actor->state_timer >= BH_CAM_RENDER_TIMER_END_2)) {
            actor->state_timer = BH_CAM_RENDER_TIMER_END_1;
        }
    } else {
        s16 pos_y = actor->pos_y;

        if (((PlayerControl_012(actor->pos_x, actor->pos_z) >> BH_CAM_RENDER_TERRAIN_SHIFT) < pos_y) &&
            (actor->state_timer >= BH_CAM_RENDER_TIMER_END_2)) {
            actor->state_timer = BH_CAM_RENDER_TIMER_END_1;
        } else {
            if (actor->effect_state == 0U) {
                if ((gBhConst_0001 & 3) != 0) {
                    const BhCamRenderRgbColor *rgb = &era_colors[gBhState_0004 - 1];

                    HudAnd_033(
                        actor->pos_x,
                        pos_y,
                        actor->pos_z,
                        0,
                        1,
                        0,
                        BH_CAM_RENDER_CAM_DIST_60,
                        8U,
                        0x14U,
                        0x80U,
                        rgb->r,
                        rgb->g,
                        rgb->b,
                        0xFFU
                    );
                }
                actor->effect_state = 1U;
            }
            if ((actor->state_timer % BH_CAM_RENDER_SPARK_PERIOD_5) == 0) {
                u16 rand_x = (u16)(s16)Core_Routine_037();
                u16 rand_y = (u16)(s16)Core_Routine_037();
                u16 rand_z = (u16)(s16)Core_Routine_037();
                u16 size = (u16)((Core_Routine_037() % BH_CAM_RENDER_SPARK_SIZE_MOD) +
                                 BH_CAM_RENDER_SPARK_SIZE_BASE);

                DestructiblesAnd_037(
                    (s16)((((s32)rand_x % BH_CAM_RENDER_JITTER_XZ_MOD) + actor->pos_x) -
                          BH_CAM_RENDER_JITTER_XZ_BIAS),
                    (s16)(((s32)rand_y % BH_CAM_RENDER_JITTER_Y_MOD) + actor->pos_y),
                    (s16)((((s32)rand_z % BH_CAM_RENDER_JITTER_XZ_MOD) + actor->pos_z) -
                          BH_CAM_RENDER_JITTER_XZ_BIAS),
                    size,
                    0U
                );
            }
            if ((actor->state_timer % BH_CAM_RENDER_BLAST_PERIOD_10) == 0) {
                DestructiblesAnd_028(
                    actor->pos_x,
                    actor->pos_y,
                    actor->pos_z,
                    0x50,
                    6,
                    6,
                    0x32U,
                    0xC8U,
                    0x28U,
                    0x28U,
                    0x28U
                );
            }
        }
    }

    if (actor->state_timer >= BH_CAM_RENDER_TIMER_END_2) {
        AlienHarvesters_050((s8)(actor->flags & BH_CAM_RENDER_FLAG_GROUP_ID_MASK), actor->pos_x, actor->pos_z);
    }

    if (actor->state_timer == BH_CAM_RENDER_TIMER_END_1) {
        f64 scaled_radius = (f64)actor_types[type_id].effect_scale_0C * BH_CAM_RENDER_BLAST_SCALE_D;
        u16 blast_radius = (scaled_radius < 0.0)
            ? BH_CAM_RENDER_BLAST_SATURATE_U16
            : (u16)(u32)scaled_radius;

        AlienHarvesters_052((s8)(actor->flags & BH_CAM_RENDER_FLAG_GROUP_ID_MASK));
        actor->flags &= ~BH_CAM_RENDER_FLAG_HARVESTER;
        DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, blast_radius, 0U);
    }
}

void CameraAnd_086(u8 actor_idx) {
    BhCamRenderActorSlot *actor = &BhCamRender_GetActors()[actor_idx];

    actor->flags = (actor->flags | BH_CAM_RENDER_FLAG_PROC_PHASE_A) & BH_CAM_RENDER_FLAG_PROC_RESET_MASK;
    actor->state_timer = BH_CAM_RENDER_TIMER_INIT_200;
    actor->sub_timer = BH_CAM_RENDER_SUBTIMER_50;
    actor->anim_step = 0U;
    WaveAnd_062(actor_idx, BH_CAM_RENDER_WAVE_PROC_DEATH);
}

void CameraAnd_087(u8 actor_idx) {
    BhCamRenderActorSlot *actor = &BhCamRender_GetActors()[actor_idx];
    BhCamRenderPartNode *parts = BhCamRender_GetParts();
    s16 part_pair[2];

    if ((actor->flags & BH_CAM_RENDER_FLAG_INITIALIZED) == 0U) {
        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
        CameraAnd_086(actor_idx);
        return;
    }

    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
    part_pair[0] = (s16)parts[actor->part_root].child_idx;
    if (part_pair[0] != BH_CAM_RENDER_INVALID_PART) {
        part_pair[1] = (s16)parts[part_pair[0]].child_idx;
        if ((actor->flags & BH_CAM_RENDER_FLAG_PROC_PHASE_A) != 0U) {
            if (WorldGrid_075(actor_idx, BH_CAM_RENDER_PROC_GRID_COUNT, BH_CAM_RENDER_PROC_GRID_DONE,
                              part_pair, &gGameData_0057) == BH_CAM_RENDER_PROC_GRID_DONE) {
                actor->flags = (actor->flags & ~BH_CAM_RENDER_FLAG_PROC_PHASE_A) |
                               BH_CAM_RENDER_FLAG_PROC_PHASE_B;
            }
        } else if ((actor->flags & BH_CAM_RENDER_FLAG_PROC_PHASE_B) != 0U) {
            WorldGrid_078(
                (s32)actor_idx,
                part_pair[0],
                BH_CAM_RENDER_PROC_GRID_STEP_6,
                &gGameData_0058,
                &gGameData_0059
            );
        }
    }

    if (actor->sub_timer != 0) {
        actor->sub_timer = (s16)(actor->sub_timer - 1);
    } else if (actor->state_timer >= BH_CAM_RENDER_PROC_FAST_TIMER) {
        s32 delay_mod = BH_CAM_RENDER_PROC_DELAY_FAST;
        u8 burst_kind;
        u16 rand_x;
        u16 rand_y;
        u16 rand_z;
        u16 burst_size;

        if (actor->state_timer >= BH_CAM_RENDER_PROC_SLOW_TIMER) {
            delay_mod = BH_CAM_RENDER_PROC_DELAY_SLOW;
        } else if (actor->state_timer >= BH_CAM_RENDER_PROC_MID_TIMER) {
            delay_mod = BH_CAM_RENDER_PROC_DELAY_MID;
        }

        actor->sub_timer = (s16)(Core_Routine_037() % delay_mod);
        burst_kind = (u8)(Core_Routine_037() % BH_CAM_RENDER_PROC_KIND_MOD);
        rand_x = (u16)(s16)Core_Routine_037();
        rand_y = (u16)(s16)Core_Routine_037();
        rand_z = (u16)(s16)Core_Routine_037();
        burst_size = (u16)((Core_Routine_037() % BH_CAM_RENDER_PROC_SIZE_MOD) +
                           BH_CAM_RENDER_PROC_SIZE_BASE);

        DestructiblesAnd_037(
            (s16)((actor->pos_x - ((s32)rand_x % BH_CAM_RENDER_PROC_XZ_MOD)) +
                  BH_CAM_RENDER_PROC_XZ_BIAS),
            (s16)(((s32)rand_y % BH_CAM_RENDER_PROC_Y_MOD) + actor->pos_y),
            (s16)((actor->pos_z - ((s32)rand_z % BH_CAM_RENDER_PROC_XZ_MOD)) +
                  BH_CAM_RENDER_PROC_XZ_BIAS),
            burst_size,
            burst_kind
        );
    }

    if ((actor->state_timer == BH_CAM_RENDER_PROC_SHAKE_A) ||
        (actor->state_timer == BH_CAM_RENDER_PROC_SHAKE_B)) {
        DestructiblesAnd_067(BH_CAM_RENDER_PROC_SHAKE_VAL);
    }

    if ((actor->state_timer == BH_CAM_RENDER_PROC_BLAST_T1) ||
        (actor->state_timer == BH_CAM_RENDER_PROC_BLAST_T2)) {
        DestructiblesAnd_035(
            actor->pos_x,
            (s16)(actor->pos_y + BH_CAM_RENDER_PROC_BLAST_Y_PAD),
            actor->pos_z,
            BH_CAM_RENDER_PROC_BLAST_RAD,
            BH_CAM_RENDER_PROC_BLAST_KIND
        );
    }

    if (actor->state_timer == BH_CAM_RENDER_PROC_SKEL_TIMER) {
        BhCamRenderPartNode *root_part = &parts[actor->part_root];

        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
        WorldGrid_021(root_part->child_idx);
        actor->flags |= BH_CAM_RENDER_FLAG_PROC_SKELETON;
        root_part->child_idx = BH_CAM_RENDER_INVALID_PART;
    }
}

void CameraAnd_088(s32 actor_idx_arg) {
    u8 actor_idx = (u8)((u32)actor_idx_arg & BH_CAM_RENDER_ACTOR_INDEX_MASK);
    BhCamRenderActorSlot *actors = BhCamRender_GetActors();
    BhCamRenderActorSlot *actor = &actors[actor_idx];
    BhCamRenderVehicleSlot *vehicles = BhCamRender_GetVehicles();
    const BhCamRenderActorType *actor_types = BhCamRender_GetActorTypes();

    if ((actor->flags & BH_CAM_RENDER_FLAG_INITIALIZED) == 0U) {
        actor->state_timer = BH_CAM_RENDER_TIMER_INIT_96;
        return;
    }

    if (actor->state_timer == BH_CAM_RENDER_WIPE_FLASH_TIMER) {
        HudAnd_110(actor->pos_x, actor->pos_y, actor->pos_z, 5);
    }

    if ((actor->state_timer < BH_CAM_RENDER_WIPE_FLASH_TIMER) &&
        ((gBhState_0017 % (u32)((Core_Routine_037() % BH_CAM_RENDER_SPARK_PERIOD_5) + 2)) == 0U)) {
        s32 rx = Core_Routine_037() & 0xFFFF;
        s32 ry = Core_Routine_037() & 0xFFFF;
        s32 rz = Core_Routine_037() & 0xFFFF;
        s32 r_rad = Core_Routine_037() & 0xFFFF;

        DestructiblesAnd_035(
            (s16)(((rx % BH_CAM_RENDER_PROC_XZ_MOD) + actor->pos_x) - BH_CAM_RENDER_PROC_XZ_BIAS),
            (s16)((ry % BH_CAM_RENDER_WIPE_Y_MOD) + actor->pos_y),
            (s16)(((rz % BH_CAM_RENDER_PROC_XZ_MOD) + actor->pos_z) - BH_CAM_RENDER_PROC_XZ_BIAS),
            (u16)((r_rad % BH_CAM_RENDER_JITTER_XZ_MOD) + 0x28),
            (u8)(Core_Routine_037() % 4)
        );
    }

    if ((actor->state_timer < BH_CAM_RENDER_WIPE_SWEEP_END) &&
        (actor->state_timer >= BH_CAM_RENDER_WIPE_SWEEP_START)) {
        s32 out_x = 0;
        s32 out_y = 0;
        s32 out_z = 0;
        s32 base_slot = actor->state_timer - BH_CAM_RENDER_WIPE_SWEEP_START;
        BhCamRenderVehicleSlot *veh = &vehicles[base_slot];
        void *veh_raw = veh;
        void *active_raw = BhCamRender_AddrToPtr(gBhState_0019);
        s32 slot_idx = base_slot;
        s32 step_offset = 0;

        WeaponsAnd_071(&actor->pos_x, 0, &out_x, &out_y, &out_z);

        if ((active_raw != veh_raw) && (veh->type_id != 0U) &&
            (CameraAnd_012(&actor->pos_x, &veh->pos_x) < BH_CAM_RENDER_WIPE_VEH_RANGE)) {
            s32 *veh_words = veh_raw;

            WeaponsAnd_052(veh_words, BH_CAM_RENDER_WIPE_VEH_DAMAGE);
        }

        do {
            if ((slot_idx != BH_CAM_RENDER_WIPE_SLOT_NONE) && (slot_idx >= 0) &&
                (slot_idx != (s32)actor_idx)) {
                BhCamRenderActorSlot *target = &actors[slot_idx];

                if (target->type_id != 0U) {
                    WorldGrid_018((u8)slot_idx);
                    DestructiblesAnd_035(
                        target->pos_x,
                        target->pos_y,
                        target->pos_z,
                        (u16)actor_types[target->type_id].effect_scale_0C,
                        0U
                    );
                }
            }
            step_offset += BH_CAM_RENDER_WIPE_SLOT_STRIDE;
            slot_idx += BH_CAM_RENDER_WIPE_SLOT_STRIDE;
        } while (step_offset != BH_CAM_RENDER_WIPE_SLOT_LIMIT);
    }
}

void CameraAnd_089(s32 actor_idx_arg) {
    u8 actor_idx = (u8)((u32)actor_idx_arg & BH_CAM_RENDER_ACTOR_INDEX_MASK);
    BhCamRenderActorSlot *actors = BhCamRender_GetActors();
    BhCamRenderActorSlot *actor = &actors[actor_idx];
    const BhCamRenderPartNode *parts = BhCamRender_GetParts();
    const BhCamRenderActorType *actor_types = BhCamRender_GetActorTypes();
    s8 child_part = parts[actor->part_root].child_idx;

    if ((actor->flags & BH_CAM_RENDER_FLAG_INITIALIZED) == 0U) {
        const BhCamRenderPartNode *part = &parts[(s32)child_part];
        BhCamRenderActorSlot *parent = &actors[actor->parent_idx];

        CameraAnd_066(
            actor_idx,
            (s16)child_part,
            part->pos_x,
            part->pos_y,
            part->pos_z,
            0,
            BH_CAM_RENDER_DETACH_VY,
            0
        );
        actor->state_timer = BH_CAM_RENDER_TIMER_INIT_35;
        parent->effect_state = (u8)(parent->effect_state - 1U);
        return;
    }

    if (actor->state_timer == BH_CAM_RENDER_TIMER_DETONATE_34) {
        DestructiblesAnd_034(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            (u16)actor_types[actor->type_id].effect_scale_0C,
            0U,
            NULL
        );
    }

    if (actor->state_timer == BH_CAM_RENDER_TIMER_END_1) {
        DestructiblesAnd_034(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            (u16)actor_types[actor->type_id].effect_scale_0C,
            4U,
            NULL
        );
    }
}

void CameraAnd_090(u8 actor_idx) {
    BhCamRenderActorSlot *actor = &BhCamRender_GetActors()[actor_idx];
    const BhCamRenderPartNode *parts = BhCamRender_GetParts();
    const BhCamRenderActorType *actor_types = BhCamRender_GetActorTypes();
    u8 part_child = (u8)parts[actor->part_root].child_idx;

    if ((actor->flags & BH_CAM_RENDER_FLAG_GROUP_MASK) == 0U) {
        return;
    }

    WaveAnd_062(actor_idx, BH_CAM_RENDER_WAVE_FALL_DEBRIS);

    if ((actor->flags & BH_CAM_RENDER_FLAG_INITIALIZED) == 0U) {
        actor->flags = (actor->flags & BH_CAM_RENDER_FLAG_FALL_CLR_MASK) | BH_CAM_RENDER_FLAG_AIRBORNE;
        actor->status_47 &= (u8)~BH_CAM_RENDER_STATUS_GROUNDED;
        actor->slope_or_burst_timer = (s16)((Core_Routine_037() % BH_CAM_RENDER_FALL_BURST_MOD) +
                                            BH_CAM_RENDER_FALL_BURST_BASE);
        actor->sub_timer = 0;
        actor->state_timer = BH_CAM_RENDER_TIMER_INIT_200;
        DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, 0x64U, 0U);
        return;
    }

    if (actor->state_timer >= BH_CAM_RENDER_FALL_END_TIMER) {
        SceneAnd_057(
            actor_idx,
            BH_CAM_RENDER_SCENE_RANGE,
            BH_CAM_RENDER_SCENE_SCALE_BITS,
            (s16)part_child
        );
        actor->roll = (s16)(actor->roll + BH_CAM_RENDER_FALL_ROLL_STEP);
        actor->pitch = (s16)(actor->pitch + BH_CAM_RENDER_FALL_PITCH_STEP);

        if (actor->slope_or_burst_timer != 0) {
            actor->slope_or_burst_timer = (s16)(actor->slope_or_burst_timer - 1);
        } else {
            u16 rand_x;
            u16 rand_y;
            s32 rand_z;

            actor->slope_or_burst_timer = (s16)((Core_Routine_037() % BH_CAM_RENDER_FALL_BURST_MOD) +
                                                BH_CAM_RENDER_FALL_BURST_BASE);
            rand_x = (u16)(s16)Core_Routine_037();
            rand_y = (u16)(s16)Core_Routine_037();
            rand_z = Core_Routine_037();
            DestructiblesAnd_034(
                (s16)((actor->pos_x - ((s32)rand_x % BH_CAM_RENDER_FALL_XZ_MOD)) +
                      BH_CAM_RENDER_FALL_XZ_BIAS),
                (s16)((actor->pos_y - ((s32)rand_y % BH_CAM_RENDER_FALL_Y_MOD)) +
                      BH_CAM_RENDER_FALL_Y_BIAS),
                (s16)((actor->pos_z - (rand_z % BH_CAM_RENDER_FALL_XZ_MOD)) +
                      BH_CAM_RENDER_FALL_XZ_BIAS),
                0x32U,
                0U,
                &gGameData_0041
            );
        }

        if (actor->pos_y < gArenaWork_0009) {
            actor->sub_timer = (s16)(actor->sub_timer + 1);
        }

        if (((actor->status_47 & BH_CAM_RENDER_STATUS_GROUNDED) != 0U) ||
            ((actor->flags & BH_CAM_RENDER_FLAG_AIRBORNE) == 0U) ||
            (actor->sub_timer >= BH_CAM_RENDER_FALL_WATER_TICKS)) {
            s16 pos_y = actor->pos_y;

            actor->state_timer = BH_CAM_RENDER_TIMER_END_2;
            if (pos_y < gArenaWork_0009) {
                DestructiblesAnd_034(
                    actor->pos_x,
                    pos_y,
                    actor->pos_z,
                    (u16)(actor_types[actor->type_id].effect_scale_0C * BH_CAM_RENDER_FALL_BLAST_MULT),
                    4U,
                    &gGameData_0040
                );
                DestructiblesAnd_033(
                    actor->pos_x,
                    actor->pos_y,
                    actor->pos_z,
                    BH_CAM_RENDER_FALL_SPLASH_RAD,
                    2U
                );
                return;
            }
            DestructiblesAnd_035(
                actor->pos_x,
                pos_y,
                actor->pos_z,
                (u16)actor_types[actor->type_id].effect_scale_0C,
                4U
            );
        }
    }
}
