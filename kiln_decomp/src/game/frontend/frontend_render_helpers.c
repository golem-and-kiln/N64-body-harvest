/* Frontend particle, trail, burst, and beam effect pool spawning, simulation, and display list rendering helpers. */
#include "game_api.h"
#include "frontend/frontend_render_helpers.h"

STATIC_ASSERT(sizeof(BhFeVtx) == 0x10, "BhFeVtx must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhFeBillboardBasis) == 0x18, "BhFeBillboardBasis must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhFeFxGroup) == 0x0C, "BhFeFxGroup must be 0x0C bytes");
STATIC_ASSERT(offsetof(BhFeFxGroup, head_node) == 0x06, "BhFeFxGroup.head_node must be at 0x06");
STATIC_ASSERT(sizeof(BhFeFxNode) == 0x1C, "BhFeFxNode must be 0x1C bytes");
STATIC_ASSERT(offsetof(BhFeFxNode, data) == 0x08, "BhFeFxNode.data must be at 0x08");
STATIC_ASSERT(offsetof(BhFeFxNode, data.particle.alpha) == 0x11, "alpha must be at 0x11");
STATIC_ASSERT(offsetof(BhFeFxNode, data.trail_emitter.color_idx) == 0x12, "color_idx must be at 0x12");

/* Converts a 32-bit guest/segment address into a generic pointer without casts. */
static void *Fe_AddrToPtr(u32 addr) {
    BhFeAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic pointer into a 32-bit address word without casts. */
static u32 Fe_PtrToAddr(void *ptr) {
    BhFeAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Appends one 64-bit RSP/RDP command pair to the active display list cursor. */
static void Fe_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = Fe_AddrToPtr(gBhState_0023);
    FrontendRenderHelpersBhFeGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(FrontendRenderHelpersBhFeGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Returns the base pointer to the frontend effect group descriptor table. */
static BhFeFxGroup *Fe_GetFxGroups(void) {
    void *raw = &gFeData_0272;

    return raw;
}

/* Returns the base pointer to the frontend effect node pool. */
static BhFeFxNode *Fe_GetFxNodes(void) {
    void *raw = &gFeData_0284;

    return raw;
}

/* Allocates and initializes one RSP vertex slot in the shared vertex cursor. */
static BhFeVtx *Fe_AllocQuadVertices(void) {
    void *vtx_raw = Fe_AddrToPtr(gBhState_0040);

    gBhState_0040 += (u32)(4U * sizeof(BhFeVtx));
    return vtx_raw;
}

/* Writes one RSP vertex entry with coordinates, texture coords, and RGBA color. */
static void Fe_SetVtx(BhFeVtx *vtx, s16 x, s16 y, s16 z, s16 s, s16 t, u8 r, u8 g, u8 b, u8 a) {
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
}

/* Returns whether a node index is within the active list (not a sentinel terminator). */
static s32 Fe_IsValidNode(s16 node_idx) {
    return (node_idx != BH_FE_FX_LIST_EMPTY) && (node_idx != BH_FE_FX_LIST_END_NEXT);
}

/* Returns a random signed jitter component in (-spread/255, +spread/255). */
static f32 Fe_RandomAxisJitter(u8 spread) {
    f32 jitter = (f32)((f64)(f32)(Core_Routine_037() % (s32)spread) / BH_FE_FX_COLOR_MAX_DIV);

    if ((Core_Routine_037() % BH_FE_FX_SIGN_FLIP_MOD) < BH_FE_FX_SIGN_FLIP_THRESH) {
        jitter = 0.0f - jitter;
    }
    return jitter;
}

/* Clamps (value - BH_FE_FX_ENV_COLOR_BIAS) to [0, 255] as an environment color byte. */
static u8 Fe_ComputeEnvChannel(u8 prim_val) {
    s16 biased = (s16)((s32)prim_val - BH_FE_FX_ENV_COLOR_BIAS);

    if (biased < 0) {
        return 0U;
    }
    return (u8)biased;
}

/* Frees all nodes in a group and releases the group slot. */
static void Fe_FreeFxGroup(u8 group_idx) {
    Fe_Task_140(group_idx);
    Fe_Task_133(group_idx);
}

void Fe_Task_168(void) {
    BhFeFxNode *nodes = Fe_GetFxNodes();
    s16 node_idx;

    Fe_EmitGfxCmd(BH_FE_GFX_SETCOMBINE_QUAD, BH_FE_GFX_SETCOMBINE_QUAD_LO);
    Fe_EmitGfxCmd(BH_FE_GFX_SETTIMG_QUAD, Fe_PtrToAddr(gRspSegment_0029) & BH_FE_PHYS_ADDR_MASK);
    Fe_EmitGfxCmd(BH_FE_GFX_SETTILE_LOAD_QUAD, BH_FE_GFX_SETTILE_LOAD_PARAM);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPLOADSYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_LOADBLOCK, BH_FE_GFX_LOADBLOCK_QUAD);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETTILE_DRAW_QUAD, BH_FE_GFX_SETTILE_DRAW_PARAM);
    Fe_EmitGfxCmd(BH_FE_GFX_SETTILESIZE, BH_FE_GFX_TILESIZE_32X32);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);

    node_idx = gFeData_0278;
    if (Fe_IsValidNode(node_idx)) {
        s16 y_const = (s16)(s32)1.0f;

        while (Fe_IsValidNode(node_idx)) {
            BhFeFxNode *node = &nodes[node_idx];
            s16 half = node->scale_or_life;
            s16 cx = node->data.quad.x;
            s16 cz = node->data.quad.z;
            s16 x_hi = (s16)(half + cx);
            s16 x_lo = (s16)(cx - half);
            s16 z_hi = (s16)(half + cz);
            s16 z_lo = (s16)(cz - half);
            u8 r = node->data.quad.r;
            u8 g = node->data.quad.g;
            u8 b = node->data.quad.b;
            u8 a = node->data.quad.alpha;
            BhFeVtx *vtx;

            Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
            vtx = Fe_AllocQuadVertices();
            Fe_SetVtx(&vtx[0], x_hi, y_const, z_hi, 0, 0, r, g, b, a);
            Fe_SetVtx(&vtx[1], x_lo, y_const, z_hi, BH_FE_FX_VTX_TC_800, 0, r, g, b, a);
            Fe_SetVtx(&vtx[2], x_lo, y_const, z_lo, BH_FE_FX_VTX_TC_800, BH_FE_FX_VTX_TC_800, r, g, b, a);
            Fe_SetVtx(&vtx[3], x_hi, y_const, z_lo, 0, BH_FE_FX_VTX_TC_800, r, g, b, a);

            Fe_EmitGfxCmd(BH_FE_GFX_SP_VTX_4, (gBhState_0040 - (u32)(4U * sizeof(BhFeVtx))) & BH_FE_PHYS_ADDR_MASK);
            Fe_EmitGfxCmd(BH_FE_GFX_SP_2TRIS_A, BH_FE_GFX_SP_2TRIS_A_LO);

            node_idx = node->next;
        }
    }

    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H, BH_FE_GFX_SETOTHERMODE_H_LO);
    Fe_EmitGfxCmd(BH_FE_GFX_SETGEOMETRYMODE, BH_FE_GFX_GEOM_MODE_LO);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
}

