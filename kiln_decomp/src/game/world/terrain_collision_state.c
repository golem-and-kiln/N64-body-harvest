/* Actor proximity pursuit, human rescue counters, and level trigger/wave state management. */
#include "game_api.h"
#include "world/terrain_collision_state.h"

STATIC_ASSERT(sizeof(BhTriggerActorSlot) == 0x50, "BhTriggerActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhTriggerActorFlagsSlice) == 0x50, "BhTriggerActorFlagsSlice must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhTriggerVehicleHealthSlice) == 0x5C, "BhTriggerVehicleHealthSlice must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhTriggerBuildingFlagsSlice) == 0x18, "BhTriggerBuildingFlagsSlice must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhTriggerEntry) == 0x10, "BhTriggerEntry must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhTriggerWaveSlot) == 0x14, "BhTriggerWaveSlot must be 0x14 bytes");

/* Resolves the active player/vehicle struct from the 32-bit guest address in gBhState_0019. */
static const BhTriggerPlayerEntity *BhTrigger_GetPlayerEntity(void) {
    BhTriggerAddrConv conv = { 0 };

    conv.addr = (uintptr_t)gBhState_0019;
    return conv.ptr;
}

/* Returns the base pointer to the 0x50-byte actor table at gBhState_0007. */
static BhTriggerActorSlot *BhTrigger_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x10-byte trigger array at gArenaWork_0094. */
static BhTriggerEntry *BhTrigger_GetTriggers(void) {
    void *raw = &gArenaWork_0094;

    return raw;
}

/* Returns the base pointer to the 0x14-byte level wave table at gArenaWork_0096. */
static BhTriggerWaveSlot *BhTrigger_GetWaves(void) {
    void *raw = &gArenaWork_0096;

    return raw;
}

/* Returns the 32-bit guest address of the default wave trigger handler TerrainCollision_078. */
static u32 BhTrigger_GetDefaultCallbackAddr(void) {
    BhTriggerAddrConv conv = { 0 };

    conv.trigger_fn = TerrainCollision_078;
    return (u32)conv.addr;
}

/* Returns nonzero when a trigger entry uses TerrainCollision_078 (explicitly or via NULL). */
static s32 BhTrigger_UsesDefaultCallback(const BhTriggerEntry *entry) {
    return (entry->callback_addr == BhTrigger_GetDefaultCallbackAddr()) || (entry->callback_addr == 0U);
}

/* Synchronizes coarse tile coordinates from the referenced wave entry on delayed default timers. */
static void BhTrigger_SyncTimerTileCoords(BhTriggerEntry *entry) {
    if ((entry->kind == BH_TRIGGER_KIND_TIMER) &&
        ((u32)(entry->timer_tick - gBhState_0017) >= BH_TRIGGER_TIMER_TILE_MIN_DELAY) &&
        BhTrigger_UsesDefaultCallback(entry)) {
        const BhTriggerWaveSlot *waves = BhTrigger_GetWaves();
        const BhTriggerWaveSlot *wave = &waves[entry->wave_idx];

        entry->tile_x = (s8)(wave->pos_x >> BH_TRIGGER_TILE_SHIFT);
        entry->tile_z = (s8)(wave->pos_z >> BH_TRIGGER_TILE_SHIFT);
    }
}

/* Invokes BhWorld_TestBitmaskPair using its real two-argument s32-returning ABI. */
static s32 BhTrigger_TestBitmaskPair(s32 high_word, s32 bit_index) {
    BhTriggerAddrConv conv = { 0 };

    conv.void_fn = BhWorld_TestBitmaskPair;
    return conv.bitmask_test_fn(high_word, bit_index);
}

