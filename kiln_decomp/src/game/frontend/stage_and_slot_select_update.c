/* Frontend particle streak emitters, burst/spark spawners, physics ticks, and display list builders. */
#include "game_api.h"
#include "frontend/stage_and_slot_select_update.h"

STATIC_ASSERT(sizeof(StageAndSlotBhFeStageGfxCmdV2) == 8, "BhFeStageGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(StageAndSlotBhFeStageVtxV2) == 0x10, "BhFeStageVtx must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhFeStageBillboardAxes) == 0x18, "BhFeStageBillboardAxes must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhFeStageRgb) == 3, "BhFeStageRgb must be 3 bytes");
STATIC_ASSERT(sizeof(BhFeStageEffectSlot) == 0x0C, "BhFeStageEffectSlot must be 0x0C bytes");
STATIC_ASSERT(offsetof(BhFeStageEffectSlot, count) == 0x04, "BhFeStageEffectSlot.count must be at 0x04");
STATIC_ASSERT(offsetof(BhFeStageEffectSlot, head_idx) == 0x06, "BhFeStageEffectSlot.head_idx must be at 0x06");
STATIC_ASSERT(offsetof(BhFeStageEffectSlot, anchor_idx) == 0x0A, "BhFeStageEffectSlot.anchor_idx must be at 0x0A");
STATIC_ASSERT(sizeof(BhFeStageParticleNode) == 0x1C, "BhFeStageParticleNode must be 0x1C bytes");
STATIC_ASSERT(offsetof(BhFeStageParticleNode, payload) == 0x08, "BhFeStageParticleNode.payload must be at 0x08");
STATIC_ASSERT(offsetof(BhFeStageParticleNode, payload.streak_seg.alpha_step) == 0x0C, "alpha_step must be at 0x0C");
STATIC_ASSERT(offsetof(BhFeStageParticleNode, payload.streak_seg.radius) == 0x0E, "radius must be at 0x0E");
STATIC_ASSERT(offsetof(BhFeStageParticleNode, payload.burst_head.mode) == 0x12, "burst_head.mode must be at 0x12");
STATIC_ASSERT(offsetof(BhFeStageParticleNode, payload.burst_head.spread) == 0x14, "burst_head.spread must be at 0x14");
STATIC_ASSERT(offsetof(BhFeStageParticleNode, payload.streak_anchor.timer) == 0x14, "streak_anchor.timer must be at 0x14");

