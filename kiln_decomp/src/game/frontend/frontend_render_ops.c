/* Frontend particle emitter updates, ribbon trail tessellation, spark lines, and billboard quad display list builders. */
#include "game_api.h"
#include "frontend/frontend_render_ops.h"

STATIC_ASSERT(sizeof(BhFeRenderGfxCmd) == 8, "BhFeRenderGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhFeRenderVtx) == 0x10, "BhFeRenderVtx must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhFeRenderBillboardAxes) == 0x18, "BhFeRenderBillboardAxes must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhFeRenderEmitterSlot) == 0x0C, "BhFeRenderEmitterSlot must be 0x0C bytes");
STATIC_ASSERT(offsetof(BhFeRenderEmitterSlot, head_node) == 0x06, "BhFeRenderEmitterSlot.head_node must be at 0x06");
STATIC_ASSERT(sizeof(BhFeRenderParticleNode) == 0x1C, "BhFeRenderParticleNode must be 0x1C bytes");
STATIC_ASSERT(offsetof(BhFeRenderParticleNode, next) == 0x04, "BhFeRenderParticleNode.next must be at 0x04");
STATIC_ASSERT(offsetof(BhFeRenderParticleNode, attr) == 0x0E, "BhFeRenderParticleNode.attr must be at 0x0E");
STATIC_ASSERT(offsetof(BhFeRenderParticleNode, vx) == 0x12, "BhFeRenderParticleNode.vx must be at 0x12");
STATIC_ASSERT(offsetof(BhFeRenderParticleNode, life) == 0x18, "BhFeRenderParticleNode.life must be at 0x18");
STATIC_ASSERT(sizeof(BhFeRenderMarker) == 0x14, "BhFeRenderMarker must be 0x14 bytes");
STATIC_ASSERT(offsetof(BhFeRenderMarker, active_timer) == 0x0A, "BhFeRenderMarker.active_timer must be at 0x0A");

