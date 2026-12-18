/* Comet era mission stage setup, four-point nuke detonation cutscenes, world flag triggers, and boss/vehicle reset helpers. */
#include "game_api.h"
#include "eras/era_comet_helpers.h"

STATIC_ASSERT(sizeof(BhCometSequenceState) == 4, "BhCometSequenceState must be 4 bytes");
STATIC_ASSERT(sizeof(BhCometFogRangeEntry) == 4, "BhCometFogRangeEntry must be 4 bytes");
STATIC_ASSERT(sizeof(BhCometVehicleSlot) == 0x5C, "BhCometVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(offsetof(BhCometVehicleSlot, flags_20) == 0x20, "BhCometVehicleSlot.flags_20 must be at 0x20");

/* Registers a per-frame overlay task via World_RegisterOverlayHook using its real function-pointer ABI. */
static void Comet_RegisterOverlayTask(BhCometVoidFn task_fn) {
    void *fn_raw = World_RegisterOverlayHook;
    BhCometRegisterHookFn register_fn = fn_raw;

    (void)register_fn(task_fn);
}

/* Invokes BhWorld_TestBitmaskPair with its real two-argument signature. */
static s32 Comet_TestWorldFlag(s32 group_idx, s32 bit_idx) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhCometBitmaskTestFn test_fn = fn_raw;

    return test_fn(group_idx, bit_idx);
}

/* Invokes AlienHarvesters_035 with its real cutscene-callback, mode, and flag parameters. */
static void Comet_StartCutscene(BhCometCutsceneCallbackFn callback, s16 mode, s32 flag) {
    void *fn_raw = AlienHarvesters_035;
    BhCometStartCutsceneFn start_fn = fn_raw;

    start_fn(callback, mode, flag);
}

/* Runs the shared 3-phase nuke detonation cutscene sequence at (world_x, world_z) for effect slot fx_slot. */
static s32 Comet_StepNukeCutscene(s16 world_x, s16 world_z, s16 fx_slot) {
    void *seq_raw = &gArenaWork_0007;
    BhCometSequenceState *seq = seq_raw;
    void *fog_raw = &gBhConst_0009;
    const BhCometFogRangeEntry *fog_table = fog_raw;
    s16 tick;

    switch (seq->phase) {
    case BH_COMET_NUKE_PHASE_FOG_WAIT:
        gBhConst_0003 = BH_COMET_CUTSCENE_FOG_FAR;
        tick = seq->timer;
        seq->timer = (s16)(tick + 1);
        if (tick >= BH_COMET_NUKE_WAIT_TICKS) {
            seq->timer = 0;
            seq->phase = (s16)(seq->phase + 1);
        }
        break;

    case BH_COMET_NUKE_PHASE_DETONATE:
        tick = seq->timer;
        if (tick == BH_COMET_NUKE_TRIGGER_TICK) {
            s16 ground_y = (s16)(PlayerControl_012(world_x, world_z) >> BH_COMET_TERRAIN_HEIGHT_SHIFT);

            HudAnd_110(world_x, ground_y, world_z, BH_COMET_NUKE_EFFECT_PARAM);
            Comet_Task_002(fx_slot);
            tick = seq->timer;
        }
        seq->timer = (s16)(tick + 1);
        if (tick >= BH_COMET_NUKE_END_TICKS) {
            seq->timer = 0;
            seq->phase = (s16)(seq->phase + 1);
        }
        break;

    case BH_COMET_NUKE_PHASE_DONE:
        gBhConst_0003 = fog_table[gBhState_0004 - 1].far_dist;
        return 1;

    default:
        break;
    }

    return 0;
}

/* Starts a detonation cutscene if world_flag is clear, then clears world_flag. */
static void Comet_TriggerNukeCutscene(BhCometCutsceneCallbackFn callback, s16 mode, s32 world_flag) {
    if (Comet_TestWorldFlag(0, world_flag) == 0) {
        Comet_StartCutscene(callback, mode, 1);
    }
    World_ClearBitmaskPair(0, world_flag);
}

