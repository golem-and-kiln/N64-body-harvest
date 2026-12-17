/* Special-effects particle pool update and emitter creation routines for fire, sparks, glow, burst, spurt, and debris effects. */
#include "game_api.h"
#include "cutscene/camera_paths_update.h"

STATIC_ASSERT(sizeof(BhCsFxSystem) == 0x0C, "BhCsFxSystem must be 12 bytes");
STATIC_ASSERT(offsetof(BhCsFxSystem, linked_fx_id) == 0x02, "BhCsFxSystem.linked_fx_id must be at 0x02");
STATIC_ASSERT(offsetof(BhCsFxSystem, head_unit) == 0x06, "BhCsFxSystem.head_unit must be at 0x06");
STATIC_ASSERT(offsetof(BhCsFxSystem, primary_unit) == 0x0A, "BhCsFxSystem.primary_unit must be at 0x0A");
STATIC_ASSERT(sizeof(BhCsFxUnit) == 0x16, "BhCsFxUnit must be 22 bytes");
STATIC_ASSERT(sizeof(BhCsFxColorUnit) == 0x16, "BhCsFxColorUnit must be 22 bytes");
STATIC_ASSERT(sizeof(BhCsFxFireConfigUnit) == 0x16, "BhCsFxFireConfigUnit must be 22 bytes");
STATIC_ASSERT(sizeof(BhCsFxBurstUnit) == 0x16, "BhCsFxBurstUnit must be 22 bytes");
STATIC_ASSERT(sizeof(BhCsFxCompanionUnit) == 0x16, "BhCsFxCompanionUnit must be 22 bytes");
STATIC_ASSERT(sizeof(BhCsFxSpurtParticle) == 0x16, "BhCsFxSpurtParticle must be 22 bytes");

/* Boosts a color channel by one-third and saturates at 255. */
static u8 Cs_BoostColorChannel(u8 channel) {
    s32 boosted = (((s32)channel / BH_CS_FX_COLOR_BOOST_DIV) & BH_CS_U8_MASK) + (s32)channel;

    if (boosted >= (BH_CS_FX_COLOR_MAX + 1)) {
        return (u8)BH_CS_FX_COLOR_MAX;
    }
    return (u8)(boosted & BH_CS_U16_MASK);
}

/* Subtracts the spurt color bias and clamps at 0. */
static u8 Cs_DarkenColorChannel(u8 channel) {
    s16 darkened = (s16)((s16)channel - BH_CS_FX_SPURT_COLOR_BIAS);

    if (darkened < 0) {
        return 0U;
    }
    return (u8)darkened;
}

/* Adds random signed normalized jitter to a directional axis component. */
static f32 Cs_JitterDirectionAxis(f32 base_val, u8 spread) {
    f32 jitter = (f32)((f64)(f32)(Core_Routine_037() % (s32)spread) / BH_CS_FX_SPURT_JITTER_DIV);

    if ((Core_Routine_037() % BH_CS_FX_SIGN_FLIP_MOD) < BH_CS_FX_SIGN_FLIP_HALF) {
        jitter = -jitter;
    }
    return base_val + jitter;
}

