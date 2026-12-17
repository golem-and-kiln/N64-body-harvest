/* America era mission script dispatch, church rescue progression, harvester setup, vehicle tuning, and actor spawn triggers. */
#include "game_api.h"
#include "eras/era_america_core.h"

STATIC_ASSERT(sizeof(BhAmericaVehicleSlot) == 0x5C, "BhAmericaVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhAmericaBuildingSlot) == 0x18, "BhAmericaBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhAmericaBuildingTypeInfo) == 0x20, "BhAmericaBuildingTypeInfo must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhAmericaPlayerView) == 0x5C, "BhAmericaPlayerView must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhAmericaVehicleTypeInfo) == 0x70, "BhAmericaVehicleTypeInfo must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhAmericaActorSlot) == 0x50, "BhAmericaActorSlot must be 0x50 bytes");
STATIC_ASSERT(offsetof(BhAmericaCollisionEvent, timer_04) == 0x04, "BhAmericaCollisionEvent.timer_04 must be at 0x04");
STATIC_ASSERT(offsetof(BhAmericaCollisionEvent, actor_index) == 0x08, "BhAmericaCollisionEvent.actor_index must be at 0x08");

/* Converts a 32-bit guest virtual address stored in a global into a host void pointer. */
static void *America_AddrToPtr(u32 addr) {
    BhAmericaAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Invokes BhWorld_TestBitmaskPair with its real two-argument signature. */
static s32 America_TestWorldFlag(s32 high_word, s32 bit_index) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhAmericaBitmaskTestFn test_fn = fn_raw;

    return test_fn(high_word, bit_index);
}

/* Invokes AlienHarvesters_035 with its real cutscene-callback, mode, and flag parameters. */
static void America_StartCutscene(BhAmericaCutsceneCallbackFn callback, s16 mode, s32 flag) {
    void *fn_raw = AlienHarvesters_035;
    BhAmericaStartCutsceneFn start_fn = fn_raw;

    start_fn(callback, mode, flag);
}

/* Registers a per-frame overlay task via World_RegisterOverlayHook using its real function-pointer ABI. */
static void America_RegisterOverlayTask(BhAmericaVoidFn task_fn) {
    void *fn_raw = World_RegisterOverlayHook;
    BhAmericaRegisterHookFn register_fn = fn_raw;

    (void)register_fn(task_fn);
}

/* Unregisters a per-frame overlay task via World_Routine_002 using its real function-pointer ABI. */
static void America_UnregisterOverlayTask(BhAmericaVoidFn task_fn) {
    void *fn_raw = World_Routine_002;
    BhAmericaUnregisterHookFn unregister_fn = fn_raw;

    (void)unregister_fn(task_fn);
}

/* Updates a vehicle slot's base elevation via AlienHarvesters_113 without pointer casts. */
static void America_SetVehicleElevation(void *slot_ptr, f32 target_y) {
    s16 *slot_pos = slot_ptr;

    AlienHarvesters_113(slot_pos, target_y);
}

void America_DispatchScriptOp(s32 op_id, s32 op_arg) {
    if ((op_id >= 0) && (op_id < BH_AMERICA_OP_TABLE_COUNT)) {
        void *table_raw = &gAmericaData_0001;
        BhAmericaVoidFn *op_table = table_raw;

        (void)op_arg;
        op_table[op_id]();
        return;
    }

    switch (op_id) {
    case BH_AMERICA_OP_CUTSCENE_HARVESTERS_A:
        America_StartCutscene(AlienHarvesters_045, BH_AMERICA_CUTSCENE_MODE_13, 0);
        return;
    case BH_AMERICA_OP_CUTSCENE_HARVESTERS_B:
        America_StartCutscene(AlienHarvesters_046, BH_AMERICA_CUTSCENE_MODE_10, 1);
        return;
    case BH_AMERICA_OP_CUTSCENE_TASK_19:
        gArenaWork_0001 = 0;
        America_StartCutscene(America_Task_019, BH_AMERICA_CUTSCENE_MODE_12, 0);
        return;
    case BH_AMERICA_OP_START_CHURCH_SEQUENCE:
        America_Task_005();
        return;
    case BH_AMERICA_OP_UPDATE_OBJECTIVE:
        America_Task_002();
        return;
    case BH_AMERICA_OP_ADVANCE_OBJECTIVE:
        World_Routine_006();
        return;
    default:
        return;
    }
}

