/* Effect unit pool allocation/release and smoke trail spawning, updating, and display-list rendering. */
#include "game_api.h"
#include "player/player_control_and_combat_handlers.h"

STATIC_ASSERT(sizeof(BhHandlerGfxCmd) == 8, "BhHandlerGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(PlayerControlAndBhEffectUnit) == 0x1C, "BhEffectUnit must be 0x1C bytes");
STATIC_ASSERT(sizeof(PlayerControlAndBhEffectSlot) == 0x0C, "BhEffectSlot must be 0x0C bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without pointer casts. */
static void *BhHandler_AddrToPtr(u32 addr) {
    BhHandlerAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without pointer casts. */
static u32 BhHandler_PtrToAddr(void *ptr) {
    BhHandlerAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base array of 0x1C-byte effect units backed by gArenaWork_0024. */
static PlayerControlAndBhEffectUnit *BhHandler_GetUnits(void) {
    void *raw = &gArenaWork_0024;

    return raw;
}

/* Returns the dynamic (gArenaWork_0364) or permanent (gArenaWork_0370) effect list table. */
static PlayerControlAndBhEffectSlot *BhHandler_GetEffectTable(s32 is_permanent) {
    void *raw = (is_permanent != 0) ? &gArenaWork_0370 : &gArenaWork_0364;

    return raw;
}

/* Emits one 64-bit RSP/RDP display list command into the buffer at gBhState_0023. */
static void BhHandler_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhHandler_AddrToPtr(gBhState_0023);
    BhHandlerGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhHandlerGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Emits the shared 32x32 smoke texture tile setup sequence after SetCombine and SetTImg. */
static void BhHandler_EmitSmokeTileSetup(void) {
    BhHandler_EmitGfxCmd(BH_SMOKE_GFX_SET_TILE_LOAD, BH_SMOKE_GFX_TILE7_PARAMS);
    BhHandler_EmitGfxCmd(BH_SMOKE_GFX_LOAD_SYNC, 0U);
    BhHandler_EmitGfxCmd(BH_SMOKE_GFX_LOAD_BLOCK, BH_SMOKE_GFX_LOAD_BLOCK_32X32);
    BhHandler_EmitGfxCmd(BH_SMOKE_GFX_PIPE_SYNC, 0U);
    BhHandler_EmitGfxCmd(BH_SMOKE_GFX_SET_TILE_DRAW, BH_SMOKE_GFX_DRAW_TILE_PARAMS);
    BhHandler_EmitGfxCmd(BH_SMOKE_GFX_SET_TILE_SIZE, BH_SMOKE_GFX_TILE_SIZE_32X32);
}

/* Stages one smoke puff's position, color, alpha, and size into shared render globals and draws it. */
static void BhHandler_DrawSmokePuff(PlayerControlAndBhEffectUnit *unit, f32 pos_x, f32 pos_y, f32 pos_z) {
    gArenaWork_0357 = BhHandler_PtrToAddr(&unit->color_r);
    gArenaWork_0358 = unit->color_a;
    gBhConstFlt_0103 = pos_x;
    gBhConstFlt_0104 = pos_y;
    gBhConstFlt_0105 = pos_z;
    gBhConstFlt_0106 = (f32)unit->scale_or_life;
    DestructiblesAnd_006();
    gArenaWork_0412 = (s16)(gArenaWork_0412 + BH_SMOKE_VTX_COUNT_STEP);
}

/* Allocates a single dynamic effect unit for effect_id. */
void PlayerControl_073(u8 effect_id) {
    PlayerControl_072(effect_id, 0);
}

/* Allocates a linked triple of units for an effect, rolling back on failure. */
s16 PlayerControl_074(s32 effect_id_raw, s32 is_permanent) {
    u8 effect_id = (u8)effect_id_raw;
    s16 first_idx = PlayerControl_072(effect_id, is_permanent);
    s16 second_idx;
    s16 third_idx;

    if (first_idx == BH_EFFECT_UNIT_INVALID) {
        return BH_EFFECT_UNIT_INVALID;
    }

    second_idx = PlayerControl_072(effect_id, is_permanent);
    if (second_idx == BH_EFFECT_UNIT_INVALID) {
        PlayerControl_076(first_idx, effect_id, is_permanent);
        return BH_EFFECT_UNIT_INVALID;
    }

    third_idx = PlayerControl_072(effect_id, is_permanent);
    if (third_idx == BH_EFFECT_UNIT_INVALID) {
        PlayerControl_076(first_idx, effect_id, is_permanent);
        PlayerControl_076(second_idx, effect_id, is_permanent);
        return BH_EFFECT_UNIT_INVALID;
    }

    return first_idx;
}

/* Allocates a linked pair of units for an effect, rolling back on failure. */
s16 PlayerControl_075(u8 effect_id, s32 is_permanent) {
    s16 first_idx = PlayerControl_072(effect_id, is_permanent);
    s16 second_idx;

    if (first_idx == BH_EFFECT_UNIT_INVALID) {
        return BH_EFFECT_UNIT_INVALID;
    }

    second_idx = PlayerControl_072(effect_id, is_permanent);
    if (second_idx == BH_EFFECT_UNIT_INVALID) {
        PlayerControl_076(first_idx, effect_id, is_permanent);
        return BH_EFFECT_UNIT_INVALID;
    }

    return first_idx;
}

/* Frees one effect unit from its dynamic or permanent effect chain and updates pool bookkeeping. */
void PlayerControl_076(s16 unit_idx, u8 effect_id, s32 is_permanent) {
    PlayerControlAndBhEffectUnit *units = BhHandler_GetUnits();
    PlayerControlAndBhEffectUnit *unit;
    PlayerControlAndBhEffectSlot *effects;
    PlayerControlAndBhEffectSlot *effect;

    if ((unit_idx < 0) || (unit_idx >= BH_EFFECT_UNIT_CAPACITY)) {
        if (is_permanent != 0) {
            osSyncPrintf("ERROR - call to free invalid unit: index %d from permanent effect %d\n",
                         (s32)unit_idx, (s32)effect_id);
        } else {
            osSyncPrintf("ERROR - call to free invalid unit: index %d from effect %d\n",
                         (s32)unit_idx, (s32)effect_id);
        }
        return;
    }

    unit = &units[unit_idx];
    if ((unit->flags & BH_EFFECT_UNIT_FLAG_ACTIVE) == 0U) {
        if (is_permanent != 0) {
            osSyncPrintf("UNIT POOL CRITICAL ERROR - Call to free unused unit %d from permanent effect %d\n",
                         (s32)unit_idx, (s32)effect_id);
        } else {
            osSyncPrintf("UNIT POOL CRITICAL ERROR - Call to free unused unit %d from effect %d\n",
                         (s32)unit_idx, (s32)effect_id);
        }
        return;
    }

    effects = BhHandler_GetEffectTable(is_permanent);
    effect = &effects[effect_id];

    switch (effect->unit_count) {
    case BH_EFFECT_COUNT_EMPTY:
        osSyncPrintf("ERROR : Tried to kill unit from effect which has no units.\n");
        effect->head_idx = BH_EFFECT_LIST_EMPTY;
        effect->tail_idx = BH_EFFECT_LIST_EMPTY;
        return;

    case BH_EFFECT_COUNT_SINGLE:
        effect->head_idx = BH_EFFECT_LIST_EMPTY;
        effect->tail_idx = BH_EFFECT_LIST_EMPTY;
        break;

    case BH_EFFECT_COUNT_PAIR:
        if (unit->prev_idx == BH_EFFECT_NODE_HEAD_SENTINEL) {
            effect->head_idx = unit->next_idx;
            units[effect->head_idx].prev_idx = BH_EFFECT_NODE_HEAD_SENTINEL;
            units[effect->head_idx].next_idx = BH_EFFECT_NODE_TAIL_SENTINEL;
        } else if (unit->next_idx == BH_EFFECT_NODE_TAIL_SENTINEL) {
            effect->tail_idx = unit->prev_idx;
            units[effect->head_idx].prev_idx = BH_EFFECT_NODE_HEAD_SENTINEL;
            units[effect->head_idx].next_idx = BH_EFFECT_NODE_TAIL_SENTINEL;
        } else {
            osSyncPrintf("ERROR : Unit list inconsistency occurred with 2 units left.\n");
        }
        break;

    default:
        if (unit->prev_idx == BH_EFFECT_NODE_HEAD_SENTINEL) {
            effect->head_idx = unit->next_idx;
            units[unit->next_idx].prev_idx = BH_EFFECT_NODE_HEAD_SENTINEL;
        } else if (unit->next_idx == BH_EFFECT_NODE_TAIL_SENTINEL) {
            effect->tail_idx = unit->prev_idx;
            units[unit->prev_idx].next_idx = BH_EFFECT_NODE_TAIL_SENTINEL;
        } else {
            units[unit->next_idx].prev_idx = unit->prev_idx;
            units[unit->prev_idx].next_idx = unit->next_idx;
        }
        break;
    }

    unit->flags = 0U;
    unit->effect_id = BH_EFFECT_UNIT_ID_UNASSIGNED;
    effect->unit_count = (u8)(effect->unit_count - 1U);
    gArenaWork_0400 = (s16)(gArenaWork_0400 - 1);
    if (unit_idx < gArenaWork_0401) {
        gArenaWork_0401 = unit_idx;
    }
}

/* Frees a triple-unit effect starting at unit_idx. */
void PlayerControl_077(s16 unit_idx, s8 effect_id, s32 is_permanent) {
    u8 eff_idx = (u8)effect_id;

    if ((unit_idx >= 0) && (unit_idx < BH_EFFECT_UNIT_CAPACITY) && (eff_idx < BH_EFFECT_DYN_SLOT_COUNT)) {
        PlayerControlAndBhEffectUnit *units = BhHandler_GetUnits();

        if ((units[unit_idx].flags & BH_EFFECT_UNIT_FLAG_ACTIVE) != 0U) {
            s16 second_idx = units[unit_idx].next_idx;
            s16 third_idx;

            PlayerControl_076(unit_idx, eff_idx, is_permanent);
            third_idx = units[second_idx].next_idx;
            PlayerControl_076(second_idx, eff_idx, is_permanent);
            PlayerControl_076(third_idx, eff_idx, is_permanent);
            return;
        }
    }

    osSyncPrintf("EFFECTS WARNING : Call to free up invalid triple effect unit.\n");
}

/* Frees a double-unit effect starting at unit_idx. */
void PlayerControl_078(s16 unit_idx, s8 effect_id, s32 is_permanent) {
    u8 eff_idx = (u8)effect_id;

    if ((unit_idx >= 0) && (unit_idx < BH_EFFECT_UNIT_CAPACITY) && (eff_idx < BH_EFFECT_DYN_SLOT_COUNT)) {
        PlayerControlAndBhEffectUnit *units = BhHandler_GetUnits();

        if ((units[unit_idx].flags & BH_EFFECT_UNIT_FLAG_ACTIVE) != 0U) {
            s16 second_idx = units[unit_idx].next_idx;

            PlayerControl_076(unit_idx, eff_idx, is_permanent);
            PlayerControl_076(second_idx, eff_idx, is_permanent);
            return;
        }
    }

    osSyncPrintf("EFFECTS WARNING : Call to free up invalid double effect unit.\n");
}

/* Spawns a randomized smoke or fire puff unit for a dynamic smoke trail effect. */
void PlayerControl_079(s16 pos_x, s16 pos_y, s16 pos_z, u8 effect_id, u8 smoke_kind) {
    PlayerControlAndBhEffectSlot *dyn_effects;
    PlayerControlAndBhEffectSlot *effect;
    PlayerControlAndBhEffectUnit *units;
    PlayerControlAndBhEffectUnit *unit;
    s16 unit_idx;

    if (effect_id >= BH_EFFECT_DYN_SLOT_COUNT) {
        return;
    }

    dyn_effects = BhHandler_GetEffectTable(0);
    effect = &dyn_effects[effect_id];
    if (effect->type_id != BH_EFFECT_TYPE_SMOKE_TRAIL) {
        return;
    }

    /* Throttle smoke puff spawns under medium/high pool occupancy. */
    if ((gArenaWork_0410 == BH_EFFECT_LOAD_MEDIUM) &&
        ((Core_Routine_037() % BH_EFFECT_THROTTLE_MOD) >= BH_EFFECT_THROTTLE_MEDIUM_CUTOFF)) {
        return;
    }
    if ((gArenaWork_0410 == BH_EFFECT_LOAD_HIGH) &&
        ((Core_Routine_037() % BH_EFFECT_THROTTLE_MOD) >= BH_EFFECT_THROTTLE_HIGH_CUTOFF)) {
        return;
    }

    unit_idx = PlayerControl_072(effect_id, 0);
    if (unit_idx == BH_EFFECT_UNIT_INVALID) {
        return;
    }

    units = BhHandler_GetUnits();
    unit = &units[unit_idx];

    if ((smoke_kind == BH_SMOKE_KIND_GRAY) || (smoke_kind == BH_SMOKE_KIND_DARK)) {
        unit->scale_or_life = (s16)((Core_Routine_037() % BH_SMOKE_GRAY_LIFE_MOD) + BH_SMOKE_GRAY_LIFE_BASE);
        unit->pos_x = (s16)(((Core_Routine_037() % BH_SMOKE_GRAY_XZ_MOD) + pos_x) - BH_SMOKE_GRAY_XZ_BIAS);
        unit->pos_y = (s16)(((Core_Routine_037() % BH_SMOKE_GRAY_Y_MOD) + pos_y) - BH_SMOKE_GRAY_Y_BIAS);
        unit->pos_z = (s16)(((Core_Routine_037() % BH_SMOKE_GRAY_XZ_MOD) + pos_z) - BH_SMOKE_GRAY_XZ_BIAS);
        unit->color_r = BH_SMOKE_GRAY_RGB;
        unit->color_g = BH_SMOKE_GRAY_RGB;
        unit->color_b = BH_SMOKE_GRAY_RGB;
        unit->color_a = BH_SMOKE_ALPHA_INIT;
        if (smoke_kind == BH_SMOKE_KIND_GRAY) {
            WaveAnd_061(unit->pos_x, unit->pos_y, unit->pos_z, BH_SMOKE_WAVE_KIND_GRAY, (s16)effect_id);
        }
    } else if (smoke_kind == BH_SMOKE_KIND_FIRE) {
        unit->scale_or_life = (s16)((Core_Routine_037() % BH_SMOKE_FIRE_LIFE_MOD) + BH_SMOKE_FIRE_LIFE_BASE);
        unit->pos_x = (s16)(((Core_Routine_037() % BH_SMOKE_FIRE_XYZ_MOD) + pos_x) - BH_SMOKE_FIRE_XYZ_BIAS);
        unit->pos_y = (s16)(((Core_Routine_037() % BH_SMOKE_FIRE_XYZ_MOD) + pos_y) - BH_SMOKE_FIRE_XYZ_BIAS);
        unit->pos_z = (s16)(((Core_Routine_037() % BH_SMOKE_FIRE_XYZ_MOD) + pos_z) - BH_SMOKE_FIRE_XYZ_BIAS);
        unit->color_r = (u8)((Core_Routine_037() % BH_SMOKE_FIRE_RGB_MOD) + BH_SMOKE_FIRE_RGB_BASE);
        unit->color_g = (u8)((Core_Routine_037() % BH_SMOKE_FIRE_RGB_MOD) + BH_SMOKE_FIRE_RGB_BASE);
        unit->color_b = (u8)((Core_Routine_037() % BH_SMOKE_FIRE_RGB_MOD) + BH_SMOKE_FIRE_RGB_BASE);
        unit->color_a = BH_SMOKE_ALPHA_INIT;
        WaveAnd_061(unit->pos_x, unit->pos_y, unit->pos_z, BH_SMOKE_WAVE_KIND_FIRE, (s16)effect_id);
    }

    unit->style = smoke_kind;
    effect->anchor_unit_idx = unit_idx;
}

/* Allocates a new dynamic smoke trail effect and spawns its initial smoke puff. */
u8 PlayerControl_080(s16 pos_x, s16 pos_y, s16 pos_z, u8 smoke_kind) {
    u8 effect_id = PlayerControl_069(BH_EFFECT_TYPE_SMOKE_TRAIL);

    if (effect_id != BH_EFFECT_SLOT_NONE) {
        PlayerControlAndBhEffectSlot *dyn_effects = BhHandler_GetEffectTable(0);

        dyn_effects[effect_id].flags = (u8)(dyn_effects[effect_id].flags | BH_EFFECT_SLOT_FLAG_ACTIVE);
        PlayerControl_079(pos_x, pos_y, pos_z, effect_id, smoke_kind);
    }

    return effect_id;
}

/* Allocates a smoke trail effect and resets its slot flags to active-only (no midpoint interpolation). */
u8 PlayerControl_081(s16 pos_x, s16 pos_y, s16 pos_z, s32 smoke_kind) {
    u8 effect_id = PlayerControl_080(pos_x, pos_y, pos_z, (u8)smoke_kind);

    if (effect_id != BH_EFFECT_SLOT_NONE) {
        PlayerControlAndBhEffectSlot *dyn_effects = BhHandler_GetEffectTable(0);

        dyn_effects[effect_id].flags = BH_EFFECT_SLOT_FLAG_ACTIVE;
    }

    return effect_id;
}

/* Advances all smoke puffs in a dynamic smoke trail effect and retires faded puffs. */
void PlayerControl_082(u8 effect_id) {
    PlayerControlAndBhEffectSlot *dyn_effects = BhHandler_GetEffectTable(0);
    PlayerControlAndBhEffectSlot *effect = &dyn_effects[effect_id];
    PlayerControlAndBhEffectUnit *units = BhHandler_GetUnits();
    s16 cur_idx = effect->head_idx;

    if ((effect_id == BH_EFFECT_SLOT_NONE) || (effect->type_id == BH_EFFECT_TYPE_UNUSED)) {
        osSyncPrintf("** WARNING: tried to update a smoke trail effect that doesn't exist! **\n");
        return;
    }

    if ((cur_idx == BH_EFFECT_NODE_TAIL_SENTINEL) || (cur_idx == BH_EFFECT_LIST_EMPTY)) {
        PlayerControl_068(effect_id, 0);
        PlayerControl_067(effect_id);
        return;
    }

    while ((cur_idx != BH_EFFECT_NODE_TAIL_SENTINEL) && (effect->unit_count > 0U)) {
        PlayerControlAndBhEffectUnit *unit = &units[cur_idx];

        if (unit->color_a < BH_SMOKE_ALPHA_KILL_THRESHOLD) {
            s16 next_idx = unit->next_idx;

            PlayerControl_083(cur_idx, (s8)effect_id);
            cur_idx = next_idx;
        } else {
            if (unit->style == BH_SMOKE_KIND_FIRE) {
                unit->pos_y = (s16)((unit->pos_y - (Core_Routine_037() % BH_SMOKE_FIRE_Y_MOD)) - BH_SMOKE_FIRE_Y_STEP);
                unit->color_a = (u8)(unit->color_a - BH_SMOKE_FIRE_ALPHA_STEP);
                unit->scale_or_life =
                    (s16)((unit->scale_or_life - (Core_Routine_037() % BH_SMOKE_FIRE_SCALE_MOD)) -
                          BH_SMOKE_FIRE_SCALE_STEP);
            } else {
                unit->pos_y = (s16)(unit->pos_y + 1);
                unit->color_r = (u8)(unit->color_r - BH_SMOKE_GRAY_RGB_STEP);
                unit->color_g = (u8)(unit->color_g - BH_SMOKE_GRAY_RGB_STEP);
                unit->color_b = (u8)(unit->color_b - BH_SMOKE_GRAY_RGB_STEP);
                unit->color_a = (u8)(unit->color_a - BH_SMOKE_GRAY_ALPHA_STEP);
                unit->scale_or_life =
                    (s16)(unit->scale_or_life + (Core_Routine_037() % BH_SMOKE_GRAY_SCALE_MOD) +
                          BH_SMOKE_GRAY_SCALE_STEP);
            }
            cur_idx = unit->next_idx;
        }
    }
}

/* Removes a single smoke puff unit, or frees the whole smoke trail if it is the anchor unit. */
void PlayerControl_083(s16 unit_idx, s8 effect_id) {
    u8 eff_idx = (u8)effect_id;
    PlayerControlAndBhEffectSlot *dyn_effects;

    if (eff_idx >= BH_EFFECT_DYN_SLOT_COUNT) {
        osSyncPrintf("DYNAMIC EFFECTS : Tried to kill smoke puff unit which does not exist!\n");
        return;
    }

    dyn_effects = BhHandler_GetEffectTable(0);
    if (dyn_effects[eff_idx].type_id != BH_EFFECT_TYPE_SMOKE_TRAIL) {
        osSyncPrintf("DYNAMIC EFFECTS : Tried to kill smoke puff unit which does not exist!\n");
        return;
    }

    if (unit_idx == dyn_effects[eff_idx].anchor_unit_idx) {
        PlayerControl_068(eff_idx, 0);
        PlayerControl_067(eff_idx);
        return;
    }

    PlayerControl_076(unit_idx, eff_idx, 0);
}

/* Emits RDP texture state and back-to-front sorted billboard quads for a smoke trail effect. */
void PlayerControl_084(u8 effect_id) {
    PlayerControlAndBhEffectSlot *dyn_effects = BhHandler_GetEffectTable(0);
    PlayerControlAndBhEffectSlot *effect = &dyn_effects[effect_id];
    PlayerControlAndBhEffectUnit *units = BhHandler_GetUnits();
    u8 style = units[effect->head_idx].style;
    f32 cam_dot;
    s16 cur_idx;
    s16 i;

    gArenaWork_0359 = BH_SMOKE_TILE_DIM;
    gArenaWork_0360 = BH_SMOKE_TILE_DIM;
    BhHandler_EmitGfxCmd(BH_SMOKE_GFX_PIPE_SYNC, 0U);

    if ((style == BH_SMOKE_KIND_GRAY) || (style == BH_SMOKE_KIND_DARK)) {
        BhHandler_EmitGfxCmd(BH_SMOKE_GFX_SET_COMBINE_GRAY_0, BH_SMOKE_GFX_SET_COMBINE_GRAY_1);
        BhHandler_EmitGfxCmd(BH_SMOKE_GFX_SET_TIMG_IA8,
                             BhHandler_PtrToAddr(gRspSegment_0029) & BH_SMOKE_K0_PHYS_MASK);
        BhHandler_EmitSmokeTileSetup();
    } else if (style == BH_SMOKE_KIND_FIRE) {
        BhHandler_EmitGfxCmd(BH_SMOKE_GFX_SET_COMBINE_FIRE_0, BH_SMOKE_GFX_SET_COMBINE_FIRE_1);
        BhHandler_EmitGfxCmd(BH_SMOKE_GFX_SET_TIMG_IA8,
                             BhHandler_PtrToAddr(gRspSegment_0067) & BH_SMOKE_K0_PHYS_MASK);
        BhHandler_EmitSmokeTileSetup();
    }

    BhHandler_EmitGfxCmd(BH_SMOKE_GFX_PIPE_SYNC, 0U);

    if (effect->unit_count >= 2U) {
        PlayerControlAndBhEffectUnit *tail = &units[effect->tail_idx];
        PlayerControlAndBhEffectUnit *tail_prev = &units[tail->prev_idx];
        f32 delta[3];

        delta[0] = (f32)(tail->pos_x - tail_prev->pos_x);
        delta[1] = (f32)(tail->pos_y - tail_prev->pos_y);
        delta[2] = (f32)(tail->pos_z - tail_prev->pos_z);
        cam_dot = PlayerControl_060(&gArenaWork_0346, delta);
    } else {
        cam_dot = 1.0f;
    }

    cur_idx = (cam_dot < 0.0f) ? effect->head_idx : effect->tail_idx;

    for (i = 0; i < (s16)effect->unit_count; i++) {
        PlayerControlAndBhEffectUnit *unit = &units[cur_idx];
        s16 next_step_idx;

        BhHandler_DrawSmokePuff(unit, (f32)unit->pos_x, (f32)unit->pos_y, (f32)unit->pos_z);

        next_step_idx = (cam_dot < 0.0f) ? unit->next_idx : unit->prev_idx;
        if (((effect->flags & BH_EFFECT_SLOT_FLAG_MIDPOINT) != 0U) && (i < ((s16)effect->unit_count - 1))) {
            PlayerControlAndBhEffectUnit *adj = &units[next_step_idx];
            f32 mid_x = (f32)((f64)((f32)adj->pos_x + (f32)unit->pos_x) * BH_SMOKE_MIDPOINT_WEIGHT);
            f32 mid_y = (f32)((f64)((f32)adj->pos_y + (f32)unit->pos_y) * BH_SMOKE_MIDPOINT_WEIGHT);
            f32 mid_z = (f32)((f64)((f32)adj->pos_z + (f32)unit->pos_z) * BH_SMOKE_MIDPOINT_WEIGHT);

            BhHandler_DrawSmokePuff(adj, mid_x, mid_y, mid_z);
        }

        cur_idx = next_step_idx;
    }
}
