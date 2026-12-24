/* Siberia era mission tasks covering staged tower destruction, trigger callbacks, and the warrior battle sequence. */
#include "game_api.h"
#include "eras/era_siberia_ops.h"

STATIC_ASSERT(sizeof(EraSiberiaOpsBhSiberiaActor) == 0x50, "BhSiberiaActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhSiberiaVehicle) == 0x5C, "BhSiberiaVehicle must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhSiberiaBuilding) == 0x18, "BhSiberiaBuilding must be 0x18 bytes");
STATIC_ASSERT(offsetof(BhSiberiaBuilding, flags_0A) == 0x0A, "BhSiberiaBuilding.flags_0A must be at 0x0A");
STATIC_ASSERT(offsetof(BhSiberiaBuilding, health) == 0x0F, "BhSiberiaBuilding.health must be at 0x0F");
STATIC_ASSERT(offsetof(EraSiberiaOpsBhSiberiaPlayerView, timer_34) == 0x34, "BhSiberiaPlayerView.timer_34 must be at 0x34");
STATIC_ASSERT(offsetof(BhSiberiaCollisionEvent, param_09) == 0x09, "BhSiberiaCollisionEvent.param_09 must be at 0x09");

/* Returns the active player/vehicle record pointed to by gBhState_0019. */
static EraSiberiaOpsBhSiberiaPlayerView *Siberia_GetPlayer(void) {
    BhSiberiaAddrConv conv = { 0 };

    conv.addr = (uintptr_t)gBhState_0019;
    return conv.ptr;
}

/* Registers a per-frame overlay task via World_RegisterOverlayHook. */
static void Siberia_RegisterOverlayHook(BhSiberiaVoidFn hook_fn) {
    void *fn_raw = World_RegisterOverlayHook;
    BhSiberiaRegisterHookFn register_fn = fn_raw;

    (void)register_fn(hook_fn);
}

/* Unregisters a per-frame overlay task via World_Routine_002. */
static void Siberia_UnregisterOverlayHook(BhSiberiaVoidFn hook_fn) {
    void *fn_raw = World_Routine_002;
    BhSiberiaUnregisterHookFn unregister_fn = fn_raw;

    (void)unregister_fn(hook_fn);
}

/* Starts a scripted cutscene sequence via AlienHarvesters_035. */
static void Siberia_StartCutscene(BhSiberiaCutsceneCallbackFn callback, s16 mode, s32 flag) {
    void *fn_raw = AlienHarvesters_035;
    BhSiberiaStartCutsceneFn start_fn = fn_raw;

    start_fn(callback, mode, flag);
}

/* Advances the per-phase frame counter in gArenaWork_0049 and increments phase at limit. */
static void Siberia_AdvanceSeqStep(s16 limit) {
    s16 step = gArenaWork_0049;

    if (step >= limit) {
        gArenaWork_0049 = 0;
        gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);
    } else {
        gArenaWork_0049 = (s16)(step + 1);
    }
}

void Siberia_Task_024(void) {
    if (gArenaWork_0020 >= BH_SIBERIA_T24_START_TICK) {
        void *indices_raw = &gSiberiaData_0005;
        const s32 *target_buildings = indices_raw;
        void *bld_raw = &gBhState_0015;
        const BhSiberiaBuilding *buildings = bld_raw;
        s32 delay = 0;
        s32 i;

        for (i = 0; i < BH_SIBERIA_T24_TARGET_COUNT; i++) {
            if (delay < gArenaWork_0020) {
                Siberia_Task_015(
                    target_buildings[i],
                    (gArenaWork_0020 - delay) - BH_SIBERIA_T24_TIMER_BIAS,
                    BH_SIBERIA_T24_MAX_TICKS,
                    BH_SIBERIA_T24_STEP_INTERVAL,
                    &gSiberiaData_0006,
                    BH_SIBERIA_T24_SPARK_COUNT,
                    BH_SIBERIA_T24_DROP_START,
                    BH_SIBERIA_T24_DROP_STEP);
            }
            delay += BH_SIBERIA_T24_STAGGER_TICKS;
        }

        if ((buildings[BH_SIBERIA_BLDG_TOWER_A].health <= 0) &&
            (buildings[BH_SIBERIA_BLDG_TOWER_B].health <= 0) &&
            (buildings[BH_SIBERIA_BLDG_TOWER_C].health <= 0) &&
            (buildings[BH_SIBERIA_BLDG_TOWER_D].health <= 0)) {
            Siberia_UnregisterOverlayHook(Siberia_Task_024);
        }
    }
    gArenaWork_0020 = (s16)(gArenaWork_0020 + 1);
}

