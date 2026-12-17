/* Siberia era mission script dispatch, dynamic snowstorm/sky transitions, train escort, and cutscene sequences. */
#include "game_api.h"
#include "eras/era_siberia_core.h"

STATIC_ASSERT(sizeof(BhSiberiaEraFogColorEntry) == 4, "BhSiberiaEraFogColorEntry must be 4 bytes");
STATIC_ASSERT(sizeof(BhSiberiaFogGb) == 4, "BhSiberiaFogGb must be 4 bytes");
STATIC_ASSERT(sizeof(BhSiberiaVehicleSlot) == 0x5C, "BhSiberiaVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(offsetof(BhSiberiaVehicleSlot, rot_06) == 0x06, "BhSiberiaVehicleSlot.rot_06 must be at 0x06");
STATIC_ASSERT(offsetof(BhSiberiaVehicleSlot, health_1C) == 0x1C, "BhSiberiaVehicleSlot.health_1C must be at 0x1C");
STATIC_ASSERT(offsetof(BhSiberiaVehicleSlot, flags_20) == 0x20, "BhSiberiaVehicleSlot.flags_20 must be at 0x20");
STATIC_ASSERT(sizeof(BhSiberiaBuildingSlot) == 0x18, "BhSiberiaBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(offsetof(BhSiberiaBuildingSlot, count_07) == 0x07, "BhSiberiaBuildingSlot.count_07 must be at 0x07");
STATIC_ASSERT(offsetof(BhSiberiaBuildingSlot, state_12) == 0x12, "BhSiberiaBuildingSlot.state_12 must be at 0x12");
STATIC_ASSERT(sizeof(BhSiberiaActorSlot) == 0x50, "BhSiberiaActorSlot must be 0x50 bytes");
STATIC_ASSERT(offsetof(BhSiberiaActorSlot, yaw_06) == 0x06, "BhSiberiaActorSlot.yaw_06 must be at 0x06");
STATIC_ASSERT(offsetof(BhSiberiaActorSlot, rot_0E) == 0x0E, "BhSiberiaActorSlot.rot_0E must be at 0x0E");
STATIC_ASSERT(offsetof(BhSiberiaActorSlot, target_x) == 0x14, "BhSiberiaActorSlot.target_x must be at 0x14");
STATIC_ASSERT(offsetof(BhSiberiaActorSlot, target_z) == 0x18, "BhSiberiaActorSlot.target_z must be at 0x18");
STATIC_ASSERT(offsetof(BhSiberiaActorSlot, type_id) == 0x1A, "BhSiberiaActorSlot.type_id must be at 0x1A");
STATIC_ASSERT(offsetof(BhSiberiaActorSlot, flags_20) == 0x20, "BhSiberiaActorSlot.flags_20 must be at 0x20");
STATIC_ASSERT(offsetof(BhSiberiaActorSlot, state_24) == 0x24, "BhSiberiaActorSlot.state_24 must be at 0x24");
STATIC_ASSERT(offsetof(BhSiberiaActorSlot, rot_2A) == 0x2A, "BhSiberiaActorSlot.rot_2A must be at 0x2A");
STATIC_ASSERT(sizeof(BhSiberiaActorTickEntry) == 0x68, "BhSiberiaActorTickEntry must be 0x68 bytes");

/* Converts a 32-bit guest virtual address stored in a global into a pointer without casts. */
static void *Siberia_AddrToPtr(u32 addr) {
    BhSiberiaAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Invokes BhWorld_TestBitmaskPair with its two-argument signature. */
static s32 Siberia_TestWorldFlag(s32 high_word, s32 bit_index) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhSiberiaBitmaskTestFn test_fn = fn_raw;

    return test_fn(high_word, bit_index);
}

/* Invokes AlienHarvesters_035 with its cutscene callback, mode, and flag parameters. */
static void Siberia_StartCutscene(BhSiberiaCutsceneCallbackFn callback, s16 mode, s32 flag) {
    void *fn_raw = AlienHarvesters_035;
    BhSiberiaStartCutsceneFn start_fn = fn_raw;

    start_fn(callback, mode, flag);
}

/* Registers a per-frame overlay task via World_RegisterOverlayHook. */
static void Siberia_RegisterOverlayTask(BhSiberiaVoidFn task_fn) {
    void *fn_raw = World_RegisterOverlayHook;
    BhSiberiaRegisterHookFn register_fn = fn_raw;

    (void)register_fn(task_fn);
}

/* Unregisters a per-frame overlay task via World_Routine_002. */
static void Siberia_UnregisterOverlayTask(BhSiberiaVoidFn task_fn) {
    void *fn_raw = World_Routine_002;
    BhSiberiaUnregisterHookFn unregister_fn = fn_raw;

    (void)unregister_fn(task_fn);
}

/* Registers a collision hitbox via WeaponsAnd_084's 13-argument signature. */
static s32 Siberia_RegisterHitbox(
    s32 kind,
    s32 hitbox_id,
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s32 rot_x,
    s32 rot_y,
    s32 rot_z,
    s32 half_x,
    s32 half_y,
    s32 half_z
) {
    void *fn_raw = WeaponsAnd_084;
    BhSiberiaRegisterHitboxFn register_fn = fn_raw;

    return register_fn(
        kind,
        hitbox_id,
        pos_x,
        pos_y,
        pos_z,
        rot_x,
        rot_y,
        rot_z,
        half_x,
        half_y,
        half_z,
        NULL,
        NULL
    );
}

/* Advances the active cutscene actor and runs its archetype tick callback from gArenaWork_0058. */
static void Siberia_TickCutsceneActor(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhSiberiaActorSlot *actors = actors_raw;
    void *grid_fn_raw = WorldGrid_056;
    BhSiberiaActorGridFn update_grid_fn = grid_fn_raw;
    void *tick_raw = &gArenaWork_0058;
    const BhSiberiaActorTickEntry *tick_table = tick_raw;
    BhSiberiaActorSlot *actor = &actors[actor_idx];
    BhSiberiaAddrConv conv = { 0 };

    WorldGrid_053(actor_idx);
    update_grid_fn(gArenaWork_0050);
    actor->yaw_06 = actor->rot_0E;
    conv.addr = (uintptr_t)tick_table[actor->type_id].tick_fn_addr;
    conv.actor_fn(actor_idx);
}

/* Packs 5-bit RGB channels into an RGBA5551 sky colormap entry (alpha bit cleared). */
static u16 Siberia_PackSkyColor(u32 red, u32 green, u32 blue) {
    u32 r_part = (red & 0xFFU) << BH_SIBERIA_RGBA5551_R_SHIFT;
    u32 g_part = (green & 0xFFU) << BH_SIBERIA_RGBA5551_G_SHIFT;
    u32 b_part = (blue & 0xFFU) << BH_SIBERIA_RGBA5551_B_SHIFT;

    return (u16)(r_part + g_part + b_part);
}

void Siberia_DispatchScriptOp(s32 op_id, s32 op_arg) {
    (void)op_arg;

    if ((op_id >= 0) && (op_id < BH_SIBERIA_OP_TABLE_COUNT)) {
        void *table_raw = &gSiberiaData_0001;
        BhSiberiaScriptOpFn *op_table = table_raw;

        op_table[op_id](op_id);
        return;
    }

    switch (op_id) {
    case BH_SIBERIA_OP_CUTSCENE_HARVESTERS_A:
        Siberia_StartCutscene(AlienHarvesters_045, BH_SIBERIA_CUTSCENE_MODE_1A, 0);
        return;
    case BH_SIBERIA_OP_CUTSCENE_HARVESTERS_B:
        Siberia_StartCutscene(AlienHarvesters_046, BH_SIBERIA_CUTSCENE_MODE_15, 1);
        return;
    case BH_SIBERIA_OP_CUTSCENE_TASK_30:
        Siberia_StartCutscene(Siberia_Task_030, BH_SIBERIA_CUTSCENE_MODE_1E, 0);
        return;
    case BH_SIBERIA_OP_ADVANCE_OBJECTIVE:
        World_Routine_006();
        return;
    case BH_SIBERIA_OP_UPDATE_OBJECTIVE:
        Siberia_Task_001();
        return;
    default:
        osSyncPrintf("Unwritten Siberia Function %d\n", op_id);
        return;
    }
}

void Siberia_Task_001(void) {
    switch (gBhState_0005) {
    case BH_SIBERIA_OBJ_STAGE_0:
        if (Siberia_TestWorldFlag(0, BH_SIBERIA_FLAG_START_STAGE) != 0) {
            World_Routine_007(1);
        }
        break;
    case BH_SIBERIA_OBJ_STAGE_2:
        if (Render_Routine_013(BH_SIBERIA_STAGE2_TILE_X, BH_SIBERIA_STAGE2_TILE_Z, BH_SIBERIA_STAGE2_RANGE) != 0) {
            World_Routine_007(3);
        }
        break;
    case BH_SIBERIA_OBJ_STAGE_3:
        if ((Siberia_TestWorldFlag(0, BH_SIBERIA_FLAG_TRAIN_ACTIVE) != 0) ||
            (Siberia_TestWorldFlag(0, BH_SIBERIA_FLAG_STAGE_3_ALT) != 0)) {
            World_Routine_007(4);
        }
        break;
    case BH_SIBERIA_OBJ_STAGE_4:
        if (Render_Routine_013(BH_SIBERIA_STAGE4_TILE_X, BH_SIBERIA_STAGE4_TILE_Z, BH_SIBERIA_STAGE4_RANGE) != 0) {
            World_Routine_007(5);
        }
        break;
    case BH_SIBERIA_OBJ_STAGE_6:
        if (Render_Routine_013(BH_SIBERIA_STAGE6_TILE_X, BH_SIBERIA_STAGE6_TILE_Z, BH_SIBERIA_STAGE6_RANGE) != 0) {
            World_Routine_007(7);
        }
        break;
    case BH_SIBERIA_OBJ_STAGE_7:
        if (Siberia_TestWorldFlag(0, BH_SIBERIA_FLAG_STAGE_7_DONE) != 0) {
            World_Routine_007(8);
        }
        break;
    case BH_SIBERIA_OBJ_STAGE_8:
        if (Siberia_TestWorldFlag(0, BH_SIBERIA_FLAG_STAGE_8_DONE) != 0) {
            World_Routine_007(9);
        }
        break;
    default:
        break;
    }
}

void Siberia_Task_002(void) {
    void *fog_raw = &gBhState_0058;
    BhSiberiaFogGb *fog_gb = fog_raw;
    void *sky_cmap_raw = &gArenaWork_0067;
    u16 *sky_cmap = sky_cmap_raw;
    void *saved_cmap_raw = &gSiberiaData_0044;
    u16 *saved_cmap = saved_cmap_raw;
    s16 idx;

    gBhConst_0007 = BH_SIBERIA_SNOW_FOG_NEAR;
    gBhState_0057 = BH_SIBERIA_SNOW_FOG_R;
    gBhConst_0010 = BH_SIBERIA_SNOW_FOG_R;
    fog_gb->g = BH_SIBERIA_SNOW_FOG_G;
    gBhConst_0011 = BH_SIBERIA_SNOW_FOG_G;
    fog_gb->b = BH_SIBERIA_SNOW_FOG_B;
    gBhConst_0012 = BH_SIBERIA_SNOW_FOG_B;

    for (idx = 0; idx < BH_SIBERIA_SKY_CMAP_COUNT; idx++) {
        u8 red = 0;
        u8 green = 0;
        u8 blue = 0;

        Render_Routine_019((u8)(idx & 0xFF), &red, &green, &blue);
        saved_cmap[idx] = sky_cmap[idx];
        sky_cmap[idx] = Siberia_PackSkyColor(
            (u32)(red - BH_SIBERIA_SKY_R_DELTA),
            (u32)(green - BH_SIBERIA_SKY_G_DELTA),
            (u32)(blue - BH_SIBERIA_SKY_B_DELTA)
        );
    }

    Render_Routine_017();
    Render_Routine_021();
}

void Siberia_Task_003(void) {
    f32 blend = BH_SIBERIA_SNOW_BLEND_NONE;

    if (gBhState_0051 == 0) {
        if (Siberia_TestWorldFlag(0, BH_SIBERIA_FLAG_SNOW_LOCK) != 0) {
            blend = 1.0f;
            gSiberiaData_0002 = 1U;
        } else {
            void *player_raw = Siberia_AddrToPtr(gBhState_0019);
            const BhSiberiaPlayerView *player = player_raw;
            s16 pos_z = player->pos_z;

            if ((pos_z < BH_SIBERIA_SNOW_BLEND_Z_MAX) && (pos_z >= BH_SIBERIA_SNOW_BLEND_Z_MIN)) {
                gSiberiaData_0002 = 1U;
                blend = (f32)(1.0 - (f64)((f32)(BH_SIBERIA_SNOW_BLEND_Z_MAX - pos_z) / BH_SIBERIA_SNOW_BLEND_SPAN_F));
            } else if ((pos_z >= BH_SIBERIA_SNOW_BLEND_Z_FULL) && (gSiberiaData_0002 == 0U)) {
                blend = 1.0f;
                gSiberiaData_0002 = 1U;
            }
        }
    } else if (gSiberiaData_0002 != 0U) {
        blend = 0.0f;
        gSiberiaData_0002 = 0U;
    }

    if ((f64)blend != (f64)BH_SIBERIA_SNOW_BLEND_NONE) {
        void *sky_table_raw = &gBhConst_0013;
        const BhSiberiaEraFogColorEntry *sky_table = sky_table_raw;
        const BhSiberiaEraFogColorEntry *era_sky = &sky_table[gBhState_0004 - 1];
        void *fog_raw = &gBhState_0058;
        BhSiberiaFogGb *fog_gb = fog_raw;
        void *sky_cmap_raw = &gArenaWork_0067;
        u16 *sky_cmap = sky_cmap_raw;
        void *work_pal_raw = &gArenaWork_0068;
        u16 *work_pal = work_pal_raw;
        void *saved_cmap_raw = &gSiberiaData_0044;
        const u16 *saved_cmap = saved_cmap_raw;
        s16 base_fog_near = (s16)(s32)(((f64)(BH_SIBERIA_WEATHER_DENSITY_BASE - gArenaWork_0072) *
                                        BH_SIBERIA_FOG_NEAR_SCALE_D) +
                                       BH_SIBERIA_FOG_NEAR_OFFSET_D);
        u32 fog_r = (u32)((f32)era_sky->r + ((f32)(BH_SIBERIA_SNOW_FOG_R - (s32)era_sky->r) * blend));
        u32 fog_g = (u32)((f32)era_sky->g + ((f32)(BH_SIBERIA_SNOW_FOG_G - (s32)era_sky->g) * blend));
        u32 fog_b = (u32)((f32)era_sky->b + ((f32)(BH_SIBERIA_SNOW_FOG_B - (s32)era_sky->b) * blend));
        f32 delta_rb = BH_SIBERIA_SKY_DARKEN_RB * blend;
        f32 delta_g = BH_SIBERIA_SKY_DARKEN_G * blend;
        s16 idx;

        gBhConst_0007 = (s16)(s32)((f32)base_fog_near + ((f32)(BH_SIBERIA_SNOW_FOG_NEAR - base_fog_near) * blend));
        gBhState_0057 = (s8)fog_r;
        gBhConst_0010 = (s8)fog_r;
        fog_gb->g = (u8)fog_g;
        gBhConst_0011 = (s8)fog_g;
        fog_gb->b = (u8)fog_b;
        gBhConst_0012 = (s8)fog_b;

        for (idx = 0; idx < BH_SIBERIA_SKY_CMAP_COUNT; idx++) {
            u16 orig_color = saved_cmap[idx];
            u32 base_r = ((u32)orig_color & BH_SIBERIA_RGBA5551_R_MASK) >> BH_SIBERIA_RGBA5551_R_SHIFT;
            u32 base_g = ((u32)orig_color & BH_SIBERIA_RGBA5551_G_MASK) >> BH_SIBERIA_RGBA5551_G_SHIFT;
            u32 base_b = ((u32)orig_color & BH_SIBERIA_RGBA5551_B_MASK) >> BH_SIBERIA_RGBA5551_B_SHIFT;
            u32 new_r = (u32)((f32)base_r + delta_rb);
            u32 new_g = (u32)((f32)base_g + delta_g);
            u32 new_b = (u32)((f32)base_b + delta_rb);
            u16 packed = Siberia_PackSkyColor(new_r, new_g, new_b);

            sky_cmap[idx] = packed;
            work_pal[idx] = packed;
        }

        Render_Routine_021();
        Render_Routine_022();
        Render_Routine_017();
    }

    if (gBhState_0068 == BH_SIBERIA_SUBSTATE_RESET) {
        gSiberiaData_0002 = 0U;
    }
}

void Siberia_Task_004(void) {
    void *player_raw = Siberia_AddrToPtr(gBhState_0019);
    const BhSiberiaPlayerView *player = player_raw;
    s32 density_step = ((PlayerControl_012(player->pos_x, player->pos_z) >> 8) - gArenaWork_0009) >> 2;
    s32 snow_param = (density_step >= (BH_SIBERIA_SNOW_PARTICLE_MIN + 1)) ? density_step : BH_SIBERIA_SNOW_PARTICLE_MIN;

    DestructiblesAnd_061(snow_param);

    if (gBhState_0051 != 0) {
        gBhConst_0007 = (s16)(s32)(((f64)(BH_SIBERIA_WEATHER_DENSITY_BASE - gArenaWork_0072) *
                                    BH_SIBERIA_FOG_ACTIVE_SCALE_D) +
                                   BH_SIBERIA_FOG_ACTIVE_OFFSET_D);
    }

    if (gBhState_0051 == BH_SIBERIA_SNOW_STATE_2) {
        gArenaWork_0009 = BH_SIBERIA_SNOW_INTENSITY_400;
        DestructiblesAnd_061(BH_SIBERIA_SNOW_COUNT_4B0);
    } else {
        gArenaWork_0009 = BH_SIBERIA_SNOW_INTENSITY_C0;
    }

    if (Siberia_TestWorldFlag(0, BH_SIBERIA_FLAG_SNOW_CLEAR_B) != 0) {
        DestructiblesAnd_061(BH_SIBERIA_SNOW_COUNT_4B0);
    }
    if (Siberia_TestWorldFlag(0, BH_SIBERIA_FLAG_SNOW_CLEAR_A) != 0) {
        DestructiblesAnd_061(BH_SIBERIA_SNOW_COUNT_8);
    }
    if (Siberia_TestWorldFlag(0, BH_SIBERIA_FLAG_SNOW_TRIGGER) != 0) {
        World_SetBitmaskPair(0, BH_SIBERIA_FLAG_SNOW_TRIGGER);
        World_SetBitmaskPair(0, BH_SIBERIA_FLAG_SNOW_CLEAR_B);
        World_SetBitmaskPair(0, BH_SIBERIA_FLAG_SNOW_CLEAR_A);
    }

    if (gArenaWork_0073 == 1) {
        Siberia_UnregisterOverlayTask(Siberia_Task_004);
        DestructiblesAnd_061(0);
    }

    if (gSiberiaData_0041 == 1) {
        void *veh_raw = &gBhState_0011;
        const BhSiberiaVehicleSlot *vehicles = veh_raw;
        const BhSiberiaVehicleSlot *train = &vehicles[BH_SIBERIA_TRAIN_VEHICLE_IDX];

        gSiberiaData_0042 = Siberia_RegisterHitbox(
            BH_SIBERIA_TRAIN_HITBOX_KIND,
            BH_SIBERIA_TRAIN_HITBOX_ID,
            (s16)(train->pos_x + BH_SIBERIA_TRAIN_HITBOX_OFF_X),
            (s16)(train->pos_y + BH_SIBERIA_TRAIN_HITBOX_OFF_Y),
            train->pos_z,
            0,
            0,
            0,
            BH_SIBERIA_TRAIN_HITBOX_HALF_X,
            BH_SIBERIA_TRAIN_HITBOX_HALF_Y,
            BH_SIBERIA_TRAIN_HITBOX_HALF_Z
        );
    }

    Siberia_Task_003();

    if ((Siberia_TestWorldFlag(0, BH_SIBERIA_FLAG_TRAIN_ACTIVE) != 0) &&
        (Siberia_TestWorldFlag(0, BH_SIBERIA_FLAG_TRAIN_FLAG_18) != 0)) {
        World_SetBitmaskPair(0, BH_SIBERIA_FLAG_TRAIN_FLAG_18);
    }
}

void Siberia_Task_005(void) {
    void *veh_raw = &gBhState_0011;
    BhSiberiaVehicleSlot *vehicles = veh_raw;
    void *bld_raw = &gBhState_0015;
    BhSiberiaBuildingSlot *buildings = bld_raw;
    s32 i;

    World_ClearBitmaskPair(0, BH_SIBERIA_FLAG_TRAIN_FLAG_18);
    if (Siberia_TestWorldFlag(0, BH_SIBERIA_FLAG_LOCK_GROUP) == 0) {
        vehicles[BH_SIBERIA_TRAIN_ESCORT_IDX].flags_20 |= BH_SIBERIA_VEHICLE_FLAG_80;
    } else {
        VehiclePhysics_156(BH_SIBERIA_VEHICLE_GROUP_103);
    }
    vehicles[BH_SIBERIA_TRAIN_VEHICLE_IDX].flags_20 |= BH_SIBERIA_VEHICLE_FLAG_80;

    gArenaWork_0073 = 0;
    gArenaWork_0064 = 0;
    osSyncPrintf("Add set snow thickness\n");
    Siberia_RegisterOverlayTask(Siberia_Task_004);

    if (gBhState_0051 == 0) {
        Siberia_Task_002();
    } else {
        void *sky_cmap_raw = &gArenaWork_0067;
        const u16 *sky_cmap = sky_cmap_raw;
        void *saved_cmap_raw = &gSiberiaData_0044;
        u16 *saved_cmap = saved_cmap_raw;

        for (i = 0; i < BH_SIBERIA_SKY_CMAP_COUNT; i++) {
            saved_cmap[i] = sky_cmap[i];
        }
    }

    gSiberiaData_0041 = 1;
    gSiberiaData_0043 = -1;

    for (i = 0; i < BH_SIBERIA_BUILDING_SCAN_COUNT; i++) {
        if (buildings[i].pos_y >= BH_SIBERIA_BUILDING_HIGH_Y) {
            VehiclePhysics_156(i);
        }
    }

    if (Siberia_TestWorldFlag(0, BH_SIBERIA_FLAG_BUILDING_RESET) != 0) {
        buildings[BH_SIBERIA_BUILDING_69].count_07 = 0U;
        buildings[BH_SIBERIA_BUILDING_80].count_07 = 0U;
        buildings[BH_SIBERIA_BUILDING_65].count_07 = 0U;
        buildings[BH_SIBERIA_BUILDING_86].count_07 = 0U;
        VehiclePhysics_156(BH_SIBERIA_BUILDING_69);
        VehiclePhysics_156(BH_SIBERIA_BUILDING_80);
        VehiclePhysics_156(BH_SIBERIA_BUILDING_65);
        VehiclePhysics_156(BH_SIBERIA_BUILDING_86);
    }

    if (Siberia_TestWorldFlag(0, BH_SIBERIA_FLAG_BUILDING_150) != 0) {
        buildings[BH_SIBERIA_BUILDING_150].state_12 = BH_SIBERIA_BUILDING_150_STATE;
    }

    if (Siberia_TestWorldFlag(0, BH_SIBERIA_FLAG_STAGE_8_DONE) != 0) {
        vehicles[BH_SIBERIA_AUX_VEHICLE_IDX].flags_20 |= BH_SIBERIA_VEHICLE_FLAG_10;
    }
}

void Siberia_Task_006(void) {
    void *veh_raw = &gBhState_0011;
    BhSiberiaVehicleSlot *vehicles = veh_raw;
    void *actors_raw = &gBhState_0007;
    BhSiberiaActorSlot *actors = actors_raw;
    void *list_raw = &gArenaWork_0069;
    const u8 *active_indices = list_raw;
    s32 count = (s32)gArenaWork_0070;
    s32 i;

    vehicles[BH_SIBERIA_TRAIN_ESCORT_IDX].flags_20 &= (u16)(~BH_SIBERIA_VEHICLE_FLAG_80);
    osSyncPrintf("Train vunerable\n");

    for (i = 0; i < count; i++) {
        BhSiberiaActorSlot *actor = &actors[active_indices[i]];

        if ((actor->type_id == 1U) && (actor->state_24 == 1U)) {
            CameraAnd_064(&actor->pos_x);
        }
    }
}

void Siberia_Task_007(void) {
    void *veh_raw = &gBhState_0011;
    const BhSiberiaVehicleSlot *vehicles = veh_raw;
    const BhSiberiaVehicleSlot *train = &vehicles[BH_SIBERIA_TRAIN_VEHICLE_IDX];
    const BhSiberiaVehicleSlot *boss_veh = &vehicles[BH_SIBERIA_BOSS_VEHICLE_IDX];
    s16 train_x;

    if (train->health_1C <= 0) {
        WeaponsAnd_053(&gBhState_0063, (s16)(boss_veh->health_1C * 2));
        Siberia_UnregisterOverlayTask(Siberia_Task_007);
        World_Routine_007(BH_SIBERIA_OBJ_STAGE_2);
    }

    Audio_Routine_054(&gBhState_0062, BH_SIBERIA_TRAIN_AUDIO_A, BH_SIBERIA_TRAIN_AUDIO_B);
    if (((gBhState_0017 % BH_SIBERIA_TRAIN_COUNTER_MOD) == 0U) &&
        (gArenaWork_0020 < BH_SIBERIA_TRAIN_COUNTER_MAX)) {
        gArenaWork_0020 += 1;
    }

    VehiclePhysics_033(&gBhState_0062, train->rot_06, 0U, BH_SIBERIA_TRAIN_AUDIO_PITCH);

    if (((gBhState_0017 % (u32)((Core_Routine_037() & 7) + 4)) == 0U) &&
        (boss_veh->health_1C > 0)) {
        u16 rand_x = (u16)Core_Routine_037();
        u16 rand_y = (u16)Core_Routine_037();
        s32 rand_z = Core_Routine_037();

        DestructiblesAnd_028(
            (s16)(((s32)rand_x % BH_SIBERIA_PARTICLE_SPREAD) + boss_veh->pos_x + BH_SIBERIA_PARTICLE_OFF_X),
            (s16)(((s32)rand_y % BH_SIBERIA_PARTICLE_SPREAD) + boss_veh->pos_y + BH_SIBERIA_PARTICLE_OFF_Y),
            (s16)((rand_z % BH_SIBERIA_PARTICLE_SPREAD) + boss_veh->pos_z + BH_SIBERIA_PARTICLE_OFF_Z),
            BH_SIBERIA_PARTICLE_SCALE_80,
            8,
            0x0E,
            0x28,
            BH_SIBERIA_PARTICLE_ALPHA_240,
            BH_SIBERIA_SNOW_FOG_R,
            BH_SIBERIA_SNOW_FOG_G,
            BH_SIBERIA_SNOW_FOG_B
        );
    }

    train_x = train->pos_x;
    if (train_x < BH_SIBERIA_TRAIN_CRASH_X) {
        WeaponsAnd_053(&gBhState_0062, (s16)(train->health_1C * 2));
        World_ClearBitmaskPair(0, BH_SIBERIA_FLAG_SNOW_LOCK);
        TerrainCollision_040();
        DestructiblesAnd_028(
            (s16)(boss_veh->pos_x + gBhState_0001),
            boss_veh->pos_y,
            boss_veh->pos_z,
            BH_SIBERIA_PARTICLE_SCALE_400,
            8,
            1,
            0xC8U,
            BH_SIBERIA_PARTICLE_ALPHA_255,
            BH_SIBERIA_SNOW_FOG_R,
            BH_SIBERIA_SNOW_FOG_G,
            BH_SIBERIA_SNOW_FOG_B
        );
        train_x = gBhState_0062;
    }

    if ((train_x < BH_SIBERIA_TRAIN_CUTSCENE_X) && (gSiberiaData_0045 == 0)) {
        Siberia_StartCutscene(NULL, BH_SIBERIA_CUTSCENE_MODE_1B, 0);
        gSiberiaData_0045 = 1;
    }
}

void Siberia_Task_008(void) {
    if (gArenaWork_0008 != (s16)BH_SIBERIA_ACTOR_INVALID) {
        void *actors_raw = &gBhState_0007;
        BhSiberiaActorSlot *actors = actors_raw;
        u8 active_idx = (u8)(gArenaWork_0008 & 0xFF);

        if (actors[active_idx].type_id == 0U) {
            gArenaWork_0008 = (s16)BH_SIBERIA_ACTOR_INVALID;
        } else {
            Siberia_TickCutsceneActor(active_idx);
        }
    }

    osSyncPrintf("cut: %d,%d\n", gSiberiaData_0045, (s32)gArenaWork_0020);

    switch (gSiberiaData_0045) {
    case BH_SIBERIA_CUTSCENE_SPAWN: {
        u8 actor_idx;

        gArenaWork_0049 = 0;
        gArenaWork_0007 += 1;
        gBhConstFlt_0114 = BH_SIBERIA_CAM_DIST_200;
        gBhConstFlt_0115 = BH_SIBERIA_CAM_PITCH_0;
        gBhConstFlt_0111 = BH_SIBERIA_CAM_DIST_400;
        gBhConstFlt_0112 = BH_SIBERIA_CAM_PITCH_NEG2;
        gBhConstFlt_0113 = BH_SIBERIA_CAM_DIST_100;

        actor_idx = WorldGrid_016(BH_SIBERIA_CUTSCENE_ACTOR_KIND);
        gSiberiaData_0046 = (s32)actor_idx;
        if (actor_idx != BH_SIBERIA_ACTOR_INVALID) {
            void *actors_raw = &gBhState_0007;
            BhSiberiaActorSlot *actors = actors_raw;
            BhSiberiaActorSlot *actor = &actors[actor_idx];

            actor->flags_20 = (actor->flags_20 & ~BH_SIBERIA_ACTOR_MASK_CLEAR) | BH_SIBERIA_ACTOR_FLAG_100;
            actor->pos_x = BH_SIBERIA_ACTOR_SPAWN_X;
            actor->pos_z = BH_SIBERIA_ACTOR_SPAWN_Z;
            actor->target_x = BH_SIBERIA_ACTOR_TARGET_X;
            actor->target_z = BH_SIBERIA_ACTOR_TARGET_Z;
            actor->state_24 = BH_SIBERIA_ACTOR_STATE_2;
            actor->rot_0E = BH_SIBERIA_ACTOR_YAW_90;
            actor->rot_2A = BH_SIBERIA_ACTOR_YAW_90;
            (void)WorldGrid_024(actor_idx);
            gArenaWork_0008 = (s16)gSiberiaData_0046;
        }
        gSiberiaData_0045 += 1;
        break;
    }
    case BH_SIBERIA_CUTSCENE_WAIT_INTRO:
        gArenaWork_0020 += 1;
        if (gArenaWork_0020 >= BH_SIBERIA_CUTSCENE_INTRO_TICKS) {
            gArenaWork_0020 = 0;
            gSiberiaData_0045 += 1;
        }
        break;
    case BH_SIBERIA_CUTSCENE_WAIT_STEP:
        gArenaWork_0020 += 1;
        if (gArenaWork_0020 > 0) {
            gArenaWork_0020 = 0;
            gSiberiaData_0045 += 1;
        }
        break;
    case BH_SIBERIA_CUTSCENE_WAIT_EXIT:
        gArenaWork_0020 += 1;
        if (gArenaWork_0020 >= BH_SIBERIA_CUTSCENE_EXIT_TICKS) {
            gArenaWork_0020 = 0;
            gSiberiaData_0045 += 1;
        }
        break;
    case BH_SIBERIA_CUTSCENE_FINISH:
        WorldGrid_018((u8)gSiberiaData_0046);
        Siberia_UnregisterOverlayTask(Siberia_Task_008);
        Siberia_RegisterOverlayTask(Siberia_Task_007);
        gSiberiaData_0045 = 0;
        gArenaWork_0020 = 0;
        break;
    default:
        break;
    }
}

void Siberia_Task_009(void) {
    gSiberiaData_0047 -= 1;
    if (gSiberiaData_0047 == 0) {
        void *veh_raw = &gBhState_0011;
        BhSiberiaVehicleSlot *vehicles = veh_raw;

        vehicles[BH_SIBERIA_TRAIN_VEHICLE_IDX].flags_20 &= (u16)(~BH_SIBERIA_VEHICLE_FLAG_80);
        gArenaWork_0001 = 0;
        gSiberiaData_0041 = 0;
        WeaponsAnd_085((s16)gSiberiaData_0042);
        gSiberiaData_0045 = 0;
        gArenaWork_0020 = 0;
        Siberia_StartCutscene(NULL, BH_SIBERIA_CUTSCENE_MODE_1C, 0);
        Siberia_RegisterOverlayTask(Siberia_Task_008);
    }
}

void Siberia_Task_010(void) {
    gSiberiaData_0047 = BH_SIBERIA_TASK_DELAY_TICKS;
    Siberia_RegisterOverlayTask(Siberia_Task_009);
}

void Siberia_Task_011(void) {
    s16 remaining = (s16)(BH_SIBERIA_COUNTDOWN_BASE - (s32)gBhState_0059);

    SceneAnd_014((u16)remaining);
    if ((remaining < 0) || (Siberia_TestWorldFlag(0, BH_SIBERIA_FLAG_COUNTDOWN_DONE) != 0)) {
        Siberia_UnregisterOverlayTask(Siberia_Task_011);
    }
}
