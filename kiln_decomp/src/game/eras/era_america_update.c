/* Update routines for America era boss/multi-part aerial and beam-attack entities. */
#include "game_api.h"
#include "eras/era_america_update.h"

STATIC_ASSERT(sizeof(BhAmericaColor3) == 3, "BhAmericaColor3 must be 3 bytes");
STATIC_ASSERT(sizeof(EraAmericaUpdateBhAmericaActor) == 0x50, "BhAmericaActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhAmericaPairActor) == 0x50, "BhAmericaPairActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhAmericaPartNode) == 0x10, "BhAmericaPartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(EraAmericaUpdateBhAmericaActorTypeInfo) == 0x68, "BhAmericaActorTypeInfo must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhAmericaVehicleTypeEntry) == 0x70, "BhAmericaVehicleTypeEntry must be 0x70 bytes");

/* Converts a 32-bit N64 virtual address integer into a generic pointer without pointer casts. */
static void *BhAmerica_AddrToPtr(u32 addr) {
    BhAmericaAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a segment base symbol pointer into an s32 segmented address for Core_Routine_055. */
static s32 BhAmerica_PtrToSegAddr(void *ptr) {
    BhAmericaAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (s32)conv.addr;
}

/* Returns the typed actor table at gBhState_0007. */
static EraAmericaUpdateBhAmericaActor *BhAmerica_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the pair-link actor view of the table at gBhState_0007. */
static BhAmericaPairActor *BhAmerica_GetPairActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the articulated part table at gArenaWork_0002. */
static BhAmericaPartNode *BhAmerica_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the actor archetype table at gArenaWork_0010. */
static EraAmericaUpdateBhAmericaActorTypeInfo *BhAmerica_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Returns the active player/vehicle entity pointed to by gBhState_0019. */
static BhAmericaPlayerEntity *BhAmerica_GetPlayer(void) {
    return BhAmerica_AddrToPtr(gBhState_0019);
}

/*
 * Computes elevation angle toward the active player using Core_Routine_035.
 * Note: CameraAnd_035 performs this exact calculation and returns Core_Routine_035's
 * s16 pitch in $v0, but bh_prototypes.h declares CameraAnd_035 returning void.
 */
static s16 BhAmerica_CalcAimPitch(const EraAmericaUpdateBhAmericaActor *actor) {
    const BhAmericaPlayerEntity *player = BhAmerica_GetPlayer();
    s16 dx = (s16)(player->pos_x - actor->pos_x);
    s16 dy = (s16)(player->pos_y - actor->pos_y);
    s16 dz = (s16)(player->pos_z - actor->pos_z);

    return Core_Routine_035(sqrtf((f32)((dx * dx) + (dz * dz))), (f32)(-dy));
}

/*
 * Fires an aimed ray from actor along (actor->yaw + yaw_offset, pitch) via CameraAnd_040.
 * Note: CameraAnd_041 tail-calls CameraAnd_040 and returns its s32 result in $v0,
 * but bh_prototypes.h declares CameraAnd_041 returning void.
 */
static s32 BhAmerica_FireAimedRay(u8 actor_idx, s32 weapon_slot, s16 yaw_offset, s16 pitch) {
    const EraAmericaUpdateBhAmericaActor *actor = &BhAmerica_GetActors()[actor_idx];
    u16 aim_yaw = (u16)(actor->yaw + (u16)yaw_offset);
    s32 target_x = (s32)((f64)actor->pos_x + (15000.0 * ((f64)(f32)coss(aim_yaw) / BH_AMERICA_FIXED16_SCALE)));
    s32 target_z = (s32)((f64)actor->pos_z + (15000.0 * ((f64)(f32)sins(aim_yaw) / BH_AMERICA_FIXED16_SCALE)));
    f32 elev_rad = (f32)(((f64)(f32)pitch * 3.141592654) / BH_AMERICA_FIXED16_SCALE);
    f32 sin_elev = sinf(elev_rad);
    s32 target_y = (s32)((f32)actor->pos_y + (-15000.0f * (cosf(elev_rad) / sin_elev)));

    return CameraAnd_040(actor_idx, weapon_slot, target_x, target_y, target_z);
}

/* Transforms a 3D beam probe offset through the part hierarchy and tests camera/hit collision. */
static s32 BhAmerica_TestBeamProbe(
    u8 actor_idx,
    u8 type_id,
    s8 root_idx,
    s8 child_idx,
    s8 inner_sib_idx,
    const BhAmericaPartNode *target_part,
    Vec3s *probe
) {
    EraAmericaUpdateBhAmericaActorTypeInfo *actor_types = BhAmerica_GetActorTypes();
    s32 out_vec[3];
    s16 tmp_vec[3];

    SceneAnd_080(inner_sib_idx, &probe->x, out_vec);
    tmp_vec[0] = (s16)(target_part->pos_x + out_vec[0]);
    tmp_vec[1] = (s16)(target_part->pos_y + out_vec[1]);
    tmp_vec[2] = (s16)(target_part->pos_z + out_vec[2]);
    SceneAnd_080(child_idx, tmp_vec, out_vec);
    tmp_vec[0] = (s16)out_vec[0];
    tmp_vec[1] = (s16)out_vec[1];
    tmp_vec[2] = (s16)out_vec[2];
    SceneAnd_080(root_idx, tmp_vec, out_vec);
    actor_types[type_id].probe_offset.x = (s16)(s32)((f32)out_vec[0] * 1.0f);
    actor_types[type_id].probe_offset.y = (s16)(s32)((f32)out_vec[1] * 1.0f);
    actor_types[type_id].probe_offset.z = (s16)(s32)((f32)out_vec[2] * 1.0f);

    return CameraAnd_053(actor_idx, 0x64, 1);
}

void America_Task_048(u8 actor_idx) {
    EraAmericaUpdateBhAmericaActor *actors = BhAmerica_GetActors();
    EraAmericaUpdateBhAmericaActor *actor = &actors[actor_idx];
    BhAmericaPartNode *parts = BhAmerica_GetParts();
    EraAmericaUpdateBhAmericaActorTypeInfo *actor_types = BhAmerica_GetActorTypes();
    BhAmericaPlayerEntity *player = BhAmerica_GetPlayer();
    void *color_raw = &gAmericaData_0016;
    const BhAmericaColor3 *color_src = color_raw;
    BhAmericaColor3 smoke_color = *color_src;
    s8 child_part_idx = parts[actor->root_part_idx].child_idx;
    BhAmericaPartNode *child_part = &parts[child_part_idx];
    s16 type_id = (s16)actor->type_id;
    u32 flags = actor->flags & ~BH_AMERICA_FLAG_BIT_400000;

    actor->flags = flags;
    if ((flags & BH_AMERICA_FLAG_BIT_1000) != 0U) {
        s32 world_x;
        s32 world_y;
        s32 world_z;

        if ((gBhState_0017 & 1U) != 0U) {
            actor->flags = flags | BH_AMERICA_FLAG_BIT_80000000;
        }
        WeaponsAnd_070(&actor->pos_x, child_part->pos_x, child_part->pos_y, child_part->pos_z, &world_x, &world_y, &world_z);
        if ((Core_Routine_037() % 8) == 0) {
            u16 rand_x = (u16)Core_Routine_037();
            s32 rand_z = Core_Routine_037();

            HudAnd_078(
                (s16)world_x,
                (s16)world_y,
                (s16)world_z,
                (s16)((((s32)rand_x % 2000) + world_x) - 0x3E8),
                0xBB8,
                (s16)(((rand_z % 2000) + world_z) - 0x3E8),
                5
            );
        }
        if (actor->phase_timer >= 0x65) {
            child_part->pos_y = (s16)(s32)((((f64)(f32)sins((u16)((actor->phase_timer * -0x1F4) + 0x186A0)) / BH_AMERICA_FIXED16_SCALE) * 130.0) + 102.0);
            if ((gBhState_0017 & 3U) == 0U) {
                DestructiblesAnd_028((s16)world_x, (s16)world_y, (s16)world_z, 0x50, 0xA, 8, 0x28, 0xFF, 0xFF, 0, 0);
            }
            child_part->rot_z = (s16)(u16)((child_part->rot_z - (actor->phase_timer * 0x7D0)) + 0x61A80);
        }
        if (child_part->pos_y < 0x29) {
            WaveAnd_062(actor_idx, 0x12D);
            if ((gBhState_0017 & 3U) == 0U) {
                s16 ground_y = (s16)(PlayerControl_012((s16)world_x, (s16)world_z) >> 8);

                DestructiblesAnd_028((s16)world_x, ground_y, (s16)world_z, 0x78, 0xA, 6, 0x28, 0xFF, 0xA6, 0x85, 0x2F);
                ground_y = (s16)(PlayerControl_012((s16)world_x, (s16)world_z) >> 8);
                HudAnd_011((s16)world_x, ground_y, (s16)world_z, 0, 0x7F, 0, 0x64, 0xFF, 0x3C, 0xA, 0x6A, 0x53, 0);
                WaveAnd_046((s16)world_x, (s16)world_y, (s16)world_z, 3.0f);
            }
        }
        if (actor->phase_timer != 0) {
            actor->phase_timer = (s16)(actor->phase_timer - 1);
        }
        return;
    }

    child_part->pos_y = (s16)(s32)((((f64)(f32)sins((u16)(gBhState_0017 * 0x3E8U)) / BH_AMERICA_FIXED16_SCALE) * 10.0) + 102.0);
    child_part->rot_x = (s16)(s32)(((f64)(f32)sins((u16)(gBhState_0017 * 0x640U)) / BH_AMERICA_FIXED16_SCALE) * 1600.0);
    child_part->rot_y = (s16)(s32)(((f64)(f32)coss((u16)(gBhState_0017 * 0x578U)) / BH_AMERICA_FIXED16_SCALE) * 1400.0);
    HudAnd_078(actor->pos_x, (s16)(actor->pos_y + 0x3C), actor->pos_z, actor->pos_x, (s16)(actor->pos_y - 0x14), actor->pos_z, 1);

    if ((gBhState_0017 % (u32)(((s32)(actor->health * 0xF) / (s32)actor_types[type_id].max_health) + 8)) == 0U) {
        s16 pos_xz[2];

        pos_xz[0] = actor->pos_x;
        pos_xz[1] = actor->pos_z;
        PlayerControl_024(pos_xz, 0, 0xC8, 0xFF, &smoke_color.r, 0x96, 0xA, 0);
        actor->timer = 0;
        WaveAnd_062(actor_idx, 0x13F);
    } else {
        actor->timer = 0x3E8;
    }

    if (CameraAnd_012(&player->pos_x, &actor->pos_x) < 0x7D0) {
        if (actor->timer == 0) {
            CameraAnd_043(actor_idx, 0, (s16)(CameraAnd_044(0x200, 0x10U) + 0x2000));
            actor->timer = 0;
            CameraAnd_043(actor_idx, 0, (s16)(CameraAnd_044(0x200, 0x10U) + 0x6000));
            actor->timer = 0;
            CameraAnd_043(actor_idx, 0, (s16)(CameraAnd_044(0x200, 0x10U) + 0xA000));
            actor->timer = 0;
            CameraAnd_043(actor_idx, 0, (s16)(CameraAnd_044(0x200, 0x10U) + 0xE000));
            actor->timer = gBhState_0001;
        }
    } else {
        actor->timer = 0x1E;
    }

    if (actor->timer != 0) {
        actor->timer = (s16)(actor->timer - 1);
    }
}

void America_Task_049(s32 actor_idx_arg) {
    s32 actor_idx = actor_idx_arg & 0xFF;
    EraAmericaUpdateBhAmericaActor *actor = &BhAmerica_GetActors()[actor_idx];
    u32 flags = actor->flags;

    if ((flags & BH_AMERICA_FLAG_BIT_1000) != 0U) {
        if (actor->phase_timer != 0) {
            actor->phase_timer = (s16)(actor->phase_timer - 1);
        }
    } else {
        actor->flags = flags | BH_AMERICA_FLAG_BIT_400000;
        WorldGrid_052(actor_idx);
    }
}

void America_Task_050(s32 actor_idx_arg) {
    EraAmericaUpdateBhAmericaActor *actor = &BhAmerica_GetActors()[actor_idx_arg & 0xFF];
    BhAmericaPartNode *parts = BhAmerica_GetParts();
    EraAmericaUpdateBhAmericaActorTypeInfo *actor_types = BhAmerica_GetActorTypes();
    u32 flags = actor->flags;
    s16 child_part_idx = (s16)parts[actor->root_part_idx].child_idx;

    if ((flags & BH_AMERICA_FLAG_DEAD) == 0U) {
        if ((flags & BH_AMERICA_FLAG_ACTIVE_MASK) != 0U) {
            DestructiblesAnd_035(actor->pos_x, (s16)(actor->pos_y + 0x66), actor->pos_z, 0x64U, 0);
            CameraAnd_065(child_part_idx);
        }
        actor->phase_timer = 0x1E;
        return;
    }

    if ((actor->phase_timer == 2) && ((flags & BH_AMERICA_FLAG_ACTIVE_MASK) != 0U)) {
        u16 radius = (u16)((u32)actor_types[actor->type_id].explosion_scale * 0x14U);

        DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, radius, 8);
    }
}

