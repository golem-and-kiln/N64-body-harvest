/* Frontend stage/slot selection graphics helpers: 3D morph banner, animated textures, tiled background, letterbox clear, and scroll caps. */
#include "game_api.h"
#include "frontend/stage_and_slot_select_helpers.h"

STATIC_ASSERT(sizeof(StageAndSlotBhFeStageVtx) == 0x10, "BhFeStageVtx must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhFeStageViewport) == 0x10, "BhFeStageViewport must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhFeStageMorphVtxAttr) == 0x08, "BhFeStageMorphVtxAttr must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhFeStageMorphTri) == 0x04, "BhFeStageMorphTri must be 0x04 bytes");
STATIC_ASSERT(sizeof(BhFeStageMorphBatch) == 0x08, "BhFeStageMorphBatch must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhFeStageMorphMesh) == 0x1C, "BhFeStageMorphMesh must be 0x1C bytes");
STATIC_ASSERT(offsetof(BhFeStageAnimTex, active) == 0x20, "BhFeStageAnimTex.active must be at 0x20");
STATIC_ASSERT(offsetof(BhFeStageFadeTarget, fade_alpha) == 0x49C, "BhFeStageFadeTarget.fade_alpha must be at 0x49C");
STATIC_ASSERT(sizeof(BhFeStageScrollEntry) == 0x10, "BhFeStageScrollEntry must be 0x10 bytes");

/* Converts a 32-bit guest/segment address into a generic pointer without casts. */
static void *Fe_StageResolveAddr(u32 addr) {
    BhFeStageAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic pointer into a 32-bit address word without casts. */
static u32 Fe_StageExtractAddr(void *ptr) {
    BhFeStageAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Appends one 64-bit RSP/RDP command pair to the active display list cursor. */
static void Fe_StageEmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = Fe_StageResolveAddr(gBhState_0023);
    StageAndSlotBhFeStageGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(StageAndSlotBhFeStageGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Packs one morph triangle's three vertex indices according to its winding mode. */
static u32 Fe_PackMorphTri(const BhFeStageMorphTri *tri) {
    u32 idx0 = ((u32)tri->v0 * 2U) & 0xFFU;
    u32 idx1 = ((u32)tri->v1 * 2U) & 0xFFU;
    u32 idx2 = ((u32)tri->v2 * 2U) & 0xFFU;

    switch ((BhFeStageMorphWinding)tri->winding) {
        case BH_FE_MORPH_WIND_BASE:
            return (idx0 << 16) | (idx1 << 8) | idx2;
        case BH_FE_MORPH_WIND_ROT1:
            return (idx1 << 16) | (idx2 << 8) | idx0;
        case BH_FE_MORPH_WIND_ROT2:
        default:
            return (idx2 << 16) | (idx0 << 8) | idx1;
    }
}

/* Emits matrix, texture load, and display list call for one stage scroll bracket cap. */
static void Fe_DrawStageScrollCap(Vec3s *pos, Vec3s *rot, Vec3s *scale, s16 fade, u32 tex_addr, u32 dl_addr) {
    s16 scale_val = (s16)((fade * BH_FE_STAGE_SCROLL_SCALE_MUL) + BH_FE_STAGE_SCROLL_SCALE_BASE);
    u32 alpha = (u32)(fade * 2) & 0xFFU;

    scale->x = scale_val;
    scale->y = scale_val;
    scale->z = scale_val;

    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETPRIMCOLOR, alpha | ~0xFFU);
    Render_Routine_003(&pos->x, rot, &scale->x, Fe_StageResolveAddr((u32)gBhState_0024));
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SP_MTX_MODEL, (u32)gBhState_0024 & BH_FE_STAGE_PHYS_ADDR_MASK);
    gBhState_0024 += BH_FE_STAGE_MTX_SIZE_BYTES;

    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETTIMG_IA16, tex_addr);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETTILE_IA16_LOAD, BH_FE_STAGE_GFX_TILE_PARAM_TD7);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_RDPLOADSYNC, 0U);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_LOADBLOCK, BH_FE_STAGE_GFX_LOADBLOCK_64X64_16B);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_RDPPIPESYNC, 0U);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETTILE_IA16_DRAW, 0U);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETTILESIZE, BH_FE_STAGE_GFX_TILESIZE_64X64);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SP_DL, dl_addr);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_POPMTX, 0U);
}