void Cs_Task_167(s32 fx_id_arg) {
    u8 fx_id = (u8)(fx_id_arg & BH_CS_U8_MASK);
    void *fx_raw = &gCsData_0259;
    BhCsFxSystem *fx_systems = fx_raw;
    BhCsFxSystem *fx = &fx_systems[fx_id];
    void *units_raw = &gCsData_0270;
    BhCsFxUnit *units = units_raw;
    BhCsFxUnit *head_unit = &units[fx->head_unit];
    s16 unit_idx = head_unit->next_unit;

    while ((unit_idx != BH_CS_FX_UNIT_TAIL) && (unit_idx != BH_CS_FX_UNIT_NONE)) {
        BhCsFxUnit *unit = &units[unit_idx];

        if (head_unit->state_or_step == BH_CS_FX_UNIT_MODE_GATHER) {
            u8 timer = head_unit->alpha_or_timer;
            s16 pos_x;
            s16 pos_y;
            s16 pos_z;

            if (timer == 0U) {
                Cs_Task_163(fx_id);
                Cs_Task_156(fx_id);
                return;
            }

            pos_x = unit->pos_x;
            pos_y = unit->pos_y;
            pos_z = unit->pos_z;
            unit->vel_x = (s8)((s32)(head_unit->pos_x - pos_x) / (s32)timer);
            unit->vel_y = (s8)((s32)(head_unit->pos_y - pos_y) / (s32)head_unit->alpha_or_timer);
            unit->vel_z = (s8)((s32)(head_unit->pos_z - pos_z) / (s32)head_unit->alpha_or_timer);
            unit->pos_x = (s16)(pos_x + unit->vel_x);
            unit->pos_y = (s16)(pos_y + unit->vel_y);
            unit->pos_z = (s16)(pos_z + unit->vel_z);

            if ((s32)unit->alpha_or_timer < BH_CS_FX_ALPHA_BOOST_LIMIT) {
                unit->alpha_or_timer = (u8)(unit->alpha_or_timer + BH_CS_FX_ALPHA_BOOST_STEP);
            }
            unit_idx = unit->next_unit;
        } else {
            if ((s32)unit->alpha_or_timer < BH_CS_FX_SPARK_MIN_ALPHA) {
                s16 next_idx;

                if ((s32)fx->unit_count < BH_CS_FX_MIN_ACTIVE_UNITS) {
                    Cs_Task_163(fx_id);
                    Cs_Task_156(fx_id);
                    return;
                }
                next_idx = unit->next_unit;
                Cs_Task_160(unit_idx, fx_id);
                unit_idx = next_idx;
            } else {
                u8 next_step = (u8)(unit->state_or_step + 1U);

                unit->pos_x = (s16)(unit->pos_x + unit->vel_x);
                unit->pos_z = (s16)(unit->pos_z + unit->vel_z);
                unit->pos_y = (s16)(unit->pos_y + unit->vel_y);
                unit->state_or_step = next_step;

                if (next_step >= BH_CS_FX_SPARK_FADE_STEP) {
                    unit->alpha_or_timer = (u8)(unit->alpha_or_timer - BH_CS_FX_SPARK_ALPHA_DECAY);
                }
                if (unit->pos_y < BH_CS_FX_FLOOR_Y) {
                    unit->pos_y = BH_CS_FX_FLOOR_Y;
                    unit->vel_y = 0;
                }
                if (unit->vel_y >= BH_CS_FX_GRAVITY_CLAMP) {
                    unit->vel_y = (s8)(unit->vel_y - 1);
                } else {
                    unit->vel_y = BH_CS_FX_GRAVITY_MIN;
                }
                unit_idx = unit->next_unit;
            }
        }
    }

    if (head_unit->state_or_step == BH_CS_FX_UNIT_MODE_GATHER) {
        head_unit->alpha_or_timer = (u8)(head_unit->alpha_or_timer - 1U);
        head_unit->vel_x = (s8)((Core_Routine_037() % BH_CS_FX_GATHER_COLOR_RANGE) + BH_CS_FX_GATHER_COLOR_BASE);
        head_unit->vel_y = (s8)((Core_Routine_037() % BH_CS_FX_GATHER_COLOR_RANGE) + BH_CS_FX_GATHER_COLOR_BASE);
        head_unit->vel_z = (s8)((Core_Routine_037() % BH_CS_FX_GATHER_COLOR_RANGE) + BH_CS_FX_GATHER_COLOR_BASE);
    }
}

