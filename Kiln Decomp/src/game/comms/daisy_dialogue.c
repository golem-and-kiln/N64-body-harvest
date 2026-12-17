/* Daisy radio message scheduling, character dialogue condition evaluation, power-up queue, and HUD/profiler display lists. */
#include "game_api.h"
#include "comms/daisy_dialogue.h"

STATIC_ASSERT(sizeof(BhDialogueTargetRef) == 3, "BhDialogueTargetRef must be 3 bytes");
STATIC_ASSERT(sizeof(BhDialogueCondition) == 9, "BhDialogueCondition must be 9 bytes");
STATIC_ASSERT(sizeof(BhDialogueRule) == 6, "BhDialogueRule must be 6 bytes");
STATIC_ASSERT(sizeof(BhVehicleRecord) == 0x5C, "BhVehicleRecord must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhBuildingFlagsEntry) == 0x18, "BhBuildingFlagsEntry must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhGfxCmd) == 8, "BhGfxCmd must be 8 bytes");

static void *BhComms_AddrToPtr(uintptr_t addr) {
    BhCommsOpaqueHandle handle = { 0 };

    handle.addr = addr;
    return handle.ptr;
}

static u32 BhComms_PtrToAddr(void *ptr) {
    BhCommsOpaqueHandle handle = { 0 };

    handle.ptr = ptr;
    return (u32)handle.addr;
}

static s32 BhComms_TestBitmaskPair(s32 group_idx, s32 bit_idx) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhBitmaskTestFn test_fn = fn_raw;

    return test_fn(group_idx, bit_idx);
}

