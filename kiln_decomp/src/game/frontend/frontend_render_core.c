/* Frontend particle, debris, smoke trail, and ripple ring simulation and display list rendering. */
#include "game_api.h"
#include "frontend/frontend_render_core.h"

STATIC_ASSERT(sizeof(FrontendRenderCoreBhFeGfxCmd) == 8, "BhFeGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhFeFxList) == 0x0C, "BhFeFxList must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhFeFxNode) == 0x1C, "BhFeFxNode must be 0x1C bytes");
STATIC_ASSERT(offsetof(BhFeFxNode, payload) == 0x08, "BhFeFxNode.payload must be at 0x08");

/* Converts a 32-bit guest/segment address into a generic pointer without pointer casts. */
static void *Fe_AddrToPtr(u32 addr) {
    BhFeAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic pointer into a 32-bit address word without pointer casts. */
static u32 Fe_PtrToAddr(void *ptr) {
    BhFeAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Appends one 64-bit RSP/RDP command pair to the active display list cursor. */
static void Fe_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = Fe_AddrToPtr(gBhState_0023);
    FrontendRenderCoreBhFeGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(FrontendRenderCoreBhFeGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Returns the base pointer to the frontend effect list table. */
static BhFeFxList *Fe_GetFxLists(void) {
    void *lists_raw = &gFeData_0272;

    return lists_raw;
}

/* Returns the base pointer to the frontend particle/effect node pool. */
static BhFeFxNode *Fe_GetFxNodes(void) {
    void *nodes_raw = &gFeData_0284;

    return nodes_raw;
}

/* Returns the motion node (third node in a 3-node debris tuple) for a debris particle. */
static BhFeFxNode *Fe_GetDebrisMotionNode(const BhFeFxNode *nodes, s16 head_idx) {
    const BhFeFxNode *node0 = &nodes[head_idx];
    const BhFeFxNode *node1 = &nodes[node0->next];

    return Fe_GetFxNodes() + node1->next;
}

/* Spawns a 3-node debris particle with randomized color, velocity, angular velocity, and optional smoke trail. */
s16 Fe_Task_156(s16 pos_x, s16 pos_y, s16 pos_z, s16 scale, s16 source_node, u16 speed, s32 model_dl, u8 mode) {
    f32 dir[3];
    s16 head_idx;
    BhFeFxNode *nodes = Fe_GetFxNodes();

    if ((s32)gFeData_0279 >= BH_FE_FX_MAX_DEBRIS_COUNT) {
        return BH_FE_FX_NODE_NONE;
    }
    if (source_node == BH_FE_FX_NODE_NONE) {
        return BH_FE_FX_NODE_NONE;
    }

    head_idx = Fe_Task_135(BH_FE_FX_LIST_DEBRIS);
    if (head_idx != BH_FE_FX_NODE_NONE) {
        BhFeFxNode *node0 = &nodes[head_idx];
        BhFeFxNode *node1 = &nodes[node0->next];
        BhFeFxNode *node2 = &nodes[node1->next];
        f32 speed_f;
        s16 vel_y_scaled;
        u8 trail_id;

        node0->scale = (s16)(scale * BH_FE_FX_DEBRIS_SCALE_MULT);
        node0->payload.main.pos_x = pos_x;
        node0->payload.main.pos_y = pos_y;
        node0->payload.main.pos_z = pos_z;
        node0->payload.main.r = (u8)((Core_Routine_037() % 80) + 0x14);
        node0->payload.main.g = (u8)((Core_Routine_037() % 80) + 0x14);
        node0->payload.main.b = (u8)((Core_Routine_037() % 80) + 0x14);
        node1->payload.link.data.model_dl = (u32)model_dl;

        speed = (u16)(((Core_Routine_037() % 6) + ((s32)speed / 7)) - 3);
        dir[0] = (f32)((Core_Routine_037() % 20) - 0x0A);
        if (((Core_Routine_037() % 6) + 6) >= 0) {
            dir[1] = (f32)((Core_Routine_037() % 6) + 6);
        } else {
            dir[1] = (f32)(-6 - (Core_Routine_037() % 6));
        }
        dir[2] = (f32)((Core_Routine_037() % 20) - 0x0A);
        Fe_Task_125(dir, dir);

        speed_f = (f32)speed;
        node2->payload.motion.vel_x = (s8)(s32)(speed_f * dir[0]);
        vel_y_scaled = (s16)(s32)(speed_f * dir[1]);
        if (vel_y_scaled >= 0) {
            node2->payload.motion.vel_y = (s8)vel_y_scaled;
        } else {
            node2->payload.motion.vel_y = (s8)(-vel_y_scaled);
        }
        node2->payload.motion.vel_z = (s8)(s32)(speed_f * dir[2]);

        node2->payload.motion.rot_x = (u8)(Core_Routine_037() % 255);
        node2->payload.motion.rot_y = (u8)(Core_Routine_037() % 255);
        node2->payload.motion.rot_z = (u8)(Core_Routine_037() % 255);
        node2->payload.motion.ang_vel_x = (s8)((Core_Routine_037() % 20) - 0x0A);
        node2->payload.motion.ang_vel_y = (s8)((Core_Routine_037() % 20) - 0x0A);
        node2->payload.motion.ang_vel_z = (s8)((Core_Routine_037() % 20) - 0x0A);

        if (mode == 0U) {
            node0->payload.main.state.debris.flags = 0U;
        } else {
            node0->payload.main.state.debris.flags = BH_FE_FX_FLAG_TRANSPARENT;
        }

        if ((((Core_Routine_037() % 100) & 0xFF) < 0x28) || (mode != 0U)) {
            node0->payload.main.state.debris.flags =
                (u8)(node0->payload.main.state.debris.flags | BH_FE_FX_FLAG_SPAWN_SPLASH);
        }

        if (mode != 0U) {
            if (source_node != BH_FE_FX_SRC_NO_TRAIL) {
                trail_id = (u8)Fe_Task_162(pos_x, pos_y, pos_z, head_idx, source_node);
                node0->payload.main.state.debris.trail_id = trail_id;
                if (trail_id != BH_FE_FX_LIST_NONE) {
                    node0->payload.main.state.debris.flags =
                        (u8)(node0->payload.main.state.debris.flags | BH_FE_FX_FLAG_SMOKE_TRAIL);
                }
                node0->payload.main.state.debris.trail_tick = 0U;
            }
        } else if ((Core_Routine_037() % 100) >= 0x29) {
            trail_id = (u8)Fe_Task_162(pos_x, pos_y, pos_z, head_idx, source_node);
            node0->payload.main.state.debris.trail_id = trail_id;
            if (trail_id != BH_FE_FX_LIST_UNLINKED) {
                node0->payload.main.state.debris.flags =
                    (u8)(node0->payload.main.state.debris.flags | BH_FE_FX_FLAG_SMOKE_TRAIL);
            }
            node0->payload.main.state.debris.trail_tick = 0U;
        }

        if (mode == 2U) {
            node0->payload.main.state.debris.flags =
                (u8)(node0->payload.main.state.debris.flags | BH_FE_FX_FLAG_ZBUFFER);
        }
    }

    return head_idx;
}

/* Sets the initial 3-axis Euler rotation (high byte of each 16-bit angle) on a debris particle. */
void Fe_Task_157(s32 rot_x, s32 rot_y, s32 rot_z, s16 head_idx) {
    if (head_idx != BH_FE_FX_NODE_NONE) {
        BhFeFxNode *motion_node = Fe_GetDebrisMotionNode(Fe_GetFxNodes(), head_idx);

        motion_node->payload.motion.rot_x = (u8)((u32)(rot_x & 0xFFFF) >> 8);
        motion_node->payload.motion.rot_y = (u8)((u32)(rot_y & 0xFFFF) >> 8);
        motion_node->payload.motion.rot_z = (u8)((u32)(rot_z & 0xFFFF) >> 8);
    }
}

/* Sets the 3-axis linear velocity of a debris particle. */
void Fe_Task_158(s8 vel_x, s8 vel_y, s8 vel_z, s16 head_idx) {
    if (head_idx != BH_FE_FX_NODE_NONE) {
        BhFeFxNode *motion_node = Fe_GetDebrisMotionNode(Fe_GetFxNodes(), head_idx);

        motion_node->payload.motion.vel_x = vel_x;
        motion_node->payload.motion.vel_y = vel_y;
        motion_node->payload.motion.vel_z = vel_z;
    }
}

/* Sets the 3-axis angular velocity of a debris particle. */
void Fe_Task_159(s8 ang_vel_x, s8 ang_vel_y, s8 ang_vel_z, s16 head_idx) {
    if (head_idx != BH_FE_FX_NODE_NONE) {
        BhFeFxNode *motion_node = Fe_GetDebrisMotionNode(Fe_GetFxNodes(), head_idx);

        motion_node->payload.motion.ang_vel_x = ang_vel_x;
        motion_node->payload.motion.ang_vel_y = ang_vel_y;
        motion_node->payload.motion.ang_vel_z = ang_vel_z;
    }
}

/* Advances all active debris particles: applies velocity, gravity, rotation, smoke trail emission, and ground cleanup. */
void Fe_Task_160(void) {
    BhFeFxNode *nodes = Fe_GetFxNodes();
    s16 cur_idx = gFeData_0280;

    while ((cur_idx != BH_FE_FX_NODE_END) && (cur_idx != BH_FE_FX_NODE_EMPTY)) {
        BhFeFxNode *node0 = &nodes[cur_idx];
        BhFeFxNode *node1 = &nodes[node0->next];
        BhFeFxNode *node2 = &nodes[node1->next];
        s16 next_idx;

        node0->payload.main.pos_x = (s16)(node0->payload.main.pos_x + node2->payload.motion.vel_x);
        node0->payload.main.pos_z = (s16)(node0->payload.main.pos_z + node2->payload.motion.vel_z);
        node0->payload.main.pos_y = (s16)(node0->payload.main.pos_y + node2->payload.motion.vel_y);

        if (node2->payload.motion.vel_y >= BH_FE_FX_GRAVITY_CLAMP_Y) {
            node2->payload.motion.vel_y = (s8)(node2->payload.motion.vel_y - 1);
        } else {
            node2->payload.motion.vel_y = BH_FE_FX_GRAVITY_MIN_Y;
        }

        node2->payload.motion.rot_x = (u8)(node2->payload.motion.rot_x + (u8)node2->payload.motion.ang_vel_x);
        node2->payload.motion.rot_y = (u8)(node2->payload.motion.rot_y + (u8)node2->payload.motion.ang_vel_y);
        node2->payload.motion.rot_z = (u8)(node2->payload.motion.rot_z + (u8)node2->payload.motion.ang_vel_z);

        if ((node0->payload.main.state.debris.flags & BH_FE_FX_FLAG_SMOKE_TRAIL) &&
            (node0->payload.main.state.debris.trail_tick == 0U)) {
            Fe_Task_163(
                node0->payload.main.pos_x,
                node0->payload.main.pos_y,
                node0->payload.main.pos_z,
                node0->payload.main.state.debris.trail_id
            );
        }

        node0->payload.main.state.debris.trail_tick = (u8)(node0->payload.main.state.debris.trail_tick + 1U);
        if (node0->payload.main.state.debris.trail_tick == BH_FE_FX_TRAIL_TICK_WRAP) {
            node0->payload.main.state.debris.trail_tick = 0U;
        }

        next_idx = node2->next;
        if (node0->payload.main.pos_y <= 0) {
            if (node0->payload.main.state.debris.flags & BH_FE_FX_FLAG_SPAWN_SPLASH) {
                Fe_Task_203(
                    node0->payload.main.pos_x,
                    node0->payload.main.pos_y,
                    node0->payload.main.pos_z,
                    (u16)(node0->scale / BH_FE_FX_DEBRIS_SPLASH_DIV),
                    0U,
                    NULL,
                    0U
                );
            }
            Fe_Task_138(cur_idx, (s8)BH_FE_FX_LIST_DEBRIS);
        }

        cur_idx = next_idx;
    }
}

/* Emits RDP/RSP display list commands and model matrices to draw all active debris particles. */
void Fe_Task_161(void) {
    BhFeFxNode *nodes = Fe_GetFxNodes();
    s16 cur_idx = gFeData_0280;

    while ((cur_idx != BH_FE_FX_NODE_EMPTY) && (cur_idx != BH_FE_FX_NODE_END)) {
        BhFeFxNode *node0 = &nodes[cur_idx];
        BhFeFxNode *node1 = &nodes[node0->next];
        BhFeFxNode *node2 = &nodes[node1->next];
        Vec3s pos;
        Vec3s rot;
        Vec3s scale;
        void *mtx_raw;
        s32 *mtx_ptr;
        u32 prim_color;

        scale.x = node0->scale;
        scale.y = node0->scale;
        scale.z = node0->scale;

        prim_color = ((u32)node0->payload.main.r << 24) |
                     ((u32)node0->payload.main.g << 16) |
                     ((u32)node0->payload.main.b << 8) |
                     0xFFU;
        Fe_EmitGfxCmd(BH_FE_GFX_SETPRIMCOLOR, prim_color);

        pos.x = node0->payload.main.pos_x;
        pos.y = node0->payload.main.pos_y;
        pos.z = node0->payload.main.pos_z;

        rot.x = (s16)((u32)node2->payload.motion.rot_x << 8);
        rot.y = (s16)((u32)node2->payload.motion.rot_y << 8);
        rot.z = (s16)((u32)node2->payload.motion.rot_z << 8);

        if (!(node0->payload.main.state.debris.flags & BH_FE_FX_FLAG_TRANSPARENT)) {
            Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
            Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_CYCLE, BH_FE_GFX_CYCLE_1CYCLE);
            Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_LUT, BH_FE_GFX_LUT_NONE);
            Fe_EmitGfxCmd(BH_FE_GFX_DL, Fe_PtrToAddr(&gBhConst_0181));
            Fe_EmitGfxCmd(BH_FE_GFX_SETCOMBINE_HI, BH_FE_GFX_COMBINE_OPA_LO);
            Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_L_MODE, BH_FE_GFX_RMODE_OPA_SURF);
            Fe_EmitGfxCmd(BH_FE_GFX_SETGEOMETRYMODE, BH_FE_GFX_GEOM_ZBUFFER);
        } else {
            Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
            Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_CYCLE, BH_FE_GFX_CYCLE_2CYCLE);
            Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_LUT, BH_FE_GFX_LUT_RGBA16);
            Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_L_MODE, BH_FE_GFX_RMODE_XLU_SURF);
            Fe_EmitGfxCmd(BH_FE_GFX_SETGEOMETRYMODE, BH_FE_GFX_GEOM_SHADE_CULL);
            Fe_EmitGfxCmd(BH_FE_GFX_SETCOMBINE_HI, BH_FE_GFX_COMBINE_XLU_LO);
            if (!(node0->payload.main.state.debris.flags & BH_FE_FX_FLAG_ZBUFFER)) {
                Fe_EmitGfxCmd(BH_FE_GFX_CLEARGEOMETRYMODE, BH_FE_GFX_GEOM_ZBUFFER);
            } else {
                Fe_EmitGfxCmd(BH_FE_GFX_SETGEOMETRYMODE, BH_FE_GFX_GEOM_ZBUFFER);
            }
        }
        Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);

        mtx_raw = Fe_AddrToPtr((u32)gBhState_0024);
        mtx_ptr = mtx_raw;
        Render_Routine_003(&pos.x, &rot, &scale.x, mtx_ptr);

        Fe_EmitGfxCmd(BH_FE_GFX_MTX_PUSH_LOAD, (u32)gBhState_0024 & BH_FE_PHYS_ADDR_MASK);
        gBhState_0024 += BH_FE_FX_MTX_SIZE_BYTES;
        Fe_EmitGfxCmd(BH_FE_GFX_DL, node1->payload.link.data.model_dl);
        Fe_EmitGfxCmd(BH_FE_GFX_POPMTX, 0U);

        cur_idx = node2->next;
    }
}