/* Checks whether a wave entry's required-set and required-clear world bitmask bits are satisfied. */
static s32 BhTrigger_CheckWaveBitmaskGate(const BhTriggerWaveSlot *wave) {
    u8 req_bit = wave->req_bit_0D;
    u8 clear_bit = wave->clear_bit_0C;

    if ((req_bit != BH_TRIGGER_BITMASK_SKIP) && (BhTrigger_TestBitmaskPair(0, (s32)req_bit) == 0)) {
        return FALSE;
    }
    if ((clear_bit != BH_TRIGGER_BITMASK_SKIP) && (BhTrigger_TestBitmaskPair(0, (s32)clear_bit) != 0)) {
        return FALSE;
    }

    return TRUE;
}

/* Advances a timer trigger's deadline when paused in another area and reports whether it expired. */
static s32 BhTrigger_TickWaveTimer(BhTriggerEntry *trigger, const BhTriggerWaveSlot *waves) {
    if (BhTrigger_UsesDefaultCallback(trigger) &&
        (gBhState_0051 != (s32)waves[trigger->wave_idx].area_id_12)) {
        trigger->timer_tick += 1U;
    }

    return ((u32)gArenaWork_0023 >= trigger->timer_tick) ? 1 : 0;
}

/* Removes trigger slot *idx by swapping in the last active trigger and adjusting the loop cursor. */
static void BhTrigger_RemoveAtIndex(BhTriggerEntry *triggers, s32 *count, s32 *idx) {
    s32 new_count = *count - 1;

    gArenaWork_0095 = new_count;
    *count = new_count;
    if (*idx < new_count) {
        triggers[*idx] = triggers[new_count];
        *idx = (*idx - 1) & BH_TRIGGER_INDEX_BYTE_MASK;
    }
}

/* Updates an actor's pursuit speed, target coordinates, and chase flags relative to the player. */
void TerrainCollision_037(s32 actor_idx) {
    u8 idx = (u8)(actor_idx & BH_TRIGGER_INDEX_BYTE_MASK);
    BhTriggerActorSlot *actor = &BhTrigger_GetActors()[idx];
    const BhTriggerPlayerEntity *player = BhTrigger_GetPlayerEntity();
    s16 dx = (s16)(actor->pos_x - player->pos_x);
    s16 neg_dx = (s16)(-dx);
    s16 abs_dx = (neg_dx < dx) ? dx : neg_dx;
    s16 dz = (s16)(actor->pos_z - player->pos_z);
    s16 neg_dz = (s16)(-dz);
    s16 abs_dz = (neg_dz < dz) ? dz : neg_dz;
    s16 manhattan_dist;

    (void)WorldGrid_060(idx, &actor->move_yaw);
    manhattan_dist = (s16)(abs_dz + abs_dx);

    if (manhattan_dist < BH_TRIGGER_CHASE_FAR_DIST) {
        s16 speed = actor->speed_12;

        actor->target_x = player->pos_x;
        actor->target_z = player->pos_z;
        if (speed < BH_TRIGGER_CHASE_SPEED_CAP) {
            actor->speed_12 = (s16)(speed + BH_TRIGGER_CHASE_ACCEL);
        }
        actor->flags |= BH_TRIGGER_ACTOR_CHASE_FLAGS;

        if (manhattan_dist < BH_TRIGGER_CHASE_MID_DIST) {
            actor->speed_12 = BH_TRIGGER_CHASE_MID_SPEED;
            if (manhattan_dist < BH_TRIGGER_CHASE_NEAR_DIST) {
                if ((player->pos_x & 1) == 0) {
                    actor->move_yaw = (s16)(actor->move_yaw + BH_TRIGGER_CHASE_TURN_STEP);
                } else {
                    actor->move_yaw = (s16)(actor->move_yaw - BH_TRIGGER_CHASE_TURN_STEP);
                }
                actor->speed_12 = BH_TRIGGER_CHASE_NEAR_SPEED;
            }
        }
    } else {
        s16 speed = actor->speed_12;

        if (speed > 0) {
            actor->speed_12 = (s16)(speed - BH_TRIGGER_CHASE_DECEL);
            return;
        }
        actor->flags &= ~BH_TRIGGER_ACTOR_CHASE_FLAGS;
    }
}

