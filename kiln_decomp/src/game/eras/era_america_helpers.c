/* America era mission hooks, bridge collapse cutscene sequence, room swap guard, and enemy/unit AI tick helpers. */
#include "game_api.h"
#include "eras/era_america_helpers.h"

STATIC_ASSERT(sizeof(EraAmericaHelpersBhAmericaActor) == 0x50, "BhAmericaActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(EraAmericaHelpersBhAmericaActorTypeInfo) == 0x68, "BhAmericaActorTypeInfo must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhAmericaWaypointNode) == 0x10, "BhAmericaWaypointNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhAmericaSequenceState) == 0x04, "BhAmericaSequenceState must be 4 bytes");
STATIC_ASSERT(sizeof(BhAmericaPortalEntry) == 0x0A, "BhAmericaPortalEntry must be 0x0A bytes");
STATIC_ASSERT(sizeof(BhAmericaEraPortals) == 0x50, "BhAmericaEraPortals must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhAmericaPortalTable) == 0x190, "BhAmericaPortalTable must be 0x190 bytes");

/* Converts a 32-bit guest pointer integer into a generic pointer without pointer casts. */
static void *BhAmerica_AddrToPtr(u32 addr) {
    BhAmericaAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a void(void) callback into a 32-bit integer handle for overlay hook APIs. */
static uintptr_t BhAmerica_HookAddr(void (*fn)(void)) {
    BhAmericaAddrConv conv = { 0 };

    conv.fn = fn;
    return conv.addr;
}

/* Adjusts the low 6-bit terrain tile index for a map cell relative to the centered tile grid. */
static void BhAmerica_AdjustTileIndex(u16 *tile_grid, s32 tile_row, s32 tile_col, s32 delta) {
    s32 cell_index = (tile_row * BH_AMERICA_TILE_GRID_STRIDE) + tile_col;
    u16 tile = tile_grid[cell_index];

    tile_grid[cell_index] = (u16)((tile & ~BH_AMERICA_TILE_INDEX_MASK) |
                                  ((tile - (u16)delta) & BH_AMERICA_TILE_INDEX_MASK));
}

/* Advances a fade-ramp phase in America_Task_019 and transitions when complete. */
static void BhAmerica_StepFadePhase(BhAmericaSequenceState *seq) {
    s16 tick = seq->timer;

    if (tick >= BH_AMERICA_SEQ_FADE_FULL_TICKS) {
        gGameData_0005 = BH_AMERICA_SEQ_FADE_OPAQUE;
    } else {
        gGameData_0005 = (s8)(tick * BH_AMERICA_SEQ_FADE_SCALE);
    }

    seq->timer = (s16)(tick + 1);
    if (tick >= BH_AMERICA_SEQ_FADE_DONE_TICKS) {
        seq->timer = 0;
        seq->phase = (s16)(seq->phase + 1);
    }
}

/* If the tracked America actor is still type 0x12, focuses camera tracking on it. */
static void BhAmerica_FocusTrackedActor(void) {
    void *actors_raw = &gBhState_0007;
    const EraAmericaHelpersBhAmericaActor *actors = actors_raw;

    if ((gAmericaData_0036 != BH_AMERICA_SLOT_NONE) &&
        (actors[gAmericaData_0036].type_id == BH_AMERICA_ACTOR_TYPE_12)) {
        CameraAnd_054(gAmericaData_0036);
    }
}

void America_Task_012(void) {
    s16 countdown = (s16)(BH_AMERICA_COUNTDOWN_BASE - gBhState_0010);

    SceneAnd_014((u16)countdown);
    if (countdown == -1) {
        World_Routine_002((s32)BhAmerica_HookAddr(America_Task_012));
    }
}

void America_Task_013(void) {
    void *actors_raw = &gBhState_0007;
    EraAmericaHelpersBhAmericaActor *actors = actors_raw;
    u8 slot = WorldGrid_016(BH_AMERICA_WAVE_ID_12);

    gAmericaData_0036 = slot;
    if (slot != BH_AMERICA_SLOT_NONE) {
        EraAmericaHelpersBhAmericaActor *actor = &actors[slot];

        gArenaWork_0006 = BH_AMERICA_ARENA_WORK_06_INIT;
        gArenaWork_0016 = BH_AMERICA_ARENA_WORK_16_INIT;
        actor->pos_x = BH_AMERICA_SPAWN_X;
        actor->pos_z = BH_AMERICA_SPAWN_Z;
        actor->pos_y = 0;
        actor->count_24 = BH_AMERICA_SPAWN_COUNT_4;
    }
}

void America_Task_014(void) {
    America_Task_013();
    /* bh_prototypes.h declares u8 for the 32-bit callback address passed in $a0. */
    World_RegisterOverlayHook((u8)BhAmerica_HookAddr(America_Task_012));
}

void America_Task_015(void) {
    void *actors_raw = &gBhState_0007;
    EraAmericaHelpersBhAmericaActor *actors = actors_raw;
    s16 idx;

    for (idx = 0; idx < BH_AMERICA_ACTOR_SLOT_COUNT; idx++) {
        EraAmericaHelpersBhAmericaActor *actor = &actors[idx];

        if (actor->type_id == BH_AMERICA_ACTOR_TYPE_24) {
            actor->timer_2C = BH_AMERICA_TASK15_TIMER;
            actor->flags |= BH_AMERICA_TASK15_FLAGS;
        }
    }

    World_Routine_002((s32)BhAmerica_HookAddr(America_Task_012));
    BhAmerica_FocusTrackedActor();
}

void America_Task_016(void) {
    World_Routine_007(BH_AMERICA_TASK16_WORLD_PARAM);
    PlayerControl_041();
    World_Routine_002((s32)BhAmerica_HookAddr(America_Task_012));
    BhAmerica_FocusTrackedActor();
}

void America_Task_017(void) {
    void *bld_raw = &gBhState_0015;
    BhAmericaBuildingRoomView *bld_view = bld_raw;

    if (bld_view->room_state == BH_AMERICA_ROOM_STATE_READY) {
        bld_view->room_state = BH_AMERICA_ROOM_STATE_SWAPPED;
        return;
    }
    osSyncPrintf("Error - problem attempting to swap rooms\n");
}

void America_Task_018(void) {
    void *grid_raw = BhAmerica_AddrToPtr((u32)gBhState_0018);
    u16 *tile_grid = grid_raw;

    BhAmerica_AdjustTileIndex(tile_grid, BH_AMERICA_BRIDGE_TILE_ROW_S, BH_AMERICA_BRIDGE_TILE_COL,
                              BH_AMERICA_BRIDGE_STEP_FULL);
    BhAmerica_AdjustTileIndex(tile_grid, BH_AMERICA_BRIDGE_TILE_ROW_N, BH_AMERICA_BRIDGE_TILE_COL,
                              BH_AMERICA_BRIDGE_STEP_FULL);
}

s32 America_Task_019(void) {
    void *seq_raw = &gArenaWork_0007;
    BhAmericaSequenceState *seq = seq_raw;
    void *portals_raw = &gBhConst_0002;
    BhAmericaPortalTable *portal_table = portals_raw;
    void *actors_raw = &gBhState_0007;
    EraAmericaHelpersBhAmericaActor *actors = actors_raw;
    void *grid_raw = BhAmerica_AddrToPtr((u32)gBhState_0018);
    u16 *tile_grid = grid_raw;
    s16 tick;

    switch (seq->phase) {
    case BH_AMERICA_SEQ_PHASE_MUSIC_WAIT:
        if (seq->timer == 0) {
            Audio_SetMusicTrack(BH_AMERICA_SEQ_MUSIC_TRACK);
        }
        World_ClearBitmaskPair(0, BH_AMERICA_SEQ_WORLD_FLAG);
        tick = seq->timer;
        seq->timer = (s16)(tick + 1);
        if (tick >= BH_AMERICA_SEQ_WAIT_41) {
            seq->timer = 0;
            seq->phase = (s16)(seq->phase + 1);
        }
        break;

    case BH_AMERICA_SEQ_PHASE_FADE_1:
    case BH_AMERICA_SEQ_PHASE_FADE_3:
    case BH_AMERICA_SEQ_PHASE_FADE_4:
    case BH_AMERICA_SEQ_PHASE_FADE_5:
        BhAmerica_StepFadePhase(seq);
        break;

    case BH_AMERICA_SEQ_PHASE_BRIDGE_COLLAPSE:
        tick = seq->timer;
        if (tick == BH_AMERICA_SEQ_BLAST_1_TICK) {
            s32 ground_y = PlayerControl_012(BH_AMERICA_SEQ_BLAST_X, BH_AMERICA_SEQ_BLAST_Z);

            DestructiblesAnd_034(BH_AMERICA_SEQ_BLAST_X,
                                 (s16)((ground_y >> BH_AMERICA_TILE_TO_WORLD_SHIFT) - BH_AMERICA_SEQ_BLAST_1_Y_OFF),
                                 BH_AMERICA_SEQ_BLAST_Z, BH_AMERICA_SEQ_BLAST_RADIUS, 0U, NULL);
            tick = seq->timer;
        }
        if (tick == BH_AMERICA_SEQ_TILE_1_TICK) {
            BhAmerica_AdjustTileIndex(tile_grid, BH_AMERICA_BRIDGE_TILE_ROW_S, BH_AMERICA_BRIDGE_TILE_COL,
                                      BH_AMERICA_BRIDGE_STEP_NINE);
            BhAmerica_AdjustTileIndex(tile_grid, BH_AMERICA_BRIDGE_TILE_ROW_N, BH_AMERICA_BRIDGE_TILE_COL,
                                      BH_AMERICA_BRIDGE_STEP_EIGHT);
            tick = seq->timer;
        }
        if (tick == BH_AMERICA_SEQ_BLAST_2_TICK) {
            s32 ground_y = PlayerControl_012(BH_AMERICA_SEQ_BLAST_X, BH_AMERICA_SEQ_BLAST_Z);

            DestructiblesAnd_034(BH_AMERICA_SEQ_BLAST_X,
                                 (s16)((ground_y >> BH_AMERICA_TILE_TO_WORLD_SHIFT) - BH_AMERICA_SEQ_BLAST_2_Y_OFF),
                                 BH_AMERICA_SEQ_BLAST_Z, BH_AMERICA_SEQ_BLAST_RADIUS, 0U, NULL);
            tick = seq->timer;
        }
        if (tick == BH_AMERICA_SEQ_TILE_2_TICK) {
            BhAmerica_AdjustTileIndex(tile_grid, BH_AMERICA_BRIDGE_TILE_ROW_S, BH_AMERICA_BRIDGE_TILE_COL,
                                      BH_AMERICA_BRIDGE_STEP_EIGHT);
            BhAmerica_AdjustTileIndex(tile_grid, BH_AMERICA_BRIDGE_TILE_ROW_N, BH_AMERICA_BRIDGE_TILE_COL,
                                      BH_AMERICA_BRIDGE_STEP_NINE);
            tick = seq->timer;
        }
        seq->timer = (s16)(tick + 1);
        if (tick >= BH_AMERICA_SEQ_BRIDGE_END_TICKS) {
            seq->timer = 0;
            seq->phase = (s16)(seq->phase + 1);
        }
        break;

    case BH_AMERICA_SEQ_PHASE_PORTAL_BURST:
        if (seq->timer == 0) {
            u8 slot = WorldGrid_016(BH_AMERICA_WAVE_ID_12);

            gAmericaData_0037 = (s32)slot;
            if (slot != BH_AMERICA_SLOT_NONE) {
                EraAmericaHelpersBhAmericaActor *actor = &actors[slot];
                u32 masked_flags = actor->flags & BH_AMERICA_FLAG_SPAWN_CLEAR;

                actor->flags = masked_flags;
                actor->pos_x = BH_AMERICA_SEQ_ACTOR_X;
                actor->pos_z = BH_AMERICA_SEQ_ACTOR_Z;
                actor->target_x = BH_AMERICA_SEQ_ACTOR_X;
                actor->target_z = BH_AMERICA_SEQ_ACTOR_TARGET_Z;
                actor->flags = masked_flags | BH_AMERICA_FLAG_SEQ_100;
                actor->count_24 = BH_AMERICA_SEQ_ACTOR_COUNT;
                actor->rot_0E = BH_AMERICA_SEQ_ACTOR_YAW;
                actor->rot_2A = BH_AMERICA_SEQ_ACTOR_YAW;
                gAmericaData_0037 = (s32)slot;
                WorldGrid_024(slot);
                gArenaWork_0008 = (s16)gAmericaData_0037;
            }
        }
        tick = seq->timer;
        if (tick == BH_AMERICA_SEQ_BURST_TICK) {
            BhAmericaPortalEntry *bridge_portal =
                &portal_table->eras[BH_AMERICA_ERA_AMERICA_IDX].entries[BH_AMERICA_PORTAL_BRIDGE_IDX];
            const BhAmericaPortalEntry *era_portal =
                &portal_table->eras[gBhState_0004 - 1].entries[BH_AMERICA_PORTAL_BRIDGE_IDX];
            s16 world_x = (s16)(((u32)(u8)era_portal->tile_x) << BH_AMERICA_TILE_TO_WORLD_SHIFT);
            s16 world_y = era_portal->pos_y;
            s16 world_z = (s16)(((u32)(u8)era_portal->tile_z) << BH_AMERICA_TILE_TO_WORLD_SHIFT);

            bridge_portal->anim_state = (s8)(bridge_portal->anim_state + 1);
            DestructiblesAnd_031(world_x, world_y, world_z, BH_AMERICA_SEQ_FX_ARG_100, BH_AMERICA_SEQ_FX_ARG_3);
            DestructiblesAnd_031(world_x, world_y, world_z, BH_AMERICA_SEQ_FX_ARG_50, BH_AMERICA_SEQ_FX_ARG_3);
            HudAnd_070(world_x, world_y, world_z, BH_AMERICA_SEQ_HUD_PARAM_500,
                       BH_AMERICA_SEQ_HUD_COLOR_R, BH_AMERICA_SEQ_HUD_COLOR_G, BH_AMERICA_SEQ_HUD_COLOR_B);
            tick = seq->timer;
        }
        seq->timer = (s16)(tick + 1);
        if (tick >= BH_AMERICA_SEQ_BURST_END_TICKS) {
            seq->timer = 0;
            seq->phase = (s16)(seq->phase + 1);
        }
        break;

    case BH_AMERICA_SEQ_PHASE_FADE_2:
        tick = seq->timer;
        if (tick >= BH_AMERICA_SEQ_FADE_FULL_TICKS) {
            gGameData_0005 = BH_AMERICA_SEQ_FADE_OPAQUE;
            WorldGrid_018((u8)gAmericaData_0037);
            tick = seq->timer;
        } else {
            gGameData_0005 = (s8)(tick * BH_AMERICA_SEQ_FADE_SCALE);
        }
        seq->timer = (s16)(tick + 1);
        if (tick >= BH_AMERICA_SEQ_FADE_DONE_TICKS) {
            seq->timer = 0;
            seq->phase = (s16)(seq->phase + 1);
        }
        break;

    case BH_AMERICA_SEQ_PHASE_POST_BURST_WAIT:
        portal_table->eras[BH_AMERICA_ERA_AMERICA_IDX].entries[BH_AMERICA_PORTAL_BRIDGE_IDX].anim_state = 0;
        tick = seq->timer;
        seq->timer = (s16)(tick + 1);
        if (tick >= BH_AMERICA_SEQ_WAIT_41) {
            seq->timer = 0;
            seq->phase = (s16)(seq->phase + 1);
        }
        break;

    case BH_AMERICA_SEQ_PHASE_END_HOLD:
        tick = seq->timer;
        seq->timer = (s16)(tick + 1);
        if (tick >= BH_AMERICA_SEQ_END_HOLD_TICKS) {
            seq->timer = 0;
            seq->phase = (s16)(seq->phase + 1);
        }
        break;

    case BH_AMERICA_SEQ_PHASE_COMPLETE:
        gGameData_0005 = BH_AMERICA_SEQ_FADE_OPAQUE;
        gArenaWork_0001 = 1;
        return 1;

    default:
        break;
    }

    return 0;
}

void America_Task_020(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    EraAmericaHelpersBhAmericaActor *actors = actors_raw;

    actors[actor_idx].flags &= ~BH_AMERICA_FLAG_ACTIVE_10;
    WaveAnd_062(actor_idx, BH_AMERICA_WAVE_PARAM_130);
    WorldGrid_057(actor_idx);
}

void America_Task_021(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    EraAmericaHelpersBhAmericaActor *actors = actors_raw;
    void *types_raw = &gArenaWork_0011;
    const EraAmericaHelpersBhAmericaActorTypeInfo *actor_types = types_raw;
    EraAmericaHelpersBhAmericaActor *actor = &actors[actor_idx];
    s32 move_range = BH_AMERICA_RANGE_DEFAULT;
    s16 ground_y = 0;
    u32 flags;

    WaveAnd_062(actor_idx, BH_AMERICA_WAVE_PARAM_130);
    if ((actor->flags & BH_AMERICA_FLAG_AIR_8000) != 0U) {
        WorldGrid_057(actor_idx);
    } else {
        WorldGrid_058(actor_idx);
        SceneAnd_056(actor_idx, BH_AMERICA_SCENE_PARAM_200, BH_AMERICA_SCENE_PARAM_3000);
    }

    flags = actor->flags;
    if (((flags & BH_AMERICA_FLAG_ACTIVE_10) == 0U) && ((flags & BH_AMERICA_FLAG_AIR_8000) == 0U)) {
        void *player_raw = BhAmerica_AddrToPtr(gBhState_0019);
        s16 *player_pos = player_raw;

        actor->flags = flags | BH_AMERICA_FLAG_ENGAGED_8000000;
        if (CameraAnd_012(&actor->pos_x, player_pos) < BH_AMERICA_ENGAGE_DIST_LIMIT) {
            actor->cooldown_3C = BH_AMERICA_COOLDOWN_INIT;
            actor->timer_1E = 0;
            actor->flags |= BH_AMERICA_FLAG_ALERT_2000 | BH_AMERICA_FLAG_ACTIVE_10;
        }
    } else if ((flags & BH_AMERICA_FLAG_ALERT_2000) != 0U) {
        if (CameraAnd_014(actor_idx, BH_AMERICA_CAM_TURN_LIMIT) != 0) {
            move_range = BH_AMERICA_RANGE_ALERT;
            CameraAnd_041(actor_idx, 0, 0, BH_AMERICA_CAM_ARG_2000);
        } else {
            actor->flags &= ~BH_AMERICA_FLAG_ALERT_2000;
        }
    }

    WeaponsAnd_001(actor->pos_x, actor->pos_z, &ground_y);
    if ((ground_y >= (actor->pos_y - actor_types[actor->type_id].radius)) ||
        (((actor->status_47 & BH_AMERICA_STATUS_GROUND_HIT) != 0U) &&
         ((actor->flags & BH_AMERICA_FLAG_FALL_1000) != 0U))) {
        WeaponsAnd_074(&actor->pos_x, 0, 0, 0, 0);
        actor->flags |= BH_AMERICA_FLAG_FALL_1000;
        CameraAnd_064(&actor->pos_x);
    } else {
        flags = actor->flags;
        if ((flags & BH_AMERICA_FLAG_AIR_8000) != 0U) {
            if ((flags & BH_AMERICA_FLAG_FALL_1000) == 0U) {
                if ((flags & BH_AMERICA_FLAG_PATH_800) != 0U) {
                    BuildingsAnd_026(actor_idx, BH_AMERICA_BLD_DIST_258);
                } else {
                    BuildingsAnd_028(actor_idx);
                }
                BuildingsAnd_060(actor_idx);
            }
        } else {
            s32 target_dist = BuildingsAnd_025(actor_idx, move_range, BH_AMERICA_BLD_STEP_10);

            if (move_range < target_dist) {
                BuildingsAnd_027(actor_idx, target_dist, BH_AMERICA_BLD_DIST_640);
            } else {
                BuildingsAnd_027(actor_idx, target_dist, BH_AMERICA_BLD_DIST_320);
            }
        }
    }

    if (actor->cooldown_3C != 0) {
        actor->cooldown_3C = (s8)(actor->cooldown_3C - 1);
    } else {
        actor->flags &= ~BH_AMERICA_FLAG_ACTIVE_10;
    }

    if (actor->timer_1E != 0) {
        actor->timer_1E = (s16)(actor->timer_1E - 1);
    }
}

void America_Task_022(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    EraAmericaHelpersBhAmericaActor *actors = actors_raw;
    void *types_raw = &gArenaWork_0011;
    const EraAmericaHelpersBhAmericaActorTypeInfo *actor_types = types_raw;
    void *nodes_raw = &gArenaWork_0002;
    const BhAmericaWaypointNode *nodes = nodes_raw;
    EraAmericaHelpersBhAmericaActor *actor = &actors[actor_idx];
    s16 next_node_idx;
    const BhAmericaWaypointNode *target_node;
    s16 vel_z;
    s16 vel_x;

    actor->status_47 &= (u8)~BH_AMERICA_STATUS_GROUND_HIT;
    actor->flags |= BH_AMERICA_FLAG_ATTACH_40000000;
    actor->timer_2C = BH_AMERICA_TIMER_HOLD_MAX;

    next_node_idx = (s16)nodes[actor->slot_0C].next_node;
    target_node = &nodes[next_node_idx];
    vel_z = (s16)(s32)(((f64)(f32)coss(actor->yaw) / BH_AMERICA_TRIG_SCALE) * BH_AMERICA_SPEED_SCALE);
    vel_x = (s16)(-(s16)(s32)(((f64)(f32)sins(actor->yaw) / BH_AMERICA_TRIG_SCALE) * BH_AMERICA_SPEED_SCALE));

    CameraAnd_066(actor_idx, next_node_idx, target_node->pos_x, target_node->pos_y, target_node->pos_z,
                  (s8)vel_x, BH_AMERICA_CAM_VEL_Y, (s8)vel_z);
    DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z,
                         (u16)actor_types[actor->type_id].radius, 0U);

    if (actor->parent_idx != BH_AMERICA_SLOT_NONE) {
        actors[actor->parent_idx].count_24 = (u8)(actors[actor->parent_idx].count_24 - 1U);
    }
}

void America_Task_023(s32 actor_idx_arg) {
    void *actors_raw = &gBhState_0007;
    EraAmericaHelpersBhAmericaActor *actors = actors_raw;
    void *types_raw = &gArenaWork_0011;
    const EraAmericaHelpersBhAmericaActorTypeInfo *actor_types = types_raw;
    u8 actor_idx = (u8)((u32)actor_idx_arg & BH_AMERICA_SLOT_NONE);
    EraAmericaHelpersBhAmericaActor *actor = &actors[actor_idx];
    u32 flags = actor->flags;
    u8 parent_idx = actor->parent_idx;

    actor->state_12 = 0;

    if ((flags & BH_AMERICA_FLAG_FALL_1000) != 0U) {
        if (((flags & BH_AMERICA_FLAG_DEAD_100000) == 0U) &&
            ((flags & BH_AMERICA_FLAG_COMBAT_600) != 0U)) {
            u16 double_radius = (u16)(((u32)(u16)actor_types[actor->type_id].radius * 2U) & 0xFFFFU);

            DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, double_radius, 0U);
            actor->state_12 = 0;
            WeaponsAnd_055(actor->pos_x, actor->pos_y, actor->pos_z, BH_AMERICA_WEAPONS_PARAM_300);
        }
    } else if ((flags & BH_AMERICA_FLAG_DEAD_100000) == 0U) {
        America_Task_022(actor_idx);
    } else {
        CameraAnd_080(actor_idx, BH_AMERICA_CAM80_PARAM_150, BH_AMERICA_CAM80_PARAM_4);
    }

    if (((actor->flags & BH_AMERICA_FLAG_DEAD_100000) == 0U) &&
        (parent_idx != BH_AMERICA_SLOT_NONE) &&
        (actors[parent_idx].type_id == BH_AMERICA_ACTOR_TYPE_1A)) {
        actors[parent_idx].count_24 = (u8)(actors[parent_idx].count_24 - 1U);
    }
}