void Siberia_Task_025(void) {
    void *actors_raw = &gBhState_0007;
    EraSiberiaOpsBhSiberiaActor *actors = actors_raw;
    void *vehicles_raw = &gBhState_0011;
    BhSiberiaVehicle *vehicles = vehicles_raw;
    const u8 *active_actors = &gArenaWork_0069;
    EraSiberiaOpsBhSiberiaPlayerView *player;
    s32 i;

    Siberia_UnregisterOverlayHook(Siberia_Task_022);
    Audio_SetMusicTrack(BH_SIBERIA_MUSIC_TRACK_0B);
    gArenaWork_0020 = 0;
    Siberia_RegisterOverlayHook(Siberia_Task_024);
    Siberia_UnregisterOverlayHook(Siberia_Task_021);
    Siberia_StartCutscene(NULL, BH_SIBERIA_CUTSCENE_MODE_19, 0);

    for (i = 0; i < (s32)gArenaWork_0070; i++) {
        EraSiberiaOpsBhSiberiaActor *actor = &actors[active_actors[i]];

        if (actor->type_24 == BH_SIBERIA_ACTOR_TYPE_1B) {
            CameraAnd_064(&actor->pos_x);
            actor->state_2C = 1;
        }
    }

    player = Siberia_GetPlayer();
    if ((gSiberiaData_0043 != BH_SIBERIA_SLOT_NONE) &&
        ((player->flags_20 & BH_SIBERIA_PLAYER_FLAG_0800) != 0U) &&
        (player->vehicle_flag == 0U)) {
        WeaponsAnd_051(&vehicles[gSiberiaData_0043].pos_x);
        return;
    }

    player->flags_20 |= BH_SIBERIA_PLAYER_FLAG_0002;
    player->timer_34 = BH_SIBERIA_PLAYER_TIMER_5;
}

void Siberia_Task_026(void) {
}

void Siberia_Task_027(void *event_ptr) {
    BhSiberiaCollisionEvent *event = event_ptr;

    World_ClearBitmaskPair(0, (s32)event->param_09);
}

void Siberia_Task_028(s32 pos_x, s32 pos_z, s32 flag_bit) {
    u8 actor_idx = WorldGrid_016(BH_SIBERIA_ACTOR_SPAWN_KIND_24);

    if (actor_idx != BH_SIBERIA_ACTOR_INVALID) {
        void *actors_raw = &gBhState_0007;
        EraSiberiaOpsBhSiberiaActor *actors = actors_raw;
        EraSiberiaOpsBhSiberiaActor *actor = &actors[actor_idx];
        BhSiberiaCollisionEvent event = { 0 };
        void *event_raw = &event;
        s32 *event_words = event_raw;

        actor->pos_x = (s16)pos_x;
        actor->pos_z = (s16)pos_z;
        event.kind = BH_SIBERIA_EVENT_KIND_3;
        event.actor_idx = actor_idx;
        event.param_09 = (u8)flag_bit;
        event.callback = Siberia_Task_027;
        (void)TerrainCollision_044(event_words);
    }
}

void Siberia_Task_029(void) {
    void *bld_raw = &gBhState_0015;
    const BhSiberiaBuilding *buildings = bld_raw;

    Siberia_Task_028(
        (s32)buildings[BH_SIBERIA_BLDG_NODE_A].pos_x,
        (s32)buildings[BH_SIBERIA_BLDG_NODE_A].pos_z,
        BH_SIBERIA_FLAG_BIT_0E);
    Siberia_Task_028(
        (s32)buildings[BH_SIBERIA_BLDG_NODE_B].pos_x,
        (s32)buildings[BH_SIBERIA_BLDG_NODE_B].pos_z,
        BH_SIBERIA_FLAG_BIT_0F);
}