/* Adds rescued humans to both the current total and bonus rescued counter. */
void TerrainCollision_038(u8 rescued_count) {
    gBhState_0180 = (s16)(gBhState_0180 + rescued_count);
    gBhState_0425 = (s16)(gBhState_0425 + rescued_count);
}

/* Increments the total and lost-human counters by one. */
void TerrainCollision_039(void) {
    gBhState_0180 = (s16)(gBhState_0180 + 1);
    gBhState_0424 = (s16)(gBhState_0424 + 1);
}

/* Transitions active actors in gArenaWork_0069 from idle or convert states during area setup. */
void TerrainCollision_040(void) {
    const u8 *active_actors = &gArenaWork_0069;
    BhTriggerActorSlot *actors = BhTrigger_GetActors();
    s16 i = 0;

    while ((s32)i < (s32)gArenaWork_0070) {
        u8 actor_idx = active_actors[i];
        BhTriggerActorSlot *actor = &actors[actor_idx];
        u8 state = actor->state_24;

        if (state == BH_TRIGGER_ACTOR_STATE_IDLE) {
            TerrainCollision_031(actor_idx, 1, 0, 0U);
        } else if (state == BH_TRIGGER_ACTOR_STATE_CONVERT) {
            actor->state_24 = BH_TRIGGER_ACTOR_STATE_ALT;
        }
        i += 1;
    }
}

/* Clears all trigger slots in gArenaWork_0094 and resets the trigger tick and count. */
void TerrainCollision_041(void) {
    BhTriggerEntry *triggers = BhTrigger_GetTriggers();
    s32 i;

    for (i = 0; i < BH_TRIGGER_MAX_COUNT; i++) {
        triggers[i].kind = BH_TRIGGER_KIND_INACTIVE;
    }
    gArenaWork_0023 = 0;
    gArenaWork_0095 = 0;
}

/* Appends a trigger descriptor to gArenaWork_0094 without modifying its tile coordinates. */
s16 TerrainCollision_042(void *trigger_ptr) {
    BhTriggerEntry *triggers = BhTrigger_GetTriggers();
    const BhTriggerEntry *src = trigger_ptr;
    s32 idx = gArenaWork_0095;

    if (idx >= BH_TRIGGER_MAX_COUNT) {
        Core_Routine_044("nextTrigger < MAX_GAME_TRIGGERS", "src/trigger.c", BH_TRIGGER_ASSERT_LINE_042);
        idx = gArenaWork_0095;
    }
    if (idx >= BH_TRIGGER_MAX_COUNT) {
        return BH_TRIGGER_INVALID_INDEX;
    }

    triggers[idx] = *src;
    gArenaWork_0095 = idx + 1;
    return (s16)idx;
}

/* Writes a trigger descriptor into slot 0 after syncing coarse tile coordinates if applicable. */
void TerrainCollision_043(u8 *trigger_bytes) {
    void *entry_raw = trigger_bytes;
    BhTriggerEntry *entry = entry_raw;
    BhTriggerEntry *triggers = BhTrigger_GetTriggers();

    BhTrigger_SyncTimerTileCoords(entry);
    triggers[0] = *entry;
}

/* Appends a trigger descriptor to gArenaWork_0094 after syncing coarse tile coordinates if applicable. */
s16 TerrainCollision_044(s32 *trigger_words) {
    void *entry_raw = trigger_words;
    BhTriggerEntry *entry = entry_raw;
    BhTriggerEntry *triggers = BhTrigger_GetTriggers();
    s32 idx = gArenaWork_0095;

    if (idx >= BH_TRIGGER_MAX_COUNT) {
        Core_Routine_044("nextTrigger < MAX_GAME_TRIGGERS", "src/trigger.c", BH_TRIGGER_ASSERT_LINE_044);
        idx = gArenaWork_0095;
    }
    if (idx >= BH_TRIGGER_MAX_COUNT) {
        return BH_TRIGGER_INVALID_INDEX;
    }

    BhTrigger_SyncTimerTileCoords(entry);
    idx = gArenaWork_0095;
    triggers[idx] = *entry;
    gArenaWork_0095 = idx + 1;
    return (s16)idx;
}

