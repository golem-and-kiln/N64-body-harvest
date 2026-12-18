/* Mission bytecode parser and compiler building rules, conditions, actions, and text tables. */
#include "game_api.h"
#include "core/game_loop_and_mode_update.h"

STATIC_ASSERT(sizeof(BhMissionObjRef) == 3, "BhMissionObjRef must be 3 bytes");
STATIC_ASSERT(sizeof(BhMissionCommand) == 3, "BhMissionCommand must be 3 bytes");
STATIC_ASSERT(sizeof(BhMissionSlotPair) == 2, "BhMissionSlotPair must be 2 bytes");
STATIC_ASSERT(sizeof(BhMissionInfo) == 4, "BhMissionInfo must be 4 bytes");
STATIC_ASSERT(sizeof(BhMissionCondition) == 9, "BhMissionCondition must be 9 bytes");
STATIC_ASSERT(sizeof(BhMissionRule) == 6, "BhMissionRule must be 6 bytes");

static void *GameLoop_AddrToPtr(u32 addr) {
    BhMissionAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

static const u8 *GameLoop_AddrToConstU8(u32 addr) {
    BhMissionAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.cu8_ptr;
}

static u32 GameLoop_PtrToAddr(const void *ptr) {
    BhMissionAddrConv conv = { 0 };

    conv.cu8_ptr = ptr;
    return (u32)conv.addr;
}

static uintptr_t GameLoop_PtrToUintptr(const void *ptr) {
    BhMissionAddrConv conv = { 0 };

    conv.cu8_ptr = ptr;
    return conv.addr;
}

static s32 GameLoop_IsConditionToken(u8 token) {
    switch (token) {
    case BH_MSN_TOK_RULE_B7:
    case BH_MSN_TOK_RULE_82:
    case BH_MSN_TOK_RULE_83:
    case BH_MSN_TOK_END_84:
    case BH_MSN_TOK_END_85:
    case BH_MSN_TOK_END_86:
    case BH_MSN_TOK_RAND_END:
    case BH_MSN_TOK_TEXT_SLOT:
    case BH_MSN_TOK_INFO_AC:
    case BH_MSN_TOK_INFO_AE:
        return 0;
    default:
        return 1;
    }
}

s32 GameLoop_049(void) {
    const u8 *cursor = GameLoop_AddrToConstU8(gArenaWork_0178);
    u8 token = *cursor;

    gArenaWork_0179 = token;
    return (s32)token;
}

void GameLoop_050(void *obj_ref_raw) {
    BhMissionObjRef *obj_ref = obj_ref_raw;
    u8 opcode = GameLoop_047();

    obj_ref->kind = opcode;
    switch (opcode) {
    case BH_MSN_REF_1ARG_99:
    case BH_MSN_REF_1ARG_9A:
    case BH_MSN_REF_1ARG_9B:
    case BH_MSN_REF_1ARG_AF:
        obj_ref->param1 = GameLoop_048();
        return;
    case BH_MSN_REF_2ARG_AD:
        obj_ref->param1 = GameLoop_048();
        obj_ref->param2 = GameLoop_048();
        return;
    default:
        return;
    }
}

s8 GameLoop_051(void) {
    void *refs_raw = &gArenaWork_0186;
    BhMissionObjRef *refs = refs_raw;
    s32 idx;

    GameLoop_050(&refs[gArenaWork_0194]);
    idx = gArenaWork_0194;
    gArenaWork_0194 = idx + 1;
    return (s8)(idx & 0xFF);
}

void GameLoop_052(void) {
    void *cmds_raw = &gArenaWork_0184;
    BhMissionCommand *cmds = cmds_raw;
    s32 idx = gArenaWork_0190;
    s32 next_idx = idx + 1;
    BhMissionCommand *cmd = &cmds[idx];

    gArenaWork_0190 = next_idx;
    if (next_idx >= BH_MSN_CMD_MAX) {
        /* Retail debug log stub (stripped printf in ROM). */
        osSyncPrintf("**** ERROR: MISSION COMMANDS OVERFLOW ****\n");
        gArenaWork_0197 = 1;
    }

    cmd->opcode = GameLoop_047();
    cmd->arg1 = GameLoop_048();
    if (cmd->opcode == BH_MSN_CMD_9E) {
        if (GameLoop_049() == BH_MSN_TOK_RAND_REF) {
            GameLoop_047();
            cmd->arg2 = (u8)GameLoop_051();
        }
    } else {
        cmd->arg2 = 0U;
    }
}

void GameLoop_053(void) {
    void *cmds_raw = &gArenaWork_0184;
    BhMissionCommand *cmds = cmds_raw;
    s32 idx = gArenaWork_0190;
    s32 next_idx = idx + 1;
    BhMissionCommand *cmd = &cmds[idx];

    gArenaWork_0190 = next_idx;
    if (next_idx >= BH_MSN_CMD_MAX) {
        /* Retail debug log stub (stripped printf in ROM). */
        osSyncPrintf("**** ERROR: MISSION COMMANDS OVERFLOW ****\n");
        gArenaWork_0197 = 1;
    }
    cmd->opcode = BH_MSN_CMD_END;
}

void GameLoop_054(void) {
    void *slots_raw = &gBhState_0184;
    BhMissionSlotPair *slots = slots_raw;

    slots[gArenaWork_0195].slot_00 = GameLoop_048();
    gArenaWork_0195 += 1;
}

void GameLoop_055(void) {
    void *weights_raw = &gArenaWork_0198;
    u8 *weights = weights_raw;
    void *scratch_raw = &gArenaWork_0185;
    BhMissionObjRef *scratch = scratch_raw;
    void *rand_objs_raw = &gBhState_0186;
    BhMissionObjRef *rand_objs = rand_objs_raw;
    uintptr_t scratch_limit = GameLoop_PtrToUintptr(&gArenaWork_0186);
    s32 total_weight = 0;
    s32 count = 0;
    s32 roll;
    s32 remaining;
    s32 chosen;
    s32 rand_idx;

    if (GameLoop_049() != BH_MSN_TOK_RAND_END) {
        do {
            u8 weight = GameLoop_047();
            BhMissionObjRef *dst = &scratch[count];

            total_weight += (s32)weight;
            if (GameLoop_PtrToUintptr(dst) >= scratch_limit) {
                /* Retail debug log stub (stripped printf in ROM). */
                osSyncPrintf("ERROR: SCRATCH SPACE OVERFLOW\n");
            }
            weights[count] = weight;
            count += 1;
            GameLoop_050(dst);
        } while (GameLoop_049() != BH_MSN_TOK_RAND_END);
    }

    roll = Core_Routine_037() % total_weight;
    remaining = roll;
    chosen = -1;
    if (roll >= 0) {
        do {
            chosen += 1;
            remaining -= (s32)weights[chosen];
        } while (remaining >= 0);
    }

    rand_idx = gArenaWork_0192;
    if (rand_idx >= BH_MSN_RAND_OBJ_MAX) {
        /* Retail debug log stub (stripped printf in ROM). */
        osSyncPrintf("ERROR: RANDOM OBJECT OVERFLOW\n");
        gArenaWork_0197 = 1;
    }

    rand_objs[rand_idx] = scratch[chosen];
    gArenaWork_0192 = rand_idx + 1;
}

void GameLoop_056(void) {
    void *text_base_raw = &gArenaWork_0199;
    u8 *text_base = text_base_raw;
    s32 slot_idx = -1;
    s32 char_idx = 0;

    if ((GameLoop_049() != BH_MSN_TOK_RULE_B7) &&
        (gArenaWork_0179 != BH_MSN_TOK_INFO_AC) &&
        (gArenaWork_0179 != BH_MSN_TOK_INFO_AE)) {
        do {
            u8 *slot_buf;

            if (gArenaWork_0179 == BH_MSN_TOK_TEXT_SLOT) {
                slot_idx += 1;
                char_idx = 0;
                GameLoop_047();
            }

            slot_buf = &text_base[(gArenaWork_0196 * BH_MSN_TEXT_BLOCK_STRIDE) +
                                  (slot_idx * BH_MSN_TEXT_ENTRY_STRIDE)];
            slot_buf[char_idx] = GameLoop_047();
            char_idx += 1;

            if ((gArenaWork_0179 == BH_MSN_TOK_ESC_80) || (gArenaWork_0179 == BH_MSN_TOK_ESC_81)) {
                slot_buf[char_idx] = GameLoop_047();
                char_idx += 1;
            }
        } while ((GameLoop_049() != BH_MSN_TOK_RULE_B7) &&
                 (gArenaWork_0179 != BH_MSN_TOK_INFO_AC) &&
                 (gArenaWork_0179 != BH_MSN_TOK_INFO_AE));
    }

    if (slot_idx >= BH_MSN_TEXT_SLOTS_MIN) {
        World_Routine_012((s32)gArenaWork_0196, &gBhState_0446);
    }
}

void GameLoop_057(void) {
    void *counts_raw = &gArenaWork_0207;
    s16 *mission_counts = counts_raw;
    void *infos_raw = &gArenaWork_0201;
    BhMissionInfo *infos = infos_raw;

    if ((GameLoop_049() == BH_MSN_TOK_INFO_AC) || (gArenaWork_0179 == BH_MSN_TOK_INFO_AE)) {
        do {
            s32 info_idx;
            BhMissionInfo *info;

            if (gArenaWork_0179 == BH_MSN_TOK_INFO_AE) {
                mission_counts[gArenaWork_0196] += 1;
            }
            GameLoop_047();

            info_idx = gArenaWork_0191;
            if (info_idx >= BH_MSN_INFO_MAX) {
                /* Retail debug log stub (stripped printf in ROM). */
                osSyncPrintf("**** ERROR: MISSION INFO OVERFLOW ****\n");
                gArenaWork_0197 = 1;
            }
            gArenaWork_0191 = info_idx + 1;

            info = &infos[info_idx];
            if (gArenaWork_0179 == BH_MSN_TOK_INFO_AC) {
                info->mission_and_flag &= (u8)~BH_MSN_INFO_FLAG_ALT;
            } else {
                info->mission_and_flag |= BH_MSN_INFO_FLAG_ALT;
            }
            info->mission_and_flag = (u8)(((u8)gArenaWork_0196 & BH_MSN_INFO_MISSION_MASK) |
                                          (info->mission_and_flag & BH_MSN_INFO_FLAG_ALT));

            GameLoop_050(&info->target);
        } while ((GameLoop_049() == BH_MSN_TOK_INFO_AC) || (gArenaWork_0179 == BH_MSN_TOK_INFO_AE));
    }
}

void GameLoop_058(void) {
    void *conds_raw = &gBhState_0190;
    BhMissionCondition *conds = conds_raw;

    if (GameLoop_IsConditionToken((u8)GameLoop_049()) != 0) {
        do {
            s32 cond_idx = gArenaWork_0189;
            BhMissionCondition *cond;
            void *rule_raw;
            BhMissionRule *rule;

            if (cond_idx >= BH_MSN_COND_MAX) {
                /* Retail debug log stub (stripped printf in ROM). */
                osSyncPrintf("**** ERROR: GAME CONDITION OVERFLOW ****\n");
                gArenaWork_0197 = 1;
                cond_idx = gArenaWork_0189;
            }

            cond = &conds[cond_idx];
            gArenaWork_0189 = cond_idx + 1;
            gArenaWork_0183 = GameLoop_PtrToAddr(cond);

            if (GameLoop_049() == BH_MSN_TOK_COND_PREFIX) {
                GameLoop_047();
            }

            if (GameLoop_045(GameLoop_049() & 0xFF) != 0) {
                u8 cond_op;

                GameLoop_050(cond);
                cond_op = GameLoop_047();
                cond->op = cond_op;

                if ((cond_op == BH_MSN_OP_CMP_A) || (cond_op == BH_MSN_OP_CMP_B)) {
                    cond->value_06 = GameLoop_048();
                    if (GameLoop_047() != BH_MSN_TOK_TILES_FROM) {
                        /* Retail debug log stub (stripped printf in ROM). */
                        osSyncPrintf("**** ERROR: TILES_FROM EXPECTED ****\n");
                    }
                    GameLoop_050(&cond->secondary);
                } else if ((cond_op == BH_MSN_OP_PAIR_91) || (cond_op == BH_MSN_OP_PAIR_92)) {
                    GameLoop_050(&cond->secondary);
                }
            } else if ((gArenaWork_0179 == BH_MSN_TOK_COND_B3) ||
                       (gArenaWork_0179 == BH_MSN_TOK_COND_B2)) {
                cond->op = GameLoop_047();
            } else {
                cond->op = GameLoop_047();
                cond->value_06 = GameLoop_048();

                if (cond->op == BH_MSN_OP_TIMER) {
                    if (GameLoop_047() == BH_MSN_OP_CMP_A) {
                        cond->op = BH_MSN_OP_TIMER_CMP_A;
                        cond->value_07 = GameLoop_048();
                    } else if (gArenaWork_0179 == BH_MSN_OP_CMP_B) {
                        cond->op = BH_MSN_OP_TIMER_CMP_B;
                        cond->value_07 = GameLoop_048();
                    } else {
                        /* Retail debug log stub (stripped printf in ROM). */
                        osSyncPrintf("**** ERROR: TIMER COMPARATOR EXPECTED ****\n");
                    }

                    if (GameLoop_047() != BH_MSN_TOK_SECONDS) {
                        /* Retail debug log stub (stripped printf in ROM). */
                        osSyncPrintf("**** ERROR: SECONDS EXPECTED ****\n");
                    }
                }
            }

            rule_raw = GameLoop_AddrToPtr(gArenaWork_0182);
            rule = rule_raw;
            rule->cond_count = (u8)(rule->cond_count + 1U);
        } while (GameLoop_IsConditionToken((u8)GameLoop_049()) != 0);
    }
}

void GameLoop_059(void) {
    void *rules_raw = &gArenaWork_0180;
    BhMissionRule *rules = rules_raw;

    for (;;) {
        s32 rule_idx = gArenaWork_0188;
        BhMissionRule *rule;
        s32 token;

        if (rule_idx >= BH_MSN_RULE_MAX) {
            /* Retail debug log stub (stripped printf in ROM). */
            osSyncPrintf("**** ERROR: MISSION CONDITION OVERFLOW ****\n");
            gArenaWork_0197 = 1;
            rule_idx = gArenaWork_0188;
        }

        rule = &rules[rule_idx];
        gArenaWork_0188 = rule_idx + 1;
        gArenaWork_0182 = GameLoop_PtrToAddr(rule);
        rule->mission_id = (u8)gArenaWork_0196;
        rule->cond_start = (u8)gArenaWork_0189;
        rule->cond_count = 0U;
        rule->action_idx = BH_MSN_ACTION_NONE;

        token = GameLoop_049();
        switch (token) {
        case BH_MSN_TOK_RULE_B7:
            rule->trigger_type = BH_MSN_RULE_TYPE_1;
            GameLoop_047();
            GameLoop_058();
            break;
        case BH_MSN_TOK_RULE_82:
            rule->trigger_type = BH_MSN_RULE_TYPE_2;
            GameLoop_047();
            GameLoop_058();
            break;
        case BH_MSN_TOK_RULE_83:
            rule->trigger_type = BH_MSN_RULE_TYPE_3;
            GameLoop_047();
            GameLoop_058();
            break;
        case BH_MSN_TOK_END_84:
        case BH_MSN_TOK_END_85:
        case BH_MSN_TOK_END_86:
            gArenaWork_0188 -= 1;
            return;
        default:
            GameLoop_058();
            break;
        }
    }
}

void GameLoop_060(s16 unused_a, s32 unused_b, s32 *unused_c) {
    void *rules_raw = &gArenaWork_0180;
    BhMissionRule *rules = rules_raw;
    s32 rule_count = gArenaWork_0188;

    (void)unused_a;
    (void)unused_b;
    (void)unused_c;

    if (rule_count != 0) {
        s32 idx;
        s16 mission_id = gArenaWork_0196;

        for (idx = rule_count - 1; idx >= 0; idx--) {
            if (((s32)mission_id == (s32)rules[idx].mission_id) &&
                (rules[idx].trigger_type == BH_MSN_RULE_TYPE_1)) {
                rules[idx].action_idx = (u8)gArenaWork_0190;
            }
        }
    }

    while (GameLoop_046(GameLoop_049() & 0xFF) != 0) {
        GameLoop_052();
    }

    GameLoop_053();
}