/* Converts a 32-bit guest/segment address into a generic pointer without pointer casts. */
static void *Fe_RenderAddrToPtr(u32 addr) {
    BhFeRenderAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic pointer into a 32-bit address word without pointer casts. */
static u32 Fe_RenderPtrToAddr(void *ptr) {
    BhFeRenderAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base pointer to the 150-entry frontend emitter table. */
static BhFeRenderEmitterSlot *Fe_GetRenderEmitters(void) {
    void *emitters_raw = &gFeData_0272;

    return emitters_raw;
}

/* Returns the base pointer to the 450-entry frontend particle node pool. */
static BhFeRenderParticleNode *Fe_GetRenderNodes(void) {
    void *nodes_raw = &gFeData_0284;

    return nodes_raw;
}

/* Appends one 64-bit RSP/RDP command pair to the active display list cursor. */
static void Fe_RenderEmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = Fe_RenderAddrToPtr(gBhState_0023);
    BhFeRenderGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhFeRenderGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Writes one 16-byte RSP vertex at gBhState_0040 and advances the vertex cursor. */
static void Fe_RenderPushVtx(s16 x, s16 y, s16 z, s16 s, s16 t, u8 r, u8 g, u8 b, u8 a) {
    void *vtx_raw = Fe_RenderAddrToPtr(gBhState_0040);
    BhFeRenderVtx *vtx = vtx_raw;

    vtx->x = x;
    vtx->y = y;
    vtx->z = z;
    vtx->flag = 0U;
    vtx->s = s;
    vtx->t = t;
    vtx->r = r;
    vtx->g = g;
    vtx->b = b;
    vtx->a = a;
    gBhState_0040 += (u32)sizeof(BhFeRenderVtx);
}

/* Emits 4 quad vertices and draws them as two triangles using gFeData_0268..gFeData_0271. */
static void Fe_RenderEmitTexturedQuad(const Vec3f *v0, const Vec3f *v1, const Vec3f *v2, const Vec3f *v3) {
    void *color_raw = Fe_RenderAddrToPtr(gFeData_0268);
    const BhFeRenderRgb *color = color_raw;
    s16 u_max = (s16)(gFeData_0270 << BH_FE_RENDER_UV_SHIFT);
    s16 v_max = (s16)(gFeData_0271 << BH_FE_RENDER_UV_SHIFT);
    u8 alpha = gFeData_0269;

    Fe_RenderPushVtx((s16)(s32)v0->x, (s16)(s32)v0->y, (s16)(s32)v0->z, 0, 0, color->r, color->g, color->b, alpha);
    Fe_RenderPushVtx((s16)(s32)v1->x, (s16)(s32)v1->y, (s16)(s32)v1->z, u_max, 0, color->r, color->g, color->b, alpha);
    Fe_RenderPushVtx((s16)(s32)v2->x, (s16)(s32)v2->y, (s16)(s32)v2->z, u_max, v_max, color->r, color->g, color->b, alpha);
    Fe_RenderPushVtx((s16)(s32)v3->x, (s16)(s32)v3->y, (s16)(s32)v3->z, 0, v_max, color->r, color->g, color->b, alpha);

    Fe_RenderEmitGfxCmd(
        BH_FE_RENDER_GFX_VTX_4,
        (gBhState_0040 - BH_FE_RENDER_VTX_QUAD_BYTES) & BH_FE_RENDER_PHYS_ADDR_MASK
    );
    Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_TRI2, BH_FE_RENDER_GFX_TRI2_QUAD);
}

/* Emits a camera-aligned billboard quad around center using two half-extent basis vectors. */
static void Fe_RenderEmitBillboardQuad(const Vec3f *center, const Vec3f *axis_a, const Vec3f *axis_b) {
    Vec3f v0;
    Vec3f v1;
    Vec3f v2;
    Vec3f v3;

    v0.x = center->x + axis_a->x;
    v0.y = center->y + axis_a->y;
    v0.z = center->z + axis_a->z;

    v1.x = center->x + axis_b->x;
    v1.y = center->y + axis_b->y;
    v1.z = center->z + axis_b->z;

    v2.x = center->x - axis_a->x;
    v2.y = center->y - axis_a->y;
    v2.z = center->z - axis_a->z;

    v3.x = center->x - axis_b->x;
    v3.y = center->y - axis_b->y;
    v3.z = center->z - axis_b->z;

    Fe_RenderEmitTexturedQuad(&v0, &v1, &v2, &v3);
}

/* Computes one randomized ribbon half-width offset along a single axis. */
static f32 Fe_RandomTrailSpread(u8 compact_mode) {
    f32 offset;

    if (compact_mode == 1U) {
        return (f32)(((Core_Routine_037() % 4) * 2) + BH_FE_RENDER_TRAIL_SPREAD_BASE);
    }

    offset = (f32)(((Core_Routine_037() % 5) * 4) + BH_FE_RENDER_TRAIL_SPREAD_BASE);
    if ((Core_Routine_037() % 11) < 6) {
        offset = -offset;
    }
    return offset;
}

/* Builds opposing pos/neg half-width endpoint vectors around a particle node's position. */
static void Fe_SampleTrailEndpoints(const BhFeRenderParticleNode *node, u8 compact_mode, Vec3f *out_pos, Vec3f *out_neg) {
    f32 dx = Fe_RandomTrailSpread(compact_mode);
    f32 dy = Fe_RandomTrailSpread(compact_mode);
    f32 dz = Fe_RandomTrailSpread(compact_mode);
    f32 nx = (f32)node->x;
    f32 ny = (f32)node->y;
    f32 nz = (f32)node->z;

    out_pos->x = nx + dx;
    out_neg->x = nx - dx;
    out_pos->y = ny + dy;
    out_neg->y = ny - dy;
    out_pos->z = nz + dz;
    out_neg->z = nz - dz;
}

void Fe_Task_180(u8 slot_idx) {
    BhFeRenderEmitterSlot *emitters = Fe_GetRenderEmitters();

    if ((slot_idx != BH_FE_RENDER_EMITTER_NONE) &&
        (emitters[slot_idx].kind == BH_FE_FX_KIND_RIBBON)) {
        Fe_Task_140(slot_idx);
        Fe_Task_133(slot_idx);
    }
}

void Fe_Task_181(u8 slot_idx) {
    BhFeRenderEmitterSlot *emitters = Fe_GetRenderEmitters();
    BhFeRenderParticleNode *nodes = Fe_GetRenderNodes();
    s16 node_idx = emitters[slot_idx].head_node;

    while ((node_idx != BH_FE_RENDER_NODE_END_A) && (node_idx != BH_FE_RENDER_NODE_END_B)) {
        BhFeRenderParticleNode *node = &nodes[node_idx];

        if (node->attr.delay != -1) {
            if (node->attr.delay == 0) {
                Fe_Task_140(slot_idx);
                Fe_Task_133(slot_idx);
                return;
            }
            node->attr.delay -= 1;
        }
        node_idx = node->next;
    }
}

void Fe_Task_182(s32 slot_idx) {
    BhFeRenderEmitterSlot *emitters = Fe_GetRenderEmitters();
    BhFeRenderParticleNode *nodes = Fe_GetRenderNodes();
    Vec3f cur_pos = { 0.0f, 0.0f, 0.0f };
    Vec3f cur_neg = { 0.0f, 0.0f, 0.0f };
    s16 node_idx = emitters[(u8)slot_idx].head_node;
    u8 tint_choice;
    u8 color_r;
    u8 color_g;
    u8 color_b;

    Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_RDPPIPESYNC, 0U);
    Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_SETCOMBINE_TRAIL, BH_FE_RENDER_GFX_SETCOMBINE_LO);
    Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_RDPPIPESYNC, 0U);

    tint_choice = (u8)(Core_Routine_037() % BH_FE_RENDER_TINT_MODULO);
    if (tint_choice == BH_FE_RENDER_TINT_GREEN) {
        color_r = BH_FE_RENDER_TINT_DIM_CHANNEL;
        color_g = BH_FE_RENDER_TINT_FULL_CHANNEL;
        color_b = BH_FE_RENDER_TINT_DIM_CHANNEL;
    } else if (tint_choice == BH_FE_RENDER_TINT_BLUE) {
        color_r = BH_FE_RENDER_TINT_DIM_CHANNEL;
        color_g = BH_FE_RENDER_TINT_DIM_CHANNEL;
        color_b = BH_FE_RENDER_TINT_FULL_CHANNEL;
    } else {
        color_r = BH_FE_RENDER_TINT_FULL_CHANNEL;
        color_g = BH_FE_RENDER_TINT_FULL_CHANNEL;
        color_b = BH_FE_RENDER_TINT_FULL_CHANNEL;
    }

    if ((node_idx != BH_FE_RENDER_NODE_END_A) && (node_idx != BH_FE_RENDER_NODE_END_B)) {
        Fe_SampleTrailEndpoints(&nodes[node_idx], gFeData_0246, &cur_pos, &cur_neg);
    }

    while ((node_idx != BH_FE_RENDER_NODE_END_A) && (node_idx != BH_FE_RENDER_NODE_END_B)) {
        s16 next_idx = nodes[node_idx].next;

        if (next_idx != BH_FE_RENDER_NODE_END_A) {
            u8 tex_variant = 0U;
            u32 tex_addr;
            Vec3f next_pos;
            Vec3f next_neg;
            s16 v2_t;

            Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_RDPPIPESYNC, 0U);
            if (gFeData_0246 != 1U) {
                tex_variant = (u8)(Core_Routine_037() % BH_FE_RENDER_TRAIL_VARIANTS);
            }
            tex_addr = (Fe_RenderPtrToAddr(gRspSegment_0033) +
                        ((u32)tex_variant << BH_FE_RENDER_TRAIL_TEX_STRIDE)) &
                       BH_FE_RENDER_PHYS_ADDR_MASK;

            Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_SETTIMG_IA8, tex_addr);
            Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_SETTILE_LOAD_IA8, BH_FE_RENDER_GFX_SETTILE_LOAD_CFG);
            Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_RDPLOADSYNC, 0U);
            Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_LOADBLOCK, BH_FE_RENDER_GFX_LOADBLOCK_32X32);
            Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_RDPPIPESYNC, 0U);
            Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_SETTILE_DRAW_IA8, BH_FE_RENDER_GFX_SETTILE_DRAW_CFG);
            Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_SETTILESIZE, BH_FE_RENDER_GFX_TILESIZE_32X32);
            Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_RDPPIPESYNC, 0U);

            Fe_RenderPushVtx(
                (s16)(s32)cur_pos.x,
                (s16)(s32)cur_pos.y,
                (s16)(s32)cur_pos.z,
                0,
                0,
                color_r,
                color_g,
                color_b,
                BH_FE_RENDER_ALPHA_OPAQUE
            );
            Fe_RenderPushVtx(
                (s16)(s32)cur_neg.x,
                (s16)(s32)cur_neg.y,
                (s16)(s32)cur_neg.z,
                0,
                BH_FE_RENDER_TEX_TILE_UNIT,
                color_r,
                color_g,
                color_b,
                BH_FE_RENDER_ALPHA_OPAQUE
            );

            Fe_SampleTrailEndpoints(&nodes[next_idx], gFeData_0246, &next_pos, &next_neg);
            v2_t = (gFeData_0246 == 1U) ? 0 : BH_FE_RENDER_TEX_TILE_UNIT;

            Fe_RenderPushVtx(
                (s16)(s32)next_pos.x,
                (s16)(s32)next_pos.y,
                (s16)(s32)next_pos.z,
                BH_FE_RENDER_TEX_TILE_UNIT,
                v2_t,
                color_r,
                color_g,
                color_b,
                BH_FE_RENDER_ALPHA_TRAIL_TAIL
            );
            Fe_RenderPushVtx(
                (s16)(s32)next_neg.x,
                (s16)(s32)next_neg.y,
                (s16)(s32)next_neg.z,
                BH_FE_RENDER_TEX_TILE_UNIT,
                0,
                color_r,
                color_g,
                color_b,
                BH_FE_RENDER_ALPHA_TRAIL_TAIL
            );

            Fe_RenderEmitGfxCmd(
                BH_FE_RENDER_GFX_VTX_4,
                (gBhState_0040 - BH_FE_RENDER_VTX_QUAD_BYTES) & BH_FE_RENDER_PHYS_ADDR_MASK
            );
            Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_TRI2, BH_FE_RENDER_GFX_TRI2_RIBBON);

            cur_pos = next_neg;
            cur_neg = next_pos;
        }

        node_idx = next_idx;
    }
}