/* Initializes level trigger tile coordinates, wave area assignments, and stage processor state. */
void TerrainCollision_045(void) {
    void *last_trigger_raw = &gArenaWork_0805;
    BhTriggerEntry *trigger = last_trigger_raw;
    BhTriggerWaveSlot *waves = BhTrigger_GetWaves();
    void *waves_end_raw = &gArenaWork_0097;
    const BhTriggerWaveSlot *waves_end = waves_end_raw;
    void *wave_flags_raw = &gBhState_0171;
    u8 *wave_flags = wave_flags_raw;
    BhTriggerWaveSlot *wave;
    s32 i;

    gArenaWork_0023 = 0;
    gArenaWork_0303 = 0;

    for (i = BH_TRIGGER_MAX_COUNT - 1; i >= 0; i--, trigger--) {
        if (trigger->kind == BH_TRIGGER_KIND_TIMER) {
            const BhTriggerWaveSlot *linked_wave = &waves[trigger->wave_idx];

            trigger->tile_x = (s8)(linked_wave->pos_x >> BH_TRIGGER_TILE_SHIFT);
            trigger->tile_z = (s8)(linked_wave->pos_z >> BH_TRIGGER_TILE_SHIFT);
        }
    }

    wave = waves;
    while (wave != waves_end) {
        *wave_flags = 0U;
        wave->active_count_10 = 0U;
        wave->area_id_12 = (u8)TerrainCollision_106(wave->pos_x, wave->pos_z);
        wave->slot_13 = BH_TRIGGER_WAVE_SLOT_UNSET;
        wave++;
        wave_flags++;
    }

    /* Retail debug log stubs (BhDebug_NoOpStub is a stripped printf in ROM). */
    osSyncPrintf("*********************\n");
    osSyncPrintf("proc states:%d\n", gBhState_0026);
    osSyncPrintf("********************\n");

    if (gBhState_0004 != BH_TRIGGER_ERA_COMET) {
        GameLoop_066();
        TerrainCollision_096(gBhState_0026);
        TerrainCollision_097(gBhState_0026);
    }
}

