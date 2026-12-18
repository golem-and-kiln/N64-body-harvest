/* Java era mission script dispatch, volcano eruption sequence, harvester setup, and boss/actor spawn triggers. */
#include "game_api.h"
#include "eras/era_java_core.h"

STATIC_ASSERT(sizeof(BhJavaEffectSlot) == 0x1C, "BhJavaEffectSlot must be 0x1C bytes");
STATIC_ASSERT(offsetof(BhJavaEffectSlot, timer_02) == 0x02, "BhJavaEffectSlot.timer_02 must be at 0x02");
STATIC_ASSERT(offsetof(BhJavaEffectSlot, pos_x) == 0x08, "BhJavaEffectSlot.pos_x must be at 0x08");
STATIC_ASSERT(sizeof(BhJavaVehicleSlot) == 0x5C, "BhJavaVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(offsetof(BhJavaVehicleSlot, rot_x) == 0x06, "BhJavaVehicleSlot.rot_x must be at 0x06");
STATIC_ASSERT(offsetof(BhJavaVehicleSlot, flags_20) == 0x20, "BhJavaVehicleSlot.flags_20 must be at 0x20");
STATIC_ASSERT(sizeof(BhJavaBuildingSlot) == 0x18, "BhJavaBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(offsetof(BhJavaBuildingSlot, flags_08) == 0x08, "BhJavaBuildingSlot.flags_08 must be at 0x08");
STATIC_ASSERT(sizeof(BhJavaActorSlot) == 0x50, "BhJavaActorSlot must be 0x50 bytes");
STATIC_ASSERT(offsetof(BhJavaActorSlot, rot_0E) == 0x0E, "BhJavaActorSlot.rot_0E must be at 0x0E");
STATIC_ASSERT(offsetof(BhJavaActorSlot, type_id) == 0x1A, "BhJavaActorSlot.type_id must be at 0x1A");
STATIC_ASSERT(offsetof(BhJavaActorSlot, slot_1B) == 0x1B, "BhJavaActorSlot.slot_1B must be at 0x1B");
STATIC_ASSERT(offsetof(BhJavaActorSlot, state_24) == 0x24, "BhJavaActorSlot.state_24 must be at 0x24");
STATIC_ASSERT(sizeof(BhJavaProjectile) == 0x30, "BhJavaProjectile must be 0x30 bytes");
STATIC_ASSERT(offsetof(BhJavaProjectile, timer_28) == 0x28, "BhJavaProjectile.timer_28 must be at 0x28");
STATIC_ASSERT(offsetof(BhJavaCollisionEvent, timer_04) == 0x04, "BhJavaCollisionEvent.timer_04 must be at 0x04");
STATIC_ASSERT(offsetof(BhJavaCollisionEvent, actor_index) == 0x08, "BhJavaCollisionEvent.actor_index must be at 0x08");

/* Invokes BhWorld_TestBitmaskPair with its real two-argument signature. */
static s32 Java_TestWorldFlag(s32 high_word, s32 bit_index) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhJavaBitmaskTestFn test_fn = fn_raw;

    return test_fn(high_word, bit_index);
}

/* Invokes AlienHarvesters_035 with its cutscene callback, mode, and flag parameters. */
static void Java_StartCutscene(BhJavaCutsceneCallbackFn callback, s16 mode, s32 flag) {
    void *fn_raw = AlienHarvesters_035;
    BhJavaStartCutsceneFn start_fn = fn_raw;

    start_fn(callback, mode, flag);
}

/* Unregisters a per-frame overlay task via World_Routine_002 using its function-pointer ABI. */
static void Java_UnregisterOverlayTask(BhJavaVoidFn task_fn) {
    void *fn_raw = World_Routine_002;
    BhJavaUnregisterHookFn unregister_fn = fn_raw;

    (void)unregister_fn(task_fn);
}

/* Updates a vehicle slot's base elevation via AlienHarvesters_113 without pointer casts. */
static void Java_SetVehicleElevation(void *slot_ptr, f32 target_y) {
    s16 *slot_pos = slot_ptr;

    AlienHarvesters_113(slot_pos, target_y);
}

/* Advances the per-stage timer and moves to the next volcano cutscene stage once threshold is met. */
static void Java_AdvanceVolcanoStage(s16 prev_timer, s16 threshold) {
    gArenaWork_0049 = (s16)(prev_timer + 1);
    if (prev_timer >= threshold) {
        gArenaWork_0049 = 0;
        gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);
    }
}

