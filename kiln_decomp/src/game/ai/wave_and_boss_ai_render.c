/* Weapon selector HUD rendering, ammo digit formatting, slot cycling, and weapon validation. */
#include "game_api.h"
#include "ai/wave_and_boss_ai_render.h"

STATIC_ASSERT(sizeof(BhWaveRenderGfxCmd) == 8, "BhWaveRenderGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhWaveRenderRgb) == 3, "BhWaveRenderRgb must be 3 bytes");
STATIC_ASSERT(sizeof(BhWaveWeaponHudSlot) == 4, "BhWaveWeaponHudSlot must be 4 bytes");
STATIC_ASSERT(offsetof(BhWaveWeaponHudSlot, weapon_id) == 3, "BhWaveWeaponHudSlot.weapon_id must be at 0x03");
STATIC_ASSERT(sizeof(BhWaveHudEntityStats) == 0x70, "BhWaveHudEntityStats must be 0x70 bytes");
STATIC_ASSERT(offsetof(BhWaveHudEntityStats, flags_30) == 0x30, "BhWaveHudEntityStats.flags_30 must be at 0x30");

/* Converts a 32-bit guest virtual address integer into a generic pointer without pointer casts. */
static void *WaveAnd_RenderPtrFromAddr(u32 addr) {
    BhWaveRenderAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic pointer into a 32-bit address integer without pointer casts. */
static u32 WaveAnd_RenderPtrToAddr(void *ptr) {
    BhWaveRenderAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Appends one 64-bit RSP/RDP display list command to the global display list cursor. */
static void WaveAnd_RenderEmitGfxCmd(u32 w0, u32 w1) {
    void *cmd_raw = WaveAnd_RenderPtrFromAddr(gBhState_0023);
    BhWaveRenderGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhWaveRenderGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Packs a 24-bit RGB palette entry and 8-bit alpha into a SETPRIMCOLOR word1 value. */
static u32 WaveAnd_PackPrimRgba(const BhWaveRenderRgb *rgb, u8 alpha) {
    return ((u32)rgb->r << 24) | ((u32)rgb->g << 16) | ((u32)rgb->b << 8) | (u32)alpha;
}

void WaveAnd_085(s16 pos_x, s16 pos_y, u8 digit_idx) {
    u32 glyph_addr = (WaveAnd_RenderPtrToAddr(gRspSegment_0023) +
                      ((u32)digit_idx << BH_WAVE_HUD_GLYPH_STRIDE_SHIFT)) &
                     BH_WAVE_RENDER_PHYS_ADDR_MASK;
    s16 xh_raw = (s16)((pos_x + BH_WAVE_HUD_GLYPH_SIZE_PX) * 4);
    s16 yh_raw = (s16)((pos_y + BH_WAVE_HUD_GLYPH_SIZE_PX) * 4);
    s16 xl_raw = (s16)(pos_x * 4);
    s16 yl_raw = (s16)(pos_y * 4);
    u32 xh = (xh_raw > 0) ? ((u32)(s32)xh_raw & 0xFFFU) : 0U;
    u32 yh = (yh_raw > 0) ? ((u32)(s32)yh_raw & 0xFFFU) : 0U;
    u32 xl = (xl_raw > 0) ? ((u32)(s32)xl_raw & 0xFFFU) : 0U;
    u32 yl = (yl_raw > 0) ? ((u32)(s32)yl_raw & 0xFFFU) : 0U;
    s32 s_off = 0;
    s32 t_off = 0;

    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_TIMG_HUD, glyph_addr);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_TILE_GLYPH_LD, BH_WAVE_RENDER_TILE_GLYPH_LOAD);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_LOAD_SYNC, 0U);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_LOAD_BLOCK, BH_WAVE_RENDER_BLOCK_GLYPH);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_PIPE_SYNC, 0U);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_TILE_GLYPH_DRW, BH_WAVE_RENDER_TILE_GLYPH_DRAW);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_TILE_SIZE, BH_WAVE_RENDER_SIZE_GLYPH);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_PIPE_SYNC, 0U);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_TEXRECT | (xh << 12) | yh, (xl << 12) | yl);

    if (xl_raw < 0) {
        s32 s_shift = (s32)xl_raw * 16;

        if (s_shift < 0) {
            s_off = s_shift;
        }
    }
    if (pos_y < 0) {
        s32 t_shift = (s32)yl_raw * 16;

        if (t_shift < 0) {
            t_off = t_shift;
        }
    }
    WaveAnd_RenderEmitGfxCmd(
        BH_WAVE_RENDER_GFX_RDPHALF_1,
        ((u32)(-s_off) << 16) | ((u32)(-t_off) & 0xFFFFU)
    );
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_RDPHALF_2, BH_WAVE_RENDER_SCALE_GLYPH);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_PIPE_SYNC, 0U);
}

