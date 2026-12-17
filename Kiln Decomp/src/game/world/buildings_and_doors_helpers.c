/* Harvester abduction capture, beam-up sequencing, actor movement ticks, and building/carrier lock helpers. */
#include "game_api.h"
#include "world/buildings_and_doors_helpers.h"

STATIC_ASSERT(sizeof(BhBldActorSlot) == 0x50, "BhBldActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhBldArchetypeTail) == 0x68, "BhBldArchetypeTail must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhBldBuildingFlags) == 0x18, "BhBldBuildingFlags must be 0x18 bytes");

static void *BhBld_AddrToPtr(uintptr_t addr) {
    BhBldPtrConv conv = { 0 };

    conv.addr = addr;
    return conv.ptr;
}

static BhBldActorSlot *BhBld_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

void BuildingsAnd_013(u8 actor_idx) {
    void *player_raw = BhBld_AddrToPtr(gBhState_0019);
    BhBldPlayerEntity *player = player_raw;
    BhBldActorSlot *actors = BhBld_GetActors();

    if (!(gBhState_0452 & BH_BLD_GLOBAL_FLAG_NO_ABDUCT) &&
        !(player->flags_20 & BH_BLD_FLAG_PLAYER_NO_GRAB) &&
        (player->type_id == BH_BLD_ACTOR_TYPE_PLAYER) &&
        (gArenaWork_0627 == 0)) {
        if (gBhState_0431 == BH_BLD_ABDUCT_ACTIVE) {
            BuildingsAnd_012((s32)actor_idx);
            return;
        }
        gBhState_0431 = BH_BLD_ABDUCT_ACTIVE;
        gBhState_0432 = (s32)actor_idx;
        gArenaWork_0234 = 0;
        player->flags_20 |= (u16)BH_BLD_FLAG_CARRIED;
        BuildingsAnd_010((s32)actor_idx);
        actors[actor_idx].move_speed_48 = BH_BLD_CAPTURE_SPEED_96;
        actors[actor_idx].flags |= BH_BLD_FLAG_ABDUCTING;
    }
}

void BuildingsAnd_014(u8 actor_idx) {
    BhBldActorSlot *actors = BhBld_GetActors();
    BhBldActorSlot *actor = &actors[actor_idx];
    void *arch_raw = &gArenaWork_0817;
    const BhBldArchetypeTail *archetypes = arch_raw;
    s16 target_idx = actor->target_slot;
    BhBldActorSlot *target;

    actor->cooldown_timer = (s16)(BH_BLD_BASE_COOLDOWN - ((s32)archetypes[actor->type_id].speed_factor * BH_BLD_SPEED_FACTOR_SCALE));
    if (target_idx == BH_BLD_TARGET_PLAYER) {
        BuildingsAnd_013(actor_idx);
        return;
    }

    target = &actors[target_idx];
    if (target->type_id == BH_BLD_ACTOR_TYPE_HUMAN) {
        if (!(target->flags & BH_BLD_FLAG_INACTIVE_40000000)) {
            u8 target_state = target->action_state;

            if ((target_state != BH_BLD_STATE_CAPTURED_3) &&
                (target_state != BH_BLD_STATE_CAPTURED_1D) &&
                (target_state != BH_BLD_STATE_CAPTURED_4)) {
                u32 is_destroyed = target->flags & BH_BLD_FLAG_DESTROYED;

                if ((is_destroyed == 0U) &&
                    ((s32)target_state >= BH_BLD_STATE_ACTIVE_MIN) &&
                    ((s32)target_state < BH_BLD_STATE_ACTIVE_MAX)) {
                    gBhState_0435 -= 1;
                }

                if (target_state == BH_BLD_STATE_IDLE_1) {
                    WaveAnd_062((u8)target_idx, BH_BLD_SFX_CAPTURE_194);
                    target->action_state = BH_BLD_STATE_CAPTURED_1D;
                } else if ((target_state == BH_BLD_STATE_SPEC_14) ||
                           (target_state == BH_BLD_STATE_SPEC_C) ||
                           (target_state == BH_BLD_STATE_SPEC_B)) {
                    if (is_destroyed == 0U) {
                        WaveAnd_062((u8)target_idx, BH_BLD_SFX_CAPTURE_274);
                    }
                    target->action_state = BH_BLD_STATE_CAPTURED_4;
                } else {
                    if (is_destroyed == 0U) {
                        WaveAnd_062((u8)target_idx, BH_BLD_SFX_CAPTURE_263);
                    }
                    target->action_state = BH_BLD_STATE_CAPTURED_3;
                }

                target->move_speed_48 = 0;
                target->flags &= ~BH_BLD_FLAG_BEAM_HOLD;
                target->linked_slot = actor_idx;
                actor->action_state = (u8)target_idx;
                BuildingsAnd_010((s32)actor_idx);
                actor->move_speed_48 = BH_BLD_CAPTURE_SPEED_96;
                actor->flags |= BH_BLD_FLAG_ABDUCTING;
            }
        }
    } else if ((target->type_id == BH_BLD_ACTOR_TYPE_HARVESTER) &&
               !(target->flags & BH_BLD_FLAG_HARVESTER_LOCK)) {
        actor->flags |= BH_BLD_FLAG_BEAM_HOLD;
        target->flags |= BH_BLD_FLAG_HARVESTER_BUSY;
        actor->move_speed_48 = 0;
        actor->cooldown_timer = 0;
        actors[target->linked_slot].child_slot_1E = actor_idx;
    }
}