void Java_DispatchScriptOp(s16 op_id, s32 op_arg) {
    (void)op_arg;

    if ((op_id >= 0) && (op_id < BH_JAVA_OP_TABLE_COUNT)) {
        void *table_raw = &gJavaData_0002;
        BhJavaVoidFn *op_table = table_raw;

        op_table[op_id]();
        return;
    }

    switch (op_id) {
    case BH_JAVA_OP_KILL_LAVA_AND_CUTSCENE:
        Java_Task_037();
        Java_StartCutscene(AlienHarvesters_045, BH_JAVA_CUTSCENE_MODE_9, 0);
        return;
    case BH_JAVA_OP_CUTSCENE_HARVESTERS:
        Java_StartCutscene(AlienHarvesters_046, BH_JAVA_CUTSCENE_MODE_8, 1);
        return;
    case BH_JAVA_OP_ADVANCE_OBJECTIVE:
        World_Routine_006();
        return;
    case BH_JAVA_OP_UPDATE_OBJECTIVE:
        Java_Task_041();
        return;
    default:
        osSyncPrintf("Unwritten Java Function %d\n", (s32)op_id);
        return;
    }
}

s16 Java_Task_001(s16 pos_x, s16 pos_y, s16 pos_z, s16 timer) {
    s16 slot_idx = PlayerControl_072(BH_JAVA_EFFECT_CATEGORY, BH_JAVA_EFFECT_PARAM);

    if (slot_idx != BH_JAVA_EFFECT_INVALID) {
        void *slots_raw = &gArenaWork_0024;
        BhJavaEffectSlot *slots = slots_raw;

        slots[slot_idx].timer_02 = timer;
        slots[slot_idx].pos_x = pos_x;
        slots[slot_idx].pos_y = pos_y;
        slots[slot_idx].pos_z = pos_z;
    }
    return slot_idx;
}

void Java_Task_002(s16 slot_idx) {
    if (slot_idx != BH_JAVA_EFFECT_INVALID) {
        PlayerControl_076(slot_idx, BH_JAVA_EFFECT_CATEGORY, BH_JAVA_EFFECT_PARAM);
    }
}

void Java_Task_003(void) {
    void *veh_raw = &gBhState_0011;
    BhJavaVehicleSlot *vehicles = veh_raw;
    void *bld_raw = &gBhState_0015;
    BhJavaBuildingSlot *buildings = bld_raw;

    Java_SetVehicleElevation(&gBhState_0054, BH_JAVA_HARVESTER_TARGET_Y);
    vehicles[BH_JAVA_HARVESTER_VEHICLE_IDX].flags_20 |= BH_JAVA_VEHICLE_FLAG_03;

    if (Java_TestWorldFlag(0, BH_JAVA_FLAG_PALETTE_OR_SKY) != 0) {
        void *sky_raw = &gArenaWork_0067;
        const u16 *sky_cmap = sky_raw;
        void *work_raw = &gArenaWork_0068;
        u16 *work_pal = work_raw;
        s16 i;

        DestructiblesAnd_061(0);
        for (i = 0; i < BH_JAVA_PALETTE_COLOR_COUNT; i++) {
            work_pal[i] = sky_cmap[i];
        }
    } else {
        Java_DispatchScriptOp(BH_JAVA_OP_TABLE_SKY_RESET, 0);
    }

    buildings[BH_JAVA_TEMPLE_BUILDING_IDX].flags_08 |= BH_JAVA_BUILDING_FLAG_28;
    if (Java_TestWorldFlag(0, BH_JAVA_FLAG_VOLCANO_BRIDGE) != 0) {
        VehiclePhysics_156(BH_JAVA_VEHICLE_GROUP_31);
        VehiclePhysics_156(BH_JAVA_VEHICLE_GROUP_32);
    }
    vehicles[BH_JAVA_VOLCANO_VEHICLE_IDX].flags_20 |= BH_JAVA_VEHICLE_FLAG_80;
}

void Java_Task_004(s32 event_arg) {
    (void)event_arg;
    World_ClearBitmaskPair(0, BH_JAVA_FLAG_BLADAM_ALIVE);
}