void Fe_Task_169(s32 p0) {
    u8 group_idx = (u8)p0;
    BhFeFxGroup *groups = Fe_GetFxGroups();
    BhFeFxNode *nodes = Fe_GetFxNodes();
    BhFeFxNode *emitter = &nodes[groups[group_idx].head_node];
    s16 config_idx = emitter->next;
    s16 child_idx = Fe_Task_134(group_idx);

    if (child_idx != BH_FE_FX_NODE_NONE) {
        BhFeFxNode *child = &nodes[child_idx];
        BhFeFxNode *config = &nodes[config_idx];
        f32 base_dir[3];
        f32 vel[3];
        s16 base_scale;
        s32 speed_quarter;

        child->data.particle.x = emitter->data.burst_emitter.x;
        child->data.particle.y = emitter->data.burst_emitter.y;
        child->data.particle.z = emitter->data.burst_emitter.z;
        child->data.particle.alpha = config->data.burst_config.init_alpha;

        base_scale = emitter->scale_or_life;
        child->scale_or_life = (s16)((Core_Routine_037() % (s32)(base_scale * 2)) + base_scale);

        base_dir[0] = (f32)config->data.burst_config.dir_x;
        base_dir[1] = (f32)config->data.burst_config.dir_y;
        base_dir[2] = (f32)config->data.burst_config.dir_z;
        Fe_Task_125(&base_dir[0], &base_dir[0]);

        vel[0] = Fe_RandomAxisJitter(config->data.burst_config.spread) + base_dir[0];
        vel[1] = Fe_RandomAxisJitter(config->data.burst_config.spread) + base_dir[1];
        vel[2] = Fe_RandomAxisJitter(config->data.burst_config.spread) + base_dir[2];
        Fe_Task_125(&vel[0], &vel[0]);

        speed_quarter = (s32)config->data.burst_config.speed_scale / 4;
        child->data.particle.vx = (s8)(s32)((f32)speed_quarter * vel[0]);
        child->data.particle.vy = (s8)(s32)((f32)speed_quarter * vel[1]);
        child->data.particle.vz = (s8)(s32)((f32)speed_quarter * vel[2]);
    }
}

