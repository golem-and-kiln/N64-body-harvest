/* Actor position/speed setters, target-lock aiming raycast, grapple tether particles, and tile corner lookup. */
#include "game_api.h"
#include "ai/alien_harvesters_tables.h"

STATIC_ASSERT(sizeof(BhTablePos3s) == 0x06, "BhTablePos3s must be 0x06 bytes");
STATIC_ASSERT(sizeof(BhTableVec3f) == 0x0C, "BhTableVec3f must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhTableActorPosWork) == 0x5C, "BhTableActorPosWork must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhTableVehicleTypeInfo) == 0x70, "BhTableVehicleTypeInfo must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhTablePlayerStats) == 0x38, "BhTablePlayerStats must be 0x38 bytes");
STATIC_ASSERT(sizeof(BhTableActorSlot) == 0x50, "BhTableActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhTableVehicleSlot) == 0x5C, "BhTableVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhTableWeaponEntry) == 0x18, "BhTableWeaponEntry must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhTableHitResult) == 0x0C, "BhTableHitResult must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhTableParticle) == 0x18, "BhTableParticle must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhTableVtx) == 0x10, "BhTableVtx must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhTableGfxCmd) == 0x08, "BhTableGfxCmd must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhTableTileCornerEntry) == 0x06, "BhTableTileCornerEntry must be 0x06 bytes");

