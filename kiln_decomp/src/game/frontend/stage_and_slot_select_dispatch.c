/* Frontend blast/explosion 3-node effect tuple simulation and RDP/RSP billboard display list emission. */
#include "game_api.h"
#include "frontend/stage_and_slot_select_dispatch.h"

STATIC_ASSERT(sizeof(BhFeBlastGfxCmd) == 8, "BhFeBlastGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhFeBlastNode) == 0x1C, "BhFeBlastNode must be 0x1C bytes");
STATIC_ASSERT(offsetof(BhFeBlastNode, payload) == 0x08, "BhFeBlastNode.payload must be at 0x08");
STATIC_ASSERT(offsetof(BhFeBlastMainData, age) == 0x0C, "BhFeBlastMainData.age must be at payload+0x0C");
STATIC_ASSERT(offsetof(BhFeBlastStateData, anim_speed) == 0x0B, "BhFeBlastStateData.anim_speed must be at payload+0x0B");
STATIC_ASSERT(offsetof(BhFeBlastRenderData, render_style) == 0x08, "BhFeBlastRenderData.render_style must be at payload+0x08");

/* Converts a 32-bit guest/segment address into a generic pointer without pointer casts. */
static void *Fe_BlastAddrToPtr(u32 addr) {
    BhFeBlastAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic pointer into a 32-bit address word without pointer casts. */
static u32 Fe_BlastPtrToAddr(void *ptr) {
    BhFeBlastAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base pointer to the frontend effect node pool. */
static BhFeBlastNode *Fe_GetBlastNodes(void) {
    void *nodes_raw = &gFeData_0284;

    return nodes_raw;
}

/* Appends one 64-bit RSP/RDP command pair to the active display list cursor. */
static void Fe_EmitBlastGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = Fe_BlastAddrToPtr(gBhState_0023);
    BhFeBlastGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhFeBlastGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Emits shared RSP/RDP pipeline setup commands for blast particle rendering. */
static void Fe_EmitBlastSetupState(u32 cycle_mode, u32 geom_clear_bits, u32 render_mode) {
    Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_RDPPIPESYNC, 0U);
    Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_OTHER_H_CYCLE, cycle_mode);
    Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_CLEAR_GEOM, geom_clear_bits);
    Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_RDPPIPESYNC, 0U);
    Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_SET_GEOM, BH_FE_BLAST_GEOM_ZBUFFER);
    Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_TEXTURE, BH_FE_BLAST_TEX_SCALE_HALF);
    Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_OTHER_H_FILT, BH_FE_BLAST_FILT_BILERP);
    Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_OTHER_H_CONV, 0U);
    Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_OTHER_H_PERSP, BH_FE_BLAST_PERSP_ENABLE);
    Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_OTHERMODE_L, render_mode);
    Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_OTHER_H_TLUT, 0U);
}

/* Emits the billboard transform matrix, roll matrix, quad display list call, and matrix pops. */
static void Fe_EmitBlastBillboard(Vec3s *pos, Vec3s *rot, Vec3s *roll_rot, Vec3s *scale) {
    void *mtx_raw;
    s32 *mtx_ptr;

    gBhState_0024 += BH_FE_BLAST_MTX_BYTES;
    mtx_raw = Fe_BlastAddrToPtr((u32)gBhState_0024);
    mtx_ptr = mtx_raw;
    Render_Routine_003(&pos->x, rot, &scale->x, mtx_ptr);

    Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_MTX_LOAD, (u32)gBhState_0024 & BH_FE_BLAST_PHYS_ADDR_MASK);

    gBhState_0024 += BH_FE_BLAST_MTX_BYTES;
    gBhState_0024 += BH_FE_BLAST_MTX_BYTES;
    mtx_raw = Fe_BlastAddrToPtr((u32)gBhState_0024);
    mtx_ptr = mtx_raw;
    Render_Routine_003(NULL, roll_rot, NULL, mtx_ptr);

    Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_MTX_LOAD, (u32)gBhState_0024 & BH_FE_BLAST_PHYS_ADDR_MASK);

    gBhState_0024 += BH_FE_BLAST_MTX_BYTES;
    Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_DL, Fe_BlastPtrToAddr(gRspSegment_0044));
    Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_POPMTX, 0U);
    Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_POPMTX, 0U);
}