void Fe_Task_106(f32 unused_x, f32 unused_y) {
    void *base_scale_raw = &gFeData_0066;
    const Vec3s *base_scale = base_scale_raw;
    Vec3s scale_vec = *base_scale;
    void *morph_raw = &gFeData_0121;
    BhFeStageMorphMesh *morph = morph_raw;
    void *src_verts_raw;
    const Vec3f *src_verts;
    void *dst_verts_raw;
    const Vec3f *dst_verts;
    void *attrs_raw;
    const BhFeStageMorphVtxAttr *vtx_attrs;
    void *batches_raw;
    const BhFeStageMorphBatch *batches;
    u32 vtx_base_addr;
    u32 idx;

    (void)unused_x;
    (void)unused_y;

    if ((s16)gBhConst_0029 == BH_FE_STAGE_LANG_GERMAN) {
        return;
    }

    src_verts_raw = Fe_StageResolveAddr(morph->src_verts_addr);
    src_verts = src_verts_raw;
    dst_verts_raw = Fe_StageResolveAddr(morph->dst_verts_addr);
    dst_verts = dst_verts_raw;
    attrs_raw = Fe_StageResolveAddr(morph->vtx_attrs_addr);
    vtx_attrs = attrs_raw;
    batches_raw = Fe_StageResolveAddr(morph->batches_addr);
    batches = batches_raw;

    vtx_base_addr = gBhState_0040;
    for (idx = 0U; idx < morph->vtx_count; idx++) {
        void *vtx_raw = Fe_StageResolveAddr(gBhState_0040);
        StageAndSlotBhFeStageVtx *vtx = vtx_raw;
        f32 t = morph->morph_t;
        f32 inv_t = 1.0f - t;
        f32 vx = (src_verts[idx].x * inv_t) + (dst_verts[idx].x * t);
        f32 vy = (src_verts[idx].y * inv_t) + (dst_verts[idx].y * t);
        f32 vz = (src_verts[idx].z * inv_t) + (dst_verts[idx].z * t);

        vtx->x = (s16)(s32)vx;
        vtx->y = (s16)(s32)vy;
        vtx->z = (s16)(s32)vz;
        vtx->flag = 0U;
        vtx->s = vtx_attrs[idx].s;
        vtx->t = vtx_attrs[idx].t;
        vtx->r = vtx_attrs[idx].r;
        vtx->g = vtx_attrs[idx].g;
        vtx->b = vtx_attrs[idx].b;
        vtx->a = BH_FE_STAGE_VTX_ALPHA_OPAQUE;
        gBhState_0040 += BH_FE_STAGE_VTX_STRIDE_BYTES;
    }

    if (morph->morph_t != 0.0f) {
        f64 next_t = (f64)morph->morph_t + BH_FE_STAGE_MORPH_STEP;

        if (next_t > BH_FE_STAGE_MORPH_MAX) {
            morph->morph_t = (f32)BH_FE_STAGE_MORPH_MAX;
        } else {
            morph->morph_t = (f32)next_t;
        }
    }

    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_RDPPIPESYNC, 0U);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETCOMBINE_MODULATE, BH_FE_STAGE_GFX_SETCOMBINE_MOD_LO);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_RDPTILESYNC, 0U);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETTIMG_RGBA16_32, Fe_StageExtractAddr(&gFeData_0122));
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETTILE_16B_LOAD, BH_FE_STAGE_GFX_TILE_PARAM_16B_LOAD);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_RDPLOADSYNC, 0U);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_LOADBLOCK, BH_FE_STAGE_GFX_LOADBLOCK_32X32_16B);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETTILE_16B_DRAW, BH_FE_STAGE_GFX_TILE_PARAM_16B_DRAW);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETTILESIZE, BH_FE_STAGE_GFX_TILESIZE_32X32);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_TEXTURE_ENABLE, BH_FE_STAGE_GFX_TEXTURE_SCALE_HALF);

    scale_vec.x = (s16)(s32)((f64)scale_vec.x * BH_FE_STAGE_MORPH_SCALE_FACTOR);
    scale_vec.y = (s16)(s32)((f64)scale_vec.y * BH_FE_STAGE_MORPH_SCALE_FACTOR);
    scale_vec.z = (s16)(s32)((f64)scale_vec.z * BH_FE_STAGE_MORPH_SCALE_FACTOR);

    Render_Routine_003(NULL, NULL, &scale_vec.x, Fe_StageResolveAddr((u32)gBhState_0024));
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SP_MTX_MODEL, (u32)gBhState_0024 & BH_FE_STAGE_PHYS_ADDR_MASK);
    gBhState_0024 += BH_FE_STAGE_MTX_SIZE_BYTES;

    for (idx = 0U; idx < morph->batch_count; idx++) {
        const BhFeStageMorphBatch *batch = &batches[idx];
        void *tris_raw = Fe_StageResolveAddr(batch->tris_addr);
        const BhFeStageMorphTri *tris = tris_raw;
        u32 vtx_cnt = batch->vtx_count;
        u32 vtx_cmd_lo = (((vtx_cnt << 10) | ((vtx_cnt * BH_FE_STAGE_VTX_STRIDE_BYTES) - 1U)) & 0xFFFFU);
        s32 tri_pairs = (s32)batch->tri_count >> 1;
        s32 pair_idx;

        Fe_StageEmitGfxCmd(
            BH_FE_STAGE_VTX_CMD_LOAD | vtx_cmd_lo,
            vtx_base_addr + ((u32)batch->vtx_offset * BH_FE_STAGE_VTX_STRIDE_BYTES)
        );

        for (pair_idx = 0; pair_idx < tri_pairs; pair_idx++) {
            const BhFeStageMorphTri *tri_a = &tris[pair_idx * 2];
            const BhFeStageMorphTri *tri_b = &tris[(pair_idx * 2) + 1];

            Fe_StageEmitGfxCmd(
                BH_FE_STAGE_TRI2_CMD | Fe_PackMorphTri(tri_a),
                Fe_PackMorphTri(tri_b)
            );
        }

        if (((s32)batch->tri_count % 2) != 0) {
            const BhFeStageMorphTri *tri_last = &tris[batch->tri_count - 1U];

            Fe_StageEmitGfxCmd(BH_FE_STAGE_TRI1_CMD, Fe_PackMorphTri(tri_last));
        }
    }

    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_POPMTX, 0U);
}

