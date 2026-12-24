/* Interior cutscene special-effects rendering, flash billboard sprites, overlay fade speeds, and 2D glyph draws. */
#include "game_api.h"
#include "cutscene/intro_and_ending_ops.h"

STATIC_ASSERT(sizeof(IntroAndEndingBhCsGfxCmdV3) == 8, "BhCsGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(IntroAndEndingBhCsEffectSlotV3) == 0x0C, "BhCsEffectSlot must be 0x0C bytes");
STATIC_ASSERT(sizeof(IntroAndEndingBhCsActorState) == 0x58, "BhCsActorState must be 0x58 bytes");
STATIC_ASSERT(offsetof(IntroAndEndingBhCsActorState, pos_x) == 0x4C, "BhCsActorState.pos_x must be at 0x4C");

/* Extracts the 32-bit address of a pointer without plain pointer casts. */
static u32 Cs_PtrToAddr(void *ptr) {
    BhCsAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Extracts the 32-bit physical RDRAM address of a pointer for RSP commands. */
static u32 Cs_PtrToPhysAddr(void *ptr) {
    return Cs_PtrToAddr(ptr) & BH_CS_K0_PHYS_MASK;
}

/* Converts a 32-bit guest address stored in a global into a pointer without casts. */
static void *Cs_AddrToPtr(u32 addr) {
    BhCsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Appends one 8-byte F3DEX display list command to gBhState_0023. */
static void Cs_EmitGfx(u32 w0, u32 w1) {
    void *cmd_raw = Cs_AddrToPtr(gBhState_0023);
    IntroAndEndingBhCsGfxCmdV3 *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(IntroAndEndingBhCsGfxCmdV3);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

void Cs_Task_219(void) {
    void *slots_raw = &gCsData_0259;
    const IntroAndEndingBhCsEffectSlotV3 *slots = slots_raw;
    s32 slot_idx;

    Cs_EmitGfx(BH_CS_GFX_SP_MTX_MV_LOAD, Cs_PtrToPhysAddr(&gBhConst_0179));
    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_OM_H_CYCLE_1, 0U);
    Cs_EmitGfx(BH_CS_GFX_SP_CLEAR_GEOM, BH_CS_GFX_SP_GEOM_FX_CLEAR);
    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_SP_SET_GEOM, BH_CS_GFX_SP_GEOM_ZBUF);
    Cs_EmitGfx(BH_CS_GFX_SP_TEXTURE_ON, BH_CS_GFX_SP_TEXTURE_SCALE);
    Cs_EmitGfx(BH_CS_GFX_DP_OM_H_TEXFILTER, BH_CS_GFX_DP_TF_BILERP);
    Cs_EmitGfx(BH_CS_GFX_DP_OM_H_TEXLOD, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_OM_H_TEXPERSP, BH_CS_GFX_DP_TP_PERSP);
    Cs_EmitGfx(BH_CS_GFX_DP_SET_RENDERMODE, BH_CS_GFX_DP_RM_FX_BLEND);
    Cs_EmitGfx(BH_CS_GFX_DP_OM_H_TEXLUT, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);

    Cs_Task_197();
    Cs_Task_210();

    for (slot_idx = 0; slot_idx < BH_CS_FX_MAX_SLOTS; slot_idx++) {
        u8 effect_type = slots[slot_idx].type;

        switch (effect_type) {
        case BH_CS_FX_TYPE_FIRE:
            Cs_Task_191(slot_idx);
            break;
        case BH_CS_FX_TYPE_SMOKE:
            Cs_Task_192(slot_idx);
            break;
        case BH_CS_FX_TYPE_SPARKS:
            Cs_Task_193(slot_idx);
            break;
        case BH_CS_FX_TYPE_TRAIL:
            Cs_Task_194();
            break;
        case BH_CS_FX_TYPE_OSC:
            Cs_Task_195();
            break;
        case BH_CS_FX_TYPE_JITTER:
            Cs_Task_196();
            break;
        case BH_CS_FX_TYPE_EXPAND:
            break;
        case BH_CS_FX_TYPE_SPURT:
            Cs_Task_198(slot_idx);
            break;
        case BH_CS_FX_TYPE_JET:
            Cs_Task_205(slot_idx);
            break;
        case BH_CS_FX_SLOT_FREE:
            break;
        default:
            osSyncPrintf("INSIDE FX WARNING : Call to draw an effect of unknown type %d.\n", (s32)effect_type);
            break;
        }
    }

    Cs_Task_222();
}

void Cs_Task_220(void) {
    void *actor_raw = &gCsData_0193;
    const IntroAndEndingBhCsActorState *actor = actor_raw;
    void *prev_raw = &gCsData_0257;
    Vec3s *prev_pos = prev_raw;
    void *delta_raw = &gCsData_0258;
    Vec3s *pos_delta = delta_raw;

    Cs_Task_154();
    pos_delta->x = (s16)((s32)actor->pos_x - prev_pos->x);
    pos_delta->y = (s16)((s32)actor->pos_y - prev_pos->y);
    pos_delta->z = (s16)((s32)actor->pos_z - prev_pos->z);
    Cs_Task_187();
    Cs_Task_209();
    prev_pos->x = (s16)(s32)actor->pos_x;
    prev_pos->y = (s16)(s32)actor->pos_y;
    prev_pos->z = (s16)(s32)actor->pos_z;
}

void Cs_Task_221(s16 pos_x, s16 pos_y, s16 pos_z, s16 scale, u8 tex_idx) {
    gCsData_0086 = 1U;
    gCsData_0284 = (s16)(pos_x * BH_CS_POS_SCALE_FOUR);
    gCsData_0285 = (s16)(pos_y * BH_CS_POS_SCALE_FOUR);
    gCsData_0286 = (s16)(pos_z * BH_CS_POS_SCALE_FOUR);
    gCsData_0248 = scale;
    gCsData_0249 = (s16)tex_idx;
}

void Cs_Task_222(void) {
    u8 flash_rgb[4];
    void *tex_table_raw = &gCsData_0082;
    const u32 *tex_table = tex_table_raw;
    u32 flash_tex_addr;

    if (gCsData_0086 == 0U) {
        return;
    }

    gCsData_0086 = 0U;
    gCsData_0255 = BH_CS_FLASH_TEX_SIZE;
    gCsData_0256 = BH_CS_FLASH_TEX_SIZE;

    flash_tex_addr = (Cs_PtrToAddr(gRspSegment_0024) + (gCsData_0087 << BH_CS_FLASH_TEX_STRIDE_SHIFT)) &
                     BH_CS_K0_PHYS_MASK;

    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_COMB_FLASH_A_HI, BH_CS_GFX_DP_COMB_FLASH_A_LO);
    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_SETTIMG_I8_32, flash_tex_addr);
    Cs_EmitGfx(BH_CS_GFX_DP_SETTILE_LOAD_I8, BH_CS_GFX_DP_TILE_FMT_32X32);
    Cs_EmitGfx(BH_CS_GFX_DP_LOADSYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_LOADBLOCK, BH_CS_GFX_DP_LOADBLK_32X32_I4);
    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_SETTILE_DRAW_I8, BH_CS_GFX_DP_TILE_FMT_32X32_LO);
    Cs_EmitGfx(BH_CS_GFX_DP_SETTILESIZE, BH_CS_GFX_DP_TILESIZE_32X32);
    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);

    gCsData_0087 = (gCsData_0087 + 1U) & BH_CS_BYTE_MASK;
    if (gCsData_0087 == BH_CS_FLASH_FRAME_COUNT) {
        gCsData_0087 = 0U;
    }

    gCsFlt_0028 = (f32)gCsData_0284;
    gCsFlt_0029 = (f32)gCsData_0285;
    gCsFlt_0030 = (f32)gCsData_0286;

    flash_rgb[0] = (u8)((Core_Routine_037() % BH_CS_FLASH_COLOR_SPAN) + BH_CS_FLASH_COLOR_BASE);
    flash_rgb[1] = (u8)((Core_Routine_037() % BH_CS_FLASH_COLOR_SPAN) + BH_CS_FLASH_COLOR_BASE);
    flash_rgb[2] = (u8)((Core_Routine_037() % BH_CS_FLASH_COLOR_SPAN) + BH_CS_FLASH_COLOR_BASE);
    flash_rgb[3] = 0U;
    gCsData_0253 = Cs_PtrToAddr(flash_rgb);

    gCsFlt_0031 = (f32)((f64)(f32)gCsData_0248 * BH_CS_FLASH_OUTER_SCALE);
    gCsData_0254 = BH_CS_ALPHA_OPAQUE;
    Cs_Task_207();

    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_COMB_FLASH_B_HI, BH_CS_GFX_DP_COMB_FLASH_B_LO);
    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_OM_H_TEXLUT, BH_CS_GFX_DP_TT_RGBA16);
    Cs_EmitGfx(BH_CS_GFX_DP_SETTIMG_RGBA16, Cs_PtrToAddr(gRspSegment_0031));
    Cs_EmitGfx(BH_CS_GFX_DP_TILESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_SETTILE_LOAD_TLUT, BH_CS_GFX_DP_TLUT_ADDR_ZERO);
    Cs_EmitGfx(BH_CS_GFX_DP_LOADSYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_LOADTLUT, BH_CS_GFX_DP_LOADTLUT_256);
    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_SETTIMG_CI8, tex_table[gCsData_0249] & BH_CS_K0_PHYS_MASK);
    Cs_EmitGfx(BH_CS_GFX_DP_SETTILE_LOAD_CI8, BH_CS_GFX_DP_TILE_FMT_32X32);
    Cs_EmitGfx(BH_CS_GFX_DP_LOADSYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_LOADBLOCK, BH_CS_GFX_DP_LOADBLK_32X32_CI8);
    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_SETTILE_DRAW_CI8, BH_CS_GFX_DP_TILE_FMT_32X32_LO);
    Cs_EmitGfx(BH_CS_GFX_DP_SETTILESIZE, BH_CS_GFX_DP_TILESIZE_32X32);
    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);

    gCsFlt_0031 = (f32)gCsData_0248;
    Cs_Task_207();

    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_OM_H_TEXLUT, 0U);
}

