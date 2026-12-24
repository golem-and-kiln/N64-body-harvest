/* Generic billboard quad emission, flat-effect pool lifecycle/rendering, and special-effect pool reset helpers. */
#include "game_api.h"
#include "cutscene/intro_and_ending_helpers.h"

STATIC_ASSERT(sizeof(IntroAndEndingBhCsGfxCmdV2) == 8, "BhCsGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(IntroAndEndingBhCsVtxV2) == 0x10, "BhCsVtx must be 0x10 bytes");
STATIC_ASSERT(sizeof(IntroAndEndingBhCsBillboardAxesV2) == 0x18, "BhCsBillboardAxes must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhCsFlatEffect) == 0x14, "BhCsFlatEffect must be 0x14 bytes");
STATIC_ASSERT(offsetof(BhCsFlatEffect, size) == 0x0A, "BhCsFlatEffect.size must be at 0x0A");
STATIC_ASSERT(offsetof(BhCsFlatEffect, fade_step) == 0x12, "BhCsFlatEffect.fade_step must be at 0x12");
STATIC_ASSERT(sizeof(BhCsFlatEffectDesc) == 0x08, "BhCsFlatEffectDesc must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhCsFlatEffectColor) == 0x04, "BhCsFlatEffectColor must be 0x04 bytes");
STATIC_ASSERT(sizeof(IntroAndEndingBhCsEffectSlotV2) == 0x0C, "BhCsEffectSlot must be 0x0C bytes");
STATIC_ASSERT(sizeof(IntroAndEndingBhCsEffectUnitV2) == 0x16, "BhCsEffectUnit must be 0x16 bytes");

/* Converts a 32-bit guest address into a generic pointer without plain pointer casts. */
static void *Cs_AddrToPtr(u32 addr) {
    BhCsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a pointer into a 32-bit guest address without plain pointer casts. */
static u32 Cs_PtrToAddr(void *ptr) {
    BhCsAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Converts a pointer into a masked 32-bit physical address for RSP display-list words. */
static u32 Cs_PtrToPhysAddr(void *ptr) {
    return Cs_PtrToAddr(ptr) & BH_CS_K0_PHYS_MASK;
}

/* Returns the generic flat-effect entry pool backed by gCsData_0277. */
static BhCsFlatEffect *Cs_GetFlatEffects(void) {
    void *raw = &gCsData_0277;

    return raw;
}

/* Returns the read-only flat-effect descriptor table backed by gCsData_0083. */
static const BhCsFlatEffectDesc *Cs_GetFlatEffectDescs(void) {
    void *raw = &gCsData_0083;

    return raw;
}

/* Appends one 64-bit RSP/RDP display-list command to gBhState_0023. */
static void Cs_EmitGfx(u32 w0, u32 w1) {
    void *cmd_raw = Cs_AddrToPtr(gBhState_0023);
    IntroAndEndingBhCsGfxCmdV2 *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(IntroAndEndingBhCsGfxCmdV2);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Allocates four contiguous RSP vertices from gBhState_0040. */
static IntroAndEndingBhCsVtxV2 *Cs_AllocQuadVertices(void) {
    void *vtx_raw = Cs_AddrToPtr(gBhState_0040);

    gBhState_0040 += BH_CS_FLAT_VTX_PER_QUAD * (u32)sizeof(IntroAndEndingBhCsVtxV2);
    return vtx_raw;
}

/* Writes one billboard quad vertex from floating-point world coordinates and shared RGB/alpha. */
static void Cs_WriteBillboardVtx(IntroAndEndingBhCsVtxV2 *vtx, f32 x, f32 y, f32 z, s16 s, s16 t, const u8 *rgb, u8 alpha) {
    vtx->x = (s16)(s32)x;
    vtx->y = (s16)(s32)y;
    vtx->z = (s16)(s32)z;
    vtx->flag = 0U;
    vtx->s = s;
    vtx->t = t;
    vtx->r = rgb[0];
    vtx->g = rgb[1];
    vtx->b = rgb[2];
    vtx->a = alpha;
}

/* Emits the 7-command RDP texture load and tile descriptor setup for one flat effect frame. */
static void Cs_EmitFlatTextureSetup(u32 tex_phys_addr, u32 settimg_hi, u32 settile_load_hi,
                                    u32 settile_draw_hi, s32 lrs, s32 dxt, s8 tex_width, s8 tex_height) {
    u32 loadblock_w1 = BH_CS_GFX_LOADBLOCK_TILE7 |
                       (((u32)lrs & BH_CS_COORD_12_MASK) << BH_CS_LOADBLOCK_LRS_SHIFT) |
                       ((u32)dxt & BH_CS_COORD_12_MASK);
    u32 tilesize_w1 = ((((u32)((s32)tex_width - 1) * 4U) & BH_CS_COORD_12_MASK) << BH_CS_TILESIZE_S_SHIFT) |
                      (((u32)((s32)tex_height - 1) * 4U) & BH_CS_COORD_12_MASK);

    Cs_EmitGfx(settimg_hi, tex_phys_addr);
    Cs_EmitGfx(settile_load_hi, BH_CS_GFX_SETTILE_LOAD_W1);
    Cs_EmitGfx(BH_CS_GFX_LOAD_SYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_LOADBLOCK, loadblock_w1);
    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
    Cs_EmitGfx(settile_draw_hi, BH_CS_GFX_SETTILE_DRAW_W1);
    Cs_EmitGfx(BH_CS_GFX_SETTILESIZE, tilesize_w1);
}

/* Initializes one pre-allocated special-effect slot in gCsData_0259. */
static void Cs_InitDedicatedSlot(IntroAndEndingBhCsEffectSlotV2 *slots, s32 slot_idx, u8 effect_type) {
    slots[slot_idx].type = effect_type;
    slots[slot_idx].unit_count = 0U;
    slots[slot_idx].head_unit = BH_CS_UNIT_LIST_EMPTY;
    slots[slot_idx].tail_unit = BH_CS_UNIT_LIST_EMPTY;
}

void Cs_Task_207(void) {
    void *axes_raw = &gCsData_0250;
    const IntroAndEndingBhCsBillboardAxesV2 *axes = axes_raw;
    const u8 *rgb = Cs_AddrToPtr(gCsData_0253);
    f32 scale = gCsFlt_0031;
    f32 rx = scale * axes->right.x;
    f32 ry = scale * axes->right.y;
    f32 rz = scale * axes->right.z;
    f32 ux = scale * axes->up.x;
    f32 uy = scale * axes->up.y;
    f32 uz = scale * axes->up.z;
    s16 tex_s = (s16)(gCsData_0255 << BH_CS_FLAT_TEX_COORD_SHIFT);
    s16 tex_t = (s16)(gCsData_0256 << BH_CS_FLAT_TEX_COORD_SHIFT);
    IntroAndEndingBhCsVtxV2 *vtx = Cs_AllocQuadVertices();

    Cs_WriteBillboardVtx(&vtx[0], gCsFlt_0028 + rx, gCsFlt_0029 + ry, gCsFlt_0030 + rz, 0, 0, rgb, gCsData_0254);
    Cs_WriteBillboardVtx(&vtx[1], gCsFlt_0028 + ux, gCsFlt_0029 + uy, gCsFlt_0030 + uz, tex_s, 0, rgb, gCsData_0254);
    Cs_WriteBillboardVtx(&vtx[2], gCsFlt_0028 - rx, gCsFlt_0029 - ry, gCsFlt_0030 - rz, tex_s, tex_t, rgb, gCsData_0254);
    Cs_WriteBillboardVtx(&vtx[3], gCsFlt_0028 - ux, gCsFlt_0029 - uy, gCsFlt_0030 - uz, 0, tex_t, rgb, gCsData_0254);

    Cs_EmitGfx(BH_CS_GFX_VTX_QUAD, Cs_PtrToPhysAddr(vtx));
    Cs_EmitGfx(BH_CS_GFX_TRI2_QUAD, BH_CS_GFX_TRI2_INDICES);
}

void Cs_Task_208(void) {
    BhCsFlatEffect *effects = Cs_GetFlatEffects();
    s32 i;

    for (i = 0; i < BH_CS_MAX_FLAT_EFFECTS; i++) {
        effects[i].size = 0;
    }
    gCsData_0282 = 0U;
    gCsData_0283 = 0U;
}

void Cs_Task_209(void) {
    BhCsFlatEffect *effects = Cs_GetFlatEffects();
    const BhCsFlatEffectDesc *descs = Cs_GetFlatEffectDescs();
    u8 remaining = gCsData_0282;
    s32 idx = 0;

    while ((s32)remaining > 0) {
        BhCsFlatEffect *effect = &effects[idx];

        if (effect->size != 0) {
            if (effect->delay == 0U) {
                if ((s32)effect->fade_step < (s32)effect->alpha) {
                    const BhCsFlatEffectDesc *desc = &descs[effect->effect_type];

                    effect->alpha = (u8)(effect->alpha - effect->fade_step);
                    effect->frame = (u8)(effect->frame + 1U);
                    if ((s32)effect->frame >= (s32)desc->frame_count) {
                        effect->frame = 0U;
                    }
                    effect->size = (s16)(effect->size + effect->size_step);
                    effect->pos_y = (s16)(effect->pos_y + effect->vel_y);
                } else {
                    Cs_Task_217(idx & BH_CS_FLAT_INDEX_MASK);
                }
            } else {
                effect->delay = (u8)(effect->delay - 1U);
            }
            remaining = (u8)(remaining - 1U);
        }
        idx = (idx + 1) & BH_CS_FLAT_INDEX_MASK;
    }
}

void Cs_Task_210(void) {
    BhCsFlatEffect *effects = Cs_GetFlatEffects();
    const BhCsFlatEffectDesc *descs = Cs_GetFlatEffectDescs();
    void *tex_addrs_raw = &gCsData_0085;
    const u32 *tex_addrs = tex_addrs_raw;
    u8 remaining = gCsData_0282;
    s32 idx = 0;

    while ((s32)remaining > 0) {
        BhCsFlatEffect *effect = &effects[idx];

        if (effect->size != 0) {
            if (effect->delay == 0U) {
                u8 effect_type = effect->effect_type;

                if ((effect_type != (u8)BH_CS_FLAT_EFFECT_NONE) || (effect->frame != (u8)BH_CS_FLAT_EFFECT_NONE)) {
                    const BhCsFlatEffectDesc *desc = &descs[effect_type];
                    s32 tex_w = (s32)desc->tex_width;
                    s32 tex_h = (s32)desc->tex_height;

                    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
                    switch (desc->tex_format) {
                        case BH_CS_FLAT_TEX_I4: {
                            s32 byte_offset = (tex_h * (s32)effect->frame * tex_w) / 2;
                            u32 tex_phys = (tex_addrs[effect_type] + (u32)byte_offset) & BH_CS_K0_PHYS_MASK;
                            s32 texels_m1 = (((tex_h * tex_w) + 3) >> 2) - 1;
                            s32 lrs = (texels_m1 < BH_CS_LOADBLOCK_MAX_LRS) ? texels_m1 : BH_CS_LOADBLOCK_MAX_LRS;
                            s32 line_words = tex_w / 16;
                            s32 dxt_denom = (line_words <= 0) ? 1 : line_words;
                            s32 dxt = (dxt_denom + BH_CS_LOADBLOCK_MAX_LRS) / dxt_denom;
                            s32 line_val = (((tex_w >> 1) + 7) >> 3) & BH_CS_TILE_LINE_MASK;

                            Cs_EmitGfx(BH_CS_GFX_SET_COMBINE_I4_HI, BH_CS_GFX_SET_COMBINE_I4_LO);
                            Cs_EmitFlatTextureSetup(
                                tex_phys, BH_CS_GFX_SETTIMG_I4, BH_CS_GFX_SETTILE_LOAD_I4,
                                BH_CS_GFX_SETTILE_DRAW_I4_BASE | ((u32)line_val << BH_CS_TILE_LINE_SHIFT),
                                lrs, dxt, desc->tex_width, desc->tex_height);
                            break;
                        }
                        case BH_CS_FLAT_TEX_I8: {
                            s32 byte_offset = tex_h * (s32)effect->frame * tex_w;
                            u32 tex_phys = (tex_addrs[effect_type] + (u32)byte_offset) & BH_CS_K0_PHYS_MASK;
                            s32 texels_m1 = (((tex_h * tex_w) + 1) >> 1) - 1;
                            s32 lrs = (texels_m1 < BH_CS_LOADBLOCK_MAX_LRS) ? texels_m1 : BH_CS_LOADBLOCK_MAX_LRS;
                            s32 line_words = tex_w / 8;
                            s32 dxt_denom = (line_words <= 0) ? 1 : line_words;
                            s32 dxt = (dxt_denom + BH_CS_LOADBLOCK_MAX_LRS) / dxt_denom;
                            s32 line_val = ((tex_w + 7) >> 3) & BH_CS_TILE_LINE_MASK;

                            Cs_EmitGfx(BH_CS_GFX_SET_COMBINE_I8_HI, BH_CS_GFX_SET_COMBINE_I8_LO);
                            Cs_EmitFlatTextureSetup(
                                tex_phys, BH_CS_GFX_SETTIMG_I8, BH_CS_GFX_SETTILE_LOAD_I8,
                                BH_CS_GFX_SETTILE_DRAW_I8_BASE | ((u32)line_val << BH_CS_TILE_LINE_SHIFT),
                                lrs, dxt, desc->tex_width, desc->tex_height);
                            break;
                        }
                        default:
                            break;
                    }
                    gCsData_0255 = (u8)desc->tex_width;
                    gCsData_0256 = (u8)desc->tex_height;
                    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
                }

                gCsFlt_0028 = (f32)effect->pos_x;
                gCsFlt_0029 = (f32)effect->pos_y;
                gCsFlt_0030 = (f32)effect->pos_z;
                gCsData_0253 = Cs_PtrToAddr(&effect->r);
                gCsFlt_0031 = (f32)effect->size;
                gCsData_0254 = effect->alpha;

                switch (descs[effect_type].render_type) {
                    case BH_CS_FLAT_RENDER_BILLBOARD:
                        Cs_Task_207();
                        break;
                    case BH_CS_FLAT_RENDER_ALT:
                        Cs_Task_206();
                        break;
                    default:
                        osSyncPrintf("Call to draw generic flat effect with unknown render type.\n");
                        break;
                }
            }
            remaining = (u8)(remaining - 1U);
        }
        idx = (idx + 1) & BH_CS_FLAT_INDEX_MASK;
    }
}

s32 Cs_Task_211(s16 p0, s16 p1, s16 p2, u8 p3, u16 p4) {
    BhCsFlatEffect *effects = Cs_GetFlatEffects();
    const BhCsFlatEffectDesc *descs = Cs_GetFlatEffectDescs();
    void *colors_raw = &gCsData_0084;
    const BhCsFlatEffectColor *colors = colors_raw;
    const BhCsFlatEffectDesc *desc;
    const BhCsFlatEffectColor *color;
    BhCsFlatEffect *effect;
    u8 slot_idx;
    u8 scan_idx;

    if ((s32)gCsData_0282 >= BH_CS_MAX_FLAT_EFFECTS) {
        return BH_CS_FLAT_EFFECT_NONE;
    }

    slot_idx = gCsData_0283;
    effect = &effects[slot_idx];
    desc = &descs[p3];
    color = &colors[p3];

    effect->pos_x = (s16)(p0 * BH_CS_FLAT_POS_SCALE);
    effect->pos_y = (s16)(p1 * BH_CS_FLAT_POS_SCALE);
    effect->pos_z = (s16)(p2 * BH_CS_FLAT_POS_SCALE);
    effect->size = (s16)p4;
    effect->effect_type = p3;
    effect->delay = 0U;
    effect->size_step = desc->size_step;
    effect->vel_y = desc->vel_y;
    effect->fade_step = desc->fade_step;
    effect->frame = (u8)(Core_Routine_037() % (s32)desc->frame_count);
    effect->alpha = color->a;
    effect->r = color->r;
    effect->g = color->g;
    effect->b = color->b;

    for (scan_idx = slot_idx; (s32)scan_idx < BH_CS_MAX_FLAT_EFFECTS; scan_idx = (u8)(scan_idx + 1U)) {
        if (effects[scan_idx].size == 0) {
            gCsData_0283 = scan_idx;
            break;
        }
    }

    gCsData_0282 = (u8)(gCsData_0282 + 1U);
    return (s32)slot_idx;
}

void Cs_Task_212(s32 p0, s32 p1, s32 p2, s32 p3) {
    s32 idx = p0 & BH_CS_FLAT_INDEX_MASK;

    if (idx != BH_CS_FLAT_EFFECT_NONE) {
        BhCsFlatEffect *effects = Cs_GetFlatEffects();

        effects[idx].r = (u8)(p1 & BH_CS_FLAT_BYTE_MASK);
        effects[idx].g = (u8)(p2 & BH_CS_FLAT_BYTE_MASK);
        effects[idx].b = (u8)(p3 & BH_CS_FLAT_BYTE_MASK);
    }
}

void Cs_Task_213(s32 p0, s32 p1) {
    s32 idx = p0 & BH_CS_FLAT_INDEX_MASK;

    if (idx != BH_CS_FLAT_EFFECT_NONE) {
        BhCsFlatEffect *effects = Cs_GetFlatEffects();

        effects[idx].alpha = (u8)(p1 & BH_CS_FLAT_BYTE_MASK);
    }
}

void Cs_Task_214(s32 p0, s8 p1) {
    s32 idx = p0 & BH_CS_FLAT_INDEX_MASK;

    if (idx != BH_CS_FLAT_EFFECT_NONE) {
        BhCsFlatEffect *effects = Cs_GetFlatEffects();

        effects[idx].fade_step = p1;
    }
}

void Cs_Task_215(s32 p0, s8 p1, s8 p2) {
    s32 idx = p0 & BH_CS_FLAT_INDEX_MASK;

    if (idx != BH_CS_FLAT_EFFECT_NONE) {
        BhCsFlatEffect *effects = Cs_GetFlatEffects();

        effects[idx].size_step = p1;
        effects[idx].vel_y = p2;
    }
}

void Cs_Task_216(s32 p0, s32 p1) {
    s32 idx = p0 & BH_CS_FLAT_INDEX_MASK;

    if (idx != BH_CS_FLAT_EFFECT_NONE) {
        BhCsFlatEffect *effects = Cs_GetFlatEffects();

        effects[idx].delay = (u8)(p1 & BH_CS_FLAT_BYTE_MASK);
    }
}

void Cs_Task_217(s32 p0) {
    s32 idx = p0 & BH_CS_FLAT_INDEX_MASK;
    BhCsFlatEffect *effects = Cs_GetFlatEffects();

    effects[idx].size = 0;
    if (idx < (s32)gCsData_0283) {
        gCsData_0283 = (u8)idx;
    }
    gCsData_0282 = (u8)(gCsData_0282 - 1U);
}

void Cs_Task_218(void) {
    void *slots_raw = &gCsData_0259;
    IntroAndEndingBhCsEffectSlotV2 *slots = slots_raw;
    void *units_raw = &gCsData_0270;
    IntroAndEndingBhCsEffectUnitV2 *units = units_raw;
    s32 i;

    Cs_Task_208();
    for (i = 0; i < BH_CS_MAX_EFFECT_SLOTS; i++) {
        slots[i].type = BH_CS_EFFECT_SLOT_FREE;
    }
    for (i = 0; i < BH_CS_MAX_EFFECT_UNITS; i++) {
        units[i].active = 0U;
    }
    gCsData_0276 = 0;
    gCsData_0275 = 0;

    Cs_InitDedicatedSlot(slots, BH_CS_FX_SLOT_TYPE_3, BH_CS_FX_TYPE_3);
    Cs_InitDedicatedSlot(slots, BH_CS_FX_SLOT_DOUBLE, BH_CS_FX_TYPE_4);
    Cs_InitDedicatedSlot(slots, BH_CS_FX_SLOT_TRIPLE, BH_CS_FX_TYPE_5);
    Cs_InitDedicatedSlot(slots, BH_CS_FX_SLOT_TYPE_6, BH_CS_FX_TYPE_6);

    gCsData_0269 = 0U;
    gCsData_0268 = BH_CS_DEDICATED_FX_COUNT;
}