u8 Fe_Task_170(
    s16 p0, s16 p1, s16 p2, s8 p3, s8 p4, s8 p5, u8 p6, u16 p7,
    u8 p8, u8 p9, u8 p10, u8 p11, u8 p12, u8 p13, u8 p14
) {
    u8 group_idx = Fe_Task_132(BH_FE_FX_TYPE_BURST);
    s16 emitter_idx;
    BhFeFxNode *nodes;
    BhFeFxNode *emitter;
    BhFeFxNode *config;
    u8 spawn_count;

    if (group_idx == BH_FE_FX_GROUP_INVALID) {
        return BH_FE_FX_GROUP_INVALID;
    }

    emitter_idx = Fe_Task_136(group_idx);
    if (emitter_idx == BH_FE_FX_NODE_NONE) {
        Fe_Task_133(group_idx);
        return BH_FE_FX_GROUP_INVALID;
    }

    nodes = Fe_GetFxNodes();
    emitter = &nodes[emitter_idx];
    config = &nodes[emitter->next];

    emitter->scale_or_life = (s16)p7;
    emitter->data.burst_emitter.x = p0;
    emitter->data.burst_emitter.y = p1;
    emitter->data.burst_emitter.z = p2;

    config->data.burst_config.dir_x = p3;
    config->data.burst_config.dir_y = p4;
    config->data.burst_config.dir_z = p5;
    config->data.burst_config.speed_scale = p6;
    config->data.burst_config.spread = p9;

    emitter->data.burst_emitter.prim_r = p10;
    emitter->data.burst_emitter.prim_g = p11;
    emitter->data.burst_emitter.prim_b = p12;
    emitter->data.burst_emitter.mode = p14;
    emitter->data.burst_emitter.env_r = Fe_ComputeEnvChannel(p10);
    emitter->data.burst_emitter.env_g = Fe_ComputeEnvChannel(p11);
    emitter->data.burst_emitter.env_b = Fe_ComputeEnvChannel(p12);

    config->data.burst_config.init_alpha = p13;

    spawn_count = p8;
    if (spawn_count >= BH_FE_FX_BURST_SPAWN_CLAMP) {
        spawn_count = BH_FE_FX_BURST_SPAWN_MAX;
    } else if (spawn_count == 0U) {
        spawn_count = 1U;
    }
    config->data.burst_config.spawn_count = spawn_count;
    config->data.burst_config.timer = 0U;

    return group_idx;
}