void Cs_Task_168(u8 fx_id) {
    void *fx_raw = &gCsData_0259;
    const BhCsFxSystem *fx_systems = fx_raw;
    void *units_raw = &gCsData_0270;
    BhCsFxColorUnit *units = units_raw;
    const BhCsFxColorUnit *src = &units[fx_systems[fx_id].head_unit];
    s16 base_scale = src->life_or_scale;
    s16 unit_idx = Cs_Task_157(fx_id);

    if (unit_idx != BH_CS_FX_UNIT_ALLOC_FAIL) {
        BhCsFxColorUnit *dst = &units[unit_idx];
        s32 quarter_scale = (base_scale / 4) & BH_CS_U16_MASK;
        s32 half_quarter;
        s32 third_quarter;

        dst->life_or_scale = (s16)((Core_Routine_037() % quarter_scale) + quarter_scale);
        dst->color_r = (u8)((s32)(src->aux_r + src->color_r) / 2);
        dst->color_g = (u8)((s32)(src->aux_g + src->color_g) / 2);
        dst->color_b = (u8)((s32)(src->aux_b + src->color_b) / 2);
        dst->aux_r = (u8)((Core_Routine_037() % BH_CS_FX_SMOKE_ALPHA_RANGE) + BH_CS_FX_SMOKE_ALPHA_BASE);

        half_quarter = quarter_scale / 2;
        third_quarter = quarter_scale / 3;
        dst->aux_g = (u8)((Core_Routine_037() % half_quarter) + third_quarter);
        dst->aux_a = (u8)((Core_Routine_037() % half_quarter) + third_quarter);
        dst->aux_b = (u8)((Core_Routine_037() % half_quarter) + third_quarter);
        dst->aux_flag = (u8)((Core_Routine_037() % half_quarter) + third_quarter);

        dst->pos_x = (s16)((((s32)(Core_Routine_037() % base_scale) / 2) + src->pos_x) - quarter_scale);
        dst->pos_y = src->pos_y;
        dst->pos_z = (s16)((((s32)(Core_Routine_037() % base_scale) / 2) + src->pos_z) - quarter_scale);
    }
}

void Cs_Task_169(u8 src_fx_id, s32 dst_fx_id_arg) {
    u8 dst_fx_id = (u8)(dst_fx_id_arg & BH_CS_U8_MASK);
    void *fx_raw = &gCsData_0259;
    const BhCsFxSystem *fx_systems = fx_raw;
    void *units_raw = &gCsData_0270;
    BhCsFxColorUnit *units = units_raw;
    const BhCsFxColorUnit *src = &units[fx_systems[src_fx_id].head_unit];
    s16 base_scale = src->life_or_scale;

    if (dst_fx_id != BH_CS_FX_INVALID_ID) {
        s16 unit_idx = Cs_Task_157(dst_fx_id);

        if (unit_idx != BH_CS_FX_UNIT_ALLOC_FAIL) {
            BhCsFxColorUnit *dst = &units[unit_idx];
            s32 quarter_scale = (base_scale / 4) & BH_CS_U16_MASK;

            dst->life_or_scale = (s16)((Core_Routine_037() % BH_CS_FX_EMBER_LIFE_RANGE) + quarter_scale);
            dst->pos_x = (s16)((((s32)(Core_Routine_037() % base_scale) / 2) + src->pos_x) - quarter_scale);
            dst->pos_y = (s16)((Core_Routine_037() % BH_CS_FX_EMBER_Y_RANGE) + src->pos_y + quarter_scale);
            dst->aux_r = BH_CS_FX_EMBER_ALPHA;
            dst->pos_z = (s16)((((s32)(Core_Routine_037() % base_scale) / 2) + src->pos_z) - quarter_scale);
            dst->aux_g = 0U;
            dst->color_r = (u8)((Core_Routine_037() % BH_CS_FX_EMBER_COLOR_RANGE) + BH_CS_FX_EMBER_R_BASE);
            dst->color_g = (u8)((Core_Routine_037() % BH_CS_FX_EMBER_COLOR_RANGE) + BH_CS_FX_EMBER_GB_BASE);
            dst->color_b = (u8)((Core_Routine_037() % BH_CS_FX_EMBER_COLOR_RANGE) + BH_CS_FX_EMBER_GB_BASE);
        }
    }
}

s16 Cs_Task_170(u8 fx_id) {
    u8 trail_fx_id = Cs_Task_155((u8)BH_CS_FX_TYPE_FIRE_TRAIL);

    if (trail_fx_id != BH_CS_FX_INVALID_ID) {
        void *fx_raw = &gCsData_0259;
        BhCsFxSystem *fx_systems = fx_raw;

        fx_systems[trail_fx_id].linked_fx_id = (s16)fx_id;
    }
    return (s16)trail_fx_id;
}