void America_Task_051(
    u8 actor_idx,
    s32 target_height,
    u8 steer_mode,
    s16 part_a_idx,
    s16 part_b_idx,
    s16 max_pitch_up,
    s16 max_pitch_down,
    s16 max_roll,
    f32 speed_damping
) {
    EraAmericaUpdateBhAmericaActor *actor = &BhAmerica_GetActors()[actor_idx];
    BhAmericaPartNode *parts = BhAmerica_GetParts();
    BhAmericaPartNode *part_a = &parts[part_a_idx];
    BhAmericaPartNode *part_b = &parts[part_b_idx];
    EraAmericaUpdateBhAmericaActorTypeInfo *actor_types = BhAmerica_GetActorTypes();
    s32 level_pitch = 0;
    s32 level_roll = 0;
    f64 lift = (f64)actor->lift_vel;
    u8 type_id = actor->type_id;
    u16 rot_y = (u16)part_a->rot_y;
    u16 rot_x = (u16)part_a->rot_x;
    s16 cos_rx;
    s16 cos_ry;
    s16 sin_ry;
    s16 sin_rx;
    s32 fwd_step;
    s32 side_step;
    s32 ground_y;

    WaveAnd_062(actor_idx, 0x1E);
    cos_rx = coss(rot_x);
    cos_ry = coss(rot_y);
    actor->hover_offset_y = (s16)(s32)((f64)actor->hover_offset_y + (lift * ((f64)(f32)cos_ry / BH_AMERICA_FIXED16_SCALE) * ((f64)(f32)cos_rx / BH_AMERICA_FIXED16_SCALE)));
    sin_ry = sins(rot_y);
    fwd_step = (s32)(((f64)(f32)coss(rot_x) / BH_AMERICA_FIXED16_SCALE) * (lift * ((f64)(f32)sin_ry / BH_AMERICA_FIXED16_SCALE)));
    sin_rx = sins(rot_x);
    side_step = (s32)(((f64)(f32)coss(rot_y) / BH_AMERICA_FIXED16_SCALE) * (lift * ((f64)(f32)sin_rx / BH_AMERICA_FIXED16_SCALE)));

    if (fwd_step != 0) {
        VehiclePhysics_030(&actor->pos_x, actor->yaw, (s16)fwd_step);
    }
    if (side_step != 0) {
        VehiclePhysics_030(&actor->pos_x, (u16)(actor->yaw + BH_AMERICA_ANGLE_90_DEG), (s16)side_step);
    }

    actor->lift_vel = (s16)(s32)((f64)actor->lift_vel * 0.9);
    actor->speed = (s16)(s32)((f32)actor->speed * (1.0f - speed_damping));
    ground_y = PlayerControl_012(actor->pos_x, actor->pos_z) >> 8;
    if (ground_y < gArenaWork_0009) {
        ground_y = gArenaWork_0009;
    }
    if ((actor->hover_offset_y + actor->pos_y) < (target_height + ground_y)) {
        actor->lift_vel = (s16)(actor->lift_vel + actor_types[type_id].lift_accel);
    } else {
        actor->lift_vel = (s16)(actor->lift_vel - actor_types[type_id].lift_accel);
    }

    switch (steer_mode) {
    case BH_AMERICA_STEER_LEVEL:
        level_pitch = 1;
        level_roll = 1;
        break;

    case BH_AMERICA_STEER_PITCH_UP:
        level_roll = 1;
        if (part_b->rot_y < max_pitch_up) {
            part_b->rot_y = (s16)(part_b->rot_y + BH_AMERICA_PITCH_STEP);
        }
        if (part_a->rot_y < max_pitch_up) {
            part_a->rot_y = (s16)(part_a->rot_y + BH_AMERICA_PITCH_STEP);
        }
        break;

    case BH_AMERICA_STEER_PITCH_DOWN:
        level_roll = 1;
        if (max_pitch_down < part_b->rot_y) {
            part_b->rot_y = (s16)(part_b->rot_y - BH_AMERICA_PITCH_STEP);
        }
        if (max_pitch_down < part_a->rot_y) {
            part_a->rot_y = (s16)(part_a->rot_y - BH_AMERICA_PITCH_STEP);
        }
        break;

    case BH_AMERICA_STEER_BANK_ROLL:
        level_pitch = 1;
        if (part_b->rot_x < max_roll) {
            part_b->rot_x = (s16)(part_b->rot_x + BH_AMERICA_PITCH_STEP);
            part_a->rot_x = (s16)(part_a->rot_x + BH_AMERICA_PITCH_STEP);
        }
        break;

    default:
        break;
    }

    if (level_pitch != 0) {
        if (part_b->rot_y < 0) {
            part_b->rot_y = (s16)(part_b->rot_y + BH_AMERICA_PITCH_STEP);
        } else if (part_b->rot_y > 0) {
            part_b->rot_y = (s16)(part_b->rot_y - BH_AMERICA_PITCH_STEP);
        }
        if (part_a->rot_y < 0) {
            part_a->rot_y = (s16)(part_a->rot_y + BH_AMERICA_PITCH_STEP);
        } else if (part_a->rot_y > 0) {
            part_a->rot_y = (s16)(part_a->rot_y - BH_AMERICA_PITCH_STEP);
        }
    }

    if (level_roll != 0) {
        if (part_b->rot_x < 0) {
            part_b->rot_x = (s16)(part_b->rot_x + BH_AMERICA_PITCH_STEP);
            part_a->rot_x = (s16)(part_a->rot_x + BH_AMERICA_PITCH_STEP);
        } else if (part_b->rot_x > 0) {
            part_b->rot_x = (s16)(part_b->rot_x - BH_AMERICA_PITCH_STEP);
            part_a->rot_x = (s16)(part_a->rot_x - BH_AMERICA_PITCH_STEP);
        }
    }
}