void Fe_Task_171(s32 p0) {
    u8 group_idx = (u8)p0;
    BhFeFxGroup *group = &Fe_GetFxGroups()[group_idx];
    BhFeFxNode *nodes = Fe_GetFxNodes();
    BhFeFxNode *emitter = &nodes[group->head_node];
    BhFeFxNode *config = &nodes[emitter->next];
    s16 node_idx = config->next;

    while (Fe_IsValidNode(node_idx)) {
        BhFeFxNode *node = &nodes[node_idx];
        s16 next_idx = node->next;

        node->data.particle.x = (s16)(node->data.particle.x + node->data.particle.vx);
        node->data.particle.z = (s16)(node->data.particle.z + node->data.particle.vz);
        node->data.particle.y = (s16)(node->data.particle.y + node->data.particle.vy);

        if (gFeData_0246 == 0U) {
            u8 mode;

            if (node->data.particle.vy >= BH_FE_FX_GRAVITY_CLAMP_VY) {
                node->data.particle.vy = (s8)(node->data.particle.vy - 1);
            } else {
                node->data.particle.vy = BH_FE_FX_GRAVITY_MIN_VY;
            }

            mode = emitter->data.burst_emitter.mode;
            if ((mode == 0U) && (node->data.particle.y <= 0)) {
                Fe_Task_166(
                    node->data.particle.x,
                    node->data.particle.z,
                    (u16)node->scale_or_life,
                    emitter->data.burst_emitter.prim_r,
                    emitter->data.burst_emitter.prim_g,
                    emitter->data.burst_emitter.prim_b,
                    node->data.particle.alpha
                );
                if (((s32)group->node_count < 4) && (config->data.burst_config.spawn_count == 0U)) {
                    Fe_FreeFxGroup(group_idx);
                    return;
                }
                Fe_Task_137(node_idx, group_idx);
            } else if ((mode == 1U) && (node->data.particle.y < BH_FE_FX_LOW_ALTITUDE_LIMIT)) {
                if (((s32)group->node_count < 4) && (config->data.burst_config.spawn_count == 0U)) {
                    Fe_FreeFxGroup(group_idx);
                    return;
                }
                Fe_Task_137(node_idx, group_idx);
            }
        }

        node_idx = next_idx;
    }

    if (gFeData_0246 == 1U) {
        if ((Core_Routine_037() % BH_FE_FX_PAUSE_SPAWN_MOD) == 1) {
            Fe_Task_169((s32)group_idx);
        }
    } else {
        s32 batch;
        u8 i;

        if ((s32)config->data.burst_config.timer > 0) {
            config->data.burst_config.timer--;
            return;
        }

        batch = (Core_Routine_037() % BH_FE_FX_BURST_RAND_MOD) + BH_FE_FX_BURST_MIN_COUNT;
        for (i = 0U; (s32)i < (batch & 0xFF); i++) {
            if (config->data.burst_config.spawn_count > 0U) {
                Fe_Task_169((s32)group_idx);
                config->data.burst_config.spawn_count--;
            }
        }
    }
}