s32 BuildingsAnd_015(u8 actor_idx) {
    BhBldActorSlot *actors = BhBld_GetActors();
    BhBldActorSlot *actor = &actors[actor_idx];
    u8 linked_idx = actor->linked_slot;

    if (linked_idx != BH_BLD_ACTOR_NONE) {
        BhBldActorSlot *linked = &actors[linked_idx];

        if (linked->flags & BH_BLD_FLAG_DEAD_OR_GONE) {
            if (actors[linked->linked_slot].flags & BH_BLD_FLAG_ABDUCTING) {
                CameraAnd_054(actor_idx);
            }
            actor->linked_slot = BH_BLD_ACTOR_NONE;
            return 1;
        }
    }
    return 0;
}

void BuildingsAnd_016(u8 actor_idx) {
    BhBldActorSlot *actors = BhBld_GetActors();
    BhBldActorSlot *actor = &actors[actor_idx];
    u8 linked_idx = actor->linked_slot;
    s32 out_x = 0;
    s32 out_y = 0;
    s32 out_z = 0;

    if (actor->move_speed_48 != 0) {
        WeaponsAnd_070(&actors[linked_idx].pos_x, 0, 0, BH_BLD_BEAM_Z_OFFSET, &out_x, &out_y, &out_z);
        actor->cooldown_timer = (s16)(actor->cooldown_timer - 1);
        if (actor->cooldown_timer == 0) {
            actor->cooldown_timer = (s16)(BH_BLD_BASE_COOLDOWN - ((s32)gArenaWork_0823 * BH_BLD_SPEED_FACTOR_SCALE));
            actor->flags &= ~BH_BLD_FLAG_BEAM_HOLD;
        }
    } else {
        BhBldActorSlot *carrier = &actors[linked_idx];

        WeaponsAnd_071(&carrier->pos_x, 0, &out_x, &out_y, &out_z);
        actor->cooldown_timer = (s16)(actor->cooldown_timer + 1);
        if ((gBhState_0431 != 0) && (gBhState_0432 == (s32)actor_idx)) {
            gArenaWork_0471 = (s16)(((BH_BLD_BEAM_FADE_DENOM - actor->cooldown_timer) << BH_BLD_BEAM_FADE_SHIFT) /
                                    BH_BLD_BEAM_FADE_DENOM);
        }

        if ((actor->cooldown_timer >= BH_BLD_BEAM_DURATION_FRAMES) ||
            !(actor->flags & BH_BLD_FLAG_ACTIVE_MASK)) {
            BhBldActorSlot *parent = &actors[carrier->linked_slot];

            carrier->step_count_26 = (u8)(carrier->step_count_26 + 1U);
            if (actor->flags & BH_BLD_FLAG_ABDUCTING) {
                u8 victim_idx = actor->action_state;
                BhBldActorSlot *victim = &actors[victim_idx];

                if ((gBhState_0431 != 0) && (gBhState_0432 == (s32)actor_idx)) {
                    gArenaWork_0471 = 0;
                    Render_Routine_048(BH_BLD_FADE_DURATION, 0);
                    gBhState_0432 = (s32)linked_idx;
                } else if (victim->flags & BH_BLD_FLAG_DESTROYED) {
                    carrier->flags &= ~BH_BLD_FLAG_HARVESTER_BUSY;
                    WorldGrid_018(victim_idx);
                    if ((s32)carrier->action_state >= (s32)gBhState_0423) {
                        parent->flags |= (BH_BLD_FLAG_HARVESTER_BUSY | BH_BLD_FLAG_ABDUCTING | BH_BLD_FLAG_BEAM_HOLD);
                        CameraAnd_054(linked_idx);
                        carrier->step_count_26 = BH_BLD_MAX_PHASE_COUNT;
                    }
                    if ((victim->action_state == BH_BLD_STATE_IDLE_1) ||
                        (victim->action_state == BH_BLD_STATE_CAPTURED_1D)) {
                        s16 rand_x = (s16)Core_Routine_037();
                        s16 rand_z = (s16)Core_Routine_037();
                        s32 rand_life = Core_Routine_037();

                        HudAnd_033(
                            victim->pos_x,
                            victim->pos_y,
                            victim->pos_z,
                            (s8)(((s32)(u16)rand_x % BH_BLD_SPARK_RAND_MOD) - BH_BLD_SPARK_RAND_BIAS),
                            BH_BLD_SPARK_VEL_Y,
                            (s8)(((s32)(u16)rand_z % BH_BLD_SPARK_RAND_MOD) - BH_BLD_SPARK_RAND_BIAS),
                            BH_BLD_SPARK_COUNT,
                            BH_BLD_SPARK_TYPE,
                            BH_BLD_SPARK_LIFE,
                            (u8)((rand_life % BH_BLD_SPARK_GRAVITY_MOD) + BH_BLD_SPARK_GRAVITY_BASE),
                            0,
                            BH_BLD_SPARK_COLOR_FF,
                            0,
                            BH_BLD_SPARK_COLOR_FF
                        );
                    } else {
                        DestructiblesAnd_047(victim->pos_x, victim->pos_y, victim->pos_z, BH_BLD_DEBRIS_RADIUS);
                    }
                } else {
                    parent->carrier_slot_1B = victim_idx;
                    carrier->state_36 = 0;
                    victim->linked_slot = linked_idx;
                    victim->cooldown_timer = BH_BLD_CARRY_TIMER_DEFAULT;
                    WaveAnd_062(linked_idx, BH_BLD_SFX_RELEASE_2);
                    if ((victim->action_state == BH_BLD_STATE_SPEC_14) ||
                        (victim->action_state == BH_BLD_STATE_CAPTURED_4)) {
                        WaveAnd_062(victim_idx, BH_BLD_SFX_CAPTURE_274);
                    } else {
                        WaveAnd_062(victim_idx, BH_BLD_SFX_CAPTURE_263);
                    }
                }

                carrier->timer_3A = 0;
                carrier->action_state = (u8)(carrier->action_state + 1U);
                if (!(victim->flags & BH_BLD_FLAG_DESTROYED)) {
                    if (victim->action_state == BH_BLD_STATE_CAPTURED_4) {
                        gBhState_0006 -= 1;
                    }
                    TerrainCollision_039();
                }
            } else {
                carrier->flags &= ~BH_BLD_FLAG_HARVESTER_BUSY;
            }

            parent->child_slot_1E = BH_BLD_ACTOR_NONE;
            parent->flags &= ~BH_BLD_FLAG_CARRIED;
            carrier->cooldown_timer = BH_BLD_POST_DROP_COOLDOWN;
            WorldGrid_018(actor_idx);
        }
    }

    actor->pos_x = (s16)out_x;
    actor->pos_z = (s16)out_z;
}