void America_Task_052(u8 actor_idx, s32 rate_x, s32 rate_y) {
    u8 type_id = BhAmerica_GetActors()[actor_idx].type_id;
    EraAmericaUpdateBhAmericaActorTypeInfo *type_info = &BhAmerica_GetActorTypes()[type_id];

    type_info->turn_rate_x = (s16)(s32)((f32)rate_x * 1.0f);
    type_info->turn_rate_y = (s16)(s32)((f32)rate_y * 1.0f);
}

void America_Task_053(u8 actor_idx) {
    EraAmericaUpdateBhAmericaActor *actors = BhAmerica_GetActors();
    BhAmericaPairActor *pair_actors = BhAmerica_GetPairActors();
    EraAmericaUpdateBhAmericaActorTypeInfo *actor_types = BhAmerica_GetActorTypes();
    EraAmericaUpdateBhAmericaActor *actor = &actors[actor_idx];
    BhAmericaPairActor *link = &pair_actors[actor->parent_idx];
    u8 child_a = link->child_a;
    u8 child_b = link->child_b;

    if ((actor->flags & BH_AMERICA_FLAG_BIT_4000) != 0U) {
        if ((link->flags & BH_AMERICA_FLAG_BIT_1000) != 0U) {
            if ((gBhState_0017 & 1U) == 0U) {
                Audio_Routine_055(BhAmerica_AddrToPtr(gBhState_0019), 0xB3, 0.0f, 0, -1.0f);
            }
            if ((u32)actor->burst_step < BH_AMERICA_MAX_BURST_STEPS) {
                u32 phase_mod = gBhState_0017 & 3U;
                s16 angle;
                s16 pos_x;
                s16 pos_y;
                s16 pos_z;

                if (phase_mod == 0U) {
                    actor->flags |= BH_AMERICA_FLAG_BIT_80000000;
                } else if (phase_mod == 1U) {
                    actors[child_a].flags |= BH_AMERICA_FLAG_BIT_80000000;
                } else if (phase_mod == 2U) {
                    actors[child_b].flags |= BH_AMERICA_FLAG_BIT_80000000;
                }
                gAmericaData_0033 = (s16)(gAmericaData_0033 + 4);
                angle = (s16)((u32)actor->burst_step << 0xC);
                gAmericaData_0034 = (s16)(gAmericaData_0034 + 4);
                gAmericaData_0034 = (s16)(s32)((f64)gAmericaData_0034 + (20.0 * ((f64)(f32)sins((u16)angle) / BH_AMERICA_FIXED16_SCALE)));
                gAmericaData_0033 = (s16)(s32)((f64)gAmericaData_0033 + (40.0 * ((f64)(f32)sins((u16)angle) / BH_AMERICA_FIXED16_SCALE)));
                actor->burst_step = (u8)(actor->burst_step + 1U);
                pos_x = actor->pos_x;
                pos_y = actor->pos_y;
                pos_z = actor->pos_z;
                if (angle == -0x4000) {
                    DestructiblesAnd_031(pos_x, (s16)(pos_y + 0xC8), pos_z, 0x23, 6);
                    DestructiblesAnd_031(pos_x, pos_y, pos_z, 0x32, 6);
                    DestructiblesAnd_031(pos_x, (s16)(pos_y - 0xC8), pos_z, 0x3C, 6);
                }
                if (angle < 0) {
                    HudAnd_012(pos_x, pos_y, pos_z, 0x320U, 0xF, 0xA, 0x28);
                }
            } else {
                EraAmericaUpdateBhAmericaActor *actor_a = &actors[child_a];
                EraAmericaUpdateBhAmericaActor *actor_b = &actors[child_b];

                actor_a->flags &= ~BH_AMERICA_FLAG_BIT_400000;
                actor_b->flags &= ~BH_AMERICA_FLAG_BIT_400000;
                actor_types[actor_a->type_id].anim_state = 0x63;
                actor_types[actor_b->type_id].anim_state = 0x63;
                link->flags &= ~BH_AMERICA_FLAG_BIT_1000;
                WaveAnd_062(actor_idx, 0x13E);
            }
            gAmericaFlt_0001 = (f32)((f64)gAmericaData_0033 * 0.00390625);
            gAmericaFlt_0002 = (f32)((f64)gAmericaData_0034 * 0.00390625);
        }
    } else {
        gAmericaData_0033 = BH_AMERICA_SCALE_UNIT;
        gAmericaFlt_0001 = 1.0f;
        gAmericaData_0034 = BH_AMERICA_SCALE_UNIT;
        gAmericaFlt_0002 = 1.0f;
        actor->burst_step = 0U;
    }

    Render_Routine_005(gAmericaData_0033, Core_Routine_055(BhAmerica_PtrToSegAddr(gRspSegment_0002)));
    Render_Routine_005(gAmericaData_0034, Core_Routine_055(BhAmerica_PtrToSegAddr(gRspSegment_0004)));
}

