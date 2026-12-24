/* Java era volcano lava pool management, lightning storm hazard effects, stage progression triggers, and articulated enemy AI tasks. */
#include "game_api.h"
#include "eras/era_java_state.h"

STATIC_ASSERT(sizeof(BhJavaLavaPool) == 8, "BhJavaLavaPool must be 8 bytes");
STATIC_ASSERT(sizeof(BhJavaFogRangeEntry) == 4, "BhJavaFogRangeEntry must be 4 bytes");
STATIC_ASSERT(sizeof(BhJavaStageConfig) == 0x18, "BhJavaStageConfig must be 0x18 bytes");
STATIC_ASSERT(sizeof(EraJavaStateBhJavaBuildingSlot) == 0x18, "BhJavaBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(EraJavaStateBhJavaActor) == 0x50, "BhJavaActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(EraJavaStateBhJavaPart) == 0x10, "BhJavaPart must be 0x10 bytes");
STATIC_ASSERT(sizeof(EraJavaStateBhJavaActorType) == 0x68, "BhJavaActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhJavaVehicleType) == 0x70, "BhJavaVehicleType must be 0x70 bytes");

/* Converts a 32-bit guest virtual address stored in a global into a host void pointer. */
static void *BhJava_AddrToPtr(u32 addr) {
    BhJavaAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a 32-bit guest virtual address into an s32 pointer without pointer casts. */
static s32 *BhJava_AddrToRawWords(u32 addr) {
    BhJavaAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.raw_words;
}

/* Returns the lava pool table base pointer from gJavaData_0003. */
static BhJavaLavaPool *BhJava_GetLavaPools(void) {
    void *raw = &gJavaData_0003;

    return raw;
}

/* Returns the active player/vehicle record referenced by gBhState_0019. */
static EraJavaStateBhJavaPlayerView *BhJava_GetPlayerView(void) {
    return BhJava_AddrToPtr(gBhState_0019);
}

/* Returns the base pointer to the 0x50-byte actor table at gBhState_0007. */
static EraJavaStateBhJavaActor *BhJava_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x10-byte articulated part table at gArenaWork_0002. */
static EraJavaStateBhJavaPart *BhJava_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the base pointer to the 0x68-byte actor archetype table at gArenaWork_0010. */
static EraJavaStateBhJavaActorType *BhJava_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Returns the base pointer to the 0x70-byte vehicle/player archetype table at gArenaWork_0018. */
static const BhJavaVehicleType *BhJava_GetVehicleTypes(void) {
    void *raw = &gArenaWork_0018;

    return raw;
}

/* Returns the base pointer to the 0x18-byte building table at gBhState_0015. */
static const EraJavaStateBhJavaBuildingSlot *BhJava_GetBuildings(void) {
    void *raw = &gBhState_0015;

    return raw;
}

/* Invokes AlienHarvesters_035 with its real cutscene-callback, mode, and flag parameters. */
static void BhJava_StartCutscene(BhJavaCutsceneCallbackFn callback, s16 mode, s32 flag) {
    void *fn_raw = AlienHarvesters_035;
    BhJavaStartCutsceneFn start_fn = fn_raw;

    start_fn(callback, mode, flag);
}

/* Registers a per-frame overlay task via World_RegisterOverlayHook using its real ABI. */
static void BhJava_RegisterOverlayTask(BhJavaVoidFn task_fn) {
    void *fn_raw = World_RegisterOverlayHook;
    BhJavaRegisterHookFn register_fn = fn_raw;

    (void)register_fn(task_fn);
}

/* Unregisters a per-frame overlay task via World_Routine_002 using its real ABI. */
static void BhJava_UnregisterOverlayTask(BhJavaVoidFn task_fn) {
    void *fn_raw = World_Routine_002;
    BhJavaUnregisterHookFn unregister_fn = fn_raw;

    (void)unregister_fn(task_fn);
}

/* Invokes BhWorld_TestBitmaskPair with its real two-argument signature. */
static s32 BhJava_TestWorldFlag(s32 group_idx, s32 bit_idx) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhJavaBitmaskTestFn test_fn = fn_raw;

    return test_fn(group_idx, bit_idx);
}

/* Updates Java storm wave/fog volume for interpolated altitudes in weather mode 3. */
static void BhJava_UpdateInterpolatedStormWave(
    s16 *fx_state,
    const EraJavaStateBhJavaPlayerView *player,
    s16 player_z,
    f32 rand_offset
) {
    f32 t = (f32)(BH_JAVA_LIGHTNING_HEIGHT_REF - player_z) / BH_JAVA_STORM_HEIGHT_SPAN;
    s16 wave_y = (s16)(player->pos_y - (s32)((2500.0f * t) + 1500.0f));
    f32 intensity = (f32)(((f64)(1.0f - t) * BH_JAVA_STORM_VOL_RANGE) +
                          BH_JAVA_STORM_VOL_BASE + (f64)rand_offset);

    WaveAnd_058(fx_state, BH_JAVA_WAVE_FX_TYPE_18C, player->pos_x, wave_y, player_z, intensity);
}

/* Emits lightning bolt, HUD flash, particle burst, and shockwave at an offset strike point. */
static void BhJava_EmitOffsetLightning(
    const EraJavaStateBhJavaPlayerView *player,
    s32 offset_scale_num,
    s32 offset_scale_den,
    s16 bolt_type
) {
    s16 off_x = (s16)(BH_JAVA_STORM_OFFSET_BASE - (Core_Routine_037() >> 5));
    s16 off_z = (s16)(BH_JAVA_STORM_OFFSET_BASE - (Core_Routine_037() >> 5));
    s16 sky_x = (s16)(player->pos_x + off_x);
    s16 sky_y = (s16)(player->pos_y + BH_JAVA_STORM_ALT_HIGH);
    s16 sky_z = (s16)(player->pos_z + off_z);
    s16 hit_x = (s16)(player->pos_x + ((off_x * offset_scale_num) / offset_scale_den));
    s16 hit_z = (s16)(player->pos_z + ((off_z * offset_scale_num) / offset_scale_den));
    s16 ground_y = (s16)(PlayerControl_012(hit_x, hit_z) >> 8);

    HudAnd_078(sky_x, sky_y, sky_z, hit_x, ground_y, hit_z, bolt_type);
    if (bolt_type == 5) {
        DestructiblesAnd_028(hit_x, ground_y, hit_z, 0xC8, 0xA, 8, 0x28U, 0xDCU, 0x50U, 0x50U, 0x50U);
        HudAnd_011(hit_x, ground_y, hit_z, 0, 0x7F, 0, 0x64U, 0xFFU, 0x10U, 2U, 0xD2U, 0xD2U, 0xFAU);
    } else {
        HudAnd_011(hit_x, ground_y, hit_z, 0, 0x7F, 0, 0x64U, 0xFFU, 0x10U, 2U, 0xD2U, 0xD2U, 0xFAU);
        DestructiblesAnd_028(hit_x, ground_y, hit_z, 0xC8, 0xA, 8, 0x28U, 0xDCU, 0x50U, 0x50U, 0x50U);
    }
    WaveAnd_046(hit_x, ground_y, hit_z, BH_JAVA_LIGHTNING_SCALE);
}

/* Advances the Java objective stage when the player enters the specified grid coordinate window. */
static void BhJava_AdvanceStageOnArea(s8 grid_x, s8 grid_z, s32 radius, u8 next_stage) {
    if (Render_Routine_013(grid_x, grid_z, radius) != 0) {
        World_Routine_007(next_stage);
    }
}

/* Triggers an enemy leap/launch cycle and resets its airborne countdown timers. */
static s32 BhJava_TriggerLaunch(EraJavaStateBhJavaActor *actor, s32 age_reset, s32 slot10_reset) {
    actor->flags |= BH_JAVA_FLAG_MASK_12_30;
    actor->anim_step = 0U;
    actor->slot_10 = (s16)slot10_reset;
    actor->age_counter = (s16)age_reset;
    return 1;
}

void Java_Task_036(void) {
    gJavaData_0031 = 0;
    Audio_SetMusicTrack(BH_JAVA_MUSIC_TRACK_5);
    BhJava_StartCutscene(Java_Task_035, BH_JAVA_CUTSCENE_MODE_0B, 1);
}

void Java_Task_037(void) {
    BhJavaLavaPool *pools = BhJava_GetLavaPools();
    s16 i;

    osSyncPrintf("Lava pools killed\n");
    for (i = 0; i < BH_JAVA_LAVA_POOL_COUNT; i++) {
        Java_Task_002(pools[i].handle);
        pools[i].handle = BH_JAVA_LAVA_POOL_INACTIVE;
    }
}

void Java_Task_038(void) {
    void *fog_raw = &gBhConst_0009;
    const BhJavaFogRangeEntry *fog_table = fog_raw;
    void *cfg_raw = &gBhConst_0008;
    const BhJavaStageConfig *stage_cfg = cfg_raw;
    void *fx_raw = &gJavaData_0032;
    s16 *fx_state = fx_raw;
    EraJavaStateBhJavaPlayerView *player = BhJava_GetPlayerView();
    BhJavaLavaPool *pools = BhJava_GetLavaPools();
    s16 base_fog = fog_table[gBhState_0004 - 1].near_dist;
    s16 target_fog = base_fog;
    f32 rand_offset;
    s16 player_z;

    if ((gBhState_0051 == BH_JAVA_WEATHER_MODE_2) && (stage_cfg[gBhState_0004].fog_height_override == 0U)) {
        target_fog = (s16)(s32)((f32)base_fog - ((f32)(player->pos_y - gArenaWork_0009) / BH_JAVA_FOG_HEIGHT_DIVISOR));
    }

    if (gBhConst_0007 < target_fog) {
        gBhConst_0007 += 1;
    } else if (target_fog < gBhConst_0007) {
        gBhConst_0007 -= 1;
    }

    if ((pools[0].handle == BH_JAVA_LAVA_POOL_INACTIVE) && (gBhState_0051 == BH_JAVA_WEATHER_MODE_2)) {
        s16 i;

        for (i = 0; i < BH_JAVA_LAVA_POOL_COUNT; i++) {
            if (pools[i].handle == BH_JAVA_LAVA_POOL_INACTIVE) {
                s16 ground_y = (s16)(PlayerControl_012(pools[i].pos_x, pools[i].pos_z) >> 8);

                pools[i].handle = Java_Task_001(pools[i].pos_x, ground_y, pools[i].pos_z, pools[i].kind);
            }
        }
    }

    DestructiblesAnd_061(BH_JAVA_DESTRUCTIBLE_PARAM_1F4);
    rand_offset = (f32)(Core_Routine_037() % 100) / 2000.0f;

    if (gBhState_0051 != BH_JAVA_WEATHER_MODE_3) {
        WaveAnd_058(
            fx_state,
            BH_JAVA_WAVE_FX_TYPE_18C,
            player->pos_x,
            (s16)(player->pos_y - BH_JAVA_STORM_ALT_LOW),
            player->pos_z,
            (f32)((f64)rand_offset + BH_JAVA_STORM_VOL_BASE)
        );
        if (((gBhState_0017 % BH_JAVA_STORM_TICK_400) == 0U) &&
            ((gBhState_0017 == BH_JAVA_STORM_TICK_400) ||
             ((gBhState_0017 >= BH_JAVA_STORM_TICK_401) && ((Core_Routine_037() % 10) == 0)))) {
            (void)PlayerControl_053(-0x50, 0x50, 0);
        }
        return;
    }

    player_z = player->pos_z;
    if (player_z >= BH_JAVA_LIGHTNING_HEIGHT_HIGH) {
        osSyncPrintf("Damage\n");
        WaveAnd_058(
            fx_state,
            BH_JAVA_WAVE_FX_TYPE_18C,
            player->pos_x,
            (s16)(player->pos_y - BH_JAVA_STORM_ALT_HIGH),
            player->pos_z,
            BH_JAVA_STORM_VOL_HIGH
        );
        if (((gBhState_0017 % BH_JAVA_STORM_TICK_10) == 0U) &&
            ((Core_Routine_037() % 4) == 0) &&
            (PlayerControl_053(-0x50, 0x50, 1) != 0)) {
            s16 off_x = (s16)(BH_JAVA_STORM_OFFSET_BASE - (Core_Routine_037() >> 5));
            s16 off_z = (s16)(BH_JAVA_STORM_OFFSET_BASE - (Core_Routine_037() >> 5));
            s16 hit_x = player->pos_x;
            s16 hit_y = player->pos_y;
            s16 hit_z = player->pos_z;
            s16 damage = (player->vehicle_type != 0U) ? BH_JAVA_LIGHTNING_DMG_VEHICLE : BH_JAVA_LIGHTNING_DMG_ON_FOOT;

            (void)HudAnd_078(
                (s16)(hit_x + off_x),
                (s16)(hit_y + BH_JAVA_STORM_ALT_HIGH),
                (s16)(hit_z + off_z),
                hit_x,
                hit_y,
                hit_z,
                6
            );
            HudAnd_011(hit_x, hit_y, hit_z, 0, 0x7F, 0, 0x64U, 0xFFU, 0x18U, 2U, 0xD2U, 0xD2U, 0xFAU);
            HudAnd_070(hit_x, hit_y, hit_z, 0xC8, 0xC8U, 0xC8U, 0xFFU);
            DestructiblesAnd_028(hit_x, hit_y, hit_z, 0xC8, 0xA, 8, 0x28U, 0xDCU, 0x50U, 0x50U, 0x50U);
            DestructiblesAnd_067(0xFF);
            WaveAnd_046(hit_x, hit_y, hit_z, BH_JAVA_LIGHTNING_SCALE);
            WeaponsAnd_052(BhJava_AddrToRawWords(gBhState_0019), damage);
        }
    } else if (player_z >= BH_JAVA_LIGHTNING_HEIGHT_MID) {
        BhJava_UpdateInterpolatedStormWave(fx_state, player, player_z, rand_offset);
        if (((gBhState_0017 % BH_JAVA_STORM_TICK_10) == 0U) &&
            ((Core_Routine_037() % 8) == 0) &&
            (PlayerControl_053(-0x50, 0x50, 1) != 0)) {
            BhJava_EmitOffsetLightning(player, 1, 2, 5);
        }
    } else if (player_z >= BH_JAVA_LIGHTNING_HEIGHT_LOW) {
        BhJava_UpdateInterpolatedStormWave(fx_state, player, player_z, rand_offset);
        if (((gBhState_0017 % BH_JAVA_STORM_TICK_10) == 0U) &&
            ((Core_Routine_037() % 12) == 0) &&
            (PlayerControl_053(-0x50, 0x50, 1) != 0)) {
            BhJava_EmitOffsetLightning(player, 2, 1, 4);
        }
    } else {
        WaveAnd_058(
            fx_state,
            BH_JAVA_WAVE_FX_TYPE_18C,
            player->pos_x,
            (s16)(player->pos_y - BH_JAVA_STORM_ALT_LOW),
            player_z,
            (f32)((f64)rand_offset + BH_JAVA_STORM_VOL_BASE)
        );
        if (((gBhState_0017 % BH_JAVA_STORM_TICK_100) == 0U) && ((Core_Routine_037() % 10) == 0)) {
            osSyncPrintf("CREATE LIGHTNING!\n");
            (void)PlayerControl_053(-0x50, 0x50, 0);
        }
    }
}

void Java_Task_039(void) {
    BhJava_RegisterOverlayTask(Java_Task_038);
}

void Java_Task_040(void) {
    BhJava_UnregisterOverlayTask(Java_Task_038);
}

void Java_Task_041(void) {
    switch (gBhState_0005) {
    case BH_JAVA_OBJ_STAGE_0:
        BhJava_AdvanceStageOnArea(-0x11, 0x43, 2, (u8)BH_JAVA_OBJ_STAGE_1);
        break;
    case BH_JAVA_OBJ_STAGE_1:
        if (BhJava_TestWorldFlag(0, BH_JAVA_WORLD_FLAG_01) != 0) {
            World_Routine_007((u8)BH_JAVA_OBJ_STAGE_2);
        }
        break;
    case BH_JAVA_OBJ_STAGE_2:
        BhJava_AdvanceStageOnArea(0x2C, 0x61, 3, (u8)BH_JAVA_OBJ_STAGE_3);
        break;
    case BH_JAVA_OBJ_STAGE_3:
        BhJava_AdvanceStageOnArea(0x5B, 0x5F, 3, (u8)BH_JAVA_OBJ_STAGE_4);
        break;
    case BH_JAVA_OBJ_STAGE_4:
        BhJava_AdvanceStageOnArea(0x49, 0x23, 2, (u8)BH_JAVA_OBJ_STAGE_5);
        break;
    case BH_JAVA_OBJ_STAGE_5:
        BhJava_AdvanceStageOnArea(0x4E, 0x12, 2, (u8)BH_JAVA_OBJ_STAGE_6);
        break;
    case BH_JAVA_OBJ_STAGE_6:
        BhJava_AdvanceStageOnArea(0x6A, -0x0B, 3, (u8)BH_JAVA_OBJ_STAGE_7);
        break;
    case BH_JAVA_OBJ_STAGE_9:
        BhJava_AdvanceStageOnArea(7, -0x50, 8, (u8)BH_JAVA_OBJ_STAGE_10);
        break;
    case BH_JAVA_OBJ_STAGE_10:
        BhJava_AdvanceStageOnArea(-0x2F, -0x46, 3, (u8)BH_JAVA_OBJ_STAGE_11);
        break;
    case BH_JAVA_OBJ_STAGE_11:
        BhJava_AdvanceStageOnArea(-0x64, -0x23, 6, (u8)BH_JAVA_OBJ_STAGE_12);
        break;
    case BH_JAVA_OBJ_STAGE_12:
        if (BhJava_TestWorldFlag(0, BH_JAVA_WORLD_FLAG_21) != 0) {
            World_Routine_007((u8)BH_JAVA_OBJ_STAGE_13);
        }
        break;
    default:
        break;
    }
}

void Java_Task_042(u8 actor_idx) {
    EraJavaStateBhJavaActor *actor = &BhJava_GetActors()[actor_idx];
    EraJavaStateBhJavaPart *parts = BhJava_GetParts();
    EraJavaStateBhJavaActorType *aux = &BhJava_GetActorTypes()[actor->aux_idx];
    EraJavaStateBhJavaPlayerView *player = BhJava_GetPlayerView();
    void *attack_fn_raw = CameraAnd_045;
    BhJavaAttackStartFn attack_start_fn = attack_fn_raw;

    s16 root_part_idx = actor->root_part_idx;
    EraJavaStateBhJavaPart *part_a = &parts[root_part_idx];
    s8 part_b_id = part_a->child_c;
    EraJavaStateBhJavaPart *part_b = &parts[part_b_id];
    s8 part_c_id = part_b->child_c;
    s8 part_d_id = parts[part_c_id].child_d;
    s8 part_e_id = parts[part_d_id].child_d;
    Vec3s local_pos;
    BhJavaVec3i world_pos;
    s16 target_dist;

    WorldGrid_060(actor_idx, &actor->base_yaw);
    part_a->angle_06 = (u16)actor->yaw;
    part_b->angle_06 = (u16)(s16)(-actor->yaw);
    CameraAnd_036(actor_idx, (s16)part_b_id);

    local_pos.x = 0x3C;
    local_pos.y = -8;
    local_pos.z = 0x70;
    SceneAnd_080(part_b_id, &local_pos.x, &world_pos.x);

    local_pos.x = (s16)world_pos.x;
    local_pos.y = (s16)world_pos.y;
    local_pos.z = (s16)world_pos.z;
    SceneAnd_080((s8)root_part_idx, &local_pos.x, &world_pos.x);

    aux->world_off_x = (s16)world_pos.x;
    aux->world_off_y = (s16)world_pos.y;
    aux->world_off_z = (s16)world_pos.z;

    target_dist = CameraAnd_012(&player->pos_x, &actor->pos_x);

    if ((BhJava_TestWorldFlag(0, BH_JAVA_WORLD_FLAG_11) != 0) &&
        (BhJava_TestWorldFlag(0, BH_JAVA_WORLD_FLAG_2C) == 0) &&
        (CameraAnd_014(actor_idx, (u16)BH_JAVA_DETECT_MASK_0418) != 0)) {
        const EraJavaStateBhJavaBuildingSlot *buildings = BhJava_GetBuildings();
        const EraJavaStateBhJavaBuildingSlot *anchor = &buildings[BH_JAVA_ANCHOR_BUILDING_IDX];

        actor->flags &= ~BH_JAVA_FLAG_BIT_27;
        actor->home_x = anchor->pos_x;
        actor->home_y = anchor->pos_y;
        actor->home_z = anchor->pos_z;
        if (attack_start_fn(actor_idx, 0, 0x28U) != 0) {
            actor->cooldown = 5;
        }
    } else {
        s16 charge_limit = (gBhState_0004 == BH_JAVA_ERA_MODE_1) ? 0x3C : 0x1E;

        if ((CameraAnd_014(actor_idx, (u16)BH_JAVA_DETECT_MASK_0830) != 0) && (target_dist < BH_JAVA_ATTACK_DIST_MAX)) {
            actor->timer_26 = (u8)(actor->timer_26 + 1U);
            if ((charge_limit + 0x28) < (s32)actor->timer_26) {
                actor->cooldown = 0x28;
                actor->flags &= ~BH_JAVA_FLAG_BIT_13;
                actor->timer_26 = 0U;
            }
            if (attack_start_fn(actor_idx, 0, 0x28U) != 0) {
                actor->anim_step = 0U;
                actor->cooldown = 6;
                actor->flags |= BH_JAVA_FLAG_MASK_12_13_15;
            }
        } else {
            actor->timer_26 = 0U;
            actor->cooldown = 0;
        }

        if ((actor->flags & BH_JAVA_FLAG_MASK_12_15) != 0U) {
            s16 joint_pair[2];

            joint_pair[0] = ((actor->flags & BH_JAVA_FLAG_BIT_26) != 0U) ? (s16)part_c_id : (s16)part_d_id;
            joint_pair[1] = (s16)part_e_id;
            if (WorldGrid_075(actor_idx, 2U, 2, joint_pair, &gJavaData_0007) == BH_JAVA_GRID_STEP_DONE) {
                actor->flags &= ~BH_JAVA_FLAG_BIT_15;
            }
        }
    }

    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }
}