/* Advances all active 3-node blast particle tuples: updates scale, alpha fade, color interpolation, and texture frame. */
void Fe_Task_154(void) {
    BhFeBlastNode *nodes = Fe_GetBlastNodes();
    s16 cur_idx = gFeData_0281;

    while ((cur_idx != BH_FE_BLAST_NODE_END) && (cur_idx != BH_FE_BLAST_NODE_EMPTY)) {
        BhFeBlastNode *node0 = &nodes[cur_idx];
        BhFeBlastNode *node1 = &nodes[node0->next];
        BhFeBlastNode *node2 = &nodes[node1->next];
        u8 age;
        u8 anim_speed;

        if ((s32)node0->payload.main.age >= (BH_FE_BLAST_MAX_FRAMES / (s32)node1->payload.state.anim_speed)) {
            s16 next_idx = node2->next;

            Fe_Task_138(cur_idx, (s8)BH_FE_BLAST_LIST_ID);
            cur_idx = next_idx;
            continue;
        }

        age = node0->payload.main.age;
        if (age == 0U) {
            node2->payload.render.scale_factor = (u16)((Core_Routine_037() % 11) + 0x3C);
        } else if (age == 1U) {
            node2->payload.render.scale_factor =
                (u16)(node2->payload.render.scale_factor + (Core_Routine_037() % 11) + 0x0F);
        } else {
            anim_speed = node1->payload.state.anim_speed;
            if ((s32)age < (BH_FE_BLAST_PHASE_EXPAND_FAST / (s32)anim_speed)) {
                node2->payload.render.scale_factor =
                    (u16)(node2->payload.render.scale_factor + (((Core_Routine_037() % 5) + 5) * (s32)anim_speed));
            } else if ((s32)age < (BH_FE_BLAST_PHASE_FADE_ENV / (s32)anim_speed)) {
                node2->payload.render.scale_factor =
                    (u16)(node2->payload.render.scale_factor + (((Core_Routine_037() % 4) + 4) * (s32)anim_speed));
                node1->payload.state.env_alpha =
                    (u8)(node1->payload.state.env_alpha - (((Core_Routine_037() % 7) + 7) * (s32)node1->payload.state.anim_speed));
            } else if ((s32)age < (BH_FE_BLAST_PHASE_FADE_BOTH / (s32)anim_speed)) {
                node2->payload.render.scale_factor =
                    (u16)(node2->payload.render.scale_factor + (((Core_Routine_037() % 4) + 3) * (s32)anim_speed));
                anim_speed = node1->payload.state.anim_speed;
                node1->payload.state.prim_alpha =
                    (u8)(node1->payload.state.prim_alpha - (((Core_Routine_037() % 5) + 3) * (s32)anim_speed));
                if (((s32)anim_speed * BH_FE_BLAST_ENV_GUARD_MID) < (s32)node1->payload.state.env_alpha) {
                    node1->payload.state.env_alpha =
                        (u8)(node1->payload.state.env_alpha - (((Core_Routine_037() % 7) + 7) * (s32)node1->payload.state.anim_speed));
                }
            } else if ((s32)age < (BH_FE_BLAST_PHASE_FADE_FAST / (s32)anim_speed)) {
                node2->payload.render.scale_factor =
                    (u16)(node2->payload.render.scale_factor + (((Core_Routine_037() % 3) + 2) * (s32)anim_speed));
                anim_speed = node1->payload.state.anim_speed;
                node1->payload.state.prim_alpha =
                    (u8)(node1->payload.state.prim_alpha - (((Core_Routine_037() % 5) + 3) * (s32)anim_speed));
                if (((s32)anim_speed * BH_FE_BLAST_ENV_GUARD_LATE) < (s32)node1->payload.state.env_alpha) {
                    node1->payload.state.env_alpha =
                        (u8)(node1->payload.state.env_alpha - (((Core_Routine_037() % 14) + 0x0C) * (s32)node1->payload.state.anim_speed));
                }
            } else {
                node2->payload.render.scale_factor =
                    (u16)(node2->payload.render.scale_factor + (((Core_Routine_037() % 2) + 2) * (s32)anim_speed));
                if (((s32)node1->payload.state.anim_speed * BH_FE_BLAST_ENV_GUARD_LATE) < (s32)node1->payload.state.env_alpha) {
                    node1->payload.state.env_alpha =
                        (u8)(node1->payload.state.env_alpha - (((Core_Routine_037() % 14) + 0x0C) * (s32)node1->payload.state.anim_speed));
                }
                if (((s32)node1->payload.state.anim_speed * BH_FE_BLAST_PRIM_GUARD_LATE) < (s32)node1->payload.state.prim_alpha) {
                    node1->payload.state.prim_alpha =
                        (u8)(node1->payload.state.prim_alpha - (((Core_Routine_037() % 15) + 0x16) * (s32)node1->payload.state.anim_speed));
                }
            }
        }

        age = node0->payload.main.age;
        if ((s32)age >= BH_FE_BLAST_COLOR_LERP_AGE) {
            s32 steps_left = ((BH_FE_BLAST_MAX_FRAMES / (s32)node1->payload.state.anim_speed) - (s32)age) & 0xFF;
            s32 ch;

            for (ch = 0; ch < BH_FE_BLAST_COLOR_CHANNELS; ch++) {
                u8 cur_val = node0->payload.main.cur_colors[ch];
                u8 tgt_val = node1->payload.state.target_colors[ch];

                node0->payload.main.cur_colors[ch] =
                    (u8)(cur_val - (((s32)cur_val - (s32)tgt_val) / steps_left));
            }
        }

        node2->payload.render.scale_bias_x = (u8)(node2->payload.render.scale_bias_x + node2->payload.render.scale_step_x);
        node2->payload.render.scale_bias_y = (u8)(node2->payload.render.scale_bias_y + node2->payload.render.scale_step_y);
        node2->payload.render.scale_bias_z = (u8)(node2->payload.render.scale_bias_z + node2->payload.render.scale_step_z);

        node1->payload.state.frame_idx = (u8)(node1->payload.state.frame_idx + 1U);
        if (node1->payload.state.frame_idx == BH_FE_BLAST_TEX_FRAME_COUNT) {
            node1->payload.state.frame_idx = 0U;
        }

        node0->payload.main.age = (u8)(node0->payload.main.age + 1U);
        cur_idx = node2->next;
    }
}