void America_Task_054(u8 actor_idx) {
    EraAmericaUpdateBhAmericaActor *actors = BhAmerica_GetActors();
    EraAmericaUpdateBhAmericaActor *actor = &actors[actor_idx];
    EraAmericaUpdateBhAmericaActor *parent = &actors[actor->parent_idx];
    EraAmericaUpdateBhAmericaActorTypeInfo *actor_types = BhAmerica_GetActorTypes();
    BhAmericaPlayerEntity *player = BhAmerica_GetPlayer();
    void *veh_raw = &gArenaWork_0018;
    const BhAmericaVehicleTypeEntry *vehicle_types = veh_raw;
    s32 ground_y = PlayerControl_012(actor->pos_x, actor->pos_z) >> 8;

    if ((actor->flags & BH_AMERICA_FLAG_BIT_7000) == BH_AMERICA_FLAG_BIT_7000) {
        u32 parent_flags = parent->flags;

        if ((parent_flags & BH_AMERICA_FLAG_BIT_4000) != 0U) {
            actor_types[BH_AMERICA_SPECIAL_TYPE_27].special_param_a = 0x600;
            actor_types[BH_AMERICA_SPECIAL_TYPE_27].aim_clamp = 0x400;
            WorldGrid_057(actor_idx);
            if (((ground_y + 0x546) < actor->pos_y) || (actor->vel_y > 0)) {
                if (actor->vel_y < 0x7830) {
                    actor->vel_y = (s16)(actor->vel_y + 0x7D0);
                }
            }
            if (actor->vel_y >= 0x7830) {
                parent->flags = (parent_flags & ~BH_AMERICA_FLAG_BIT_4000) | BH_AMERICA_FLAG_BIT_8000;
                actor->flags |= BH_AMERICA_FLAG_BIT_40000000;
            }
        } else if ((parent_flags & BH_AMERICA_FLAG_BIT_8000) != 0U) {
            WaveAnd_062(actor_idx, 0x13C);
            if (((actor->flags & BH_AMERICA_FLAG_BIT_40000000) == 0U) || ((actor->anim_flags & 1U) != 0U)) {
                s16 dist;

                WaveAnd_046(actor->pos_x, (s16)ground_y, actor->pos_z, 5.0f);
                WaveAnd_062(actor_idx, 0x259);
                DestructiblesAnd_028(actor->pos_x, (s16)ground_y, actor->pos_z, 0x5DC, 0xC, 0x10, 0x28, 0xFF, 0xA6, 0x85, 0x2F);
                HudAnd_011(actor->pos_x, (s16)(ground_y + 5), actor->pos_z, 0, 0x7F, 0, 0xC8, 0xFF, 0x3C, 0x14, 0x6A, 0x53, 0);
                DestructiblesAnd_067(0xFF);
                gAmericaData_0022 = (u32)(s32)actor->pos_x;
                gAmericaData_0023 = (u32)(s32)actor->pos_z;
                dist = CameraAnd_012(&player->pos_x, &actor->pos_x);
                if ((s32)dist < ((s32)vehicle_types[player->type_id].hit_radius + 0x64)) {
                    WeaponsAnd_051(&player->pos_x);
                } else if (((s32)dist < 0x3D0900) && ((player->status_flags & BH_AMERICA_PLAYER_IMMUNE_FLAG) == 0U)) {
                    s32 diff_x = actor->pos_x - player->pos_x;
                    s32 diff_z = actor->pos_z - player->pos_z;
                    s32 falloff = 0x3D0900 - (s32)dist;
                    u16 knock_yaw = (u16)Core_Routine_035((f32)(-diff_x), (f32)(-diff_z));

                    VehiclePhysics_035(
                        &player->pos_x,
                        knock_yaw,
                        (s16)(s32)(((f32)falloff / 976.5625f) + 8192.0f),
                        (f32)(falloff * 0x32) / 4000000.0f
                    );
                    player->jitter_x = (s16)(0x3E8 - (Core_Routine_037() % 2000));
                    player->jitter_y = (s16)(0x3E8 - (Core_Routine_037() % 2000));
                    player->jitter_z = (s16)(0x3E8 - (Core_Routine_037() % 2000));
                }
                parent->flags &= ~BH_AMERICA_FLAG_BIT_8000;
                actor->timer = 0x32;
            }
        } else {
            if (actor->vel_y > 0) {
                actor->vel_y = (s16)(actor->vel_y - 0x7D0);
            }
            if ((actor->timer < 0x28) && (((s32)gAmericaData_0022 != -1) || ((s32)gAmericaData_0023 != -1))) {
                f64 radius = (f64)((actor->timer * -0x32) + 0x7D0);
                u16 angle = (u16)((actor->timer % 5) * 0x3333);
                s32 ring_x = (s32)((((f64)(f32)sins(angle) / BH_AMERICA_FIXED16_SCALE) * radius) + (f64)(s32)gAmericaData_0022);
                s32 ring_z = (s32)((f64)(s32)gAmericaData_0023 - (((f64)(f32)coss(angle) / BH_AMERICA_FIXED16_SCALE) * radius));

                DestructiblesAnd_037((s16)ring_x, (s16)ground_y, (s16)ring_z, 0x96U, 0);
                actor->flags |= BH_AMERICA_FLAG_BIT_400000;
                WeaponsAnd_055((s16)ring_x, (s16)ground_y, (s16)ring_z, 0xDAC);
                actor->flags &= ~BH_AMERICA_FLAG_BIT_400000;
            }
            if (actor->timer == 0) {
                parent->flags |= BH_AMERICA_FLAG_BIT_4000;
            }
        }
    }
}