/* Allocates and initializes a smoke trail emitter list attached to a parent debris particle. */
s8 Fe_Task_162(s16 pos_x, s16 pos_y, s16 pos_z, s16 parent_node_idx, s16 source_node_idx) {
    BhFeFxList *lists = Fe_GetFxLists();
    BhFeFxNode *nodes = Fe_GetFxNodes();
    u8 list_id;

    if (source_node_idx == BH_FE_FX_NODE_NONE) {
        return (s8)BH_FE_FX_LIST_NONE;
    }

    list_id = Fe_Task_132((s32)BH_FE_FX_LIST_TYPE_SMOKE);
    if (list_id != BH_FE_FX_LIST_NONE) {
        s16 head_idx = Fe_Task_134(list_id);

        if (head_idx == (s16)BH_FE_FX_LIST_NONE) {
            Fe_Task_133(list_id);
            list_id = BH_FE_FX_LIST_NONE;
        } else {
            BhFeFxNode *head_node = &nodes[head_idx];

            if (source_node_idx == BH_FE_FX_SRC_DEFAULT_GRAY) {
                head_node->payload.main.r = BH_FE_FX_SMOKE_DEFAULT_RGB;
                head_node->payload.main.g = BH_FE_FX_SMOKE_DEFAULT_RGB;
                head_node->payload.main.b = BH_FE_FX_SMOKE_DEFAULT_RGB;
                head_node->payload.main.state.smoke.alpha = BH_FE_FX_SMOKE_DEFAULT_TARGET;
                head_node->payload.main.state.smoke.fade_tick = BH_FE_FX_SMOKE_DEFAULT_TARGET;
                head_node->payload.main.state.smoke.target_b = BH_FE_FX_SMOKE_DEFAULT_TARGET;
            } else {
                const BhFeFxNode *src_node = &nodes[source_node_idx];
                const BhFeFxNode *src_next = &nodes[src_node->next];

                head_node->payload.main.r = src_node->payload.main.r;
                head_node->payload.main.g = src_node->payload.main.g;
                head_node->payload.main.b = src_node->payload.main.b;
                head_node->payload.main.state.smoke.alpha = src_next->payload.link.data.target_rgb.r;
                head_node->payload.main.state.smoke.fade_tick = src_next->payload.link.data.target_rgb.g;
                head_node->payload.main.state.smoke.target_b = src_next->payload.link.data.target_rgb.b;
            }

            head_node->payload.main.pos_x = pos_x;
            head_node->payload.main.pos_y = pos_y;
            head_node->payload.main.pos_z = pos_z;
            lists[list_id].parent_node = parent_node_idx;
        }
    }

    return (s8)list_id;
}