/* Emits RSP/RDP state, texture tile loads, and billboarded model matrices for all active blast particle tuples. */
void Fe_Task_155(void) {
    BhFeBlastNode *nodes = Fe_GetBlastNodes();
    void *cam_delta_raw = &gFeData_0262;
    const Vec3f *cam_delta = cam_delta_raw;
    void *cam_pos_raw = &gFeData_0263;
    const Vec3f *cam_pos = cam_pos_raw;
    s16 cur_idx = gFeData_0281;

    Fe_EmitBlastSetupState(BH_FE_BLAST_CYCLE_2CYCLE, BH_FE_BLAST_GEOM_SHADE_CLEAR, BH_FE_BLAST_RMODE_DEFAULT);
    Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_OTHER_H_LOD, 0U);
    Fe_EmitBlastGfxCmd(BH_FE_BLAST_COMBINE_INIT_HI, BH_FE_BLAST_COMBINE_INIT_LO);
    Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_RDPPIPESYNC, 0U);

    while ((cur_idx != BH_FE_BLAST_NODE_EMPTY) && (cur_idx != BH_FE_BLAST_NODE_END)) {
        BhFeBlastNode *node0 = &nodes[cur_idx];
        BhFeBlastNode *node1 = &nodes[node0->next];
        BhFeBlastNode *node2 = &nodes[node1->next];
        s16 base_scale;
        Vec3s pos;
        Vec3s rot;
        Vec3s roll_rot;
        Vec3s scale;
        f32 dx;
        f32 dz;
        f32 horiz_dist;

        base_scale = (s16)(s32)((f64)(f32)node0->scale *
                                ((f64)(f32)node2->payload.render.scale_factor * BH_FE_BLAST_SCALE_INV_32) *
                                BH_FE_BLAST_SCALE_MULT);

        scale.x = (s16)(s32)((f32)(((f64)(f32)node2->payload.render.scale_bias_x / BH_FE_BLAST_COLOR_DIV) + 1.0) *
                             (f32)base_scale);
        scale.y = (s16)(s32)((f32)(((f64)(f32)node2->payload.render.scale_bias_y / BH_FE_BLAST_COLOR_DIV) + 1.0) *
                             (f32)base_scale);
        scale.z = (s16)(s32)((f32)(((f64)(f32)node2->payload.render.scale_bias_z / BH_FE_BLAST_COLOR_DIV) + 1.0) *
                             (f32)base_scale);

        pos.x = node0->payload.main.pos_x;
        pos.y = node0->payload.main.pos_y;
        pos.z = node0->payload.main.pos_z;

        dx = (cam_pos->x * BH_FE_BLAST_POS_WORLD_SCALE) - (f32)pos.x;
        dz = (cam_pos->z * BH_FE_BLAST_POS_WORLD_SCALE) - (f32)pos.z;
        horiz_dist = sqrtf((dx * dx) + (dz * dz));

        roll_rot.x = 0;
        roll_rot.y = (s16)((u32)node1->payload.state.rot_y << 8);
        roll_rot.z = 0;

        rot.x = (s16)(Core_Routine_035(cam_delta->z, cam_delta->x) + BH_FE_BLAST_ANGLE_HALF_TURN);
        rot.y = (s16)BH_FE_BLAST_ANGLE_HALF_TURN;
        rot.z = (s16)(BH_FE_BLAST_ANGLE_QUARTER_TURN -
                      Core_Routine_035((gFeFlt_0037 * BH_FE_BLAST_POS_WORLD_SCALE) - (f32)pos.y, horiz_dist));

        if (node2->payload.render.render_style == BH_FE_BLAST_STYLE_SHOCKWAVE) {
            s16 shock_scale = (s16)(s32)((f64)(f32)node0->scale *
                                         ((f64)(f32)node2->payload.render.scale_factor * BH_FE_BLAST_SCALE_INV_32) *
                                         BH_FE_BLAST_SCALE_MULT);

            scale.x = (s16)(shock_scale + ((s32)node0->payload.main.age * BH_FE_BLAST_STRETCH_STEP));
            scale.y = shock_scale;
            scale.z = shock_scale;

            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_SETPRIMCOLOR,
                               BH_FE_BLAST_COLOR_WHITE_RGB | (u32)node1->payload.state.prim_alpha);
            Fe_EmitBlastSetupState(0U, BH_FE_BLAST_GEOM_SHOCKWAVE_CLR, BH_FE_BLAST_RMODE_SHOCKWAVE);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_RDPPIPESYNC, 0U);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_SETTIMG_RGBA16,
                               Fe_BlastPtrToAddr(&gFeData_0102) & BH_FE_BLAST_PHYS_ADDR_MASK);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_SETTILE_RGBA16, BH_FE_BLAST_TILE_LOAD_W1_SHOCK);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_RDPLOADSYNC, 0U);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_LOADBLOCK, BH_FE_BLAST_LOADBLOCK_W1_SHOCK);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_RDPPIPESYNC, 0U);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_SETTILE_RGBA16D, BH_FE_BLAST_TILE_DRAW_W1_T0);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_SETTILESIZE, BH_FE_BLAST_TILESIZE_W1_T0);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_COMBINE_SHOCK_HI, BH_FE_BLAST_COMBINE_SHOCK_LO);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_RDPPIPESYNC, 0U);
        } else {
            u32 tex_offset = (u32)node1->payload.state.frame_idx << BH_FE_BLAST_TEX_STRIDE_SHIFT;

            if (node2->payload.render.render_style == BH_FE_BLAST_STYLE_OPAQUE_COMBINE) {
                Fe_EmitBlastGfxCmd(BH_FE_BLAST_COMBINE_OPA_HI, BH_FE_BLAST_COMBINE_OPA_LO);
                Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_RDPPIPESYNC, 0U);
            }

            if ((s32)node0->payload.main.age < BH_FE_BLAST_COLOR_LERP_AGE) {
                Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_SETPRIMCOLOR, BH_FE_BLAST_COLOR_WHITE);
                Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_SETENVCOLOR, BH_FE_BLAST_COLOR_WHITE);
            } else {
                u32 prim_color = ((u32)node0->payload.main.cur_colors[0] << 24) |
                                 ((u32)node0->payload.main.cur_colors[1] << 16) |
                                 ((u32)node0->payload.main.cur_colors[2] << 8) |
                                 (u32)node1->payload.state.prim_alpha;
                u32 env_color = ((u32)node0->payload.main.cur_colors[3] << 24) |
                                ((u32)node0->payload.main.cur_colors[4] << 16) |
                                ((u32)node0->payload.main.cur_colors[5] << 8) |
                                (u32)node1->payload.state.env_alpha;

                Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_SETPRIMCOLOR, prim_color);
                Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_SETENVCOLOR, env_color);
            }

            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_SETTIMG_IA16,
                               Fe_BlastPtrToAddr(&gRspSegment_0042[tex_offset]) & BH_FE_BLAST_PHYS_ADDR_MASK);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_SETTILE_IA_T0, BH_FE_BLAST_TILE_LOAD_W1_T0);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_RDPLOADSYNC, 0U);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_LOADBLOCK, BH_FE_BLAST_LOADBLOCK_W1_T0);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_RDPPIPESYNC, 0U);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_SETTILE_DRAW_T0, BH_FE_BLAST_TILE_DRAW_W1_T0);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_SETTILESIZE, BH_FE_BLAST_TILESIZE_W1_T0);

            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_SETTIMG_IA16,
                               Fe_BlastPtrToAddr(&gRspSegment_0043[tex_offset]) & BH_FE_BLAST_PHYS_ADDR_MASK);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_SETTILE_IA_T1, BH_FE_BLAST_TILE_LOAD_W1_T1);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_RDPLOADSYNC, 0U);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_LOADBLOCK, BH_FE_BLAST_LOADBLOCK_W1_T1);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_RDPPIPESYNC, 0U);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_SETTILE_DRAW_T1, BH_FE_BLAST_TILE_DRAW_W1_T1);
            Fe_EmitBlastGfxCmd(BH_FE_BLAST_GFX_SETTILESIZE, BH_FE_BLAST_TILESIZE_W1_T1);
        }

        Fe_EmitBlastBillboard(&pos, &rot, &roll_rot, &scale);
        cur_idx = node2->next;
    }
}