void Fe_Task_172(s32 p0) {
    u8 group_idx = (u8)p0;
    BhFeFxGroup *group = &Fe_GetFxGroups()[group_idx];
    BhFeFxNode *nodes = Fe_GetFxNodes();
    BhFeFxNode *emitter = &nodes[group->head_node];
    BhFeFxNode *config = &nodes[emitter->next];
    s16 node_idx = config->next;

    if (config->data.burst_config.timer == 0U) {
        void *basis_raw = &gFeData_0256;
        const BhFeBillboardBasis *basis = basis_raw;

        Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
        Fe_EmitGfxCmd(BH_FE_GFX_SETCOMBINE_BILLBOARD, BH_FE_GFX_SETCOMBINE_BILLBOARD_LO);
        Fe_EmitGfxCmd(BH_FE_GFX_SETTIMG_BILLBOARD, Fe_PtrToAddr(gRspSegment_0025) & BH_FE_PHYS_ADDR_MASK);
        Fe_EmitGfxCmd(BH_FE_GFX_SETTILE_LOAD_BILLBOARD, BH_FE_GFX_SETTILE_LOAD_PARAM);
        Fe_EmitGfxCmd(BH_FE_GFX_RDPLOADSYNC, 0U);
        Fe_EmitGfxCmd(BH_FE_GFX_LOADBLOCK, BH_FE_GFX_LOADBLOCK_BILLBOARD);
        Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
        Fe_EmitGfxCmd(BH_FE_GFX_SETTILE_DRAW_BILLBOARD, BH_FE_GFX_SETTILE_DRAW_PARAM);
        Fe_EmitGfxCmd(BH_FE_GFX_SETTILESIZE, BH_FE_GFX_TILESIZE_16X16);
        Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);

        while (Fe_IsValidNode(node_idx)) {
            BhFeFxNode *node = &nodes[node_idx];
            f32 scale = (f32)node->scale_or_life;
            f32 cx = (f32)node->data.particle.x;
            f32 cy = (f32)node->data.particle.y;
            f32 cz = (f32)node->data.particle.z;
            f32 ax = scale * basis->ax;
            f32 ay = scale * basis->ay;
            f32 az = scale * basis->az;
            f32 bx = scale * basis->bx;
            f32 by = scale * basis->by;
            f32 bz = scale * basis->bz;
            u32 prim_rgba = ((u32)emitter->data.burst_emitter.prim_r << 24)
                          | ((u32)emitter->data.burst_emitter.prim_g << 16)
                          | ((u32)emitter->data.burst_emitter.prim_b << 8)
                          | (u32)node->data.particle.alpha;
            u32 env_rgba = ((u32)emitter->data.burst_emitter.env_r << 24)
                         | ((u32)emitter->data.burst_emitter.env_g << 16)
                         | ((u32)emitter->data.burst_emitter.env_b << 8)
                         | (u32)node->data.particle.alpha;
            BhFeVtx *vtx;

            Fe_EmitGfxCmd(BH_FE_GFX_SETPRIMCOLOR, prim_rgba);
            Fe_EmitGfxCmd(BH_FE_GFX_SETENVCOLOR, env_rgba);
            Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);

            vtx = Fe_AllocQuadVertices();
            Fe_SetVtx(&vtx[0], (s16)(s32)(cx + ax), (s16)(s32)(cy + ay), (s16)(s32)(cz + az), 0, 0, 0, 0, 0, 0);
            Fe_SetVtx(&vtx[1], (s16)(s32)(cx + bx), (s16)(s32)(cy + by), (s16)(s32)(cz + bz), BH_FE_FX_VTX_TC_400, 0, 0, 0, 0, 0);
            Fe_SetVtx(&vtx[2], (s16)(s32)(cx - ax), (s16)(s32)(cy - ay), (s16)(s32)(cz - az), BH_FE_FX_VTX_TC_400, BH_FE_FX_VTX_TC_400, 0, 0, 0, 0);
            Fe_SetVtx(&vtx[3], (s16)(s32)(cx - bx), (s16)(s32)(cy - by), (s16)(s32)(cz - bz), 0, BH_FE_FX_VTX_TC_400, 0, 0, 0, 0);

            Fe_EmitGfxCmd(BH_FE_GFX_SP_VTX_4, (gBhState_0040 - (u32)(4U * sizeof(BhFeVtx))) & BH_FE_PHYS_ADDR_MASK);
            Fe_EmitGfxCmd(BH_FE_GFX_SP_2TRIS_B, BH_FE_GFX_SP_2TRIS_B_LO);
            Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);

            node_idx = node->next;
        }
    }
}

void Fe_Task_173(s32 p0) {
    u8 group_idx = (u8)p0;
    s16 emitter_idx = Fe_GetFxGroups()[group_idx].head_node;
    s16 child_idx = Fe_Task_134(group_idx);

    if (child_idx != BH_FE_FX_NODE_NONE) {
        BhFeFxNode *nodes = Fe_GetFxNodes();
        BhFeFxNode *child = &nodes[child_idx];
        BhFeFxNode *emitter = &nodes[emitter_idx];
        void *palette_raw = &gFeData_0106;
        const BhFeRgbColor *palette = palette_raw;
        u8 color_idx = emitter->data.trail_emitter.color_idx;

        child->scale_or_life = (s16)((Core_Routine_037() % BH_FE_FX_TRAIL_SCALE_MOD) + BH_FE_FX_TRAIL_SCALE_BASE);
        child->data.particle.r = palette[color_idx].r;
        child->data.particle.g = palette[color_idx].g;
        child->data.particle.b = palette[color_idx].b;
        child->data.particle.alpha = BH_FE_FX_TRAIL_INIT_ALPHA;

        child->data.particle.x = emitter->data.trail_emitter.x;
        child->data.particle.y = emitter->data.trail_emitter.y;
        child->data.particle.z = emitter->data.trail_emitter.z;

        child->data.particle.vx = (s8)(((Core_Routine_037() % BH_FE_FX_TRAIL_VEL_MOD) + emitter->data.trail_emitter.base_vx) - BH_FE_FX_TRAIL_VEL_BIAS);
        child->data.particle.vy = (s8)(((Core_Routine_037() % BH_FE_FX_TRAIL_VEL_MOD) + emitter->data.trail_emitter.base_vy) - BH_FE_FX_TRAIL_VEL_BIAS);
        child->data.particle.vz = (s8)(((Core_Routine_037() % BH_FE_FX_TRAIL_VEL_MOD) + emitter->data.trail_emitter.base_vz) - BH_FE_FX_TRAIL_VEL_BIAS);
        child->data.particle.style_15 = 0U;
    }
}

