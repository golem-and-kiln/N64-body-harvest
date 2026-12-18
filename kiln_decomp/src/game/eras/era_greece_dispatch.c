/* Greece era multi-part boss limb attachment tasks and articulated phase controller. */
#include "game_api.h"
#include "eras/era_greece_dispatch.h"

STATIC_ASSERT(sizeof(BhGreeceColor3) == 3, "BhGreeceColor3 must be 3 bytes");
STATIC_ASSERT(sizeof(BhGreeceVec3s) == 6, "BhGreeceVec3s must be 6 bytes");
STATIC_ASSERT(sizeof(BhGreeceActor) == 0x50, "BhGreeceActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhGreecePartNode) == 0x10, "BhGreecePartNode must be 0x10 bytes");

/* Returns the actor table base pointer from gBhState_0007 without pointer casts. */
static BhGreeceActor *BhGreece_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the articulated part table base pointer from gArenaWork_0002 without pointer casts. */
static BhGreecePartNode *BhGreece_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the era RGB palette table base pointer from gGameData_0009 without pointer casts. */
static const BhGreeceColor3 *BhGreece_GetEraColors(void) {
    void *raw = &gGameData_0009;

    return raw;
}

/* Updates local attachment offsets, sparks/detachment logic, and scene linkage for a limb piece. */
static void BhGreece_UpdateLimbAttachment(
    u8 actor_idx,
    s16 local_x,
    s16 local_y,
    s16 local_z,
    s16 attach_x,
    s16 attach_y,
    s16 attach_z
) {
    BhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];

    actor->local_offset.x = local_x;
    actor->local_offset.y = local_y;
    actor->local_offset.z = local_z;
    Greece_Task_058(actor_idx);
    SceneAnd_081((s32)actor_idx, attach_x, attach_y, attach_z);
}

/* Computes the non-negative cosine oscillation offset for articulated boss part spin. */
static f64 BhGreece_CalcPartSpinOscillation(u16 angle) {
    return (((f64)(f32)coss(angle) / BH_GREECE_FIXED16_SCALE) + 1.0) * BH_GREECE_PART_OSC_SCALE;
}

/* Emits a directional spark/exhaust particle oriented along yaw at the given world position. */
static void BhGreece_SpawnDirectionalSpark(
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    u16 yaw,
    s8 vel_y,
    u8 red,
    u8 green,
    u8 blue,
    u8 alpha
) {
    s16 cos_val = coss(yaw);
    s16 sin_val = sins(yaw);
    s8 vel_x = (s8)(s32)(((f64)(f32)cos_val / BH_GREECE_FIXED16_SCALE) * BH_GREECE_SPARK_VEL_SCALE);
    s8 vel_z = (s8)(s32)(((f64)(f32)sin_val / BH_GREECE_FIXED16_SCALE) * BH_GREECE_SPARK_VEL_SCALE);

    HudAnd_033(
        pos_x,
        pos_y,
        pos_z,
        vel_x,
        vel_y,
        vel_z,
        BH_GREECE_SPARK_SPEED,
        BH_GREECE_SPARK_KIND,
        BH_GREECE_SPARK_LIFE,
        BH_GREECE_SPARK_SCALE,
        red,
        green,
        blue,
        alpha
    );
}

void Greece_Task_060(u8 actor_idx) {
    BhGreece_UpdateLimbAttachment(
        actor_idx,
        BH_GREECE_TASK60_LOCAL_X,
        BH_GREECE_TASK60_LOCAL_Y,
        BH_GREECE_TASK60_LOCAL_Z,
        BH_GREECE_TASK60_ATTACH_X,
        BH_GREECE_TASK60_ATTACH_Y,
        BH_GREECE_TASK60_ATTACH_Z
    );
}

void Greece_Task_061(u8 actor_idx) {
    BhGreece_UpdateLimbAttachment(
        actor_idx,
        BH_GREECE_TASK61_LOCAL_X,
        BH_GREECE_TASK61_LOCAL_Y,
        BH_GREECE_TASK61_LOCAL_Z,
        BH_GREECE_TASK61_ATTACH_X,
        BH_GREECE_TASK61_ATTACH_Y,
        BH_GREECE_TASK61_ATTACH_Z
    );
}

void Greece_Task_062(u8 actor_idx) {
    BhGreece_UpdateLimbAttachment(
        actor_idx,
        BH_GREECE_TASK62_LOCAL_X,
        BH_GREECE_TASK62_LOCAL_Y,
        BH_GREECE_TASK62_LOCAL_Z,
        BH_GREECE_TASK62_ATTACH_X,
        BH_GREECE_TASK62_ATTACH_Y,
        BH_GREECE_TASK62_ATTACH_Z
    );
}