static void BhComms_EmitGfx(u32 w0, u32 w1) {
    void *dl_raw = BhComms_AddrToPtr(gBhState_0023);
    BhGfxCmd *cmd = dl_raw;

    gBhState_0023 += (u32)sizeof(BhGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

static u32 BhComms_PackRgba(s32 r, s32 g, s32 b, u32 a) {
    return (((u32)r & 0xFFU) << 24) | (((u32)g & 0xFFU) << 16) | (((u32)b & 0xFFU) << 8) | (a & 0xFFU);
}

static const BhDialogueTargetRef *BhComms_ResolveTargetRef(const BhDialogueTargetRef *ref) {
    void *table_raw = &gBhState_0186;
    const BhDialogueTargetRef *random_table = table_raw;

    while (ref->kind == BH_TARGET_RANDOM_OBJ) {
        ref = &random_table[ref->index];
    }
    return ref;
}

static s32 BhComms_EvalCondition(void *cond_ptr) {
    void *cond_raw = cond_ptr;
    BhDialogueCondition *cond = cond_raw;
    void *bld_raw = &gBhState_0016;
    const BhBuildingFlagsEntry *buildings = bld_raw;
    void *timers_raw = &gBhState_0187;
    const u8 *timers = timers_raw;
    s32 dist_sq;
    s32 tile_thresh;
    u32 bld_flags;
    u8 timer_idx;

    switch (cond->opcode) {
    case BH_COND_ALWAYS:
        return 1;

    case BH_COND_NEVER:
        return 0;

    case BH_COND_WITHIN_TILES:
        dist_sq = World_Routine_016(cond_ptr);
        tile_thresh = (s32)cond->param_a;
        return dist_sq < (tile_thresh * tile_thresh * 2);

    case BH_COND_BEYOND_TILES:
        dist_sq = World_Routine_016(cond_ptr);
        tile_thresh = (s32)cond->param_a;
        return !(dist_sq < (tile_thresh * tile_thresh * 2));

    case BH_COND_IS_DAMAGED:
        return World_Routine_017(cond_ptr);

    case BH_COND_NOT_DAMAGED:
        return World_Routine_017(cond_ptr) == 0;

    case BH_COND_IS_BURNING:
        bld_flags = buildings[cond->subject.index].flags;
        return (bld_flags & BH_BUILDING_FLAG_BURNING) != 0U;

    case BH_COND_NOT_BURNING:
        bld_flags = buildings[cond->subject.index].flags;
        return (bld_flags & BH_BUILDING_FLAG_EXTINGUISHED_MASK) != BH_BUILDING_FLAG_EXTINGUISHED_MASK;

    case BH_COND_IS_DESTROYED:
        return World_Routine_018(cond_ptr);

    case BH_COND_NOT_DESTROYED:
        return World_Routine_018(cond_ptr) == 0;

    case BH_COND_IS_INSIDE:
        return Comms_Routine_001(&cond->subject, &cond->target) != 0;

    case BH_COND_NOT_INSIDE:
        return Comms_Routine_001(&cond->subject, &cond->target) == 0;

    case BH_COND_MISSION_COMPLETE:
        return World_Routine_010(cond->param_a, &gBhState_0182) != 0;

    case BH_COND_MISSION_FAILED:
        return World_Routine_010(cond->param_a, &gBhState_0183) != 0;

    case BH_COND_WAVE_MUTATED:
        return World_Routine_009((s16)cond->param_a) == BH_WAVE_MUTATED;

    case BH_COND_WAVE_DESTROYED:
        return World_Routine_009((s16)cond->param_a) == BH_WAVE_DESTROYED;

    case BH_COND_TIMER_LT:
        timer_idx = cond->param_a;
        if (timer_idx == 1) {
            gBhState_0188 = (s16)((s32)cond->param_b - (s32)timers[timer_idx]);
        }
        return (s32)timers[cond->param_a] < (s32)cond->param_b;

    case BH_COND_TIMER_GE:
        timer_idx = cond->param_a;
        if (timer_idx == 1) {
            gBhState_0188 = (s16)((s32)cond->param_b - (s32)timers[timer_idx]);
        }
        return !((s32)timers[cond->param_a] < (s32)cond->param_b);

    case BH_COND_HAS_KEY:
        return BhComms_TestBitmaskPair(0, (s32)cond->param_a) != 0;

    case BH_COND_MISSING_KEY:
        return BhComms_TestBitmaskPair(0, (s32)cond->param_a) == 0;

    default:
        return 0;
    }
}

static s32 BhComms_AllConditionsMet(const BhDialogueRule *rule, BhDialogueCondition *conditions) {
    u8 idx;

    if (rule->cond_count == 0) {
        return 0;
    }

    for (idx = 0; idx < rule->cond_count; idx++) {
        void *cond_ptr = &conditions[(u32)rule->cond_start + idx];
        if (BhComms_EvalCondition(cond_ptr) == 0) {
            return 0;
        }
    }
    return 1;
}

u8 Comms_Routine_001(void *subject_ptr, void *target_ptr) {
    void *subj_raw = subject_ptr;
    void *targ_raw = target_ptr;
    const BhDialogueTargetRef *subj = BhComms_ResolveTargetRef(subj_raw);
    const BhDialogueTargetRef *targ = BhComms_ResolveTargetRef(targ_raw);

    if (subj->kind == BH_TARGET_PLAYER) {
        if (targ->kind == BH_TARGET_BUILDING) {
            return (u8)(gBhState_0204 == (s32)targ->index);
        }
        if (targ->kind == BH_TARGET_VEHICLE) {
            void *veh_raw = &gBhState_0011;
            BhVehicleRecord *vehicles = veh_raw;
            void *veh_ptr = &vehicles[targ->index];

            return (u8)(BhComms_AddrToPtr(gBhState_0019) == veh_ptr);
        }
    } else if (subj->kind == BH_TARGET_CHARACTER) {
        if (targ->kind == BH_TARGET_BUILDING) {
            void *bld_raw = &gBhState_0016;
            const BhBuildingFlagsEntry *buildings = bld_raw;
            u32 room_id = (buildings[targ->index].flags >> 2) & 0x0FU;

            return (u8)((u32)subj->index == room_id);
        }
    }

    return subj->kind;
}

/* Evaluates a dialogue condition record; bh_prototypes.h declares void return, while internal callers use BhComms_EvalCondition. */
void Comms_Routine_002(void *cond_ptr) {
    (void)BhComms_EvalCondition(cond_ptr);
}

s32 Comms_Routine_003(void) {
    if ((gBhState_0004 == BH_CUTSCENE_ERA_GREECE) &&
        (BhComms_TestBitmaskPair(0, BH_CUTSCENE_GREECE_KEY) != 0) &&
        (gBhState_0050 >= BH_CUTSCENE_MIN_PROGRESS)) {
        return 1;
    }

    osSyncPrintf("checkin for cutscenes\n");

    if ((gBhState_0004 == BH_CUTSCENE_ERA_SIBERIA) &&
        (BhComms_TestBitmaskPair(0, BH_CUTSCENE_SIBERIA_KEY_A) != 0) &&
        (BhComms_TestBitmaskPair(0, BH_CUTSCENE_SIBERIA_KEY_B) == 0)) {
        return 1;
    }

    return 0;
}

u8 Comms_Routine_004(s16 speaker_id) {
    void *rules_raw = &gBhState_0189;
    BhDialogueRule *rules = rules_raw;
    void *conds_raw = &gBhState_0190;
    BhDialogueCondition *conditions = conds_raw;
    s32 rule_idx;

    for (rule_idx = 0; rule_idx < BH_DIALOGUE_RULE_COUNT; rule_idx++) {
        BhDialogueRule *rule = &rules[rule_idx];

        if ((rule->active != 0) && (speaker_id == (s16)rule->speaker_id)) {
            if (BhComms_AllConditionsMet(rule, conditions) != 0) {
                u8 cond_idx;

                osSyncPrintf("Playing dialog %d because", rule->dialogue_id + 1);
                for (cond_idx = 0; cond_idx < rule->cond_count; cond_idx++) {
                    void *cond_ptr = &conditions[(u32)rule->cond_start + cond_idx];
                    World_Routine_014(cond_ptr);
                }
                osSyncPrintf("\n");
                return rule->dialogue_id;
            }
        }
    }

    osSyncPrintf("**** ERROR: Character %d has no valid responses ****\n", (u8)speaker_id);
    return 1U;
}

void Comms_Routine_005(void) {
    void *rules_raw = &gBhState_0189;
    BhDialogueRule *rules = rules_raw;
    void *conds_raw = &gBhState_0190;
    BhDialogueCondition *conditions = conds_raw;
    void *played_raw = &gBhState_0195;
    BhDialoguePlayedMask *played_mask = played_raw;
    s32 pending_valid = 0;
    s32 rule_idx;

    if (gBhState_0199 != 0) {
        return;
    }

    for (rule_idx = 0; rule_idx < BH_DIALOGUE_RULE_COUNT; rule_idx++) {
        BhDialogueRule *rule = &rules[rule_idx];
        s32 bit_idx = (BH_DIALOGUE_RULE_COUNT - 1) - rule_idx;
        s32 lo_bit = (s32)(1U << (u32)(bit_idx & 0x1F));
        s32 hi_bit = (lo_bit < 0) ? -1 : 0;

        if (((hi_bit & played_mask->hi_bits) != 0) || ((lo_bit & played_mask->lo_bits) != 0)) {
            continue;
        }
        if ((rule->active == 0) || ((s32)rule->speaker_id < BH_DAISY_SPEAKER_MIN_ID)) {
            continue;
        }
        if (BhComms_AllConditionsMet(rule, conditions) == 0) {
            continue;
        }

        if (gBhState_0192 == BH_DAISY_TIMER_INACTIVE) {
            u8 cond_idx;

            pending_valid = 1;
            osSyncPrintf("Daisy message %d will be played in %d seconds because", rule->dialogue_id + 1, rule->delay_seconds);
            for (cond_idx = 0; cond_idx < rule->cond_count; cond_idx++) {
                void *cond_ptr = &conditions[(u32)rule->cond_start + cond_idx];
                u32 remaining = (u32)(rule->cond_count - 1U) - cond_idx;

                World_Routine_014(cond_ptr);
                if (remaining == 0U) {
                    osSyncPrintf(".\n");
                } else if (remaining == 1U) {
                    osSyncPrintf(" and");
                } else {
                    osSyncPrintf(",");
                }
            }
            gBhState_0192 = (s32)rule->delay_seconds * BH_DAISY_FRAMES_PER_SEC;
        } else if (gBhState_0192 == 0) {
            osSyncPrintf("Playing daisy message %d\n", rule->dialogue_id + 1);
            Comms_Routine_027(rule->dialogue_id);
            conditions[rule->cond_start].opcode = BH_COND_NEVER;
            gBhState_0192 = BH_DAISY_TIMER_INACTIVE;
            rule->active = 0;
            played_mask->hi_bits |= hi_bit;
            played_mask->lo_bits |= lo_bit;
        } else {
            pending_valid = 1;
            gBhState_0192 -= 1;
        }
    }

    if ((gBhState_0192 != BH_DAISY_TIMER_INACTIVE) && (pending_valid == 0)) {
        osSyncPrintf("Pending daisy message is no longer valid.\n");
        gBhState_0192 = BH_DAISY_TIMER_INACTIVE;
    }
}

void Comms_Routine_006(void) {
    u64 clock_rate;
    u32 tick_x;
    u32 cpu_bar_end;
    u32 rsp_bar_end;
    s32 i;

    if (gBhState_0138 == 0) {
        return;
    }

    BhComms_EmitGfx(0xE7000000U, 0x00000000U);
    BhComms_EmitGfx(0xBA001402U, 0x00300000U);
    BhComms_EmitGfx(0xB900031DU, 0x0F0A4000U);
    BhComms_EmitGfx(0xF7000000U, 0xFFFFFFFFU);

    tick_x = BH_PROFILER_TICK_START_X;
    for (i = 0; i < BH_PROFILER_TICK_COUNT; i++) {
        u32 x_bits = (tick_x & 0x3FFU) << 14;

        BhComms_EmitGfx(x_bits | 0xF6000340U, x_bits | 0x00000300U);
        tick_x -= BH_PROFILER_TICK_STEP_X;
    }

    clock_rate = ((u64)gBhConst_0140 << 32) | (u64)gBhConst_0141;

    BhComms_EmitGfx(0xE7000000U, 0x00000000U);
    BhComms_EmitGfx(0xF7000000U, 0x003E003EU);
    cpu_bar_end = (u32)((((u64)(s64)gBhState_0215 * BH_PROFILER_MICROSEC_SCALE) / clock_rate) / BH_PROFILER_PIXEL_DIVISOR) + BH_PROFILER_BAR_X_ORIGIN;
    BhComms_EmitGfx(((cpu_bar_end & 0x3FFU) << 14) | 0xF600031CU, 0x00080308U);

    BhComms_EmitGfx(0xE7000000U, 0x00000000U);
    BhComms_EmitGfx(0xF7000000U, 0xF800F800U);
    rsp_bar_end = (u32)((((u64)(s64)gBhState_0216 * BH_PROFILER_MICROSEC_SCALE) / clock_rate) / BH_PROFILER_PIXEL_DIVISOR) + BH_PROFILER_BAR_X_ORIGIN;
    BhComms_EmitGfx(((rsp_bar_end & 0x3FFU) << 14) | 0xF6000334U, 0x00080320U);

    BhComms_EmitGfx(0xE7000000U, 0x00000000U);
    BhComms_EmitGfx(0xBA001402U, 0x00000000U);
    BhComms_EmitGfx(0xB7000000U, 0x00000001U);
    BhComms_EmitGfx(0xB900031DU, 0x00552078U);
}

s32 Comms_Routine_007(void) {
    s16 *queue_slot = &gBhState_0156;
    s32 idx;

    for (idx = BH_POWERUP_QUEUE_MAX_IDX; idx >= 0; idx--) {
        *queue_slot = BH_POWERUP_SLOT_EMPTY;
        queue_slot--;
    }
    return 0;
}

s8 Comms_Routine_008(s16 powerup_id) {
    s16 *queue_slot = &gBhState_0156;
    s32 idx;

    for (idx = BH_POWERUP_QUEUE_MAX_IDX; idx >= 0; idx--) {
        if (*queue_slot == BH_POWERUP_SLOT_EMPTY) {
            *queue_slot = powerup_id;
            osSyncPrintf("Remember to give power up %d\n", (u8)powerup_id);
            return (s8)idx;
        }
        queue_slot--;
    }
    return 0;
}

void Comms_Routine_009(s32 palette_mode) {
    void *proj_mtx_raw = BhComms_AddrToPtr(gBhState_0024);
    void *model_mtx_raw;
    s32 *model_mtx;
    s16 screen_center[3];
    s32 anim_tick;
    s32 div4;
    s32 div5;
    s32 div10;
    s32 tri60;
    s32 tri100;
    s32 tri20;
    s32 tri40;
    u32 env_rgba;
    u32 prim_rgba;
    u32 tex_addr;
    u16 next_tick;

    guOrtho(proj_mtx_raw, 0.0f, (f32)BH_SCREEN_WIDTH, (f32)BH_SCREEN_HEIGHT, 0.0f, -10000.0f, 10000.0f, 1.0f);
    BhComms_EmitGfx(0x01030040U, (u32)gBhState_0024 & 0x1FFFFFFFU);
    gBhState_0024 += 0x40;

    screen_center[0] = BH_SCREEN_WIDTH / 2;
    screen_center[1] = BH_SCREEN_HEIGHT / 2;
    screen_center[2] = 0;

    model_mtx_raw = BhComms_AddrToPtr(gBhState_0024);
    model_mtx = model_mtx_raw;
    Render_Routine_003(screen_center, NULL, NULL, model_mtx);
    BhComms_EmitGfx(0x01020040U, (u32)gBhState_0024 & 0x1FFFFFFFU);
    gBhState_0024 += 0x40;

    BhComms_EmitGfx(0xE8000000U, 0x00000000U);
    BhComms_EmitGfx(0xBA001301U, 0x00080000U);
    BhComms_EmitGfx(0xB900031DU, 0x0F0A4000U);
    BhComms_EmitGfx(0xB6000000U, 0x00003000U);
    BhComms_EmitGfx(0xB7000000U, 0x00020000U);

    anim_tick = (s32)(u16)gBhConst_0042;
    div4 = anim_tick / 4;
    div5 = anim_tick / 5;
    div10 = anim_tick / 10;

    tri60 = 0x1E - (div4 % 60);
    tri100 = 0x32 - (div5 % 100);
    tri20 = 0x14 - (div10 % 20);
    tri40 = 0x14 - (div4 % 40);

    env_rgba = BhComms_PackRgba(ABS(tri100) + 0x1E, ABS(tri60) + 0x19, ABS(tri20) + 0x14, 0xFFU);
    BhComms_EmitGfx(0xFB000000U, env_rgba);

    if (palette_mode == 0) {
        prim_rgba = BhComms_PackRgba(ABS(tri60) + 0x23, ABS(tri40) + 0x1E, ABS(tri100) + 0x28, 0xFFU);
    } else {
        prim_rgba = BhComms_PackRgba(ABS(tri100) + 0x8C, ABS(tri60) + 0x23, ABS(tri40) + 0x1E, 0xFFU);
    }
    BhComms_EmitGfx(0xFA00FFFFU, prim_rgba);

    BhComms_EmitGfx(0xBB000001U, 0x80008000U);
    BhComms_EmitGfx(0xE7000000U, 0x00000000U);
    BhComms_EmitGfx(0xFC309861U, 0x5532FF7FU);
    BhComms_EmitGfx(0xBA000E02U, 0x00000000U);
    BhComms_EmitGfx(0xBA000C02U, 0x00002000U);

    tex_addr = (BhComms_PtrToAddr(gRspSegment_0014) + ((u32)(div5 % 8) << 8)) & 0x1FFFFFFFU;
    BhComms_EmitGfx(0xFD700000U, tex_addr);
    BhComms_EmitGfx(0xF5700000U, 0x07010040U);
    BhComms_EmitGfx(0xE6000000U, 0x00000000U);
    BhComms_EmitGfx(0xF3000000U, 0x0707F400U);
    BhComms_EmitGfx(0xE7000000U, 0x00000000U);
    BhComms_EmitGfx(0xF5680400U, 0x00010040U);
    BhComms_EmitGfx(0xF2000000U, 0x0003C03CU);
    BhComms_EmitGfx(0xE7000000U, 0x00000000U);

    gBhConst_0031 += 1U;
    if (gBhConst_0031 == BH_BG_SCROLL_MOD_WRAP) {
        gBhConst_0031 = 0U;
    }

    Render_Routine_029(BH_SCREEN_WIDTH, BH_SCREEN_HEIGHT, (s8)-1, (s8)-1, 0xFFU);

    next_tick = (u16)((gBhConst_0042 + 1U) & 0xFFFFU);
    gBhConst_0042 = (u32)next_tick;
    if ((u32)next_tick >= BH_BG_ANIM_TICK_MAX) {
        gBhConst_0042 = 0U;
    }
}
