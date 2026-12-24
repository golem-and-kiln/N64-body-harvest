/* Siberia era demolition sequence hooks, snowbeast spawn helper, and building rescue triggers. */
#include "game_api.h"
#include "eras/era_siberia_helpers.h"

STATIC_ASSERT(sizeof(EraSiberiaHelpersBhSiberiaActor) == 0x50, "BhSiberiaActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(EraSiberiaHelpersBhSiberiaBuildingSlot) == 0x18, "BhSiberiaBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(EraSiberiaHelpersBhSiberiaVehicleSlot) == 0x5C, "BhSiberiaVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhSiberiaSequenceState) == 4, "BhSiberiaSequenceState must be 4 bytes");

/* Converts a 32-bit guest virtual address into a generic pointer without pointer casts. */
static void *Siberia_AddrToPtr(u32 addr) {
    BhSiberiaAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Registers a per-frame overlay task via World_RegisterOverlayHook using its real function-pointer ABI. */
static void Siberia_RegisterOverlayTask(BhSiberiaVoidFn task_fn) {
    void *fn_raw = World_RegisterOverlayHook;
    BhSiberiaRegisterHookFn register_fn = fn_raw;

    (void)register_fn(task_fn);
}

/* Unregisters a per-frame overlay task via World_Routine_002 using its real function-pointer ABI. */
static void Siberia_UnregisterOverlayTask(BhSiberiaVoidFn task_fn) {
    void *fn_raw = World_Routine_002;
    BhSiberiaUnregisterHookFn unregister_fn = fn_raw;

    (void)unregister_fn(task_fn);
}

/* Starts a cutscene sequence via AlienHarvesters_035 with its full 3-argument signature. */
static void Siberia_StartCutscene(BhSiberiaCutsceneFn callback, s16 mode, s32 flag) {
    void *fn_raw = AlienHarvesters_035;
    BhSiberiaStartCutsceneFn start_fn = fn_raw;

    start_fn(callback, mode, flag);
}

/* Updates grid tracking for a spawned actor via WorldGrid_056(u8). */
static void Siberia_UpdateActorGrid(u8 actor_idx) {
    void *fn_raw = WorldGrid_056;
    BhSiberiaActorGridFn update_fn = fn_raw;

    update_fn(actor_idx);
}

/* Extracts the 16-bit N64 yaw angle from a building slot's 2-bit quadrant orientation. */
static u16 Siberia_BuildingAngle(const EraSiberiaHelpersBhSiberiaBuildingSlot *bld) {
    return (u16)((bld->flags_08 << BH_SIBERIA_BLD_ROT_SHIFT) & 0xFFFFU);
}

/* Advances a sequence phase timer and resets to the next phase once limit frames have passed. */
static void Siberia_StepPhaseTimer(BhSiberiaSequenceState *seq, s16 limit) {
    s16 tick = seq->timer;

    seq->timer = (s16)(tick + 1);
    if (tick >= limit) {
        seq->timer = 0;
        seq->phase = (s16)(seq->phase + 1);
    }
}

/* Returns non-zero if bld_idx is one of the four Siberia rescue buildings. */
static s32 Siberia_IsRescueBuilding(s16 bld_idx) {
    return (bld_idx == BH_SIBERIA_RESCUE_BLD_B) || (bld_idx == BH_SIBERIA_RESCUE_BLD_C) ||
           (bld_idx == BH_SIBERIA_RESCUE_BLD_A) || (bld_idx == BH_SIBERIA_RESCUE_BLD_D);
}

void Siberia_Task_012(void) {
    Siberia_RegisterOverlayTask(Siberia_Task_011);
}

void Siberia_Task_013(void) {
    u8 actor_idx = WorldGrid_016(BH_SIBERIA_ACTOR_SNOWBEAST);

    if (actor_idx != BH_SIBERIA_SLOT_NONE) {
        void *actors_raw = &gBhState_0007;
        EraSiberiaHelpersBhSiberiaActor *actors = actors_raw;
        void *bld_raw = &gBhState_0015;
        const EraSiberiaHelpersBhSiberiaBuildingSlot *buildings = bld_raw;
        EraSiberiaHelpersBhSiberiaActor *actor = &actors[actor_idx];
        const EraSiberiaHelpersBhSiberiaBuildingSlot *target_bld = &buildings[BH_SIBERIA_T16_BLD_IDX];

        osSyncPrintf("Add snowbeast\n", (s32)actor_idx);
        actor->pos_x = (s16)(target_bld->pos_x + BH_SIBERIA_SNOWBEAST_X_OFF);
        actor->rot_0E = 0;
        actor->pos_z = target_bld->pos_z;
        Siberia_UpdateActorGrid(actor_idx);
    }
}

void Siberia_Task_014(s32 bld_idx, void *offset_raw) {
    void *bld_raw = &gBhState_0015;
    const EraSiberiaHelpersBhSiberiaBuildingSlot *buildings = bld_raw;
    const EraSiberiaHelpersBhSiberiaBuildingSlot *bld = &buildings[bld_idx];
    const Vec3s *offset = offset_raw;
    s16 bld_x = bld->pos_x;
    s16 bld_y = bld->pos_y;
    s16 bld_z = bld->pos_z;
    s16 off_x = offset->x;
    s16 off_z = offset->z;
    u16 rand_scale_raw;
    u8 fx_variant;

    VehiclePhysics_121((s16)(bld->flags_08 & BH_SIBERIA_BLD_ROT_QUAD_MASK), &off_x, &off_z);
    rand_scale_raw = (u16)Core_Routine_037();
    fx_variant = (u8)(Core_Routine_037() & 1);
    (void)DestructiblesAnd_034(
        (s16)(off_x + bld_x),
        (s16)(offset->y + bld_y),
        (s16)(off_z + bld_z),
        (u16)(((s32)rand_scale_raw % BH_SIBERIA_BLAST_SCALE_MOD) + BH_SIBERIA_BLAST_SCALE_BASE),
        fx_variant,
        NULL
    );
}

void Siberia_Task_015(s32 bld_idx, s32 tick, s32 destroy_tick, s32 burst_interval,
                      void *offsets_raw, s32 offset_count, s32 sink_start_tick, s32 sink_step_y) {
    void *bld_raw = &gBhState_0015;
    EraSiberiaHelpersBhSiberiaBuildingSlot *buildings = bld_raw;
    EraSiberiaHelpersBhSiberiaBuildingSlot *bld = &buildings[bld_idx];
    Vec3s *offsets = offsets_raw;

    if ((tick >= destroy_tick) && (bld->state_0F > 0)) {
        VehiclePhysics_156(bld_idx & 0xFF);
    } else if (destroy_tick == (tick + BH_SIBERIA_BIG_BANG_LEAD_TICKS)) {
        s32 i;

        osSyncPrintf("big bang\n");
        for (i = 0; i < offset_count; i++) {
            Siberia_Task_014(bld_idx, &offsets[i]);
        }
    } else if ((tick % burst_interval) == 0) {
        osSyncPrintf("little bang\n");
        Siberia_Task_014(bld_idx, &offsets[Core_Routine_037() % offset_count]);
    }

    if (sink_start_tick < tick) {
        bld->pos_y = (s16)(bld->pos_y - sink_step_y);
    }
}

void Siberia_Task_016(void) {
    if (gArenaWork_0020 >= BH_SIBERIA_T16_START_TICK) {
        Siberia_Task_015(
            BH_SIBERIA_T16_BLD_IDX,
            gArenaWork_0020 - BH_SIBERIA_T16_TICK_BIAS,
            BH_SIBERIA_T16_DESTROY_TICK,
            BH_SIBERIA_T16_BURST_INTERVAL,
            &gSiberiaData_0003,
            BH_SIBERIA_T16_OFFSET_COUNT,
            BH_SIBERIA_T16_SINK_START_TICK,
            BH_SIBERIA_T16_SINK_STEP_Y
        );
        if (gBhState_0066 <= 0) {
            Siberia_UnregisterOverlayTask(Siberia_Task_016);
            Siberia_Task_013();
        }
    }
    gArenaWork_0020 = (s16)(gArenaWork_0020 + 1);
}

void Siberia_Task_017(void) {
    Audio_SetMusicTrack(BH_SIBERIA_MUSIC_TRACK_0A);
    WaveAnd_045(
        BH_SIBERIA_WAVE_SCALE_ONE,
        BH_SIBERIA_WAVE_PARAM_40,
        BH_SIBERIA_WAVE_PARAM_70,
        BH_SIBERIA_WAVE_PARAM_50
    );
    gArenaWork_0020 = 0;
    Siberia_StartCutscene(NULL, BH_SIBERIA_CUTSCENE_MODE_17, 0);
    Siberia_RegisterOverlayTask(Siberia_Task_016);
}

s32 Siberia_Task_018(void) {
    void *seq_raw = &gArenaWork_0007;
    BhSiberiaSequenceState *seq = seq_raw;

    switch (seq->phase) {
    case BH_SIBERIA_SEQ_PHASE_INTRO_WAIT:
        Siberia_StepPhaseTimer(seq, BH_SIBERIA_SEQ_INTRO_TICKS);
        return 0;

    case BH_SIBERIA_SEQ_PHASE_BLAST_SINK:
        if (seq->timer == BH_SIBERIA_SEQ_WEAPON_TICK) {
            WeaponsAnd_053(&gBhState_0060, (s16)(gBhState_0061 * 2));
        }
        Siberia_Task_015(
            BH_SIBERIA_T18_BLD_IDX,
            gArenaWork_0020,
            BH_SIBERIA_T18_DESTROY_TICK,
            BH_SIBERIA_T18_BURST_INTERVAL,
            &gSiberiaData_0004,
            BH_SIBERIA_T18_OFFSET_COUNT,
            BH_SIBERIA_T18_SINK_START_TICK,
            BH_SIBERIA_T18_SINK_STEP_Y
        );
        gArenaWork_0020 = (s16)(gArenaWork_0020 + 1);
        Siberia_StepPhaseTimer(seq, BH_SIBERIA_SEQ_BLAST_TICKS);
        return 0;

    case BH_SIBERIA_SEQ_PHASE_FADE_IN:
        if (seq->timer == BH_SIBERIA_SEQ_HUD_TICK) {
            void *bld_raw = &gBhState_0015;
            const EraSiberiaHelpersBhSiberiaBuildingSlot *buildings = bld_raw;
            const EraSiberiaHelpersBhSiberiaBuildingSlot *bld = &buildings[BH_SIBERIA_T18_BLD_IDX];
            s16 bld_x = bld->pos_x;
            s16 bld_z = bld->pos_z;
            s16 ground_y = (s16)((PlayerControl_012(bld_x, bld_z) / 256) + BH_SIBERIA_SEQ_HUD_Y_OFFSET);

            HudAnd_110(bld_x, ground_y, bld_z, BH_SIBERIA_SEQ_HUD_PARAM_7);
        }
        gGameData_0005 = (s8)(seq->timer * BH_SIBERIA_SEQ_FADE_STEP);
        Siberia_StepPhaseTimer(seq, BH_SIBERIA_SEQ_FADE_TICKS);
        return 0;

    case BH_SIBERIA_SEQ_PHASE_FADE_HOLD:
        gGameData_0005 = BH_SIBERIA_SEQ_FADE_OPAQUE;
        Siberia_StepPhaseTimer(seq, BH_SIBERIA_SEQ_HOLD_TICKS);
        return 0;

    case BH_SIBERIA_SEQ_PHASE_FADE_OUT:
        gGameData_0005 = (s8)((seq->timer * (-BH_SIBERIA_SEQ_FADE_STEP)) + BH_SIBERIA_SEQ_FADE_MAX);
        Siberia_StepPhaseTimer(seq, BH_SIBERIA_SEQ_FADE_TICKS);
        return 0;

    case BH_SIBERIA_SEQ_PHASE_DONE:
        return 1;

    default:
        return 0;
    }
}

void Siberia_Task_019(void) {
    Audio_SetMusicTrack(BH_SIBERIA_MUSIC_TRACK_0E);
    WaveAnd_045(
        BH_SIBERIA_WAVE_SCALE_ONE,
        BH_SIBERIA_WAVE_PARAM_40,
        BH_SIBERIA_WAVE_PARAM_70,
        BH_SIBERIA_WAVE_PARAM_50
    );
    gArenaWork_0020 = 0;
    Siberia_StartCutscene(Siberia_Task_018, BH_SIBERIA_CUTSCENE_MODE_18, 0);
    World_SetBitmaskPair(0, BH_SIBERIA_WORLD_FLAG_18);
}

void Siberia_Task_020(void) {
    TerrainCollision_038((u8)gArenaWork_0064);
}

void Siberia_Task_021(void) {
    if ((gBhState_0017 & BH_SIBERIA_TICK_MASK_1F) == 0U) {
        u8 actor_idx = TerrainCollision_028(gSiberiaData_0049);

        if (actor_idx != BH_SIBERIA_SLOT_NONE) {
            void *actors_raw = &gBhState_0007;
            EraSiberiaHelpersBhSiberiaActor *actors = actors_raw;
            void *bld_raw = &gBhState_0015;
            const EraSiberiaHelpersBhSiberiaBuildingSlot *buildings = bld_raw;
            EraSiberiaHelpersBhSiberiaActor *actor = &actors[actor_idx];
            const EraSiberiaHelpersBhSiberiaBuildingSlot *bld = &buildings[gSiberiaData_0048];
            u16 angle = Siberia_BuildingAngle(bld);
            s16 cos_x;
            s16 sin_x;
            s32 off_x;
            s16 sin_z;
            s16 cos_z;
            s32 off_z;

            TerrainCollision_031(actor_idx, BH_SIBERIA_ACTOR_PERSON, gSiberiaData_0050, 0);
            cos_x = coss(angle);
            sin_x = sins(angle);
            off_x = (s32)((((f64)(f32)sin_x / BH_SIBERIA_TRIG_SCALE) * BH_SIBERIA_RESCUE_FWD_DIST) +
                          ((-BH_SIBERIA_RESCUE_SIDE_DIST) * ((f64)(f32)cos_x / BH_SIBERIA_TRIG_SCALE)));
            sin_z = sins(angle);
            cos_z = coss(angle);
            off_z = (s32)((((f64)(f32)cos_z / BH_SIBERIA_TRIG_SCALE) * BH_SIBERIA_RESCUE_FWD_DIST) +
                          (BH_SIBERIA_RESCUE_SIDE_DIST * ((f64)(f32)sin_z / BH_SIBERIA_TRIG_SCALE)));

            actor->target_x = (s16)(bld->pos_x + off_x);
            actor->target_z = (s16)(bld->pos_z + off_z);
            Siberia_UpdateActorGrid(actor_idx);
            osSyncPrintf(
                "Add Person @ posn %d, %d, %d\n",
                (s32)actor->pos_x,
                (s32)actor->pos_y,
                (s32)actor->pos_z
            );
            if (bld->count_07 == 0U) {
                Siberia_UnregisterOverlayTask(Siberia_Task_021);
                gArenaWork_0021 = (s16)(gArenaWork_0021 + 1);
                gBhState_0056 = 1;
            }
        }
    }
}

void Siberia_Task_022(void) {
    s16 countdown = (s16)(BH_SIBERIA_COUNTDOWN_BASE - (s16)gBhState_0010);
    void *player_raw = Siberia_AddrToPtr(gBhState_0019);
    EraSiberiaHelpersBhSiberiaVehicleSlot *player_veh = player_raw;

    if (countdown < BH_SIBERIA_COUNTDOWN_LIMIT) {
        SceneAnd_014((u16)countdown);
    }

    if ((player_veh->type_id == BH_SIBERIA_PLAYER_VEH_TYPE_5) &&
        ((player_veh->flags_20 & BH_SIBERIA_VEH_FLAG_ACTIVE_800) != 0U)) {
        void *bld_raw = &gBhState_0015;
        const EraSiberiaHelpersBhSiberiaBuildingSlot *buildings = bld_raw;
        s16 bld_idx;

        if (gSiberiaData_0043 == -1) {
            gSiberiaData_0043 = AlienHarvesters_098(&player_veh->pos_x);
        }

        bld_idx = VehiclePhysics_174(
            (s8)(player_veh->pos_x >> BH_SIBERIA_TILE_TO_WORLD_SHIFT),
            (s8)(player_veh->pos_z >> BH_SIBERIA_TILE_TO_WORLD_SHIFT)
        );
        if (Siberia_IsRescueBuilding(bld_idx) && (buildings[bld_idx].count_07 != 0U)) {
            const EraSiberiaHelpersBhSiberiaBuildingSlot *bld = &buildings[bld_idx];
            s32 dx = (s32)player_veh->pos_x - (s32)bld->pos_x;
            s32 dz = (s32)player_veh->pos_z - (s32)bld->pos_z;
            u16 angle = Siberia_BuildingAngle(bld);
            s16 cos_x = coss(angle);
            s16 sin_x = sins(angle);
            s32 local_x = (s32)(((f64)dx * ((f64)(f32)cos_x / BH_SIBERIA_TRIG_SCALE)) -
                                (((f64)(f32)sin_x / BH_SIBERIA_TRIG_SCALE) * (f64)dz));
            s16 sin_z = sins(angle);
            s16 cos_z = coss(angle);

            if (local_x < 0) {
                s32 local_z = (s32)((((f64)(f32)cos_z / BH_SIBERIA_TRIG_SCALE) * (f64)dz) +
                                    ((f64)dx * ((f64)(f32)sin_z / BH_SIBERIA_TRIG_SCALE)));

                if (local_z > 0) {
                    void *veh_raw = &gBhState_0011;
                    EraSiberiaHelpersBhSiberiaVehicleSlot *vehicles = veh_raw;

                    gSiberiaData_0048 = bld_idx;
                    gSiberiaData_0050 = (s32)(player_veh - vehicles);
                    Siberia_RegisterOverlayTask(Siberia_Task_021);
                }
            }
        }

        if (gArenaWork_0064 == BH_SIBERIA_TASK22_DONE_VAL) {
            World_ClearBitmaskPair(0, BH_SIBERIA_WORLD_FLAG_21);
            Siberia_UnregisterOverlayTask(Siberia_Task_022);
        }
    }
}

void Siberia_Task_023(void) {
    static const u8 kRescueBuildings[] = {
        BH_SIBERIA_RESCUE_BLD_B,
        BH_SIBERIA_RESCUE_BLD_C,
        BH_SIBERIA_RESCUE_BLD_A,
        BH_SIBERIA_RESCUE_BLD_D
    };
    void *bld_raw = &gBhState_0015;
    EraSiberiaHelpersBhSiberiaBuildingSlot *buildings = bld_raw;
    u32 i;

    for (i = 0U; i < ARRAY_COUNT(kRescueBuildings); i++) {
        buildings[kRescueBuildings[i]].flags_08 |= BH_SIBERIA_BLD_FLAG_10000000;
    }

    gArenaWork_0021 = 0;
    gArenaWork_0064 = 0;
    Siberia_RegisterOverlayTask(Siberia_Task_022);
}