void Cs_Task_223(void) {
    gBhState_0390 = 0;
    gCsData_0294 = BH_CS_OVERLAY_CENTER;
    gCsData_0295 = BH_CS_OVERLAY_STEP_SLOW;
    gCsData_0296 = BH_CS_OVERLAY_CENTER;
    gCsData_0297 = BH_CS_OVERLAY_STEP_SLOW;
    gCsData_0287 = 0;
    gCsData_0288 = 0;
    gCsData_0298 = (u32)(s32)gBhState_0180;
    gCsData_0299 = -1;
}

void Cs_Task_224(void) {
    gCsData_0295 = BH_CS_OVERLAY_STEP_FAST;
    gCsData_0297 = BH_CS_OVERLAY_STEP_FAST;
}

void Cs_Task_225(void) {
    gCsData_0295 = -BH_CS_OVERLAY_STEP_FAST;
    gCsData_0297 = -BH_CS_OVERLAY_STEP_FAST;
}

void Cs_Task_226(void) {
    gCsData_0295 = BH_CS_OVERLAY_STEP_FAST;
}

void Cs_Task_227(void) {
    gCsData_0295 = -BH_CS_OVERLAY_STEP_FAST;
}

void Cs_Task_228(void) {
    gCsData_0297 = BH_CS_OVERLAY_STEP_FAST;
}

