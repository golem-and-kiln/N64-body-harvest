/* Special effect slot and doubly-linked particle unit pool management, including sparks and implosion emitters. */
#include "game_api.h"
#include "cutscene/camera_paths_state.h"

STATIC_ASSERT(sizeof(CameraPathsStateBhCsEffectSlot) == 0x0C, "BhCsEffectSlot must be 0x0C bytes");
STATIC_ASSERT(sizeof(CameraPathsStateBhCsEffectUnit) == 0x16, "BhCsEffectUnit must be 0x16 bytes");

/* Returns the special effect slot array backed by gCsData_0259. */
static CameraPathsStateBhCsEffectSlot *Cs_GetEffects(void) {
    void *raw = &gCsData_0259;

    return raw;
}

/* Returns the special effect unit pool backed by gCsData_0270. */
static CameraPathsStateBhCsEffectUnit *Cs_GetUnits(void) {
    void *raw = &gCsData_0270;

    return raw;
}

/* Generates a randomly signed directional jitter offset added to a base axis value. */
static f32 Cs_JitterAxis(f32 base_val, u8 spread) {
    f32 delta = (f32)((f64)(f32)(Core_Routine_037() % (s32)spread) / BH_CS_SPREAD_SCALE);

    if ((Core_Routine_037() % BH_CS_SIGN_MODULUS) < BH_CS_SIGN_THRESHOLD) {
        delta = 0.0f - delta;
    }
    return delta + base_val;
}

/* Generates a symmetric random integer offset in [-radius, radius - 1]. */
static s16 Cs_RandomSignedOffset(s16 radius) {
    return (s16)((Core_Routine_037() % (s32)(radius * 2)) - radius);
}

/* Clamps requested spark counts to [1, 50] and warns on zero-spark requests. */
static u8 Cs_ClampSparkCount(u8 count) {
    if ((s32)count >= BH_CS_SPARK_COUNT_CAP) {
        return BH_CS_MAX_SPARK_COUNT;
    }
    if (count == 0U) {
        osSyncPrintf("SPECIAL FX WARNING : Call to create particle system with no sparks : 1 created\n");
        return 1U;
    }
    return count;
}

/* Allocates a sparks effect slot and its primary emitter unit, freeing the slot on failure. */
static CameraPathsStateBhCsEffectUnit *Cs_AllocSparksEmitter(u8 *out_effect_idx) {
    CameraPathsStateBhCsEffectSlot *effects = Cs_GetEffects();
    CameraPathsStateBhCsEffectUnit *units = Cs_GetUnits();
    u8 effect_idx = Cs_Task_155(BH_CS_EFFECT_SPARKS);
    s16 emitter_idx;

    if (effect_idx == BH_CS_EFFECT_ALLOC_FAIL) {
        return NULL;
    }

    emitter_idx = Cs_Task_157(effect_idx);
    if (emitter_idx == BH_CS_UNIT_ALLOC_FAIL) {
        osSyncPrintf("EFFECTS WARNING : Failed to create sparks system - cannot allocate any units\n");
        Cs_Task_156(effect_idx);
        return NULL;
    }

    effects[effect_idx].emitter_unit = emitter_idx;
    *out_effect_idx = effect_idx;
    return &units[emitter_idx];
}

u8 Cs_Task_155(u8 effect_type) {
    CameraPathsStateBhCsEffectSlot *effects = Cs_GetEffects();
    u8 slot_idx;
    u8 scan_idx;

    if ((s32)gCsData_0268 >= BH_CS_MAX_EFFECTS) {
        osSyncPrintf("WARNING : Out of space to create a new special effect of type %d.\n", (s32)effect_type);
        return BH_CS_EFFECT_ALLOC_FAIL;
    }

    slot_idx = gCsData_0269;
    gCsData_0268 = (u8)(gCsData_0268 + 1U);
    gCsData_0269 = BH_CS_MAX_EFFECTS;

    effects[slot_idx].unit_count = 0U;
    effects[slot_idx].head_unit = BH_CS_UNIT_LIST_EMPTY;
    effects[slot_idx].tail_unit = BH_CS_UNIT_LIST_EMPTY;
    effects[slot_idx].type = effect_type;

    for (scan_idx = slot_idx; (s32)scan_idx < BH_CS_MAX_EFFECTS; scan_idx = (u8)(scan_idx + 1U)) {
        if (effects[scan_idx].type == BH_CS_EFFECT_FREE) {
            gCsData_0269 = scan_idx;
            break;
        }
    }

    return slot_idx;
}

