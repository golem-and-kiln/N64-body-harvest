/* Java era native hut evacuation cutscene, boat damage/evacuation hooks, terrain explosion triggers, and proximity bitmask updates. */
#include "game_api.h"
#include "eras/era_java_helpers.h"

STATIC_ASSERT(sizeof(BhJavaSequenceState) == 4, "BhJavaSequenceState must be 4 bytes");
STATIC_ASSERT(sizeof(EraJavaHelpersBhJavaVehicleSlot) == 0x5C, "BhJavaVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(offsetof(EraJavaHelpersBhJavaVehicleSlot, type_id) == 0x1A, "BhJavaVehicleSlot.type_id must be at 0x1A");
STATIC_ASSERT(offsetof(EraJavaHelpersBhJavaVehicleSlot, health) == 0x1C, "BhJavaVehicleSlot.health must be at 0x1C");
STATIC_ASSERT(offsetof(EraJavaHelpersBhJavaVehicleSlot, flags_20) == 0x20, "BhJavaVehicleSlot.flags_20 must be at 0x20");
STATIC_ASSERT(sizeof(BhJavaVehicleTypeInfo) == 0x70, "BhJavaVehicleTypeInfo must be 0x70 bytes");
STATIC_ASSERT(offsetof(BhJavaVehicleTypeInfo, slot_36) == 0x36, "BhJavaVehicleTypeInfo.slot_36 must be at 0x36");
STATIC_ASSERT(sizeof(EraJavaHelpersBhJavaBuildingSlot) == 0x18, "BhJavaBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(offsetof(EraJavaHelpersBhJavaBuildingSlot, count_07) == 0x07, "BhJavaBuildingSlot.count_07 must be at 0x07");
STATIC_ASSERT(offsetof(EraJavaHelpersBhJavaBuildingSlot, flags_08) == 0x08, "BhJavaBuildingSlot.flags_08 must be at 0x08");
STATIC_ASSERT(offsetof(EraJavaHelpersBhJavaBuildingSlot, slot_0E) == 0x0E, "BhJavaBuildingSlot.slot_0E must be at 0x0E");
STATIC_ASSERT(offsetof(BhJavaTypeArrayView, flags_BC) == 0xBC, "BhJavaTypeArrayView.flags_BC must be at 0xBC");

/* Registers a per-frame overlay task via World_RegisterOverlayHook using its real function-pointer ABI. */
static void Java_RegisterOverlayTask(BhJavaVoidFn task_fn) {
    void *fn_raw = World_RegisterOverlayHook;
    BhJavaRegisterHookFn register_fn = fn_raw;

    (void)register_fn(task_fn);
}

/* Unregisters a per-frame overlay task via World_Routine_002 using its real function-pointer ABI. */
static void Java_UnregisterOverlayTask(BhJavaVoidFn task_fn) {
    void *fn_raw = World_Routine_002;
    BhJavaUnregisterHookFn unregister_fn = fn_raw;

    (void)unregister_fn(task_fn);
}

/* Starts a cutscene sequence via AlienHarvesters_035 with its full 3-argument signature. */
static void Java_StartCutscene(BhJavaCutsceneFn callback, s16 mode, s32 flag) {
    void *fn_raw = AlienHarvesters_035;
    BhJavaStartCutsceneFn start_fn = fn_raw;

    start_fn(callback, mode, flag);
}

/* Spawns a destructible debris/smoke effect via DestructiblesAnd_036 and returns its s16 handle. */
static s16 Java_SpawnSmokeEffect(s16 pos_x, s16 pos_y, s16 pos_z, s32 radius, u8 flag, void *palette) {
    void *fn_raw = DestructiblesAnd_036;
    BhJavaSpawnSmokeFn spawn_fn = fn_raw;

    return spawn_fn(pos_x, pos_y, pos_z, radius, flag, palette);
}

/* Spawns an evacuated human at world (pos_x, pos_z) linked to building_idx via TerrainCollision_029. */
static void Java_SpawnHumanAtPos(s16 pos_x, s16 pos_z, s32 building_idx) {
    void *fn_raw = TerrainCollision_029;
    BhJavaSpawnHumanFn spawn_fn = fn_raw;

    (void)spawn_fn(pos_x, pos_z, building_idx);
}

/* Spawns a ground shockwave via WeaponsAnd_055's full 5-argument signature. */
static void Java_SpawnShockwave(s16 pos_x, s16 pos_y, s16 pos_z, s32 radius, s32 duration) {
    void *fn_raw = WeaponsAnd_055;
    BhJavaSpawnShockwaveFn wave_fn = fn_raw;

    wave_fn(pos_x, pos_y, pos_z, radius, duration);
}

/* Queries ground height at (query_x, pos_z) and spawns a Java stage-2 wave event at (spawn_x, pos_z). */
static void Java_SpawnTerrainWave(s16 spawn_x, s16 query_x, s16 pos_z, s16 param) {
    s16 ground_y = (s16)(PlayerControl_012(query_x, pos_z) >> BH_JAVA_TERRAIN_HEIGHT_SHIFT);

    (void)Java_Task_001(spawn_x, ground_y, pos_z, param);
}

/* Queries ground height at (query_x, pos_z) and triggers a destructible blast at (spawn_x, pos_z). */
static void Java_SpawnTerrainBlast(s16 spawn_x, s16 query_x, s16 pos_z, s16 y_offset, u16 radius) {
    s16 ground_y = (s16)((PlayerControl_012(query_x, pos_z) >> BH_JAVA_TERRAIN_HEIGHT_SHIFT) + y_offset);

    (void)DestructiblesAnd_034(spawn_x, ground_y, pos_z, radius, 0U, NULL);
}

/* Returns non-zero when (ax, az) lies within (range_x, range_z) of (bx, bz) on both axes. */
static s32 Java_IsWithinBox(s16 ax, s16 az, s16 bx, s16 bz, s32 range_x, s32 range_z) {
    s32 dx = (s32)ax - (s32)bx;
    s32 dz = (s32)az - (s32)bz;

    return (ABS(dx) < range_x) && (ABS(dz) < range_z);
}

void Java_Task_012(void) {
    gJavaData_0027 = BH_JAVA_BOAT_TIMER_INIT;
    Java_RegisterOverlayTask(Java_Task_011);
}

void Java_Task_013(void) {
    void *veh_raw = &gBhState_0011;
    EraJavaHelpersBhJavaVehicleSlot *vehicles = veh_raw;
    void *vtype_raw = &gArenaWork_0017;
    const BhJavaVehicleTypeInfo *veh_types = vtype_raw;
    EraJavaHelpersBhJavaVehicleSlot *boat = &vehicles[BH_JAVA_BOAT_SLOT_IDX];
    s16 tick = gJavaData_0027;

    if (tick == -1) {
        World_Routine_007(BH_JAVA_OBJECTIVE_STAGE_8);
        Comms_Routine_027(BH_JAVA_DIALOGUE_DC);
    }

    gJavaData_0027 = (s16)(tick + 1);
    if (gJavaData_0027 == BH_JAVA_BOAT_DAMAGE_PERIOD) {
        WeaponsAnd_052(&gBhState_0012, BH_JAVA_WEAPON_PARAM_2);
        gJavaData_0027 = 0;
    }

    if (boat->health <= 0) {
        s16 smoke_handle;
        s16 count;
        s16 i;

        Java_UnregisterOverlayTask(Java_Task_013);
        TerrainCollision_038((u8)gArenaWork_0064);
        smoke_handle = Java_SpawnSmokeEffect(
            boat->pos_x,
            (s16)(boat->pos_y + BH_JAVA_SMOKE_POS_Y_OFFSET),
            boat->pos_z,
            BH_JAVA_SMOKE_RADIUS,
            0U,
            NULL
        );

        count = MIN(gArenaWork_0064, BH_JAVA_SMOKE_MAX_COUNT);
        for (i = 0; i < count; i++) {
            if (i < BH_JAVA_WAVE_MAX_COUNT) {
                f32 scale = (f32)(((f64)(f32)(Core_Routine_037() % BH_JAVA_WAVE_RAND_MOD) /
                                   BH_JAVA_WAVE_RAND_DIV) + BH_JAVA_WAVE_SCALE_BASE);

                WaveAnd_058(NULL, BH_JAVA_WAVE_EFFECT_ID, boat->pos_x, boat->pos_y, boat->pos_z, scale);
            }

            (void)HudAnd_018(
                boat->pos_x,
                (s16)(boat->pos_y + BH_JAVA_SMOKE_POS_Y_OFFSET),
                boat->pos_z,
                BH_JAVA_HUD_EFFECT_PARAM,
                smoke_handle,
                (u16)(veh_types[boat->type_id].slot_36 * 2),
                &gRspSegment_0013,
                1U
            );
            count = MIN(gArenaWork_0064, BH_JAVA_SMOKE_MAX_COUNT);
        }

        gArenaWork_0064 = 0;
        World_Routine_007(BH_JAVA_OBJECTIVE_STAGE_9);
    }
}

s32 Java_Task_014(void) {
    void *seq_raw = &gArenaWork_0007;
    BhJavaSequenceState *seq = seq_raw;
    void *bld_raw = &gBhState_0015;
    EraJavaHelpersBhJavaBuildingSlot *buildings = bld_raw;
    void *type_raw = &gArenaWork_0010;
    BhJavaTypeArrayView *type_array = type_raw;
    EraJavaHelpersBhJavaBuildingSlot *hut = &buildings[BH_JAVA_HUT_BUILDING_IDX];
    s16 tick;

    switch (seq->phase) {
    case BH_JAVA_EVAC_PHASE_HUT_PREP:
        hut->flags_08 |= BH_JAVA_HUT_FLAG_PREP;
        gJavaData_0004 = 0U;
        tick = seq->timer;
        if (tick == BH_JAVA_HUT_PREP_TRIGGER_TICK) {
            osSyncPrintf("JAVA: Request native hut height map\n");
            VehiclePhysics_176(BH_JAVA_HEIGHTMAP_REQ_ID, 0);
            tick = seq->timer;
        }
        seq->timer = (s16)(tick + 1);
        if (tick >= BH_JAVA_HUT_PREP_END_TICK) {
            seq->timer = 0;
            seq->phase = (s16)(seq->phase + 1);
        }
        break;

    case BH_JAVA_EVAC_PHASE_HUMANS_EXIT:
        type_array->flags_BC &= ~BH_JAVA_TYPE_ARRAY_CUTSCENE_BIT;
        tick = seq->timer;
        if (tick == BH_JAVA_HUT_EXIT_START_TICK) {
            osSyncPrintf("JAVA: Start humans exiting\n");
            hut->flags_08 |= BH_JAVA_HUT_FLAG_EXITING;
            hut->slot_0E = BH_JAVA_HUT_EXIT_PARAM;
            tick = seq->timer;
        }
        seq->timer = (s16)(tick + 1);
        if (hut->count_07 == 0U) {
            seq->timer = 0;
            seq->phase = (s16)(seq->phase + 1);
        }
        break;

    case BH_JAVA_EVAC_PHASE_BOAT_ESCAPE:
        if (gJavaData_0004 == BH_JAVA_ESCAPE_TURN_TICK) {
            (void)PlayerControl_053(BH_JAVA_ESCAPE_TURN_PARAM_A, BH_JAVA_ESCAPE_TURN_PARAM_B, 0);
        }
        if ((gJavaData_0004 == BH_JAVA_ESCAPE_SFX_TICK_1) || (gJavaData_0004 == BH_JAVA_ESCAPE_SFX_TICK_2)) {
            Audio_Routine_055(NULL, BH_JAVA_ESCAPE_SFX_ID, BH_JAVA_ESCAPE_SFX_PITCH, 0, -1.0f);
        }
        seq->timer = (s16)(seq->timer + 1);
        if (seq->timer >= BH_JAVA_ESCAPE_END_TICK) {
            seq->timer = 0;
            seq->phase = (s16)(seq->phase + 1);
        }
        break;

    case BH_JAVA_EVAC_PHASE_DONE:
        type_array->flags_BC |= BH_JAVA_TYPE_ARRAY_CUTSCENE_BIT;
        osSyncPrintf("All done\n\n\n");
        gJavaData_0027 = 0;
        Java_RegisterOverlayTask(Java_Task_013);
        gJavaData_0027 = BH_JAVA_BOAT_WARMUP_TICKS;
        return 1;

    default:
        break;
    }

    gJavaData_0004 += 1U;
    return 0;
}

void Java_Task_015(void) {
    osSyncPrintf("Init\n");
    gArenaWork_0064 = 0;
    gJavaData_0028 = 0;
    gJavaData_0029 = BH_JAVA_INIT_VAL_29;
    gJavaData_0027 = 0;
    Audio_SetMusicTrack(BH_JAVA_EVAC_MUSIC_TRACK);
    Java_StartCutscene(Java_Task_014, BH_JAVA_EVAC_CUTSCENE_MODE, 0);
}

void Java_Task_016(void) {
    void *veh_raw = &gBhState_0011;
    EraJavaHelpersBhJavaVehicleSlot *vehicles = veh_raw;
    const EraJavaHelpersBhJavaVehicleSlot *boat = &vehicles[BH_JAVA_BOAT_SLOT_IDX];
    s16 boat_x = boat->pos_x;
    s16 boat_z = boat->pos_z;

    gJavaData_0027 = (s16)(gJavaData_0027 + 1);
    osSyncPrintf("finishing\n");
    if (gJavaData_0027 == BH_JAVA_FINISH_HUMAN_PERIOD) {
        gJavaData_0027 = 0;
        if (gArenaWork_0064 != 0) {
            osSyncPrintf("add human\n");
            Java_SpawnHumanAtPos(
                (s16)(boat_x + BH_JAVA_FINISH_HUMAN_OFFSET),
                (s16)(boat_z + BH_JAVA_FINISH_HUMAN_OFFSET),
                BH_JAVA_HUMAN_BUILDING_IDX
            );
            gArenaWork_0064 = (s16)(gArenaWork_0064 - 1);
            return;
        }
        Java_UnregisterOverlayTask(Java_Task_016);
    }
}

void Java_Task_017(void) {
    osSyncPrintf("end evac\n");
    gJavaData_0027 = 0;
    osSyncPrintf("stop boat damage\n");
    Java_UnregisterOverlayTask(Java_Task_013);
    Java_RegisterOverlayTask(Java_Task_016);
    World_Routine_007(BH_JAVA_OBJECTIVE_STAGE_9);
}

void Java_Task_018(void) {
    if (gBhState_0004 == BH_JAVA_STAGE_2) {
        Java_SpawnTerrainWave(BH_JAVA_SPOT1_X, BH_JAVA_SPOT1_X, BH_JAVA_SPOT1_Z, BH_JAVA_SPOT1_WAVE_PARAM);
        Java_SpawnTerrainWave(BH_JAVA_SPOT2_X, BH_JAVA_SPOT2_X, BH_JAVA_SPOT2_Z, BH_JAVA_SPOT2_WAVE_PARAM);
        Java_SpawnTerrainWave(BH_JAVA_SPOT3_X, BH_JAVA_SPOT3_X, BH_JAVA_SPOT3_Z, BH_JAVA_SPOT3_WAVE_PARAM);
        Java_SpawnTerrainWave(BH_JAVA_SPOT4_X, BH_JAVA_SPOT4_X, BH_JAVA_SPOT4_Z, BH_JAVA_SPOT4_WAVE_PARAM);
        Java_SpawnTerrainWave(BH_JAVA_SPOT5_SPAWN_X, BH_JAVA_SPOT5_QUERY_X, BH_JAVA_SPOT5_Z, BH_JAVA_SPOT5_WAVE_PARAM);
    }

    WaveAnd_045(BH_JAVA_WAVE45_SCALE, BH_JAVA_WAVE45_PARAM_1, BH_JAVA_WAVE45_PARAM_3C, BH_JAVA_WAVE45_PARAM_1);
    Java_SpawnTerrainBlast(BH_JAVA_SPOT1_X, BH_JAVA_SPOT1_X, BH_JAVA_SPOT1_Z, BH_JAVA_SPOT1_BLAST_Y_OFF, BH_JAVA_SPOT1_BLAST_RADIUS);
    Java_SpawnTerrainBlast(BH_JAVA_SPOT3_X, BH_JAVA_SPOT3_X, BH_JAVA_SPOT3_Z, BH_JAVA_SPOT3_BLAST_Y_OFF, BH_JAVA_SPOT3_BLAST_RADIUS);
    Java_SpawnTerrainBlast(BH_JAVA_SPOT2_X, BH_JAVA_SPOT2_X, BH_JAVA_SPOT2_Z, BH_JAVA_SPOT2_BLAST_Y_OFF, BH_JAVA_SPOT2_BLAST_RADIUS);
    Java_SpawnTerrainBlast(BH_JAVA_SPOT5_SPAWN_X, BH_JAVA_SPOT5_QUERY_X, BH_JAVA_SPOT5_Z, BH_JAVA_SPOT5_BLAST_Y_OFF, BH_JAVA_SPOT5_BLAST_RADIUS);
    World_ClearBitmaskPair(0, BH_JAVA_WORLD_FLAG_15);
}

void Java_Task_019(void) {
}

void Java_Task_020(void) {
    void *veh_raw = &gBhState_0011;
    EraJavaHelpersBhJavaVehicleSlot *vehicles = veh_raw;

    vehicles[BH_JAVA_BOAT_VEHICLE_SLOT_79].flags_20 &= BH_JAVA_BOAT_FLAG_CLEAR_BIT10;
}

void Java_Task_021(void *trigger_raw) {
    BhJavaTileTrigger *trigger = trigger_raw;
    s16 world_x = (s16)(((s32)trigger->tile_x << BH_JAVA_TERRAIN_HEIGHT_SHIFT) + BH_JAVA_TILE_CENTER_OFFSET);
    s16 world_z = (s16)(((s32)trigger->tile_z << BH_JAVA_TERRAIN_HEIGHT_SHIFT) + BH_JAVA_TILE_CENTER_OFFSET);
    s16 ground_y = (s16)(PlayerControl_012(world_x, world_z) >> BH_JAVA_TERRAIN_HEIGHT_SHIFT);

    Java_SpawnShockwave(world_x, ground_y, world_z, BH_JAVA_SHOCKWAVE_PARAM, BH_JAVA_SHOCKWAVE_DURATION);
    (void)DestructiblesAnd_034(world_x, ground_y, world_z, BH_JAVA_TRIGGER_BLAST_RADIUS, 0U, NULL);
}

void Java_Task_022(void) {
    void *veh_raw = &gBhState_0011;
    const EraJavaHelpersBhJavaVehicleSlot *vehicles = veh_raw;
    void *bld_raw = &gBhState_0015;
    const EraJavaHelpersBhJavaBuildingSlot *buildings = bld_raw;
    const EraJavaHelpersBhJavaVehicleSlot *boat = &vehicles[BH_JAVA_BOAT_VEHICLE_SLOT_49];
    const EraJavaHelpersBhJavaBuildingSlot *marker = &buildings[BH_JAVA_BOAT_MARKER_BLD_IDX];
    BhJavaAddrConv conv = { 0 };
    const BhJavaPlayerPos *player;

    conv.addr = (uintptr_t)gBhState_0019;
    player = conv.player;

    if (Java_IsWithinBox(boat->pos_x, boat->pos_z, marker->pos_x, marker->pos_z,
                         BH_JAVA_BOAT_PROX_RANGE, BH_JAVA_BOAT_PROX_RANGE) ||
        Java_IsWithinBox(player->pos_x, player->pos_z, marker->pos_x, marker->pos_z,
                         BH_JAVA_PLAYER_PROX_RANGE_X, BH_JAVA_PLAYER_PROX_RANGE_Z)) {
        World_ClearBitmaskPair(0, BH_JAVA_WORLD_FLAG_0D);
    } else {
        World_SetBitmaskPair(0, BH_JAVA_WORLD_FLAG_0D);
    }

    if (gBhState_0055 <= 0) {
        Java_UnregisterOverlayTask(Java_Task_022);
    }
}

void Java_Task_023(void) {
    Java_RegisterOverlayTask(Java_Task_022);
}