void Java_Task_005(void) {
    void *bladam_raw = &gJavaData_0001;
    u8 *bladam_slot = bladam_raw;
    u8 actor_idx = WorldGrid_016(BH_JAVA_ACTOR_KIND_BLADAM);

    *bladam_slot = actor_idx;
    if (actor_idx != BH_JAVA_ACTOR_INVALID) {
        void *actors_raw = &gBhState_0007;
        BhJavaActorSlot *actors = actors_raw;
        BhJavaCollisionEvent event = { 0 };
        void *event_raw = &event;
        s32 *event_words = event_raw;
        s16 ground_y = 0;

        gArenaWork_0016 = BH_JAVA_SCRIPT_STATE_6F;
        gArenaWork_0006 = BH_JAVA_CAM_MODE_2;
        (void)WeaponsAnd_001(BH_JAVA_BLADAM_SPAWN_X, BH_JAVA_BLADAM_SPAWN_Z, &ground_y);
        actors[actor_idx].pos_x = BH_JAVA_BLADAM_SPAWN_X;
        actors[actor_idx].pos_z = BH_JAVA_BLADAM_SPAWN_Z;
        actors[actor_idx].pos_y = (s16)(ground_y + BH_JAVA_BLADAM_Y_OFFSET);
        actors[actor_idx].state_24 = BH_JAVA_ACTOR_STATE_4;
        actors[actor_idx].slot_1B = BH_JAVA_ACTOR_SUBSTATE_3;
        event.kind = BH_JAVA_EVENT_KIND_3;
        event.actor_index = actor_idx;
        event.callback = Java_Task_004;
        (void)TerrainCollision_044(event_words);
        return;
    }

    osSyncPrintf("bladam creation fuckup\n");
}

void Java_Task_006(s32 event_arg) {
    (void)event_arg;
    osSyncPrintf("Destroyed alien holding cable car\n");
    World_SetBitmaskPair(0, BH_JAVA_FLAG_CABLE_CAR_FREE);
}

void Java_Task_007(void) {
    u8 actor_idx = WorldGrid_016(BH_JAVA_ACTOR_KIND_CABLE_CAR_ALIEN);

    if (actor_idx != BH_JAVA_ACTOR_INVALID) {
        void *actors_raw = &gBhState_0007;
        BhJavaActorSlot *actors = actors_raw;
        BhJavaCollisionEvent event = { 0 };
        void *event_raw = &event;
        s32 *event_words = event_raw;

        actors[actor_idx].pos_x = BH_JAVA_CABLE_ALIEN_X;
        actors[actor_idx].pos_y = BH_JAVA_CABLE_ALIEN_Y;
        actors[actor_idx].pos_z = BH_JAVA_CABLE_ALIEN_Z;
        actors[actor_idx].rot_0E = BH_JAVA_CABLE_ALIEN_YAW;
        actors[actor_idx].slot_1B = 0U;
        event.kind = BH_JAVA_EVENT_KIND_3;
        event.actor_index = actor_idx;
        event.callback = Java_Task_006;
        (void)TerrainCollision_044(event_words);
    }
}

void Java_Task_008(s32 event_arg) {
    (void)event_arg;
    osSyncPrintf("Destroyed battery blob\n");
    World_ClearBitmaskPair(0, BH_JAVA_FLAG_BATTERY_BLOB);
}

void Java_Task_009(void) {
    u8 actor_idx = WorldGrid_016(BH_JAVA_ACTOR_KIND_BATTERY_BLOB);

    if (actor_idx != BH_JAVA_ACTOR_INVALID) {
        void *actors_raw = &gBhState_0007;
        BhJavaActorSlot *actors = actors_raw;
        BhJavaCollisionEvent event = { 0 };
        void *event_raw = &event;
        s32 *event_words = event_raw;

        actors[actor_idx].pos_x = BH_JAVA_BATTERY_BLOB_X;
        actors[actor_idx].pos_z = BH_JAVA_BATTERY_BLOB_Z;
        actors[actor_idx].slot_1B = 0U;
        event.kind = BH_JAVA_EVENT_KIND_3;
        event.actor_index = actor_idx;
        event.callback = Java_Task_008;
        (void)TerrainCollision_044(event_words);
    }
    World_SetBitmaskPair(0, BH_JAVA_FLAG_BATTERY_BLOB);
}