s16 Cs_Task_171(s16 pos_x, s16 pos_y, s16 pos_z, u16 size, u16 param_08, u8 color_r, u8 color_g, u8 color_b) {
    u8 fx_id = Cs_Task_155((u8)BH_CS_FX_TYPE_FIRE);

    if (fx_id != BH_CS_FX_INVALID_ID) {
        s16 unit_idx = Cs_Task_159(fx_id);
        void *fx_raw = &gCsData_0259;
        BhCsFxSystem *fx_systems = fx_raw;
        void *units_raw = &gCsData_0270;
        BhCsFxColorUnit *units = units_raw;
        BhCsFxColorUnit *primary;
        void *cfg_raw;
        BhCsFxFireConfigUnit *cfg;

        if (unit_idx == BH_CS_FX_UNIT_ALLOC_FAIL) {
            osSyncPrintf("EFFECTS WARNING : Cannot start fire effect - there are no units left\n");
            Cs_Task_156(fx_id);
            return (s16)BH_CS_FX_INVALID_ID;
        }

        primary = &units[unit_idx];
        cfg_raw = &units[primary->next_unit];
        cfg = cfg_raw;

        fx_systems[fx_id].primary_unit = unit_idx;
        primary->pos_x = (s16)(pos_x * BH_CS_FX_COORD_SCALE);
        primary->pos_y = (s16)(pos_y * BH_CS_FX_COORD_SCALE);
        primary->pos_z = (s16)(pos_z * BH_CS_FX_COORD_SCALE);
        cfg->state_0C = 0U;
        primary->color_r = color_r;
        primary->color_g = color_g;
        primary->color_b = color_b;

        if (param_08 == BH_CS_FX_FIRE_FULL_SCALE) {
            primary->life_or_scale = (s16)size;
        } else {
            primary->life_or_scale = (s16)((s32)size / BH_CS_FX_FIRE_SCALE_DIV);
        }
        if (primary->life_or_scale < BH_CS_FX_FIRE_MIN_SCALE) {
            primary->life_or_scale = BH_CS_FX_FIRE_MIN_SCALE;
        }

        cfg->intensity = (s16)size;
        if (cfg->intensity < BH_CS_FX_FIRE_MIN_INTENSITY) {
            cfg->intensity = BH_CS_FX_FIRE_MIN_INTENSITY;
        }
        cfg->param_08 = (s16)param_08;

        primary->aux_r = Cs_BoostColorChannel(color_r);
        primary->aux_g = Cs_BoostColorChannel(color_g);
        primary->aux_b = Cs_BoostColorChannel(color_b);
        fx_systems[fx_id].linked_fx_id = Cs_Task_170(fx_id);
    }
    return (s16)fx_id;
}

s32 Cs_Task_172(s16 pos_x, s16 pos_y, s16 pos_z, s16 radius, u8 r1, u8 g1, u8 b1, u8 r2, u8 g2, u8 b2, u8 alpha, u8 flag) {
    s16 unit_idx = Cs_Task_159((u8)BH_CS_FX_TYPE_GLOW);

    if (unit_idx != BH_CS_FX_UNIT_ALLOC_FAIL) {
        void *units_raw = &gCsData_0270;
        BhCsFxColorUnit *units = units_raw;
        BhCsFxColorUnit *primary = &units[unit_idx];
        BhCsFxColorUnit *secondary = &units[primary->next_unit];
        s16 scaled_x = (s16)(pos_x * BH_CS_FX_COORD_SCALE);
        s16 scaled_y = (s16)(pos_y * BH_CS_FX_COORD_SCALE);
        s16 scaled_z = (s16)(pos_z * BH_CS_FX_COORD_SCALE);
        u8 fade_step = BH_CS_FX_GLOW_FADE_STEP;

        if (((s32)alpha + BH_CS_FX_GLOW_FADE_STEP) >= (BH_CS_FX_COLOR_MAX + 1)) {
            fade_step = (u8)((BH_CS_FX_COLOR_MAX - (s32)alpha) & BH_CS_U8_MASK);
        }

        primary->pos_x = scaled_x;
        primary->pos_y = scaled_y;
        primary->pos_z = scaled_z;
        primary->life_or_scale = (s16)(s32)((f64)(f32)radius * BH_CS_FX_GLOW_LIFE_SCALE);
        primary->aux_r = alpha;
        primary->aux_flag = flag;
        primary->color_r = r1;
        primary->color_g = g1;
        primary->color_b = b1;
        primary->aux_b = fade_step;
        primary->aux_g = 0U;
        primary->aux_a = 0U;

        secondary->pos_x = scaled_x;
        secondary->pos_y = scaled_y;
        secondary->pos_z = scaled_z;
        secondary->aux_r = alpha;
        secondary->aux_b = fade_step;
        secondary->aux_g = 0U;
        secondary->aux_a = 0U;
        secondary->aux_flag = flag;
        secondary->life_or_scale = radius;
        secondary->color_r = r2;
        secondary->color_g = g2;
        secondary->color_b = b2;
    }
    return (s32)unit_idx;
}