/* Evaluates all active level triggers each frame, compacts cleared slots, and fires callbacks. */
void TerrainCollision_046(void) {
    BhTriggerEntry *triggers = BhTrigger_GetTriggers();
    const BhTriggerWaveSlot *waves = BhTrigger_GetWaves();
    const BhTriggerPlayerEntity *player = BhTrigger_GetPlayerEntity();
    void *actor_flags_raw = &gBhState_0030;
    const BhTriggerActorFlagsSlice *actor_flags = actor_flags_raw;
    void *veh_health_raw = &gBhState_0202;
    const BhTriggerVehicleHealthSlice *veh_health = veh_health_raw;
    void *bldg_flags_raw = &gBhState_0016;
    const BhTriggerBuildingFlagsSlice *bldg_flags = bldg_flags_raw;
    s32 count = gArenaWork_0095;
    s32 i = 0;

    while (i < count) {
        BhTriggerEntry *trigger = &triggers[i];
        s32 fired = 0;

        switch (trigger->kind) {
        case BH_TRIGGER_KIND_PLAYER_PROXIMITY: {
            const BhTriggerWaveSlot *wave = &waves[trigger->wave_idx];

            if (gBhState_0051 == (s32)wave->area_id_12) {
                s32 dx = (s32)trigger->tile_x - ((s32)player->pos_x >> BH_TRIGGER_TILE_SHIFT);
                s32 abs_dx = (dx < 0) ? -dx : dx;
                s32 radius = (s32)trigger->radius;

                if (abs_dx < radius) {
                    s32 dz = (s32)trigger->tile_z - ((s32)player->pos_z >> BH_TRIGGER_TILE_SHIFT);
                    s32 abs_dz = (dz < 0) ? -dz : dz;

                    if ((abs_dz < radius) && BhTrigger_CheckWaveBitmaskGate(wave)) {
                        fired = 1;
                    }
                }
            }
            count = gArenaWork_0095;
            break;
        }
        case BH_TRIGGER_KIND_TIMER:
            if (BhTrigger_TickWaveTimer(trigger, waves) != 0) {
                fired = 1;
            }
            break;
        case BH_TRIGGER_KIND_GATED_TIMER:
            if ((BhTrigger_TickWaveTimer(trigger, waves) != 0) &&
                BhTrigger_CheckWaveBitmaskGate(&waves[trigger->wave_idx])) {
                fired = 1;
            }
            count = gArenaWork_0095;
            break;
        case BH_TRIGGER_KIND_ACTOR_DEACTIVATING:
            if ((actor_flags[trigger->target_id].flags & BH_TRIGGER_ACTOR_DEAD_MASK) != 0U) {
                fired = 1;
            }
            break;
        case BH_TRIGGER_KIND_ACTOR_HIT:
            if ((actor_flags[trigger->target_id].flags & BH_TRIGGER_ACTOR_HIT_MASK) != 0U) {
                fired = 1;
            }
            break;
        case BH_TRIGGER_KIND_ARENA_TARGET:
            if ((s32)gArenaWork_0162 == (s32)trigger->target_id) {
                fired = 1;
            }
            break;
        case BH_TRIGGER_KIND_VEHICLE_DESTROYED:
            if (veh_health[trigger->target_id].health <= 0) {
                fired = 1;
            }
            break;
        case BH_TRIGGER_KIND_BUILDING_DESTROYED:
            if (((bldg_flags[trigger->target_id].flags >> BH_TRIGGER_BLDG_INTACT_SHIFT) & 1U) == 0U) {
                fired = 1;
            }
            break;
        case BH_TRIGGER_KIND_BUILDING_ENTERED:
            if (gBhState_0204 == (s32)trigger->target_id) {
                /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
                osSyncPrintf("trigger: entered building\n");
                fired = 1;
                count = gArenaWork_0095;
            }
            break;
        case BH_TRIGGER_KIND_WAVE_CLEARED:
            if (waves[trigger->wave_idx].active_count_10 == 0U) {
                fired = 1;
            }
            break;
        case BH_TRIGGER_KIND_INACTIVE:
            BhTrigger_RemoveAtIndex(triggers, &count, &i);
            break;
        default:
            break;
        }

        if (fired != 0) {
            BhTriggerEntry fired_copy = triggers[i];

            BhTrigger_RemoveAtIndex(triggers, &count, &i);
            if (fired_copy.callback_addr != 0U) {
                BhTriggerAddrConv conv = { 0 };

                conv.addr = (uintptr_t)fired_copy.callback_addr;
                conv.trigger_fn(&fired_copy);
            } else {
                TerrainCollision_078(&fired_copy);
            }
            count = gArenaWork_0095;
        }

        i = (i + 1) & BH_TRIGGER_INDEX_BYTE_MASK;
    }

    gArenaWork_0023 += 1;
}

/* Transitions game state after an area-clear delay, pausing for Greece area 3 or advancing scene. */
void TerrainCollision_047(s32 trigger_arg) {
    (void)trigger_arg;

    if ((gBhState_0004 == BH_TRIGGER_ERA_GREECE) && (gBhState_0051 == BH_TRIGGER_AREA_3)) {
        Audio_Routine_025();
        gBhState_0484 = (u32)gBhState_0068;
        gBhState_0068 = BH_TRIGGER_GAME_STATE_10;
        return;
    }
    SceneAnd_069();
}