/* Converts a 32-bit guest/segment address into a generic pointer without pointer casts. */
static void *Fe_StageAddrToPtr(u32 addr) {
    BhFeStageAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic pointer into a 32-bit address word without pointer casts. */
static u32 Fe_StagePtrToAddr(void *ptr) {
    BhFeStageAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base pointer of the frontend effect slot pool (gFeData_0272). */
static BhFeStageEffectSlot *Fe_GetStageEffectPool(void) {
    void *raw = &gFeData_0272;

    return raw;
}

/* Returns the base pointer of the frontend particle node pool (gFeData_0284). */
static BhFeStageParticleNode *Fe_GetStageParticlePool(void) {
    void *raw = &gFeData_0284;

    return raw;
}

/* Appends one 64-bit RSP/RDP command pair to the active display list cursor. */
static void Fe_StageEmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = Fe_StageAddrToPtr(gBhState_0023);
    StageAndSlotBhFeStageGfxCmdV2 *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(StageAndSlotBhFeStageGfxCmdV2);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Appends one untextured streak vertex to the active vertex buffer cursor. */
static void Fe_StageEmitStreakVtx(s16 x, s16 y, s16 z, u8 alpha) {
    void *vtx_raw = Fe_StageAddrToPtr(gBhState_0040);
    StageAndSlotBhFeStageVtxV2 *vtx = vtx_raw;

    vtx->x = x;
    vtx->y = y;
    vtx->z = z;
    vtx->flag = 0U;
    vtx->s = 0;
    vtx->t = 0;
    vtx->r = 0U;
    vtx->g = 0U;
    vtx->b = 0U;
    vtx->a = alpha;

    gBhState_0040 += (u32)sizeof(StageAndSlotBhFeStageVtxV2);
}

/* Appends one textured billboard vertex to the active vertex buffer cursor. */
static void Fe_StageEmitBillboardVtx(f32 x, f32 y, f32 z, s16 s, s16 t, const BhFeStageRgb *rgb, u8 alpha) {
    void *vtx_raw = Fe_StageAddrToPtr(gBhState_0040);
    StageAndSlotBhFeStageVtxV2 *vtx = vtx_raw;

    vtx->x = (s16)(s32)x;
    vtx->y = (s16)(s32)y;
    vtx->z = (s16)(s32)z;
    vtx->flag = 0U;
    vtx->s = s;
    vtx->t = t;
    vtx->r = rgb->r;
    vtx->g = rgb->g;
    vtx->b = rgb->b;
    vtx->a = alpha;

    gBhState_0040 += (u32)sizeof(StageAndSlotBhFeStageVtxV2);
}

/* Appends one colored 3D line vertex to the active vertex buffer cursor. */
static void Fe_StageEmitLineVtx(s16 x, s16 y, s16 z, const BhFeBurstHeadData *head, u8 alpha) {
    void *vtx_raw = Fe_StageAddrToPtr(gBhState_0040);
    StageAndSlotBhFeStageVtxV2 *vtx = vtx_raw;

    vtx->x = x;
    vtx->y = y;
    vtx->z = z;
    vtx->flag = 0U;
    vtx->s = 0;
    vtx->t = 0;
    vtx->r = head->r;
    vtx->g = head->g;
    vtx->b = head->b;
    vtx->a = alpha;

    gBhState_0040 += (u32)sizeof(StageAndSlotBhFeStageVtxV2);
}

/* Generates a signed random unit-axis jitter offset around base_val. */
static f32 Fe_RandJitterAxis(u8 jitter_scale, f32 base_val) {
    f32 delta = (f32)((f64)(f32)(Core_Routine_037() % (s32)jitter_scale) / 255.0);

    if ((Core_Routine_037() % 21) < 0x0A) {
        delta = 0.0f - delta;
    }
    return base_val + delta;
}

/* Conditionally rolls a random byte when (rand % trigger_mod) == 1. */
static s8 Fe_RandTriggerMod(s32 trigger_mod, s32 value_mod) {
    if ((Core_Routine_037() % trigger_mod) == 1) {
        return (s8)(Core_Routine_037() % value_mod);
    }
    return 0;
}

u8 Fe_Task_142(s16 start_x, s16 start_y, s16 start_z, s16 end_x, s16 end_y, s16 end_z, s16 duration, s16 scale) {
    BhFeStageEffectSlot *effects = Fe_GetStageEffectPool();
    BhFeStageParticleNode *nodes = Fe_GetStageParticlePool();
    u8 effect_idx = Fe_Task_132(0);
    s16 node_idx = 0;

    if (effect_idx != BH_FE_EFFECT_SLOT_NONE) {
        node_idx = Fe_Task_134(effect_idx);
        if (node_idx == BH_FE_PARTICLE_ALLOC_FAILED) {
            Fe_Task_133(effect_idx);
        } else {
            BhFeStageParticleNode *anchor = &nodes[node_idx];
            s32 seg_idx;

            effects[effect_idx].anchor_idx = node_idx;
            anchor->param_02 = scale;
            anchor->payload.streak_anchor.x = start_x;
            anchor->payload.streak_anchor.y = start_y;
            anchor->payload.streak_anchor.z = start_z;
            anchor->payload.streak_anchor.vx = (s16)((s32)(end_x - start_x) / duration);
            anchor->payload.streak_anchor.vy = (s16)((s32)(end_y - start_y) / duration);
            anchor->payload.streak_anchor.vz = (s16)((s32)(end_z - start_z) / duration);
            anchor->payload.streak_anchor.timer = duration;

            for (seg_idx = 0; seg_idx < BH_FE_STREAK_INIT_SEGMENTS; seg_idx++) {
                Fe_Task_141((s32)effect_idx, (u8)(Core_Routine_037() % BH_FE_STREAK_RAND_RANGE));
            }
        }
    }

    return (u8)(node_idx & 0xFF);
}

void Fe_Task_143(s32 slot_id) {
    u8 effect_idx = (u8)(slot_id & 0xFF);
    BhFeStageEffectSlot *effects = Fe_GetStageEffectPool();
    BhFeStageParticleNode *nodes = Fe_GetStageParticlePool();
    s16 node_idx = nodes[effects[effect_idx].anchor_idx].next;

    while ((node_idx != BH_FE_NODE_END_A) && (node_idx != BH_FE_NODE_END_B)) {
        BhFeStageParticleNode *node = &nodes[node_idx];
        BhFeStreakSegmentData *seg = &node->payload.streak_seg;

        if ((seg->alpha_step < 0) && ((s32)seg->alpha < BH_FE_STREAK_MIN_ALPHA)) {
            s16 next_idx = node->next;

            Fe_Task_137(node_idx, effect_idx);
            Fe_Task_141((s32)effect_idx, 0U);
            node_idx = next_idx;
            continue;
        }

        if (seg->interp_step > 0) {
            if ((s32)seg->interp_u < BH_FE_STREAK_INTERP_MAX) {
                seg->interp_u = (u8)(seg->interp_u + seg->interp_step);
            } else {
                seg->interp_u = 1U;
                seg->quadrant = (s8)(seg->quadrant + 1);
                if (seg->quadrant >= 4) {
                    seg->quadrant = BH_FE_QUADRANT_0;
                }
            }
        } else {
            if ((s32)seg->interp_u >= BH_FE_STREAK_INTERP_MIN) {
                seg->interp_u = (u8)(seg->interp_u + seg->interp_step);
            } else {
                seg->interp_u = BH_FE_STREAK_INTERP_MAX;
                seg->quadrant = (s8)(seg->quadrant - 1);
                if (seg->quadrant < 0) {
                    seg->quadrant = BH_FE_QUADRANT_3;
                }
            }
        }

        if ((seg->alpha_step > 0) && ((s32)seg->alpha >= BH_FE_STREAK_MAX_ALPHA)) {
            seg->alpha_step = (s8)(-seg->alpha_step);
        }

        seg->alpha = (u8)(seg->alpha + seg->alpha_step);
        seg->radius = (s16)(seg->radius + seg->radius_step);

        if (seg->radius_step > 0) {
            if (seg->radius >= BH_FE_STREAK_MAX_RADIUS) {
                seg->radius_step = (s8)(-seg->radius_step);
            }
        } else if (seg->radius < BH_FE_STREAK_MIN_RADIUS) {
            seg->radius_step = (s8)(-seg->radius_step);
        }

        node_idx = node->next;
    }
}

void Fe_Task_144(u8 slot_id) {
    BhFeStageEffectSlot *effects = Fe_GetStageEffectPool();
    BhFeStageParticleNode *nodes = Fe_GetStageParticlePool();
    BhFeStreakAnchorData *anchor = &nodes[effects[slot_id].anchor_idx].payload.streak_anchor;

    anchor->timer = (s16)(anchor->timer - 1);
    if (anchor->timer == 0) {
        Fe_Task_140(slot_id);
        Fe_Task_133(slot_id);
        return;
    }

    anchor->x = (s16)(anchor->x + anchor->vx);
    anchor->y = (s16)(anchor->y + anchor->vy);
    anchor->z = (s16)(anchor->z + anchor->vz);
}

void Fe_Task_145(s32 slot_id) {
    u8 effect_idx = (u8)(slot_id & 0xFF);
    BhFeStageEffectSlot *effect = &Fe_GetStageEffectPool()[effect_idx];
    BhFeStageParticleNode *nodes = Fe_GetStageParticlePool();
    BhFeStageParticleNode *anchor = &nodes[effect->anchor_idx];
    void *axes_raw = &gFeData_0256;
    BhFeStageBillboardAxes *axes = axes_raw;
    void *cam_raw = &gFeData_0263;
    const Vec3f *cam = cam_raw;
    BhFeStageRgb streak_rgb;
    Vec3f anchor_pos;
    Vec3f scaled_right;
    Vec3f scaled_up;
    Vec3f pt_a;
    Vec3f pt_b;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 cam_dist;
    s8 remaining;

    remaining = (s8)(effect->count - 1);
    if ((gFeData_0248 == 1U) || (gFeData_0249 != 0U)) {
        streak_rgb.r = 0x82U;
        streak_rgb.g = 0xC8U;
        streak_rgb.b = 0xFFU;
    } else {
        streak_rgb.r = 0xFFU;
        streak_rgb.g = 0x9EU;
        streak_rgb.b = 0x16U;
    }

    anchor_pos.x = (f32)anchor->payload.streak_anchor.x;
    anchor_pos.y = (f32)anchor->payload.streak_anchor.y;
    anchor_pos.z = (f32)anchor->payload.streak_anchor.z;

    dx = anchor_pos.x - (cam->x * 4.0f);
    dy = anchor_pos.y - (cam->y * 4.0f);
    dz = anchor_pos.z - (cam->z * 4.0f);
    cam_dist = sqrtf((dx * dx) + (dy * dy) + (dz * dz));

    Fe_StageEmitGfxCmd(BH_FE_DL_G_RDPPIPESYNC, 0U);
    Fe_StageEmitGfxCmd(BH_FE_DL_G_CLRGEOM, 1U);
    Fe_StageEmitGfxCmd(BH_FE_DL_G_SETOTHERMODE_L, BH_FE_DL_RMODE_STREAK_DRAW);
    Fe_StageEmitGfxCmd(BH_FE_DL_G_SETCOMBINE_SOLID_HI, BH_FE_DL_G_SETCOMBINE_SOLID_LO);
    Fe_StageEmitGfxCmd(
        BH_FE_DL_G_SETPRIMCOLOR,
        ((u32)streak_rgb.r << 24) | ((u32)streak_rgb.g << 16) | ((u32)streak_rgb.b << 8)
    );
    Fe_StageEmitGfxCmd(BH_FE_DL_G_RDPPIPESYNC, 0U);

    if ((s32)remaining > 0) {
        BhFeStageParticleNode *cur = anchor;
        f64 dist_factor = (f64)(f32)((f64)(cam_dist / 4.0f) + BH_FE_STREAK_DIST_BIAS);

        do {
            BhFeStreakSegmentData *seg;
            f32 radius_scale;
            f32 u0;
            f32 u1;
            f32 span_x;
            f32 span_y;
            f32 span_z;
            f32 v1_x;
            f32 v1_y;
            f32 v1_z;
            f32 v2_x;
            f32 v2_y;
            f32 v2_z;
            u8 head_alpha;
            u8 tail_alpha;

            cur = &nodes[cur->next];
            seg = &cur->payload.streak_seg;

            radius_scale = (f32)(dist_factor * ((f64)(f32)seg->radius * BH_FE_STREAK_RADIUS_SCALE));
            Fe_Task_129(radius_scale, &axes->right.x, &scaled_right.x);
            Fe_Task_129(radius_scale, &axes->up.x, &scaled_up.x);

            u0 = (f32)seg->interp_u / BH_FE_STREAK_INTERP_SCALE;
            u1 = (f32)(seg->interp_u + BH_FE_STREAK_INTERP_WIDTH) / BH_FE_STREAK_INTERP_SCALE;

            switch (seg->quadrant) {
            case BH_FE_QUADRANT_0:
                Fe_Task_128(&anchor_pos.x, &scaled_right.x, &pt_a.x);
                Fe_Task_128(&anchor_pos.x, &scaled_up.x, &pt_b.x);
                break;
            case BH_FE_QUADRANT_1:
                Fe_Task_128(&anchor_pos.x, &scaled_up.x, &pt_a.x);
                Fe_Task_127(&anchor_pos.x, &scaled_right.x, &pt_b.x);
                break;
            case BH_FE_QUADRANT_2:
                Fe_Task_127(&anchor_pos.x, &scaled_right.x, &pt_a.x);
                Fe_Task_127(&anchor_pos.x, &scaled_up.x, &pt_b.x);
                break;
            default:
                Fe_Task_127(&anchor_pos.x, &scaled_up.x, &pt_a.x);
                Fe_Task_128(&anchor_pos.x, &scaled_right.x, &pt_b.x);
                break;
            }

            span_x = pt_b.x - pt_a.x;
            span_y = pt_b.y - pt_a.y;
            span_z = pt_b.z - pt_a.z;

            v2_x = (span_x * u0) + pt_a.x;
            v2_y = (span_y * u0) + pt_a.y;
            v2_z = (span_z * u0) + pt_a.z;

            v1_x = (span_x * u1) + pt_a.x;
            v1_y = (span_y * u1) + pt_a.y;
            v1_z = (span_z * u1) + pt_a.z;

            if (gFeData_0247 != 0U) {
                head_alpha = (u8)(s32)(((f32)(seg->alpha * gFeData_0251)) / 255.0f);
                tail_alpha = (u8)(s32)(((f32)(gFeData_0251 * BH_FE_STREAK_TAIL_ALPHA)) / 255.0f);
            } else {
                head_alpha = seg->alpha;
                tail_alpha = BH_FE_STREAK_TAIL_ALPHA;
            }

            Fe_StageEmitStreakVtx((s16)(s32)anchor_pos.x, (s16)(s32)anchor_pos.y, (s16)(s32)anchor_pos.z, head_alpha);
            Fe_StageEmitStreakVtx((s16)(s32)v1_x, (s16)(s32)v1_y, (s16)(s32)v1_z, tail_alpha);
            Fe_StageEmitStreakVtx((s16)(s32)v2_x, (s16)(s32)v2_y, (s16)(s32)v2_z, tail_alpha);

            Fe_StageEmitGfxCmd(BH_FE_DL_G_RDPPIPESYNC, 0U);
            Fe_StageEmitGfxCmd(
                BH_FE_DL_G_VTX_3,
                (gBhState_0040 - (u32)(3 * (s32)sizeof(StageAndSlotBhFeStageVtxV2))) & BH_FE_PHYS_ADDR_MASK
            );
            Fe_StageEmitGfxCmd(BH_FE_DL_G_TRI1_STREAK, BH_FE_DL_G_TRI1_STREAK_LO);

            remaining = (s8)((remaining - 1) & 0xFF);
        } while (remaining > 0);
    }

    Fe_StageEmitGfxCmd(BH_FE_DL_G_RDPPIPESYNC, 0U);
    Fe_StageEmitGfxCmd(BH_FE_DL_G_SETCOMBINE_TEX_HI, BH_FE_DL_G_SETCOMBINE_TEX_LO);
    Fe_StageEmitGfxCmd(BH_FE_DL_G_SETTIMG_I4, Fe_StagePtrToAddr(gRspSegment_0034) & BH_FE_PHYS_ADDR_MASK);
    Fe_StageEmitGfxCmd(BH_FE_DL_G_SETTILE_LOAD_I4, BH_FE_DL_G_SETTILE_LOAD_CFG);
    Fe_StageEmitGfxCmd(BH_FE_DL_G_RDPLOADSYNC, 0U);
    Fe_StageEmitGfxCmd(BH_FE_DL_G_LOADBLOCK, BH_FE_DL_G_LOADBLOCK_32X32);
    Fe_StageEmitGfxCmd(BH_FE_DL_G_RDPPIPESYNC, 0U);
    Fe_StageEmitGfxCmd(BH_FE_DL_G_SETTILE_DRAW_I4, BH_FE_DL_G_SETTILE_DRAW_CFG);
    Fe_StageEmitGfxCmd(BH_FE_DL_G_SETTILESIZE, BH_FE_DL_G_SETTILESIZE_32X32);

    Fe_Task_146(&anchor_pos.x, &streak_rgb.r, &gFeData_0259, (u16)anchor->param_02, gFeData_0251);

    Fe_StageEmitGfxCmd(BH_FE_DL_G_RDPPIPESYNC, 0U);
    Fe_StageEmitGfxCmd(BH_FE_DL_G_SETGEOM, 1U);
    Fe_StageEmitGfxCmd(BH_FE_DL_G_SETOTHERMODE_L, BH_FE_DL_RMODE_STREAK_END);
    Fe_StageEmitGfxCmd(BH_FE_DL_G_RDPPIPESYNC, 0U);
}

void Fe_Task_146(f32 *center_ptr, u8 *outer_rgb_ptr, void *center_rgb_ptr, u16 size, u8 alpha) {
    void *center_vec_raw = center_ptr;
    const Vec3f *center = center_vec_raw;
    void *outer_raw = outer_rgb_ptr;
    const BhFeStageRgb *outer_rgb = outer_raw;
    const BhFeStageRgb *center_rgb = center_rgb_ptr;
    void *axes_raw = &gFeData_0256;
    const BhFeStageBillboardAxes *axes = axes_raw;
    f32 scale = (f32)(size & 0xFFFF);
    f32 rx = scale * axes->right.x;
    f32 ry = scale * axes->right.y;
    f32 rz = scale * axes->right.z;
    f32 ux = scale * axes->up.x;
    f32 uy = scale * axes->up.y;
    f32 uz = scale * axes->up.z;

    Fe_StageEmitBillboardVtx(center->x + rx, center->y + ry, center->z + rz, 0, 0, outer_rgb, alpha);
    Fe_StageEmitBillboardVtx(center->x + ux, center->y + uy, center->z + uz, 0x800, 0, outer_rgb, alpha);
    Fe_StageEmitBillboardVtx(center->x - rx, center->y - ry, center->z - rz, 0x800, 0x800, outer_rgb, alpha);
    Fe_StageEmitBillboardVtx(center->x - ux, center->y - uy, center->z - uz, 0, 0x800, outer_rgb, alpha);
    Fe_StageEmitBillboardVtx(center->x, center->y, center->z, 0x400, 0x400, center_rgb, alpha);

    Fe_StageEmitGfxCmd(
        BH_FE_DL_G_VTX_5,
        (gBhState_0040 - (u32)(5 * (s32)sizeof(StageAndSlotBhFeStageVtxV2))) & BH_FE_PHYS_ADDR_MASK
    );
    Fe_StageEmitGfxCmd(BH_FE_DL_G_TRI2_QUAD_HI, BH_FE_DL_G_TRI2_QUAD_LO);
    Fe_StageEmitGfxCmd(BH_FE_DL_G_TRI2_QUAD2_HI, BH_FE_DL_G_TRI2_QUAD2_LO);
}

void Fe_Task_147(s32 slot_id, f32 *dir_ptr, u8 speed, u8 jitter) {
    u8 effect_idx = (u8)(slot_id & 0xFF);
    BhFeStageEffectSlot *effects = Fe_GetStageEffectPool();
    BhFeStageParticleNode *nodes = Fe_GetStageParticlePool();
    BhFeBurstHeadData *head = &nodes[effects[effect_idx].head_idx].payload.burst_head;
    s16 node_idx = Fe_Task_134(effect_idx);

    if (node_idx == BH_FE_PARTICLE_ALLOC_FAILED) {
        return;
    }

    if ((head->mode == BH_FE_BURST_MODE_1) ||
        (head->mode == BH_FE_BURST_MODE_3) ||
        (head->mode == BH_FE_BURST_MODE_4)) {
        void *dir_raw = dir_ptr;
        const Vec3f *base_dir = dir_raw;
        BhFeSparkNodeData *spark = &nodes[node_idx].payload.spark;
        Vec3f vel_dir;
        f32 speed_scale;

        spark->x = head->x;
        spark->y = head->y;
        spark->z = head->z;

        vel_dir.x = Fe_RandJitterAxis(jitter, base_dir->x);
        vel_dir.y = Fe_RandJitterAxis(jitter, base_dir->y);
        vel_dir.z = Fe_RandJitterAxis(jitter, base_dir->z);

        Fe_Task_125(&vel_dir.x, &vel_dir.x);

        speed_scale = (f32)((s32)speed / 4);
        spark->vx = (s8)(s32)(speed_scale * vel_dir.x);
        spark->vy = (s8)(s32)(speed_scale * vel_dir.y);
        spark->vz = (s8)(s32)(speed_scale * vel_dir.z);
        spark->alpha = 0xFFU;
        spark->age = 0U;
    } else {
        BhFeSparkNodeData *spark = &nodes[node_idx].payload.spark;
        s16 spread = head->spread;
        s16 off_x = (s16)((Core_Routine_037() % (s32)(spread * 2)) - spread);
        s16 off_y = (s16)((Core_Routine_037() % (s32)(spread * 2)) - spread);
        s16 off_z = (s16)((Core_Routine_037() % (s32)(spread * 2)) - spread);

        spark->x = (s16)(head->x + off_x);
        spark->y = (s16)(head->y + off_y);
        spark->z = (s16)(head->z + off_z);
        spark->vx = (s8)(-(off_x / (s32)head->life));
        spark->vy = (s8)(-(off_y / (s32)head->life));
        spark->vz = (s8)(-(off_z / (s32)head->life));
        spark->alpha = 0x0CU;
        spark->age = 0U;
    }
}

s16 Fe_Task_148(s16 count) {
    if (count >= (BH_FE_BURST_MAX_COUNT + 1)) {
        return BH_FE_BURST_MAX_COUNT;
    }
    if (count == 0) {
        return BH_FE_BURST_MIN_COUNT;
    }
    return count;
}

void Fe_Task_149(s16 x, s16 y, s16 z, s8 dir_x, s8 dir_y, s8 dir_z, u8 speed, u8 jitter, s16 count, u8 param, u8 r, u8 g, u8 b, u8 mode) {
    u8 effect_idx = Fe_Task_132(1);

    if (effect_idx != BH_FE_EFFECT_SLOT_NONE) {
        s16 head_idx = Fe_Task_134(effect_idx);

        if (head_idx == BH_FE_PARTICLE_ALLOC_FAILED) {
            Fe_Task_133(effect_idx);
            return;
        }

        {
            BhFeStageEffectSlot *effects = Fe_GetStageEffectPool();
            BhFeStageParticleNode *head_node = &Fe_GetStageParticlePool()[head_idx];
            Vec3f dir_vec;
            s16 spawn_count;
            s32 idx;

            effects[effect_idx].anchor_idx = head_idx;
            head_node->param_02 = (s16)param;
            head_node->payload.burst_head.x = x;
            head_node->payload.burst_head.y = y;
            head_node->payload.burst_head.z = z;
            head_node->payload.burst_head.r = r;
            head_node->payload.burst_head.g = g;
            head_node->payload.burst_head.b = b;
            head_node->payload.burst_head.mode = mode;

            dir_vec.x = (f32)dir_x;
            dir_vec.y = (f32)dir_y;
            dir_vec.z = (f32)dir_z;
            Fe_Task_125(&dir_vec.x, &dir_vec.x);

            spawn_count = Fe_Task_148(count);
            for (idx = 0; idx < spawn_count; idx++) {
                Fe_Task_147((s32)effect_idx, &dir_vec.x, speed, jitter);
            }
        }
    }
}

void Fe_Task_150(s16 x, s16 y, s16 z, s16 spread, u8 life, u8 count, u8 param) {
    u8 effect_idx = Fe_Task_132(1);

    if (effect_idx != BH_FE_EFFECT_SLOT_NONE) {
        s16 head_idx = Fe_Task_134(effect_idx);

        if (head_idx == BH_FE_PARTICLE_ALLOC_FAILED) {
            Fe_Task_133(effect_idx);
            return;
        }

        {
            BhFeStageEffectSlot *effects = Fe_GetStageEffectPool();
            BhFeStageParticleNode *head_node = &Fe_GetStageParticlePool()[head_idx];
            s32 spawn_count;
            s32 idx;

            effects[effect_idx].anchor_idx = head_idx;
            head_node->param_02 = (s16)param;
            head_node->payload.burst_head.x = x;
            head_node->payload.burst_head.y = y;
            head_node->payload.burst_head.z = z;
            head_node->payload.burst_head.r = 0xFFU;
            head_node->payload.burst_head.g = 0xFFU;
            head_node->payload.burst_head.b = 0xFFU;
            head_node->payload.burst_head.life = life;
            head_node->payload.burst_head.mode = BH_FE_BURST_MODE_2;
            head_node->payload.burst_head.spread = spread;

            spawn_count = (s32)Fe_Task_148((s16)count) & 0xFF;
            for (idx = 0; idx < spawn_count; idx++) {
                Fe_Task_147((s32)effect_idx, NULL, 0U, 0U);
            }
        }
    }
}

void Fe_Task_151(u8 slot_id) {
    BhFeStageEffectSlot *effect = &Fe_GetStageEffectPool()[slot_id];
    BhFeStageParticleNode *nodes = Fe_GetStageParticlePool();
    BhFeBurstHeadData *head = &nodes[effect->head_idx].payload.burst_head;
    s16 node_idx = nodes[effect->head_idx].next;

    while ((node_idx != BH_FE_NODE_END_A) && (node_idx != BH_FE_NODE_END_B)) {
        BhFeStageParticleNode *node = &nodes[node_idx];
        BhFeSparkNodeData *spark = &node->payload.spark;

        if (head->mode == BH_FE_BURST_MODE_2) {
            if (head->life == 0U) {
                Fe_Task_140(slot_id);
                Fe_Task_133(slot_id);
                return;
            }

            spark->vx = (s8)((s32)(head->x - spark->x) / (s32)head->life);
            spark->vy = (s8)((s32)(head->y - spark->y) / (s32)head->life);
            spark->vz = (s8)((s32)(head->z - spark->z) / (s32)head->life);
            spark->x = (s16)(spark->x + spark->vx);
            spark->y = (s16)(spark->y + spark->vy);
            spark->z = (s16)(spark->z + spark->vz);
            if ((s32)spark->alpha < BH_FE_SPARK_ATTRACT_MAX_ALPHA) {
                spark->alpha = (u8)(spark->alpha + BH_FE_SPARK_ATTRACT_ALPHA_STEP);
            }
            node_idx = node->next;
            continue;
        }

        if ((s32)spark->alpha < BH_FE_SPARK_MIN_ALPHA) {
            s16 next_idx;

            if ((s32)effect->count < 3) {
                Fe_Task_140(slot_id);
                Fe_Task_133(slot_id);
                return;
            }

            next_idx = node->next;
            Fe_Task_137(node_idx, slot_id);
            node_idx = next_idx;
            continue;
        }

        if (head->mode == BH_FE_BURST_MODE_4) {
            f32 rot_rad = (f32)(BH_FE_SPARK_ROT_STEP_RAD / 360.0);
            f32 s_rot = sinf(rot_rad);
            f32 c_rot = cosf(rot_rad);
            s16 rot_x = (s16)(s32)((c_rot * (f32)spark->y) + ((f32)spark->x * s_rot));
            f32 orig_x = (f32)spark->x;

            spark->z = (s16)(spark->z + spark->vz);
            spark->x = (s16)(rot_x + spark->vx);
            spark->y = (s16)((s16)(s32)(((f32)spark->y * sinf(rot_rad)) - (cosf(rot_rad) * orig_x)) + spark->vy);
        } else {
            spark->x = (s16)(spark->x + spark->vx);
            spark->z = (s16)(spark->z + spark->vz);
            spark->y = (s16)(spark->y + spark->vy);
        }

        spark->age++;
        if (spark->age >= BH_FE_SPARK_FADE_AGE) {
            spark->alpha = (u8)(spark->alpha - BH_FE_SPARK_FADE_STEP);
        }

        if ((spark->y < BH_FE_SPARK_FLOOR_Y) && (gFeData_0253 != 1U)) {
            spark->y = BH_FE_SPARK_FLOOR_Y;
            spark->vy = 0;
        }

        if ((head->mode != BH_FE_BURST_MODE_3) && (head->mode != BH_FE_BURST_MODE_4) && (gFeData_0253 != 1U)) {
            if (spark->vy >= BH_FE_SPARK_GRAVITY_LIMIT) {
                spark->vy--;
            } else {
                spark->vy = BH_FE_SPARK_GRAVITY_MIN;
            }
        }

        node_idx = node->next;
    }

    if (head->mode == BH_FE_BURST_MODE_2) {
        head->life--;
        head->r = (u8)((Core_Routine_037() % BH_FE_BURST_RGB_SPAN) + BH_FE_BURST_RGB_BASE);
        head->g = (u8)((Core_Routine_037() % BH_FE_BURST_RGB_SPAN) + BH_FE_BURST_RGB_BASE);
        head->b = (u8)((Core_Routine_037() % BH_FE_BURST_RGB_SPAN) + BH_FE_BURST_RGB_BASE);
    }
}

void Fe_Task_152(s32 slot_id) {
    u8 effect_idx = (u8)(slot_id & 0xFF);
    BhFeStageEffectSlot *effects = Fe_GetStageEffectPool();
    BhFeStageParticleNode *nodes = Fe_GetStageParticlePool();
    BhFeStageParticleNode *head_node = &nodes[effects[effect_idx].head_idx];
    const BhFeBurstHeadData *head = &head_node->payload.burst_head;
    s16 node_idx = head_node->next;
    s32 alpha_scale = (0xFF - (s32)gFeData_0202) & 0xFF;
    u8 tail_alpha;
    void *ox_raw = &gFeData_0112;
    const s16 *offset_x = ox_raw;
    void *oy_raw = &gFeData_0113;
    const s16 *offset_y = oy_raw;
    void *oz_raw = &gFeData_0114;
    const s16 *offset_z = oz_raw;
    s16 base_x = 0;
    s16 base_y = 0;
    s16 base_z = 0;

    if (gFeData_0201 == 0U) {
        alpha_scale = 0xFF;
    }

    if ((node_idx == BH_FE_NODE_END_A) || (node_idx == BH_FE_NODE_END_B)) {
        return;
    }

    tail_alpha = (u8)(s32)(((f32)(alpha_scale * BH_FE_STREAK_TAIL_ALPHA)) / 255.0f);

    if (gFeData_0247 == 1U) {
        base_x = offset_x[gFeData_0297];
        base_y = offset_y[gFeData_0297];
        base_z = offset_z[gFeData_0297];
    }

    while ((node_idx != BH_FE_NODE_END_A) && (node_idx != BH_FE_NODE_END_B)) {
        BhFeStageParticleNode *node = &nodes[node_idx];
        const BhFeSparkNodeData *spark = &node->payload.spark;
        u8 head_alpha = (u8)(s32)(((f32)(spark->alpha * alpha_scale)) / 255.0f);
        s16 px = (s16)(base_x + spark->x);
        s16 py = (s16)(base_y + spark->y);
        s16 pz = (s16)(base_z + spark->z);

        Fe_StageEmitLineVtx(px, py, pz, head, head_alpha);
        Fe_StageEmitLineVtx(
            (s16)(px - spark->vx),
            (s16)(py - spark->vy),
            (s16)(pz - spark->vz),
            head,
            tail_alpha
        );

        Fe_StageEmitGfxCmd(
            BH_FE_DL_G_VTX_2,
            (gBhState_0040 - (u32)(2 * (s32)sizeof(StageAndSlotBhFeStageVtxV2))) & BH_FE_PHYS_ADDR_MASK
        );
        Fe_StageEmitGfxCmd(BH_FE_DL_G_LINE3D, BH_FE_DL_G_LINE3D_LO);
        Fe_StageEmitGfxCmd(BH_FE_DL_G_RDPPIPESYNC, 0U);

        node_idx = node->next;
    }
}

s16 Fe_Task_153(s16 x, s16 y, s16 z, u16 size, void *color_data, u8 mode_flag) {
    s16 node0_idx = Fe_Task_135(BH_FE_BURST_TUPLE_SLOT);

    if (node0_idx != BH_FE_PARTICLE_ALLOC_FAILED) {
        BhFeStageParticleNode *nodes = Fe_GetStageParticlePool();
        BhFeStageParticleNode *node0 = &nodes[node0_idx];
        BhFeStageParticleNode *node1 = &nodes[node0->next];
        BhFeStageParticleNode *node2 = &nodes[node1->next];
        u8 generated_colors[BH_FE_BURST_COLOR_BYTES];
        const u8 *src_colors;
        s32 idx;

        node0->param_02 = (s16)size;

        if (color_data == NULL) {
            Fe_Task_205(generated_colors);
            src_colors = generated_colors;
        } else {
            src_colors = color_data;
        }

        for (idx = 0; idx < 6; idx++) {
            node0->payload.tuple0.color_a[idx] = src_colors[idx];
            node1->payload.tuple1.color_b[idx] = src_colors[idx + 6];
        }

        node0->payload.tuple0.x = x;
        node0->payload.tuple0.y = y;
        node0->payload.tuple0.z = z;
        node0->payload.tuple0.age = 0U;

        node1->payload.tuple1.phase = (s8)(Core_Routine_037() % 16);
        node1->payload.tuple1.slot_0F = 0;
        node1->payload.tuple1.spin_flag = (s8)(Core_Routine_037() % 256);
        node1->payload.tuple1.alpha_hi = 0xFFU;
        node1->payload.tuple1.alpha_lo = 0xFFU;

        if ((u16)size < BH_FE_TUPLE_SPEED_FAST_THRESH) {
            node1->payload.tuple1.speed_tier = 3U;
        } else if ((u16)size < BH_FE_TUPLE_SPEED_MED_THRESH) {
            node1->payload.tuple1.speed_tier = 2U;
        } else {
            node1->payload.tuple1.speed_tier = 1U;
        }

        node2->payload.tuple2.radius = 0;
        node2->payload.tuple2.drift_x = Fe_RandTriggerMod(3, 40);
        node2->payload.tuple2.drift_y = Fe_RandTriggerMod(3, 40);
        node2->payload.tuple2.drift_z = Fe_RandTriggerMod(3, 40);
        node2->payload.tuple2.vel_x = Fe_RandTriggerMod(2, 7);
        node2->payload.tuple2.vel_y = Fe_RandTriggerMod(2, 7);
        node2->payload.tuple2.vel_z = Fe_RandTriggerMod(2, 7);
        node2->payload.tuple2.mode_flag = mode_flag;

        if (mode_flag == 1U) {
            node2->payload.tuple2.drift_x = 0;
            node2->payload.tuple2.drift_y = 0;
            node2->payload.tuple2.drift_z = 0;
            node2->payload.tuple2.vel_x = 0x14;
            node2->payload.tuple2.vel_y = 0;
            node2->payload.tuple2.vel_z = 0;
            node1->payload.tuple1.spin_flag = 0;
        }
    }

    return node0_idx;
}