u8 Fe_Task_174(s16 p0, s16 p1, s16 p2, s8 p3, s8 p4, s8 p5, u8 p6) {
    u8 group_idx = Fe_Task_132(BH_FE_FX_TYPE_TRAIL);
    s16 emitter_idx;
    BhFeFxNode *emitter;

    if (group_idx == BH_FE_FX_GROUP_INVALID) {
        return BH_FE_FX_GROUP_INVALID;
    }

    emitter_idx = Fe_Task_134(group_idx);
    if (emitter_idx == BH_FE_FX_NODE_NONE) {
        Fe_Task_133(group_idx);
        return BH_FE_FX_GROUP_INVALID;
    }

    emitter = &Fe_GetFxNodes()[emitter_idx];
    emitter->data.trail_emitter.active = 1U;
    emitter->data.trail_emitter.x = p0;
    emitter->data.trail_emitter.y = p1;
    emitter->data.trail_emitter.z = p2;
    emitter->data.trail_emitter.base_vx = p3;
    emitter->data.trail_emitter.base_vy = p4;
    emitter->data.trail_emitter.base_vz = p5;
    emitter->data.trail_emitter.color_idx = p6;

    return group_idx;
}

void Fe_Task_175(s16 p0, s16 p1, s16 p2, s32 p3) {
    u8 group_idx = (u8)p3;
    BhFeFxNode *emitter = &Fe_GetFxNodes()[Fe_GetFxGroups()[group_idx].head_node];

    emitter->data.trail_emitter.x = p0;
    emitter->data.trail_emitter.y = p1;
    emitter->data.trail_emitter.z = p2;
}

void Fe_Task_176(s8 p0, u8 p1) {
    u8 group_idx = (u8)p0;
    BhFeFxGroup *groups = Fe_GetFxGroups();

    if (((s32)group_idx < BH_FE_FX_GROUP_MAX) && (groups[group_idx].type == BH_FE_FX_TYPE_TRAIL)) {
        BhFeFxGroup *group = &groups[group_idx];

        if (p1 == 0U) {
            if ((s32)group->node_count < 2) {
                Fe_FreeFxGroup(group_idx);
                return;
            }
            Fe_GetFxNodes()[group->head_node].data.trail_emitter.active = 0U;
            return;
        }

        if (p1 == 1U) {
            Fe_FreeFxGroup(group_idx);
        }
    }
}

void Fe_Task_177(s32 p0) {
    u8 group_idx = (u8)p0;
    BhFeFxGroup *group = &Fe_GetFxGroups()[group_idx];
    BhFeFxNode *nodes = Fe_GetFxNodes();
    BhFeFxNode *head = &nodes[group->head_node];
    s16 node_idx = head->next;

    while (Fe_IsValidNode(node_idx)) {
        BhFeFxNode *node = &nodes[node_idx];
        s16 next_idx = node->next;

        if ((s32)node->data.particle.alpha < BH_FE_FX_TRAIL_MIN_ALPHA) {
            if (((s32)group->node_count < 3) && (head->data.trail_emitter.active == 0U)) {
                Fe_FreeFxGroup(group_idx);
                return;
            }
            Fe_Task_137(node_idx, group_idx);
        } else {
            node->data.particle.alpha = (u8)((node->data.particle.alpha - (u8)(Core_Routine_037() % BH_FE_FX_TRAIL_FADE_MOD)) - BH_FE_FX_TRAIL_FADE_BASE);
            if (node->data.particle.style_15 == 0U) {
                node->scale_or_life = (s16)(node->scale_or_life + (Core_Routine_037() % BH_FE_FX_TRAIL_GROW_SLOW_MOD) + BH_FE_FX_TRAIL_GROW_SLOW_BASE);
            } else {
                node->scale_or_life = (s16)(node->scale_or_life + (Core_Routine_037() % BH_FE_FX_TRAIL_GROW_FAST_MOD) + BH_FE_FX_TRAIL_GROW_FAST_BASE);
            }
            node->data.particle.x = (s16)(node->data.particle.x + node->data.particle.vx);
            node->data.particle.y = (s16)(node->data.particle.y + node->data.particle.vy);
            node->data.particle.z = (s16)(node->data.particle.z + node->data.particle.vz);
            node->data.particle.r--;
            node->data.particle.g--;
            node->data.particle.b--;
        }

        node_idx = next_idx;
    }

    if (head->data.trail_emitter.active == 1U) {
        Fe_Task_173((s32)group_idx);
    }
}