void Fe_Task_183(s16 x, s16 y, s16 z, u8 r, u8 g, u8 b, s16 vx, s16 vy, s16 vz, u8 life) {
    s16 node_idx = Fe_Task_134((u8)BH_FE_RENDER_SPARK_SLOT_ID);

    if (node_idx != BH_FE_RENDER_ALLOC_FAILED) {
        BhFeRenderParticleNode *nodes = Fe_GetRenderNodes();
        BhFeRenderParticleNode *node = &nodes[node_idx];

        node->x = x;
        node->param_02 = BH_FE_RENDER_SPARK_DEFAULT_PARAM;
        node->y = y;
        node->z = z;
        node->vx = vx;
        node->vy = vy;
        node->vz = vz;
        node->attr.color.r = r;
        node->attr.color.g = g;
        node->attr.color.b = b;
        node->life = life;
    }
}

void Fe_Task_184(void) {
    BhFeRenderParticleNode *nodes = Fe_GetRenderNodes();
    s16 node_idx = gFeData_0276;

    while ((node_idx != BH_FE_RENDER_NODE_END_A) && (node_idx != BH_FE_RENDER_NODE_END_B)) {
        BhFeRenderParticleNode *node = &nodes[node_idx];
        s16 next_idx = node->next;

        if (node->life > 0U) {
            node->life -= 1U;
            node->x = (s16)(node->x + node->vx);
            node->y = (s16)(node->y + node->vy);
            node->z = (s16)(node->z + node->vz);
        } else {
            Fe_Task_137(node_idx, (u8)BH_FE_RENDER_SPARK_SLOT_ID);
        }
        node_idx = next_idx;
    }
}