void Cs_Task_156(u8 effect_idx) {
    CameraPathsStateBhCsEffectSlot *effects = Cs_GetEffects();

    if (effects[effect_idx].type == BH_CS_EFFECT_FREE) {
        osSyncPrintf("EFFECTS WARNING : Call to free up an effect which does not exist\n");
        return;
    }

    effects[effect_idx].type = BH_CS_EFFECT_FREE;
    gCsData_0268 = (u8)(gCsData_0268 - 1U);
    if ((s32)effect_idx < (s32)gCsData_0269) {
        gCsData_0269 = effect_idx;
    }
}

s16 Cs_Task_157(u8 effect_idx) {
    CameraPathsStateBhCsEffectSlot *effects = Cs_GetEffects();
    CameraPathsStateBhCsEffectUnit *units = Cs_GetUnits();
    CameraPathsStateBhCsEffectSlot *effect;
    CameraPathsStateBhCsEffectUnit *unit;
    s16 unit_idx;
    s16 scan_idx;

    if (gCsData_0275 >= BH_CS_MAX_UNITS) {
        osSyncPrintf("WARNING - New special effect unit cannot be allocated - out of space.\n");
        return BH_CS_UNIT_ALLOC_FAIL;
    }

    unit_idx = gCsData_0276;
    effect = &effects[effect_idx];
    unit = &units[unit_idx];

    unit->active = 1U;
    unit->param_02 = 1;
    unit->next_unit = BH_CS_UNIT_LIST_END;
    if (effect->unit_count == 0U) {
        effect->head_unit = unit_idx;
        unit->prev_unit = BH_CS_UNIT_LIST_START;
    } else {
        s16 prev_tail = effect->tail_unit;

        unit->prev_unit = prev_tail;
        units[prev_tail].next_unit = unit_idx;
    }

    effect->tail_unit = unit_idx;
    effect->unit_count = (u8)(effect->unit_count + 1U);
    gCsData_0275 = (s16)(gCsData_0275 + 1);
    gCsData_0276 = BH_CS_MAX_UNITS;

    for (scan_idx = unit_idx; scan_idx < BH_CS_MAX_UNITS; scan_idx++) {
        if (units[scan_idx].active == 0U) {
            gCsData_0276 = scan_idx;
            break;
        }
    }

    return unit_idx;
}

s16 Cs_Task_158(s32 effect_idx) {
    u8 idx = (u8)effect_idx;
    s16 first_unit;
    s16 second_unit;

    first_unit = Cs_Task_157(idx);
    if (first_unit == BH_CS_UNIT_ALLOC_FAIL) {
        return BH_CS_UNIT_ALLOC_FAIL;
    }

    second_unit = Cs_Task_157(idx);
    if (second_unit == BH_CS_UNIT_ALLOC_FAIL) {
        Cs_Task_160(first_unit, idx);
        return BH_CS_UNIT_ALLOC_FAIL;
    }

    if (Cs_Task_157(idx) == BH_CS_UNIT_ALLOC_FAIL) {
        Cs_Task_160(first_unit, idx);
        Cs_Task_160(second_unit, idx);
        return BH_CS_UNIT_ALLOC_FAIL;
    }

    return first_unit;
}

s16 Cs_Task_159(u8 effect_idx) {
    s16 first_unit = Cs_Task_157(effect_idx);

    if (first_unit == BH_CS_UNIT_ALLOC_FAIL) {
        return BH_CS_UNIT_ALLOC_FAIL;
    }

    if (Cs_Task_157(effect_idx) == BH_CS_UNIT_ALLOC_FAIL) {
        Cs_Task_160(first_unit, effect_idx);
        return BH_CS_UNIT_ALLOC_FAIL;
    }

    return first_unit;
}