s16 Cs_Task_173(s16 pos_x, s16 pos_y, s16 pos_z, s16 radius) {
    s16 unit_idx = Cs_Task_157((u8)BH_CS_FX_TYPE_BURST);

    if (unit_idx != BH_CS_FX_UNIT_ALLOC_FAIL) {
        void *units_raw = &gCsData_0270;
        BhCsFxColorUnit *units = units_raw;
        void *burst_raw = &units[unit_idx];
        BhCsFxBurstUnit *burst = burst_raw;
        s32 half_radius = radius / 2;
        s32 third_radius = radius / 3;

        burst->life_or_scale = radius;
        burst->pos_x = (s16)(pos_x * BH_CS_FX_COORD_SCALE);
        burst->pos_y = (s16)(pos_y * BH_CS_FX_COORD_SCALE);
        burst->pos_z = (s16)(pos_z * BH_CS_FX_COORD_SCALE);

        burst->spread_a = (s8)((Core_Routine_037() % half_radius) + third_radius);
        burst->spread_c = (s8)((Core_Routine_037() % half_radius) + third_radius);
        burst->spread_b = (s8)((Core_Routine_037() % half_radius) + third_radius);
        burst->spread_d = (s8)((Core_Routine_037() % half_radius) + third_radius);

        burst->child_unit = (s16)Cs_Task_172(
            pos_x,
            (s16)(pos_y + (radius / 8)),
            pos_z,
            (s16)(radius * 2),
            BH_CS_FX_BURST_R1,
            BH_CS_FX_BURST_G1,
            BH_CS_FX_BURST_B1,
            BH_CS_FX_BURST_R2,
            BH_CS_FX_BURST_G2,
            BH_CS_FX_BURST_B2,
            BH_CS_FX_BURST_ALPHA,
            BH_CS_FX_BURST_FLAG
        );
    }
    return unit_idx;
}

void Cs_Task_174(s32 fx_id_arg) {
    u8 fx_id = (u8)(fx_id_arg & BH_CS_U8_MASK);
    void *fx_raw = &gCsData_0259;
    const BhCsFxSystem *fx_systems = fx_raw;
    void *units_raw = &gCsData_0270;
    BhCsFxColorUnit *units = units_raw;
    const BhCsFxColorUnit *head = &units[fx_systems[fx_id].head_unit];
    s16 cfg_idx = head->next_unit;
    s16 unit_idx = Cs_Task_157(fx_id);

    if (unit_idx != BH_CS_FX_UNIT_ALLOC_FAIL) {
        void *dst_raw = &units[unit_idx];
        BhCsFxSpurtParticle *dst = dst_raw;
        void *cfg_raw = &units[cfg_idx];
        const BhCsFxCompanionUnit *cfg = cfg_raw;
        s16 base_life = head->life_or_scale;
        Vec3f base_dir;
        Vec3f jitter_dir;
        f32 speed_scale;

        dst->pos_x = head->pos_x;
        dst->pos_y = head->pos_y;
        dst->pos_z = head->pos_z;
        dst->emit_flag = cfg->emit_flag;
        dst->life_or_scale = (s16)((Core_Routine_037() % (s32)(base_life * 2)) + base_life);

        base_dir.x = (f32)cfg->dir_x;
        base_dir.y = (f32)cfg->dir_y;
        base_dir.z = (f32)cfg->dir_z;
        Cs_Task_150(&base_dir.x, &base_dir.x);

        jitter_dir.x = Cs_JitterDirectionAxis(base_dir.x, cfg->spread);
        jitter_dir.y = Cs_JitterDirectionAxis(base_dir.y, cfg->spread);
        jitter_dir.z = Cs_JitterDirectionAxis(base_dir.z, cfg->spread);
        Cs_Task_150(&jitter_dir.x, &jitter_dir.x);

        speed_scale = (f32)((s32)cfg->speed / BH_CS_FX_SPURT_SPEED_DIV);
        dst->vel_x = (s8)(s32)(speed_scale * jitter_dir.x);
        dst->vel_y = (s8)(s32)(speed_scale * jitter_dir.y);
        dst->vel_z = (s8)(s32)(speed_scale * jitter_dir.z);
    }
}