void BuildingsAnd_017(u8 actor_idx) {
    BhBldActorSlot *actors = BhBld_GetActors();
    BhBldActorSlot *actor = &actors[actor_idx];
    void *bld_raw = &gBhState_0016;
    const BhBldBuildingFlags *buildings = bld_raw;
    s32 step_ticks = BH_BLD_STEP_TICKS_NORMAL;
    u8 linked_idx;

    actor->speed_12 = actor->move_speed_48;
    if (!(actor->flags & BH_BLD_FLAG_ACTIVE_MASK)) {
        step_ticks = BH_BLD_STEP_TICKS_FAST;
    }

    linked_idx = actor->linked_slot;
    if ((linked_idx == BH_BLD_ACTOR_NONE) || (actors[linked_idx].flags & BH_BLD_FLAG_DEAD_OR_GONE)) {
        CameraAnd_064(&actor->pos_x);
    }

    if (actor->flags & BH_BLD_FLAG_BEAM_HOLD) {
        BuildingsAnd_016(actor_idx);
        return;
    }

    if (!(actor->flags & BH_BLD_FLAG_ALL_TRANSIT) && (actor->cooldown_timer != 0)) {
        actor->cooldown_timer = (s16)(actor->cooldown_timer - step_ticks);
        if (actor->cooldown_timer <= 0) {
            BuildingsAnd_011(actor_idx);
        }
    }

    if (actor->flags & BH_BLD_FLAG_CARRIED) {
        s32 target_x = 0;
        s32 target_y = 0;
        s32 target_z = 0;

        WeaponsAnd_071(&actors[actor->linked_slot].pos_x, 0, &target_x, &target_y, &target_z);
        actor->target_x_14 = (s16)target_x;
        actor->target_z_18 = (s16)target_z;
    }

    if (WorldGrid_059(actor_idx, step_ticks << BH_BLD_MOVE_DIST_SHIFT) != 0) {
        BuildingsAnd_014(actor_idx);
        if ((actor->flags & BH_BLD_FLAG_COLLISION_100) && !(actor->flags & BH_BLD_FLAG_CARRIED)) {
            s16 bld_idx = VehiclePhysics_174(
                (s8)(actor->pos_x >> BH_BLD_TILE_SHIFT_BITS),
                (s8)(actor->pos_z >> BH_BLD_TILE_SHIFT_BITS)
            );

            if ((bld_idx != (s16)BH_BLD_ACTOR_NONE) &&
                !(buildings[bld_idx].flags & BH_BLD_BUILDING_FLAG_OPEN)) {
                BuildingsAnd_011(actor_idx);
            }
        }
    }
}

