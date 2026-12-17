/* Greece era mission script dispatch, trigger/vehicle-lock sequences, timer countdowns, and target building monitors. */
#include "game_api.h"
#include "eras/era_greece_core.h"

STATIC_ASSERT(sizeof(BhGreeceVehicleSlot) == 0x5C, "BhGreeceVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhGreecePlayerView) == 0x5C, "BhGreecePlayerView must be 0x5C bytes");
STATIC_ASSERT(offsetof(BhGreecePlayerView, type_id) == 0x1A, "BhGreecePlayerView.type_id must be at 0x1A");
STATIC_ASSERT(offsetof(BhGreecePlayerView, flags_20) == 0x20, "BhGreecePlayerView.flags_20 must be at 0x20");
STATIC_ASSERT(sizeof(BhGreeceBuildingSlot) == 0x18, "BhGreeceBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(offsetof(BhGreeceBuildingSlot, health) == 0x0F, "BhGreeceBuildingSlot.health must be at 0x0F");
STATIC_ASSERT(sizeof(BhGreeceTask4State) == 4, "BhGreeceTask4State must be 4 bytes");
STATIC_ASSERT(offsetof(BhGreeceTask4State, vehicle_slot) == 2, "BhGreeceTask4State.vehicle_slot must be at 0x02");

static const u8 sGreeceTargetBuildings[BH_GREECE_TARGET_BLDG_COUNT] = {
    BH_GREECE_TARGET_BLDG_37,
    BH_GREECE_TARGET_BLDG_3F,
    BH_GREECE_TARGET_BLDG_39,
    BH_GREECE_TARGET_BLDG_3E
};

/* Converts a 32-bit guest virtual address stored in a global into a pointer without casts. */
static void *Greece_AddrToPtr(u32 addr) {
    BhGreeceAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a pointer into a 32-bit signed address integer without pointer casts. */
static s32 Greece_EncodeAddress(void *target) {
    BhGreeceAddrConv conv = { 0 };

    conv.ptr = target;
    return (s32)conv.addr;
}

/* Invokes BhWorld_TestBitmaskPair with its real two-argument signature. */
static s32 Greece_TestWorldFlag(s32 high_word, s32 bit_index) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhGreeceBitmaskTestFn test_fn = fn_raw;

    return test_fn(high_word, bit_index);
}

/* Invokes AlienHarvesters_035 with its cutscene callback, mode, and flag parameters. */
static void Greece_StartCutscene(BhGreeceCutsceneCallbackFn callback, s16 mode, s32 flag) {
    void *fn_raw = AlienHarvesters_035;
    BhGreeceStartCutsceneFn start_fn = fn_raw;

    start_fn(callback, mode, flag);
}

/* Registers a per-frame overlay task via World_RegisterOverlayHook. */
static void Greece_RegisterOverlayTask(BhGreeceVoidFn task_fn) {
    void *fn_raw = World_RegisterOverlayHook;
    BhGreeceRegisterHookFn register_fn = fn_raw;

    (void)register_fn(task_fn);
}

/* Unregisters a per-frame overlay task via World_Routine_002. */
static void Greece_UnregisterOverlayTask(BhGreeceVoidFn task_fn) {
    void *fn_raw = World_Routine_002;
    BhGreeceUnregisterHookFn unregister_fn = fn_raw;

    (void)unregister_fn(task_fn);
}

void Greece_DispatchScriptOp(s16 op_id, s32 op_arg) {
    (void)op_arg;

    if ((op_id >= 0) && (op_id < BH_GREECE_OP_TABLE_COUNT)) {
        void *table_raw = &gGreeceData_0002;
        BhGreeceVoidFn *op_table = table_raw;

        op_table[op_id]();
        return;
    }

    switch (op_id) {
    case BH_GREECE_OP_CUTSCENE_HARVESTERS_A:
        Greece_StartCutscene(AlienHarvesters_045, BH_GREECE_CUTSCENE_MODE_4, 0);
        return;
    case BH_GREECE_OP_CUTSCENE_HARVESTERS_B:
        Greece_StartCutscene(AlienHarvesters_046, BH_GREECE_CUTSCENE_MODE_0, 1);
        return;
    case BH_GREECE_OP_CUTSCENE_TASK_18:
        Greece_StartCutscene(Greece_Task_018, BH_GREECE_CUTSCENE_MODE_5, 1);
        return;
    case BH_GREECE_OP_TASK_22:
        (void)Greece_Task_022();
        return;
    case BH_GREECE_OP_TASK_23:
        Greece_Task_023();
        return;
    case BH_GREECE_OP_TASK_24:
        Greece_Task_024();
        return;
    case BH_GREECE_OP_TASK_21:
        Greece_Task_021();
        return;
    case BH_GREECE_OP_ADVANCE_OBJECTIVE:
        World_Routine_006();
        return;
    default:
        osSyncPrintf("Unwritten Greece Function %d\n", (s32)op_id);
        return;
    }
}

void Greece_Task_001(void) {
    if (Greece_TestWorldFlag(0, BH_GREECE_FLAG_17) != 0) {
        World_SetBitmaskPair(0, BH_GREECE_FLAG_17);
    }
    if (Greece_TestWorldFlag(0, BH_GREECE_FLAG_19) != 0) {
        World_SetBitmaskPair(0, BH_GREECE_FLAG_19);
    }
    if (Greece_TestWorldFlag(0, BH_GREECE_FLAG_1A) != 0) {
        World_SetBitmaskPair(0, BH_GREECE_FLAG_1A);
    }
    if (Greece_TestWorldFlag(0, BH_GREECE_FLAG_0F) != 0) {
        gBhState_0045 = BH_GREECE_STATE_45_VALUE;
    }
    if (Greece_TestWorldFlag(0, BH_GREECE_FLAG_0B) == 0) {
        Greece_RegisterOverlayTask(Greece_Task_002);
    }
}

void Greece_Task_002(void) {
    void *player_raw = Greece_AddrToPtr(gBhState_0019);
    const BhGreecePlayerView *player = player_raw;

    if (Greece_TestWorldFlag(0, BH_GREECE_FLAG_0B) != 0) {
        Greece_UnregisterOverlayTask(Greece_Task_002);
    }
    if (Render_Routine_013(BH_GREECE_TRIGGER_TILE_X, BH_GREECE_TRIGGER_TILE_Z, BH_GREECE_TRIGGER_RANGE) != 0) {
        Comms_Routine_027(BH_GREECE_COMM_MSG_100);
        Greece_UnregisterOverlayTask(Greece_Task_002);
    }
    if ((player != NULL) && (player->type_id != 0U)) {
        Greece_UnregisterOverlayTask(Greece_Task_002);
    }
}

void Greece_Task_003(void) {
    Core_Routine_007(Greece_EncodeAddress(&gGreeceData_0001));
}

void Greece_Task_004(void) {
    void *state_raw = &gGreeceData_0019;
    BhGreeceTask4State *state = state_raw;
    void *player_raw = Greece_AddrToPtr(gBhState_0019);
    const BhGreecePlayerView *player = player_raw;
    void *veh_raw = &gBhState_0011;
    const BhGreeceVehicleSlot *vehicles = veh_raw;
    const BhGreeceVehicleSlot *player_slot = player_raw;
    void *slot_flags_raw = &gArenaWork_0056;
    u8 *slot_flags = slot_flags_raw;

    if (state->timer < BH_GREECE_TASK4_TIMER_MAX) {
        state->timer += 1;
    }

    if ((gBhState_0043 != BH_GREECE_TASK4_PHASE_CLEANUP) &&
        (gBhState_0043 != BH_GREECE_TASK4_PHASE_EXIT_WAIT) &&
        (gBhState_0043 != BH_GREECE_TASK4_PHASE_ABORT)) {
        u8 player_type = player->type_id;

        if (player_type == BH_GREECE_PLAYER_TYPE_2) {
            gBhState_0043 = BH_GREECE_TASK4_PHASE_CLEANUP;
            state->timer = 0;
        } else if ((player_type != BH_GREECE_PLAYER_TYPE_3) &&
                   (state->timer >= BH_GREECE_TASK4_TIMEOUT)) {
            gBhState_0043 = BH_GREECE_TASK4_PHASE_CLEANUP;
            state->timer = 0;
            slot_flags[state->vehicle_slot] = BH_GREECE_SLOT_FLAG_DISABLED;
        }
    }

    switch (gBhState_0043) {
    case BH_GREECE_TASK4_PHASE_INIT:
        if (state->timer == 1) {
            state->vehicle_slot = (s16)(player_slot - vehicles);
        }
        if (state->timer == BH_GREECE_TASK4_INIT_MSG_TICK) {
            Comms_Routine_027(BH_GREECE_COMM_MSG_E8);
            gBhState_0045 = BH_GREECE_STATE_45_VALUE;
        }
        if ((player->flags_20 & BH_GREECE_PLAYER_FLAG_ACTIVE) != 0U) {
            gBhState_0043 = BH_GREECE_TASK4_PHASE_1;
            state->timer = 0;
        }
        break;
    case BH_GREECE_TASK4_PHASE_1:
        if (state->timer == BH_GREECE_TASK4_STEP_DELAY) {
            Comms_Routine_027(BH_GREECE_COMM_MSG_E9);
            gBhState_0043 = BH_GREECE_TASK4_PHASE_2;
        }
        break;
    case BH_GREECE_TASK4_PHASE_2:
        state->timer = 0;
        if ((player->flags_20 & BH_GREECE_PLAYER_FLAG_ACTIVE) == 0U) {
            gBhState_0043 = BH_GREECE_TASK4_PHASE_8;
        }
        break;
    case BH_GREECE_TASK4_PHASE_8:
        if ((player->flags_20 & BH_GREECE_PLAYER_FLAG_ACTIVE) != 0U) {
            gBhState_0043 = BH_GREECE_TASK4_PHASE_2;
        }
        break;
    case BH_GREECE_TASK4_PHASE_3:
        Comms_Routine_027(BH_GREECE_COMM_MSG_EA);
        gBhState_0043 = BH_GREECE_TASK4_PHASE_2;
        break;
    case BH_GREECE_TASK4_PHASE_4:
        if (state->timer == BH_GREECE_TASK4_STEP_DELAY) {
            gBhState_0043 = BH_GREECE_TASK4_PHASE_CLEANUP;
            state->timer = 0;
        }
        break;
    case BH_GREECE_TASK4_PHASE_ABORT:
        if (state->timer == 1) {
            slot_flags[state->vehicle_slot] = BH_GREECE_SLOT_FLAG_DISABLED;
        }
        if (state->timer == BH_GREECE_TASK4_STEP_DELAY) {
            Comms_Routine_027(BH_GREECE_COMM_MSG_EB);
        }
        if ((player->flags_20 & BH_GREECE_PLAYER_FLAG_ACTIVE) == 0U) {
            gBhState_0043 = BH_GREECE_TASK4_PHASE_EXIT_WAIT;
            state->timer = 0;
        }
        break;
    case BH_GREECE_TASK4_PHASE_EXIT_WAIT:
        if (player->type_id != BH_GREECE_PLAYER_TYPE_3) {
            gBhState_0043 = BH_GREECE_TASK4_PHASE_CLEANUP;
            state->timer = 0;
        }
        break;
    case BH_GREECE_TASK4_PHASE_CLEANUP:
        if (state->timer == BH_GREECE_TASK4_STEP_DELAY) {
            Comms_Routine_027(BH_GREECE_COMM_MSG_EC);
            Greece_UnregisterOverlayTask(Greece_Task_004);
            World_ClearBitmaskPair(0, BH_GREECE_FLAG_1E);
            gArenaWork_0031 = (s32)((u32)gArenaWork_0031 & ~BH_GREECE_ARENA_FLAG_22);
            state->timer = 0;
        }
        break;
    default:
        break;
    }
}

void Greece_Task_005(void) {
    gBhState_0043 = BH_GREECE_TASK4_PHASE_INIT;
    gGreeceData_0019 = 0;
    Greece_RegisterOverlayTask(Greece_Task_004);
}

s32 Greece_Task_006(void) {
    gBhState_0050 = (s16)(gBhState_0050 - BH_GREECE_TIMER_STEP);
    if (gBhState_0050 < BH_GREECE_TIMER_MIN_THRESHOLD) {
        gBhState_0050 = BH_GREECE_TIMER_MIN_VALUE;
        World_SetBitmaskPair(0, BH_GREECE_FLAG_2A);
        return 1;
    }
    return 0;
}

void Greece_Task_007(void) {
    World_ClearBitmaskPair(0, BH_GREECE_FLAG_2A);
    gBhState_0050 = BH_GREECE_TIMER_INIT_VALUE;
    Greece_StartCutscene(Greece_Task_006, BH_GREECE_CUTSCENE_MODE_1, 1);
    Audio_SetMusicTrack(BH_GREECE_MUSIC_TRACK_1);
    gArenaWork_0001 = 0;
}

void Greece_Task_008(void) {
    void *bld_raw = &gBhState_0015;
    const BhGreeceBuildingSlot *buildings = bld_raw;
    s16 countdown = (s16)(BH_GREECE_COUNTDOWN_BASE - (s32)gBhState_0042);

    if ((countdown < BH_GREECE_COUNTDOWN_SHOW_THRESHOLD) &&
        (gGreeceData_0020 >= BH_GREECE_COUNTDOWN_DELAY)) {
        SceneAnd_014((u16)countdown);
    }
    if (gGreeceData_0020 < BH_GREECE_COUNTDOWN_DELAY) {
        gGreeceData_0020 += 1;
    }
    if ((countdown == 0) ||
        ((buildings[BH_GREECE_TARGET_BLDG_37].health <= 0) &&
         (buildings[BH_GREECE_TARGET_BLDG_3F].health <= 0) &&
         (buildings[BH_GREECE_TARGET_BLDG_39].health <= 0) &&
         (buildings[BH_GREECE_TARGET_BLDG_3E].health <= 0))) {
        Greece_UnregisterOverlayTask(Greece_Task_008);
    }
}

void Greece_Task_009(void) {
    Greece_UnregisterOverlayTask(Greece_Task_008);
    World_Routine_007(BH_GREECE_OBJ_STAGE_5);
}

void Greece_Task_010(void) {
    s32 i;

    for (i = 0; i < BH_GREECE_TARGET_BLDG_COUNT; i++) {
        VehiclePhysics_155(sGreeceTargetBuildings[i]);
    }
    gGreeceData_0020 = 0;
    Greece_RegisterOverlayTask(Greece_Task_008);
}

void Greece_Task_011(void) {
    const u32 target_flags[BH_GREECE_TARGET_BLDG_COUNT] = {
        gBhState_0046,
        gBhState_0049,
        gBhState_0047,
        gBhState_0048
    };
    s32 i;

    for (i = 0; i < BH_GREECE_TARGET_BLDG_COUNT; i++) {
        if ((target_flags[i] & BH_GREECE_BLDG_FLAG_10000) != 0U) {
            VehiclePhysics_156((s32)sGreeceTargetBuildings[i]);
            TerrainCollision_038(BH_GREECE_COLLISION_PARAM_3);
        }
    }
    Greece_UnregisterOverlayTask(Greece_Task_008);
    World_Routine_007(BH_GREECE_OBJ_STAGE_5);
}