/* Appends a new smoke puff node to an active smoke trail list. */
void Fe_Task_163(s16 pos_x, s16 pos_y, s16 pos_z, u8 list_id) {
    BhFeFxList *lists = Fe_GetFxLists();
    BhFeFxNode *nodes = Fe_GetFxNodes();

    if (((s32)list_id < BH_FE_FX_LIST_CAPACITY) && (list_id != BH_FE_FX_LIST_NONE)) {
        const BhFeFxList *list = &lists[list_id];

        if (list->type == BH_FE_FX_LIST_TYPE_SMOKE) {
            s16 node_idx = Fe_Task_134(list_id);

            if (node_idx != BH_FE_FX_NODE_NONE) {
                BhFeFxNode *puff = &nodes[node_idx];
                const BhFeFxNode *head = &nodes[list->head];

                puff->payload.main.pos_x = pos_x;
                puff->payload.main.pos_y = pos_y;
                puff->payload.main.pos_z = pos_z;
                puff->scale = (s16)((Core_Routine_037() % 15) + 0x1E);
                puff->payload.main.state.smoke.alpha = BH_FE_FX_TRAIL_ALPHA_INIT;
                puff->payload.main.r = head->payload.main.r;
                puff->payload.main.g = head->payload.main.g;
                puff->payload.main.b = head->payload.main.b;
            }
        }
    }
}