void Fe_Task_185(void) {
    BhFeRenderParticleNode *nodes = Fe_GetRenderNodes();
    s16 node_idx = gFeData_0276;

    Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_RDPPIPESYNC, 0U);

    while ((node_idx != BH_FE_RENDER_NODE_END_B) && (node_idx != BH_FE_RENDER_NODE_END_A)) {
        BhFeRenderParticleNode *node = &nodes[node_idx];
        s32 trail_scale = (gFeData_0246 == 1U) ? 3 : 2;
        s16 tail_x = (s16)(node->x - (node->vx * trail_scale));
        s16 tail_y = (s16)(node->y - (node->vy * trail_scale));
        s16 tail_z = (s16)(node->z - (node->vz * trail_scale));
        u8 r = node->attr.color.r;
        u8 g = node->attr.color.g;
        u8 b = node->attr.color.b;

        Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_RDPPIPESYNC, 0U);
        Fe_RenderPushVtx(node->x, node->y, node->z, 0, 0, r, g, b, BH_FE_RENDER_ALPHA_OPAQUE);
        Fe_RenderPushVtx(
            tail_x,
            tail_y,
            tail_z,
            BH_FE_RENDER_TEX_TILE_UNIT,
            BH_FE_RENDER_TEX_TILE_UNIT,
            r,
            g,
            b,
            BH_FE_RENDER_ALPHA_SPARK_TAIL
        );

        Fe_RenderEmitGfxCmd(
            BH_FE_RENDER_GFX_VTX_2,
            (gBhState_0040 - BH_FE_RENDER_VTX_LINE_BYTES) & BH_FE_RENDER_PHYS_ADDR_MASK
        );
        Fe_RenderEmitGfxCmd(
            BH_FE_RENDER_GFX_LINE3D,
            (gFeData_0246 == 1U) ? BH_FE_RENDER_GFX_LINE_THIN : BH_FE_RENDER_GFX_LINE_WIDE
        );

        node_idx = node->next;
    }
}

