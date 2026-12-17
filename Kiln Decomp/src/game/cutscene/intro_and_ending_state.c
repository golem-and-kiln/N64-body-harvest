/* In-game HUD health/shield bars, pause-menu radial/grid overlay, and localized cutscene prompt helpers. */
#include "game_api.h"
#include "cutscene/intro_and_ending_state.h"

STATIC_ASSERT(sizeof(BhCsIntroGfxCmd) == 8, "BhCsIntroGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhCsIntroVtx) == 0x10, "BhCsIntroVtx must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhCsIntroVehicleType) == 0x70, "BhCsIntroVehicleType must be 0x70 bytes");

/* Converts a 32-bit guest virtual address stored in a u32 global into a host pointer without casts. */
static void *Cs_AddrToPtr(u32 addr) {
    BhCsIntroAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer to a 32-bit guest/physical address value without pointer casts. */
static u32 Cs_PtrToAddr(void *ptr) {
    BhCsIntroAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Converts a string literal to u8 * through void * without a pointer cast. */
static u8 *Cs_TextArg(void *str) {
    return str;
}

/* Appends one 64-bit RSP/RDP command pair to the active display list cursor at gBhState_0023. */
static void Cs_EmitGfx(u32 word0, u32 word1) {
    void *cmd_raw = Cs_AddrToPtr(gBhState_0023);
    BhCsIntroGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhCsIntroGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Allocates four 16-byte RSP vertices from the vertex cursor at gBhState_0040. */
static BhCsIntroVtx *Cs_AllocQuadVtx(void) {
    void *vtx_raw = Cs_AddrToPtr(gBhState_0040);

    gBhState_0040 += BH_CS_VTX_QUAD_BYTES;
    return vtx_raw;
}

/* Clamps a scaled flash intensity level to an unsigned 8-bit color byte. */
static u8 Cs_ClampFlashByte(s32 flash_level) {
    s32 scaled = flash_level << BH_CS_FLASH_SHIFT;

    if (scaled >= BH_CS_COLOR_OVERFLOW) {
        return BH_CS_COLOR_MAX_U8;
    }
    return (u8)scaled;
}

/* Clamps a floating-point color channel calculation to an unsigned 8-bit color byte. */
static u8 Cs_ClampColorByte(f64 value) {
    s32 rounded;

    if (value > BH_CS_COLOR_MAX_F64) {
        value = BH_CS_COLOR_MAX_F64;
    }
    rounded = (s32)value;
    if (rounded < 0) {
        return BH_CS_COLOR_MAX_U8;
    }
    return (u8)rounded;
}

/* Computes the 8-frame pulsing flash intensity for a low-resource HUD gauge. */
static s16 Cs_CalcLowGaugeFlash(s32 is_low) {
    if (is_low != 0) {
        return (s16)(BH_CS_FLASH_CYCLE_LEN - (gCsData_0117 % BH_CS_FLASH_CYCLE_LEN));
    }
    return 0;
}

/* Steps and clamps a HUD slide offset toward 0 or BH_CS_HUD_SLIDE_MAX. */
static void Cs_UpdateSlideOffset(s16 *offset, s16 *delta) {
    if (*delta != 0) {
        *offset = (s16)(*offset + *delta);
        if (*offset > BH_CS_HUD_SLIDE_MAX) {
            *offset = BH_CS_HUD_SLIDE_MAX;
            *delta = 0;
        }
        if (*offset < 0) {
            *offset = 0;
            *delta = 0;
        }
    }
}

/* Looks up a localized text string by table index and forwards it to Comms_Routine_040. */
static void Cs_ShowLocalizedText(s32 text_id) {
    void *en_blob_raw = &gCsData_0088;
    void *en_off_raw = &gCsData_0089;
    void *fr_blob_raw = &gCsData_0090;
    void *fr_off_raw = &gCsData_0091;
    void *de_blob_raw = &gCsData_0092;
    void *de_off_raw = &gCsData_0093;
    u8 *blob;
    const u16 *offsets;

    switch ((s16)gBhConst_0029) {
    case BH_CS_LANG_ENGLISH:
        blob = en_blob_raw;
        offsets = en_off_raw;
        Comms_Routine_040(&blob[offsets[text_id]]);
        return;
    case BH_CS_LANG_FRENCH:
        blob = fr_blob_raw;
        offsets = fr_off_raw;
        Comms_Routine_040(&blob[offsets[text_id]]);
        return;
    case BH_CS_LANG_GERMAN:
        blob = de_blob_raw;
        offsets = de_off_raw;
        Comms_Routine_040(&blob[offsets[text_id]]);
        return;
    default:
        return;
    }
}

void Cs_Task_231(
    s16 pos_x,
    s16 pos_y,
    f32 fill_ratio,
    s32 use_alt_offset,
    void *icon_tex,
    s32 bar_mode,
    s32 icon_row,
    s32 flash_level,
    s16 bar_width
) {
    void *pos_raw = &gBhState_0020;
    Vec3s *pos_vec = pos_raw;
    void *scale_raw = &gBhState_0022;
    Vec3s *scale_vec = scale_raw;
    s16 slide_offset;
    s16 screen_y;
    s16 anchor_x;

    /* Reserve 4 vertices before emitting HUD bar commands. */
    gBhState_0040 += BH_CS_VTX_QUAD_BYTES;
    Cs_EmitGfx(BH_CS_GFX_DP_SETPRIMCOLOR, 0x3C5078C8U);

    if (Render_Routine_007(fill_ratio) == 0) {
        fill_ratio = 0.0f;
    }

    Cs_EmitGfx(BH_CS_GFX_SP_OTHERMODE_L, 0x00504240U);
    Cs_EmitGfx(BH_CS_GFX_SP_OM_H_TLUT, 0x00002000U);
    Cs_EmitGfx(BH_CS_GFX_SP_TEXTURE, 0x80008000U);
    Cs_EmitGfx(BH_CS_GFX_DP_SETCOMBINE_DEF, 0xFFFE793CU);
    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);

    slide_offset = (use_alt_offset != 0) ? gCsData_0294 : gCsData_0296;
    screen_y = (s16)(pos_y + slide_offset);

    pos_vec->x = 0;
    pos_vec->y = screen_y;
    pos_vec->z = 0;
    scale_vec->x = 0x100;
    scale_vec->y = 0x100;
    scale_vec->z = 0;

    Render_Routine_003(&pos_vec->x, NULL, &scale_vec->x, Cs_AddrToPtr((u32)gBhState_0024));
    Cs_EmitGfx(BH_CS_GFX_SP_MTX_BAR, (u32)gBhState_0024 & BH_CS_K0_PHYS_MASK);
    gBhState_0024 += (s32)BH_CS_MTX_BYTES;

    anchor_x = (s16)(pos_x + 7);
    Render_Routine_050(
        ((anchor_x - bar_width) - 0x0F) * 4,
        (screen_y - 8) * 4,
        (anchor_x + 4) * 4,
        (screen_y + 6) * 4,
        3U
    );

    if (bar_mode != BH_CS_BAR_MODE_EMPTY) {
        BhCsIntroVtx *vtx = Cs_AllocQuadVtx();
        s16 right_x = (s16)(s32)((f32)(anchor_x - 0x30) + ((f32)bar_width * fill_ratio) + 1.0f);
        s16 left_x = (s16)(anchor_x - 0x2F);
        u8 flash_byte = Cs_ClampFlashByte(flash_level);
        s16 s_end;

        vtx[0].x = left_x;
        vtx[3].x = left_x;
        vtx[1].x = right_x;
        vtx[2].x = right_x;

        vtx[0].y = 3;
        vtx[1].y = 3;
        vtx[2].y = -4;
        vtx[3].y = -4;

        vtx[0].z = -1;
        vtx[1].z = -1;
        vtx[2].z = -1;
        vtx[3].z = -1;

        if (bar_mode == BH_CS_BAR_MODE_SHIELD) {
            u8 green_byte = Cs_ClampColorByte(((f64)(1.0f - fill_ratio) * BH_CS_COLOR_MAX_F64) + (f64)(flash_level << BH_CS_FLASH_SHIFT));

            vtx[0].r = BH_CS_COLOR_MAX_U8;
            vtx[1].r = BH_CS_COLOR_MAX_U8;
            vtx[2].r = BH_CS_COLOR_MAX_U8;
            vtx[3].r = BH_CS_COLOR_MAX_U8;

            vtx[0].g = green_byte;
            vtx[1].g = green_byte;
            vtx[2].g = green_byte;
            vtx[3].g = green_byte;

            vtx[0].b = flash_byte;
            vtx[1].b = flash_byte;
            vtx[2].b = flash_byte;
            vtx[3].b = flash_byte;

            s_end = (s16)(s32)((f32)(bar_width * gBhState_0002) * fill_ratio);
        } else {
            u8 green_byte = Cs_ClampColorByte(((f64)fill_ratio * BH_CS_COLOR_MAX_F64) + (f64)(flash_level << BH_CS_FLASH_SHIFT));

            vtx[0].r = BH_CS_COLOR_MAX_U8;
            vtx[3].r = BH_CS_COLOR_MAX_U8;
            vtx[0].g = flash_byte;
            vtx[3].g = flash_byte;
            vtx[0].b = flash_byte;
            vtx[3].b = flash_byte;

            vtx[1].r = BH_CS_COLOR_MAX_U8;
            vtx[2].r = BH_CS_COLOR_MAX_U8;
            vtx[1].g = green_byte;
            vtx[2].g = green_byte;
            vtx[1].b = flash_byte;
            vtx[2].b = flash_byte;

            s_end = (s16)(s32)((f32)(gBhState_0388 << 10) * fill_ratio);
        }

        vtx[0].s = 0;
        vtx[0].t = 0;
        vtx[1].t = 0;
        vtx[3].s = 0;
        vtx[2].t = 0x400;
        vtx[3].t = 0x400;
        vtx[1].s = s_end;
        vtx[2].s = s_end;

        Cs_EmitGfx(BH_CS_GFX_SP_TEXTURE_ON, 0x80008000U);
        Cs_EmitGfx(BH_CS_GFX_SP_OTHERMODE_L, 0x0F0A4000U);
        Cs_EmitGfx(BH_CS_GFX_DP_SETTIMG_16B, Cs_PtrToAddr(&gCsData_0094));
        Cs_EmitGfx(BH_CS_GFX_DP_SETTILE_LOAD16, 0x0700C030U);
        Cs_EmitGfx(BH_CS_GFX_DP_LOADSYNC, 0U);
        Cs_EmitGfx(BH_CS_GFX_DP_LOADBLOCK, 0x0701F800U);
        Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
        Cs_EmitGfx(BH_CS_GFX_DP_SETTILE_BAR_D, 0x0000C030U);
        Cs_EmitGfx(BH_CS_GFX_DP_SETTILESIZE, 0x0001C01CU);
        Cs_EmitGfx(BH_CS_GFX_SP_OM_H_TLUT, 0x00002000U);
        Cs_EmitGfx(BH_CS_GFX_DP_SETCOMBINE_BAR, 0xFFFE7339U);
        Cs_EmitGfx(BH_CS_GFX_SP_CLEAR_GEOM, 0x00002000U);
        Cs_EmitGfx(BH_CS_GFX_SP_VTX_4, (gBhState_0040 - BH_CS_VTX_QUAD_BYTES) & BH_CS_K0_PHYS_MASK);
        Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
        Cs_EmitGfx(BH_CS_GFX_SP_2TRIS_QUAD, 0x00000406U);
        Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
        Cs_EmitGfx(BH_CS_GFX_SP_OM_H_TLUT, 0x00002000U);
    }

    if (icon_tex != NULL) {
        BhCsIntroVtx *vtx = Cs_AllocQuadVtx();
        s16 left_x = (s16)(anchor_x - 0x42);
        s16 right_x = (s16)(anchor_x - 0x30);
        s16 tex_hi = (s16)((icon_row * 0x30) + 0x600);
        s16 tex_lo = (s16)(-icon_row * 0x30);

        vtx[0].x = right_x;
        vtx[2].x = right_x;
        vtx[1].x = left_x;
        vtx[3].x = left_x;

        vtx[0].y = -9;
        vtx[1].y = -9;
        vtx[2].y = 9;
        vtx[3].y = 9;

        vtx[0].z = -1;
        vtx[1].z = -1;
        vtx[2].z = -1;
        vtx[3].z = -1;

        vtx[0].s = tex_hi;
        vtx[2].s = tex_hi;
        vtx[2].t = tex_hi;
        vtx[3].t = tex_hi;

        vtx[0].t = tex_lo;
        vtx[1].s = tex_lo;
        vtx[1].t = tex_lo;
        vtx[3].s = tex_lo;

        vtx[0].r = 0xB9U;
        vtx[1].r = 0xB9U;
        vtx[2].r = 0xB9U;
        vtx[3].r = 0xB9U;

        vtx[0].g = BH_CS_COLOR_MAX_U8;
        vtx[1].g = BH_CS_COLOR_MAX_U8;
        vtx[2].g = BH_CS_COLOR_MAX_U8;
        vtx[3].g = BH_CS_COLOR_MAX_U8;

        vtx[0].b = BH_CS_COLOR_MAX_U8;
        vtx[1].b = BH_CS_COLOR_MAX_U8;
        vtx[2].b = BH_CS_COLOR_MAX_U8;
        vtx[3].b = BH_CS_COLOR_MAX_U8;

        Cs_EmitGfx(BH_CS_GFX_SP_OTHERMODE_L, 0x00552048U);
        Cs_EmitGfx(BH_CS_GFX_SP_OM_H_TLUT, 0x00002000U);
        Cs_EmitGfx(BH_CS_GFX_SP_OM_H_COMBKEY, 0x00080000U);
        Cs_EmitGfx(BH_CS_GFX_SP_TEXTURE_ON, 0x80008000U);
        Cs_EmitGfx(BH_CS_GFX_DP_SETTIMG_16B, Cs_PtrToAddr(icon_tex));
        Cs_EmitGfx(BH_CS_GFX_DP_SETTILE_LOAD16, 0x070C0300U);
        Cs_EmitGfx(BH_CS_GFX_DP_LOADSYNC, 0U);
        Cs_EmitGfx(BH_CS_GFX_DP_LOADBLOCK, 0x0711F2ABU);
        Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
        Cs_EmitGfx(BH_CS_GFX_DP_SETTILE_ICON_D, 0x000C0300U);
        Cs_EmitGfx(BH_CS_GFX_DP_SETTILESIZE, 0x0005C05CU);
        Cs_EmitGfx(BH_CS_GFX_DP_SETCOMBINE_BAR, 0xFFFFF3F9U);
        Cs_EmitGfx(BH_CS_GFX_SP_VTX_4, (gBhState_0040 - BH_CS_VTX_QUAD_BYTES) & BH_CS_K0_PHYS_MASK);
        Cs_EmitGfx(BH_CS_GFX_SP_2TRIS_QUAD, 0x00060204U);
        Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
        Cs_EmitGfx(BH_CS_GFX_DP_SETCOMBINE_DEF, 0xFFFE793CU);
        Cs_EmitGfx(BH_CS_GFX_SP_TEXTURE, 0x80008000U);
    }

    Cs_EmitGfx(BH_CS_GFX_SP_POP_MTX, 0U);
}

void Cs_Task_232(void) {
    BhCsIntroOrthoBridge ortho_bridge;
    void *player_raw = Cs_AddrToPtr(gBhState_0019);
    const BhCsIntroPlayerState *player = player_raw;
    void *veh_raw = &gBhState_0011;
    const BhCsIntroPlayerState *veh_state = veh_raw;
    void *vtypes_raw = &gArenaWork_0101;
    const BhCsIntroVehicleType *vehicle_types = vtypes_raw;

    /* Binary 0x8001DB44 (named guLookAt in bh_sdk.h) is guOrtho in libgu. */
    ortho_bridge.sdk_lookat_fn = guLookAt;
    ortho_bridge.ortho_fn(
        &gCsData_0291,
        0.0f,
        (f32)gBhState_0308,
        (f32)gBhState_0309,
        0.0f,
        BH_CS_ORTHO_NEAR,
        BH_CS_ORTHO_FAR,
        BH_CS_ORTHO_SCALE
    );

    Cs_EmitGfx(BH_CS_GFX_SP_CLEAR_GEOM, 0x00023001U);
    Cs_EmitGfx(BH_CS_GFX_SP_TEXTURE, 0x80008000U);
    Cs_EmitGfx(BH_CS_GFX_DP_SETCOMBINE_DEF, 0xFFFE793CU);
    Cs_EmitGfx(BH_CS_GFX_SP_OTHERMODE_L, 0x00504240U);
    Cs_EmitGfx(BH_CS_GFX_SP_OM_H_TEXTLUT, 0U);
    Cs_EmitGfx(BH_CS_GFX_SP_OM_H_COMBKEY, 0x00080000U);
    Cs_EmitGfx(BH_CS_GFX_SP_OM_H_FILTER, 0U);

    Render_Routine_003(NULL, NULL, NULL, Cs_AddrToPtr((u32)gBhState_0024));
    Cs_EmitGfx(BH_CS_GFX_SP_MTX_MODELVIEW, (u32)gBhState_0024 & BH_CS_K0_PHYS_MASK);
    gBhState_0024 += (s32)BH_CS_MTX_BYTES;

    Cs_UpdateSlideOffset(&gCsData_0294, &gCsData_0295);
    Cs_UpdateSlideOffset(&gCsData_0296, &gCsData_0297);

    if (gCsData_0296 != BH_CS_HUD_SLIDE_MAX) {
        s32 y_shift = (gBhState_0004 == BH_CS_ERA_COMET) ? 0 : BH_CS_HUD_HEALTH_Y_OFF;
        s16 health_y = (s16)((gBhState_0309 + y_shift) - BH_CS_HUD_BAR_BASE_Y_OFF);

        if (player->health > 0) {
            u16 max_hp = vehicle_types[veh_state->type_id].max_health;

            Cs_Task_231(
                BH_CS_HUD_BAR_X,
                health_y,
                (f32)veh_state->health / (f32)max_hp,
                0,
                &gArenaWork_0119,
                BH_CS_BAR_MODE_HEALTH,
                0,
                (s32)gCsData_0300,
                BH_CS_HUD_BAR_WIDTH
            );
        } else {
            Cs_Task_231(
                BH_CS_HUD_BAR_X,
                health_y,
                0.0f,
                0,
                &gArenaWork_0119,
                BH_CS_BAR_MODE_EMPTY,
                0,
                0,
                BH_CS_HUD_BAR_WIDTH
            );
        }

        if (gBhState_0004 < BH_CS_ERA_COMET) {
            if ((gCsData_0298 != (u32)gBhState_0180) && (((s32)gBhConst_0184 - BH_CS_SHIELD_LOW_THRESH) >= (s32)gBhState_0180)) {
                gCsData_0301 = BH_CS_FLASH_CYCLE_LEN;
            }
            if ((s32)gBhConst_0184 < (s32)gBhState_0180) {
                gCsData_0298 = (u32)gBhConst_0184;
            } else {
                gCsData_0298 = (u32)gBhState_0180;
            }
            Cs_Task_231(
                BH_CS_HUD_BAR_X,
                (s16)(gBhState_0309 - BH_CS_HUD_BAR_BASE_Y_OFF),
                (f32)gCsData_0298 / (f32)gBhConst_0184,
                0,
                &gArenaWork_0120,
                BH_CS_BAR_MODE_SHIELD,
                0,
                (s32)gCsData_0301,
                BH_CS_HUD_BAR_WIDTH
            );
            gCsData_0298 = (u32)gBhState_0180;
        }
    }

    gCsData_0301 = Cs_CalcLowGaugeFlash(((s32)gBhConst_0184 - BH_CS_SHIELD_LOW_THRESH) < (s32)gBhState_0180);
    gCsData_0300 = Cs_CalcLowGaugeFlash(((s32)vehicle_types[gBhState_0393].max_health >> 2) >= gBhState_0202);

    Render_Routine_057(Cs_TextArg("%Y%a"), NULL, 0xFF, NULL);

    if ((s32)gBhState_0379 > 0) {
        s16 prompt_step;
        s32 prompt_y;

        if (((s32)gBhState_0378 - BH_CS_FLASH_CYCLE_LEN) < (s32)gBhState_0379) {
            prompt_step = (s16)(gBhState_0378 - gBhState_0379);
        } else {
            prompt_step = BH_CS_FLASH_CYCLE_LEN;
            if ((s32)gBhState_0379 < BH_CS_FLASH_CYCLE_LEN) {
                prompt_step = (s16)gBhState_0379;
            }
        }

        prompt_y = 0x30 - (prompt_step * 6);
        Cs_EmitGfx(BH_CS_GFX_DP_SETPRIMCOLOR, 0x8C96F0AAU);
        Render_Routine_050(0x1B8, (prompt_y + 0xAF) * 4, 0x310, (prompt_y + 0xD2) * 4, 0U);
    }

    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_TILESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_SP_OTHERMODE_L, 0x00504240U);
}

void Cs_Task_233(void) {
    void *player_raw = Cs_AddrToPtr(gBhState_0019);
    const BhCsIntroPlayerState *player = player_raw;
    void *icon_map_raw = &gCsData_0095;
    const u8 *icon_map = icon_map_raw;
    void *icon_bank_raw = &gArenaWork_0107;
    u8 *icon_bank = icon_bank_raw;
    void *sfx_raw = &gCsData_0100;
    const s8 *menu_move_sfx = sfx_raw;
    void *lock_raw = &gCsData_0102;
    const s16 *right_nav_locked = lock_raw;
    u8 menu_grid[BH_CS_MENU_GRID_COUNT];
    s32 slot_idx;
    s8 stick_x;
    s8 stick_y;
    s8 abs_x;
    s8 abs_y;
    s16 fade_alpha;
    u8 hovered_item;

    Cs_EmitGfx(BH_CS_GFX_SP_OM_H_FILTER, 0x00008000U);
    Cs_EmitGfx(BH_CS_GFX_SP_OM_H_COMBKEY, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_SETTIMG_CI4_PAL, Cs_PtrToAddr(&gArenaWork_0108));
    Cs_EmitGfx(BH_CS_GFX_DP_TILESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_SETTILE_CI4, 0x07000000U);
    Cs_EmitGfx(BH_CS_GFX_DP_LOADSYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_LOADTLUT, 0x073FC000U);
    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_SETCOMBINE_ICON, 0xFF2FFFFFU);
    Cs_EmitGfx(BH_CS_GFX_SP_OTHERMODE_L, 0x00504240U);

    for (slot_idx = BH_CS_MENU_GRID_COUNT - 1; slot_idx >= 0; slot_idx--) {
        menu_grid[slot_idx] = BH_CS_MENU_SLOT_EMPTY;
    }

    if (gCsData_0289 != 0) {
        menu_grid[4] = BH_CS_MENU_ITEM_0E;
        menu_grid[1] = BH_CS_MENU_ITEM_08;
    } else {
        menu_grid[1] = BH_CS_MENU_ITEM_0E;
        menu_grid[5] = BH_CS_MENU_ITEM_03;
        menu_grid[4] = BH_CS_MENU_ITEM_08;
        if (gBhState_0004 != BH_CS_ERA_COMET) {
            menu_grid[7] = BH_CS_MENU_ITEM_0D;
        }
    }

    stick_x = gBhState_0091;
    stick_y = gBhState_0387;
    abs_x = (stick_x >= 0) ? stick_x : (s8)(-stick_x);
    abs_y = (stick_y >= 0) ? stick_y : (s8)(-stick_y);
    if ((abs_x < BH_CS_STICK_DEADZONE) && (abs_y < BH_CS_STICK_DEADZONE)) {
        gCsData_0293 = 1;
    }

    if (gCsData_0293 == 1) {
        if ((stick_x < BH_CS_STICK_NEG_THRESH) && (gCsData_0099 >= 4U) &&
            (menu_grid[gCsData_0099 - 1U] != BH_CS_MENU_SLOT_EMPTY)) {
            gCsData_0099 -= 1U;
            gCsData_0293 = 0;
            Audio_Routine_059(0xC7);
        }
        if ((stick_x >= BH_CS_STICK_POS_THRESH) && (gCsData_0099 < 5U) &&
            (menu_grid[gCsData_0099 + 1U] != BH_CS_MENU_SLOT_EMPTY) && (*right_nav_locked == 0)) {
            gCsData_0099 += 1U;
            gCsData_0293 = 0;
            Audio_Routine_059(0xC7);
        }
        stick_y = gBhState_0387;
        if ((stick_y >= BH_CS_STICK_POS_THRESH) && (gCsData_0099 >= 2U) &&
            (menu_grid[gCsData_0099 - 3U] != BH_CS_MENU_SLOT_EMPTY)) {
            gCsData_0099 -= 3U;
            gCsData_0293 = 0;
            Audio_Routine_059(0xC7);
        }
        if ((stick_y < BH_CS_STICK_NEG_THRESH) && (gCsData_0099 < 7U) &&
            (menu_grid[gCsData_0099 + 3U] != BH_CS_MENU_SLOT_EMPTY)) {
            gCsData_0099 += 3U;
            gCsData_0293 = 0;
            Audio_Routine_059(0xC7);
        }
    }

    fade_alpha = gCsData_0290;
    hovered_item = menu_grid[gCsData_0099];
    if (fade_alpha != BH_CS_MENU_FADE_OPAQUE) {
        gCsData_0101 = 0xFFFFFFFFU;
        Comms_Routine_039(Cs_TextArg(" "));
        fade_alpha = (s16)(gCsData_0290 - BH_CS_MENU_FADE_STEP);
        gCsData_0290 = fade_alpha;
    } else {
        if ((s32)gCsData_0101 != (s32)hovered_item) {
            void *label_tbl_raw;
            const u32 *label_ptrs;

            gCsData_0101 = (u32)hovered_item;
            switch ((s16)gBhConst_0029) {
            case BH_CS_LANG_GERMAN:
                label_tbl_raw = &gCsData_0098;
                break;
            case BH_CS_LANG_FRENCH:
                label_tbl_raw = &gCsData_0097;
                break;
            case BH_CS_LANG_ENGLISH:
            default:
                label_tbl_raw = &gCsData_0096;
                break;
            }
            label_ptrs = label_tbl_raw;
            Comms_Routine_039(Cs_AddrToPtr(label_ptrs[hovered_item]));
            fade_alpha = gCsData_0290;
        }
        gCsData_0302 = -1;
    }

    if (gCsData_0302 != -1) {
        gCsData_0099 = (u32)gCsData_0302;
    }

    if (fade_alpha < BH_CS_MENU_FADE_OPAQUE) {
        Cs_EmitGfx(BH_CS_GFX_SP_OM_L_CYCLE, 3U);
    } else {
        Cs_EmitGfx(BH_CS_GFX_SP_OM_L_CYCLE, 0U);
    }

    for (slot_idx = BH_CS_MENU_GRID_COUNT - 1; slot_idx >= 0; slot_idx--) {
        u8 item_id = menu_grid[slot_idx];

        if (item_id != BH_CS_MENU_SLOT_EMPTY) {
            s16 icon_x = (s16)((((slot_idx % 3) << 5) + (gBhState_0308 / 2)) - 0x2C);
            s32 icon_y = ((slot_idx / 3) * 0x1E) + 0x38;
            s32 tex_idx = (s32)icon_map[item_id];
            u32 rect_hi;
            u32 rect_lo;

            if (slot_idx == (s32)gCsData_0099) {
                Cs_EmitGfx(BH_CS_GFX_DP_SETPRIM_MENU, ((u32)gCsData_0290 & 0xFFU) | 0x00C8FF00U);
                if (gCsData_0099 != (u32)gCsData_0292) {
                    Audio_Routine_042((s32)*menu_move_sfx);
                    gCsData_0292 = (u16)gCsData_0099;
                }
            } else {
                Cs_EmitGfx(BH_CS_GFX_DP_SETPRIM_MENU, ((u32)gCsData_0290 & 0xFFU) | 0x00647F00U);
            }

            Cs_EmitGfx(
                BH_CS_GFX_DP_SETTIMG_CI4_TEX,
                Cs_PtrToAddr(&icon_bank[tex_idx * BH_CS_ICON_TEX_BYTES]) & BH_CS_K0_PHYS_MASK
            );
            Cs_EmitGfx(BH_CS_GFX_DP_SETTILE_LOAD4, 0x07000000U);
            Cs_EmitGfx(BH_CS_GFX_DP_LOADSYNC, 0U);
            Cs_EmitGfx(BH_CS_GFX_DP_LOADBLOCK, 0x0711F2ABU);
            Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
            Cs_EmitGfx(BH_CS_GFX_DP_SETTILE_DRAW4, 0U);
            Cs_EmitGfx(BH_CS_GFX_DP_SETTILESIZE, 0x0005C05CU);

            rect_hi = BH_CS_GFX_DP_TEXRECT |
                      (((u32)((icon_x + 0x18) * 4) & 0xFFFU) << 12) |
                      ((u32)((icon_y + 0x18) * 4) & 0xFFFU);
            rect_lo = (((u32)(icon_x * 4) & 0xFFFU) << 12) | ((u32)(icon_y * 4) & 0xFFFU);
            Cs_EmitGfx(rect_hi, rect_lo);
            Cs_EmitGfx(BH_CS_GFX_SP_RDPHALF_1, 0U);
            Cs_EmitGfx(BH_CS_GFX_SP_RDPHALF_2, 0x04000400U);
        }
    }

    if ((Core_Routine_031(0, BH_CS_MENU_BTN_CONFIRM) != 0) &&
        (gCsData_0290 == BH_CS_MENU_FADE_OPAQUE) &&
        (gCsData_0288 == 0)) {
        u8 selected_item = menu_grid[gCsData_0099];

        gCsData_0287 = 1;
        if (gCsData_0289 == 0) {
            Audio_Routine_059(BH_CS_SFX_MENU_CONFIRM);
        }
        Comms_Routine_039(Cs_TextArg(" "));

        switch (selected_item) {
        case BH_CS_MENU_ITEM_06:
            gCsData_0116 |= BH_CS_FLAG_MENU_06;
            return;

        case BH_CS_MENU_ITEM_0E:
            if (gCsData_0289 == 0) {
                gCsData_0289 = 1;
                return;
            }
            gCsData_0116 |= BH_CS_FLAG_MENU_0E;
            Render_Routine_048(0, 1);
            break;

        case BH_CS_MENU_ITEM_03:
            gCsData_0120 = 1;
            gCsData_0116 |= BH_CS_FLAG_MENU_03;
            return;

        case BH_CS_MENU_ITEM_0D:
            gCsData_0120 = 1;
            gCsData_0116 |= BH_CS_FLAG_MENU_0D;
            return;

        default:
            if (((player->type_id != 0) || (gCsData_0099 != 3U)) &&
                (selected_item != BH_CS_MENU_SLOT_EMPTY) &&
                (selected_item != BH_CS_MENU_ITEM_08)) {
                gBhState_0394 = (s32)selected_item;
            }
            gCsData_0116 &= ~BH_CS_FLAG_PAUSED;
            gCsData_0290 -= 1;
            gCsData_0302 = (s32)gCsData_0099;
            break;
        }
    }

    if (gCsData_0290 < BH_CS_MENU_FADE_VISIBLE_MIN) {
        gCsData_0099 = BH_CS_MENU_DEFAULT_SLOT;
    }
    Cs_EmitGfx(BH_CS_GFX_SP_OM_L_CYCLE, 0U);
}