void Fe_Task_107(void *anim_raw) {
    BhFeStageAnimTex *anim = anim_raw;

    if (anim->active != 0U) {
        f32 timer = anim->frame_timer;

        if ((f64)timer >= BH_FE_STAGE_ANIM_THRESHOLD) {
            anim->cur_frame = (u16)((s32)(anim->cur_frame + 1U) % (s32)anim->frame_count);
            anim->frame_timer = 0.0f;
            return;
        }
        anim->frame_timer = timer + anim->frame_step;
    }
}

void Fe_Task_108(void *anim_raw) {
    const BhFeStageAnimTex *anim = anim_raw;
    s32 width = (s32)anim->width;
    s32 height = (s32)anim->height;
    s32 frame_bytes = (width * height) / 2;
    s32 lrs = ((width * height + 3) >> 2) - 1;
    s32 clamped_lrs = (lrs < BH_FE_STAGE_TMEM_LRS_MAX) ? lrs : BH_FE_STAGE_TMEM_LRS_MAX;
    s32 row_words = width / BH_FE_STAGE_ROW_TEXELS_4B;
    s32 dxt;
    u32 line_words;

    if (row_words <= 0) {
        row_words = 1;
    }
    dxt = (row_words + BH_FE_STAGE_TMEM_LRS_MAX) / row_words;
    line_words = (u32)((((width >> 1) + 7) >> 3) & 0x1FF);

    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_RDPPIPESYNC, 0U);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETTIMG_CI4, anim->tex_base + ((u32)anim->cur_frame * (u32)frame_bytes));
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETTILE_CI4_LOAD, BH_FE_STAGE_GFX_TILE_PARAM_CI4_LOAD);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_RDPLOADSYNC, 0U);
    Fe_StageEmitGfxCmd(
        BH_FE_STAGE_GFX_LOADBLOCK,
        BH_FE_STAGE_GFX_TILE_PARAM_TD7 | (((u32)clamped_lrs & 0xFFFU) << 12) | ((u32)dxt & 0xFFFU)
    );
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_RDPPIPESYNC, 0U);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETTILE_CI4_DRAW | (line_words << 9), BH_FE_STAGE_GFX_TILE_PARAM_CI4);
    Fe_StageEmitGfxCmd(
        BH_FE_STAGE_GFX_SETTILESIZE,
        (((((u32)width - 1U) * 4U) & 0xFFFU) << 12) | ((((u32)height - 1U) * 4U) & 0xFFFU)
    );
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETPRIMCOLOR, BH_FE_STAGE_GFX_PRIMCOLOR_WHITE);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_COMBINE_ANIM_HI, BH_FE_STAGE_COMBINE_ANIM_LO);
}