void Fe_Task_186(void) {
    BhFeRenderEmitterSlot *emitters = Fe_GetRenderEmitters();
    s32 slot_idx = 0;

    do {
        switch ((BhFeRenderEmitterKind)emitters[slot_idx].kind) {
        case BH_FE_FX_KIND_0:
            Fe_Task_143(slot_idx);
            Fe_Task_144((u8)slot_idx);
            break;
        case BH_FE_FX_KIND_1:
            Fe_Task_151((u8)slot_idx);
            break;
        case BH_FE_FX_KIND_2:
            Fe_Task_154();
            break;
        case BH_FE_FX_KIND_3:
            Fe_Task_160();
            break;
        case BH_FE_FX_KIND_4:
            Fe_Task_164(slot_idx);
            break;
        case BH_FE_FX_KIND_5:
            Fe_Task_167();
            break;
        case BH_FE_FX_KIND_6:
            Fe_Task_171(slot_idx);
            break;
        case BH_FE_FX_KIND_7:
            Fe_Task_177(slot_idx);
            break;
        case BH_FE_FX_KIND_RIBBON:
            Fe_Task_181((u8)slot_idx);
            break;
        case BH_FE_FX_KIND_SPARKS:
            Fe_Task_184();
            break;
        default:
            break;
        }
        slot_idx = (slot_idx + 1) & 0xFF;
    } while (slot_idx < BH_FE_RENDER_EMITTER_COUNT);

    if (gFeData_0249 == 1U) {
        if (gFeData_0250 == 0U) {
            gFeData_0251 = (u8)(gFeData_0251 + BH_FE_RENDER_FADE_STEP);
            if (gFeData_0251 == BH_FE_RENDER_ALPHA_OPAQUE) {
                gFeData_0250 = 1U;
            }
        } else if (gFeData_0251 >= BH_FE_RENDER_FADE_MIN_DEC) {
            gFeData_0251 = (u8)(gFeData_0251 - BH_FE_RENDER_FADE_STEP);
        }
    }
}

void Fe_Task_187(void) {
    void *center_raw = &gFeData_0267;
    const Vec3f *center = center_raw;
    f32 half = gFeFlt_0038;
    Vec3f v0;
    Vec3f v1;
    Vec3f v2;
    Vec3f v3;

    v0.x = center->x + half;
    v0.y = center->y;
    v0.z = center->z + half;

    v1.x = center->x - half;
    v1.y = center->y;
    v1.z = center->z + half;

    v2.x = center->x - half;
    v2.y = center->y;
    v2.z = center->z - half;

    v3.x = center->x + half;
    v3.y = center->y;
    v3.z = center->z - half;

    Fe_RenderEmitTexturedQuad(&v0, &v1, &v2, &v3);
}

void Fe_Task_188(void) {
    void *center_raw = &gFeData_0267;
    const Vec3f *center = center_raw;
    void *axes_raw = &gFeData_0256;
    const BhFeRenderBillboardAxes *axes = axes_raw;
    f32 half = gFeFlt_0038;
    Vec3f axis_right;
    Vec3f axis_up;

    axis_right.x = half * axes->right_x;
    axis_right.y = half * axes->right_y;
    axis_right.z = half * axes->right_z;

    axis_up.x = half * axes->up_x;
    axis_up.y = half * axes->up_y;
    axis_up.z = half * axes->up_z;

    Fe_RenderEmitBillboardQuad(center, &axis_right, &axis_up);
}