void America_Task_055(s32 actor_idx_arg) {
    u8 actor_idx = (u8)(actor_idx_arg & 0xFF);
    void *scale_raw = &gAmericaData_0024;
    const Vec3s *scale_src = scale_raw;
    Vec3s scale = *scale_src;

    scale.y = (s16)((BhAmerica_GetActors()[actor_idx].phase_timer * 3) + 0x80);
    Render_Routine_003(NULL, NULL, &scale.x, Core_Routine_055(BhAmerica_PtrToSegAddr(gRspSegment_0003)));
}

void America_Task_056(s32 actor_idx_arg) {
    u8 actor_idx = (u8)(actor_idx_arg & 0xFF);
    EraAmericaUpdateBhAmericaActor *actors = BhAmerica_GetActors();
    EraAmericaUpdateBhAmericaActor *actor = &actors[actor_idx];
    EraAmericaUpdateBhAmericaActor *parent = &actors[actor->parent_idx];
    BhAmericaPartNode *parts = BhAmerica_GetParts();
    BhAmericaPlayerEntity *player = BhAmerica_GetPlayer();
    s32 target_height = 0x190;
    s32 min_dist = 0x2BC;
    s32 max_dist = 0x384;

    if ((parent->flags & BH_AMERICA_FLAG_BIT_10000) == 0U) {
        s8 child_part_idx = parts[actor->root_part_idx].child_idx;
        s8 sibling_part_idx = parts[child_part_idx].sibling_idx;
        s8 outer_part_idx = parts[sibling_part_idx].sibling_idx;
        s16 shadow_xz[2];
        u8 shadow_rgb[3];
        f32 scale_factor;
        s32 dx;
        s32 dz;
        s32 dist;

        if (actor->speed != 0) {
            WaveAnd_062(actor_idx, 0x25E);
        } else {
            WaveAnd_062(actor_idx, 0x25D);
        }

        shadow_xz[0] = actor->pos_x;
        shadow_xz[1] = actor->pos_z;
        shadow_rgb[0] = 0xFFU;
        shadow_rgb[1] = 0xFFU;
        shadow_rgb[2] = 0xFFU;
        scale_factor = (f32)(((PlayerControl_012(actor->pos_x, actor->pos_z) >> 8) - actor->pos_y) + 0x4B0) / 600.0f;
        TerrainCollision_112(shadow_xz, shadow_rgb, (s16)(s32)(scale_factor * 256.0f), (s16)(s32)(scale_factor * 800.0f));
        SceneAnd_079((s32)actor_idx, 0x7000);

        if ((actor->flags & BH_AMERICA_FLAG_BIT_4000) != 0U) {
            u32 parent_flags = parent->flags;

            min_dist = 0x258;
            max_dist = 0x320;
            if ((parent_flags & BH_AMERICA_FLAG_BIT_1000) != 0U) {
                target_height = 0x2BC;
            } else if ((parent_flags & BH_AMERICA_FLAG_BIT_4000) != 0U) {
                target_height = 0x5DC;
                min_dist = 0;
                max_dist = 0;
            } else {
                target_height = 0x258;
            }
        }

        SceneAnd_085((s32)actor_idx);
        CameraAnd_037(actor_idx, (s16)child_part_idx, 0x2000);
        dx = actor->pos_x - player->pos_x;
        dz = actor->pos_z - player->pos_z;
        dist = (s32)sqrtf((f32)((dx * dx) + (dz * dz)));

        if ((parent->ai_mode_flags & BH_AMERICA_AI_MODE_APPROACH) != 0U) {
            u8 steer_mode;

            if ((CameraAnd_014(actor_idx, 0x1000U) != 0) && (dist >= 0x5DD)) {
                steer_mode = BH_AMERICA_STEER_PITCH_UP;
            } else {
                steer_mode = BH_AMERICA_STEER_LEVEL;
                parent->ai_mode_flags &= (u8)~BH_AMERICA_AI_MODE_APPROACH;
            }
            America_Task_051(actor_idx, target_height, steer_mode, (s16)outer_part_idx, (s16)sibling_part_idx, 0x36B0, -0x1388, 0x9C4, 0.1f);
            if ((actor->hover_offset_y + actor->pos_y) < 0x1F4) {
                actor->hover_offset_y = (s16)(0x1F4 - actor->pos_y);
            }
        } else if ((parent->flags & BH_AMERICA_FLAG_BIT_8000) == 0U) {
            u8 steer_mode;

            if (CameraAnd_014(actor_idx, 0x2000U) != 0) {
                s16 speed = actor->speed;

                if (dist < (min_dist - speed)) {
                    steer_mode = BH_AMERICA_STEER_PITCH_DOWN;
                    parent->flags |= BH_AMERICA_FLAG_BIT_2000;
                } else if ((speed + max_dist) < dist) {
                    u32 updated_flags = parent->flags & ~BH_AMERICA_FLAG_BIT_2000;

                    parent->flags = updated_flags;
                    if (((max_dist + 0x190) < dist) && ((actor->flags & BH_AMERICA_FLAG_BIT_4000) != 0U) && ((updated_flags & BH_AMERICA_FLAG_BIT_5000) == 0U)) {
                        parent->ai_mode_flags = BH_AMERICA_AI_MODE_APPROACH;
                    }
                    steer_mode = BH_AMERICA_STEER_PITCH_UP;
                } else {
                    steer_mode = BH_AMERICA_STEER_BANK_ROLL;
                }
            } else {
                steer_mode = BH_AMERICA_STEER_LEVEL;
            }
            America_Task_051(actor_idx, target_height, steer_mode, (s16)outer_part_idx, (s16)sibling_part_idx, 0x1F40, -0x1388, 0x9C4, 0.1f);
        }

        America_Task_053(actor_idx);
        America_Task_055(actor_idx);
        America_Task_052(actor_idx, 0xC8, 0x96);
        America_Task_054(actor_idx);
        if (actor->timer != 0) {
            actor->timer = (s16)(actor->timer - 1);
        }
        SceneAnd_089(actor_idx);
    }
}