void Java_Task_043(s32 actor_idx_arg) {
    u8 actor_idx = (u8)(actor_idx_arg & BH_JAVA_INDEX_MASK_U8);
    EraJavaStateBhJavaActor *actor = &BhJava_GetActors()[actor_idx];
    const EraJavaStateBhJavaActorType *aux = &BhJava_GetActorTypes()[actor->aux_idx];

    if ((actor->flags & BH_JAVA_FLAG_ACTIVE_MASK) != 0U) {
        u16 radius = (u16)aux->debris_id;

        DestructiblesAnd_035(actor->pos_x, (s16)(actor->pos_y + 0x14), actor->pos_z, radius, 0U);
        actor->slot_24 = PlayerControl_081(actor->pos_x, (s16)(actor->pos_y + 0x64), actor->pos_z, 2);
        actor->age_counter = 0x5A;
        actor->init_flag = 0;
        (void)HudAnd_001(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            (u16)(aux->debris_id + 0x32),
            0x5AU,
            0xF0U,
            0x78U,
            0U
        );
    }
}

void Java_Task_044(s32 actor_idx_arg) {
    u8 actor_idx = (u8)(actor_idx_arg & BH_JAVA_INDEX_MASK_U8);
    EraJavaStateBhJavaActor *actors = BhJava_GetActors();
    EraJavaStateBhJavaActor *actor = &actors[actor_idx];
    EraJavaStateBhJavaPart *parts = BhJava_GetParts();
    const EraJavaStateBhJavaActorType *aux_table = BhJava_GetActorTypes();
    EraJavaStateBhJavaPart *part_1;
    EraJavaStateBhJavaPart *part_2;
    EraJavaStateBhJavaPart *part_3;
    u8 part_4_idx;

    if ((actor->flags & BH_JAVA_FLAG_BIT_20) == 0U) {
        Java_Task_043((s32)actor_idx);
        return;
    }

    part_1 = &parts[(u8)parts[(u8)actor->root_part_idx].child_c];
    part_2 = &parts[(u8)part_1->child_c];
    part_3 = &parts[(u8)part_2->child_d];
    part_4_idx = (u8)part_3->child_d;

    if (actor->age_counter < 0x51) {
        EraJavaStateBhJavaPart *part_4 = &parts[part_4_idx];
        s32 world_x;
        s32 world_y;
        s32 world_z;
        s16 age = actor->age_counter;

        WeaponsAnd_070(
            &actor->pos_x,
            (s16)(part_4->pos_x + part_1->pos_x),
            (s16)(part_4->pos_y + part_1->pos_y),
            (s16)(part_4->pos_z + part_1->pos_z),
            &world_x,
            &world_y,
            &world_z
        );

        if (age >= 0x4B) {
            part_4->pos_y = (s16)(part_4->pos_y + 0xA);
            if (actor->slot_24 != BH_JAVA_EFFECT_DISABLED) {
                PlayerControl_079((s16)world_x, (s16)world_y, (s16)world_z, actor->child_actor_idx, 2U);
            }
        } else if (age == 0x4A) {
            u8 spawned_idx;
            EraJavaStateBhJavaActor *spawned;

            part_4->pos_y = (s16)(part_4->pos_y + 0xA);
            spawned_idx = WorldGrid_016(BH_JAVA_SPAWN_KIND_0D);
            spawned = &actors[spawned_idx];

            actor->child_actor_idx = spawned_idx;
            actor->timer_26 = 0U;
            spawned->ready_y = (s16)(world_y + 0xA);
            spawned->slot_1B = actor->slot_1B;
            spawned->spawn_x = (s16)world_x;
            spawned->pos_x = (s16)world_x;
            spawned->spawn_z = (s16)world_z;
            spawned->pos_z = (s16)world_z;
            spawned->spawn_y = spawned->ready_y;
            spawned->pos_y = spawned->ready_y;
            spawned->flags |= BH_JAVA_FLAG_BIT_30;
            spawned->speed_12 = 0x200;
            spawned->yaw = actor->yaw;
            spawned->base_yaw = actor->yaw;
            (void)WorldGrid_025((s32)spawned_idx);
        } else if (actor->timer_26 == 0U) {
            EraJavaStateBhJavaActor *child = &actors[(s8)actor->child_actor_idx];

            if ((child->flags & BH_JAVA_FLAG_ACTIVE_MASK) != 0U) {
                CameraAnd_065((s16)part_4_idx);
                actor->timer_26 = 1U;
            } else {
                child->ready_y = (s16)(world_y + 0xA);
                part_4->pos_y = (s16)(part_4->pos_y + 0xA);
                if (actor->slot_24 != BH_JAVA_EFFECT_DISABLED) {
                    PlayerControl_079((s16)world_x, (s16)world_y, (s16)world_z, actor->child_actor_idx, 2U);
                }
            }
        }
    }

    if (part_3->yaw_0A < 0x1000U) {
        part_3->yaw_0A = (u16)(part_3->yaw_0A + 0x400U);
        part_2->yaw_0A = (u16)(part_2->yaw_0A + 0x400U);
    }

    if (actor->age_counter < 0x4A) {
        part_1->angle_06 = (u16)(part_1->angle_06 + 0x96U);
        if (((s32)actor->age_counter % ((Core_Routine_037() % 7) + 1)) == 0) {
            u16 rx = (u16)Core_Routine_037();
            u16 ry = (u16)Core_Routine_037();
            u16 rz = (u16)Core_Routine_037();
            s16 px = (s16)(((s32)rx % 100) + actor->pos_x - 0x32);
            s16 py = (s16)(((s32)ry % 100) + actor->pos_y - 0x32);
            s16 pz = (s16)(((s32)rz % 100) + actor->pos_z - 0x32);
            u16 radius = (u16)((Core_Routine_037() % 20) + 0x14);

            DestructiblesAnd_037(px, py, pz, radius, 0U);
        }
    }

    if (actor->age_counter == 1) {
        u16 radius = (u16)(u32)((f64)aux_table[actor->aux_idx].debris_id * BH_JAVA_DEBRIS_RADIUS_SCALE);

        DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, radius, 6U);
    }
}