void Greece_Task_063(u8 actor_idx) {
    BhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];
    BhGreecePartNode *parts = BhGreece_GetParts();
    s8 part_a_idx = parts[actor->root_part_idx].child_idx;
    BhGreecePartNode *part_a = &parts[part_a_idx];
    s8 part_b_idx = part_a->sibling_idx;
    BhGreecePartNode *part_b = &parts[part_b_idx];
    BhGreecePartNode *part_c = &parts[part_b->sibling_idx];
    BhGreecePartNode *part_d = &parts[part_c->sibling_idx];
    BhGreecePartNode *part_e = &parts[part_d->sibling_idx];
    BhGreecePartNode *part_f = &parts[part_e->sibling_idx];
    s16 phase_timer;
    s32 fx_x;
    s32 fx_y;
    s32 fx_z;

    if (actor->phase_timer >= BH_GREECE_PHASE_TIMER_OPEN) {
        u16 osc_angle = (u16)(gBhState_0017 * BH_GREECE_PART_OSC_FREQ);

        part_e->pos_y = 0;
        part_f->pos_y = 0;
        part_c->rot_z = (u16)(u32)(BH_GREECE_PART_OSC_INVERT_MAX - BhGreece_CalcPartSpinOscillation(osc_angle));
        part_d->rot_z = (u16)(u32)BhGreece_CalcPartSpinOscillation(osc_angle);
        BuildingsAnd_043((s16)part_a_idx, BH_GREECE_BUILDING_DMG_RADIUS);
        BuildingsAnd_043((s16)part_b_idx, BH_GREECE_BUILDING_DMG_RADIUS);
    } else {
        part_e->pos_y = BH_GREECE_PART_POS_Y_CLOSED;
        part_f->pos_y = BH_GREECE_PART_POS_Y_CLOSED;
        if (part_a->rot_y < BH_GREECE_PART_ROT_Y_MAX) {
            part_a->rot_y = (u16)(part_a->rot_y + BH_GREECE_PART_ROT_Y_STEP);
        }
        if (part_b->rot_y < BH_GREECE_PART_ROT_Y_MAX) {
            part_b->rot_y = (u16)(part_b->rot_y + BH_GREECE_PART_ROT_Y_STEP);
        }
    }

    if ((actor->flags & BH_GREECE_FLAG_INITIALIZED) == 0U) {
        WeaponsAnd_079();
        SceneAnd_078();
        actor->phase_timer = BH_GREECE_PHASE_TIMER_INIT;
        DestructiblesAnd_035(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            gArenaWork_0059,
            BH_GREECE_SPAWN_EFFECT_KIND
        );
        WaveAnd_062(actor_idx, BH_GREECE_INIT_SFX_ID);
        return;
    }

    phase_timer = actor->phase_timer;
    if (phase_timer < BH_GREECE_PHASE_TIMER_ACTIVE_MAX) {
        SceneAnd_090((s32)actor_idx);
        phase_timer = actor->phase_timer;
        if ((phase_timer < BH_GREECE_PHASE_TIMER_OPEN) &&
            (phase_timer >= BH_GREECE_PHASE_TIMER_SPARK_MIN) &&
            ((gBhState_0017 & BH_GREECE_FRAME_TICK_MASK_7) == 0U)) {
            WeaponsAnd_071(&actor->pos_x, 1, &fx_x, &fx_y, &fx_z);
            if (((u32)gBhConst_0001 & BH_GREECE_FRAME_COLOR_MASK_3) != 0U) {
                const BhGreeceColor3 *color = &BhGreece_GetEraColors()[gBhState_0004 - 1];

                BhGreece_SpawnDirectionalSpark(
                    (s16)fx_x,
                    (s16)fx_y,
                    (s16)fx_z,
                    (u16)actor->yaw,
                    BH_GREECE_SPARK_LOW_VEL_Y,
                    color->r,
                    color->g,
                    color->b,
                    BH_GREECE_SPARK_ALPHA_FULL
                );
            }
        }
        return;
    }

    gBhConst_0006 = 1;
    if (phase_timer >= BH_GREECE_PHASE_TIMER_PITCH_DOWN) {
        actor->pitch_0A = (s16)(actor->pitch_0A - BH_GREECE_PITCH_STEP);
        return;
    }
    if (phase_timer < BH_GREECE_PHASE_TIMER_PITCH_UP) {
        actor->pitch_0A = (s16)(actor->pitch_0A + BH_GREECE_PITCH_STEP);
        return;
    }

    if (((phase_timer + 1) % BH_GREECE_BURST_PERIOD_MOD) == 0) {
        u16 yaw;
        s16 burst_y;

        WeaponsAnd_071(&actor->pos_x, 1, &fx_x, &fx_y, &fx_z);
        yaw = (u16)actor->yaw;
        burst_y = (s16)(fx_y + BH_GREECE_SPARK_POS_Y_OFFSET);
        DestructiblesAnd_028(
            (s16)fx_x,
            burst_y,
            (s16)fx_z,
            BH_GREECE_BLAST_RADIUS,
            BH_GREECE_BLAST_PARAM_A,
            BH_GREECE_BLAST_PARAM_B,
            BH_GREECE_BLAST_LIFE,
            BH_GREECE_BLAST_ALPHA,
            BH_GREECE_BURST_COLOR_R,
            BH_GREECE_BURST_COLOR_G,
            BH_GREECE_BURST_COLOR_B
        );
        BhGreece_SpawnDirectionalSpark(
            (s16)fx_x,
            burst_y,
            (s16)fx_z,
            yaw,
            BH_GREECE_SPARK_HIGH_VEL_Y,
            BH_GREECE_BURST_COLOR_R,
            BH_GREECE_BURST_COLOR_G,
            BH_GREECE_BURST_COLOR_B,
            BH_GREECE_SPARK_ALPHA_HIGH
        );
    }
}
