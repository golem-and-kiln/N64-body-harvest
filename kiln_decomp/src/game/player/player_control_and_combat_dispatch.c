/* Vector math helpers, camera billboard basis setup, and dynamic/permanent effect slot and unit pool allocators. */
#include "game_api.h"
#include "player/player_control_and_combat_dispatch.h"

STATIC_ASSERT(sizeof(BhEffectSlot) == 0x0C, "BhEffectSlot must be 12 bytes");
STATIC_ASSERT(sizeof(BhEffectUnit) == 0x1C, "BhEffectUnit must be 28 bytes");

static void *BhPlayerDispatch_AddrToPtr(u32 addr) {
    BhPlayerDispatchAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

static BhEffectSlot *BhPlayerDispatch_GetEffectPool(s32 is_permanent) {
    void *raw;

    if (is_permanent != 0) {
        raw = &gArenaWork_0370;
    } else {
        raw = &gArenaWork_0364;
    }
    return raw;
}

static BhEffectUnit *BhPlayerDispatch_GetUnitPool(void) {
    void *raw = &gArenaWork_0024;

    return raw;
}

/* Subtracts two 3D float vectors (out_diff = vec_a - vec_b). */
void PlayerControl_061(f32 *vec_a, f32 *vec_b, f32 *out_diff) {
    out_diff[0] = vec_a[0] - vec_b[0];
    out_diff[1] = vec_a[1] - vec_b[1];
    out_diff[2] = vec_a[2] - vec_b[2];
}

/* Adds two 3D float vectors (out_sum = vec_a + vec_b). */
void PlayerControl_062(f32 *vec_a, f32 *vec_b, f32 *out_sum) {
    out_sum[0] = vec_a[0] + vec_b[0];
    out_sum[1] = vec_a[1] + vec_b[1];
    out_sum[2] = vec_a[2] + vec_b[2];
}

/* Scales a 3D float vector by a scalar factor (out_scaled = vec_in * scale). */
void PlayerControl_063(f32 scale, f32 *vec_in, f32 *out_scaled) {
    out_scaled[0] = vec_in[0] * scale;
    out_scaled[1] = vec_in[1] * scale;
    out_scaled[2] = vec_in[2] * scale;
}

/* Computes billboard corner basis vectors and their normalized normal from the current look-at matrix. */
void PlayerControl_064(void) {
    f32 lookat_mtx[4][4];
    f32 rot_3x3[3][3];
    f32 corner[3];
    s16 row;
    s16 col;

    guMtxL2F(lookat_mtx, BhPlayerDispatch_AddrToPtr((u32)gBhState_0263 + BH_PC_DISPATCH_LOOKAT_MTX_OFFSET));
    for (row = 0; row < 3; row++) {
        for (col = 0; col < 3; col++) {
            rot_3x3[row][col] = lookat_mtx[col][row];
        }
    }

    corner[0] = -BH_PC_BILLBOARD_HALF_EXTENT;
    corner[1] = BH_PC_BILLBOARD_HALF_EXTENT;
    corner[2] = 0.0f;
    PlayerControl_054(rot_3x3, corner, &gArenaWork_0344);

    corner[0] = -corner[0];
    PlayerControl_054(rot_3x3, corner, &gArenaWork_0345);
    PlayerControl_055(&gArenaWork_0344, &gArenaWork_0345, &gArenaWork_0346);
    PlayerControl_059(&gArenaWork_0346, &gArenaWork_0346);
}

/* Stores the reference world position used for effect/particle distance calculations. */
void PlayerControl_065(f32 x, f32 y, f32 z) {
    void *pos_raw = &gArenaWork_0353;
    Vec3f *pos = pos_raw;

    pos->x = x;
    pos->y = y;
    pos->z = z;
}

/* Initializes a dynamic effect slot at slot_idx and advances the next-free slot cursor. */
void PlayerControl_066(u8 slot_idx, u8 effect_type, s32 flags_mode) {
    BhEffectSlot *effects = BhPlayerDispatch_GetEffectPool(0);
    BhEffectSlot *slot;
    s32 scan_idx;

    if ((s32)slot_idx >= BH_FX_SLOT_CAP) {
        /* Retail debug log stub (stripped printf in ROM). */
        osSyncPrintf("ERROR: tried to create a new effect at %d\n", (s32)slot_idx);
        return;
    }

    slot = &effects[slot_idx];
    slot->flags = (flags_mode != 0) ? BH_FX_FLAG_08 : 0U;
    slot->effect_type = effect_type;
    slot->unit_count = 0U;
    slot->head_unit = BH_FX_UNIT_NONE;
    slot->tail_unit = BH_FX_UNIT_NONE;
    slot->anchor_unit = BH_FX_UNIT_NONE;

    gArenaWork_0397 = (u8)(gArenaWork_0397 + 1U);
    gArenaWork_0399 = BH_FX_SLOT_CAP;

    for (scan_idx = (s32)slot_idx; scan_idx < BH_FX_SLOT_CAP; scan_idx++) {
        if (effects[scan_idx].effect_type == BH_FX_TYPE_FREE) {
            gArenaWork_0399 = (s8)scan_idx;
            break;
        }
    }
}

/* Marks a dynamic effect slot free and lowers the next-free cursor if appropriate. */
void PlayerControl_067(u8 slot_idx) {
    BhEffectSlot *effects = BhPlayerDispatch_GetEffectPool(0);
    BhEffectSlot *slot = &effects[slot_idx];

    if (slot->effect_type == BH_FX_TYPE_FREE) {
        /* Retail debug log stub (stripped printf in ROM). */
        osSyncPrintf("EFFECTS WARNING : Call to free up an effect which does not exist\n");
        return;
    }

    slot->effect_type = BH_FX_TYPE_FREE;
    slot->flags = 0U;
    gArenaWork_0397 = (u8)(gArenaWork_0397 - 1U);

    if ((s32)slot_idx < (s32)(u8)gArenaWork_0399) {
        gArenaWork_0399 = (s8)slot_idx;
    }
}

/* Frees every unit currently linked to an effect slot in either the dynamic or permanent pool. */
void PlayerControl_068(u8 slot_idx, s32 is_permanent) {
    BhEffectSlot *effects = BhPlayerDispatch_GetEffectPool(is_permanent);
    BhEffectSlot *slot = &effects[slot_idx];

    if (slot->effect_type == BH_FX_TYPE_FREE) {
        /* Retail debug log stub (stripped printf in ROM). */
        osSyncPrintf("ERROR : freeing all effect units for unused effect\n");
        return;
    }

    while (slot->unit_count > 0U) {
        PlayerControl_076(slot->head_unit, slot_idx, is_permanent);
    }
}

/* Allocates a dynamic effect slot for effect_type (< 10) or returns BH_FX_INVALID_ID on failure. */
u8 PlayerControl_069(u8 effect_type) {
    u8 slot_idx;

    if ((gBhState_0068 == BH_FX_PAUSE_STATE_2) || (gBhState_0068 == BH_FX_PAUSE_STATE_9)) {
        /* Retail debug log stub (stripped printf in ROM). */
        osSyncPrintf("Do not allocate because in pause\n");
    }

    if (effect_type >= BH_FX_PERMANENT_TYPE_MIN) {
        /* Retail debug log stub (stripped printf in ROM). */
        osSyncPrintf("ERROR: tried to allocate a permanent effect\n");
        return BH_FX_INVALID_ID;
    }

    if ((s32)gArenaWork_0397 >= BH_FX_SLOT_CAP) {
        /* Retail debug log stub (stripped printf in ROM). */
        osSyncPrintf("WARNING : Out of space to create a new dynamic effect of type %d.\n", (s32)effect_type);
        return BH_FX_INVALID_ID;
    }

    slot_idx = (u8)gArenaWork_0399;
    PlayerControl_066(slot_idx, effect_type, 0);
    return slot_idx;
}

/* Allocates a dynamic effect slot for the given effect type without returning the slot index. */
void PlayerControl_070(s32 effect_type) {
    (void)PlayerControl_069((u8)(effect_type & 0xFF));
}

/* Initializes unit_idx, appends it to the effect's doubly-linked unit list, and updates pool load state. */
void PlayerControl_071(u8 effect_idx, s32 is_permanent, s16 unit_idx, s32 has_aux_flag) {
    BhEffectUnit *units = BhPlayerDispatch_GetUnitPool();
    BhEffectSlot *effects = BhPlayerDispatch_GetEffectPool(is_permanent);
    BhEffectUnit *unit;
    BhEffectSlot *effect;
    s16 scan_idx;

    if ((unit_idx < 0) || (unit_idx >= BH_FX_UNIT_CAP)) {
        /* Retail debug log stub (stripped printf in ROM). */
        osSyncPrintf(
            "ERROR: tried to create a unit at %d (firstEmpty = %d, used=%d)\n",
            (s32)unit_idx,
            (s32)gArenaWork_0401,
            (s32)gArenaWork_0400);
        return;
    }

    unit = &units[unit_idx];
    unit->flags = (has_aux_flag != 0) ? (BH_FX_UNIT_FLAG_ACTIVE | BH_FX_UNIT_FLAG_AUX) : BH_FX_UNIT_FLAG_ACTIVE;
    unit->effect_idx = effect_idx;
    unit->timer = 1;
    unit->next_unit = BH_FX_UNIT_TAIL;

    effect = &effects[effect_idx];
    if (effect->unit_count == 0U) {
        effect->head_unit = unit_idx;
        unit->prev_unit = BH_FX_UNIT_HEAD;
    } else {
        unit->prev_unit = effect->tail_unit;
        units[effect->tail_unit].next_unit = unit_idx;
    }

    effect->tail_unit = unit_idx;
    effect->unit_count = (u8)(effect->unit_count + 1U);

    gArenaWork_0400 = (s16)(gArenaWork_0400 + 1);
    gArenaWork_0401 = BH_FX_UNIT_CAP;
    for (scan_idx = (s16)(unit_idx + 1); scan_idx < BH_FX_UNIT_CAP; scan_idx++) {
        if ((units[scan_idx].flags & BH_FX_UNIT_FLAG_ACTIVE) == 0U) {
            gArenaWork_0401 = scan_idx;
            break;
        }
    }

    if (gArenaWork_0400 < BH_FX_LOAD_MED_THRESHOLD) {
        gArenaWork_0410 = BH_FX_LOAD_LOW;
    } else if (gArenaWork_0400 < BH_FX_LOAD_HIGH_THRESHOLD) {
        gArenaWork_0410 = BH_FX_LOAD_MEDIUM;
    } else {
        gArenaWork_0410 = BH_FX_LOAD_HIGH;
    }
}

/* Allocates the next free effect unit for effect_idx or returns -3 when the unit pool is full. */
s16 PlayerControl_072(u8 effect_idx, s32 is_permanent) {
    BhEffectUnit *units = BhPlayerDispatch_GetUnitPool();
    BhEffectSlot *effects = BhPlayerDispatch_GetEffectPool(is_permanent);
    s16 unit_idx;

    if ((gBhState_0068 == BH_FX_PAUSE_STATE_2) || (gBhState_0068 == BH_FX_PAUSE_STATE_9)) {
        /* Retail debug log stub (stripped printf in ROM). */
        osSyncPrintf("Do not allocate because in pause\n");
    }

    if (gArenaWork_0400 >= BH_FX_UNIT_CAP) {
        if (is_permanent != 0) {
            /* Retail debug log stub (stripped printf in ROM). */
            osSyncPrintf(
                "WARNING - New permanent effect unit (type %d) cannot be allocated - out of space.\n",
                (s32)effects[effect_idx].effect_type);
        } else {
            /* Retail debug log stub (stripped printf in ROM). */
            osSyncPrintf(
                "WARNING - New dynamic effect unit (type %d) cannot be allocated - out of space.\n",
                (s32)effects[effect_idx].effect_type);
        }
        return BH_FX_UNIT_OUT_OF_SPACE;
    }

    unit_idx = gArenaWork_0401;
    if ((units[unit_idx].flags & BH_FX_UNIT_FLAG_ACTIVE) != 0U) {
        /* Retail debug log stub (stripped printf in ROM). */
        osSyncPrintf("*** Tried to allocate a unit that is already being used!! ***\n");
    }

    PlayerControl_071(effect_idx, is_permanent, unit_idx, 0);
    return unit_idx;
}