void WaveAnd_086(s16 ammo_count, s16 pos_y) {
    u8 hundreds;
    u8 tens;
    u8 ones;
    s16 draw_y = (s16)(pos_y + BH_WAVE_HUD_DIGIT_Y_OFFSET);

    if (ammo_count == BH_WAVE_HUD_AMMO_UNLIMITED) {
        hundreds = BH_WAVE_HUD_GLYPH_UNLIMITED;
        tens = BH_WAVE_HUD_GLYPH_UNLIMITED;
        ones = BH_WAVE_HUD_GLYPH_UNLIMITED;
    } else {
        s16 rem;

        hundreds = (u8)(ammo_count / 100);
        rem = (s16)(ammo_count - ((s16)hundreds * 100));
        tens = (u8)(rem / 10);
        ones = (u8)(rem - ((s16)tens * 10));
    }

    WaveAnd_085((s16)(BH_WAVE_HUD_DIGIT_HUNDREDS_X - gArenaWork_0269), draw_y, hundreds);
    WaveAnd_085((s16)(BH_WAVE_HUD_DIGIT_TENS_X - gArenaWork_0269), draw_y, tens);
    WaveAnd_085((s16)(BH_WAVE_HUD_DIGIT_ONES_X - gArenaWork_0269), draw_y, ones);
}

void WaveAnd_087(void) {
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_PIPE_SYNC, 0U);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_OTHERMODE_H_14, 0U);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_CLEAR_GEOM_MODE, BH_WAVE_RENDER_CLEAR_GEOM_ALL);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SP_TEXTURE_ON, BH_WAVE_RENDER_TEXTURE_SCALE);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_OTHERMODE_H_0C, BH_WAVE_RENDER_OTHERMODE_H_0C_VAL);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_OTHERMODE_H_06, 0U);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_OTHERMODE_H_13, 0U);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_OTHERMODE_L, BH_WAVE_RENDER_GFX_OTHERMODE_L_HUD);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_OTHERMODE_H_0E, 0U);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_GEOM_MODE, BH_WAVE_RENDER_GEOM_SET_4);
}