void Cs_Task_175(s16 pos_x, s16 pos_z, u16 radius, u8 r, u8 g, u8 b, u8 flag) {
    s16 unit_idx = Cs_Task_157((u8)BH_CS_FX_TYPE_RING);

    if (unit_idx != BH_CS_FX_UNIT_ALLOC_FAIL) {
        void *units_raw = &gCsData_0270;
        BhCsFxColorUnit *units = units_raw;
        BhCsFxColorUnit *unit = &units[unit_idx];
        s32 half_radius = (s32)radius / 2;

        unit->pos_y = 1;
        unit->aux_r = 0U;
        unit->life_or_scale = (s16)radius;
        unit->pos_x = pos_x;
        unit->pos_z = pos_z;
        unit->aux_g = flag;
        unit->color_r = r;
        unit->color_g = g;
        unit->color_b = b;
        unit->aux_b = (u8)half_radius;
        if ((half_radius & BH_CS_U8_MASK) == 0) {
            unit->aux_b = 1U;
        }
    }
}

u8 Cs_Task_176(s16 pos_x, s16 pos_y, s16 pos_z, s8 dir_x, s8 dir_y, s8 dir_z, u8 speed, u16 life, u8 count, u8 spread, u8 r, u8 g, u8 b, u8 emit_flag) {
    u8 fx_id = Cs_Task_155((u8)BH_CS_FX_TYPE_SPURT);

    if (fx_id != BH_CS_FX_INVALID_ID) {
        s16 unit_idx = Cs_Task_159(fx_id);
        void *units_raw = &gCsData_0270;
        BhCsFxColorUnit *units = units_raw;
        BhCsFxColorUnit *primary;
        void *cfg_raw;
        BhCsFxCompanionUnit *cfg;
        u8 clamped_count;

        if (unit_idx == BH_CS_FX_UNIT_ALLOC_FAIL) {
            osSyncPrintf("INSIDE EFFECTS WARNING : Spurt effect not created - could not allocated any units\n");
            Cs_Task_156(fx_id);
            return BH_CS_FX_INVALID_ID;
        }

        primary = &units[unit_idx];
        cfg_raw = &units[primary->next_unit];
        cfg = cfg_raw;

        primary->life_or_scale = (s16)life;
        primary->pos_x = (s16)(pos_x * BH_CS_FX_COORD_SCALE);
        primary->pos_y = (s16)(pos_y * BH_CS_FX_COORD_SCALE);
        primary->pos_z = (s16)(pos_z * BH_CS_FX_COORD_SCALE);

        cfg->dir_x = dir_x;
        cfg->dir_y = dir_y;
        cfg->dir_z = dir_z;
        cfg->speed = speed;
        cfg->spread = spread;

        primary->color_r = r;
        primary->color_g = g;
        primary->color_b = b;
        primary->aux_r = Cs_DarkenColorChannel(r);
        primary->aux_g = Cs_DarkenColorChannel(g);
        primary->aux_b = Cs_DarkenColorChannel(b);

        cfg->emit_flag = emit_flag;
        clamped_count = count;
        if (clamped_count >= BH_CS_FX_SPURT_MAX_COUNT) {
            clamped_count = BH_CS_FX_SPURT_CLAMP_COUNT;
        } else if (clamped_count == 0U) {
            clamped_count = 1U;
        }
        cfg->spawn_count = clamped_count;
        cfg->sub_timer = 0;
    }
    return fx_id;
}