void Cs_Task_229(void) {
    gCsData_0297 = -BH_CS_OVERLAY_STEP_FAST;
}

void Cs_Task_230(s32 pos_x, s32 glyph_idx) {
    u32 x_coord = (u32)pos_x & BH_CS_BYTE_MASK;
    u32 glyph_tex_addr = (Cs_PtrToAddr(gRspSegment_0023) +
                          (((u32)glyph_idx & BH_CS_BYTE_MASK) << BH_CS_GLYPH_STRIDE_SHIFT)) &
                         BH_CS_K0_PHYS_MASK;
    u32 x_low = ((x_coord + BH_CS_GLYPH_SIZE) << BH_CS_GLYPH_COORD_SHIFT) & BH_CS_GLYPH_COORD_MASK;
    u32 x_high = (x_coord << BH_CS_GLYPH_COORD_SHIFT) & BH_CS_GLYPH_COORD_MASK;

    Cs_EmitGfx(BH_CS_GFX_DP_SETTIMG_I8_32, glyph_tex_addr);
    Cs_EmitGfx(BH_CS_GFX_DP_SETTILE_LOAD_I8, BH_CS_GFX_DP_TILE_FMT_GLYPH);
    Cs_EmitGfx(BH_CS_GFX_DP_LOADSYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_LOADBLOCK, BH_CS_GFX_DP_LOADBLK_GLYPH);
    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_SETTILE_DRAW_GLYPH, BH_CS_GFX_DP_TILE_FMT_GLYPH_LO);
    Cs_EmitGfx(BH_CS_GFX_DP_SETTILESIZE, BH_CS_GFX_DP_TILESIZE_GLYPH);
    Cs_EmitGfx(BH_CS_GFX_DP_TEXRECT_OP | (x_low << BH_CS_GLYPH_X_SHIFT),
               (x_high << BH_CS_GLYPH_X_SHIFT) | BH_CS_GLYPH_Y_TOP);
    Cs_EmitGfx(BH_CS_GFX_DP_RDPHALF_1, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_RDPHALF_2, BH_CS_GFX_DP_TEXRECT_ST_STEP);
    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
}