void WaveAnd_088(u8 slot_idx) {
    void *slots_raw = &gArenaWork_0786;
    const BhWaveWeaponHudSlot *slots = slots_raw;
    void *bg_colors_raw = &gGameData_0337;
    const BhWaveRenderRgb *bg_colors = bg_colors_raw;
    void *border_colors_raw = &gGameData_0338;
    const BhWaveRenderRgb *border_colors = border_colors_raw;
    void *sprite_table_raw = &gBhConst_0190;
    const s32 *sprite_table = sprite_table_raw;
    const u8 *inventory = &gBhState_0172;
    const BhWaveWeaponHudSlot *slot = &slots[slot_idx];
    s16 ammo_count;
    u8 color_state;
    s32 sprite_idx;
    u32 icon_addr;
    s16 text_y;
    s16 box_xh_raw;
    s16 box_yh_raw;
    s16 box_xl_raw;
    s16 box_yl_raw;
    u32 box_xh;
    u32 box_yh;
    u32 box_xl;
    u32 box_yl;
    s32 s_off = 0;
    s32 t_off = 0;

    if (gArenaWork_0269 >= BH_WAVE_HUD_SLIDE_MAX) {
        return;
    }

    ammo_count = WaveAnd_079(slot_idx);
    WaveAnd_087();

    if (ammo_count == 0) {
        color_state = BH_WAVE_HUD_COLOR_EMPTY;
    } else if (gArenaWork_0789 == (s32)slot_idx) {
        color_state = BH_WAVE_HUD_COLOR_SELECTED;
    } else {
        color_state = BH_WAVE_HUD_COLOR_AVAILABLE;
    }

    WaveAnd_RenderEmitGfxCmd(
        BH_WAVE_RENDER_GFX_SET_PRIM_COLOR,
        WaveAnd_PackPrimRgba(&bg_colors[color_state], slot->alpha)
    );
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_TIMG_TLUT, WaveAnd_RenderPtrToAddr(&gArenaWork_0108));
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_TILE_SYNC, 0U);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_TILE_TLUT, BH_WAVE_RENDER_TILE_TLUT_W1);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_LOAD_SYNC, 0U);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_LOAD_TLUT, BH_WAVE_RENDER_LOAD_TLUT_256);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_PIPE_SYNC, 0U);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_PIPE_SYNC, 0U);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_COMBINE_ICON, BH_WAVE_RENDER_GFX_COMBINE_ICON_LO);

    sprite_idx = sprite_table[inventory[slot->weapon_id]];
    icon_addr = (WaveAnd_RenderPtrToAddr(&gArenaWork_0107) +
                 ((u32)sprite_idx * BH_WAVE_HUD_ICON_STRIDE_BYTES)) &
                BH_WAVE_RENDER_PHYS_ADDR_MASK;
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_TIMG_ICON, icon_addr);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_TILE_ICON_LOAD, BH_WAVE_RENDER_TILE_ICON_LOAD);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_LOAD_SYNC, 0U);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_LOAD_BLOCK, BH_WAVE_RENDER_BLOCK_ICON);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_PIPE_SYNC, 0U);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_TILE_ICON_DRAW, BH_WAVE_RENDER_TILE_ICON_DRAW);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_TILE_SIZE, BH_WAVE_RENDER_SIZE_ICON);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_PIPE_SYNC, 0U);

    if (gArenaWork_0789 != (s32)slot_idx) {
        u32 icon_xh = (u32)((BH_WAVE_HUD_ICON_UNSEL_XH - gArenaWork_0269) * 4) & 0xFFFU;
        u32 icon_yh = (u32)((slot->pos_y + BH_WAVE_HUD_ICON_UNSEL_YH_OFF) * 4) & 0xFFFU;
        u32 icon_xl = (u32)((BH_WAVE_HUD_ICON_UNSEL_XL - gArenaWork_0269) * 4) & 0xFFFU;
        u32 icon_yl = (u32)((slot->pos_y + BH_WAVE_HUD_ICON_UNSEL_YL_OFF) * 4) & 0xFFFU;

        WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_TEXRECT | (icon_xh << 12) | icon_yh, (icon_xl << 12) | icon_yl);
        WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_RDPHALF_1, 0U);
        WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_RDPHALF_2, BH_WAVE_RENDER_SCALE_ICON_UNSEL);
        text_y = (s16)(slot->pos_y + BH_WAVE_HUD_ICON_UNSEL_TEXT_Y_OFF);
    } else {
        u32 icon_xh = (u32)((BH_WAVE_HUD_ICON_SEL_XH - gArenaWork_0269) * 4) & 0xFFFU;
        u32 icon_yh = (u32)((slot->pos_y + BH_WAVE_HUD_ICON_SEL_YH_OFF) * 4) & 0xFFFU;
        u32 icon_xl = (u32)((BH_WAVE_HUD_ICON_SEL_XL - gArenaWork_0269) * 4) & 0xFFFU;
        u32 icon_yl = (u32)((slot->pos_y + BH_WAVE_HUD_ICON_SEL_YL_OFF) * 4) & 0xFFFU;

        WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_TEXRECT | (icon_xh << 12) | icon_yh, (icon_xl << 12) | icon_yl);
        WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_RDPHALF_1, 0U);
        WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_RDPHALF_2, BH_WAVE_RENDER_SCALE_ICON_SEL);
        text_y = (s16)(slot->pos_y + BH_WAVE_HUD_ICON_SEL_TEXT_Y_OFF);
    }

    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_PIPE_SYNC, 0U);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_COMBINE_BOX, BH_WAVE_RENDER_GFX_COMBINE_BOX_LO);
    WaveAnd_RenderEmitGfxCmd(
        BH_WAVE_RENDER_GFX_SET_PRIM_COLOR,
        WaveAnd_PackPrimRgba(&border_colors[color_state], slot->alpha)
    );
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_PIPE_SYNC, 0U);
    WaveAnd_RenderEmitGfxCmd(
        BH_WAVE_RENDER_GFX_SET_TIMG_HUD,
        WaveAnd_RenderPtrToAddr(gRspSegment_0060) & BH_WAVE_RENDER_PHYS_ADDR_MASK
    );
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_TILE_GLYPH_LD, BH_WAVE_RENDER_TILE_BOX_LOAD);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_LOAD_SYNC, 0U);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_LOAD_BLOCK, BH_WAVE_RENDER_BLOCK_BOX);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_PIPE_SYNC, 0U);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_TILE_BOX_DRAW, BH_WAVE_RENDER_TILE_BOX_DRAW);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_SET_TILE_SIZE, BH_WAVE_RENDER_SIZE_BOX);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_PIPE_SYNC, 0U);

    box_xh_raw = (s16)((BH_WAVE_HUD_BOX_XH - gArenaWork_0269) * 4);
    box_yh_raw = (s16)((text_y + BH_WAVE_HUD_BOX_H_OFF) * 4);
    box_xl_raw = (s16)((BH_WAVE_HUD_BOX_XL - gArenaWork_0269) * 4);
    box_yl_raw = (s16)(text_y * 4);
    box_xh = (box_xh_raw > 0) ? ((u32)(s32)box_xh_raw & 0xFFFU) : 0U;
    box_yh = (box_yh_raw > 0) ? ((u32)(s32)box_yh_raw & 0xFFFU) : 0U;
    box_xl = (box_xl_raw > 0) ? ((u32)(s32)box_xl_raw & 0xFFFU) : 0U;
    box_yl = (box_yl_raw > 0) ? ((u32)(s32)box_yl_raw & 0xFFFU) : 0U;
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_TEXRECT | (box_xh << 12) | box_yh, (box_xl << 12) | box_yl);

    if (box_xl_raw < 0) {
        s32 s_shift = (s32)box_xl_raw * 8;

        if (s_shift < 0) {
            s_off = s_shift;
        }
    }
    if (text_y < 0) {
        s32 t_shift = (s32)box_yl_raw * 8;

        if (t_shift < 0) {
            t_off = t_shift;
        }
    }
    WaveAnd_RenderEmitGfxCmd(
        BH_WAVE_RENDER_GFX_RDPHALF_1,
        ((u32)(-s_off) << 16) | ((u32)(-t_off) & 0xFFFFU)
    );
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_RDPHALF_2, BH_WAVE_RENDER_SCALE_BOX);
    WaveAnd_RenderEmitGfxCmd(BH_WAVE_RENDER_GFX_PIPE_SYNC, 0U);

    if (color_state == BH_WAVE_HUD_COLOR_SELECTED) {
        WaveAnd_RenderEmitGfxCmd(
            BH_WAVE_RENDER_GFX_SET_PRIM_COLOR,
            (u32)slot->alpha | BH_WAVE_HUD_PRIM_WHITE_RGB
        );
    }
    WaveAnd_086(ammo_count, text_y);
}