void Cs_Task_177(s16 pos_x, s16 pos_y, s16 pos_z) {
    Cs_Task_176(
        pos_x,
        pos_y,
        pos_z,
        0,
        BH_CS_FX_SPLASH_DIR_Y,
        0,
        BH_CS_FX_SPLASH_SPEED,
        BH_CS_FX_SPLASH_LIFE,
        BH_CS_FX_SPLASH_COUNT,
        BH_CS_FX_SPLASH_SPREAD,
        BH_CS_FX_SPLASH_R,
        BH_CS_FX_SPLASH_G,
        BH_CS_FX_SPLASH_B,
        BH_CS_FX_SPLASH_EMIT_FLAG
    );
}

s16 Cs_Task_178(s16 life, u8 spread_radius, u8 param_b, s16 pos_x, s16 pos_y, s16 pos_z) {
    s16 unit_idx = Cs_Task_157((u8)BH_CS_FX_TYPE_DEBRIS);

    if (unit_idx != BH_CS_FX_UNIT_ALLOC_FAIL) {
        void *units_raw = &gCsData_0270;
        BhCsFxColorUnit *units = units_raw;
        BhCsFxColorUnit *unit = &units[unit_idx];
        s32 spread_mod = (s32)spread_radius;
        s32 half_spread = spread_mod / 2;
        s8 spark_dx;
        s8 spark_dz;
        u16 rand_y_raw;
        u16 rand_spread_raw;

        unit->life_or_scale = life;
        unit->pos_x = (s16)(((Core_Routine_037() % spread_mod) + (pos_x * BH_CS_FX_COORD_SCALE)) - half_spread);
        unit->pos_y = (s16)(((Core_Routine_037() % spread_mod) + (pos_y * BH_CS_FX_COORD_SCALE)) - half_spread);
        unit->pos_z = (s16)(((Core_Routine_037() % spread_mod) + (pos_z * BH_CS_FX_COORD_SCALE)) - half_spread);
        unit->color_r = BH_CS_FX_COLOR_WHITE;
        unit->color_g = BH_CS_FX_COLOR_WHITE;
        unit->color_b = BH_CS_FX_COLOR_WHITE;
        unit->aux_r = spread_radius;
        unit->aux_g = (u8)(s8)(Core_Routine_037() % BH_CS_FX_DEBRIS_STYLE_MOD);
        unit->aux_a = 0U;
        unit->aux_b = param_b;

        spark_dx = (s8)((Core_Routine_037() % BH_CS_FX_DEBRIS_VEL_RANGE) + BH_CS_FX_DEBRIS_VEL_BASE);
        spark_dz = (s8)((Core_Routine_037() % BH_CS_FX_DEBRIS_VEL_RANGE) + BH_CS_FX_DEBRIS_VEL_BASE);
        if ((Core_Routine_037() % BH_CS_FX_SIGN_MOD_20) < BH_CS_FX_SIGN_HALF_20) {
            spark_dx = (s8)(-spark_dx);
        }
        if ((Core_Routine_037() % BH_CS_FX_SIGN_MOD_20) < BH_CS_FX_SIGN_HALF_20) {
            spark_dz = (s8)(-spark_dz);
        }

        rand_y_raw = (u16)Core_Routine_037();
        rand_spread_raw = (u16)Core_Routine_037();
        Cs_Task_165(
            pos_x,
            pos_y,
            pos_z,
            spark_dx,
            (s8)(((s32)rand_y_raw % BH_CS_FX_DEBRIS_VEL_Y_RANGE) + BH_CS_FX_DEBRIS_VEL_Y_BASE),
            spark_dz,
            BH_CS_FX_DEBRIS_SPARK_SPEED,
            (u8)(((s32)rand_spread_raw % BH_CS_FX_DEBRIS_VEL_Y_RANGE) + BH_CS_FX_DEBRIS_SPREAD_BASE),
            (u8)((Core_Routine_037() % BH_CS_FX_DEBRIS_COUNT_RANGE) + BH_CS_FX_DEBRIS_COUNT_BASE),
            BH_CS_FX_DEBRIS_LIFE,
            BH_CS_FX_DEBRIS_R,
            BH_CS_FX_DEBRIS_G,
            BH_CS_FX_DEBRIS_B
        );
    }
    return unit_idx;
}