void Fe_Task_109(s32 unused_x, s32 unused_y, u32 tile_w, s32 tile_h) {
    f32 w_f = (f32)tile_w;
    f32 h_f = (f32)(u32)tile_h;
    s32 dsdx = (s32)((f32)(BH_FE_STAGE_BG_TILE_DIM / (f64)w_f) * BH_FE_STAGE_BG_TEXRECT_SCALE);
    s32 dtdy = (s32)((f32)(BH_FE_STAGE_BG_TILE_DIM / (f64)h_f) * BH_FE_STAGE_BG_TEXRECT_SCALE);

    (void)unused_x;
    (void)unused_y;

    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_RDPPIPESYNC, 0U);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_OTHERMODE_L, BH_FE_STAGE_GFX_OML_TRANS_BG);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_OTHERMODE_H, 0U);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETCOMBINE_TEX_ALPHA, BH_FE_STAGE_GFX_SETCOMBINE_TEX_LO);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETTIMG_RGBA16_1, Fe_StageExtractAddr(&gFeData_0123));
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETTILE_16B_LOAD, BH_FE_STAGE_GFX_TILE_PARAM_16B_LOAD);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_RDPLOADSYNC, 0U);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_LOADBLOCK, BH_FE_STAGE_GFX_LOADBLOCK_32X32_16B);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_RDPPIPESYNC, 0U);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETTILE_16B_DRAW, BH_FE_STAGE_GFX_TILE_PARAM_16B_DRAW);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETTILESIZE, BH_FE_STAGE_GFX_TILESIZE_32X32);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_TEXRECT_FULLSCREEN, 0U);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_RDPHALF_1, gFeData_0067 << 16);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_RDPHALF_2, ((u32)dsdx << 16) | ((u32)dtdy & 0xFFFFU));
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_RDPPIPESYNC, 0U);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_OTHERMODE_L, BH_FE_STAGE_GFX_OML_OPAQUE);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_OTHERMODE_H, BH_FE_STAGE_GFX_OMH_POINT_FILTER);

    gFeData_0067 -= BH_FE_STAGE_BG_SCROLL_STEP;

    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETCOMBINE_MODULATE, BH_FE_STAGE_GFX_SETCOMBINE_MOD_LO);
}