void WaveAnd_089(void) {
    s32 slot_idx;

    if (gArenaWork_0444 == BH_WAVE_HUD_GAME_MODE_3) {
        return;
    }

    WaveAnd_087();
    if ((gArenaWork_0793 == 0) && (gArenaWork_0788 > 0)) {
        WaveAnd_088(gArenaWork_0790);
        return;
    }

    for (slot_idx = 0; slot_idx < gArenaWork_0788; slot_idx++) {
        WaveAnd_088((u8)slot_idx);
    }
}

void WaveAnd_090(void) {
    void *slots_raw = &gArenaWork_0786;
    const BhWaveWeaponHudSlot *slots = slots_raw;
    const u8 *inventory = &gBhState_0172;

    gBhState_0390 = (s16)slots[gArenaWork_0789].weapon_id;
    WaveAnd_069((s16)inventory[gBhState_0390]);
}

void WaveAnd_091(void) {
    void *player_raw = WaveAnd_RenderPtrFromAddr(gBhState_0019);
    const BhWaveHudPlayerView *player = player_raw;
    void *stats_raw = &gArenaWork_0828;
    const BhWaveHudEntityStats *entity_stats = stats_raw;
    void *remap_raw = &gGameData_0334;
    const u8 *player_label_map = remap_raw;

    if (gBhState_0433 != 0) {
        return;
    }

    if (gGameData_0007 == gBhState_0019) {
        gArenaWork_0792 = (s32)player_label_map[entity_stats[player->vehicle_id].weapon_id];
    } else {
        gArenaWork_0792 = entity_stats[player->vehicle_id].weapon_id + BH_WAVE_HUD_LABEL_ALT_OFFSET;
    }

    if (gBhConst_0029 == BH_WAVE_HUD_LANG_ENGLISH) {
        return;
    }

    switch ((BhWaveHudLabelId)gArenaWork_0792) {
    case BH_WAVE_HUD_LABEL_EN_19:
        gArenaWork_0792 = BH_WAVE_HUD_LABEL_FR_D8;
        break;
    case BH_WAVE_HUD_LABEL_EN_1A:
        gArenaWork_0792 = BH_WAVE_HUD_LABEL_FR_D9;
        break;
    case BH_WAVE_HUD_LABEL_EN_1B:
        gArenaWork_0792 = BH_WAVE_HUD_LABEL_FR_DA;
        break;
    case BH_WAVE_HUD_LABEL_EN_2C:
        gArenaWork_0792 = BH_WAVE_HUD_LABEL_FR_DF;
        break;
    case BH_WAVE_HUD_LABEL_EN_67:
        gArenaWork_0792 = BH_WAVE_HUD_LABEL_FR_DE;
        break;
    case BH_WAVE_HUD_LABEL_EN_63:
        gArenaWork_0792 = BH_WAVE_HUD_LABEL_FR_DD;
        break;
    case BH_WAVE_HUD_LABEL_EN_1C:
        gArenaWork_0792 = BH_WAVE_HUD_LABEL_FR_DB;
        break;
    case BH_WAVE_HUD_LABEL_EN_41:
        gArenaWork_0792 = BH_WAVE_HUD_LABEL_FR_DC;
        break;
    case BH_WAVE_HUD_LABEL_EN_76:
        gArenaWork_0792 = BH_WAVE_HUD_LABEL_FR_E0;
        break;
    case BH_WAVE_HUD_LABEL_EN_73:
        gArenaWork_0792 = BH_WAVE_HUD_LABEL_FR_E1;
        break;
    case BH_WAVE_HUD_LABEL_EN_72:
        gArenaWork_0792 = BH_WAVE_HUD_LABEL_FR_E2;
        break;
    case BH_WAVE_HUD_LABEL_EN_74:
        gArenaWork_0792 = BH_WAVE_HUD_LABEL_FR_E3;
        break;
    default:
        return;
    }

    if (gBhConst_0029 == BH_WAVE_HUD_LANG_GERMAN) {
        gArenaWork_0792 += BH_WAVE_HUD_LABEL_GERMAN_DELTA;
    }
}