s32 Java_Task_045(u8 actor_idx, s32 age_reset, s32 slot10_reset) {
    EraJavaStateBhJavaActor *actor = &BhJava_GetActors()[actor_idx];
    void *slope_fn_raw = BuildingsAnd_068;
    BhJavaSlopeSampleFn sample_slope = slope_fn_raw;
    s32 launched = 0;

    actor->pitch_0A = sample_slope(actor_idx, actor->yaw);
    actor->roll_08 = sample_slope(actor_idx, (s16)(actor->yaw + BH_JAVA_QUARTER_TURN));

    if (((PlayerControl_012(actor->pos_x, actor->pos_z) >> 8) + 0x12C) < actor->pos_y) {
        CameraAnd_064(&actor->pos_x);
    }

    if ((actor->flags & BH_JAVA_FLAG_BIT_30) != 0U) {
        actor->yaw = actor->base_yaw;
        if (gArenaWork_0009 < actor->pos_y) {
            actor->slot_10 = (s16)(actor->slot_10 + 0x30);
        }
        if ((actor->status_47 & BH_JAVA_SLOT47_BIT_2) != 0U) {
            actor->speed_12 = 0;
        }
        if (((actor->status_47 & BH_JAVA_SLOT47_BIT_1) != 0U) &&
            ((actor->prev_slot_10 == 0) || (actor->slot_10 != 0))) {
            launched = BhJava_TriggerLaunch(actor, age_reset, slot10_reset);
        }
        actor->prev_slot_10 = actor->slot_10;
    } else {
        actor->speed_12 = 0;
        if (actor->age_counter != 0) {
            actor->age_counter = (s16)(actor->age_counter - 1);
        } else {
            launched = BhJava_TriggerLaunch(actor, age_reset, slot10_reset);
        }
        if ((actor->status_47 & BH_JAVA_SLOT47_BIT_0) != 0U) {
            actor->age_counter = 0;
        }
    }

    return launched;
}