void Cs_Task_234(void) {
    void *player_raw = Cs_AddrToPtr(gBhState_0019);
    const BhCsIntroPlayerState *player = player_raw;
    void *counter_raw = &gCsData_0106;
    u16 *frame_counter = counter_raw;
    void *flag_raw = &gCsData_0107;
    s16 *reset_flag = flag_raw;

    *frame_counter += 1U;
    Comms_Routine_035();

    if (Core_Routine_031(0, BH_CS_BTN_START) == 0) {
        gCsData_0287 = 0;
        gCsData_0288 = 0;
    }

    if (Comms_Routine_018() == 1) {
        Cs_Task_224();
    } else {
        if (player->type_id == 0) {
            if (gBhState_0068 == BH_CS_GAME_STATE_INDOOR) {
                Cs_Task_228();
            } else {
                Cs_Task_229();
            }
        } else if (gBhState_0068 == BH_CS_GAME_STATE_INDOOR) {
            Cs_Task_224();
        } else {
            Cs_Task_225();
        }
        *reset_flag = 0;
    }

    osWritebackDCacheAll();
    Cs_EmitGfx(BH_CS_GFX_SP_CLEAR_GEOM, 0x00023001U);
    Cs_EmitGfx(BH_CS_GFX_SP_SET_GEOM_LOD, 0x0000FFFFU);
    Cs_EmitGfx(BH_CS_GFX_SP_MTX_PROJ, Cs_PtrToAddr(&gCsData_0291) & BH_CS_K0_PHYS_MASK);
    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_SP_OTHERMODE_L, 0x00504240U);

    Cs_Task_232();
    if (gCsData_0290 >= BH_CS_MENU_FADE_VISIBLE_MIN) {
        Cs_Task_233();
    } else {
        gCsData_0289 = 0;
    }

    if ((Core_Routine_031(0, BH_CS_BTN_START) != 0) &&
        (gCsData_0287 == 0) &&
        (gCsData_0116 == BH_CS_FLAG_ACTIVE) &&
        (gCsData_0290 != BH_CS_MENU_FADE_OPAQUE)) {
        gCsData_0290 = BH_CS_MENU_FADE_OPAQUE;
        gCsData_0289 = 0;
        gCsData_0288 = 1;
        gCsData_0116 |= BH_CS_FLAG_PAUSED;
        Audio_Routine_059(BH_CS_SFX_MENU_CONFIRM);
    }

    Comms_Routine_043();
    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_SP_TEXTURE, 0x80008000U);
    Cs_EmitGfx(BH_CS_GFX_DP_SETCOMBINE_DEF, 0xFFFE793CU);
    Cs_EmitGfx(BH_CS_GFX_SP_OM_H_FILTER, 0U);
}

void Cs_Task_235(s32 text_id) {
    Cs_ShowLocalizedText(text_id);
}

void Cs_Task_236(s32 prompt_idx) {
    Cs_ShowLocalizedText((gBhState_0004 * BH_CS_ERA_TEXT_STRIDE) + prompt_idx + BH_CS_ERA_TEXT_BASE);
}

s32 Cs_Task_237(void) {
    if (gCsData_0296 == 0) {
        return 1;
    }
    return 0;
}