void Fe_Task_110(void) {
    void *cycle_raw = &gFeData_0068;
    u8 *cycle_idx = cycle_raw;
    void *entries_raw = Fe_StageResolveAddr(gFeData_0217);
    const BhFeStagePaletteEntry *entries = entries_raw;

    gFeData_0235 = BH_FE_STAGE_PALETTE_CYCLE_ACTIVE;
    gFeData_0234 = entries[BH_FE_STAGE_PALETTE_ENTRY_BASE_IDX + (u32)(*cycle_idx)].color_word;
    *cycle_idx = (u8)(((s32)(*cycle_idx) + 1) % (s32)BH_FE_STAGE_PALETTE_CYCLE_COUNT);
}

void Fe_Task_111(void) {
    f32 cur_val = gFeFlt_0036;
    f32 abs_val = (cur_val >= 0.0f) ? cur_val : -cur_val;
    f64 wide_val;

    if ((f64)abs_val < BH_FE_STAGE_OSC_STOP_THRESHOLD) {
        gFeFlt_0036 = 0.0f;
        return;
    }

    wide_val = (f64)cur_val;
    gFeFlt_0036 = -(f32)(wide_val - (wide_val * BH_FE_STAGE_OSC_DAMP_FACTOR));
}

void Fe_Task_112(void) {
    void *fade_raw = Fe_StageResolveAddr(gFeData_0205);
    BhFeStageFadeTarget *fade_target = fade_raw;
    f32 t = gFeFlt_0032;
    f32 start_alpha;
    f32 end_alpha;
    f32 step;
    f32 blended;
    f64 next_t;

    if (gFeData_0060 == BH_FE_STAGE_FADE_IN_MODE) {
        start_alpha = 0.0f;
        end_alpha = (f32)BH_FE_STAGE_FADE_ALPHA_MAX;
        step = BH_FE_STAGE_FADE_IN_STEP;
    } else {
        start_alpha = (f32)BH_FE_STAGE_FADE_ALPHA_MAX;
        end_alpha = 0.0f;
        step = BH_FE_STAGE_FADE_OUT_STEP;
    }

    blended = (start_alpha * (1.0f - t)) + (t * end_alpha);
    next_t = (f64)(t + step);
    if (next_t > BH_FE_STAGE_FADE_PROGRESS_MAX) {
        gFeFlt_0032 = (f32)BH_FE_STAGE_FADE_PROGRESS_MAX;
    } else {
        gFeFlt_0032 = (f32)next_t;
    }

    fade_target->fade_alpha = ((s32)blended) & BH_FE_STAGE_FADE_ALPHA_MAX;
}

void Fe_Task_113(u8 red, u8 green, u8 blue) {
    void *vp_raw = Fe_StageResolveAddr(gBhState_0264);
    BhFeStageViewport *vp = vp_raw;
    s32 band_top = (gBhState_0309 - BH_FE_STAGE_BAND_HEIGHT) / 2;
    s32 band_bot = (gBhState_0309 + BH_FE_STAGE_BAND_HEIGHT) / 2;

    vp->scale_y = BH_FE_STAGE_SCREEN_WIDTH;

    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SP_MOVEMEM_VP, gBhState_0264 + BH_FE_STAGE_KSEG0_BASE);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_CLEAR_GEOM, 0xFFFFFFFFU);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SET_GEOM, BH_FE_STAGE_GFX_GEOM_SHADE_SMOOTH);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SP_DL, Fe_StageExtractAddr(&gBhConst_0180) & BH_FE_STAGE_PHYS_ADDR_MASK);

    Render_Routine_027();
    Render_Routine_026(0U, 0U, 0U, 0, band_top - 1);
    Render_Routine_026(0U, 0U, 0U, band_bot, gBhState_0309 - 1);
    Render_Routine_026(red, green, blue, band_top, band_bot - 1);

    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SP_DL, Fe_StageExtractAddr(&gBhConst_0181) & BH_FE_STAGE_PHYS_ADDR_MASK);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_OTHERMODE_H, BH_FE_STAGE_GFX_OMH_POINT_FILTER);
}

void Fe_Task_114(void) {
}