/* Updates a smoke trail list: syncs head position, interpolates puff RGB toward target, rises, grows, and fades out. */
void Fe_Task_164(s32 list_id_arg) {
    u8 list_id = (u8)(list_id_arg & 0xFF);
    BhFeFxList *lists = Fe_GetFxLists();
    BhFeFxNode *nodes = Fe_GetFxNodes();
    BhFeFxList *list = &lists[list_id];
    const BhFeFxNode *parent_node = &nodes[list->parent_node];
    BhFeFxNode *head_node = &nodes[list->head];
    s16 cur_idx;

    head_node->payload.main.pos_x = parent_node->payload.main.pos_x;
    head_node->payload.main.pos_y = parent_node->payload.main.pos_y;
    head_node->payload.main.pos_z = parent_node->payload.main.pos_z;

    cur_idx = head_node->next;
    while ((cur_idx != BH_FE_FX_NODE_END) && (cur_idx != BH_FE_FX_NODE_EMPTY)) {
        BhFeFxNode *puff = &nodes[cur_idx];
        s16 next_idx = puff->next;

        if ((s32)puff->payload.main.state.smoke.alpha < BH_FE_FX_TRAIL_ALPHA_MIN) {
            Fe_Task_137(cur_idx, list_id);
            if (list->count == 1U) {
                Fe_Task_137(list->head, list_id);
                Fe_Task_133(list_id);
                return;
            }
            cur_idx = next_idx;
            continue;
        }

        {
            s8 steps_left = (s8)(BH_FE_FX_TRAIL_FADE_STEPS - (s32)puff->payload.main.state.smoke.fade_tick);

            if (steps_left > 0) {
                u8 cur_r = puff->payload.main.r;
                u8 cur_g = puff->payload.main.g;
                u8 cur_b = puff->payload.main.b;

                puff->payload.main.r =
                    (u8)(cur_r - (((s32)cur_r - (s32)head_node->payload.main.state.smoke.alpha) / (s32)steps_left));
                puff->payload.main.g =
                    (u8)(cur_g - (((s32)cur_g - (s32)head_node->payload.main.state.smoke.fade_tick) / (s32)steps_left));
                puff->payload.main.b =
                    (u8)(cur_b - (((s32)cur_b - (s32)head_node->payload.main.state.smoke.target_b) / (s32)steps_left));
            }
        }

        puff->payload.main.pos_y = (s16)(puff->payload.main.pos_y + (Core_Routine_037() % 2) + 1);
        puff->scale = (s16)(puff->scale + (Core_Routine_037() % 3) + 2);
        puff->payload.main.state.smoke.fade_tick = (u8)(puff->payload.main.state.smoke.fade_tick + 1U);
        puff->payload.main.state.smoke.alpha = (u8)(puff->payload.main.state.smoke.alpha - BH_FE_FX_TRAIL_ALPHA_STEP);
        cur_idx = puff->next;
    }
}