void Cs_Task_160(s16 unit_idx, u8 effect_idx) {
    CameraPathsStateBhCsEffectSlot *effects = Cs_GetEffects();
    CameraPathsStateBhCsEffectUnit *units = Cs_GetUnits();
    CameraPathsStateBhCsEffectUnit *unit = &units[unit_idx];
    CameraPathsStateBhCsEffectSlot *effect = &effects[effect_idx];
    u8 unit_count;
    s16 prev_idx;
    s16 next_idx;

    if (unit->active == 0U) {
        osSyncPrintf("UNIT POOL CRITICAL ERROR - Call to free unused unit %d from effect %d\n",
                     (s32)unit_idx, (s32)effect_idx);
        return;
    }

    unit_count = effect->unit_count;
    switch (unit_count) {
    case BH_CS_UNIT_COUNT_ZERO:
        osSyncPrintf("ERROR : Tried to kill unit from effect which has no units.\n");
        effect->head_unit = BH_CS_UNIT_LIST_EMPTY;
        effect->tail_unit = BH_CS_UNIT_LIST_EMPTY;
        return;

    case BH_CS_UNIT_COUNT_ONE:
        effect->head_unit = BH_CS_UNIT_LIST_EMPTY;
        effect->tail_unit = BH_CS_UNIT_LIST_EMPTY;
        unit_count = effect->unit_count;
        break;

    case BH_CS_UNIT_COUNT_TWO:
        prev_idx = unit->prev_unit;
        if (prev_idx == BH_CS_UNIT_LIST_START) {
            effect->head_unit = unit->next_unit;
            units[effect->head_unit].prev_unit = BH_CS_UNIT_LIST_START;
            units[effect->head_unit].next_unit = BH_CS_UNIT_LIST_END;
        } else if (unit->next_unit == BH_CS_UNIT_LIST_END) {
            effect->tail_unit = prev_idx;
            units[effect->head_unit].prev_unit = BH_CS_UNIT_LIST_START;
            units[effect->head_unit].next_unit = BH_CS_UNIT_LIST_END;
        } else {
            osSyncPrintf("ERROR : Unit list inconsistency occurred with 2 units left.\n");
        }
        unit_count = effect->unit_count;
        break;

    default:
        prev_idx = unit->prev_unit;
        if (prev_idx == BH_CS_UNIT_LIST_START) {
            next_idx = unit->next_unit;
            effect->head_unit = next_idx;
            units[next_idx].prev_unit = BH_CS_UNIT_LIST_START;
            unit_count = effect->unit_count;
        } else {
            next_idx = unit->next_unit;
            if (next_idx == BH_CS_UNIT_LIST_END) {
                effect->tail_unit = prev_idx;
                units[prev_idx].next_unit = BH_CS_UNIT_LIST_END;
                unit_count = effect->unit_count;
            } else {
                units[next_idx].prev_unit = prev_idx;
                units[unit->prev_unit].next_unit = unit->next_unit;
            }
        }
        break;
    }

    unit->active = 0U;
    effect->unit_count = (u8)(unit_count - 1U);
    gCsData_0275 = (s16)(gCsData_0275 - 1);
    if (unit_idx < gCsData_0276) {
        gCsData_0276 = unit_idx;
    }
}

void Cs_Task_161(s16 unit_idx, s8 effect_idx) {
    CameraPathsStateBhCsEffectSlot *effects = Cs_GetEffects();
    CameraPathsStateBhCsEffectUnit *units = Cs_GetUnits();
    u8 idx = (u8)effect_idx;

    if ((unit_idx >= 0) && (unit_idx < BH_CS_MAX_UNITS) && ((s32)idx < BH_CS_MAX_EFFECTS)) {
        u8 effect_type = effects[idx].type;

        if ((effect_type == BH_CS_EFFECT_TRIPLE_A) || (effect_type == BH_CS_EFFECT_TRIPLE_B)) {
            s16 second_unit = units[unit_idx].next_unit;
            s16 third_unit;

            Cs_Task_160(unit_idx, idx);
            third_unit = units[second_unit].next_unit;
            Cs_Task_160(second_unit, idx);
            Cs_Task_160(third_unit, idx);
            return;
        }
    }

    osSyncPrintf("EFFECTS WARNING : Call to free up invalid triple effect unit.\n");
}

void Cs_Task_162(s16 unit_idx, s8 effect_idx) {
    CameraPathsStateBhCsEffectUnit *units = Cs_GetUnits();
    u8 idx = (u8)effect_idx;

    if ((unit_idx >= 0) && (unit_idx < BH_CS_MAX_UNITS) && ((s32)idx < BH_CS_MAX_EFFECTS)) {
        s16 second_unit = units[unit_idx].next_unit;

        Cs_Task_160(unit_idx, idx);
        Cs_Task_160(second_unit, idx);
        return;
    }

    osSyncPrintf("EFFECTS WARNING : Call to free up invalid double effect unit.\n");
}

void Cs_Task_163(u8 effect_idx) {
    CameraPathsStateBhCsEffectSlot *effects = Cs_GetEffects();
    CameraPathsStateBhCsEffectSlot *effect = &effects[effect_idx];

    while ((s32)effect->unit_count > 0) {
        Cs_Task_160(effect->head_unit, effect_idx);
    }
}