void Comet_Task_012(void) {
    gBhState_0027 = BH_COMET_STAGE_5;
    gCometData_0060 = 0;
    Comet_RegisterOverlayTask(Comet_Task_007);
}

s32 Comet_Task_013(void) {
    return Comet_StepNukeCutscene(BH_COMET_NUKE_X_POS, BH_COMET_NUKE_Z_NEG, gCometData_0057);
}

void Comet_Task_014(void) {
    Comet_TriggerNukeCutscene(Comet_Task_013, BH_COMET_CUTSCENE_MODE_1F, BH_COMET_NUKE_FLAG_30);
}

s32 Comet_Task_015(void) {
    return Comet_StepNukeCutscene(BH_COMET_NUKE_X_POS, BH_COMET_NUKE_Z_POS, gCometData_0055);
}

void Comet_Task_016(void) {
    Comet_TriggerNukeCutscene(Comet_Task_015, BH_COMET_CUTSCENE_MODE_20, BH_COMET_NUKE_FLAG_2E);
}

s32 Comet_Task_017(void) {
    return Comet_StepNukeCutscene(BH_COMET_NUKE_X_NEG, BH_COMET_NUKE_Z_POS, gCometData_0054);
}

void Comet_Task_018(void) {
    Comet_TriggerNukeCutscene(Comet_Task_017, BH_COMET_CUTSCENE_MODE_21, BH_COMET_NUKE_FLAG_2D);
}

s32 Comet_Task_019(void) {
    return Comet_StepNukeCutscene(BH_COMET_NUKE_X_NEG, BH_COMET_NUKE_Z_NEG, gCometData_0056);
}

void Comet_Task_020(void) {
    Comet_TriggerNukeCutscene(Comet_Task_019, BH_COMET_CUTSCENE_MODE_22, BH_COMET_NUKE_FLAG_2F);
}

void Comet_Task_021(void) {
    World_SetBitmaskPair(0, BH_COMET_WORLD_FLAG_0A);
    World_SetBitmaskPair(0, BH_COMET_WORLD_FLAG_0B);
}

void Comet_Task_022(void) {
    BhCometAddrConv conv = { 0 };
    BhCometVehicleSlot *boss_slot;

    conv.addr = (uintptr_t)gGameData_0007;
    boss_slot = conv.vehicle;
    if ((boss_slot->flags_20 & BH_COMET_VEHICLE_ACTIVE_FLAG) != 0U) {
        AlienHarvesters_112(conv.pos_ptr, BH_COMET_BOSS_RESET_X);
        AlienHarvesters_113(conv.pos_ptr, BH_COMET_BOSS_RESET_Y);
        AlienHarvesters_114(conv.pos_ptr, BH_COMET_BOSS_RESET_Z);
        AlienHarvesters_133(0, BH_COMET_PLAYER_VEHICLE_ID);
        (void)AlienHarvesters_137(0);
    }

    World_SetBitmaskPair(0, BH_COMET_WORLD_FLAG_0E);
    World_SetBitmaskPair(0, BH_COMET_WORLD_FLAG_0F);
    World_SetBitmaskPair(0, BH_COMET_WORLD_FLAG_10);
    World_SetBitmaskPair(0, BH_COMET_WORLD_FLAG_28);
    Comms_Routine_027(BH_COMET_DIALOGUE_D3);
    World_ClearBitmaskPair(0, BH_COMET_WORLD_FLAG_29);
    World_ClearBitmaskPair(0, BH_COMET_WORLD_FLAG_2A);

    if ((gBhState_0037 & BH_COMET_BUILDING_ACTIVE_BIT) != 0U) {
        VehiclePhysics_156(BH_COMET_BUILDING_F6);
    }
    if ((gBhState_0036 & BH_COMET_BUILDING_ACTIVE_BIT) != 0U) {
        VehiclePhysics_156(BH_COMET_BUILDING_65);
    }
}

void Comet_Task_023(void) {
    World_SetBitmaskPair(0, BH_COMET_WORLD_FLAG_0D);
}
