/* Mission script loader, rule/dialogue parser, active mission condition evaluator, and era bitmask dispatch. */
#include "game_api.h"
#include "core/game_loop_and_mode_dispatch.h"

STATIC_ASSERT(sizeof(BhDispatchMissionRule) == 6, "BhDispatchMissionRule must be 6 bytes");
STATIC_ASSERT(sizeof(BhDispatchDialogueRule) == 6, "BhDispatchDialogueRule must be 6 bytes");
STATIC_ASSERT(sizeof(BhDispatchCondition) == 9, "BhDispatchCondition must be 9 bytes");
STATIC_ASSERT(sizeof(BhDispatchCommand) == 3, "BhDispatchCommand must be 3 bytes");
STATIC_ASSERT(sizeof(BhDispatchInfoEntry) == 4, "BhDispatchInfoEntry must be 4 bytes");
STATIC_ASSERT(sizeof(BhDispatchBytePair) == 2, "BhDispatchBytePair must be 2 bytes");
STATIC_ASSERT(sizeof(BhDispatchEraMissions) == 0x10, "BhDispatchEraMissions must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhDispatchVehicleSlot) == 0x5C, "BhDispatchVehicleSlot must be 0x5C bytes");

static const s8 sDispatchBitmaskQueries[BH_DISPATCH_QUERY_COUNT] = {
    -1, 0x0C, -1, 0x01, 0x0F, 0x20, 0x03, 0x30, 0x20,
    0x1F, 0x22, 0x26, 0x1E, 0x24, 0x02, 0x23, 0x36, 0x21
};

/* Converts a host pointer into a 32-bit guest address integer without plain casts. */
static u32 GameLoop_PtrToAddr(const void *ptr) {
    BhDispatchAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Reinterprets an arbitrary pointer as u32 * via void * without plain casts. */
static u32 *GameLoop_AsU32Ptr(void *ptr) {
    return ptr;
}

/* Calls BhWorld_TestBitmaskPair with its real 2-arg signature despite void(void) in bh_prototypes.h. */
static s32 GameLoop_TestBitmaskPair(s32 group_idx, s32 bit_idx) {
    BhDispatchAddrConv conv = { 0 };

    conv.void_fn = BhWorld_TestBitmaskPair;
    return conv.bitmask_test_fn(group_idx, bit_idx);
}

/* Calls Comms_Routine_002 with its real s32 return despite void return in bh_prototypes.h. */
static s32 GameLoop_EvalCondition(void *cond_ptr) {
    BhDispatchAddrConv conv = { 0 };
    void *fn_raw = Comms_Routine_002;

    conv.ptr = fn_raw;
    return conv.eval_cond_fn(cond_ptr);
}

/* Tests whether mission_id is active in gBhState_0181 (shared core of GameLoop_071). */
static s32 GameLoop_IsMissionActive(u8 mission_id) {
    return World_Routine_010(mission_id, GameLoop_AsU32Ptr(&gBhState_0181));
}

/* Registers a per-frame callback in the 16-slot gArenaWork_0176 table (shared core of GameLoop_072). */
static s32 GameLoop_RegisterFrameCallback(BhDispatchCallbackFn callback) {
    void *table_raw = &gArenaWork_0176;
    BhDispatchCallbackFn *callbacks = table_raw;
    s32 i;

    for (i = BH_DISPATCH_CALLBACK_LAST; i >= 0; i--) {
        if (callbacks[i] == callback) {
            return i;
        }
    }

    if (callbacks[BH_DISPATCH_CALLBACK_LAST] == NULL) {
        callbacks[BH_DISPATCH_CALLBACK_LAST] = callback;
        return BH_DISPATCH_CALLBACK_LAST;
    }

    for (i = BH_DISPATCH_CALLBACK_LAST - 1; i > 0; i--) {
        if (callbacks[i] == NULL) {
            break;
        }
    }
    callbacks[i] = callback;
    return i;
}

/* Binds parsed mission commands in gArenaWork_0184 to matching rules of rule_type. */
static void GameLoop_BindRuleCommands(u8 rule_type) {
    void *rules_raw = &gArenaWork_0180;
    BhDispatchMissionRule *rules = rules_raw;
    s32 rule_count = gArenaWork_0188;
    s32 idx;

    if (rule_count != 0) {
        s16 mission_id = gArenaWork_0196;

        for (idx = rule_count - 1; idx >= 0; idx--) {
            if (((s32)mission_id == (s32)rules[idx].mission_id) &&
                (rules[idx].trigger_type == rule_type)) {
                rules[idx].action_idx = (u8)gArenaWork_0190;
            }
        }
    }

    while (GameLoop_046(GameLoop_049() & BH_DISPATCH_BYTE_MASK) != 0) {
        GameLoop_052();
    }

    GameLoop_053();
}

void GameLoop_061(s16 p0, s32 p1, s32 *p2) {
    (void)p0;
    (void)p1;
    (void)p2;
    GameLoop_BindRuleCommands(BH_DISPATCH_RULE_OUTCOME_A);
}

void GameLoop_062(s16 p0, s32 p1, s32 *p2) {
    (void)p0;
    (void)p1;
    (void)p2;
    GameLoop_BindRuleCommands(BH_DISPATCH_RULE_OUTCOME_B);
}

void GameLoop_063(void) {
    void *rules_raw = &gBhState_0189;
    BhDispatchDialogueRule *rules = rules_raw;
    s32 i;

    for (i = BH_DISPATCH_MAX_DIALOGUE_RULES - 1; i >= 0; i--) {
        rules[i].active = 0U;
    }

    while (GameLoop_049() == BH_DISPATCH_TOK_COND_BLOCK) {
        BhDispatchDialogueRule *rule = &rules[gArenaWork_0193];

        gArenaWork_0193 += 1;
        gArenaWork_0182 = GameLoop_PtrToAddr(rule);
        rule->active = BH_DISPATCH_DIALOGUE_ACTIVE;
        rule->cond_start = (u8)gArenaWork_0189;
        rule->cond_count = 0U;

        (void)GameLoop_047();
        if (GameLoop_047() == BH_DISPATCH_TOK_MSG_HEADER) {
            rule->speaker_id = GameLoop_048();
            (void)GameLoop_047();
            if (GameLoop_049() == BH_DISPATCH_TOK_DELAY) {
                (void)GameLoop_047();
                (void)GameLoop_047();
                (void)GameLoop_047();
                rule->delay_seconds = GameLoop_048();
                (void)GameLoop_047();
            } else {
                rule->delay_seconds = BH_DISPATCH_DIALOGUE_DELAY;
            }
            GameLoop_058();
            if ((rule->speaker_id < BH_DISPATCH_SPEAKER_MIN) ||
                (rule->speaker_id >= BH_DISPATCH_SPEAKER_MAX)) {
                osSyncPrintf("**** WARNING: UNKNOWN MESSAGE FORMAT IN MISSION %d\n", (s32)gArenaWork_0196);
            }
        } else {
            (void)GameLoop_047();
            (void)GameLoop_047();
            (void)GameLoop_047();
            (void)GameLoop_047();
            rule->speaker_id = GameLoop_048();
            GameLoop_058();
        }

        (void)GameLoop_047();
        (void)GameLoop_047();
        rule->dialogue_id = (u8)(GameLoop_048() - 1U);
    }
}

void GameLoop_064(void) {
    void *pairs_raw = &gArenaWork_0203;
    BhDispatchBytePair *pair = pairs_raw;

    while (GameLoop_049() != BH_DISPATCH_TOK_END) {
        pair->first = GameLoop_047();
        pair->second = GameLoop_047();
        pair++;
    }
}

void GameLoop_065(void) {
    void *rules_raw = &gBhState_0189;
    BhDispatchDialogueRule *rules = rules_raw;
    s32 i;

    GameLoop_044();
    for (i = 0; i < BH_DISPATCH_MAX_DIALOGUE_RULES; i++) {
        rules[i].active = 0U;
    }
    gBhState_0181 = 0;
}

void GameLoop_066(void) {
    void *table_raw = &gGameData_0027;
    const BhDispatchEraMissions *era_missions = table_raw;
    s32 slot;

    for (slot = 0; slot < BH_DISPATCH_ERA_MISSION_SLOTS; slot++) {
        s32 mission_id = era_missions[gBhState_0004 - 1].mission_ids[slot];

        if ((mission_id >= 0) && (GameLoop_IsMissionActive((u8)mission_id) != 0)) {
            World_Routine_012(mission_id, &gBhState_0181);
        }
    }
}

void GameLoop_067(void) {
    u32 script_start_addr = GameLoop_PtrToAddr(&gArenaWork_0097);

    gArenaWork_0178 = script_start_addr;
    GameLoop_044();

    if ((GameLoop_049() != BH_DISPATCH_TOK_CHARACTER) &&
        (gArenaWork_0179 != BH_DISPATCH_TOK_PROMPT) &&
        (gArenaWork_0179 != BH_DISPATCH_TOK_RANDOM_OBJ)) {
        osSyncPrintf("**** ERROR: NOT A MISSION FILE ****\n");
    } else {
        while (GameLoop_049() == BH_DISPATCH_TOK_CHARACTER) {
            (void)GameLoop_047();
            GameLoop_054();
        }
        if (GameLoop_049() == BH_DISPATCH_TOK_END) {
            (void)GameLoop_047();
        }

        while (GameLoop_049() == BH_DISPATCH_TOK_RANDOM_OBJ) {
            (void)GameLoop_047();
            GameLoop_055();
        }
        if (GameLoop_049() == BH_DISPATCH_TOK_END) {
            (void)GameLoop_047();
        }

        while (GameLoop_049() != BH_DISPATCH_TOK_END) {
            gArenaWork_0174 += 1;
            if (GameLoop_049() == BH_DISPATCH_TOK_PROMPT) {
                GameLoop_056();
            } else {
                World_Routine_011((s32)gArenaWork_0196, &gBhState_0446);
            }
            GameLoop_057();
            GameLoop_059();

            if (GameLoop_049() == BH_DISPATCH_TOK_CMD_START) {
                (void)GameLoop_047();
                GameLoop_060(0, 0, NULL);
            }
            if (GameLoop_049() == BH_DISPATCH_TOK_CMD_A) {
                (void)GameLoop_047();
                GameLoop_061(0, 0, NULL);
            }
            if (GameLoop_049() == BH_DISPATCH_TOK_CMD_B) {
                (void)GameLoop_047();
                GameLoop_062(0, 0, NULL);
            }

            gArenaWork_0196 += 1;
            if (gArenaWork_0196 >= BH_DISPATCH_MISSION_LIMIT) {
                osSyncPrintf("**** ERROR: TOO MANY MISSIONS ****\n");
                gArenaWork_0197 = 1;
            }
        }

        (void)GameLoop_047();
        GameLoop_063();
        (void)GameLoop_047();
        GameLoop_064();

        if (gArenaWork_0197 != 0) {
            osSyncPrintf("\n");
            osSyncPrintf("  Number of Missions: %4d out of %d\n", (s32)gArenaWork_0196, BH_DISPATCH_MAX_MISSIONS);
            osSyncPrintf("  Mission Conditions: %4d out of %d\n", gArenaWork_0188, BH_DISPATCH_MAX_RULES);
            osSyncPrintf(" Dialogue Conditions: %4d out of %d\n", gArenaWork_0193, BH_DISPATCH_MAX_DIALOGUE_RULES);
            osSyncPrintf("     Game Conditions: %4d out of %d\n", gArenaWork_0189, BH_DISPATCH_MAX_CONDITIONS);
            osSyncPrintf("            Commands: %4d out of %d\n", gArenaWork_0190, BH_DISPATCH_MAX_COMMANDS);
            osSyncPrintf("     Map information: %4d out of %d\n", gArenaWork_0191, BH_DISPATCH_MAX_INFO_ENTRIES);
            osSyncPrintf("      Random objects: %4d out of %d\n", gArenaWork_0192, BH_DISPATCH_MAX_RANDOM_OBJS);
            osSyncPrintf("     Command objects: %4d out of %d\n", gArenaWork_0194, BH_DISPATCH_MAX_CMD_OBJS);
            osSyncPrintf("          Characters: %4d out of %d\n", gArenaWork_0195, BH_DISPATCH_MAX_CHARACTERS);
            osSyncPrintf("Size of mission data: %4d out of %d\n",
                         (s32)(gArenaWork_0178 - script_start_addr),
                         BH_DISPATCH_SCRIPT_BUF_SIZE);
        }
    }

    switch (gBhState_0004) {
    case BH_DISPATCH_ERA_GREECE:
        BhEra_DispatchOp(BH_DISPATCH_ERA_OP_GREECE, 0);
        return;
    case BH_DISPATCH_ERA_JAVA:
        BhEra_DispatchOp(BH_DISPATCH_ERA_OP_JAVA, 0);
        return;
    case BH_DISPATCH_ERA_AMERICA:
    case BH_DISPATCH_ERA_SIBERIA:
    case BH_DISPATCH_ERA_COMET:
        BhEra_DispatchOp(0, 0);
        return;
    default:
        return;
    }
}

void GameLoop_068(void) {
    void *rules_raw = &gArenaWork_0180;
    BhDispatchMissionRule *rules = rules_raw;
    void *conds_raw = &gBhState_0190;
    BhDispatchCondition *conditions = conds_raw;
    void *texts_raw = &gArenaWork_0199;
    u8 *mission_texts = texts_raw;
    void *callbacks_raw = &gArenaWork_0176;
    BhDispatchCallbackFn *callbacks = callbacks_raw;
    u32 frame_tick;
    s32 idx;

    if (gBhState_0410 == BH_DISPATCH_STATE_RUN_OP) {
        BhEra_DispatchOp((s32)gBhState_0137, 0);
        gBhState_0410 = BH_DISPATCH_STATE_OP_DONE;
    }

    switch (gBhState_0004) {
    case BH_DISPATCH_ERA_GREECE:
        if ((GameLoop_TestBitmaskPair(0, BH_DISPATCH_GREECE_BIT_IDX) != 0) &&
            (WaveAnd_073(BH_DISPATCH_GREECE_WAVE_ID) == 0)) {
            WaveAnd_071(BH_DISPATCH_GREECE_WAVE_ID, BH_DISPATCH_WAVE_FLAG_ACTIVE);
        }
        break;
    case BH_DISPATCH_ERA_JAVA:
        break;
    default:
        break;
    }

    frame_tick = gBhState_0017;
    if (frame_tick >= BH_DISPATCH_COMMS_TICK_MIN) {
        Comms_Routine_005();
    }

    if ((frame_tick % BH_DISPATCH_TIMER_PERIOD) == 0U) {
        void *timers_raw = &gBhState_0187;
        u8 *timers = timers_raw;

        for (idx = 0; idx < BH_DISPATCH_MISSION_TIMER_CNT; idx++) {
            if (timers[idx] != BH_DISPATCH_TIMER_INACTIVE) {
                timers[idx] += 1U;
            }
        }
    }

    for (idx = gArenaWork_0188 - 1; idx >= 0; idx--) {
        BhDispatchMissionRule *rule = &rules[idx];
        s32 should_eval = 0;

        gArenaWork_0182 = GameLoop_PtrToAddr(rule);
        gArenaWork_0196 = (s16)rule->mission_id;

        if (rule->trigger_type != BH_DISPATCH_RULE_NONE) {
            if (rule->trigger_type == BH_DISPATCH_RULE_ACTIVATE) {
                if ((World_Routine_010(rule->mission_id, GameLoop_AsU32Ptr(&gBhState_0181)) == 0) &&
                    (World_Routine_010(rule->mission_id, GameLoop_AsU32Ptr(&gBhState_0182)) == 0) &&
                    (World_Routine_010(rule->mission_id, GameLoop_AsU32Ptr(&gBhState_0183)) == 0)) {
                    should_eval = 1;
                }
            } else if (World_Routine_010(rule->mission_id, GameLoop_AsU32Ptr(&gBhState_0181)) != 0) {
                should_eval = 1;
            }
        }

        if ((should_eval != 0) && (rule->cond_count != 0U)) {
            s32 cond_idx;
            s32 all_passed = 1;

            for (cond_idx = 0; cond_idx < (s32)rule->cond_count; cond_idx++) {
                BhDispatchCondition *cond = &conditions[(s32)rule->cond_start + cond_idx];

                gArenaWork_0183 = GameLoop_PtrToAddr(cond);
                if (GameLoop_EvalCondition(cond) == 0) {
                    all_passed = 0;
                    break;
                }
            }

            if (all_passed != 0) {
                switch (rule->trigger_type) {
                case BH_DISPATCH_RULE_ACTIVATE: {
                    u8 *prompt = &mission_texts[(s32)rule->mission_id * BH_DISPATCH_TEXT_BLOCK_STRIDE];

                    if (World_Routine_010(rule->mission_id, GameLoop_AsU32Ptr(&gBhState_0446)) == 0) {
                        gBhState_0445 = BH_DISPATCH_PROMPT_ACTIVE;
                    }
                    if (prompt[0] != BH_DISPATCH_TEXT_NONE) {
                        Comms_Routine_040(prompt);
                    }
                    Audio_NoOpStub();
                    World_Routine_011((s32)rule->mission_id, &gBhState_0181);
                    GameLoop_043(rule->action_idx);
                    break;
                }
                case BH_DISPATCH_RULE_OUTCOME_A:
                    (void)GameLoop_076(rule->mission_id);
                    break;
                case BH_DISPATCH_RULE_OUTCOME_B:
                    (void)GameLoop_077(rule->mission_id);
                    break;
                default:
                    break;
                }
            }
        }
    }

    for (idx = BH_DISPATCH_CALLBACK_LAST; idx >= 0; idx--) {
        if (callbacks[idx] != NULL) {
            callbacks[idx]();
        }
    }
}

s32 GameLoop_069(void) {
    void *cmds_raw = &gArenaWork_0184;
    const BhDispatchCommand *cmds = cmds_raw;
    void *vehicles_raw = &gBhState_0011;
    BhDispatchVehicleSlot *vehicles = vehicles_raw;
    void *info_raw = &gArenaWork_0201;
    const BhDispatchInfoEntry *info_entries = info_raw;
    void *bldg_mask_raw = &gArenaWork_0209;
    u32 *bldg_mask = bldg_mask_raw;
    void *script_raw = &gArenaWork_0097;
    const u8 *script_bytes = script_raw;
    u32 script_bldg_mask[BH_DISPATCH_BLDG_MASK_WORDS] = { 0 };
    s32 seen_fail = 0;
    s32 i;

    for (i = 0; i < gArenaWork_0190; i++) {
        if (cmds[i].opcode == BH_DISPATCH_CMD_VEHICLE) {
            u8 veh_idx = cmds[i].arg1;
            BhDispatchVehicleSlot *veh = &vehicles[veh_idx];

            if (veh->state_3C == BH_DISPATCH_VEH_STATE_ACTIVE) {
                DestructiblesAnd_080(BH_DISPATCH_DESTRUCTIBLE_MODE, veh_idx);
            } else {
                veh->flags_20 = (u16)(veh->flags_20 & BH_DISPATCH_VEH_FLAG_CLEAR15);
            }
        }
    }

    AlienHarvesters_096();

    for (i = 0; i < BH_DISPATCH_BLDG_MASK_WORDS; i++) {
        bldg_mask[i] = 0U;
    }

    for (i = BH_DISPATCH_MAX_INFO_ENTRIES - 1; i >= 0; i--) {
        if (info_entries[i].target_kind == BH_DISPATCH_TOK_BUILDING) {
            u8 bldg_id = info_entries[i].target_index;

            bldg_mask[bldg_id >> BH_DISPATCH_WORD_SHIFT] |=
                1U << (bldg_id & BH_DISPATCH_BIT_MOD_MASK);
        }
    }

    for (i = 0; i < BH_DISPATCH_SCRIPT_BUF_SIZE; i++) {
        if ((script_bytes[i] == BH_DISPATCH_TOK_COMPLETE) &&
            (script_bytes[i + 1] == BH_DISPATCH_TOK_BUILDING) &&
            (script_bytes[i + 3] == BH_DISPATCH_TOK_DESTROYED)) {
            u8 bldg_id = script_bytes[i + 2];

            script_bldg_mask[bldg_id >> BH_DISPATCH_WORD_SHIFT] |=
                1U << (bldg_id & BH_DISPATCH_BIT_MOD_MASK);
        }
    }

    for (i = 0; i < BH_DISPATCH_BLDG_MASK_WORDS; i++) {
        bldg_mask[i] &= script_bldg_mask[i];
    }

    for (i = 0; i < BH_DISPATCH_SCRIPT_BUF_SIZE; i++) {
        u8 token = script_bytes[i];

        if (token == BH_DISPATCH_TOK_COMPLETE) {
            seen_fail = 0;
        }
        if ((token == BH_DISPATCH_TOK_FAIL) && (seen_fail == 0)) {
            seen_fail = 1;
        }
    }

    return 0;
}

void GameLoop_070(u8 query_id) {
    if (query_id < (u8)ARRAY_COUNT(sDispatchBitmaskQueries)) {
        s32 bit_idx = (s32)sDispatchBitmaskQueries[query_id];

        if (bit_idx >= 0) {
            (void)GameLoop_TestBitmaskPair(0, bit_idx);
        }
    }
}

/* Matches void(void) signature in bh_prototypes.h; binary callers pass mission_id and read s32 return. */
void GameLoop_071(void) {
    (void)GameLoop_IsMissionActive(0U);
}

/* Matches void(void) signature in bh_prototypes.h; binary callers pass callback and read slot index. */
void GameLoop_072(void) {
    (void)GameLoop_RegisterFrameCallback(NULL);
}