/* Sets up IA16 smoke texture RDP state and renders all billboarded puffs in a smoke trail list. */
void Fe_Task_165(s32 list_id_arg) {
    u8 list_id = (u8)(list_id_arg & 0xFF);
    const BhFeFxList *lists = Fe_GetFxLists();
    BhFeFxNode *nodes = Fe_GetFxNodes();
    void *billboard_pos_raw = &gFeData_0267;
    Vec3f *billboard_pos = billboard_pos_raw;
    s16 cur_idx;

    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETCOMBINE_SMOKE_HI, BH_FE_GFX_COMBINE_SMOKE_LO);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETTIMG_IA16, Fe_PtrToAddr(gRspSegment_0029) & BH_FE_PHYS_ADDR_MASK);
    Fe_EmitGfxCmd(BH_FE_GFX_SETTILE_LOAD, BH_FE_GFX_SMOKE_TILE_LOAD_W1);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPLOADSYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_LOADBLOCK, BH_FE_GFX_SMOKE_LOADBLOCK_W1);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETTILE_DRAW, BH_FE_GFX_SMOKE_TILE_DRAW_W1);
    Fe_EmitGfxCmd(BH_FE_GFX_SETTILESIZE, BH_FE_GFX_SMOKE_TILESIZE_32X32);

    gFeData_0270 = BH_FE_FX_SMOKE_TEX_SIZE;
    gFeData_0271 = BH_FE_FX_SMOKE_TEX_SIZE;

    cur_idx = nodes[lists[list_id].head].next;
    while ((cur_idx != BH_FE_FX_NODE_END) && (cur_idx != BH_FE_FX_NODE_EMPTY)) {
        BhFeFxNode *puff = &nodes[cur_idx];

        billboard_pos->x = (f32)puff->payload.main.pos_x;
        billboard_pos->y = (f32)puff->payload.main.pos_y;
        billboard_pos->z = (f32)puff->payload.main.pos_z;
        gFeData_0268 = Fe_PtrToAddr(&puff->payload.main.r);
        gFeData_0269 = puff->payload.main.state.smoke.alpha;
        gFeFlt_0038 = (f32)puff->scale;
        Fe_Task_188();
        cur_idx = puff->next;
    }
}