s32 America_Task_057(u8 actor_idx) {
    void *probe_a_raw = &gAmericaData_0025;
    const Vec3s *probe_a_src = probe_a_raw;
    Vec3s probe_a = *probe_a_src;
    void *probe_b_raw = &gAmericaData_0026;
    const Vec3s *probe_b_src = probe_b_raw;
    Vec3s probe_b = *probe_b_src;
    void *probe_c_raw = &gAmericaData_0027;
    const Vec3s *probe_c_src = probe_c_raw;
    Vec3s probe_c = *probe_c_src;
    EraAmericaUpdateBhAmericaActor *actor = &BhAmerica_GetActors()[actor_idx];
    BhAmericaPartNode *parts = BhAmerica_GetParts();
    s8 root_idx = (s8)actor->root_part_idx;
    s8 child_idx = parts[actor->root_part_idx].child_idx;
    u8 type_id = actor->type_id;
    s8 sub_idx = parts[child_idx].child_idx;
    s8 sib_idx = parts[sub_idx].sibling_idx;
    BhAmericaPartNode *target_part = &parts[sib_idx];
    s8 inner_sib_idx = parts[target_part->child_idx].sibling_idx;

    if (BhAmerica_TestBeamProbe(actor_idx, type_id, root_idx, child_idx, inner_sib_idx, target_part, &probe_a) != 0) {
        return 1;
    }
    if (BhAmerica_TestBeamProbe(actor_idx, type_id, root_idx, child_idx, inner_sib_idx, target_part, &probe_b) != 0) {
        return 1;
    }
    if (BhAmerica_TestBeamProbe(actor_idx, type_id, root_idx, child_idx, inner_sib_idx, target_part, &probe_c) != 0) {
        return 1;
    }
    return 0;
}