void Fe_Task_115(s16 *pos_a, s16 *pos_b, s32 mode) {
    (void)pos_a;
    (void)pos_b;
    (void)mode;
}

void Fe_Task_116(s32 scroll_pos, s32 entry_idx) {
    void *pos_init_raw = &gFeData_0073;
    const Vec3s *pos_init = pos_init_raw;
    void *rot_init_raw = &gFeData_0074;
    const Vec3s *rot_init = rot_init_raw;
    void *scale_init_raw = &gFeData_0075;
    const Vec3s *scale_init = scale_init_raw;
    void *entries_raw = &gFeData_0072;
    const BhFeStageScrollEntry *entries = entries_raw;
    const BhFeStageScrollEntry *entry = &entries[entry_idx];
    Vec3s pos = *pos_init;
    Vec3s rot = *rot_init;
    Vec3s scale = *scale_init;
    s32 start_line = entry->start_line;
    s32 end_line = entry->end_line + 1;
    s32 scroll_span = (end_line - start_line) * BH_FE_STAGE_SCROLL_LINE_HEIGHT;
    u32 cap_dl_addr = Fe_StageExtractAddr(gRspSegment_0035);
    s16 fade_top = 0;
    s16 fade_bot = 0;

    if (scroll_pos < BH_FE_STAGE_SCROLL_FADE_THRESHOLD) {
        fade_top = (s16)(BH_FE_STAGE_SCROLL_FADE_MAX - scroll_pos);
    }

    pos.z = (s16)(BH_FE_STAGE_SCROLL_Z_BASE - (fade_top * BH_FE_STAGE_SCROLL_Z_STEP));
    Fe_DrawStageScrollCap(&pos, &rot, &scale, fade_top, entry->top_tex, cap_dl_addr);

    rot.x = 0;
    if ((scroll_span - BH_FE_STAGE_SCROLL_BOTTOM_MARGIN) < scroll_pos) {
        s16 bot_fade_raw = (s16)((scroll_pos - scroll_span) + BH_FE_STAGE_SCROLL_BOTTOM_MARGIN);

        fade_bot = (bot_fade_raw >= BH_FE_STAGE_SCROLL_FADE_THRESHOLD)
            ? BH_FE_STAGE_SCROLL_FADE_MAX
            : bot_fade_raw;
    }

    pos.z = (s16)((fade_bot * BH_FE_STAGE_SCROLL_Z_STEP) - BH_FE_STAGE_SCROLL_Z_BASE);
    Fe_DrawStageScrollCap(&pos, &rot, &scale, fade_bot, entry->bot_tex, cap_dl_addr);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_RDPPIPESYNC, 0U);
}

void Fe_Task_117(s32 sprite_idx) {
    u32 tex_addr = Fe_StageExtractAddr(gRspSegment_0039) + ((u32)sprite_idx << BH_FE_STAGE_SPRITE_INDEX_SHIFT);

    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETPRIMCOLOR, BH_FE_STAGE_GFX_PRIMCOLOR_WHITE);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_RDPTILESYNC, 0U);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETTIMG_IA8_16, tex_addr);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETTILE_IA4_LOAD, BH_FE_STAGE_GFX_TILE_PARAM_TD7);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_RDPLOADSYNC, 0U);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_LOADBLOCK, BH_FE_STAGE_GFX_LOADBLOCK_SPRITE_A);

    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_RDPTILESYNC, 0U);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETTIMG_IA8_16, tex_addr + BH_FE_STAGE_SPRITE_HALF_OFFSET);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SETTILE_IA4_DRAW_B, BH_FE_STAGE_GFX_TILE_PARAM_TD7);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_RDPLOADSYNC, 0U);
    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_LOADBLOCK, BH_FE_STAGE_GFX_LOADBLOCK_SPRITE_B);

    Fe_StageEmitGfxCmd(BH_FE_STAGE_GFX_SP_DL, Fe_StageExtractAddr(gRspSegment_0037));
}