void Cs_Task_164(s32 effect_idx, f32 *dir_vec, u8 speed, u8 spread) {
    CameraPathsStateBhCsEffectSlot *effects = Cs_GetEffects();
    CameraPathsStateBhCsEffectUnit *units = Cs_GetUnits();
    u8 idx = (u8)effect_idx;
    CameraPathsStateBhCsEffectUnit *emitter = &units[effects[idx].head_unit];
    s16 unit_idx = Cs_Task_157(idx);
    CameraPathsStateBhCsEffectUnit *unit;

    if (unit_idx == BH_CS_UNIT_ALLOC_FAIL) {
        return;
    }

    unit = &units[unit_idx];
    if (emitter->mode == BH_CS_SPARK_MODE_BURST) {
        f32 jitter[3];
        f32 vel_scale;

        unit->pos_x = emitter->pos_x;
        unit->pos_y = emitter->pos_y;
        unit->pos_z = emitter->pos_z;

        jitter[0] = Cs_JitterAxis(dir_vec[0], spread);
        jitter[1] = Cs_JitterAxis(dir_vec[1], spread);
        jitter[2] = Cs_JitterAxis(dir_vec[2], spread);
        Cs_Task_150(jitter, jitter);

        vel_scale = (f32)((s32)speed / BH_CS_SPEED_DIVISOR);
        unit->vel_x = (s8)(s32)(vel_scale * jitter[0]);
        unit->vel_y = (s8)(s32)(vel_scale * jitter[1]);
        unit->life = BH_CS_BURST_UNIT_LIFE;
        unit->mode = BH_CS_SPARK_MODE_PARTICLE;
        unit->vel_z = (s8)(s32)(vel_scale * jitter[2]);
    } else {
        s16 off_x = Cs_RandomSignedOffset(emitter->radius);
        s16 off_y = Cs_RandomSignedOffset(emitter->radius);
        s16 off_z = Cs_RandomSignedOffset(emitter->radius);

        unit->pos_x = (s16)(emitter->pos_x + off_x);
        unit->pos_y = (s16)(emitter->pos_y + off_y);
        unit->pos_z = (s16)(emitter->pos_z + off_z);
        unit->vel_x = (s8)(-(off_x / (s32)emitter->life));
        unit->vel_y = (s8)(-(off_y / (s32)emitter->life));
        unit->vel_z = (s8)(-(off_z / (s32)emitter->life));
        unit->life = BH_CS_IMPLODE_UNIT_LIFE;
        unit->mode = BH_CS_SPARK_MODE_PARTICLE;
    }
}

void Cs_Task_165(s16 pos_x, s16 pos_y, s16 pos_z, s8 dir_x, s8 dir_y, s8 dir_z,
                 u8 speed, u8 spread, u8 count, u8 param_02, u8 color_r, u8 color_g, u8 color_b) {
    u8 effect_idx;
    CameraPathsStateBhCsEffectUnit *emitter = Cs_AllocSparksEmitter(&effect_idx);
    f32 dir_vec[3];
    u8 spark_count;
    u8 i;

    if (emitter == NULL) {
        return;
    }

    emitter->pos_x = (s16)(pos_x * BH_CS_POS_SCALE);
    emitter->pos_y = (s16)(pos_y * BH_CS_POS_SCALE);
    emitter->pos_z = (s16)(pos_z * BH_CS_POS_SCALE);
    emitter->mode = BH_CS_SPARK_MODE_BURST;
    emitter->param_02 = (s16)param_02;
    emitter->vel_x = (s8)color_r;
    emitter->vel_y = (s8)color_g;
    emitter->vel_z = (s8)color_b;

    dir_vec[0] = (f32)dir_x;
    dir_vec[1] = (f32)dir_y;
    dir_vec[2] = (f32)dir_z;
    Cs_Task_150(dir_vec, dir_vec);

    spark_count = Cs_ClampSparkCount(count);
    for (i = 0U; (s32)i < (s32)spark_count; i = (u8)(i + 1U)) {
        Cs_Task_164((s32)effect_idx, dir_vec, speed, spread);
    }
}

void Cs_Task_166(s16 pos_x, s16 pos_y, s16 pos_z, s16 radius, u8 duration, u8 count, u8 param_02) {
    u8 effect_idx;
    CameraPathsStateBhCsEffectUnit *emitter = Cs_AllocSparksEmitter(&effect_idx);
    u8 spark_count;
    u8 i;

    if (emitter == NULL) {
        return;
    }

    emitter->pos_x = (s16)(pos_x * BH_CS_POS_SCALE);
    emitter->pos_y = (s16)(pos_y * BH_CS_POS_SCALE);
    emitter->pos_z = (s16)(pos_z * BH_CS_POS_SCALE);
    emitter->vel_x = (s8)BH_CS_COLOR_WHITE_COMP;
    emitter->vel_y = (s8)BH_CS_COLOR_WHITE_COMP;
    emitter->vel_z = (s8)BH_CS_COLOR_WHITE_COMP;
    emitter->mode = BH_CS_SPARK_MODE_IMPLODE;
    emitter->param_02 = (s16)param_02;
    emitter->radius = radius;
    emitter->life = duration;

    spark_count = Cs_ClampSparkCount(count);
    for (i = 0U; (s32)i < (s32)spark_count; i = (u8)(i + 1U)) {
        Cs_Task_164((s32)effect_idx, NULL, 0U, 0U);
    }
}
