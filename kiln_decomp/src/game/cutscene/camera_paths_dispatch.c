/* Special effects update dispatchers (fire, smoke, spurt, and ambient particle lists) and effect cleanup helpers. */
#include "game_api.h"
#include "cutscene/camera_paths_dispatch.h"

STATIC_ASSERT(sizeof(BhCsEffectSlot) == 0x0C, "BhCsEffectSlot must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhCsEffectUnit) == 0x16, "BhCsEffectUnit must be 0x16 bytes");
STATIC_ASSERT(sizeof(BhCsFireCtrlUnit) == 0x16, "BhCsFireCtrlUnit must be 0x16 bytes");
STATIC_ASSERT(sizeof(BhCsFlameUnit) == 0x16, "BhCsFlameUnit must be 0x16 bytes");
STATIC_ASSERT(sizeof(BhCsOscUnit) == 0x16, "BhCsOscUnit must be 0x16 bytes");
STATIC_ASSERT(sizeof(BhCsJitterUnit) == 0x16, "BhCsJitterUnit must be 0x16 bytes");
STATIC_ASSERT(sizeof(BhCsSpurtCtrlUnit) == 0x16, "BhCsSpurtCtrlUnit must be 0x16 bytes");
STATIC_ASSERT(sizeof(BhCsSpurtDropUnit) == 0x16, "BhCsSpurtDropUnit must be 0x16 bytes");
STATIC_ASSERT(sizeof(BhCsLinkedUnit) == 0x16, "BhCsLinkedUnit must be 0x16 bytes");

/* Computes a signed random jitter offset in [-size/8, size/4 - size/8 - 1]. */
static s8 Cs_RandomQuarterJitter(s16 size) {
    return (s8)((Core_Routine_037() % (size / 4)) - (size / 8));
}

void Cs_Task_179(s16 pos_x, s16 pos_y, s16 pos_z) {
    s16 unit_idx = Cs_Task_178(
        BH_CS_FX_DUST_SIZE,
        BH_CS_FX_DUST_SPREAD,
        (u8)((Core_Routine_037() % 5) + 5),
        pos_x,
        pos_y,
        pos_z
    );

    if (unit_idx != BH_CS_FX_UNIT_INVALID) {
        void *units_raw = &gCsData_0270;
        BhCsEffectUnit *units = units_raw;

        units[unit_idx].follow_offset = 1U;
    }
}

void Cs_Task_180(u8 slot_id) {
    void *slots_raw = &gCsData_0259;
    BhCsEffectSlot *slots = slots_raw;
    void *units_raw = &gCsData_0270;
    BhCsEffectUnit *units = units_raw;
    BhCsEffectSlot *slot = &slots[slot_id];
    s16 unit_idx = slot->head_unit;

    while ((unit_idx != BH_CS_FX_UNIT_END) && (unit_idx != BH_CS_FX_UNIT_EMPTY)) {
        BhCsEffectUnit *unit = &units[unit_idx];

        if (unit->alpha < BH_CS_FX_MIN_ALPHA_ALIVE) {
            s16 next_idx;

            if ((slot->linked_slot == BH_CS_FX_STOP_SIGNAL) && (slot->unit_count == 1U)) {
                Cs_Task_163(slot_id);
                Cs_Task_156(slot_id);
                return;
            }
            next_idx = unit->next_unit;
            Cs_Task_160(unit_idx, slot_id);
            unit_idx = next_idx;
        } else {
            if (unit->phase_12 == BH_CS_FX_SMOKE_FADE_IN) {
                if (unit->alpha >= BH_CS_FX_SMOKE_PEAK_ALPHA) {
                    unit->phase_12 = BH_CS_FX_SMOKE_FADE_OUT;
                } else {
                    unit->alpha = (u8)(unit->alpha + BH_CS_FX_SMOKE_ALPHA_IN);
                }
            } else {
                unit->alpha = (u8)(unit->alpha - BH_CS_FX_SMOKE_ALPHA_OUT);
            }
            unit->pos_y = (s16)(unit->pos_y + (Core_Routine_037() % 2) + 2);
            unit->size = (s16)(unit->size + (Core_Routine_037() % 2) + 2);
            unit->color_r = (u8)(unit->color_r - BH_CS_FX_SMOKE_COLOR_DEC);
            unit->color_g = (u8)(unit->color_g - BH_CS_FX_SMOKE_COLOR_DEC);
            unit->color_b = (u8)(unit->color_b - BH_CS_FX_SMOKE_COLOR_DEC);
            unit_idx = unit->next_unit;
        }
    }
}

void Cs_Task_181(u8 slot_id) {
    void *slots_raw = &gCsData_0259;
    BhCsEffectSlot *slots = slots_raw;
    void *units_raw = &gCsData_0270;
    BhCsEffectUnit *units = units_raw;
    BhCsFireCtrlUnit *fire_ctrls = units_raw;
    BhCsFlameUnit *flames = units_raw;
    BhCsEffectSlot *slot = &slots[slot_id];
    BhCsEffectUnit *anchor = &units[slot->head_unit];
    BhCsFireCtrlUnit *ctrl = &fire_ctrls[anchor->next_unit];
    s16 unit_idx;

    ctrl->anim_frame = (u8)(ctrl->anim_frame + 1U);
    if (ctrl->anim_frame == BH_CS_FX_FIRE_ANIM_PERIOD) {
        ctrl->anim_frame = 0U;
    }

    if ((Core_Routine_037() % 6) == 1) {
        ctrl->jitter_0D = Cs_RandomQuarterJitter(anchor->size);
    }
    if ((Core_Routine_037() % 6) == 1) {
        ctrl->jitter_0F = Cs_RandomQuarterJitter(anchor->size);
    }
    if ((Core_Routine_037() % 6) == 1) {
        ctrl->jitter_0E = Cs_RandomQuarterJitter(anchor->size);
    }
    if ((Core_Routine_037() % 6) == 1) {
        ctrl->jitter_10 = Cs_RandomQuarterJitter(anchor->size);
    }

    if ((Core_Routine_037() % 4) == 1) {
        s16 smoke_slot = slot->linked_slot;

        if (slots[smoke_slot].unit_count < BH_CS_FX_FIRE_MAX_SMOKE) {
            Cs_Task_169(slot_id, (u8)smoke_slot);
        }
    }
    if (((Core_Routine_037() % 2) == 1) && (slot->unit_count < BH_CS_FX_FIRE_MAX_EMBERS)) {
        Cs_Task_168(slot_id);
    }

    if (ctrl->timer != BH_CS_FX_FIRE_INF_TIMER) {
        if (ctrl->timer > 0U) {
            ctrl->timer = (u16)(ctrl->timer - 1U);
            if (anchor->size < ctrl->target_size) {
                anchor->size = (s16)(anchor->size + 2);
                anchor->pos_y = (s16)(anchor->pos_y + 1);
            }
        } else if (anchor->size >= BH_CS_FX_FIRE_MIN_SIZE) {
            anchor->size = (s16)(anchor->size - 2);
            anchor->pos_y = (s16)(anchor->pos_y - 1);
        } else {
            s16 smoke_slot = slot->linked_slot;

            if (smoke_slot != BH_CS_FX_SLOT_NONE) {
                slots[smoke_slot].linked_slot = BH_CS_FX_STOP_SIGNAL;
            }
            Cs_Task_163(slot_id);
            Cs_Task_156(slot_id);
            return;
        }
    }

    unit_idx = ctrl->next_unit;
    while ((unit_idx != BH_CS_FX_UNIT_END) && (unit_idx != BH_CS_FX_UNIT_EMPTY)) {
        BhCsFlameUnit *flame = &flames[unit_idx];

        if (flame->alpha < BH_CS_FX_MIN_ALPHA_ALIVE) {
            s16 next_idx = flame->next_unit;

            Cs_Task_160(unit_idx, slot_id);
            unit_idx = next_idx;
        } else {
            flame->quad_dx0 = (s8)((Core_Routine_037() % 8) + 5);
            flame->quad_dx1 = (s8)((Core_Routine_037() % 8) + 5);
            flame->quad_dy0 = (s8)((Core_Routine_037() % 10) + 7);
            flame->quad_dy1 = (s8)((Core_Routine_037() % 10) + 7);
            flame->alpha = (u8)((flame->alpha - (Core_Routine_037() % 4)) - 6);
            flame->pos_y = (s16)(flame->pos_y + (Core_Routine_037() % 4) + 5);
            flame->color_g = (u8)(flame->color_g - BH_CS_FX_FLAME_G_DEC);
            flame->color_b = (u8)(flame->color_b - BH_CS_FX_FLAME_B_DEC);
            unit_idx = flame->next_unit;
        }
    }
}

void Cs_Task_182(void) {
    void *units_raw = &gCsData_0270;
    BhCsEffectUnit *units = units_raw;
    void *delta_raw = &gCsData_0258;
    const Vec3s *follow_delta = delta_raw;
    s16 unit_idx = gCsData_0267;

    while ((unit_idx != BH_CS_FX_UNIT_END) && (unit_idx != BH_CS_FX_UNIT_EMPTY)) {
        BhCsEffectUnit *unit = &units[unit_idx];

        unit->timer_13 = (u8)(unit->timer_13 - 1U);
        if (unit->timer_13 == 0U) {
            s16 next_idx = unit->next_unit;

            Cs_Task_160(unit_idx, BH_CS_FX_SLOT_TYPE_3);
            unit_idx = next_idx;
        } else {
            if (unit->follow_offset == 1U) {
                unit->pos_x = (s16)(unit->pos_x + (follow_delta->x * 4));
                unit->pos_y = (s16)(unit->pos_y + (follow_delta->y * 4));
                unit->pos_z = (s16)(unit->pos_z + (follow_delta->z * 4));
            }
            unit->color_r = (u8)((Core_Routine_037() % BH_CS_FX_TYPE3_COLOR_SPAN) + BH_CS_FX_TYPE3_COLOR_BASE);
            unit->color_g = (u8)((Core_Routine_037() % BH_CS_FX_TYPE3_COLOR_SPAN) + BH_CS_FX_TYPE3_COLOR_BASE);
            unit->color_b = 0xFFU;
            unit->phase_12 = (u8)(unit->phase_12 + 1U);
            if (unit->phase_12 >= BH_CS_FX_TYPE3_ANIM_PERIOD) {
                unit->phase_12 = 0U;
            }
            unit_idx = unit->next_unit;
        }
    }
}

void Cs_Task_183(void *unused_ctx) {
    void *units_raw = &gCsData_0270;
    BhCsOscUnit *units = units_raw;
    s16 unit_idx = gCsData_0266;

    (void)unused_ctx;

    while ((unit_idx != BH_CS_FX_UNIT_END) && (unit_idx != BH_CS_FX_UNIT_EMPTY)) {
        BhCsOscUnit *unit = &units[unit_idx];
        s32 next_val;

        if (unit->dir_flag == 0U) {
            next_val = (s16)((Core_Routine_037() % 2) + 2) + unit->offset_val;
            if (next_val > unit->limit_val) {
                unit->dir_flag = 1U;
            } else {
                unit->offset_val = (s8)next_val;
            }
        } else {
            next_val = (s16)(-5 - (Core_Routine_037() % 5)) + unit->offset_val;
            if (next_val < -unit->limit_val) {
                unit->dir_flag = 0U;
            } else {
                unit->offset_val = (s8)next_val;
            }
        }
        unit_idx = unit->next_unit;
    }
}

void Cs_Task_184(void) {
    void *units_raw = &gCsData_0270;
    BhCsJitterUnit *units = units_raw;
    s16 unit_idx = gCsData_0265;

    while ((unit_idx != BH_CS_FX_UNIT_END) && (unit_idx != BH_CS_FX_UNIT_EMPTY)) {
        BhCsJitterUnit *unit = &units[unit_idx];
        s16 step = (s16)(unit->size / 4);

        unit->jitter_11 = (s8)((Core_Routine_037() % step) + step);
        unit->jitter_13 = (s8)((Core_Routine_037() % step) + step);
        unit->jitter_12 = (s8)((Core_Routine_037() % step) + step);
        unit->jitter_14 = (s8)((Core_Routine_037() % step) + step);
        unit_idx = unit->next_unit;
    }
}

void Cs_Task_185(void) {
    void *units_raw = &gCsData_0270;
    BhCsEffectUnit *units = units_raw;
    s16 unit_idx = gCsData_0264;

    while ((unit_idx != BH_CS_FX_UNIT_END) && (unit_idx != BH_CS_FX_UNIT_EMPTY)) {
        BhCsEffectUnit *unit = &units[unit_idx];

        if (unit->phase_12 < BH_CS_FX_TYPE6_MIN_VAL) {
            s16 next_idx = unit->next_unit;

            Cs_Task_160(unit_idx, BH_CS_FX_SLOT_TYPE_6);
            unit_idx = next_idx;
        } else {
            if (unit->alpha < BH_CS_FX_TYPE6_MAX_GROW) {
                unit->size = (s16)(unit->size + unit->timer_13);
            }
            unit->alpha = (u8)(unit->alpha + 1U);
            unit->phase_12 = (u8)(unit->phase_12 - BH_CS_FX_TYPE6_DEC);
            unit_idx = unit->next_unit;
        }
    }
}

void Cs_Task_186(s32 slot_id) {
    u8 slot_idx = (u8)(slot_id & 0xFF);
    void *slots_raw = &gCsData_0259;
    BhCsEffectSlot *slots = slots_raw;
    void *units_raw = &gCsData_0270;
    BhCsEffectUnit *units = units_raw;
    BhCsSpurtCtrlUnit *spurt_ctrls = units_raw;
    BhCsSpurtDropUnit *drops = units_raw;
    BhCsEffectSlot *slot = &slots[slot_idx];
    BhCsEffectUnit *base_unit = &units[slot->head_unit];
    BhCsSpurtCtrlUnit *ctrl = &spurt_ctrls[base_unit->next_unit];
    s16 unit_idx = ctrl->next_unit;
    u8 burst;
    u8 i;

    while ((unit_idx != BH_CS_FX_UNIT_END) && (unit_idx != BH_CS_FX_UNIT_EMPTY)) {
        BhCsSpurtDropUnit *drop = &drops[unit_idx];
        s8 vel_y = drop->vel_y;

        drop->pos_x = (s16)(drop->pos_x + drop->vel_x);
        drop->pos_z = (s16)(drop->pos_z + drop->vel_z);
        drop->pos_y = (s16)(drop->pos_y + vel_y);
        if (vel_y >= (BH_CS_FX_GRAVITY_TERMINAL + 1)) {
            drop->vel_y = (s8)(vel_y - 1);
        } else {
            drop->vel_y = BH_CS_FX_GRAVITY_TERMINAL;
        }

        if (drop->pos_y < BH_CS_FX_SPURT_MIN_Y) {
            s16 next_idx;

            Cs_Task_175(
                drop->pos_x,
                drop->pos_z,
                (u16)drop->size,
                base_unit->color_r,
                base_unit->color_g,
                base_unit->color_b,
                drop->alpha
            );
            if ((slot->unit_count < BH_CS_FX_SPURT_MIN_UNITS) && (ctrl->burst_count == 0U)) {
                Cs_Task_163(slot_idx);
                Cs_Task_156(slot_idx);
                return;
            }
            next_idx = drop->next_unit;
            Cs_Task_160(unit_idx, slot_idx);
            unit_idx = next_idx;
        } else {
            unit_idx = drop->next_unit;
        }
    }

    if (ctrl->spawn_delay > 0U) {
        ctrl->spawn_delay = (u16)(ctrl->spawn_delay - 1U);
        return;
    }

    burst = (u8)((Core_Routine_037() % 3) + 2);
    for (i = 0; i < burst; i++) {
        if (ctrl->burst_count > 0U) {
            Cs_Task_174((s32)slot_idx);
            ctrl->burst_count = (u8)(ctrl->burst_count - 1U);
        }
    }
}

void Cs_Task_187(void) {
    void *slots_raw = &gCsData_0259;
    BhCsEffectSlot *slots = slots_raw;
    u8 slot_idx;

    for (slot_idx = 0U; slot_idx < BH_CS_FX_MAX_SLOTS; slot_idx++) {
        switch (slots[slot_idx].type) {
        case BH_CS_FX_TYPE_FIRE:
            Cs_Task_181(slot_idx);
            break;
        case BH_CS_FX_TYPE_SMOKE:
            Cs_Task_180(slot_idx);
            break;
        case BH_CS_FX_TYPE_SPARKS:
            Cs_Task_167(slot_idx);
            break;
        case BH_CS_FX_TYPE_3:
            Cs_Task_182();
            break;
        case BH_CS_FX_TYPE_4:
            Cs_Task_183(NULL);
            break;
        case BH_CS_FX_TYPE_5:
            Cs_Task_184();
            break;
        case BH_CS_FX_TYPE_6:
            Cs_Task_185();
            break;
        case BH_CS_FX_TYPE_SPURT:
            Cs_Task_186(slot_idx);
            break;
        case BH_CS_FX_TYPE_8:
            Cs_Task_204(slot_idx);
            break;
        default:
            break;
        }
    }
}

void Cs_Task_188(s8 slot_id) {
    u8 slot_idx = (u8)slot_id;

    if (slot_idx < BH_CS_FX_MAX_SLOTS) {
        void *slots_raw = &gCsData_0259;
        BhCsEffectSlot *slots = slots_raw;
        BhCsEffectSlot *slot = &slots[slot_idx];

        if (slot->type == BH_CS_FX_TYPE_FIRE) {
            s16 linked_slot;

            Cs_Task_163(slot_idx);
            linked_slot = slot->linked_slot;
            if (linked_slot != BH_CS_FX_SLOT_NONE) {
                slots[linked_slot].linked_slot = BH_CS_FX_STOP_SIGNAL;
            }
            Cs_Task_156(slot_idx);
        }
    }
}

void Cs_Task_189(s16 unit_idx) {
    if (unit_idx != BH_CS_FX_UNIT_INVALID) {
        Cs_Task_162(unit_idx, (s8)BH_CS_FX_SLOT_DOUBLE);
    }
}

void Cs_Task_190(s16 unit_idx) {
    if (unit_idx != BH_CS_FX_UNIT_INVALID) {
        void *units_raw = &gCsData_0270;
        BhCsLinkedUnit *units = units_raw;

        Cs_Task_189(units[unit_idx].child_unit);
        Cs_Task_160(unit_idx, BH_CS_FX_SLOT_TRIPLE);
    }
}
