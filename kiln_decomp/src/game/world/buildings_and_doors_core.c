/* Building collapse sequences, door/rig grid stepping, target acquisition, and player grab-struggle handling. */
#include "game_api.h"
#include "world/buildings_and_doors_core.h"

STATIC_ASSERT(sizeof(BhBuildingsActor) == 0x50, "BhBuildingsActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhBuildingsPartnerActor) == 0x50, "BhBuildingsPartnerActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhBuildingsPartNode) == 0x10, "BhBuildingsPartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhBuildingsArchetypeTail) == 0x68, "BhBuildingsArchetypeTail must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhBuildingsEraEntry) == 0x10, "BhBuildingsEraEntry must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhBuildingsEraTable) == 0x200, "BhBuildingsEraTable must be 0x200 bytes");

/* Converts a 32-bit guest virtual address into a host pointer without casts. */
static void *BhBuildings_AddrToPtr(u32 addr) {
    BhBuildingsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Walks the 12-node door/building part hierarchy and advances WorldGrid_075; bh_prototypes.h declares void for BuildingsAnd_002. */
static s8 BhBuildings_StepDoorGrid(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    const BhBuildingsActor *actors = actors_raw;
    void *parts_raw = &gArenaWork_0002;
    const BhBuildingsPartNode *parts = parts_raw;
    s16 joint_indices[BH_BUILDINGS_DOOR_NODE_COUNT];
    s8 root_child;
    const BhBuildingsPartNode *node_a;
    s8 node_a_sib;
    const BhBuildingsPartNode *node_b;
    s8 node_b_child;
    const BhBuildingsPartNode *node_c;
    s8 node_c_sib;
    s8 node_b_sib;
    s8 node_d_child;
    const BhBuildingsPartNode *node_e;
    s8 node_e_sib;

    root_child = parts[actors[actor_idx].root_part_idx].child_idx;
    node_a = &parts[root_child];
    node_a_sib = node_a->sibling_idx;
    node_b = &parts[node_a_sib];
    node_b_child = node_b->child_idx;
    node_c = &parts[node_b_child];
    node_c_sib = node_c->sibling_idx;
    node_b_sib = node_b->sibling_idx;
    node_d_child = parts[node_b_sib].child_idx;
    node_e = &parts[node_d_child];
    node_e_sib = node_e->sibling_idx;

    joint_indices[0] = (s16)root_child;
    joint_indices[1] = (s16)node_a->child_idx;
    joint_indices[2] = (s16)node_a_sib;
    joint_indices[3] = (s16)node_b_child;
    joint_indices[4] = (s16)node_c->child_idx;
    joint_indices[5] = (s16)node_c_sib;
    joint_indices[6] = (s16)parts[node_c_sib].child_idx;
    joint_indices[7] = (s16)node_b_sib;
    joint_indices[8] = (s16)node_d_child;
    joint_indices[9] = (s16)node_e->child_idx;
    joint_indices[10] = (s16)node_e_sib;
    joint_indices[11] = (s16)parts[node_e_sib].child_idx;

    return WorldGrid_075(actor_idx, (u8)BH_BUILDINGS_DOOR_NODE_COUNT, BH_BUILDINGS_DOOR_GRID_MODE, joint_indices, &gGameData_0060);
}

void BuildingsAnd_001(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhBuildingsActor *actors = actors_raw;
    BhBuildingsActor *actor = &actors[actor_idx];
    u16 yaw_u16;
    f64 base_x;
    f64 base_z;
    s16 cos_y;
    s16 sin_y;
    s32 height_pos;
    s32 height_neg;

    actor->flags |= BH_BUILDINGS_FLAG_PART_TILT_MODE;
    yaw_u16 = (u16)actor->yaw;
    actor->val_10 = BH_BUILDINGS_INIT_VAL_10;
    actor->flags &= ~BH_BUILDINGS_FLAG_CLEAR_00080000;

    base_x = (f64)actor->pos_x;
    base_z = (f64)actor->pos_z;

    cos_y = coss(yaw_u16);
    sin_y = sins(yaw_u16);
    height_pos = PlayerControl_012(
        (s16)(s32)((((f64)(f32)cos_y / BH_BUILDINGS_TRIG_SCALE) * BH_BUILDINGS_SLOPE_SAMPLE_DIST) + base_x),
        (s16)(s32)((((f64)(f32)sin_y / BH_BUILDINGS_TRIG_SCALE) * BH_BUILDINGS_SLOPE_SAMPLE_DIST) + base_z)
    ) >> BH_BUILDINGS_HEIGHT_SHIFT;

    cos_y = coss(yaw_u16);
    sin_y = sins(yaw_u16);
    height_neg = PlayerControl_012(
        (s16)(s32)(base_x - (((f64)(f32)cos_y / BH_BUILDINGS_TRIG_SCALE) * BH_BUILDINGS_SLOPE_SAMPLE_DIST)),
        (s16)(s32)(base_z - (((f64)(f32)sin_y / BH_BUILDINGS_TRIG_SCALE) * BH_BUILDINGS_SLOPE_SAMPLE_DIST))
    ) >> BH_BUILDINGS_HEIGHT_SHIFT;

    actor->slope_x_14 = Core_Routine_035(BH_BUILDINGS_SLOPE_BASELINE_DIST, (f32)(height_pos - height_neg));

    sin_y = sins(yaw_u16);
    cos_y = coss(yaw_u16);
    height_pos = PlayerControl_012(
        (s16)(s32)((((f64)(f32)sin_y / BH_BUILDINGS_TRIG_SCALE) * BH_BUILDINGS_SLOPE_SAMPLE_DIST) + base_x),
        (s16)(s32)((((f64)(f32)cos_y / BH_BUILDINGS_TRIG_SCALE) * BH_BUILDINGS_SLOPE_SAMPLE_DIST) + base_z)
    ) >> BH_BUILDINGS_HEIGHT_SHIFT;

    sin_y = sins(yaw_u16);
    cos_y = coss(yaw_u16);
    height_neg = PlayerControl_012(
        (s16)(s32)(base_x - (((f64)(f32)sin_y / BH_BUILDINGS_TRIG_SCALE) * BH_BUILDINGS_SLOPE_SAMPLE_DIST)),
        (s16)(s32)(base_z - (((f64)(f32)cos_y / BH_BUILDINGS_TRIG_SCALE) * BH_BUILDINGS_SLOPE_SAMPLE_DIST))
    ) >> BH_BUILDINGS_HEIGHT_SHIFT;

    actor->slope_z_16 = Core_Routine_035(BH_BUILDINGS_SLOPE_BASELINE_DIST, (f32)(height_pos - height_neg));
    actor->val_12 = BH_BUILDINGS_INIT_VAL_12;
    actor->rand_phase_26 = (s8)(Core_Routine_037() % BH_BUILDINGS_PHASE_MOD);
    actor->init_fx_pending_3C = 1;

    if (gBhState_0004 != BH_BUILDINGS_ERA_GREECE) {
        actor->state_timer = BH_BUILDINGS_TIMER_DEFAULT;
        actor->flags |= BH_BUILDINGS_FLAG_BUSY_OR_STEP;
    } else {
        actor->state_timer = BH_BUILDINGS_TIMER_GREECE;
        actor->flags &= ~BH_BUILDINGS_FLAG_BUSY_OR_STEP;
    }
    actor->state_36 = 0U;
}

/* Matches void signature in bh_prototypes.h; internal callers use BhBuildings_StepDoorGrid for the s8 status. */
void BuildingsAnd_002(u8 actor_idx) {
    (void)BhBuildings_StepDoorGrid(actor_idx);
}

void BuildingsAnd_003(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhBuildingsActor *actors = actors_raw;
    void *parts_raw = &gArenaWork_0002;
    BhBuildingsPartNode *parts = parts_raw;
    void *types_raw = &gArenaWork_0011;
    const BhBuildingsArchetypeTail *types = types_raw;
    BhBuildingsActor *actor = &actors[actor_idx];
    u32 flags = actor->flags;

    if ((flags & BH_BUILDINGS_FLAG_ACTIVE_MASK) == 0U) {
        return;
    }

    if ((flags & BH_BUILDINGS_FLAG_INITIALIZED) == 0U) {
        BuildingsAnd_001(actor_idx);
        DestructiblesAnd_035(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            (u16)(types[actor->type_id].blast_radius_00 / 2),
            0U
        );
        return;
    }

    if ((flags & BH_BUILDINGS_FLAG_PART_TILT_MODE) != 0U) {
        BhBuildingsPartNode *root_part = &parts[actor->root_part_idx];

        root_part->pos_y = (s16)(root_part->pos_y + BH_BUILDINGS_PART_RISE_STEP);
        if (actor->state_timer >= BH_BUILDINGS_TILT_START_TIMER) {
            root_part->rot_z_0A = (u16)(root_part->rot_z_0A - ((s32)(actor->slope_x_14 + BH_BUILDINGS_TILT_QUARTER_TURN) / BH_BUILDINGS_TILT_STEP_DIV));
            root_part->rot_x_08 = (u16)(root_part->rot_x_08 - ((s32)actor->slope_z_16 / BH_BUILDINGS_TILT_STEP_DIV));
        }
    } else {
        if (gArenaWork_0009 < actor->pos_y) {
            CameraAnd_070(actor_idx, BH_BUILDINGS_CAM_SHAKE_KIND, BH_BUILDINGS_CAM_SHAKE_POWER);
        }

        if (((gBhState_0004 == BH_BUILDINGS_ERA_GREECE) && ((actor->state_timer & BH_BUILDINGS_GREECE_FX_MASK) == 0)) ||
            ((gBhState_0004 != BH_BUILDINGS_ERA_GREECE) && ((actor->state_timer % BH_BUILDINGS_DEFAULT_FX_MOD) == 0))) {
            s32 use_blast_fx = (Core_Routine_037() & BH_BUILDINGS_FX_BRANCH_MASK) == 0;
            u16 rand_x = (u16)Core_Routine_037();
            u16 rand_y = (u16)Core_Routine_037();
            s32 rand_z = Core_Routine_037();
            s16 fx_x = (s16)((actor->pos_x - ((s32)rand_x % BH_BUILDINGS_FX_RAND_XZ_MOD)) + BH_BUILDINGS_FX_RAND_XZ_BIAS);
            s16 fx_y = (s16)(((s32)rand_y % BH_BUILDINGS_FX_RAND_Y_MOD) + actor->pos_y);
            s16 fx_z = (s16)((actor->pos_z - (rand_z % BH_BUILDINGS_FX_RAND_XZ_MOD)) + BH_BUILDINGS_FX_RAND_XZ_BIAS);

            if (use_blast_fx) {
                DestructiblesAnd_035(fx_x, fx_y, fx_z, BH_BUILDINGS_FX_BLAST_RADIUS, 0U);
            } else {
                (void)DestructiblesAnd_034(fx_x, fx_y, fx_z, BH_BUILDINGS_FX_BLAST_RADIUS, 0U, &gGameData_0041);
            }
        }

        if ((actor->state_timer % BH_BUILDINGS_DEFAULT_FX_MOD) == 0) {
            if (gArenaWork_0009 < actor->pos_y) {
                (void)HudAnd_033(
                    actor->pos_x,
                    actor->pos_y,
                    actor->pos_z,
                    0,
                    1,
                    0,
                    BH_BUILDINGS_SPLASH_PARTICLE_SCALE,
                    BH_BUILDINGS_SPLASH_PARTICLE_TYPE,
                    BH_BUILDINGS_SPLASH_PARTICLE_ARG8,
                    BH_BUILDINGS_SPLASH_PARTICLE_ARG9,
                    0U,
                    0U,
                    0U,
                    BH_BUILDINGS_SPLASH_PARTICLE_ALPHA
                );
            }
        }

        if ((actor->flags & BH_BUILDINGS_FLAG_BUSY_OR_STEP) != 0U) {
            if (BhBuildings_StepDoorGrid(actor_idx) == 1) {
                actor->flags &= ~BH_BUILDINGS_FLAG_BUSY_OR_STEP;
            }
        } else {
            s8 sib_node = parts[parts[parts[actor->root_part_idx].child_idx].sibling_idx].sibling_idx;

            if (gBhState_0004 == BH_BUILDINGS_ERA_GREECE) {
                WorldGrid_077((s32)actor_idx, (s16)sib_node, BH_BUILDINGS_GRID_STEP_KIND, &gGameData_0061);
            } else {
                s8 target_node = parts[parts[parts[sib_node].child_idx].sibling_idx].child_idx;

                WorldGrid_077((s32)actor_idx, (s16)target_node, BH_BUILDINGS_GRID_STEP_KIND, &gGameData_0061);
            }
            WaveAnd_062(actor_idx, BH_BUILDINGS_WAVE_CMD_COLLAPSE);
        }

        if ((actor->init_fx_pending_3C != 0) && (gArenaWork_0009 < actor->pos_y)) {
            f32 dir_x = (f32)(actor->pos_x / BH_BUILDINGS_WORLD_POS_DIV) - gBhConstFlt_0062;
            f32 dir_y = 0.0f;
            f32 dir_z = (f32)(actor->pos_z / BH_BUILDINGS_WORLD_POS_DIV) - gBhConstFlt_0064;
            s16 spawn_x;
            s16 spawn_z;
            s16 spawn_y;

            guNormalize(&dir_x, &dir_y, &dir_z);
            dir_x *= BH_BUILDINGS_DEBRIS_OFFSET_DIST;
            dir_z *= BH_BUILDINGS_DEBRIS_OFFSET_DIST;
            spawn_x = (s16)((f32)actor->pos_x - dir_x);
            spawn_z = (s16)((f32)actor->pos_z - dir_z);
            spawn_y = (s16)((PlayerControl_012(spawn_x, spawn_z) >> BH_BUILDINGS_HEIGHT_SHIFT) + BH_BUILDINGS_DEBRIS_HEIGHT_ADD);

            DestructiblesAnd_028(
                spawn_x,
                spawn_y,
                spawn_z,
                BH_BUILDINGS_DEBRIS_LIFE,
                BH_BUILDINGS_DEBRIS_SPEED,
                0,
                BH_BUILDINGS_DEBRIS_SCALE,
                BH_BUILDINGS_DEBRIS_ALPHA,
                BH_BUILDINGS_DEBRIS_COLOR_R,
                BH_BUILDINGS_DEBRIS_COLOR_G,
                BH_BUILDINGS_DEBRIS_COLOR_B
            );
            WaveAnd_046(actor->pos_x, actor->pos_y, actor->pos_z, BH_BUILDINGS_WAVE_RIPPLE_SCALE);
            actor->init_fx_pending_3C = 0;
        }
    }

    if (actor->state_timer == 1) {
        DestructiblesAnd_035(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            (u16)types[actor->type_id].blast_radius_00,
            BH_BUILDINGS_FINAL_BLAST_TYPE
        );
        gBhConst_0196 = 0;
    }
}

/* Note: original binary passes an unused 5th stack arg to CameraAnd_076, omitted per bh_prototypes.h. */
void BuildingsAnd_004(s32 actor_idx) {
    CameraAnd_076((u8)(actor_idx & 0xFF), BH_BUILDINGS_PRESET1_TIMER, BH_BUILDINGS_PRESET1_HIT_KIND, BH_BUILDINGS_PRESET1_END_KIND);
}

void BuildingsAnd_005(s32 actor_idx) {
    CameraAnd_076((u8)(actor_idx & 0xFF), BH_BUILDINGS_PRESET2_TIMER, BH_BUILDINGS_PRESET2_HIT_KIND, BH_BUILDINGS_PRESET2_END_KIND);
}

void BuildingsAnd_006(s32 actor_idx) {
    CameraAnd_076((u8)(actor_idx & 0xFF), BH_BUILDINGS_PRESET3_TIMER, BH_BUILDINGS_PRESET3_HIT_KIND, BH_BUILDINGS_PRESET3_END_KIND);
}

void BuildingsAnd_007(s32 actor_idx) {
    CameraAnd_076((u8)(actor_idx & 0xFF), BH_BUILDINGS_PRESET4_TIMER, BH_BUILDINGS_PRESET4_HIT_KIND, BH_BUILDINGS_PRESET4_END_KIND);
}

void BuildingsAnd_008(s32 actor_idx) {
    void *actors_raw = &gBhState_0007;
    const BhBuildingsActor *actors = actors_raw;
    BhBuildingsActor *actors_mut = actors_raw;
    void *types_raw = &gArenaWork_0011;
    const BhBuildingsArchetypeTail *types = types_raw;
    const BhBuildingsActor *actor = &actors[actor_idx & 0xFF];
    BhBuildingsActor *partner = &actors_mut[actor->partner_idx];
    u32 partner_flags = partner->flags;

    if (((partner_flags & BH_BUILDINGS_FLAG_BUSY_OR_STEP) != 0U) &&
        ((actor->flags & BH_BUILDINGS_FLAG_LOCKED_MASK) != 0U)) {
        const char *name_str = BhBuildings_AddrToPtr(types[actor->type_id].name_ptr_0C);

        partner->flags = partner_flags & ~BH_BUILDINGS_FLAG_BUSY_OR_STEP;
        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
        osSyncPrintf("%s says I'm busy\n", name_str);
    }
}

s32 BuildingsAnd_009(s32 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhBuildingsActor *actors = actors_raw;
    BhBuildingsActor *actor = &actors[actor_idx & 0xFF];
    void *player_raw = BhBuildings_AddrToPtr(gBhState_0019);
    BhBuildingsPlayerSlot *player = player_raw;

    AlienHarvesters_112(&player->pos_x, (f32)actor->pos_x);
    AlienHarvesters_113(&player->pos_x, (f32)actor->pos_y + BH_BUILDINGS_GRAB_HEIGHT_OFFSET);
    AlienHarvesters_114(&player->pos_x, (f32)actor->pos_z);
    AlienHarvesters_111(&player->pos_x, 0.0f);

    if (((gArenaWork_0235 < 0) && (gBhState_0091 > 0)) ||
        ((gArenaWork_0235 > 0) && (gBhState_0091 < 0))) {
        gArenaWork_0234 += 1;
        if ((gBhConst_0001 & BH_BUILDINGS_FX_BRANCH_MASK) != 0) {
            u16 rand_x = (u16)Core_Routine_037();
            s32 rand_z = Core_Routine_037();

            (void)HudAnd_033(
                actor->pos_x,
                actor->pos_y,
                actor->pos_z,
                (s8)(((s32)rand_x % BH_BUILDINGS_GRAB_FX_RAND_MOD) - BH_BUILDINGS_GRAB_FX_RAND_BIAS),
                BH_BUILDINGS_GRAB_FX_VEL_Y,
                (s8)((rand_z % BH_BUILDINGS_GRAB_FX_RAND_MOD) - BH_BUILDINGS_GRAB_FX_RAND_BIAS),
                BH_BUILDINGS_GRAB_FX_SCALE,
                BH_BUILDINGS_GRAB_FX_TYPE,
                BH_BUILDINGS_GRAB_FX_COUNT,
                BH_BUILDINGS_GRAB_FX_ARG9,
                0U,
                BH_BUILDINGS_GRAB_FX_COLOR_G,
                BH_BUILDINGS_GRAB_FX_COLOR_B,
                BH_BUILDINGS_GRAB_FX_ALPHA
            );
        }
        if (gArenaWork_0234 >= BH_BUILDINGS_GRAB_WIGGLE_THRESHOLD) {
            CameraAnd_064(&actor->pos_x);
            return 1;
        }
        gArenaWork_0467 |= BH_BUILDINGS_GRAB_CONTROL_FLAG;
    } else {
        gArenaWork_0467 &= ~BH_BUILDINGS_GRAB_CONTROL_FLAG;
    }

    if ((gBhState_0017 & 1U) != 0U) {
        player->health = (s16)(player->health - 1);
        if (player->health <= 0) {
            Render_Routine_048(BH_BUILDINGS_DEATH_FADE_FRAMES, 0);
        }
    }

    if (gArenaWork_0235 != gBhState_0091) {
        actor->rot_step_0E = (s16)(actor->rot_step_0E + ((s32)gBhState_0091 * BH_BUILDINGS_GRAB_ROT_SHIFT_MULT));
    }
    gArenaWork_0235 = gBhState_0091;
    return 0;
}

void BuildingsAnd_010(s32 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhBuildingsActor *actors = actors_raw;
    BhBuildingsActor *actor = &actors[actor_idx & 0xFF];
    u32 updated_flags = (actor->flags & ~BH_BUILDINGS_FLAG_TARGET_ACQUIRED) | BH_BUILDINGS_FLAG_BUSY_OR_STEP | BH_BUILDINGS_FLAG_ACTIVE_STATE;

    actor->flags = updated_flags;
    actor->target_actor_38 = (s16)actor->partner_idx;
}

void BuildingsAnd_011(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhBuildingsActor *actors = actors_raw;
    void *types_raw = &gArenaWork_0011;
    const BhBuildingsArchetypeTail *types = types_raw;
    BhBuildingsActor *actor = &actors[actor_idx];
    BhBuildingsActor *partner = &actors[actor->partner_idx];

    actor->state_timer = (s16)(BH_BUILDINGS_BASE_COOLDOWN - (types[actor->type_id].scale_45 * BH_BUILDINGS_COOLDOWN_SCALE_MULT));
    partner->flags |= BH_BUILDINGS_FLAG_BUSY_OR_STEP;
    if (partner->state_timer < BH_BUILDINGS_MIN_PARTNER_TIMER) {
        partner->state_timer = BH_BUILDINGS_MIN_PARTNER_TIMER;
    }
    BuildingsAnd_010((s32)actor_idx);
}

void BuildingsAnd_012(s32 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhBuildingsActor *actors = actors_raw;
    void *types_raw = &gArenaWork_0011;
    const BhBuildingsArchetypeTail *types = types_raw;
    void *era_tables_raw = &gGameData_0359;
    const BhBuildingsEraTable *era_tables = era_tables_raw;
    BhBuildingsActor *actor = &actors[actor_idx];
    s16 found_actor;
    void *partner_raw;
    const BhBuildingsPartnerActor *partner;
    s8 era_slot;

    if ((actor->flags & BH_BUILDINGS_FLAG_DOOR_OPEN) != 0U) {
        return;
    }

    found_actor = WorldGrid_079(
        actor->pos_x,
        actor->pos_z,
        (s32)types[actor->type_id].scale_45 / BH_BUILDINGS_TARGET_RANGE_DIV
    );

    if ((found_actor == BH_BUILDINGS_TARGET_SPECIAL) ||
        ((found_actor != BH_BUILDINGS_TARGET_NONE) &&
         (((actors[found_actor].flags & BH_BUILDINGS_FLAG_PART_TILT_MODE) == 0U) ||
          ((actors[found_actor].flags & BH_BUILDINGS_FLAG_ACTIVE_MASK) == 0U)))) {
        actor->flags = (actor->flags | BH_BUILDINGS_FLAG_TARGET_ACQUIRED) & ~BH_BUILDINGS_FLAG_BUSY_OR_STEP;
        actor->target_actor_38 = found_actor;
        actor->state_48 = BH_BUILDINGS_STATE_48_ACTIVE;
        return;
    }

    partner_raw = &actors[actor->partner_idx];
    partner = partner_raw;
    if ((partner->flags & BH_BUILDINGS_FLAG_DOOR_OPEN) != 0U) {
        WorldGrid_062((u8)(actor_idx & 0xFF), partner->grid_arg_39);
        actor->state_48 = BH_BUILDINGS_STATE_48_ACTIVE;
        actor->slope_z_16 = (s16)(actor->slope_z_16 + BH_BUILDINGS_SLOPE_Z_STEP);
        actor->flags &= ~(BH_BUILDINGS_FLAG_BUSY_OR_STEP | BH_BUILDINGS_FLAG_TARGET_ACQUIRED);
        return;
    }

    era_slot = actor->era_slot_3D;
    if ((era_slot == BH_BUILDINGS_ERA_SLOT_NONE) ||
        (era_tables[gBhState_0004].entries[era_slot].active_flag == 0)) {
        BuildingsAnd_010(actor_idx & 0xFF);
    }
}