void WaveAnd_092(void) {
    s32 prev_slot = gArenaWork_0789;

    if (gArenaWork_0788 == 0) {
        return;
    }

    if (gArenaWork_0789 == 0) {
        gArenaWork_0789 = gArenaWork_0788 - 1;
    } else {
        gArenaWork_0789 -= 1;
    }
    WaveAnd_090();
    if (prev_slot != gArenaWork_0789) {
        WaveAnd_091();
    }
}

void WaveAnd_093(void) {
    s32 prev_slot = gArenaWork_0789;

    if (gArenaWork_0788 == 0) {
        return;
    }

    if (gArenaWork_0789 >= (gArenaWork_0788 - 1)) {
        gArenaWork_0789 = 0;
    } else {
        gArenaWork_0789 += 1;
    }
    WaveAnd_090();
    if (prev_slot != gArenaWork_0789) {
        WaveAnd_091();
    }
}

void WaveAnd_094(void) {
    void *slots_raw = &gArenaWork_0786;
    BhWaveWeaponHudSlot *slots = slots_raw;
    s16 spread = (s16)(((gArenaWork_0788 - gArenaWork_0789) * BH_WAVE_HUD_SLOT_STEP_UNSELECTED) -
                       BH_WAVE_HUD_SLOT_STEP_UNSELECTED);
    s32 base_y = (gBhState_0004 == BH_WAVE_HUD_ERA_5) ? BH_WAVE_HUD_BASE_Y_ERA_5 : BH_WAVE_HUD_BASE_Y_DEFAULT;
    s8 slot_idx = (s8)(gArenaWork_0788 - 1);
    s16 cur_y = (s16)(((base_y + spread) - ((s16)(spread / 6) * gArenaWork_0795)) - 4);

    while (slot_idx >= 0) {
        BhWaveWeaponHudSlot *slot = &slots[slot_idx];

        if ((s32)slot_idx == gArenaWork_0789) {
            cur_y = (s16)(cur_y - BH_WAVE_HUD_SLOT_STEP_SELECTED);
            slot->alpha = BH_WAVE_HUD_ALPHA_SELECTED;
        } else {
            cur_y = (s16)(cur_y - BH_WAVE_HUD_SLOT_STEP_UNSELECTED);
            slot->alpha = (u8)(gArenaWork_0795 * BH_WAVE_HUD_ALPHA_STEP);
        }
        slot->pos_y = cur_y;
        slot_idx -= 1;
    }
}