void Fe_Task_189(void) {
    void *center_raw = &gFeData_0267;
    const Vec3f *center = center_raw;
    void *axes_raw = &gFeData_0256;
    const BhFeRenderBillboardAxes *axes = axes_raw;
    void *pulse_raw = &gFeData_0115;
    const s16 *pulse_table = pulse_raw;
    f32 pulse_offset = (f32)pulse_table[gFeData_0298];
    f32 scale_right = pulse_offset + gFeFlt_0038;
    f32 scale_up = gFeFlt_0038 - pulse_offset;
    Vec3f axis_right;
    Vec3f axis_up;

    axis_right.x = scale_right * axes->right_x;
    axis_right.y = scale_right * axes->right_y;
    axis_right.z = scale_right * axes->right_z;

    axis_up.x = scale_up * axes->up_x;
    axis_up.y = scale_up * axes->up_y;
    axis_up.z = scale_up * axes->up_z;

    Fe_RenderEmitBillboardQuad(center, &axis_right, &axis_up);

    if (gFeData_0299 == 0U) {
        gFeData_0298 += 1;
        if (gFeData_0298 == BH_FE_RENDER_PULSE_MAX_INDEX) {
            gFeData_0299 = 1U;
        }
    } else if (gFeData_0299 == 1U) {
        gFeData_0298 -= 1;
        if (gFeData_0298 == 0) {
            gFeData_0299 = 0U;
        }
    }
}

void Fe_Task_190(void) {
    BhFeRenderEmitterSlot *emitters = Fe_GetRenderEmitters();
    s32 slot_idx = 0;

    Fe_Task_161();

    Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_RDPPIPESYNC, 0U);
    Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_OTHER_H_INIT, 0U);
    Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_CLEAR_GEOM, BH_FE_RENDER_GFX_CLEAR_GEOM_BITS);
    Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_RDPPIPESYNC, 0U);
    Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_SET_GEOM, BH_FE_RENDER_GFX_GEOM_ZBUFFER);
    Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_TEXTURE, BH_FE_RENDER_GFX_TEXTURE_SCALE);
    Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_OTHER_H_FILT, BH_FE_RENDER_GFX_OTHER_H_BILERP);
    Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_OTHER_H_TC, 0U);
    Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_OTHER_H_CYC, BH_FE_RENDER_GFX_OTHER_H_CYC_BITS);
    Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_OTHER_L_MODE, BH_FE_RENDER_GFX_RENDERMODE_XLU);
    Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_OTHER_H_TLUT, 0U);
    Fe_RenderEmitGfxCmd(BH_FE_RENDER_GFX_RDPPIPESYNC, 0U);

    Fe_Task_200();
    Fe_Task_211();

    do {
        u8 kind = emitters[slot_idx].kind;

        if (kind != BH_FE_RENDER_EMITTER_FREE) {
            switch ((BhFeRenderEmitterKind)kind) {
            case BH_FE_FX_KIND_0:
                Fe_Task_145(slot_idx);
                break;
            case BH_FE_FX_KIND_4:
                Fe_Task_165(slot_idx);
                break;
            case BH_FE_FX_KIND_5:
                Fe_Task_168();
                break;
            case BH_FE_FX_KIND_6:
                Fe_Task_172(slot_idx);
                break;
            case BH_FE_FX_KIND_7:
                Fe_Task_178(slot_idx);
                break;
            case BH_FE_FX_KIND_RIBBON:
                Fe_Task_182(slot_idx);
                break;
            default:
                break;
            }
        }
        slot_idx = (slot_idx + 1) & 0xFF;
    } while (slot_idx < BH_FE_RENDER_EMITTER_COUNT);

    Fe_Task_155();
}

void Fe_Task_191(void) {
    void *markers_raw = &gFeData_0290;
    BhFeRenderMarker *markers = markers_raw;
    s32 idx = 0;

    do {
        markers[idx].active_timer = 0U;
        idx = (idx + 1) & 0xFF;
    } while (idx < BH_FE_RENDER_MARKER_COUNT);

    gFeData_0295 = 0U;
    gFeData_0296 = 0U;
}