void BuildingsAnd_018(u8 actor_idx) {
    BhBldActorSlot *actors = BhBld_GetActors();

    BuildingsAnd_017(actor_idx);
    if (((gBhState_0017 & BH_BLD_SLOT_MASK_1C) == ((u32)actor_idx & BH_BLD_SLOT_MASK_1C)) &&
        !(actors[actor_idx].flags & BH_BLD_FLAG_ABDUCTING)) {
        BuildingsAnd_012((s32)actor_idx);
    }
    WorldGrid_060(actor_idx, &actors[actor_idx].pitch_0E);
}

void BuildingsAnd_019(s32 actor_idx) {
    u8 idx = (u8)actor_idx;

    BuildingsAnd_017(idx);
    WaveAnd_062(idx, BH_BLD_SFX_ALERT_B);
    if ((gBhState_0432 != (s32)idx) || (BuildingsAnd_009((s32)idx) == 0)) {
        BhBldActorSlot *actors = BhBld_GetActors();
        BhBldActorSlot *actor = &actors[idx];

        if (!(actor->flags & BH_BLD_FLAG_INACTIVE_40000000)) {
            WorldGrid_060(idx, &actor->pitch_0E);
        }
        if (((gBhState_0017 & BH_BLD_SLOT_MASK_1F) == ((u32)idx & BH_BLD_SLOT_MASK_1F)) &&
            !(actor->flags & BH_BLD_FLAG_ABDUCTING)) {
            BuildingsAnd_012((s32)idx);
        }
    }
}

