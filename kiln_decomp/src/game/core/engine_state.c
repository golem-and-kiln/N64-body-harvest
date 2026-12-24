/* Screen-transition framebuffer grid effects, assertion stub, and N64 boot thread initialization. */
#include "game_api.h"
#include "core/engine_state.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

static void *Core_HandleFromAddr(u32 addr) {
    BhCoreHandle handle = { 0 };

    handle.addr = (uintptr_t)addr;
    return handle.ptr;
}

static u32 Core_ExtractAddr(void *ptr) {
    BhCoreHandle handle = { 0 };

    handle.ptr = ptr;
    return (u32)handle.addr;
}

static u32 Core_K0PhysAddr(void *ptr) {
    BhCoreHandle handle = { 0 };

    handle.ptr = ptr;
    return (u32)(handle.addr & BH_K0_TO_PHYS_MASK);
}

static void Core_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = Core_HandleFromAddr(gBhState_0023);
    EngineStateBhGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(EngineStateBhGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

static void Core_ClearThreadHeader(void *thread_mem) {
    BhBootThreadHead *thread = thread_mem;

    thread->next = NULL;
    thread->queue = NULL;
}

static void Core_EvalFxCorner(BhScreenFxDesc *desc, s16 col, s16 row, s16 corner_dx, s16 corner_dy,
                              s16 start_x, s16 start_y, BhVtx *out_vtx) {
    gBhState_0253 = start_x;
    gBhState_0254 = start_y;
    gBhState_0255 = 0;
    desc->vertex_fn(col, row, corner_dx, corner_dy);
    out_vtx->x = gBhState_0253;
    out_vtx->y = gBhState_0254;
    out_vtx->z = gBhState_0255;
}

void Core_Routine_038(s16 col, s16 row, s16 corner_dx, s16 corner_dy) {
    s32 center_x = (col >= BH_FX_WARP_SPLIT_COL) ? BH_FX_WARP_CENTER_X_HI : BH_FX_WARP_CENTER_X_LO;
    s32 center_y = (row >= BH_FX_WARP_SPLIT_ROW) ? BH_FX_WARP_CENTER_Y_HI : BH_FX_WARP_CENTER_Y_LO;
    s32 dx = (col + corner_dx) - center_x;
    s32 dy = (row + corner_dy) - center_y;
    s32 dist_sq = (dx * dx) + (dy * dy);
    f32 warp_scale = (f32)((BH_FX_WARP_SCALE_MAX -
        (f64)(f32)((gBhState_0252 * 2 * (BH_FX_WARP_RADIUS_SQ - dist_sq)) + (gBhState_0252 * dist_sq))) /
        BH_FX_WARP_SCALE_MAX);

    if (row >= BH_FX_WARP_SPLIT_ROW) {
        gBhState_0254 = (s16)(s32)(((f32)(gBhState_0254 + BH_FX_WARP_HALF_TILE_Y) * warp_scale) -
                                   (f32)BH_FX_WARP_HALF_TILE_Y);
    } else {
        gBhState_0254 = (s16)(s32)(((f32)(gBhState_0254 - BH_FX_WARP_HALF_TILE_Y) * warp_scale) +
                                   (f32)BH_FX_WARP_HALF_TILE_Y);
    }

    if (col >= BH_FX_WARP_SPLIT_COL) {
        gBhState_0253 = (s16)(s32)(((f32)(gBhState_0253 - BH_FX_WARP_HALF_TILE_X) * warp_scale) +
                                   (f32)BH_FX_WARP_HALF_TILE_X);
    } else {
        gBhState_0253 = (s16)(s32)(((f32)(gBhState_0253 + BH_FX_WARP_HALF_TILE_X) * warp_scale) -
                                   (f32)BH_FX_WARP_HALF_TILE_X);
    }
}

void Core_Routine_039(s16 col, s16 row, s16 corner_dx, s16 corner_dy) {
    void *motion_raw = Core_HandleFromAddr(gBhState_0258);
    BhTileMotionState *motion = motion_raw;

    (void)col;
    (void)row;
    motion->pos_x = motion->pos_x + motion->vel_x;
    motion->pos_y = motion->pos_y + motion->vel_y;
    motion->vel_y = (f32)((f64)motion->vel_y + BH_FX_FALL_GRAVITY);
    gBhState_0253 = (s16)(s32)(motion->pos_x + (f32)(corner_dx << 8));
    gBhState_0254 = (s16)(s32)(-motion->pos_y - (f32)(corner_dy << 8));
    gBhState_0255 = 0;
}

void Core_Routine_040(s32 width, s32 height) {
    gBhState_0259 = width;
    gBhState_0260 = height;
}

void Core_Routine_041(s32 effect_id) {
    void *table_raw = &gBhConst_0046;
    BhScreenFxDesc *table = table_raw;
    BhScreenFxDesc *desc = &table[effect_id];
    void *runner_raw = &gBhState_0257;
    BhScreenFxRunner *runner = runner_raw;
    BhCoreFnBridge fn_bridge;

    runner->desc = desc;
    gBhState_0252 = desc->initial_intensity;
    runner->step_speed = desc->initial_speed;
    gBhState_0256 = 0;

    fn_bridge.void_fn = BhMemory_CopyFramebufferWords;
    fn_bridge.copy_fb_fn(&gArenaWork_0115, &gArenaWork_0118);
}

s32 Core_Routine_042(s32 value) {
    return value * value;
}

s32 Core_Routine_043(void) {
    void *runner_raw = &gBhState_0257;
    BhScreenFxRunner *runner = runner_raw;
    BhScreenFxDesc *desc = runner->desc;
    BhCoreFnBridge fn_bridge;
    u16 persp_norm = 0;
    s16 rot_vec[3];
    s16 y_align;
    f32 cos_half_fov;
    f32 eye_z;
    s32 tile_w = gBhState_0259 / BH_FX_GRID_COLS;
    s32 half_neg_w = -gBhState_0259 / 2;
    s32 top_y = BH_FX_HALF_SCREEN_Y;
    s32 y_end = BH_FX_TILE_HEIGHT;
    s32 tex_t0 = 0;
    s32 y_start = 0;
    u32 fb_src_addr = Core_ExtractAddr(&gArenaWork_0118);
    s16 row;

    Core_EmitGfxCmd(BH_GFX_DP_PIPESYNC_HI, 0);
    Core_EmitGfxCmd(BH_GFX_DP_TILESYNC_HI, 0);
    Core_EmitGfxCmd(BH_GFX_SP_CLEAR_GEOM_HI, BH_GFX_SP_CLEAR_GEOM_LO);
    Core_EmitGfxCmd(BH_GFX_DP_RENDERMODE_HI, BH_GFX_DP_RENDERMODE_LO);
    Core_EmitGfxCmd(BH_GFX_SP_TEXTURE_HI, BH_GFX_SP_TEXTURE_LO);
    Core_EmitGfxCmd(BH_GFX_DP_OTHERMODE_H1_HI, BH_GFX_DP_OTHERMODE_H1_LO);
    Core_EmitGfxCmd(BH_GFX_DP_OTHERMODE_H2_HI, 0);

    fn_bridge.sdk_rotate_fn = guRotate;
    fn_bridge.persp_fn(Core_HandleFromAddr((u32)gBhState_0024), &persp_norm, BH_FX_FOV_DEGREES,
                       (f32)gBhState_0259 / (f32)gBhState_0260,
                       BH_FX_NEAR_PLANE, BH_FX_FAR_PLANE, BH_FX_PERSP_SCALE);
    Core_EmitGfxCmd(BH_GFX_SP_PERSPNORM_HI, Core_ExtractAddr(&persp_norm));
    Core_EmitGfxCmd(BH_GFX_SP_MTX_PROJ_LOAD_HI, (u32)gBhState_0024 & BH_K0_TO_PHYS_MASK);
    gBhState_0024 += (s32)BH_GFX_MTX_SIZE;

    cos_half_fov = cosf(BH_FX_HALF_FOV_RAD);
    eye_z = (f32)gBhState_0260 / ((cos_half_fov / sinf(BH_FX_HALF_FOV_RAD)) * 2.0f);
    fn_bridge.sdk_persp_fn = guPerspective;
    fn_bridge.lookat_fn(Core_HandleFromAddr((u32)gBhState_0024), 0.0f, 0.0f, eye_z,
                        0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
    Core_EmitGfxCmd(BH_GFX_SP_MTX_MV_LOAD_HI, (u32)gBhState_0024 & BH_K0_TO_PHYS_MASK);
    gBhState_0024 += (s32)BH_GFX_MTX_SIZE;

    Core_EmitGfxCmd(BH_GFX_SP_MTX_MV_MUL_HI, Core_K0PhysAddr(&gBhConst_0017));

    y_align = (s16)(BH_FX_TILE_HEIGHT - (gBhState_0260 % BH_FX_TILE_HEIGHT));
    if (y_align == BH_FX_TILE_HEIGHT) {
        y_align = 0;
    }
    rot_vec[0] = 0;
    rot_vec[1] = (s16)(-y_align);
    rot_vec[2] = 0;
    Render_Routine_003(rot_vec, NULL, NULL, Core_HandleFromAddr((u32)gBhState_0024));
    Core_EmitGfxCmd(BH_GFX_SP_MTX_MODEL_MUL_HI, (u32)gBhState_0024 & BH_K0_TO_PHYS_MASK);
    gBhState_0024 += (s32)BH_GFX_MTX_SIZE;

    for (row = 0; row < BH_FX_GRID_ROWS; row++) {
        u32 uls_y = (u32)(y_start * 4) & 0xFFFU;
        s32 x_start = 0;
        s32 x_end = tile_w;
        s32 screen_x = half_neg_w;
        s32 tex_s0 = 0;
        s16 col;

        for (col = 0; col < BH_FX_GRID_COLS; col++) {
            void *vtx_raw = Core_HandleFromAddr(gBhState_0040);
            BhVtx *vtx = vtx_raw;
            s32 clamped_x_end = (x_end > gBhState_0259) ? gBhState_0259 : x_end;
            s32 clamped_y_end = (y_end > gBhState_0260) ? gBhState_0260 : y_end;
            s16 bot_y = (s16)(BH_FX_HALF_SCREEN_Y - clamped_y_end);
            s16 right_x = (s16)(clamped_x_end + half_neg_w);
            s16 tc_s1 = (s16)(clamped_x_end << 6);
            s16 tc_t1 = (s16)(clamped_y_end << 6);
            u32 line_words = (u32)((((clamped_x_end - x_start) * 2) + 9) >> 3) & 0x1FFU;
            u32 uls_x = (u32)(x_start * 4) & 0xFFFU;
            u32 lrs_x = (u32)(clamped_x_end * 4) & 0xFFFU;
            u32 lrs_y = (u32)(clamped_y_end * 4) & 0xFFFU;

            gBhState_0040 += (u32)(sizeof(BhVtx) * 4U);

            Core_EvalFxCorner(desc, col, row, 0, 1, (s16)screen_x, bot_y, &vtx[0]);
            Core_EvalFxCorner(desc, col, row, 1, 1, right_x, bot_y, &vtx[1]);
            Core_EvalFxCorner(desc, col, row, 0, 0, (s16)screen_x, (s16)top_y, &vtx[2]);

            gBhState_0253 = right_x;
            gBhState_0254 = (s16)top_y;
            gBhState_0255 = 0;
            if (gBhState_0259 < gBhState_0253) {
                gBhState_0253 = (s16)gBhState_0259;
            }
            desc->vertex_fn(col, row, 1, 0);
            vtx[3].x = gBhState_0253;
            vtx[3].y = gBhState_0254;
            vtx[3].z = gBhState_0255;

            vtx[0].s = (s16)tex_s0;
            vtx[2].s = (s16)tex_s0;
            vtx[0].t = tc_t1;
            vtx[1].t = tc_t1;
            vtx[1].s = tc_s1;
            vtx[3].s = tc_s1;
            vtx[2].t = (s16)tex_t0;
            vtx[3].t = (s16)tex_t0;

            vtx[0].r = 0xFF;
            vtx[0].g = 0xFF;
            vtx[0].b = 0xFF;
            vtx[0].a = 0xFF;
            vtx[1].r = 0xFF;
            vtx[1].g = 0xFF;
            vtx[1].b = 0xFF;
            vtx[1].a = 0xFF;
            vtx[2].r = 0xFF;
            vtx[2].g = 0xFF;
            vtx[2].b = 0xFF;
            vtx[2].a = 0xFF;
            vtx[3].r = 0xFF;
            vtx[3].g = 0xFF;
            vtx[3].b = 0xFF;
            vtx[3].a = 0xFF;

            Core_EmitGfxCmd(BH_GFX_DP_SETTIMG_RGBA16, fb_src_addr);
            Core_EmitGfxCmd(BH_GFX_DP_SETTILE_LOAD_HI | (line_words << 9), BH_GFX_DP_SETTILE_LOAD_LO);
            Core_EmitGfxCmd(BH_GFX_DP_LOADSYNC_HI, 0);
            Core_EmitGfxCmd(BH_GFX_DP_LOADTILE_HI | (uls_x << 12) | uls_y,
                            BH_GFX_DP_LOADTILE_TILE_7 | (lrs_x << 12) | lrs_y);
            Core_EmitGfxCmd(BH_GFX_DP_PIPESYNC_HI, 0);
            Core_EmitGfxCmd(BH_GFX_DP_SETTILE_LOAD_HI | (line_words << 9), BH_GFX_DP_SETTILE_DRAW_LO);
            Core_EmitGfxCmd(BH_GFX_DP_SETTILESIZE_HI | (uls_x << 12) | uls_y,
                            (lrs_x << 12) | lrs_y);
            Core_EmitGfxCmd(BH_GFX_SP_VERTEX_4_HI, Core_K0PhysAddr(&vtx[0]));
            Core_EmitGfxCmd(BH_GFX_SP_2TRIANGLES_HI, BH_GFX_SP_2TRIANGLES_LO);

            screen_x += tile_w;
            tex_s0 += (tile_w << 6);
            x_start += tile_w;
            x_end += tile_w;
        }

        tex_t0 += 0x500;
        y_start += BH_FX_TILE_HEIGHT;
        top_y -= BH_FX_TILE_HEIGHT;
        y_end += BH_FX_TILE_HEIGHT;
    }

    if (desc->end_intensity < gBhState_0252) {
        gBhState_0252 = desc->end_intensity;
        runner->step_speed = 0.0f;
        return 1;
    }

    gBhState_0252 = (s16)(s32)((f32)gBhState_0252 + runner->step_speed);
    gBhState_0256 += 1;
    runner->step_speed += desc->speed_accel;
    if (gBhState_0256 >= BH_FX_FRAME_STEP_CAP) {
        gBhState_0256 = BH_FX_FRAME_STEP_MAX;
    }
    return 0;
}

void Core_Routine_044(void *expr, void *file, s32 line) {
    (void)expr;
    (void)file;
    (void)line;
}

void Boot_IdleThreadEntry(s32 unused_arg) {
    u32 bss_start_addr = Core_ExtractAddr(&gBhConst_0170);
    size_t bss_len = (size_t)((BH_RDRAM_BASE_KSEG0 + BH_RDRAM_END_OFFSET) - bss_start_addr);
    BhCoreFnBridge fn_bridge;

    (void)unused_arg;
    gBhState_0305 = 0;
    bzero(&gBhConst_0170, bss_len);
    osInitialize();

    Core_ClearThreadHeader(&gBhState_0285);
    fn_bridge.s32_entry_fn = Boot_StartThreads;
    osCreateThread(&gBhState_0285, BH_BOOT_THREAD_ID, fn_bridge.thread_entry_fn,
                   NULL, &gBhState_0275, BH_BOOT_THREAD_PRI);
    osStartThread(&gBhState_0285);
}

void Core_Routine_045(void) {
    void *vi_cfg_raw = &gBhConst_0142;
    BhBootViConfig *vi_cfg = vi_cfg_raw;

    vi_cfg->width_reg = BH_VI_PAL_TIMING_REG;
    vi_cfg->burst_reg = BH_VI_ACTIVE_BURST_VAL;
}

void Boot_StartThreads(s32 thread_arg) {
    void *fb_start_raw = &gArenaWork_0115;
    void *fb_end_raw = &gArenaWork_0117;
    BhFbQuadHalfword *fb_cursor = fb_start_raw;
    BhFbQuadHalfword *fb_end = fb_end_raw;
    void *arg_ptr = Core_HandleFromAddr((u32)thread_arg);
    BhCoreFnBridge fn_bridge;

    do {
        fb_cursor->h[1] = 0;
        fb_cursor->h[2] = 0;
        fb_cursor->h[3] = 0;
        fb_cursor->h[0] = 0;
        fb_cursor++;
    } while (fb_cursor != fb_end);

    osCreateViManager(BH_VI_MANAGER_PRI);

    if (gOsBootInfo_0001 == BH_TV_TYPE_PAL) {
        Core_Routine_045();
        osViSetMode(&gBhConst_0144);
    } else if (gOsBootInfo_0001 == BH_TV_TYPE_MPAL) {
        osViSetMode(&gBhConst_0146);
    } else {
        osViSetMode(&gBhConst_0143);
    }

    fn_bridge.vi_feat_fn = osViSetSpecialFeatures;
    fn_bridge.vi_swap_fn(&gArenaWork_0115);

    Core_ClearThreadHeader(&gBhState_0286);
    fn_bridge.s32_entry_fn = Boot_Routine_014;
    osCreateThread(&gBhState_0286, BH_SCHED_THREAD_ID, fn_bridge.thread_entry_fn,
                   arg_ptr, &gBhState_0277, BH_SCHED_THREAD_PRI);

    Core_ClearThreadHeader(&gBhState_0287);
    fn_bridge.s32_entry_fn = Boot_Routine_015;
    osCreateThread(&gBhState_0287, BH_MAIN_THREAD_ID, fn_bridge.thread_entry_fn,
                   arg_ptr, &gBhState_0279, BH_MAIN_THREAD_PRI);

    Core_ClearThreadHeader(&gBhState_0288);
    fn_bridge.s32_entry_fn = Core_Routine_027;
    osCreateThread(&gBhState_0288, BH_ENGINE_THREAD_ID, fn_bridge.thread_entry_fn,
                   arg_ptr, &gBhState_0283, BH_ENGINE_THREAD_PRI);

    Boot_Routine_007();
    osCreatePiManager(BH_PI_MANAGER_PRI, &gBhState_0304, &gBhState_0303, BH_PI_CMD_QUEUE_SIZE);
    Render_Routine_009(BH_RENDER_INIT_ARG0, BH_RENDER_INIT_ARG1);

    osStartThread(&gBhState_0286);
    osStartThread(&gBhState_0288);
    osStartThread(&gBhState_0287);
    __osInsertTimer(0, 0);

    for (;;) {
    }
}

#ifdef __clang__
#pragma clang diagnostic pop
#endif