void America_Task_001(void) {
    void *veh_raw = &gBhState_0011;
    BhAmericaVehicleSlot *vehicles = veh_raw;

    America_SetVehicleElevation(&gBhState_0012, BH_AMERICA_HARVESTER_TARGET_Y);
    America_SetVehicleElevation(&gBhState_0013, BH_AMERICA_HARVESTER_TARGET_Y);
    America_SetVehicleElevation(&gBhState_0014, BH_AMERICA_HARVESTER_TARGET_Y);
    vehicles[BH_AMERICA_HARVESTER_SLOT_0].flags_20 |= BH_AMERICA_VEHICLE_FLAG_03;
    vehicles[BH_AMERICA_HARVESTER_SLOT_1].flags_20 |= BH_AMERICA_VEHICLE_FLAG_03;
    vehicles[BH_AMERICA_HARVESTER_SLOT_2].flags_20 |= BH_AMERICA_VEHICLE_FLAG_03;
    if (America_TestWorldFlag(0, BH_AMERICA_FLAG_HARVESTER_TRIGGER) != 0) {
        America_DispatchScriptOp(BH_AMERICA_OP_FINISH_HARVESTERS, 0);
    }
}

void America_Task_002(void) {
    switch (gBhState_0005) {
    case BH_AMERICA_OBJ_STAGE_1:
        if (America_TestWorldFlag(0, BH_AMERICA_FLAG_CHURCH_ACTIVE) != 0) {
            World_Routine_007(BH_AMERICA_OBJ_STAGE_2);
        }
        break;
    case BH_AMERICA_OBJ_STAGE_2:
        if (Render_Routine_013(BH_AMERICA_STAGE2_TILE_X, BH_AMERICA_STAGE2_TILE_Z, BH_AMERICA_STAGE2_RANGE) != 0) {
            World_Routine_007(BH_AMERICA_OBJ_STAGE_3);
        }
        break;
    case BH_AMERICA_OBJ_STAGE_3:
        if (Render_Routine_013(BH_AMERICA_STAGE3_TILE_X, BH_AMERICA_STAGE3_TILE_Z, BH_AMERICA_STAGE3_RANGE) != 0) {
            World_Routine_007(BH_AMERICA_OBJ_STAGE_4);
        }
        break;
    case BH_AMERICA_OBJ_STAGE_4:
        if (Render_Routine_013(BH_AMERICA_STAGE4_TILE_X, BH_AMERICA_STAGE4_TILE_Z, BH_AMERICA_STAGE4_RANGE) != 0) {
            World_Routine_007(BH_AMERICA_OBJ_STAGE_5);
        }
        break;
    case BH_AMERICA_OBJ_STAGE_5:
        if (Render_Routine_013(BH_AMERICA_STAGE5_TILE_X, BH_AMERICA_STAGE5_TILE_Z, BH_AMERICA_STAGE5_RANGE) != 0) {
            World_Routine_007(BH_AMERICA_OBJ_STAGE_6);
        }
        break;
    case BH_AMERICA_OBJ_STAGE_6:
        if (Render_Routine_013(BH_AMERICA_STAGE6_TILE_X, BH_AMERICA_STAGE6_TILE_Z, BH_AMERICA_STAGE6_RANGE) != 0) {
            World_Routine_007(BH_AMERICA_OBJ_STAGE_7);
        }
        break;
    case BH_AMERICA_OBJ_STAGE_7:
        if (Render_Routine_013(BH_AMERICA_STAGE7_TILE_X, BH_AMERICA_STAGE7_TILE_Z, BH_AMERICA_STAGE7_RANGE) != 0) {
            World_Routine_007(BH_AMERICA_OBJ_STAGE_8);
        }
        break;
    default:
        break;
    }
}

void America_Task_003(void) {
    gAmericaData_0035 += 1;
    if (gAmericaData_0035 == BH_AMERICA_CHURCH_INTRO_DELAY) {
        World_Routine_007(BH_AMERICA_OBJ_STAGE_1);
        Audio_SetMusicTrack(BH_AMERICA_MUSIC_TRACK_CHURCH);
        America_StartCutscene(NULL, BH_AMERICA_CUTSCENE_MODE_14, 0);
        World_ClearBitmaskPair(0, BH_AMERICA_FLAG_CHURCH_LOCK);
        gArenaWork_0001 = 0;
        gBhState_0006 = 0;
        America_Task_008();
        America_UnregisterOverlayTask(America_Task_003);
    }
}

