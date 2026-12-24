/* Greece era mission progression hooks, volcano eruption and boss/transport cutscenes, tread UV scrolling, and display list helpers. */
#include "game_api.h"
#include "eras/era_greece_helpers.h"

STATIC_ASSERT(sizeof(EraGreeceHelpersBhGreeceVehicleSlot) == 0x5C, "BhGreeceVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(EraGreeceHelpersBhGreeceBuildingSlot) == 0x18, "BhGreeceBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(EraGreeceHelpersBhGreeceActor) == 0x50, "BhGreeceActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhGreeceActorTickEntry) == 0x68, "BhGreeceActorTickEntry must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhGreeceSequenceState) == 4, "BhGreeceSequenceState must be 4 bytes");
STATIC_ASSERT(sizeof(BhGreeceVtx) == 0x10, "BhGreeceVtx must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhGreeceGfxCmd) == 8, "BhGreeceGfxCmd must be 8 bytes");

/* Converts a 32-bit guest virtual address into a generic host pointer without pointer casts. */
static void *Greece_AddrToPtr(u32 addr) {
    BhGreeceAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host/segment pointer into a 32-bit address value without pointer casts. */
static u32 Greece_PtrToSegAddr(const void *ptr) {
    BhGreeceAddrConv conv = { 0 };

    conv.cptr = ptr;
    return (u32)conv.addr;
}

/* Registers a per-frame overlay callback via World_RegisterOverlayHook. */
static void Greece_RegisterOverlayTask(BhGreeceVoidFn task_fn) {
    void *fn_raw = World_RegisterOverlayHook;
    BhGreeceRegisterHookFn register_fn = fn_raw;

    (void)register_fn(task_fn);
}

/* Unregisters a per-frame overlay callback via World_Routine_002. */
static void Greece_UnregisterOverlayTask(BhGreeceVoidFn task_fn) {
    void *fn_raw = World_Routine_002;
    BhGreeceUnregisterHookFn unregister_fn = fn_raw;

    (void)unregister_fn(task_fn);
}

/* Launches an era cutscene callback via AlienHarvesters_035 with its full 3-argument signature. */
static void Greece_StartCutscene(BhGreeceCutsceneFn callback, s16 mode, s32 flag) {
    void *fn_raw = AlienHarvesters_035;
    BhGreeceStartCutsceneFn start_fn = fn_raw;

    start_fn(callback, mode, flag);
}

/* Tests a world bitmask flag via BhWorld_TestBitmaskPair's real 2-argument signature. */
static s32 Greece_TestWorldFlag(s32 group_idx, s32 bit_idx) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhGreeceBitmaskTestFn test_fn = fn_raw;

    return test_fn(group_idx, bit_idx);
}

/* Updates grid tracking for the active cutscene actor via WorldGrid_056(u8). */
static void Greece_UpdateActorGrid(u8 grid_arg) {
    void *fn_raw = WorldGrid_056;
    BhGreeceActorGridFn update_fn = fn_raw;

    update_fn(grid_arg);
}

/* Spawns a beam/transport effect via WeaponsAnd_055's full 5-argument signature. */
static void Greece_SpawnBeamEffect(s16 pos_x, s16 pos_y, s16 pos_z, s32 param_a, s32 param_b) {
    void *fn_raw = WeaponsAnd_055;
    BhGreeceSpawnBeamFn beam_fn = fn_raw;

    beam_fn(pos_x, pos_y, pos_z, param_a, param_b);
}

/* Advances the active cutscene actor and runs its archetype tick callback from gArenaWork_0058. */
static void Greece_TickCutsceneActor(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    EraGreeceHelpersBhGreeceActor *actors = actors_raw;
    void *tick_raw = &gArenaWork_0058;
    const BhGreeceActorTickEntry *tick_table = tick_raw;
    EraGreeceHelpersBhGreeceActor *actor = &actors[actor_idx];
    BhGreeceAddrConv conv = { 0 };

    WorldGrid_053(actor_idx);
    Greece_UpdateActorGrid(gArenaWork_0050);
    actor->yaw = (u16)actor->rot_0E;
    conv.addr = (uintptr_t)tick_table[actor->type_id].tick_fn_addr;
    conv.actor_fn(actor_idx);
}

/* Advances a sequence timer and moves to the next phase once limit frames have elapsed. */
static void Greece_StepPhaseTimer(BhGreeceSequenceState *seq, s16 limit) {
    s16 tick = seq->timer;

    seq->timer = (s16)(tick + 1);
    if (tick >= limit) {
        seq->timer = 0;
        seq->phase = (s16)(seq->phase + 1);
    }
}

/* Adjusts the low 6-bit terrain tile index for a map grid cell. */
static void Greece_AdjustTileIndex(u16 *tile_grid, s32 tile_row, s32 tile_col, s32 delta) {
    s32 cell_index = (tile_row * BH_GREECE_TILE_GRID_STRIDE) + tile_col;
    u16 tile = tile_grid[cell_index];

    tile_grid[cell_index] = (u16)((tile & ~BH_GREECE_TILE_INDEX_MASK) |
                                  (((s32)tile + delta) & BH_GREECE_TILE_INDEX_MASK));
}

/* Spawns randomized eruption/spark particles around (gGreeceData_0022, gGreeceData_0023). */
static void Greece_SpawnEruptionParticles(s32 count, s32 pos_range, s32 pos_offset, s32 size_mod,
                                          s32 size_base, u8 red, u8 green, u8 blue, u8 alpha) {
    s32 i;

    for (i = 0; i < count; i++) {
        s32 rand_x = Core_Routine_037() & 0xFFFF;
        s32 rand_z = Core_Routine_037() & 0xFFFF;
        u16 size = (u16)((Core_Routine_037() % size_mod) + size_base);
        s16 world_x = (s16)(((rand_x % pos_range) + gGreeceData_0022) - pos_offset);
        s16 world_z = (s16)(((rand_z % pos_range) + gGreeceData_0023) - pos_offset);

        HudAnd_029(world_x, world_z, size, red, green, blue, alpha);
    }
}

/* Runs one sink-fall step for Greece_Task_019 phases 5 (fallthrough) and 6. */
static void Greece_StepSinkFall(BhGreeceSequenceState *seq) {
    s16 tick = seq->timer;

    gBhState_0050 = (s16)(gBhState_0050 - (tick * BH_GREECE_SINK_STEP_SCALE));
    seq->timer = (s16)(tick + 1);
    if (tick >= BH_GREECE_T19_FALL_TICKS) {
        seq->timer = 0;
        seq->phase = (s16)(seq->phase + 1);
    }
}

/* Scrolls and wraps texture S coordinates for a 12-vertex tank tread strip. */
static void Greece_UpdateTrackTexCoords(BhGreeceVtx *verts, f32 track_x, f32 track_z,
                                        f32 *prev_x, f32 *prev_z, u16 player_yaw) {
    f32 dx_prev = *prev_x - track_x;
    f32 dz_cur = track_z - *prev_z;
    f32 dist = sqrtf((dx_prev * dx_prev) + (dz_cur * dz_cur));
    u16 rel_angle = (u16)((u16)Core_Routine_035(track_x - *prev_x, track_z - *prev_z) - player_yaw);
    f32 cos_rel = (f32)coss(rel_angle);
    s32 tc_step;
    s32 wrap_base;
    s32 i;

    *prev_x = track_x;
    *prev_z = track_z;
    tc_step = (s32)((f32)((-((f64)cos_rel / BH_GREECE_TRIG_SCALE)) * (f64)(-dist)) * BH_GREECE_TREAD_UV_SCALE);
    for (i = BH_GREECE_TREAD_VTX_COUNT - 1; i >= 0; i--) {
        verts[i].tc_s = (s16)(verts[i].tc_s + tc_step);
    }
    wrap_base = (verts[1].tc_s >> BH_GREECE_TREAD_WRAP_SHIFT) << BH_GREECE_TREAD_WRAP_SHIFT;
    for (i = BH_GREECE_TREAD_VTX_COUNT - 1; i >= 0; i--) {
        verts[i].tc_s = (s16)(verts[i].tc_s - wrap_base);
    }
}

void Greece_Task_012(void) {
    void *veh_raw = &gBhState_0011;
    EraGreeceHelpersBhGreeceVehicleSlot *vehicles = veh_raw;
    EraGreeceHelpersBhGreeceVehicleSlot *tracked = &vehicles[BH_GREECE_TASK12_VEHICLE_IDX];

    if ((tracked->flags_20 & BH_GREECE_VEHICLE_ACTIVE_FLAG) == 0U) {
        Greece_UnregisterOverlayTask(Greece_Task_012);
    }
    if ((tracked->pos_x < BH_GREECE_BOUND_X_MAX) && (tracked->pos_z < BH_GREECE_BOUND_Z_MAX)) {
        tracked->flags_20 &= (u16)~BH_GREECE_VEHICLE_FLAG_0400;
        Greece_UnregisterOverlayTask(Greece_Task_012);
    }
    gGreeceData_0021 = (u16)(gGreeceData_0021 + 1U);
    if ((gGreeceData_0021 == BH_GREECE_TASK12_TIMEOUT) && (gBhState_0005 == BH_GREECE_OBJ_STAGE_15)) {
        World_Routine_006();
    }
}

void Greece_Task_013(void) {
    BuildingsAnd_058();
    gGreeceData_0021 = 0U;
    Greece_RegisterOverlayTask(Greece_Task_012);
}

void Greece_Task_014(void) {
    gArenaWork_0042 = (s16)(gArenaWork_0042 + 1);
    gBhState_0050 = (s16)(gBhState_0050 - (gArenaWork_0042 * BH_GREECE_SINK_STEP_SCALE));
    if (gArenaWork_0042 >= BH_GREECE_SINK_TICKS) {
        void *state44_raw = &gBhState_0044;
        s16 *state44_ptr = state44_raw;

        World_ClearBitmaskPair(0, BH_GREECE_WORLD_FLAG_29);
        World_SetBitmaskPair(0, BH_GREECE_WORLD_FLAG_2A);
        Greece_UnregisterOverlayTask(Greece_Task_014);
        World_Routine_007(BH_GREECE_SINK_OBJ_STAGE);
        WeaponsAnd_051(state44_ptr);
    }
}

void Greece_Task_015(void) {
    gArenaWork_0042 = 0;
    World_ClearBitmaskPair(0, BH_GREECE_WORLD_FLAG_2A);
    Greece_RegisterOverlayTask(Greece_Task_014);
}

void Greece_Task_016(void) {
    gArenaWork_0008 = (s16)BH_GREECE_SLOT_NONE;
    Greece_StartCutscene(Greece_Task_019, BH_GREECE_CUTSCENE_MODE_T19, 1);
    Audio_SetMusicTrack(BH_GREECE_MUSIC_TRACK_T16);
}

void Greece_Task_017(void) {
    gArenaWork_0008 = (s16)BH_GREECE_SLOT_NONE;
    Greece_StartCutscene(Greece_Task_020, BH_GREECE_CUTSCENE_MODE_T20, 1);
    Audio_SetMusicTrack(BH_GREECE_MUSIC_TRACK_T17);
}

s32 Greece_Task_018(void) {
    void *seq_raw = &gArenaWork_0007;
    BhGreeceSequenceState *seq = seq_raw;
    void *grid_raw = Greece_AddrToPtr((u32)gBhState_0018);
    u16 *tile_grid = grid_raw;
    void *bld_raw = &gBhState_0015;
    EraGreeceHelpersBhGreeceBuildingSlot *buildings = bld_raw;
    s16 tick;

    gArenaWork_0027 = 0;
    switch (seq->phase) {
    case BH_GREECE_ERUPT_PHASE_INIT: {
        u8 bld_idx = (u8)VehiclePhysics_174(BH_GREECE_T18_PROBE_X, BH_GREECE_T18_PROBE_Z);

        gArenaWork_0032 = bld_idx;
        osSyncPrintf("OffsetBuildingNumber %d\n", (u32)bld_idx);
        gArenaWork_0033 = 0;
        gArenaWork_0034 = 0U;
        gArenaWork_0035 = 0;
        seq->timer = 0;
        seq->phase = (s16)(seq->phase + 1);
        gBhConstFlt_0114 = BH_GREECE_T18_CAM_DIST_400;
        gBhConstFlt_0115 = BH_GREECE_T18_CAM_PITCH_NEG2;
        gBhConstFlt_0111 = BH_GREECE_T18_CAM_DIST_400;
        gBhConstFlt_0112 = BH_GREECE_T18_CAM_PITCH_NEG2;
        gBhConstFlt_0113 = BH_GREECE_T18_CAM_DIST_300;
        gGreeceData_0022 = BH_GREECE_T18_CENTER_X;
        gGreeceData_0023 = BH_GREECE_T18_CENTER_Z;
        Audio_SetMusicTrack(BH_GREECE_MUSIC_TRACK_T18);
        break;
    }

    case BH_GREECE_ERUPT_PHASE_SPARKS:
        Greece_SpawnEruptionParticles(
            BH_GREECE_T18_SPARK_BURST_COUNT,
            BH_GREECE_T18_SPARK_RANGE_1,
            BH_GREECE_T18_SPARK_OFF_1,
            BH_GREECE_T18_SPARK_SIZE_MOD_1,
            BH_GREECE_T18_SPARK_SIZE_BASE_1,
            BH_GREECE_T18_SPARK_RGBA_R,
            BH_GREECE_T18_SPARK_RGBA_G,
            BH_GREECE_T18_SPARK_RGBA_B,
            BH_GREECE_T18_SPARK_RGBA_A
        );
        Greece_StepPhaseTimer(seq, BH_GREECE_T18_BURST_TICKS);
        break;

    case BH_GREECE_ERUPT_PHASE_ERUPTION:
        tick = seq->timer;
        gArenaWork_0034 = (u16)(gArenaWork_0034 + 1U);
        if (tick < BH_GREECE_T18_ERUPT_PHASE1_TICKS) {
            Greece_SpawnEruptionParticles(
                BH_GREECE_T18_SPARK_BURST_COUNT,
                BH_GREECE_T18_SPARK_RANGE_2,
                BH_GREECE_T18_SPARK_OFF_2,
                BH_GREECE_T18_SPARK_SIZE_MOD_2,
                BH_GREECE_T18_SPARK_SIZE_BASE_2,
                BH_GREECE_T18_SPARK_RGBA_R,
                BH_GREECE_T18_SPARK_RGBA_G,
                BH_GREECE_T18_SPARK_RGBA_B,
                BH_GREECE_T18_SPARK_RGBA_A
            );
            tick = seq->timer;
        } else if (tick < BH_GREECE_T18_ERUPT_PHASE2_TICKS) {
            Greece_SpawnEruptionParticles(
                BH_GREECE_T18_PLUME_BURST_COUNT,
                BH_GREECE_T18_PLUME_RANGE,
                BH_GREECE_T18_PLUME_OFF,
                BH_GREECE_T18_SPARK_SIZE_MOD_2,
                BH_GREECE_T18_PLUME_SIZE_BASE,
                BH_GREECE_T18_PLUME_RGBA_R,
                BH_GREECE_T18_PLUME_RGBA_G,
                BH_GREECE_T18_PLUME_RGBA_B,
                BH_GREECE_T18_PLUME_RGBA_A
            );
            tick = seq->timer;
        }

        if (tick == BH_GREECE_T18_CRACK_TICK) {
            s32 col;

            for (col = BH_GREECE_CRACK_COL_START; col < BH_GREECE_CRACK_COL_END; col++) {
                Greece_AdjustTileIndex(tile_grid, BH_GREECE_CRACK_ROW, col, BH_GREECE_CRACK_TILE_STEP);
            }
            tick = seq->timer;
        }

        if ((tick & 7) == 7) {
            s32 col;
            s32 row;

            for (col = BH_GREECE_ERUPT_COL_START; col < BH_GREECE_ERUPT_COL_END; col++) {
                for (row = BH_GREECE_ERUPT_ROW_START; row < BH_GREECE_ERUPT_ROW_END; row++) {
                    Greece_AdjustTileIndex(tile_grid, row, col, 1);
                }
            }
            tick = seq->timer;
        }

        gArenaWork_0047 = (s8)(tick & 7);
        seq->timer = (s16)(tick + 1);
        if (tick >= BH_GREECE_T18_ERUPT_END_TICKS) {
            seq->timer = 0;
            seq->phase = (s16)(seq->phase + 1);
        }
        break;

    case BH_GREECE_ERUPT_PHASE_FINISH: {
        EraGreeceHelpersBhGreeceBuildingSlot *target_bld = &buildings[gArenaWork_0032];

        target_bld->pos_y = (s16)(PlayerControl_012(target_bld->pos_x, target_bld->pos_z) >> BH_GREECE_TERRAIN_SHIFT);
        gArenaWork_0034 = 0U;
        gArenaWork_0047 = 0;
        gArenaWork_0032 = (u8)BH_GREECE_SLOT_NONE;
        return 1;
    }

    default:
        break;
    }

    return 0;
}

s32 Greece_Task_019(void) {
    void *seq_raw = &gArenaWork_0007;
    BhGreeceSequenceState *seq = seq_raw;
    void *actors_raw = &gBhState_0007;
    EraGreeceHelpersBhGreeceActor *actors = actors_raw;
    void *bld_raw = &gBhState_0015;
    const EraGreeceHelpersBhGreeceBuildingSlot *buildings = bld_raw;

    gArenaWork_0027 = 0;
    if (gArenaWork_0008 != (s16)BH_GREECE_SLOT_NONE) {
        Greece_TickCutsceneActor((u8)gArenaWork_0008);
    }

    switch (seq->phase) {
    case BH_GREECE_SINK_PHASE_SPAWN: {
        u8 actor_idx;
        EraGreeceHelpersBhGreeceActor *actor;
        const EraGreeceHelpersBhGreeceBuildingSlot *ref_bld;
        u32 flags;

        gArenaWork_0032 = (u8)VehiclePhysics_174(BH_GREECE_T19_PROBE_X, BH_GREECE_T19_PROBE_Z);
        gArenaWork_0033 = 0;
        gArenaWork_0034 = 0U;
        gArenaWork_0035 = 0;
        seq->timer = 0;
        gBhState_0050 = BH_GREECE_T19_SINK_INIT;
        gArenaWork_0051 = HudAnd_055(BH_GREECE_T19_HUD_A_X, BH_GREECE_T19_HUD_A_Y, BH_GREECE_T19_HUD_A_Z);
        gArenaWork_0052 = HudAnd_055(BH_GREECE_T19_HUD_B_X, BH_GREECE_T19_HUD_B_Y, BH_GREECE_T19_HUD_B_Z);
        seq->phase = (s16)(seq->phase + 1);
        World_ClearBitmaskPair(0, BH_GREECE_WORLD_FLAG_2A);

        actor_idx = WorldGrid_016(BH_GREECE_CUTSCENE_ACTOR_TYPE);
        actor = &actors[actor_idx];
        ref_bld = &buildings[BH_GREECE_T19_BUILDING_IDX];
        flags = actor->flags | BH_GREECE_ACTOR_FLAG_100;
        actor->flags = flags;
        actor->pos_x = (s16)(ref_bld->pos_x + BH_GREECE_T19_ACTOR_OFF_X);
        actor->target_x = (s16)(ref_bld->pos_x + BH_GREECE_T19_ACTOR_TARGET_OFF_X);
        actor->flags = flags & BH_GREECE_ACTOR_FLAG_CLEAR_27;
        actor->count_24 = BH_GREECE_ACTOR_COUNT_2;
        actor->pos_z = ref_bld->pos_z;
        actor->target_z = ref_bld->pos_z;
        WorldGrid_024(actor_idx);
        gArenaWork_0008 = (s16)actor_idx;
        break;
    }

    case BH_GREECE_SINK_PHASE_WAIT_INTRO:
        Greece_StepPhaseTimer(seq, BH_GREECE_T19_WAIT_TICKS);
        break;

    case BH_GREECE_SINK_PHASE_SHAKE_1:
        DestructiblesAnd_067(BH_GREECE_T19_SHAKE_160);
        seq->phase = (s16)(seq->phase + 1);
        break;

    case BH_GREECE_SINK_PHASE_SHAKE_2:
        DestructiblesAnd_067(BH_GREECE_T19_SHAKE_255);
        seq->phase = (s16)(seq->phase + 1);
        break;

    case BH_GREECE_SINK_PHASE_SHAKE_3:
        DestructiblesAnd_067(BH_GREECE_T19_SHAKE_160);
        seq->phase = (s16)(seq->phase + 1);
        break;

    case BH_GREECE_SINK_PHASE_BLAST:
        HudAnd_057(gArenaWork_0051);
        HudAnd_057(gArenaWork_0052);
        DestructiblesAnd_039(BH_GREECE_T19_HUD_B_X, BH_GREECE_T19_BLAST_Y, BH_GREECE_T19_BLAST_Z,
                             BH_GREECE_T19_BLAST_PARAM, BH_GREECE_T19_BLAST_KIND);
        HudAnd_019();
        (void)HudAnd_033(BH_GREECE_T19_HUD_B_X, BH_GREECE_T19_BLAST_Y, BH_GREECE_T19_BLAST_Z,
                         BH_GREECE_T19_PLUME_DX, BH_GREECE_T19_PLUME_DY, BH_GREECE_T19_PLUME_DX,
                         (u8)BH_GREECE_T19_PLUME_DY, BH_GREECE_T19_PLUME_COUNT, BH_GREECE_T19_PLUME_SPREAD,
                         BH_GREECE_T19_PLUME_LIFE, BH_GREECE_T19_PLUME_R, BH_GREECE_T19_PLUME_G,
                         BH_GREECE_T19_PLUME_B, BH_GREECE_T19_PLUME_A);
        (void)HudAnd_033(BH_GREECE_T19_HUD_B_X, BH_GREECE_T19_BLAST_Y, BH_GREECE_T19_BLAST_Z,
                         (s8)(-BH_GREECE_T19_PLUME_DX), BH_GREECE_T19_PLUME_DY, (s8)(-BH_GREECE_T19_PLUME_DX),
                         (u8)BH_GREECE_T19_PLUME_DY, BH_GREECE_T19_PLUME_COUNT, BH_GREECE_T19_PLUME_SPREAD,
                         BH_GREECE_T19_PLUME_LIFE, BH_GREECE_T19_PLUME_R, BH_GREECE_T19_PLUME_G,
                         BH_GREECE_T19_PLUME_B, BH_GREECE_T19_PLUME_A);
        DestructiblesAnd_067(BH_GREECE_T19_SHAKE_80);
        seq->phase = (s16)(seq->phase + 1);
        Greece_StepSinkFall(seq);
        break;

    case BH_GREECE_SINK_PHASE_FALL:
        Greece_StepSinkFall(seq);
        break;

    case BH_GREECE_SINK_PHASE_SETTLE:
        Greece_StepPhaseTimer(seq, BH_GREECE_T19_SETTLE_TICKS);
        break;

    case BH_GREECE_SINK_PHASE_DONE:
        World_ClearBitmaskPair(0, BH_GREECE_WORLD_FLAG_28);
        World_SetBitmaskPair(0, BH_GREECE_WORLD_FLAG_2A);
        gArenaWork_0032 = (u8)BH_GREECE_SLOT_NONE;
        WorldGrid_018((u8)gArenaWork_0008);
        return 1;

    default:
        break;
    }

    return 0;
}

s32 Greece_Task_020(void) {
    void *seq_raw = &gArenaWork_0007;
    BhGreeceSequenceState *seq = seq_raw;
    void *actors_raw = &gBhState_0007;
    EraGreeceHelpersBhGreeceActor *actors = actors_raw;

    gArenaWork_0027 = 0;
    gArenaWork_0048 = BH_GREECE_T20_WORK_48;
    gArenaWork_0053 = BH_GREECE_T20_WORK_53;
    gArenaWork_0054 = BH_GREECE_T20_WORK_54;
    gArenaWork_0055 = BH_GREECE_T20_WORK_55;
    osSyncPrintf("(%d,%d)\n", (s32)seq->phase, (s32)seq->timer);

    if (gArenaWork_0008 != (s16)BH_GREECE_SLOT_NONE) {
        if (actors[gArenaWork_0008].type_id == 0U) {
            gArenaWork_0008 = (s16)BH_GREECE_SLOT_NONE;
        } else {
            Greece_TickCutsceneActor((u8)gArenaWork_0008);
        }
    }

    switch (seq->phase) {
    case BH_GREECE_TRANS_PHASE_SPAWN: {
        u8 actor_idx;
        const EraGreeceHelpersBhGreeceActor *tracked;

        seq->timer = 0;
        seq->phase = (s16)(seq->phase + 1);
        gBhConstFlt_0114 = BH_GREECE_T20_CAM_DIST_200;
        gBhConstFlt_0115 = BH_GREECE_T20_CAM_PITCH_0;
        gBhConstFlt_0111 = BH_GREECE_T20_CAM_DIST_400;
        gBhConstFlt_0112 = BH_GREECE_T20_CAM_PITCH_NEG2;
        gBhConstFlt_0113 = BH_GREECE_T20_CAM_DIST_100;

        actor_idx = WorldGrid_016(BH_GREECE_CUTSCENE_ACTOR_TYPE);
        if (actor_idx != BH_GREECE_SLOT_NONE) {
            EraGreeceHelpersBhGreeceActor *actor = &actors[actor_idx];
            u32 flags = actor->flags & BH_GREECE_ACTOR_FLAG_SPAWN_CLEAR;

            actor->flags = flags;
            actor->pos_x = BH_GREECE_T20_ACTOR_X;
            actor->pos_z = BH_GREECE_T20_ACTOR_Z;
            actor->target_x = BH_GREECE_T20_ACTOR_X;
            actor->target_z = BH_GREECE_T20_ACTOR_TARGET_Z;
            actor->flags = flags | BH_GREECE_ACTOR_FLAG_100;
            actor->count_24 = BH_GREECE_ACTOR_COUNT_2;
            actor->rot_0E = BH_GREECE_T20_ACTOR_YAW;
            actor->rot_2A = BH_GREECE_T20_ACTOR_YAW;
            WorldGrid_024(actor_idx);
            gArenaWork_0008 = (s16)actor_idx;
        }

        tracked = &actors[gArenaWork_0008];
        gArenaWork_0051 = HudAnd_055(tracked->pos_x, tracked->pos_y, tracked->pos_z);
        break;
    }

    case BH_GREECE_TRANS_PHASE_APPROACH:
        Greece_StepPhaseTimer(seq, BH_GREECE_T20_APPROACH_TICKS);
        break;

    case BH_GREECE_TRANS_PHASE_DISMANTLE:
        HudAnd_057(gArenaWork_0051);
        DestructiblesAnd_039(BH_GREECE_T20_BLAST_X, BH_GREECE_T20_BLAST_Y, BH_GREECE_T20_BLAST_Z,
                             BH_GREECE_T20_BLAST_PARAM, BH_GREECE_T20_BLAST_KIND);
        seq->phase = (s16)(seq->phase + 1);
        Greece_StepPhaseTimer(seq, BH_GREECE_T20_BLAST_WAIT_TICKS);
        break;

    case BH_GREECE_TRANS_PHASE_BLAST_WAIT:
        Greece_StepPhaseTimer(seq, BH_GREECE_T20_BLAST_WAIT_TICKS);
        break;

    case BH_GREECE_TRANS_PHASE_BEAM_UP:
        Greece_SpawnBeamEffect(BH_GREECE_T20_BLAST_X, BH_GREECE_T20_BLAST_Y, BH_GREECE_T20_BLAST_Z,
                               BH_GREECE_T20_BEAM_PARAM_A, BH_GREECE_T20_BEAM_PARAM_B);
        seq->phase = (s16)(seq->phase + 1);
        Greece_StepPhaseTimer(seq, BH_GREECE_T20_BEAM_HOLD_TICKS);
        break;

    case BH_GREECE_TRANS_PHASE_BEAM_HOLD:
        Greece_StepPhaseTimer(seq, BH_GREECE_T20_BEAM_HOLD_TICKS);
        break;

    case BH_GREECE_TRANS_PHASE_ASCEND: {
        EraGreeceHelpersBhGreeceActor *tracked = &actors[gArenaWork_0008];

        osSyncPrintf("transport up point %d,%d,%d\n", tracked->pos_x + BH_GREECE_T20_LOG_X_OFFSET,
                     (s32)tracked->pos_y, (s32)tracked->pos_z);
        CameraAnd_054(gArenaWork_0050);
        tracked->timer_2C = BH_GREECE_T20_ACTOR_TIMER;
        seq->phase = (s16)(seq->phase + 1);
        if (gArenaWork_0008 != (s16)BH_GREECE_SLOT_NONE) {
            CameraAnd_055((u8)gArenaWork_0008);
        }
        Greece_StepPhaseTimer(seq, BH_GREECE_T20_EXIT_TICKS);
        break;
    }

    case BH_GREECE_TRANS_PHASE_EXIT_TRACK:
        if (gArenaWork_0008 != (s16)BH_GREECE_SLOT_NONE) {
            CameraAnd_055((u8)gArenaWork_0008);
        }
        Greece_StepPhaseTimer(seq, BH_GREECE_T20_EXIT_TICKS);
        break;

    case BH_GREECE_TRANS_PHASE_DONE:
        gArenaWork_0032 = (u8)BH_GREECE_SLOT_NONE;
        return 1;

    default:
        break;
    }

    return 0;
}

void Greece_Task_021(void) {
    switch (gBhState_0005) {
    case BH_GREECE_OBJ_STAGE_0:
        if (Render_Routine_013(BH_GREECE_OBJ0_TILE_X, BH_GREECE_OBJ0_TILE_Z, BH_GREECE_OBJ0_RANGE) != 0) {
            World_Routine_007(BH_GREECE_OBJ_STAGE_1);
        }
        break;

    case BH_GREECE_OBJ_STAGE_1:
        if (WaveAnd_073(BH_GREECE_OBJ1_WAVE_ID) != 0) {
            World_Routine_007(BH_GREECE_OBJ_STAGE_2);
        }
        break;

    case BH_GREECE_OBJ_STAGE_2:
        if (Render_Routine_013(BH_GREECE_OBJ2_TILE_X, BH_GREECE_OBJ2_TILE_Z, BH_GREECE_OBJ2_RANGE) != 0) {
            World_Routine_007(BH_GREECE_OBJ_STAGE_3);
        }
        break;

    case BH_GREECE_OBJ_STAGE_3:
        if (Greece_TestWorldFlag(0, BH_GREECE_WORLD_FLAG_0A) != 0) {
            World_Routine_007(BH_GREECE_OBJ_STAGE_4);
        }
        break;

    case BH_GREECE_OBJ_STAGE_5: {
        void *player_raw = Greece_AddrToPtr(gBhState_0019);
        const EraGreeceHelpersBhGreecePlayerView *player = player_raw;

        if (player->type_id == BH_GREECE_PLAYER_TYPE_7) {
            World_Routine_007(BH_GREECE_OBJ_STAGE_6);
        }
        break;
    }

    case BH_GREECE_OBJ_STAGE_6:
        if (Render_Routine_013(BH_GREECE_OBJ6_TILE_X, BH_GREECE_OBJ6_TILE_Z, BH_GREECE_OBJ6_RANGE) != 0) {
            World_Routine_007(BH_GREECE_OBJ_STAGE_7);
        }
        break;

    case BH_GREECE_OBJ_STAGE_7:
        if (Render_Routine_013(BH_GREECE_OBJ7_TILE_X, BH_GREECE_OBJ7_TILE_Z, BH_GREECE_OBJ7_RANGE) == 0) {
            World_Routine_007(BH_GREECE_OBJ_STAGE_8);
        }
        break;

    case BH_GREECE_OBJ_STAGE_8:
        if (Render_Routine_013(BH_GREECE_OBJ8_TILE_X, BH_GREECE_OBJ8_TILE_Z, BH_GREECE_OBJ8_RANGE) != 0) {
            World_Routine_007(BH_GREECE_OBJ_STAGE_9);
        }
        break;

    case BH_GREECE_OBJ_STAGE_9:
        if ((Greece_TestWorldFlag(0, BH_GREECE_WORLD_FLAG_24) != 0) ||
            (Render_Routine_013(BH_GREECE_OBJ9_TILE_X, BH_GREECE_OBJ9_TILE_Z, BH_GREECE_OBJ9_RANGE) != 0)) {
            World_Routine_007(BH_GREECE_OBJ_STAGE_10);
        }
        break;

    case BH_GREECE_OBJ_STAGE_10:
        if (Greece_TestWorldFlag(0, BH_GREECE_WORLD_FLAG_14) != 0) {
            World_Routine_007(BH_GREECE_OBJ_STAGE_11);
        }
        break;

    case BH_GREECE_OBJ_STAGE_11:
        if (Render_Routine_013(BH_GREECE_OBJ11_TILE_X, BH_GREECE_OBJ11_TILE_Z, BH_GREECE_OBJ11_RANGE) != 0) {
            World_Routine_007(BH_GREECE_OBJ_STAGE_12);
        }
        break;

    case BH_GREECE_OBJ_STAGE_12:
        if (Greece_TestWorldFlag(0, BH_GREECE_WORLD_FLAG_30) != 0) {
            World_Routine_007(BH_GREECE_OBJ_STAGE_13);
        }
        break;

    case BH_GREECE_OBJ_STAGE_13:
        if (Greece_TestWorldFlag(0, BH_GREECE_WORLD_FLAG_1C) != 0) {
            World_Routine_007(BH_GREECE_OBJ_STAGE_14);
        }
        break;

    case BH_GREECE_OBJ_STAGE_14:
        if (Greece_TestWorldFlag(0, BH_GREECE_WORLD_FLAG_1E) != 0) {
            World_Routine_007(BH_GREECE_OBJ_STAGE_15);
        }
        break;

    default:
        break;
    }
}

s32 Greece_Task_022(void) {
    f64 half_width = (f64)(f32)(gArenaWork_0063 >> 1);
    void *left_raw = Core_Routine_055((s32)Greece_PtrToSegAddr(gRspSegment_0009));
    BhGreeceVtx *left_verts = left_raw;
    void *right_raw = Core_Routine_055((s32)Greece_PtrToSegAddr(gRspSegment_0010));
    BhGreeceVtx *right_verts = right_raw;
    void *player_raw = Greece_AddrToPtr(gBhState_0019);
    const EraGreeceHelpersBhGreecePlayerView *player = player_raw;
    f32 left_x = (f32)((((f64)(f32)sins(player->yaw) / BH_GREECE_TRIG_SCALE) * half_width) + (f64)player->pos_fx);
    f32 left_z = (f32)((f64)player->pos_fz - (((f64)(f32)coss(player->yaw) / BH_GREECE_TRIG_SCALE) * half_width));
    f32 right_x;
    f32 right_z;

    Greece_UpdateTrackTexCoords(left_verts, left_x, left_z, &gBhConstFlt_0066, &gBhConstFlt_0067, player->yaw);

    right_x = (f32)((f64)player->pos_fx - (((f64)(f32)sins(player->yaw) / BH_GREECE_TRIG_SCALE) * half_width));
    right_z = (f32)((((f64)(f32)coss(player->yaw) / BH_GREECE_TRIG_SCALE) * half_width) + (f64)player->pos_fz);

    Greece_UpdateTrackTexCoords(right_verts, right_x, right_z, &gBhConstFlt_0068, &gBhConstFlt_0069, player->yaw);
    return 0;
}

void Greece_Task_023(void) {
    void *dl_raw = Greece_AddrToPtr(gBhState_0023);
    BhGreeceGfxCmd *cmd = dl_raw;

    gBhState_0023 += (u32)sizeof(BhGreeceGfxCmd);
    cmd->w0 = BH_GREECE_GFX_DL_PUSH;
    cmd->w1 = Greece_PtrToSegAddr(gRspSegment_0011);
}