void Fe_Task_178(s32 p0) {
    u8 group_idx = (u8)p0;
    BhFeFxNode *nodes = Fe_GetFxNodes();
    s16 node_idx = nodes[Fe_GetFxGroups()[group_idx].head_node].next;

    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETCOMBINE_QUAD, BH_FE_GFX_SETCOMBINE_QUAD_LO);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETTIMG_QUAD, Fe_PtrToAddr(gRspSegment_0029) & BH_FE_PHYS_ADDR_MASK);
    Fe_EmitGfxCmd(BH_FE_GFX_SETTILE_LOAD_QUAD, BH_FE_GFX_SETTILE_LOAD_PARAM);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPLOADSYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_LOADBLOCK, BH_FE_GFX_LOADBLOCK_QUAD);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETTILE_DRAW_QUAD, BH_FE_GFX_SETTILE_DRAW_PARAM);
    Fe_EmitGfxCmd(BH_FE_GFX_SETTILESIZE, BH_FE_GFX_TILESIZE_32X32);

    gFeData_0270 = BH_FE_FX_TEX_DIM_32;
    gFeData_0271 = BH_FE_FX_TEX_DIM_32;

    while (Fe_IsValidNode(node_idx)) {
        BhFeFxNode *node = &nodes[node_idx];
        void *pos_raw = &gFeData_0267;
        Vec3f *pos = pos_raw;

        pos->x = (f32)node->data.particle.x;
        gFeData_0268 = Fe_PtrToAddr(&node->data.particle.r);
        gFeData_0269 = node->data.particle.alpha;
        pos->y = (f32)node->data.particle.y;
        pos->z = (f32)node->data.particle.z;
        gFeFlt_0038 = (f32)node->scale_or_life;
        Fe_Task_188();
        node_idx = node->next;
    }
}

u8 Fe_Task_179(s16 p0, s16 p1, s16 p2, s16 p3, s16 p4, s16 p5, s16 p6) {
    u8 group_idx = Fe_Task_132(BH_FE_FX_TYPE_BEAM);
    s16 dx;
    s16 dy;
    s16 dz;
    f32 dist_units;
    s32 steps;
    s16 step_x;
    s16 step_y;
    s16 step_z;
    u8 i;
    BhFeFxNode *nodes;

    if (group_idx == BH_FE_FX_GROUP_INVALID) {
        return BH_FE_FX_GROUP_INVALID;
    }

    dx = (s16)(p3 - p0);
    dy = (s16)(p4 - p1);
    dz = (s16)(p5 - p2);
    dist_units = sqrtf((f32)((dx * dx) + (dy * dy) + (dz * dz))) / BH_FE_FX_BEAM_STEP_SCALE;
    steps = (s32)((u32)dist_units & 0xFFU);

    if (steps < BH_FE_FX_BEAM_MIN_STEPS) {
        steps = BH_FE_FX_BEAM_MIN_STEPS;
    }
    if (steps >= BH_FE_FX_BEAM_STEP_LIMIT) {
        steps = BH_FE_FX_BEAM_MAX_STEPS;
    }
    if (gFeData_0246 == 1U) {
        steps = 1;
    }

    step_x = (s16)(dx / steps);
    step_y = (s16)(dy / steps);
    step_z = (s16)(dz / steps);
    nodes = Fe_GetFxNodes();
    i = 0U;

    do {
        s16 node_idx = Fe_Task_134(group_idx);
        BhFeFxNode *node;

        if (node_idx == BH_FE_FX_NODE_NONE) {
            Fe_FreeFxGroup(group_idx);
            return BH_FE_FX_GROUP_INVALID;
        }

        node = &nodes[node_idx];
        node->data.beam.tag_0E = p6;
        node->data.beam.x = (s16)(p0 + (step_x * (s32)i));
        node->data.beam.y = (s16)(p1 + (step_y * (s32)i));
        node->data.beam.z = (s16)(p2 + (step_z * (s32)i));
        i++;
    } while ((s32)i <= steps);

    return group_idx;
}