void America_Task_058(u8 actor_idx, s32 offset_x, s32 offset_y, s32 offset_z, s32 direction) {
    EraAmericaUpdateBhAmericaActor *actors = BhAmerica_GetActors();
    BhAmericaPairActor *pair_actors = BhAmerica_GetPairActors();
    BhAmericaPartNode *parts = BhAmerica_GetParts();
    EraAmericaUpdateBhAmericaActorTypeInfo *actor_types = BhAmerica_GetActorTypes();
    BhAmericaPlayerEntity *player = BhAmerica_GetPlayer();
    EraAmericaUpdateBhAmericaActor *actor = &actors[actor_idx];
    u8 type_id = actor->type_id;
    EraAmericaUpdateBhAmericaActor *parent = &actors[actor->parent_idx];
    BhAmericaPairActor *grandparent = &pair_actors[parent->parent_idx];
    u8 twin_a = grandparent->child_a;
    u8 twin_b = grandparent->child_b;
    s16 root_part_idx = actor->root_part_idx;
    BhAmericaPartNode *part_root = &parts[root_part_idx];
    s8 part_b_idx = part_root->child_idx;
    BhAmericaPartNode *part_b = &parts[part_b_idx];
    BhAmericaPartNode *part_c = &parts[part_b->child_idx];
    s8 part_d_idx = part_c->sibling_idx;
    s32 sweep_yaw;
    u32 gp_flags;

    America_Task_052(actor_idx, 0x190, 0x190);
    part_root->rot_y = CameraAnd_028(
        part_root->rot_y,
        (s16)(BhAmerica_CalcAimPitch(actor) - 0x400),
        0x1F40,
        -0x1770,
        actor_types[type_id].aim_clamp
    );
    sweep_yaw = direction * -0x400;
    part_root->rot_z = (s16)sweep_yaw;
    CameraAnd_034(actor_idx, (s16)part_b_idx, 0xFA0);

    gp_flags = grandparent->flags;
    if ((gp_flags & BH_AMERICA_FLAG_BIT_1000) == 0U) {
        u32 actor_flags = actor->flags;
        s32 vec_a[3];
        s16 tmp_vec[3];

        if ((actor_flags & BH_AMERICA_FLAG_BIT_2000) != 0U) {
            BhAmericaPartNode *part_d = &parts[part_d_idx];
            s16 phase_timer = actor->phase_timer;
            s16 base_off[3];
            s32 beam_start_x;
            s32 beam_start_y;
            s32 beam_start_z;
            s32 beam_end_x;
            s32 beam_end_y;
            s32 beam_end_z;

            part_d->pos_z = (s16)(part_d->pos_z + phase_timer);
            part_d->pos_z = (s16)(part_d->pos_z + ((direction * phase_timer) / 8));
            if (phase_timer == -0x58) {
                actor->flags = actor_flags & ~BH_AMERICA_FLAG_BIT_2000;
            }
            actor->phase_timer = (s16)(phase_timer - 8);

            base_off[0] = (s16)offset_x;
            base_off[1] = (s16)offset_y;
            base_off[2] = (s16)offset_z;
            SceneAnd_080(part_b_idx, base_off, vec_a);
            tmp_vec[0] = (s16)vec_a[0];
            tmp_vec[1] = (s16)vec_a[1];
            tmp_vec[2] = (s16)vec_a[2];
            SceneAnd_080((s8)root_part_idx, tmp_vec, vec_a);
            WeaponsAnd_070(
                &actor->pos_x,
                (s16)(s32)((f32)vec_a[0] * 1.0f),
                (s16)(s32)((f32)vec_a[1] * 1.0f),
                (s16)(s32)((f32)vec_a[2] * 1.0f),
                &beam_start_x,
                &beam_start_y,
                &beam_start_z
            );

            SceneAnd_080(part_b_idx, &part_d->pos_x, vec_a);
            tmp_vec[0] = (s16)vec_a[0];
            tmp_vec[1] = (s16)vec_a[1];
            tmp_vec[2] = (s16)vec_a[2];
            SceneAnd_080((s8)root_part_idx, tmp_vec, vec_a);
            WeaponsAnd_070(
                &actor->pos_x,
                (s16)(s32)((f32)vec_a[0] * 1.0f),
                (s16)(s32)((f32)vec_a[1] * 1.0f),
                (s16)(s32)((f32)vec_a[2] * 1.0f),
                &beam_end_x,
                &beam_end_y,
                &beam_end_z
            );

            HudAnd_078(
                (s16)beam_start_x,
                (s16)beam_start_y,
                (s16)beam_start_z,
                (s16)beam_end_x,
                (s16)beam_end_y,
                (s16)beam_end_z,
                1
            );

            if ((actor->flags & BH_AMERICA_FLAG_BIT_4000) != 0U) {
                s8 d_child = part_d->child_idx;
                s8 d_sib1 = parts[d_child].sibling_idx;
                s8 d_sib2 = parts[d_sib1].sibling_idx;
                s16 chain[3];
                s8 hit_step;

                chain[0] = (s16)d_child;
                chain[1] = (s16)d_sib1;
                chain[2] = (s16)d_sib2;
                if (sweep_yaw < -0x3FF) {
                    hit_step = WorldGrid_075(actor_idx, 3, BH_AMERICA_WORLD_PROBE_MAX, chain, &gAmericaData_0018);
                } else {
                    hit_step = WorldGrid_075(actor_idx, 3, BH_AMERICA_WORLD_PROBE_MAX, chain, &gAmericaData_0019);
                }
                if (hit_step == BH_AMERICA_WORLD_PROBE_MAX) {
                    actor->flags &= ~BH_AMERICA_FLAG_BIT_4000;
                }
            }

            if ((actor->phase_timer < 0) &&
                (actor->phase_timer >= -0x2B) &&
                (America_Task_057(actor_idx) != 0) &&
                ((actor->flags & BH_AMERICA_FLAG_BIT_1000) == 0U)) {
                EraAmericaUpdateBhAmericaActor *twin_actor_a = &actors[twin_a];
                EraAmericaUpdateBhAmericaActor *twin_actor_b = &actors[twin_b];

                VehiclePhysics_035(&player->pos_x, (u16)(actor->yaw + BH_AMERICA_ANGLE_180_DEG), 0, 60.0f);
                WaveAnd_062(actor_idx, 0x135);
                if ((twin_actor_a->flags & BH_AMERICA_FLAG_DEAD) == 0U) {
                    twin_actor_a->attack_step = 4U;
                    twin_actor_a->timer = 0;
                    twin_actor_a->flags |= BH_AMERICA_FLAG_BIT_1000;
                }
                if ((twin_actor_b->flags & BH_AMERICA_FLAG_DEAD) == 0U) {
                    twin_actor_b->attack_step = 4U;
                    twin_actor_b->timer = 0;
                    twin_actor_b->flags |= BH_AMERICA_FLAG_BIT_1000;
                }
            }
        } else {
            u32 twin_a_flags = actors[twin_a].flags;
            u32 twin_b_flags = actors[twin_b].flags;
            s32 twin_a_ready = ((twin_a_flags & BH_AMERICA_FLAG_BIT_A000) == 0U) || ((twin_a_flags & BH_AMERICA_FLAG_DEAD) != 0U);
            s32 twin_b_ready = ((twin_b_flags & BH_AMERICA_FLAG_BIT_A000) == 0U) || ((twin_b_flags & BH_AMERICA_FLAG_DEAD) != 0U);

            if (((actor_flags & BH_AMERICA_FLAG_BIT_1000) != 0U) || (twin_a_ready && twin_b_ready)) {
                if ((actor->attack_step == 0U) &&
                    ((gp_flags & BH_AMERICA_FLAG_BIT_2000) != 0U) &&
                    (CameraAnd_016(actor_idx, (u8)part_b_idx, 0x800U) != 0) &&
                    (gAmericaData_0033 >= (BH_AMERICA_SCALE_UNIT + 1)) &&
                    ((parent->flags & BH_AMERICA_FLAG_BIT_4000) != 0U)) {
                    actor->phase_substate = 0U;
                    actor->phase_timer = 0x58;
                    actor->flags |= BH_AMERICA_FLAG_BIT_2000 | BH_AMERICA_FLAG_BIT_4000;
                } else if ((actor->attack_step != 0U) || (CameraAnd_016(actor_idx, (u8)part_b_idx, 0x800U) != 0)) {
                    s16 tx;
                    s16 ty;
                    s16 tz;

                    SceneAnd_080(part_b_idx, &part_c->pos_x, vec_a);
                    tmp_vec[0] = (s16)vec_a[0];
                    tmp_vec[1] = (s16)vec_a[1];
                    tmp_vec[2] = (s16)vec_a[2];
                    SceneAnd_080((s8)root_part_idx, tmp_vec, vec_a);
                    tx = (s16)(s32)((f32)vec_a[0] * 1.0f);
                    ty = (s16)(s32)((f32)vec_a[1] * 1.0f);
                    tz = (s16)(s32)((f32)vec_a[2] * 1.0f);
                    actor_types[type_id].target_offset.x = tx;
                    actor_types[type_id].target_offset.y = ty;
                    actor_types[type_id].target_offset.z = tz;

                    if ((parent->flags & BH_AMERICA_FLAG_BIT_4000) != 0U) {
                        s32 beam_x;
                        s32 beam_y;
                        s32 beam_z;

                        WeaponsAnd_070(&actor->pos_x, tx, ty, tz, &beam_x, &beam_y, &beam_z);
                        WaveAnd_046((s16)beam_x, (s16)beam_y, (s16)beam_z, 2.0f);
                        actor_types[type_id].anim_state = 0x60;
                    } else {
                        actor_types[type_id].anim_state = 0x22;
                    }

                    if (BhAmerica_FireAimedRay(actor_idx, 0, (s16)((s32)part_b->rot_z * -1), part_root->rot_y) != 0) {
                        u8 step = actor->attack_step;

                        if (step != 1U) {
                            if (step == 0U) {
                                actor->attack_step = 2U;
                                step = 2U;
                            }
                            actor->timer = 0xA;
                            actor->attack_step = (u8)(step - 1U);
                        } else {
                            actor->flags &= ~BH_AMERICA_FLAG_BIT_1000;
                            actor->attack_step = 0U;
                            if ((parent->flags & BH_AMERICA_FLAG_BIT_4000) != 0U) {
                                actor->timer = (s16)((Core_Routine_037() % 100) + 0x28);
                            } else {
                                actor->timer = (s16)((Core_Routine_037() % 140) + 0x3C);
                            }
                        }
                    }
                }
            }
        }

        if (actor->timer != 0) {
            actor->timer = (s16)(actor->timer - 1);
        }
    }
}

void America_Task_059(u8 actor_idx) {
    SceneAnd_081((s32)actor_idx, (s16)(s32)(-124.0f * 1.0f), (s16)(s32)(18.0f * 1.0f), (s16)(s32)(21.0f * 1.0f));
    America_Task_058(actor_idx, -0x25, 9, 0x4C, 1);
}