void America_Task_004(void) {
    void *bld_raw = &gBhState_0015;
    BhAmericaBuildingSlot *buildings = bld_raw;
    void *btype_raw = &gArenaWork_0019;
    const BhAmericaBuildingTypeInfo *building_types = btype_raw;
    s32 total_kids = gBhState_0006 + (s32)buildings[BH_AMERICA_CHURCH_BUILDING_IDX].count_07;

    if ((s32)buildings[BH_AMERICA_CHURCH_GATE_IDX].count_07 >= BH_AMERICA_CHURCH_REQUIRED_KIDS) {
        World_ClearBitmaskPair(0, BH_AMERICA_FLAG_CHURCH_COMPLETE);
        World_ClearBitmaskPair(0, BH_AMERICA_FLAG_CHURCH_ACTIVE);
        America_UnregisterOverlayTask(America_Task_004);
        osSyncPrintf("Kids entered church\n");
    }
    if (total_kids < BH_AMERICA_CHURCH_REQUIRED_KIDS) {
        World_ClearBitmaskPair(0, BH_AMERICA_FLAG_CHURCH_ACTIVE);
        America_UnregisterOverlayTask(America_Task_004);
        osSyncPrintf("Kids failed to enter church\n");
    }
    buildings[BH_AMERICA_CHURCH_BUILDING_IDX].health =
        building_types[buildings[BH_AMERICA_CHURCH_BUILDING_IDX].type_id].max_health;
}

void America_Task_005(void) {
    gAmericaData_0035 = 0;
    America_RegisterOverlayTask(America_Task_003);
    America_RegisterOverlayTask(America_Task_004);
}

void America_Task_006(void) {
    World_SetBitmaskPair(0, BH_AMERICA_FLAG_CHURCH_AREA);
}

void America_Task_007(void) {
    World_SetBitmaskPair(0, BH_AMERICA_FLAG_CHURCH_AREA);
}

void America_Task_008(void) {
    void *bld_raw = &gBhState_0015;
    BhAmericaBuildingSlot *buildings = bld_raw;

    buildings[BH_AMERICA_CHURCH_BUILDING_IDX].flags_08 |= BH_AMERICA_BUILDING_FLAG_17;
}

void America_Task_009(void) {
    void *player_raw = America_AddrToPtr(gBhState_0019);
    const BhAmericaPlayerView *player = player_raw;

    if ((player != NULL) &&
        (player->type_id == BH_AMERICA_VEHICLE_TYPE_0A) &&
        (America_TestWorldFlag(0, BH_AMERICA_FLAG_PLAYER_SPECIAL) != 0)) {
        void *veh_types_raw = &gArenaWork_0017;
        BhAmericaVehicleTypeInfo *veh_types = veh_types_raw;

        if ((f64)player->speed_metric >= BH_AMERICA_SPEED_THRESHOLD) {
            veh_types[BH_AMERICA_VEHICLE_TYPE_0A].stat_3E = BH_AMERICA_STAT_3E_FAST;
            veh_types[BH_AMERICA_VEHICLE_TYPE_0A].stat_40 = BH_AMERICA_STAT_40_FAST;
            if ((gBhState_0017 % BH_AMERICA_TRAIL_TICK_MOD) == 0U) {
                (void)DestructiblesAnd_034(
                    player->pos_x,
                    player->pos_y,
                    player->pos_z,
                    BH_AMERICA_TRAIL_EFFECT_PARAM,
                    0,
                    NULL);
            }
        } else {
            veh_types[BH_AMERICA_VEHICLE_TYPE_0A].stat_3E = BH_AMERICA_STAT_3E_NORMAL;
            veh_types[BH_AMERICA_VEHICLE_TYPE_0A].stat_40 = BH_AMERICA_STAT_40_NORMAL;
        }
    }
}

void America_Task_010(s32 event_arg) {
    (void)event_arg;
    World_ClearBitmaskPair(0, BH_AMERICA_FLAG_BRIDGE_TRIGGER);
}

void America_Task_011(void) {
    u8 actor_idx = WorldGrid_016(BH_AMERICA_ACTOR_KIND_12);

    if (actor_idx != BH_AMERICA_ACTOR_INVALID) {
        void *actors_raw = &gBhState_0007;
        BhAmericaActorSlot *actors = actors_raw;
        BhAmericaCollisionEvent event = { 0 };
        void *event_raw = &event;
        s32 *event_words = event_raw;
        s16 ground_y = 0;

        gArenaWork_0016 = BH_AMERICA_SCRIPT_STATE_5D;
        gArenaWork_0006 = BH_AMERICA_CAM_MODE_2;
        (void)WeaponsAnd_001(BH_AMERICA_SPAWN_X, BH_AMERICA_SPAWN_Z, &ground_y);
        actors[actor_idx].pos_x = BH_AMERICA_SPAWN_X;
        actors[actor_idx].pos_z = BH_AMERICA_SPAWN_Z;
        actors[actor_idx].pos_y = (s16)(ground_y + BH_AMERICA_SPAWN_Y_OFFSET);
        actors[actor_idx].state_24 = BH_AMERICA_ACTOR_STATE_4;
        event.kind = BH_AMERICA_EVENT_KIND_3;
        event.actor_index = actor_idx;
        event.callback = America_Task_010;
        (void)TerrainCollision_044(event_words);
    }
}