/* Converts a 32-bit guest virtual address into a generic pointer without pointer casts. */
static void *BhTable_AddrToPtr(u32 addr) {
    BhTablePtrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic pointer into a 32-bit guest virtual address without pointer casts. */
static u32 BhTable_PtrToAddr(const void *ptr) {
    BhTablePtrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Appends one 8-byte display list command to gBhState_0023. */
static void BhTable_EmitMainGfxCmd(u32 w0, u32 w1) {
    void *cmd_raw = BhTable_AddrToPtr(gBhState_0023);
    BhTableGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhTableGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Appends one 8-byte display list command to gBhState_0266. */
static void BhTable_EmitAltGfxCmd(u32 w0, u32 w1) {
    void *cmd_raw = BhTable_AddrToPtr((u32)gBhState_0266);
    BhTableGfxCmd *cmd = cmd_raw;

    gBhState_0266 += (s32)sizeof(BhTableGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Invokes WeaponsAnd_077 with its 4-argument binary signature. */
static void BhTable_FireWeaponRay(s16 *actor_words, s32 alt_mode, void *muzzle_pos, void *target_pos) {
    void *fn_raw = WeaponsAnd_077;
    BhTableWeaponFireFn fn = fn_raw;

    fn(actor_words, alt_mode, muzzle_pos, target_pos);
}

/* Clips a 3D ray endpoint against an arena boundary plane along X or Z. */
static void BhTable_ClipRayCoord(
    s32 limit,
    s32 start_axis,
    s32 *end_axis,
    s32 start_a,
    s32 *end_a,
    s32 start_b,
    s32 *end_b
) {
    f32 ratio = (f32)(limit - start_axis) / (f32)(*end_axis - start_axis);

    *end_axis = limit;
    *end_a = (s32)((f32)start_a + ((f32)(*end_a - start_a) * ratio));
    *end_b = (s32)((f32)start_b + ((f32)(*end_b - start_b) * ratio));
}

void AlienHarvesters_109(s16 *actor_words, f32 delta_y) {
    void *actor_raw = actor_words;
    BhTableActorPosWork *actor = actor_raw;

    actor->world_y += delta_y;
    actor->pos_y = (s16)(s32)actor->world_y;
}

void AlienHarvesters_110(s16 *actor_words, f32 delta_z) {
    void *actor_raw = actor_words;
    BhTableActorPosWork *actor = actor_raw;

    actor->world_z += delta_z;
    actor->pos_z = (s16)(s32)actor->world_z;
}

void AlienHarvesters_111(s16 *actor_words, f32 world_speed) {
    void *actor_raw = actor_words;
    BhTableActorPosWork *actor = actor_raw;

    actor->world_speed = world_speed;
    actor->speed_fixed = (s16)(s32)world_speed;
}

void AlienHarvesters_112(s16 *actor_words, f32 world_x) {
    void *actor_raw = actor_words;
    BhTableActorPosWork *actor = actor_raw;

    actor->world_x = world_x;
    actor->pos_x = (s16)(s32)world_x;
}

void AlienHarvesters_113(s16 *actor_words, f32 world_y) {
    void *actor_raw = actor_words;
    BhTableActorPosWork *actor = actor_raw;

    actor->world_y = world_y;
    actor->pos_y = (s16)(s32)world_y;
}

void AlienHarvesters_114(s16 *actor_words, f32 world_z) {
    void *actor_raw = actor_words;
    BhTableActorPosWork *actor = actor_raw;

    actor->world_z = world_z;
    actor->pos_z = (s16)(s32)world_z;
}

void AlienHarvesters_115(s16 pos_x, s16 pos_y, s16 pos_z) {
    void *ring_x_raw = &gArenaWork_0641;
    s16 *ring_x = ring_x_raw;
    void *ring_y_raw = &gArenaWork_0643;
    s16 *ring_y = ring_y_raw;
    void *ring_z_raw = &gArenaWork_0645;
    s16 *ring_z = ring_z_raw;
    s16 write_idx = gArenaWork_0647;

    ring_x[write_idx] = pos_x;
    ring_y[write_idx] = pos_y;
    ring_z[write_idx] = pos_z;
    gArenaWork_0647++;
    if (gArenaWork_0647 >= BH_TABLE_RING_CAPACITY) {
        gArenaWork_0647 = 0;
    }
}

void AlienHarvesters_116(void) {
    void *player_raw;
    BhTableActorPosWork *player;
    s16 *player_words;
    void *vtypes_raw = &gArenaWork_0017;
    BhTableVehicleTypeInfo *vehicle_types = vtypes_raw;
    BhTableVehicleTypeInfo *vtype;
    void *stats_raw;
    BhTablePlayerStats *stats;
    void *actors_raw = &gBhState_0007;
    BhTableActorSlot *actors = actors_raw;
    void *aim_pos_raw = &gArenaWork_0551;
    BhTablePos3s *aim_pos = aim_pos_raw;
    void *weapons_raw = &gGameData_0348;
    BhTableWeaponEntry *weapons = weapons_raw;
    BhTableWeaponEntry *weapon;
    void *hit_raw = &gArenaWork_0582;
    const BhTableHitResult *hit_result = hit_raw;
    void *crosshair_raw = &gArenaWork_0553;
    BhTablePos3s *crosshair_pos = crosshair_raw;
    s16 best_actor_idx = -1;
    s16 target_pitch = gArenaWork_0638;
    s16 target_yaw;
    s16 yaw_limit;
    s16 saved_anim = 0;
    s32 muzzle_x = 0;
    s32 muzzle_y = 0;
    s32 muzzle_z = 0;
    s32 horiz_dist = 0;
    s32 end_x;
    s32 end_y;
    s32 end_z;
    s32 bound_val;
    s32 weapon_slot;
    u16 saved_range;
    s32 alt_mode;
    void *target_ptr;

    if (gBhState_0019 == 0U) {
        gArenaWork_0550 = 0U;
        return;
    }

    player_raw = BhTable_AddrToPtr(gBhState_0019);
    player = player_raw;
    player_words = player_raw;
    vtype = &vehicle_types[player->type_id];
    yaw_limit = (vtype->yaw_limit >= 0) ? vtype->yaw_limit : (s16)(-vtype->yaw_limit);

    stats_raw = BhTable_AddrToPtr(gBhState_0214);
    stats = stats_raw;
    target_yaw = stats->aim_yaw;

    if (gBhState_0394 == BH_TABLE_WEAPON_MODE_ALT) {
        if ((vtype->flags_4C & BH_TABLE_VTYPE_FLAG_FLIP_ANIM) != 0U) {
            saved_anim = vtype->anim_2C;
            if (saved_anim < 0) {
                vtype->anim_2C = (s16)(-saved_anim);
            }
        }
        WeaponsAnd_071(player_words, 1, &muzzle_x, &muzzle_y, &muzzle_z);
    } else {
        if ((vtype->flags_4C & BH_TABLE_VTYPE_FLAG_FLIP_ANIM) != 0U) {
            saved_anim = vtype->anim_20;
            if (saved_anim < 0) {
                vtype->anim_20 = (s16)(-saved_anim);
            }
        }
        WeaponsAnd_071(player_words, 0, &muzzle_x, &muzzle_y, &muzzle_z);
    }

    if ((vtype->flags_4C & BH_TABLE_VTYPE_FLAG_NO_TURRET) == 0U) {
        u32 has_yaw_aim = vtype->flags_4C & BH_TABLE_VTYPE_FLAG_YAW_AIM;

        if (((has_yaw_aim != 0U) || ((vtype->flags_4C & BH_TABLE_VTYPE_FLAG_PITCH_ONLY) != 0U)) &&
            (((gBhState_0025 & BH_TABLE_CFG_MANUAL_AIM) != 0U) ||
             ((gBhState_0004 == BH_TABLE_ERA_JAVA) && (player->type_id == BH_TABLE_VTYPE_HOVER)))) {
            s32 pitch_step;

            if (has_yaw_aim != 0U) {
                target_yaw = (s16)(target_yaw - ((s32)(gBhState_0091 * gBhState_0091 * gBhState_0091) >> BH_TABLE_STICK_YAW_SHIFT));
            } else {
                target_yaw = 0;
            }

            pitch_step = (s32)(gBhState_0387 * gBhState_0387 * gBhState_0387) >> BH_TABLE_STICK_PITCH_SHIFT;
            if ((gBhConst_0001 & BH_TABLE_INPUT_INVERT_PITCH) != 0) {
                target_pitch = (s16)(target_pitch + pitch_step);
            } else {
                target_pitch = (s16)(target_pitch - pitch_step);
            }
            gArenaWork_0031 |= BH_TABLE_ARENA_FLAG_AIM_ACTIVE;
        } else {
            target_pitch = 0;
            target_yaw = 0;
            gArenaWork_0031 &= ~BH_TABLE_ARENA_FLAG_AIM_ACTIVE;
        }
    } else {
        gArenaWork_0031 &= ~BH_TABLE_ARENA_FLAG_AIM_ACTIVE;
        target_yaw = 0;
        target_pitch = 0;
        if (((gBhState_0025 & BH_TABLE_CFG_MANUAL_AIM) != 0U) &&
            ((player->flags_20 & BH_TABLE_ACTOR_FLAG_GROUNDED) != 0U)) {
            gArenaWork_0569 = 1;
        } else {
            gArenaWork_0569 = 0;
        }
    }

    gArenaWork_0549 = 0U;
    if (gArenaWork_0554 == 0) {
        s32 best_angle_diff = BH_TABLE_INIT_BEST_ANGLE;
        s32 idx;

        for (idx = BH_TABLE_ACTOR_LAST_INDEX; idx > 0; idx--) {
            BhTableActorSlot *candidate = &actors[idx];

            if ((candidate->type_id >= BH_TABLE_ACTOR_TYPE_MIN) &&
                ((candidate->flags_20 & BH_TABLE_ACTOR_FLAG_SKIP_A) == 0U) &&
                ((candidate->flags_20 & BH_TABLE_ACTOR_FLAG_SKIP_B) == 0U)) {
                s32 dx = (muzzle_x - candidate->pos_x) >> 1;
                s32 dz = (muzzle_z - candidate->pos_z) >> 1;

                if ((u32)((dx * dx) + (dz * dz)) < BH_TABLE_TARGET_MAX_DIST_SQ) {
                    s16 bearing = Core_Routine_035((f32)dx, (f32)dz);
                    s32 angle_diff = AlienHarvesters_080((s16)(player->aim_yaw_06 - stats->aim_yaw), bearing) -
                                     BH_TABLE_ANGLE_HALF_TURN;

                    if (angle_diff < -BH_TABLE_ANGLE_HALF_TURN) {
                        angle_diff += BH_TABLE_ANGLE_FULL_TURN;
                    }
                    if (angle_diff < 0) {
                        angle_diff = -angle_diff;
                    }
                    if (angle_diff < best_angle_diff) {
                        best_angle_diff = angle_diff;
                        best_actor_idx = (s16)idx;
                    }
                }
            }
        }

        if (best_actor_idx == -1) {
            gArenaWork_0548 = 0U;
        } else {
            gArenaWork_0548 = BhTable_PtrToAddr(&actors[best_actor_idx]);
        }
    }

    if (gArenaWork_0548 != 0U) {
        void *locked_raw = BhTable_AddrToPtr(gArenaWork_0548);
        const BhTableActorSlot *locked = locked_raw;
        s32 dx = (muzzle_x - locked->pos_x) >> 1;
        s32 dz = (muzzle_z - locked->pos_z) >> 1;

        horiz_dist = (s32)sqrtf((f32)((dx * dx) + (dz * dz)));
    }

    if ((gBhState_0025 & BH_TABLE_CFG_MANUAL_AIM) == 0U) {
        if (gArenaWork_0548 != 0U) {
            void *locked_raw = BhTable_AddrToPtr(gArenaWork_0548);
            const BhTableActorSlot *locked = locked_raw;

            target_pitch = Core_Routine_035((f32)horiz_dist, (f32)((locked->pos_y - muzzle_y) >> 1));
        } else {
            target_pitch = 0;
        }
        gArenaWork_0554 = 0;
    }

    if (target_pitch > BH_TABLE_PITCH_MAX) {
        target_pitch = BH_TABLE_PITCH_MAX;
    }
    if ((player->type_id == BH_TABLE_VTYPE_PLAYER) || ((player->flags_20 & BH_TABLE_ACTOR_FLAG_GROUNDED) != 0U)) {
        if (target_pitch < BH_TABLE_PITCH_MIN_FULL) {
            target_pitch = BH_TABLE_PITCH_MIN_FULL;
        }
    } else if (target_pitch < BH_TABLE_PITCH_MIN_DEFAULT) {
        target_pitch = BH_TABLE_PITCH_MIN_DEFAULT;
    }

    if (target_yaw > yaw_limit) {
        target_yaw = yaw_limit;
    }
    if (target_yaw < -yaw_limit) {
        target_yaw = (s16)(-yaw_limit);
    }

    {
        s16 yaw_delta = AlienHarvesters_080(stats->aim_yaw, target_yaw);
        s16 abs_yaw_delta = (yaw_delta < 0) ? (s16)(-yaw_delta) : yaw_delta;

        if (abs_yaw_delta < gArenaWork_0622) {
            stats->aim_yaw = target_yaw;
        } else {
            s16 step = (yaw_delta < 0) ? gArenaWork_0622 : (s16)(-gArenaWork_0622);
            stats->aim_yaw = (s16)(stats->aim_yaw + step);
        }
    }

    if ((gBhState_0004 == BH_TABLE_ERA_SIBERIA) && (player->type_id == BH_TABLE_VTYPE_SPECIAL_C)) {
        s16 cur_yaw = stats->aim_yaw;
        s16 abs_yaw = (cur_yaw >= 0) ? cur_yaw : (s16)(-cur_yaw);

        if (abs_yaw < BH_TABLE_ANGLE_QUARTER_TURN) {
            s16 min_pitch = (s16)(s32)(((f64)(f32)coss((u16)cur_yaw) / BH_TABLE_TRIG_SCALE) * BH_TABLE_ERA4_PITCH_SCALE);

            if (target_pitch < min_pitch) {
                target_pitch = min_pitch;
            }
        }
    }

    {
        s16 pitch_delta = AlienHarvesters_080(gArenaWork_0638, target_pitch);
        s16 abs_pitch_delta = (pitch_delta < 0) ? (s16)(-pitch_delta) : pitch_delta;

        if (abs_pitch_delta < BH_TABLE_PITCH_SLEW_STEP) {
            gArenaWork_0638 = target_pitch;
        } else {
            s32 step = (pitch_delta < 0) ? BH_TABLE_PITCH_SLEW_STEP : -BH_TABLE_PITCH_SLEW_STEP;
            gArenaWork_0638 = (s16)(gArenaWork_0638 + step);
        }
    }

    if (vtype->yaw_limit < 0) {
        stats->aim_yaw = (s16)(stats->aim_yaw + BH_TABLE_ANGLE_HALF_TURN);
    }

    if (((player->flags_20 & BH_TABLE_ACTOR_FLAG_GROUNDED) != 0U) &&
        ((vtype->flags_4C & BH_TABLE_VTYPE_FLAG_LOCK_PITCH) != 0U)) {
        gArenaWork_0638 = (s16)(-player->pitch_0A);
    }

    gArenaWork_0732 = BH_TABLE_AIM_WORK_TAG;

    {
        u16 world_yaw = (u16)(player->aim_yaw_06 - stats->aim_yaw);
        f64 pitch_cos = (f64)(f32)coss((u16)gArenaWork_0638) / BH_TABLE_TRIG_SCALE;
        s16 yaw_cos = coss(world_yaw);
        s16 yaw_sin;

        end_x = (s32)((pitch_cos * ((f64)(f32)yaw_cos / BH_TABLE_TRIG_SCALE) * BH_TABLE_RAY_RANGE) + (f64)muzzle_x);
        end_y = (s32)((((f64)(f32)sins((u16)gArenaWork_0638) / BH_TABLE_TRIG_SCALE) * BH_TABLE_RAY_RANGE) + (f64)muzzle_y);
        yaw_sin = sins(world_yaw);
        end_z = (s32)((pitch_cos * ((f64)(f32)yaw_sin / BH_TABLE_TRIG_SCALE) * BH_TABLE_RAY_RANGE) + (f64)muzzle_z);
    }

    bound_val = gArenaWork_0128 << BH_TABLE_BOUNDS_SHIFT;
    if (end_x < bound_val) {
        BhTable_ClipRayCoord(bound_val, muzzle_x, &end_x, muzzle_y, &end_y, muzzle_z, &end_z);
    }
    bound_val = gArenaWork_0129 << BH_TABLE_BOUNDS_SHIFT;
    if (end_z < bound_val) {
        BhTable_ClipRayCoord(bound_val, muzzle_z, &end_z, muzzle_x, &end_x, muzzle_y, &end_y);
    }
    bound_val = gArenaWork_0126 << BH_TABLE_BOUNDS_SHIFT;
    if (end_x > bound_val) {
        BhTable_ClipRayCoord(bound_val, muzzle_x, &end_x, muzzle_y, &end_y, muzzle_z, &end_z);
    }
    bound_val = gArenaWork_0127 << BH_TABLE_BOUNDS_SHIFT;
    if (end_z > bound_val) {
        BhTable_ClipRayCoord(bound_val, muzzle_z, &end_z, muzzle_x, &end_x, muzzle_y, &end_y);
    }

    aim_pos->x = (s16)end_x;
    aim_pos->y = (s16)end_y;
    aim_pos->z = (s16)end_z;

    weapon_slot = (gBhState_0394 == BH_TABLE_WEAPON_MODE_ALT) ? vtype->weapon_slot_alt : vtype->weapon_slot_primary;
    weapon = &weapons[weapon_slot];
    saved_range = weapon->range_00;
    if (saved_range > BH_TABLE_MAX_WEAPON_RANGE) {
        weapon->range_00 = (u16)BH_TABLE_MAX_WEAPON_RANGE;
    }

    gArenaWork_0564 = 1;
    alt_mode = (gBhState_0394 == BH_TABLE_WEAPON_MODE_ALT) ? 1 : 0;
    target_ptr = (gArenaWork_0548 != 0U) ? BhTable_AddrToPtr(gArenaWork_0548) : BhTable_AddrToPtr(gArenaWork_0550);

    BhTable_FireWeaponRay(player_words, alt_mode, BhTable_AddrToPtr(gArenaWork_0550), target_ptr);

    gArenaWork_0567 = hit_result->hit_status;
    weapon->range_00 = saved_range;
    crosshair_pos->x = hit_result->hit_x;
    crosshair_pos->y = hit_result->hit_y;
    crosshair_pos->z = hit_result->hit_z;
    gArenaWork_0564 = 0;

    if ((vtype->flags_4C & BH_TABLE_VTYPE_FLAG_FLIP_ANIM) != 0U) {
        if (gBhState_0394 == BH_TABLE_WEAPON_MODE_ALT) {
            vtype->anim_2C = saved_anim;
            return;
        }
        vtype->anim_20 = saved_anim;
    }
}

s32 AlienHarvesters_117(s32 unused_arg0, s16 *unused_arg1) {
    void *indices_raw = &gArenaWork_0535;
    const u8 *active_indices = indices_raw;
    void *vehicles_raw = &gBhState_0011;
    BhTableVehicleSlot *vehicles = vehicles_raw;
    void *player_raw = BhTable_AddrToPtr(gBhState_0019);
    const BhTableActorPosWork *player = player_raw;
    void *anchor_raw = BhTable_AddrToPtr(gBhState_0486);
    const BhTablePos3s *anchor_pos = anchor_raw;
    void *particles_raw = &gArenaWork_0650;
    BhTableParticle *particles = particles_raw;
    void *tether_vel_raw = &gArenaWork_0558;
    BhTableVec3f *tether_vel = tether_vel_raw;
    s32 best_dist_sq = BH_TABLE_ARENA_MASK_HIGH_BIT;
    s16 idx;

    (void)unused_arg0;
    (void)unused_arg1;

    if ((gArenaWork_0031 & BH_TABLE_ARENA_FLAG_TETHER_ACTIVE) != 0) {
        return 0;
    }

    for (idx = (s16)(gArenaWork_0543 - 1); idx >= 0; idx--) {
        BhTableVehicleSlot *vehicle = &vehicles[active_indices[idx]];

        if ((vehicle->type_id != BH_TABLE_VTYPE_HARVESTER_NPC) && ((const void *)vehicle != (const void *)player)) {
            s32 dx = (player->pos_x - vehicle->pos_x) >> BH_TABLE_TETHER_DIST_SHIFT;
            s32 dy = (player->pos_y - vehicle->pos_y) >> BH_TABLE_TETHER_DIST_SHIFT;
            s32 dz = (player->pos_z - vehicle->pos_z) >> BH_TABLE_TETHER_DIST_SHIFT;
            s32 dist_sq = (dx * dx) + (dy * dy) + (dz * dz);

            if (dist_sq < best_dist_sq) {
                best_dist_sq = dist_sq;
                gArenaWork_0540 = BhTable_PtrToAddr(vehicle);
            }
        }
    }

    if (best_dist_sq >= BH_TABLE_TETHER_DIST_LIMIT) {
        if ((u32)(gBhState_0017 - gGameData_0274) >= BH_TABLE_TETHER_WARN_COOLDOWN) {
            Comms_Routine_041(BH_TABLE_PROMPT_TETHER_LOST);
            gGameData_0274 = gBhState_0017;
        }
        gArenaWork_0540 = 0U;
        return 0;
    }

    for (idx = BH_TABLE_PARTICLE_COUNT - 1; idx >= 0; idx--) {
        particles[idx].pos_x = (f32)anchor_pos->x;
        particles[idx].pos_y = (f32)anchor_pos->y;
        particles[idx].pos_z = (f32)anchor_pos->z;
        particles[idx].vel_x = 0.0f;
        particles[idx].vel_y = 0.0f;
        particles[idx].vel_z = 0.0f;
    }

    Comms_Routine_041(BH_TABLE_PROMPT_TETHER_LOCK);
    tether_vel->x = 0.0f;
    tether_vel->y = 0.0f;
    tether_vel->z = 0.0f;
    gBhConstFlt_0121 = BH_TABLE_TETHER_DEFAULT_DIST;
    gArenaWork_0031 = (gArenaWork_0031 | BH_TABLE_ARENA_FLAG_TETHER_ACTIVE) & BH_TABLE_ARENA_MASK_HIGH_BIT;
    return 1;
}

void AlienHarvesters_118(
    s16 tip_x,
    s16 tip_y,
    s16 tip_z,
    s32 base_x,
    s16 base_y,
    s16 base_z,
    s16 red,
    s16 green,
    s16 blue,
    s16 alpha
) {
    void *vtx_raw = BhTable_AddrToPtr(gBhState_0040);
    BhTableVtx *vtx = vtx_raw;
    u32 vtx_phys;

    gBhState_0040 += (u32)(3 * sizeof(BhTableVtx));

    vtx[0].x = tip_x;
    vtx[0].y = tip_y;
    vtx[0].z = tip_z;

    vtx[1].x = (s16)(base_x - BH_TABLE_BEAM_HALF_WIDTH);
    vtx[1].y = base_y;
    vtx[1].z = base_z;

    vtx[2].x = (s16)(base_x + BH_TABLE_BEAM_HALF_WIDTH);
    vtx[2].y = base_y;
    vtx[2].z = base_z;

    vtx[0].r = (u8)red;
    vtx[1].r = (u8)red;
    vtx[2].r = (u8)red;
    vtx[0].g = (u8)green;
    vtx[1].g = (u8)green;
    vtx[2].g = (u8)green;
    vtx[0].b = (u8)blue;
    vtx[1].b = (u8)blue;
    vtx[2].b = (u8)blue;
    vtx[0].a = (u8)alpha;
    vtx[1].a = (u8)alpha;
    vtx[2].a = (u8)alpha;

    vtx_phys = (gBhState_0040 - (u32)(3 * sizeof(BhTableVtx))) & BH_TABLE_PHYS_ADDR_MASK;
    BhTable_EmitMainGfxCmd(BH_TABLE_G_VTX_TRI_W0, vtx_phys);
    BhTable_EmitMainGfxCmd(BH_TABLE_G_TRI1_W0, BH_TABLE_G_TRI1_012_W1);
}

void AlienHarvesters_119(void) {
    void *particles_raw = &gArenaWork_0650;
    const BhTableParticle *particles = particles_raw;
    u32 vtx_start = gBhState_0040;
    s32 i;

    for (i = BH_TABLE_PARTICLE_COUNT - 1; i >= 0; i--) {
        void *vtx_raw = BhTable_AddrToPtr(gBhState_0040);
        BhTableVtx *vtx = vtx_raw;

        vtx->x = (s16)(s32)particles[i].pos_x;
        vtx->y = (s16)(s32)particles[i].pos_y;
        vtx->z = (s16)(s32)particles[i].pos_z;
        vtx->flag = 0U;
        vtx->s = 0;
        vtx->t = 0;
        vtx->r = BH_TABLE_TETHER_RGBA_R;
        vtx->g = BH_TABLE_TETHER_RGBA_G;
        vtx->b = BH_TABLE_TETHER_RGBA_B;
        vtx->a = BH_TABLE_TETHER_RGBA_A;
        gBhState_0040 += (u32)sizeof(BhTableVtx);
    }

    BhTable_EmitAltGfxCmd(BH_TABLE_G_RDPPIPESYNC_W0, 0U);
    BhTable_EmitAltGfxCmd(BH_TABLE_G_VTX_12_W0, vtx_start);
    for (i = 0; i < BH_TABLE_LINE_SEGMENT_COUNT; i++) {
        u32 v0 = (u32)(i * 2) << 16;
        u32 v1 = (u32)((i + 1) * 2) << 8;

        BhTable_EmitAltGfxCmd(BH_TABLE_G_LINE3D_W0, v0 | v1);
    }
    BhTable_EmitAltGfxCmd(BH_TABLE_G_RDPPIPESYNC_W0, 0U);
}

void AlienHarvesters_120(s8 tile_x, s8 tile_z, s16 *out_x, s16 *out_z) {
    void *grid_raw = BhTable_AddrToPtr((u32)gBhState_0018);
    const u16 *tile_grid = grid_raw;
    void *table_raw = &gGameData_0272;
    const BhTableTileCornerEntry *corner_table = table_raw;
    u16 tile = tile_grid[((s32)tile_z << BH_TABLE_TILE_GRID_COLS_SHIFT) + (s32)tile_x];
    u32 shape_idx = ((u32)tile >> BH_TABLE_TILE_SHAPE_SHIFT) & BH_TABLE_TILE_SHAPE_MASK;
    s32 collision_flags;

    if ((tile & BH_TABLE_TILE_ALT_BANK_BIT) != 0U) {
        shape_idx = (shape_idx + BH_TABLE_TILE_ALT_BANK_OFFSET) & BH_TABLE_TILE_INDEX_MASK;
    }

    *out_x = (s16)corner_table[shape_idx].coord_x;
    *out_z = (s16)corner_table[shape_idx].coord_z;

    collision_flags = TerrainCollision_117(tile_x, tile_z, BH_TABLE_TILE_DEFAULT_MASK);
    if ((s16)(((collision_flags & BH_TABLE_TILE_FLAG_FLIP_X) == 0) ^ ((tile_x & 1) == 0)) != 0) {
        *out_x = (s16)(BH_TABLE_TILE_CELL_SPAN - *out_x);
    }
    if ((s16)(((collision_flags & BH_TABLE_TILE_FLAG_FLIP_Z) == 0) ^ ((tile_z & 1) == 0)) != 0) {
        *out_z = (s16)(BH_TABLE_TILE_CELL_SPAN - *out_z);
    }
}