s32 Java_Task_010(void) {
    switch (gArenaWork_0007) {
    case BH_JAVA_VOLCANO_STAGE_0: {
        s16 timer = gArenaWork_0049;

        if (timer >= BH_JAVA_VOLCANO_LIFT_START) {
            void *veh_raw = &gBhState_0011;
            BhJavaVehicleSlot *vehicles = veh_raw;

            vehicles[BH_JAVA_VOLCANO_VEHICLE_IDX].rot_x =
                (s16)(vehicles[BH_JAVA_VOLCANO_VEHICLE_IDX].rot_x + BH_JAVA_VOLCANO_LIFT_STEP);
        }
        Java_AdvanceVolcanoStage(timer, BH_JAVA_VOLCANO_STAGE0_LIMIT);
        return 0;
    }
    case BH_JAVA_VOLCANO_STAGE_1: {
        s16 timer = gArenaWork_0049;

        if (timer == BH_JAVA_VOLCANO_BLAST_TICK) {
            (void)DestructiblesAnd_034(
                BH_JAVA_VOLCANO_BLAST_X,
                BH_JAVA_VOLCANO_BLAST_Y,
                BH_JAVA_VOLCANO_BLAST_Z,
                BH_JAVA_VOLCANO_BLAST_RADIUS,
                0U,
                NULL
            );
            WaveAnd_046(
                BH_JAVA_VOLCANO_BLAST_X,
                BH_JAVA_VOLCANO_BLAST_Y,
                BH_JAVA_VOLCANO_BLAST_Z,
                BH_JAVA_VOLCANO_SHOCKWAVE_SCALE
            );
            WaveAnd_058(
                NULL,
                BH_JAVA_VOLCANO_FX_ID,
                BH_JAVA_VOLCANO_BLAST_X,
                BH_JAVA_VOLCANO_BLAST_Y,
                BH_JAVA_VOLCANO_BLAST_Z,
                -1.0f
            );
        }
        Java_AdvanceVolcanoStage(timer, BH_JAVA_VOLCANO_STAGE1_LIMIT);
        return 0;
    }
    case BH_JAVA_VOLCANO_STAGE_2: {
        s16 timer = gArenaWork_0049;

        if (timer == BH_JAVA_VOLCANO_BLAST_TICK) {
            (void)DestructiblesAnd_034(
                BH_JAVA_VOLCANO_BLAST_X,
                BH_JAVA_VOLCANO_BLAST_Y,
                BH_JAVA_VOLCANO_BLAST_Z,
                BH_JAVA_VOLCANO_BLAST_RADIUS,
                0U,
                NULL
            );
        }
        Java_AdvanceVolcanoStage(timer, BH_JAVA_VOLCANO_STAGE2_LIMIT);
        return 0;
    }
    case BH_JAVA_VOLCANO_STAGE_3: {
        s16 timer = gArenaWork_0049;

        if (timer == 0) {
            Vec3s spawn_pos;
            s16 i = 0;
            void *proj_def_raw = &gGameData_0010;
            s16 *proj_def = proj_def_raw;
            void *proj_raw;
            void *actors_raw = &gBhState_0007;
            BhJavaActorSlot *actors = actors_raw;

            spawn_pos.x = BH_JAVA_VOLCANO_PROJ_X;
            spawn_pos.z = BH_JAVA_VOLCANO_PROJ_Z;
            spawn_pos.y = (s16)((i * BH_JAVA_VOLCANO_PROJ_Y_STEP) + BH_JAVA_VOLCANO_PROJ_Y_BASE);

            proj_raw = WeaponsAnd_048(&spawn_pos.x, proj_def, NULL, NULL, 0, 0.0f, 0.0f, 0.0f);
            if (proj_raw != NULL) {
                BhJavaProjectile *proj = proj_raw;

                proj->timer_28 = BH_JAVA_VOLCANO_PROJ_LIFETIME;
            }

            for (i = 0; i < BH_JAVA_VOLCANO_ACTOR_COUNT; i++) {
                BhJavaActorSlot *actor = &actors[i];

                if ((actor->type_id == BH_JAVA_VOLCANO_TARGET_TYPE) &&
                    (actor->pos_x < BH_JAVA_VOLCANO_BOX_MAX_X) &&
                    (actor->pos_x >= BH_JAVA_VOLCANO_BOX_MIN_X) &&
                    (actor->pos_z < BH_JAVA_VOLCANO_BOX_MAX_Z) &&
                    (actor->pos_z >= BH_JAVA_VOLCANO_BOX_MIN_Z)) {
                    CameraAnd_064(&actor->pos_x);
                }
            }
        }
        Java_AdvanceVolcanoStage(timer, BH_JAVA_VOLCANO_STAGE3_LIMIT);
        return 0;
    }
    case BH_JAVA_VOLCANO_STAGE_4:
        Java_AdvanceVolcanoStage(gArenaWork_0049, BH_JAVA_VOLCANO_STAGE4_LIMIT);
        return 0;
    case BH_JAVA_VOLCANO_STAGE_DONE:
        return 1;
    default:
        return 0;
    }
}

void Java_Task_011(void) {
    s16 timer = gJavaData_0027;

    gJavaData_0027 = (s16)(timer - 1);
    if (timer <= 0) {
        Audio_SetMusicTrack(BH_JAVA_MUSIC_TRACK_VOLCANO);
        Java_StartCutscene(Java_Task_010, BH_JAVA_CUTSCENE_MODE_C, 0);
        Java_UnregisterOverlayTask(Java_Task_011);
    }
}