/* Clears triggers for the current area, schedules stage-clear transition, and updates era objective. */
void TerrainCollision_048(s32 unused_arg) {
    BhTriggerEntry *triggers = BhTrigger_GetTriggers();
    const BhTriggerWaveSlot *waves = BhTrigger_GetWaves();
    s32 current_area = gBhState_0051;
    s16 era_area_key;
    s16 i;

    (void)unused_arg;

    for (i = 0; i < BH_TRIGGER_MAX_COUNT; i++) {
        if (current_area == (s32)waves[triggers[i].wave_idx].area_id_12) {
            triggers[i].kind = BH_TRIGGER_KIND_INACTIVE;
        }
    }

    if (gBhState_0067 != 0) {
        BhTriggerEntry clear_trigger = { 0 };
        BhTriggerAddrConv cb_conv = { 0 };
        void *trigger_raw = &clear_trigger;
        s32 *trigger_words = trigger_raw;

        if ((s32)gBhState_0180 < (s32)gBhConst_0184) {
            Audio_Routine_036();
        }
        (void)CameraAnd_059();

        clear_trigger.kind = BH_TRIGGER_KIND_TIMER;
        clear_trigger.timer_tick = (u32)(gArenaWork_0023 + BH_TRIGGER_STAGE_CLEAR_DELAY);
        cb_conv.arg_fn = TerrainCollision_047;
        clear_trigger.callback_addr = (u32)cb_conv.addr;
        (void)TerrainCollision_044(trigger_words);

        PlayerControl_041();
        current_area = gBhState_0051;
    }

    era_area_key = (s16)(((gBhState_0004 * BH_TRIGGER_ERA_STAGE_STRIDE) + current_area) -
                         BH_TRIGGER_ERA_STAGE_STRIDE);
    switch (era_area_key) {
    case BH_TRIGGER_KEY_ERA1_AREA0:
        gBhState_0005 = BH_TRIGGER_OBJ_6;
        break;
    case BH_TRIGGER_KEY_ERA1_AREA1:
        gBhState_0005 = BH_TRIGGER_OBJ_B;
        break;
    case BH_TRIGGER_KEY_ERA1_AREA2:
        gBhState_0005 = BH_TRIGGER_OBJ_10;
        break;
    case BH_TRIGGER_KEY_ERA2_AREA0:
        gBhState_0005 = BH_TRIGGER_OBJ_2;
        break;
    case BH_TRIGGER_KEY_ERA2_AREA1:
        gBhState_0005 = BH_TRIGGER_OBJ_6;
        break;
    case BH_TRIGGER_KEY_ERA2_AREA2:
        gBhState_0005 = BH_TRIGGER_OBJ_A;
        break;
    case BH_TRIGGER_KEY_ERA2_AREA3:
        gBhState_0005 = BH_TRIGGER_OBJ_D;
        break;
    case BH_TRIGGER_KEY_ERA3_AREA0:
        gBhState_0005 = BH_TRIGGER_OBJ_2;
        break;
    case BH_TRIGGER_KEY_ERA3_AREA1:
        gBhState_0005 = BH_TRIGGER_OBJ_5;
        break;
    case BH_TRIGGER_KEY_ERA3_AREA2:
        gBhState_0005 = BH_TRIGGER_OBJ_7;
        break;
    case BH_TRIGGER_KEY_ERA4_AREA0:
        gBhState_0005 = BH_TRIGGER_OBJ_2;
        break;
    case BH_TRIGGER_KEY_ERA4_AREA1:
        gBhState_0005 = BH_TRIGGER_OBJ_4;
        break;
    case BH_TRIGGER_KEY_ERA4_AREA2:
        gBhState_0005 = BH_TRIGGER_OBJ_6;
        break;
    case BH_TRIGGER_KEY_ERA4_AREA3:
        gBhState_0005 = BH_TRIGGER_OBJ_9;
        break;
    default:
        break;
    }
}