s32 Siberia_Task_030(void) {
    Audio_SetMusicTrack(BH_SIBERIA_MUSIC_TRACK_0D);
    osSyncPrintf("%d,%d\n", (s32)gArenaWork_0007, (s32)gArenaWork_0049);

    switch (gArenaWork_0007) {
    case BH_SIBERIA_SEQ_PHASE_WAIT:
        Siberia_AdvanceSeqStep(BH_SIBERIA_SEQ_WAIT_LIMIT);
        return 0;

    case BH_SIBERIA_SEQ_PHASE_TRIGGER:
        if (gArenaWork_0049 == BH_SIBERIA_SEQ_TRIGGER_TICK) {
            VehiclePhysics_156(BH_SIBERIA_SEQ_PHYSICS_ARG);
        }
        Siberia_AdvanceSeqStep(BH_SIBERIA_SEQ_STEP_LIMIT);
        return 0;

    case BH_SIBERIA_SEQ_PHASE_FADE_IN:
        gGameData_0005 = (s8)(gArenaWork_0049 * BH_SIBERIA_FADE_ALPHA_STEP);
        Siberia_AdvanceSeqStep(BH_SIBERIA_SEQ_STEP_LIMIT);
        return 0;

    case BH_SIBERIA_SEQ_PHASE_FADE_OUT:
        gGameData_0005 = (s8)(BH_SIBERIA_FADE_ALPHA_MAX - (gArenaWork_0049 * BH_SIBERIA_FADE_ALPHA_STEP));
        Siberia_AdvanceSeqStep(BH_SIBERIA_SEQ_STEP_LIMIT);
        return 0;

    case BH_SIBERIA_SEQ_PHASE_DONE:
        return 1;

    default:
        return 0;
    }
}

void Siberia_Task_031(void) {
    World_ClearBitmaskPair(0, BH_SIBERIA_FLAG_BIT_33);
    Siberia_StartCutscene(Siberia_Task_030, BH_SIBERIA_CUTSCENE_MODE_1E, 0);
}

void Siberia_Task_032(void) {
    gArenaWork_0020 = (s16)(gArenaWork_0020 + 1);
    if (gArenaWork_0020 == BH_SIBERIA_T32_COMPLETE_TICK) {
        Siberia_UnregisterOverlayHook(Siberia_Task_032);
        SceneAnd_069();
        World_Routine_007(BH_SIBERIA_STAGE_0B);
    }
}

void Siberia_Task_033(void) {
    void *bld_raw = &gBhState_0015;
    BhSiberiaBuilding *buildings = bld_raw;

    buildings[BH_SIBERIA_BLDG_WARRIOR_GATE].flags_0A &= BH_SIBERIA_WARRIOR_FLAG_MASK;
    osSyncPrintf("Killed all three warriors\n");
    gArenaWork_0020 = 0;
    Siberia_RegisterOverlayHook(Siberia_Task_032);
}

void Siberia_Task_034(void) {
    if (gSiberiaData_0051 == 0) {
        Siberia_UnregisterOverlayHook(Siberia_Task_034);
        Siberia_Task_033();
    } else if (gArenaWork_0020 >= BH_SIBERIA_T34_TIMEOUT_TICK) {
        Siberia_UnregisterOverlayHook(Siberia_Task_034);
        Siberia_Task_031();
    }

    if (gArenaWork_0020 == BH_SIBERIA_T34_CUTSCENE_TICK) {
        Siberia_StartCutscene(NULL, BH_SIBERIA_CUTSCENE_MODE_1D, 0);
    }

    gArenaWork_0020 = (s16)(gArenaWork_0020 + 1);
}

void Siberia_Task_035(s32 event_arg) {
    (void)event_arg;
    gSiberiaData_0051 -= 1;
}