void Java_Task_046(u8 actor_idx) {
    EraJavaStateBhJavaActor *actor = &BhJava_GetActors()[actor_idx];

    if (((actor->flags & BH_JAVA_FLAG_BIT_13) != 0U) && (actor->age_counter >= 0xF)) {
        CameraAnd_064(&actor->pos_x);
    }

    if (actor->age_counter == 0xE) {
        EraJavaStateBhJavaPlayerView *player = BhJava_GetPlayerView();
        const BhJavaVehicleType *vehicle_types = BhJava_GetVehicleTypes();
        const EraJavaStateBhJavaActorType *aux_table = BhJava_GetActorTypes();
        s32 gap = ((s32)CameraAnd_013(&player->pos_x, &actor->pos_x) -
                   (s32)vehicle_types[player->vehicle_type].hit_radius) -
                  (s32)aux_table[actor->aux_idx].debris_id;

        if ((CameraAnd_014(actor_idx, (u16)BH_JAVA_FLAG_BIT_11) != 0) &&
            (gap < BH_JAVA_LUNGE_GAP_MAX)) {
            actor->flags |= BH_JAVA_FLAG_BIT_13;
        }
    }
}

void Java_Task_047(u8 actor_idx) {
    EraJavaStateBhJavaActor *actor = &BhJava_GetActors()[actor_idx];
    EraJavaStateBhJavaPart *parts = BhJava_GetParts();
    const EraJavaStateBhJavaActorType *aux_table = BhJava_GetActorTypes();
    s32 launched = 0;

    if (actor->ready_y != 0) {
        actor->pos_y = actor->ready_y;
        actor->ready_y = 0;
    } else {
        launched = Java_Task_045(actor_idx, 0x14, 0x180);
    }

    if ((actor->status_47 & BH_JAVA_SLOT47_BIT_3) != 0U) {
        CameraAnd_064(&actor->pos_x);
    }

    if ((actor->flags & BH_JAVA_FLAG_BIT_30) != 0U) {
        if ((launched != 0) && ((actor->status_47 & BH_JAVA_SLOT47_BIT_0) == 0U)) {
            actor->speed_12 = aux_table[actor->aux_idx].launch_speed;
        }
        (void)WorldGrid_060(actor_idx, &actor->base_yaw);
        if ((actor->flags & BH_JAVA_FLAG_BIT_12) != 0U) {
            s8 child_c = parts[actor->root_part_idx].child_c;
            s16 joint_pair[2];

            joint_pair[0] = (s16)child_c;
            joint_pair[1] = (s16)parts[child_c].child_d;
            if (WorldGrid_075(actor_idx, 2U, 2, joint_pair, &gJavaData_0008) == BH_JAVA_GRID_STEP_DONE) {
                actor->flags &= ~BH_JAVA_FLAG_BIT_12;
            }
        }
    } else {
        Java_Task_046(actor_idx);
    }

    if (((actor->flags & BH_JAVA_FLAG_BIT_13) != 0U) && ((gBhState_0017 & 1U) != 0U)) {
        actor->flags |= BH_JAVA_FLAG_BIT_31;
    }
}
