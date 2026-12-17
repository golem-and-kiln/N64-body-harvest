/* Cheat-code input handling, scripted event action dispatch, arena state reset, and byte-stream helpers. */
#include "game_api.h"
#include "core/game_loop_and_mode_state.h"

STATIC_ASSERT(sizeof(BhCheatTableEntry) == 0x10, "BhCheatTableEntry must be 16 bytes");
STATIC_ASSERT(offsetof(BhCheatTableEntry, callback_addr) == 0x0C, "BhCheatTableEntry.callback_addr must be at 0x0C");
STATIC_ASSERT(sizeof(BhEventActionStep) == 3, "BhEventActionStep must be 3 bytes");
STATIC_ASSERT(sizeof(BhStateTargetRef) == 3, "BhStateTargetRef must be 3 bytes");
STATIC_ASSERT(sizeof(BhStateCharSlot) == 2, "BhStateCharSlot must be 2 bytes");
STATIC_ASSERT(sizeof(BhStateActorSlot) == 0x50, "BhStateActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhStateBuildingSlot) == 0x18, "BhStateBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(offsetof(BhStateBuildingSlot, flags_0B) == 0x0B, "BhStateBuildingSlot.flags_0B must be at 0x0B");
STATIC_ASSERT(sizeof(BhStatePlayerScoreView) == 0x34, "BhStatePlayerScoreView must be 0x34 bytes");
STATIC_ASSERT(offsetof(BhStatePlayerScoreView, score) == 0x30, "BhStatePlayerScoreView.score must be at 0x30");
STATIC_ASSERT(sizeof(BhArenaWorkRecord) == 0x226, "BhArenaWorkRecord must be 0x226 bytes");
STATIC_ASSERT(sizeof(BhArenaSlot6) == 6, "BhArenaSlot6 must be 6 bytes");
STATIC_ASSERT(offsetof(BhArenaWorkBlock, flags4) == 0x3390, "BhArenaWorkBlock.flags4 must be at 0x3390");
STATIC_ASSERT(offsetof(BhArenaWorkBlock, pairs2) == 0x3490, "BhArenaWorkBlock.pairs2 must be at 0x3490");

/* Converts a 32-bit guest virtual address integer into an opaque pointer without plain casts. */
static void *GameLoop_StatePtrFromAddr(u32 addr) {
    BhStateAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Reads one byte from the active arena script stream at gArenaWork_0178 and advances it. */
static u8 GameLoop_ReadStreamByte(void) {
    BhStateAddrConv conv = { 0 };
    u8 val;

    conv.addr = (uintptr_t)gArenaWork_0178;
    val = *conv.u8_ptr;
    gArenaWork_0178 += 1U;
    gArenaWork_0179 = val;
    return val;
}

void GameLoop_037(void) {
    gGameData_0262 = 1U;
}

void GameLoop_038(void) {
    gGameData_0036 = (gGameData_0036 == 0U) ? 1U : 0U;
}

void GameLoop_039(s32 ch) {
    void *buf_raw = &gArenaWork_0169;
    u8 *cheat_buf = buf_raw;
    s32 i;

    if (gArenaWork_0173 != 0) {
        for (i = BH_CHEAT_BUF_LEN - 1; i > 0; i--) {
            cheat_buf[i] = cheat_buf[i - 1];
        }
        cheat_buf[0] = (u8)(ch & 0xFF);
    }
}

void GameLoop_040(void) {
    u8 cheat_tag[12];
    void *buf_raw = &gArenaWork_0169;
    u8 *cheat_buf = buf_raw;
    s32 i;

    Core_Routine_017(gBhState_0157, cheat_tag);

    for (i = BH_CHEAT_BUF_LEN - 1; i >= 0; i--) {
        cheat_buf[i] = (u8)BH_CHEAT_FILL_CHAR;
    }

    gArenaWork_0172 = 0;
    if ((cheat_tag[0] == BH_CHEAT_TAG_0) && (cheat_tag[1] == BH_CHEAT_TAG_1) &&
        (cheat_tag[2] == BH_CHEAT_TAG_2) && (cheat_tag[3] == BH_CHEAT_TAG_3) &&
        (cheat_tag[4] == BH_CHEAT_TAG_4) && (cheat_tag[5] == BH_CHEAT_TAG_5)) {
        gArenaWork_0173 = 1;
        return;
    }
    gArenaWork_0173 = 0;
}

void GameLoop_041(s32 cheat_index) {
    void *table_raw = &gGameData_0024;
    const BhCheatTableEntry *entries = table_raw;
    BhStateAddrConv conv = { 0 };

    Comms_Routine_041((s16)(cheat_index + BH_CHEAT_MSG_BASE));
    conv.addr = (uintptr_t)entries[cheat_index].callback_addr;
    conv.fn();
}

void GameLoop_042(void) {
    void *table_raw = &gGameData_0024;
    const BhCheatTableEntry *entries = table_raw;
    void *buf_raw = &gArenaWork_0169;
    const u8 *cheat_buf = buf_raw;
    s32 i;

    if ((gBhState_0025 != 0U) && (gArenaWork_0172 == 1)) {
        return;
    }

    if ((gBhState_0025 != 0U) && (gArenaWork_0172 == 0)) {
        switch ((BhCheatButtonMask)gBhState_0025) {
        case BH_CHEAT_BTN_A:
            GameLoop_039('a');
            break;
        case BH_CHEAT_BTN_B:
            GameLoop_039('b');
            break;
        case BH_CHEAT_BTN_CLEFT:
            GameLoop_039('w');
            break;
        case BH_CHEAT_BTN_CDOWN:
            GameLoop_039('s');
            break;
        case BH_CHEAT_BTN_CUP:
            GameLoop_039('n');
            break;
        case BH_CHEAT_BTN_CRIGHT:
            GameLoop_039('e');
            break;
        case BH_CHEAT_BTN_Z:
            GameLoop_039('f');
            break;
        case BH_CHEAT_BTN_DUP:
            GameLoop_039('u');
            break;
        case BH_CHEAT_BTN_DDOWN:
            GameLoop_039('d');
            break;
        case BH_CHEAT_BTN_DLEFT:
            GameLoop_039('l');
            break;
        case BH_CHEAT_BTN_DRIGHT:
            GameLoop_039('r');
            break;
        default:
            break;
        }
        gArenaWork_0172 = 1;
    } else {
        gArenaWork_0172 = 0;
    }

    for (i = BH_CHEAT_ENTRY_COUNT - 1; i >= 0; i--) {
        const u8 *code = entries[i].code;
        s32 len = BH_CHEAT_MIN_LEN;
        s32 match_idx;

        if (code[BH_CHEAT_MIN_LEN] != 0U) {
            do {
                len += 1;
            } while (code[len] != 0U);
        }

        match_idx = len - 1;
        while ((match_idx >= 0) && (code[(len - 1) - match_idx] == cheat_buf[match_idx])) {
            match_idx -= 1;
        }

        if (match_idx == -1) {
            GameLoop_041(i);
            GameLoop_040();
        }
    }
}

void GameLoop_043(u8 start_index) {
    void *steps_raw = &gArenaWork_0184;
    const BhEventActionStep *steps = steps_raw;
    const BhEventActionStep *step;

    if (start_index == BH_EVENT_INDEX_NONE) {
        return;
    }

    step = &steps[start_index];
    while (step->opcode != BH_EVENT_OP_SENTINEL) {
        switch ((BhEventActionOp)step->opcode) {
        case BH_EVENT_OP_HARVESTER:
            AlienHarvesters_134((s16)step->arg);
            break;
        case BH_EVENT_OP_TRIGGER_CHEAT:
            GameLoop_041((s32)step->arg);
            break;
        case BH_EVENT_OP_PLACE_OR_FLAG: {
            void *targets_raw = &gArenaWork_0186;
            BhStateTargetRef *targets = targets_raw;
            BhStateTargetRef *target = &targets[step->extra];

            if (target->kind == BH_STATE_TARGET_BUILDING) {
                void *bld_raw = &gBhState_0015;
                BhStateBuildingSlot *buildings = bld_raw;
                BhStateBuildingSlot *building = &buildings[target->index];

                building->flags_0B = (u8)((((u32)step->arg << 2) & BH_EVENT_BUILDING_FLAG_MASK) |
                                          ((u32)building->flags_0B & BH_EVENT_BUILDING_FLAG_KEEP));
            } else {
                void *target_raw = target;
                s16 *target_s16 = target_raw;
                void *chars_raw = &gBhState_0184;
                BhStateCharSlot *char_slots = chars_raw;
                void *actors_raw = &gBhState_0007;
                BhStateActorSlot *actors = actors_raw;
                s16 world_x;
                s16 world_z;
                u8 actor_idx;

                World_Routine_008(target_s16, &world_x, &world_z);
                actor_idx = WorldGrid_016(char_slots[step->arg].slot_kind);
                actors[actor_idx].pos_x = (s16)(world_x - BH_EVENT_ACTOR_X_BIAS);
                actors[actor_idx].pos_z = world_z;
                char_slots[step->arg].actor_index = actor_idx;
            }
            break;
        }
        case BH_EVENT_OP_TERRAIN_ACTION:
            TerrainCollision_068((s16)step->arg);
            break;
        case BH_EVENT_OP_SPAWN_SCENE: {
            u32 rand_x = (u32)Core_Routine_037() & 0xFFFFU;
            u32 rand_z = (u32)Core_Routine_037();
            void *player_raw = GameLoop_StatePtrFromAddr(gBhState_0019);
            const BhStatePlayerPosView *player = player_raw;
            s16 spawn_x = (s16)(s32)(((f32)(s32)(rand_x & BH_EVENT_SPAWN_JITTER_MASK) +
                ((f32)player->pos_x + (gBhConstFlt_0046 * BH_EVENT_SPAWN_DIR_SCALE))) - BH_EVENT_SPAWN_JITTER_BIAS);
            s16 spawn_y = (s16)(player->pos_y + BH_EVENT_SPAWN_Y_OFFSET);
            s16 spawn_z = (s16)(s32)(((f32)(s32)(rand_z & BH_EVENT_SPAWN_JITTER_MASK) +
                ((f32)player->pos_z + (gBhConstFlt_0045 * BH_EVENT_SPAWN_DIR_SCALE))) - BH_EVENT_SPAWN_JITTER_BIAS);

            SceneAnd_074(spawn_x, spawn_y, spawn_z, (s32)step->arg);
            break;
        }
        case BH_EVENT_OP_WAVE_OR_SCORE: {
            u8 val = step->arg;

            if ((val >= BH_EVENT_WAVE_ARG_MIN) && (val < BH_EVENT_WAVE_ARG_MAX)) {
                s16 wave_op = (s16)((s32)val - BH_EVENT_WAVE_ARG_BASE);
                s16 wave_arg;

                switch ((BhWaveDispatchOp)wave_op) {
                case BH_WAVE_DISPATCH_3:
                case BH_WAVE_DISPATCH_4:
                    wave_arg = BH_EVENT_WAVE_VAL_10;
                    break;
                case BH_WAVE_DISPATCH_5:
                    wave_arg = BH_EVENT_WAVE_VAL_100;
                    break;
                case BH_WAVE_DISPATCH_6:
                    wave_arg = BH_EVENT_WAVE_VAL_5;
                    break;
                case BH_WAVE_DISPATCH_7:
                    wave_arg = BH_EVENT_WAVE_VAL_3;
                    break;
                case BH_WAVE_DISPATCH_9:
                    wave_arg = BH_EVENT_WAVE_VAL_8;
                    break;
                default:
                    wave_arg = BH_EVENT_WAVE_VAL_DEFAULT;
                    break;
                }
                WaveAnd_071((s32)wave_op, wave_arg);
            } else if ((s32)val < BH_EVENT_SCORE_ARG_LIMIT) {
                void *ps_raw = GameLoop_StatePtrFromAddr(gBhState_0214);
                BhStatePlayerScoreView *player_state = ps_raw;

                player_state->score += (s32)val * BH_EVENT_SCORE_MULTIPLIER;
            } else {
                s32 bit_idx = (s32)val - BH_EVENT_BITMASK_ARG_BASE;

                World_ClearBitmaskPair(bit_idx >> 31, bit_idx);
            }
            break;
        }
        case BH_EVENT_OP_ERA_DISPATCH:
            BhEra_DispatchOp(((s32)step->arg - (gBhState_0004 * BH_EVENT_ERA_OP_STRIDE)) + BH_EVENT_ERA_OP_STRIDE, 0);
            break;
        case BH_EVENT_OP_CLEAR_FLAG: {
            void *flags_raw = &gBhState_0187;
            u8 *flags = flags_raw;

            flags[step->arg] = 0U;
            if (step->arg == 1U) {
                gArenaWork_0175 = gArenaWork_0196;
                gBhState_0188 = 0;
            }
            break;
        }
        case BH_EVENT_OP_COMMS_MESSAGE:
            Comms_Routine_027((u16)((gBhState_0004 * BH_EVENT_COMMS_ERA_STRIDE) + (s32)step->arg - BH_EVENT_COMMS_ERA_STRIDE));
            break;
        default:
            break;
        }
        step += 1;
    }
}

void GameLoop_044(void) {
    void *arena_raw = &gArenaWork_0199;
    u8 *arena_bytes = arena_raw;
    BhArenaWorkBlock *arena_block = arena_raw;
    void *slots6_raw = &gArenaWork_0180;
    BhArenaSlot6 *slots6 = slots6_raw;
    void *state_flags_raw = &gBhState_0187;
    u8 *state_flags = state_flags_raw;
    void *state_targets_raw = &gBhState_0186;
    BhStateTargetRef *state_targets = state_targets_raw;
    void *ptr_slots_raw = &gArenaWork_0176;
    u32 *ptr_slots = ptr_slots_raw;
    void *arena_targets_raw = &gArenaWork_0186;
    BhStateTargetRef *arena_targets = arena_targets_raw;
    void *char_slots_raw = &gBhState_0184;
    BhStateCharSlot *char_slots = char_slots_raw;
    void *aux_halves_raw = &gArenaWork_0207;
    s16 *aux_halves = aux_halves_raw;
    s32 i;

    for (i = 0; i < BH_ARENA_CLEAR_BYTES; i++) {
        arena_bytes[i] = 0U;
    }

    for (i = BH_ARENA_RECORD_COUNT - 1; i >= 0; i--) {
        arena_block->records[i].val_00 = BH_ARENA_INIT_VAL_6E;
        arena_block->records[i].val_32 = BH_ARENA_INIT_VAL_64;
        arena_block->records[i].val_64 = BH_ARENA_INIT_VAL_64;
    }

    for (i = BH_ARENA_FLAGS4_COUNT - 1; i >= 0; i--) {
        u8 prev = arena_block->flags4[i].flags_00;

        arena_block->flags4[i].flags_00 = (u8)((prev & BH_ARENA_INIT_KEEP_HIGH_BIT) | BH_ARENA_INIT_LOW7_MASK);
    }

    for (i = BH_ARENA_SLOT6_COUNT - 1; i >= 0; i--) {
        slots6[i].slot_00 = 0U;
        slots6[i].slot_01 = BH_ARENA_SLOT_NONE;
        slots6[i].slot_02 = 0U;
        slots6[i].slot_03 = 0U;
        slots6[i].slot_04 = BH_ARENA_SLOT_NONE;
    }

    for (i = BH_ARENA_STATE_FLAG_COUNT - 1; i >= 0; i--) {
        state_flags[i] = BH_ARENA_SLOT_NONE;
    }

    for (i = BH_ARENA_PAIRS2_COUNT - 1; i >= 0; i--) {
        arena_block->pairs2[i].slot_00 = BH_ARENA_INIT_PAIR_C1;
        arena_block->pairs2[i].slot_01 = BH_ARENA_INIT_PAIR_C1;
    }

    for (i = BH_ARENA_TARGET_SLOT_COUNT - 1; i >= 0; i--) {
        state_targets[i].kind = BH_ARENA_SLOT_NONE;
    }

    for (i = BH_ARENA_PTR_SLOT_COUNT - 1; i >= 0; i--) {
        ptr_slots[i] = 0U;
    }

    for (i = BH_ARENA_TARGET_SLOT_COUNT - 1; i >= 0; i--) {
        arena_targets[i].kind = BH_ARENA_SLOT_NONE;
    }

    for (i = BH_ARENA_CHAR_SLOT_COUNT - 1; i >= 0; i--) {
        char_slots[i].slot_kind = 0U;
        char_slots[i].actor_index = 0U;
    }

    for (i = BH_ARENA_AUX_HALF_COUNT - 1; i >= 0; i--) {
        aux_halves[i] = 0;
    }

    gArenaWork_0174 = 0;
    gBhState_0446 = -1;
    gArenaWork_0195 = 0;
    gArenaWork_0194 = 0;
    gArenaWork_0192 = 0;
    gArenaWork_0191 = 0;
    gArenaWork_0190 = 0;
    gArenaWork_0189 = 0;
    gArenaWork_0188 = 0;
    gArenaWork_0193 = 0;
    gArenaWork_0197 = 0;
    gArenaWork_0206 = gArenaWork_0197;
    gArenaWork_0021 = gArenaWork_0206;
    gArenaWork_0020 = gArenaWork_0021;
    gBhState_0445 = (s32)gArenaWork_0020;
    gArenaWork_0196 = gArenaWork_0020;
    gArenaWork_0175 = (s16)BH_ARENA_SLOT_NONE;
    gBhState_0192 = -1;
}

s32 GameLoop_045(s32 kind) {
    u8 target_kind = (u8)kind;

    return (target_kind == BH_STATE_TARGET_PLAYER) ||
           (target_kind == BH_STATE_TARGET_VEHICLE) ||
           (target_kind == BH_STATE_TARGET_BUILDING) ||
           (target_kind == BH_STATE_TARGET_CHARACTER) ||
           (target_kind == BH_STATE_TARGET_LOCATION) ||
           (target_kind == BH_STATE_TARGET_RANDOM_OBJ);
}

s32 GameLoop_046(s32 op) {
    u8 opcode = (u8)op;

    return (opcode >= BH_EVENT_OP_HARVESTER) && (opcode < BH_EVENT_OP_END_RANGE);
}

u8 GameLoop_047(void) {
    return GameLoop_ReadStreamByte();
}

u8 GameLoop_048(void) {
    return GameLoop_ReadStreamByte();
}