void BuildingsAnd_020(s32 actor_idx) {
    u8 idx = (u8)actor_idx;
    BhBldActorSlot *actors = BhBld_GetActors();
    BhBldActorSlot *actor = &actors[idx];

    if (!(actor->flags & BH_BLD_FLAG_INACTIVE_40000000)) {
        actor->speed_12 = BH_BLD_IDLE_SPEED_224;
        WorldGrid_060(idx, &actor->pitch_0E);
    }
    if (actor->aux_flags_47 & BH_BLD_AUX_FLAG_CAM_TRACK) {
        CameraAnd_064(&actor->pos_x);
    }
}

void BuildingsAnd_021(u8 actor_idx, s16 coord_a, s16 coord_b) {
    s16 coords[2];

    coords[0] = coord_a;
    coords[1] = coord_b;
    WorldGrid_075(actor_idx, BH_BLD_GRID_CMD_MODE, BH_BLD_GRID_CMD_COUNT, coords, &gGameData_0062);
}

s32 BuildingsAnd_022(u8 actor_idx, s32 flag_mask) {
    BhBldActorSlot *actors = BhBld_GetActors();
    BhBldActorSlot *actor = &actors[actor_idx];

    if (actors[actor->linked_slot].flags & (u32)flag_mask) {
        WorldGrid_070(actor_idx);
        actor->flags |= BH_BLD_FLAG_BLOCKED_MASK;
        actor->timer_3A = BH_BLD_LOCK_TIMER_TICKS;
        return 1;
    }

    if ((actor->timer_3A != 0) && (actor->flags & BH_BLD_FLAG_LOCKED_08000000)) {
        actor->timer_3A = (s16)(actor->timer_3A - 1);
        if (actor->timer_3A <= 0) {
            actor->flags &= ~BH_BLD_FLAG_BLOCKED_MASK;
        }
        return 1;
    }

    return 0;
}

s32 BuildingsAnd_023(s32 actor_idx) {
    u8 idx = (u8)actor_idx;
    BhBldActorSlot *actors = BhBld_GetActors();
    BhBldActorSlot *actor = &actors[idx];

    if (actor->flags & BH_BLD_FLAG_TRIGGER_80000000) {
        actor->flags |= BH_BLD_FLAG_BLOCKED_MASK;
        actor->timer_3A = BH_BLD_LOCK_TIMER_TICKS;
        return 1;
    }

    if (actor->timer_3A != 0) {
        actor->timer_3A = (s16)(actor->timer_3A - 1);
        if (actor->timer_3A <= 0) {
            actor->flags &= ~BH_BLD_FLAG_LOCKED_08000000;
        }
        return 1;
    }

    return 0;
}

s32 BuildingsAnd_024(u8 actor_idx) {
    BhBldActorSlot *actors = BhBld_GetActors();
    BhBldActorSlot *actor = &actors[actor_idx];
    u8 linked_idx = actor->linked_slot;

    if ((linked_idx == BH_BLD_ACTOR_NONE) ||
        (actors[linked_idx].type_id != BH_BLD_ACTOR_TYPE_HARVESTER) ||
        (BuildingsAnd_015(actor_idx) != 0)) {
        WorldGrid_070(actor_idx);
        actor->flags |= BH_BLD_FLAG_BLOCKED_MASK;
        return 1;
    }

    return 0;
}