s32 WaveAnd_095(s16 weapon_id) {
    void *player_raw = WaveAnd_RenderPtrFromAddr(gBhState_0019);
    const BhWaveHudPlayerView *player = player_raw;
    void *stats_raw = &gArenaWork_0828;
    const BhWaveHudEntityStats *entity_stats = stats_raw;
    u8 vehicle_id;

    if (weapon_id == BH_WAVE_WEAPON_INVALID_1) {
        return 0;
    }

    vehicle_id = player->vehicle_id;
    if (vehicle_id == BH_WAVE_HUD_VEHICLE_FOOT) {
        return weapon_id < BH_WAVE_WEAPON_FOOT_MAX;
    }
    if (vehicle_id == BH_WAVE_HUD_VEHICLE_19) {
        return (weapon_id >= BH_WAVE_WEAPON_V19_MIN) && (weapon_id < BH_WAVE_WEAPON_V19_MAX);
    }
    if ((entity_stats[vehicle_id].flags_30 & BH_WAVE_HUD_TYPE_FLAG_ALT_WEAPONS) != 0U) {
        return (weapon_id < BH_WAVE_WEAPON_ALT_MAX) || (weapon_id == BH_WAVE_WEAPON_SPECIAL_B);
    }
    return (weapon_id == BH_WAVE_WEAPON_SPECIAL_B) || (weapon_id == BH_WAVE_WEAPON_SPECIAL_C);
}

s32 WaveAnd_096(void) {
    void *slots_raw = &gArenaWork_0786;
    const BhWaveWeaponHudSlot *slots = slots_raw;
    const u8 *inventory = &gBhState_0172;
    s16 has_ammo = WaveAnd_079(gArenaWork_0790);

    gBhState_0390 = (s16)slots[gArenaWork_0789].weapon_id;
    if (gArenaWork_0789 < gArenaWork_0788) {
        u8 weapon_id = inventory[gBhState_0390];

        if ((weapon_id != 0U) && (has_ammo != 0) && (WaveAnd_095((s16)weapon_id) != 0)) {
            return 1;
        }
    }

    osSyncPrintf("Weapon %d not valid\n", gArenaWork_0789);
    return 0;
}