/* Spawns an expanding ground ripple/ring effect on list 0x93 if capacity permits. */
void Fe_Task_166(s16 pos_x, s16 pos_z, u16 scale, u8 r, u8 g, u8 b, u8 style) {
    if ((s32)gFeData_0277 < BH_FE_FX_MAX_RING_COUNT) {
        s16 node_idx = Fe_Task_134(BH_FE_FX_LIST_RING);

        if (node_idx != BH_FE_FX_NODE_NONE) {
            BhFeFxNode *ring = &Fe_GetFxNodes()[node_idx];
            u8 grow_step;

            ring->payload.main.pos_y = 0;
            ring->payload.main.state.ring.age = 0U;
            ring->scale = (s16)scale;
            ring->payload.main.pos_x = pos_x;
            ring->payload.main.pos_z = pos_z;
            ring->payload.main.state.ring.style = style;
            ring->payload.main.r = r;
            ring->payload.main.g = g;
            ring->payload.main.b = b;

            grow_step = (u8)((s32)scale / 2);
            ring->payload.main.state.ring.grow_step = (grow_step == 0U) ? 1U : grow_step;
        }
    }
}

/* Advances all active ripple/ring effects on list 0x93, expanding scale for the first 4 frames. */
void Fe_Task_167(void) {
    BhFeFxNode *nodes = Fe_GetFxNodes();
    s16 cur_idx = gFeData_0278;

    while ((cur_idx != BH_FE_FX_NODE_END) && (cur_idx != BH_FE_FX_NODE_EMPTY)) {
        BhFeFxNode *ring = &nodes[cur_idx];

        if ((s32)ring->payload.main.state.ring.age < BH_FE_FX_RING_GROW_FRAMES) {
            ring->scale = (s16)(ring->scale + (s16)ring->payload.main.state.ring.grow_step);
        }
        ring->payload.main.state.ring.age = (u8)(ring->payload.main.state.ring.age + 1U);
        cur_idx = ring->next;
    }
}
