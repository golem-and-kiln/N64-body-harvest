/* RSP/RDP display list initialization, scissor setup, color framebuffer clear, and Z-buffer clear commands. */
#include "game_api.h"
#include "render/display_lists_ops.h"

STATIC_ASSERT(sizeof(BhDisplayListCmd) == 8, "BhDisplayListCmd must be 8 bytes");

static void *Render_ResolveAddr(u32 addr) {
    BhDisplayHandle handle = { 0 };

    handle.addr = (uintptr_t)addr;
    return handle.ptr;
}

static u32 Render_ExtractAddr(void *ptr) {
    BhDisplayHandle handle = { 0 };

    handle.ptr = ptr;
    return (u32)handle.addr;
}

static u32 Render_K0PhysAddr(void *ptr) {
    return Render_ExtractAddr(ptr) & BH_DL_K0_PHYS_MASK;
}

static void Render_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = Render_ResolveAddr(gBhState_0023);
    BhDisplayListCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhDisplayListCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

void Render_Routine_025(void) {
    u32 scissor_lrx = (u32)((s32)((f32)gBhState_0308 * 4.0f)) & BH_DL_SCISSOR_COORD_MASK;
    u32 scissor_lry = (u32)((s32)((f32)gBhState_0309 * 4.0f)) & BH_DL_SCISSOR_COORD_MASK;

    Render_EmitGfxCmd(BH_GFX_SP_DL_PUSH_HI, Render_K0PhysAddr(&gBhConst_0018));
    Render_EmitGfxCmd(BH_GFX_DP_SETSCISSOR_HI,
                      (scissor_lrx << BH_DL_SCISSOR_X_SHIFT) | scissor_lry);
}

void Render_Routine_026(u8 red, u8 green, u8 blue, s32 top_y, s32 bottom_y) {
    void *fb_raw = &gBhState_0269;
    BhDisplayFbPair *frame_bufs = fb_raw;
    s32 clamped_top = top_y;
    s32 clamped_bottom = bottom_y;
    u32 fill_16;
    u32 rect_xl;
    u32 rect_yl;
    u32 rect_yh;

    if (clamped_top < 0) {
        clamped_top = 0;
    }
    if (gBhState_0309 < clamped_bottom) {
        clamped_bottom = gBhState_0309;
    }

    fill_16 = (((u32)red << BH_RGBA5551_R_SHIFT) & BH_RGBA5551_R_MASK) |
              (((u32)green << BH_RGBA5551_G_SHIFT) & BH_RGBA5551_G_MASK) |
              (((u32)blue >> BH_RGBA5551_B_SHIFT) & BH_RGBA5551_B_MASK) |
              BH_RGBA5551_ALPHA_BIT;

    rect_xl = (u32)(gBhState_0308 - 1) & BH_DL_RECT_COORD_MASK;
    rect_yl = (u32)clamped_bottom & BH_DL_RECT_COORD_MASK;
    rect_yh = (u32)clamped_top & BH_DL_RECT_COORD_MASK;

    Render_EmitGfxCmd(BH_GFX_DP_PIPESYNC_HI, 0U);
    Render_EmitGfxCmd(BH_GFX_DP_CYCLETYPE_HI, BH_GFX_DP_CYCLETYPE_FILL);
    Render_EmitGfxCmd(BH_GFX_DP_SETCIMG_RGBA16_320,
                      Render_K0PhysAddr(frame_bufs->buffers[gBhConst_0050]));
    Render_EmitGfxCmd(BH_GFX_DP_SETFILLCOLOR_HI,
                      (fill_16 << BH_RGBA5551_PAIR_SHIFT) | fill_16);
    Render_EmitGfxCmd(BH_GFX_DP_PIPESYNC_HI, 0U);
    Render_EmitGfxCmd(BH_GFX_DP_FILLRECT_HI |
                      (rect_xl << BH_DL_RECT_XL_SHIFT) |
                      (rect_yl << BH_DL_RECT_Y_SHIFT),
                      rect_yh << BH_DL_RECT_Y_SHIFT);
    Render_EmitGfxCmd(BH_GFX_DP_CYCLETYPE_HI, BH_GFX_DP_CYCLETYPE_1CYC);
    Render_EmitGfxCmd(BH_GFX_DP_PIPESYNC_HI, 0U);
}

void Render_Routine_027(void) {
    u32 rect_xl = (u32)(gBhState_0308 - 1) & BH_DL_RECT_COORD_MASK;
    u32 rect_yl = (u32)(gBhState_0309 - 1) & BH_DL_RECT_COORD_MASK;

    Render_EmitGfxCmd(BH_GFX_DP_PIPESYNC_HI, 0U);
    Render_EmitGfxCmd(BH_GFX_DP_CYCLETYPE_HI, BH_GFX_DP_CYCLETYPE_FILL);
    Render_EmitGfxCmd(BH_GFX_DP_SETCIMG_RGBA16_320, Render_ExtractAddr(gRomAsset_0007));
    Render_EmitGfxCmd(BH_GFX_DP_SETFILLCOLOR_HI, BH_GFX_DP_ZBUF_CLEAR_PAIR);
    Render_EmitGfxCmd(BH_GFX_DP_FILLRECT_HI |
                      (rect_xl << BH_DL_RECT_XL_SHIFT) |
                      (rect_yl << BH_DL_RECT_Y_SHIFT),
                      0U);
    Render_EmitGfxCmd(BH_GFX_DP_CYCLETYPE_HI, BH_GFX_DP_CYCLETYPE_1CYC);
    Render_EmitGfxCmd(BH_GFX_DP_PIPESYNC_HI, 0U);
}
