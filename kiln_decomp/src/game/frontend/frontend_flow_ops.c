/* Frontend UI window rendering, 3D weapon/artifact previews, background tile blitting, and title/intro sequence loops. */
#include "game_api.h"
#include "frontend/frontend_flow_ops.h"

STATIC_ASSERT(sizeof(FrontendFlowOpsBhFeWindow) == 0x2A, "BhFeWindow must be 0x2A bytes");
STATIC_ASSERT(offsetof(FrontendFlowOpsBhFeWindow, label_id) == 0x08, "BhFeWindow.label_id must be at 0x08");
STATIC_ASSERT(offsetof(FrontendFlowOpsBhFeWindow, focus_state) == 0x1C, "BhFeWindow.focus_state must be at 0x1C");
STATIC_ASSERT(offsetof(FrontendFlowOpsBhFeWindow, highlight_timer) == 0x28, "BhFeWindow.highlight_timer must be at 0x28");
STATIC_ASSERT(sizeof(FrontendFlowOpsBhFeEraItemRow) == 0x68, "BhFeEraItemRow must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhFeEraNameTable) == 0x18, "BhFeEraNameTable must be 0x18 bytes");

/* Default ambient Light entry used by Fe_Task_024 for 3D inventory previews. */
static const u8 sFeAmbientLight[8] = {
    0x1BU, 0x1BU, 0x1BU, 0x00U, 0x1BU, 0x1BU, 0x1BU, 0x00U
};

/* Per-era weapon string table byte offsets (0 = unmapped slot) for slots 0..12. */
static const u8 sFeEraWeaponByteOffsets[BH_FE_ERA_PLAYABLE_COUNT][BH_FE_WEAPON_SLOT_COUNT] = {
    /* Era 1 (Greece): slots 1, 6, 7, 8, 10 */
    { 0x00U, 0x7AU, 0x00U, 0x00U, 0x00U, 0x00U, 0x7CU, 0x7EU, 0x80U, 0x00U, 0x82U, 0x00U, 0x00U },
    /* Era 2 (Java): slots 1, 3, 4, 5, 6, 7 */
    { 0x00U, 0x88U, 0x00U, 0x8AU, 0x8CU, 0x8EU, 0x90U, 0x92U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U },
    /* Era 3 (America): slots 1, 2, 4, 5, 6, 7, 8 */
    { 0x00U, 0x94U, 0x96U, 0x00U, 0x98U, 0x9AU, 0x9CU, 0x9EU, 0xA0U, 0x00U, 0x00U, 0x00U, 0x00U },
    /* Era 4 (Siberia): slots 3, 4, 5, 6 */
    { 0x00U, 0x00U, 0x00U, 0xA2U, 0xA4U, 0xA6U, 0xA8U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U }
};

/* Converts a 32-bit guest/segment address to a generic pointer without pointer casts. */
static void *Fe_ResolveAddr(u32 addr) {
    BhFeValConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic pointer into a 32-bit address word without pointer casts. */
static u32 Fe_ExtractAddr(const void *ptr) {
    BhFeValConv conv = { 0 };

    conv.cu8_ptr = ptr;
    return (u32)conv.addr;
}

/* Converts a KSEG0 pointer into a masked 29-bit physical RDRAM address. */
static u32 Fe_PhysAddr(const void *ptr) {
    return Fe_ExtractAddr(ptr) & BH_FE_PHYS_ADDR_MASK;
}

/* Unpacks an s16 value passed inside a pointer parameter (MIPS $a0 ABI artifact). */
static s16 Fe_UnpackCoordPtr(s16 *ptr) {
    BhFeValConv conv = { 0 };

    conv.s16_ptr = ptr;
    return (s16)conv.sval;
}

/* Packs an s16 coordinate into s16 * to match the declared Fe_Task_025 prototype. */
static s16 *Fe_PackCoordPtr(s16 val) {
    BhFeValConv conv = { 0 };

    conv.sval = (intptr_t)val;
    return conv.s16_ptr;
}

/* Unpacks an f32 scale passed in a pointer parameter (MIPS O32 $a3 float-bits ABI). */
static f32 Fe_UnpackFloatPtr(s16 *ptr) {
    BhFeValConv conv = { 0 };

    conv.s16_ptr = ptr;
    return conv.f32_val;
}

/* Packs an f32 scale into s16 * to match the declared Fe_Task_027 prototype. */
static s16 *Fe_PackFloatPtr(f32 val) {
    BhFeValConv conv = { 0 };

    conv.f32_val = val;
    return conv.s16_ptr;
}

/* Appends one 64-bit RSP/RDP command pair to gBhState_0023 and returns its slot pointer. */
static s32 *Fe_EmitGfxCmd(u32 word0, u32 word1) {
    BhFeValConv conv = { 0 };
    FrontendFlowOpsBhFeGfxCmd *cmd;

    conv.addr = (uintptr_t)gBhState_0023;
    cmd = conv.ptr;
    gBhState_0023 += (u32)sizeof(FrontendFlowOpsBhFeGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
    return conv.s32_ptr;
}

/* Invokes BhWorld_TestBitmaskPair with its two-argument ABI. */
static u8 Fe_TestWeaponBit(s32 group_idx, s32 bit_idx) {
    BhFeFnBridge bridge;

    bridge.raw_bitmask_fn = BhWorld_TestBitmaskPair;
    return (u8)bridge.bitmask_test_fn(group_idx, bit_idx);
}

/* Clamps an integer color channel into [0, 255]. */
static u8 Fe_ClampColorByte(s32 val) {
    if (val < 0) {
        return 0U;
    }
    if (val >= 0x100) {
        return 0xFFU;
    }
    return (u8)val;
}

/* Builds a packed 32-bit RGBA color word from four byte-ranged channels. */
static u32 Fe_PackRgba(s32 r, s32 g, s32 b, s32 a) {
    return ((u32)Fe_ClampColorByte(r) << 24) |
           ((u32)Fe_ClampColorByte(g) << 16) |
           ((u32)Fe_ClampColorByte(b) << 8) |
           (u32)Fe_ClampColorByte(a);
}

/* Decays a window's highlight countdown by 5 ticks, clamping at zero. */
static void Fe_DecayHighlightTimer(FrontendFlowOpsBhFeWindow *win) {
    if (win->highlight_timer > 0) {
        s16 next = (s16)(win->highlight_timer - BH_FE_HIGHLIGHT_DECAY);

        win->highlight_timer = (next > 0) ? next : 0;
    }
}

/* Emits a 3D weapon or artifact model transform + DL call for preview rendering. */
static void Fe_DrawPreviewModel(
    u32 dl_addr,
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s16 rot_x,
    s16 rot_y,
    s16 rot_z,
    s16 fixed_scale,
    u32 combine_lo
) {
    Vec3s pos;
    Vec3s rot;
    Vec3s scl;

    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETCOMBINE_WHITE_HI, combine_lo);
    Fe_EmitGfxCmd(BH_FE_GFX_SP_TEXTURE, 0x80008000U);

    Render_Routine_003(NULL, NULL, &gBhConst_0186, Fe_ResolveAddr((u32)gBhState_0024));
    Fe_EmitGfxCmd(BH_FE_GFX_MTX_MV_MUL, (u32)gBhState_0024 & BH_FE_PHYS_ADDR_MASK);
    gBhState_0024 += BH_FE_MTX_SIZE_BYTES;

    pos.x = pos_x;
    pos.y = pos_y;
    pos.z = pos_z;
    rot.x = rot_x;
    rot.y = rot_y;
    rot.z = rot_z;
    scl.x = fixed_scale;
    scl.y = fixed_scale;
    scl.z = fixed_scale;
    Render_Routine_003(&pos.x, &rot, &scl.x, Fe_ResolveAddr((u32)gBhState_0024));
    Fe_EmitGfxCmd(BH_FE_GFX_MTX_MODEL_MUL, (u32)gBhState_0024 & BH_FE_PHYS_ADDR_MASK);
    gBhState_0024 += BH_FE_MTX_SIZE_BYTES;

    Fe_EmitGfxCmd(BH_FE_GFX_DL, dl_addr & BH_FE_PHYS_ADDR_MASK);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
}

/* Selects the localized string block and offset table for the active language. */
static void Fe_SelectLocalizedTables(void) {
    switch ((BhFeLangId)gBhConst_0029) {
    case BH_FE_LANG_FRENCH:
        gFeData_0170 = Fe_ExtractAddr(&gFeData_0005);
        gFeData_0171 = Fe_ExtractAddr(&gFeData_0006);
        break;
    case BH_FE_LANG_GERMAN:
        gFeData_0170 = Fe_ExtractAddr(&gFeData_0007);
        gFeData_0171 = Fe_ExtractAddr(&gFeData_0008);
        break;
    case BH_FE_LANG_ENGLISH:
    default:
        gFeData_0170 = Fe_ExtractAddr(&gFeData_0003);
        gFeData_0171 = Fe_ExtractAddr(&gFeData_0004);
        break;
    }
}

/* Returns a pointer to the localized string at table index idx in the active language block. */
static const char *Fe_GetLocString(u32 table_idx) {
    void *table_raw = Fe_ResolveAddr(gFeData_0171);
    const BhFeLocStringTable *table = table_raw;
    void *base_raw = Fe_ResolveAddr(gFeData_0170);
    const char *str_base = base_raw;

    return str_base + table->offsets[table_idx];
}

/* Returns the per-language era name string address for the given era index. */
static const char *Fe_GetEraNamePtr(u8 era_idx) {
    void *tbl_raw;
    const BhFeEraNameTable *tbl;

    switch ((BhFeLangId)gBhConst_0029) {
    case BH_FE_LANG_FRENCH:
        tbl_raw = &gBhConst_0192;
        break;
    case BH_FE_LANG_GERMAN:
        tbl_raw = &gBhConst_0193;
        break;
    case BH_FE_LANG_ENGLISH:
    default:
        tbl_raw = &gBhConst_0191;
        break;
    }
    tbl = tbl_raw;
    return Fe_ResolveAddr(tbl->names[era_idx]);
}

/* Draws one save-file summary row (profile name, era label, and right-aligned score). */
static void Fe_DrawSaveSlotSummary(
    const void *profile_name,
    u8 era_idx,
    s32 score,
    s16 base_x,
    s16 text_offset_x
) {
    BhFeFnBridge text_fn;
    const char *era_name = Fe_GetEraNamePtr(era_idx);
    s32 gap_spaces = ((BhFeLangId)gBhConst_0029 == BH_FE_LANG_GERMAN) ? 8 : 10;

    text_fn.raw_render_fn = Render_Routine_057;
    text_fn.fmt_text_fn("%@%s%@%s", -1, -1, profile_name, gap_spaces, -1, era_name);
    text_fn.fmt_text_fn(
        "%@%X%d",
        0x14,
        -1,
        (s32)base_x + (s32)text_offset_x + (s32)Fe_Task_021(score) + 0x2C,
        score
    );
}

/* Draws the active window's background panel and updates the text RGB color channels. */
static void Fe_DrawWindowPanel(
    FrontendFlowOpsBhFeWindow *win,
    s16 x,
    s16 y,
    s16 w,
    s16 h,
    u8 *out_r,
    u8 *out_g,
    u8 *out_b
) {
    void *pulse_angle_raw = &gFeData_0021;
    s16 *pulse_angle = pulse_angle_raw;
    void *pulse_alpha_raw = &gFeData_0038;
    u8 *pulse_alpha = pulse_alpha_raw;
    s16 x1 = (s16)(x + w);
    s16 y1 = (s16)(y + h);

    switch ((BhFeFocusState)win->focus_state) {
    case BH_FE_FOCUS_ACTIVE: {
        u8 base_alpha;
        s16 pulse_level;
        u8 tr;
        u8 tg;
        u8 tb;

        if (win->highlight_timer == BH_FE_HIGHLIGHT_NONE) {
            *pulse_alpha = 0U;
        } else if (win->highlight_timer != BH_FE_SELECT_FLASH_CAP) {
            win->highlight_timer = BH_FE_SELECT_FLASH_CAP;
            *pulse_alpha = BH_FE_SELECT_ALPHA_INIT;
        }

        if ((s32)*pulse_alpha > 0) {
            pulse_level = (s16)((s32)*pulse_alpha + 0x23);
            base_alpha = (u8)((*pulse_alpha - BH_FE_SELECT_ALPHA_STEP) & 0xFFU);
            *pulse_angle = BH_FE_SELECT_PULSE_BASE_ANGLE;
        } else {
            s16 sin_val = sins((u16)*pulse_angle);

            base_alpha = *pulse_alpha;
            pulse_level = (s16)((s32)(((f64)(f32)sin_val / BH_FE_TRIG_HALF_SCALE) * BH_FE_SELECT_PULSE_AMP) +
                                (s32)base_alpha);
        }

        tr = (pulse_level < 0) ? 0U : (u8)(pulse_level & 0xFF);
        tg = Fe_ClampColorByte((s32)pulse_level + 0xFF);
        tb = Fe_ClampColorByte((s32)pulse_level + 0x7F);

        Fe_EmitGfxCmd(
            BH_FE_GFX_SETPRIMCOLOR,
            Fe_PackRgba((s32)base_alpha, (s32)base_alpha + 0xE6, (s32)base_alpha + 0xE6, (s32)pulse_level + 0xAA)
        );
        *pulse_alpha = base_alpha;
        *out_r = tr;
        *out_g = tg;
        *out_b = tb;
        Render_Routine_050(x, y, x1, y1, 2U);
        break;
    }

    case BH_FE_FOCUS_LOCKED:
        *out_r = 0U;
        *out_g = 0x50U;
        *out_b = 0x28U;
        Render_Routine_050(x, y, x1, y1, 1U);
        break;

    case BH_FE_FOCUS_FADE: {
        s32 timer_val;
        u8 tr;
        u8 tg;
        u8 tb;

        Fe_DecayHighlightTimer(win);
        timer_val = (s32)win->highlight_timer;
        tr = Fe_ClampColorByte(timer_val + 0x7F);
        tg = Fe_ClampColorByte(timer_val + 0xC8);
        tb = Fe_ClampColorByte(timer_val + 0xDC);

        Fe_EmitGfxCmd(
            BH_FE_GFX_SETPRIMCOLOR,
            Fe_PackRgba(timer_val + 0x8C, timer_val + 0x96, timer_val + 0xF0, timer_val + 0xAA)
        );
        *out_r = tr;
        *out_g = tg;
        *out_b = tb;
        Render_Routine_050(x, y, x1, y1, 0U);
        break;
    }

    case BH_FE_FOCUS_NORMAL:
    default:
        *out_r = 0x26U;
        *out_g = 0x94U;
        *out_b = 0x46U;
        if (win->highlight_timer > 0) {
            Fe_DecayHighlightTimer(win);
            Fe_EmitGfxCmd(BH_FE_GFX_SETPRIMCOLOR, ((u32)win->highlight_timer & 0xFFU) | 0xE6E600U);
            Render_Routine_050(x, y, x1, y1, 2U);
        } else {
            Render_Routine_050(x, y, x1, y1, 1U);
        }
        break;
    }
}

/* Draws elapsed mission time, completion percentage, era name, and total score. */
static void Fe_DrawMissionStats(s16 base_x, s16 text_offset_x) {
    static const char *const kTimeFormats[8] = {
        "%@%s %d:%d:%d",
        "%@%s %d:%d:0%d",
        "%@%s %d:0%d:%d",
        "%@%s %d:0%d:0%d",
        "%@%s 0%d:%d:%d",
        "%@%s 0%d:%d:0%d",
        "%@%s 0%d:0%d:%d",
        "%@%s 0%d:0%d:0%d"
    };
    BhFeFnBridge text_fn;
    u32 total_secs = Fe_Task_002();
    u32 total_mins = total_secs / 60U;
    u32 hours = total_mins / 60U;
    u32 mins = total_mins % 60U;
    u32 secs = total_secs % 60U;
    s32 fmt_idx;
    s32 pct_val;
    s32 total_score;
    u8 time_row_y = ((BhFeLangId)gBhConst_0029 == BH_FE_LANG_FRENCH) ? 0x0FU : 0x10U;
    s32 pct_row_y = ((BhFeLangId)gBhConst_0029 == BH_FE_LANG_FRENCH) ? -2 : -1;
    s32 era_gap = ((BhFeLangId)gBhConst_0029 == BH_FE_LANG_GERMAN) ? 8 : 10;

    text_fn.raw_render_fn = Render_Routine_057;
    if (hours >= BH_FE_MAX_DISPLAY_HOURS) {
        hours = 99U;
        mins = 59U;
        secs = 59U;
    }

    fmt_idx = ((hours < 10U) ? 4 : 0) | ((mins < 10U) ? 2 : 0) | ((secs < 10U) ? 1 : 0);
    text_fn.fmt_text_fn(kTimeFormats[fmt_idx], (s32)time_row_y, 0, Fe_GetLocString(0x52U / 2U), (s32)hours, mins, secs);

    pct_val = ((s32)gBhState_0180 * BH_FE_MAX_PERCENT) / (s32)gBhConst_0184;
    if (pct_val > BH_FE_MAX_PERCENT) {
        pct_val = BH_FE_MAX_PERCENT;
    }
    text_fn.fmt_text_fn("%@%s %d%%", pct_row_y, 0, Fe_GetLocString(0x54U / 2U), pct_val);
    text_fn.fmt_text_fn("%@%s%@%s", -1, -1, &gBhState_0162, era_gap, -1, Fe_GetEraNamePtr((u8)gBhState_0004));

    total_score = Fe_Task_001();
    text_fn.fmt_text_fn(
        "%@%X%d",
        0x14,
        -1,
        (s32)base_x + (s32)text_offset_x + (s32)Fe_Task_021(total_score) + 0x2C,
        total_score
    );
}

/* Draws the per-era alien/artifact counter breakdown when viewing the artifact slot. */
static void Fe_DrawEraAlienBreakdown(void) {
    BhFeFnBridge text_fn;
    void *tbl_raw;
    const BhFeEraNameTable *tbl;
    u32 mask = (u32)(s32)gBhState_0167;
    u32 count_0 = (mask & 1U) + ((mask >> 1) & 1U) + ((mask >> 2) & 1U);
    u32 count_1 = ((mask >> 3) & 1U) + ((mask >> 4) & 1U) + ((mask >> 5) & 1U);
    u32 count_2 = ((mask >> 6) & 1U) + ((mask >> 7) & 1U) + ((mask >> 8) & 1U);
    u32 count_3 = ((mask >> 9) & 1U) + ((mask >> 10) & 1U) + ((mask >> 11) & 1U);

    switch ((BhFeLangId)gBhConst_0029) {
    case BH_FE_LANG_FRENCH:
        tbl_raw = &gBhConst_0192;
        break;
    case BH_FE_LANG_GERMAN:
        tbl_raw = &gBhConst_0193;
        break;
    case BH_FE_LANG_ENGLISH:
    default:
        tbl_raw = &gBhConst_0191;
        break;
    }
    tbl = tbl_raw;

    text_fn.raw_render_fn = Render_Routine_057;
    text_fn.fmt_text_fn("%C%a", 0, 0, NULL, 0xFF);
    if ((BhFeLangId)gBhConst_0029 == BH_FE_LANG_GERMAN) {
        text_fn.fmt_text_fn("%@%X%YGriechen.: %d:3", -1, -1, 0x5A, 0x17C, count_0);
    } else {
        text_fn.fmt_text_fn("%@%X%Y%s: %d:3", -1, -1, 0x5A, 0x17C, Fe_ResolveAddr(tbl->names[1]), count_0);
    }
    text_fn.fmt_text_fn("%@%X%Y%s: %d:3", -1, -1, 0x5A, 0x1C2, Fe_ResolveAddr(tbl->names[2]), count_1);
    text_fn.fmt_text_fn("%@%X%Y%s: %d:3", -1, -1, 0x5A, 0x208, Fe_ResolveAddr(tbl->names[3]), count_2);
    text_fn.fmt_text_fn("%@%X%Y%s: %d:3", -1, -1, 0x5A, 0x24E, Fe_ResolveAddr(tbl->names[4]), count_3);
    text_fn.fmt_text_fn("%@", -1, -1);
}

/* Draws the currently selected gadget's name string into the active text box. */
static void Fe_DrawSelectedGadgetName(void) {
    BhFeFnBridge text_fn;
    void *slots_raw = &gBhState_0172;
    const u8 *gadget_slots = slots_raw;
    void *lang_arr_raw;
    const u32 *lang_arr;
    const char *name_str = NULL;
    u8 gadget_id = gadget_slots[gFeData_0195];

    if (gadget_id == BH_FE_GADGET_NONE) {
        return;
    }

    switch ((BhFeGadgetId)gadget_id) {
    case BH_FE_GADGET_1:
        lang_arr_raw = &gFeData_0023;
        lang_arr = lang_arr_raw;
        name_str = Fe_ResolveAddr(lang_arr[gBhConst_0029]);
        break;
    case BH_FE_GADGET_2:
    case BH_FE_GADGET_3:
    case BH_FE_GADGET_4:
    case BH_FE_GADGET_5:
    case BH_FE_GADGET_6:
    case BH_FE_GADGET_7:
    case BH_FE_GADGET_8:
    case BH_FE_GADGET_9:
        name_str = Fe_GetLocString(BH_FE_LOC_IDX_GADGET_2 + ((u32)gadget_id - (u32)BH_FE_GADGET_2));
        break;
    case BH_FE_GADGET_ERA_KEY:
        if ((gBhState_0004 >= 1) && (gBhState_0004 <= BH_FE_ERA_PLAYABLE_COUNT)) {
            name_str = Fe_GetLocString(BH_FE_LOC_IDX_GADGET_10_BASE + (u32)(gBhState_0004 - 1));
        }
        break;
    case BH_FE_GADGET_11:
        lang_arr_raw = &gFeData_0024;
        lang_arr = lang_arr_raw;
        name_str = Fe_ResolveAddr(lang_arr[gBhConst_0029]);
        break;
    case BH_FE_GADGET_12:
        lang_arr_raw = &gFeData_0025;
        lang_arr = lang_arr_raw;
        name_str = Fe_ResolveAddr(lang_arr[gBhConst_0029]);
        break;
    default:
        lang_arr_raw = &gFeData_0022;
        lang_arr = lang_arr_raw;
        name_str = Fe_ResolveAddr(lang_arr[gadget_id]);
        break;
    }

    text_fn.raw_render_fn = Render_Routine_057;
    text_fn.fmt_text_fn("%X", 0);
    text_fn.fmt_text_fn("%@%s", 0x80, -1, name_str);
}

/* Draws the currently selected weapon's name string into the active text box. */
static void Fe_DrawSelectedWeaponName(void) {
    BhFeFnBridge text_fn;
    const char *name_str = NULL;

    if (gFeData_0194 == BH_FE_WEAPON_SLOT_NONE) {
        name_str = Fe_GetLocString(BH_FE_LOC_IDX_WEAPON_NONE);
    } else if ((gFeData_0194 == BH_FE_WEAPON_SLOT_MULTI_A) &&
               (gBhState_0004 >= 1) && (gBhState_0004 <= BH_FE_ERA_PLAYABLE_COUNT)) {
        name_str = Fe_GetLocString(BH_FE_LOC_IDX_WEAPON_MULTI_A);
    } else if ((gFeData_0194 == BH_FE_WEAPON_SLOT_MULTI_B) &&
               (gBhState_0004 >= 1) && (gBhState_0004 <= BH_FE_ERA_PLAYABLE_COUNT)) {
        name_str = Fe_GetLocString(BH_FE_LOC_IDX_WEAPON_MULTI_B);
    } else if ((gBhState_0004 >= 1) && (gBhState_0004 <= BH_FE_ERA_PLAYABLE_COUNT) &&
               (gFeData_0194 >= 0) && (gFeData_0194 < BH_FE_WEAPON_SLOT_COUNT)) {
        u8 byte_off = sFeEraWeaponByteOffsets[gBhState_0004 - 1][gFeData_0194];

        if (byte_off != 0U) {
            name_str = Fe_GetLocString((u32)byte_off / 2U);
        }
    }

    text_fn.raw_render_fn = Render_Routine_057;
    text_fn.fmt_text_fn("%X", 0);
    text_fn.fmt_text_fn("%@%s", 0x80, -1, name_str);
}

/* Emits text and sub-widget rendering commands for an open window's label_id. */
static void Fe_DrawWindowContent(const FrontendFlowOpsBhFeWindow *win, s16 x, f32 scale_x, f32 scale_y) {
    BhFeFnBridge text_fn;
    s16 label_id = win->label_id;

    text_fn.raw_render_fn = Render_Routine_057;

    if ((label_id >= (s16)BH_FE_LABEL_CHAR_A) && (label_id <= (s16)BH_FE_LABEL_CHAR_Z)) {
        text_fn.fmt_text_fn("%@%c", -1, -1, (s32)label_id + 0x24);
        return;
    }

    switch ((BhFeWindowLabelId)label_id) {
    case BH_FE_LABEL_MENU_ITEM_0:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x00U / 2U));
        /* fallthrough */
    case BH_FE_LABEL_MENU_ITEM_1:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x02U / 2U));
        /* fallthrough */
    case BH_FE_LABEL_MENU_ITEM_2:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x04U / 2U));
        /* fallthrough */
    case BH_FE_LABEL_MENU_ITEM_3:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x06U / 2U));
        /* fallthrough */
    case BH_FE_LABEL_MENU_ITEM_4:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x08U / 2U));
        /* fallthrough */
    case BH_FE_LABEL_MENU_ITEM_5:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x0AU / 2U));
        break;
    case BH_FE_LABEL_SAVE_SLOT_0:
        Fe_DrawSaveSlotSummary(&gFeData_0184, gFeData_0178, gFeData_0181, x, win->text_offset_x);
        break;
    case BH_FE_LABEL_SAVE_SLOT_1:
        Fe_DrawSaveSlotSummary(&gFeData_0185, gFeData_0179, gFeData_0182, x, win->text_offset_x);
        break;
    case BH_FE_LABEL_SAVE_SLOT_2:
        Fe_DrawSaveSlotSummary(&gFeData_0186, gFeData_0180, gFeData_0183, x, win->text_offset_x);
        break;
    case BH_FE_LABEL_LOC_0C:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x0CU / 2U));
        break;
    case BH_FE_LABEL_LOC_0E:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x0EU / 2U));
        break;
    case BH_FE_LABEL_LOC_10:
    case BH_FE_LABEL_LOC_10_ALT:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x10U / 2U));
        break;
    case BH_FE_LABEL_LOC_12:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x12U / 2U));
        break;
    case BH_FE_LABEL_LOC_14:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x14U / 2U));
        break;
    case BH_FE_LABEL_LOC_16:
    case BH_FE_LABEL_LOC_16_ALT:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x16U / 2U));
        break;
    case BH_FE_LABEL_LOC_18:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x18U / 2U));
        break;
    case BH_FE_LABEL_CTRL_OPTION:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(BH_FE_LOC_IDX_CTRL_BASE + (((u32)gBhConst_0001 & 0x60U) >> 5)));
        break;
    case BH_FE_LABEL_AUDIO_OPTION:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(BH_FE_LOC_IDX_AUDIO_BASE + (((u32)gBhConst_0001 & 0x18U) >> 3)));
        break;
    case BH_FE_LABEL_TOGGLE_OPTION:
        text_fn.fmt_text_fn(
            "%@%s",
            -1,
            -1,
            Fe_GetLocString(((gBhConst_0001 & 4) != 0) ? BH_FE_LOC_IDX_TOGGLE_ON : BH_FE_LOC_IDX_TOGGLE_OFF)
        );
        break;
    case BH_FE_LABEL_MODE_OPTION:
        switch ((BhFeOptionFieldVal)(gBhConst_0001 & 3)) {
        case BH_FE_OPT_VAL_0:
            text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x2EU / 2U));
            break;
        case BH_FE_OPT_VAL_1:
            text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x30U / 2U));
            break;
        case BH_FE_OPT_VAL_3:
            text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x32U / 2U));
            break;
        case BH_FE_OPT_VAL_2:
        default:
            break;
        }
        break;
    case BH_FE_LABEL_LOC_34:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x34U / 2U));
        break;
    case BH_FE_LABEL_LOC_36:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x36U / 2U));
        break;
    case BH_FE_LABEL_LOC_38:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x38U / 2U));
        break;
    case BH_FE_LABEL_LOC_3A:
    case BH_FE_LABEL_LOC_3A_ALT:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x3AU / 2U));
        break;
    case BH_FE_LABEL_LOC_3C:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x3CU / 2U));
        break;
    case BH_FE_LABEL_LOC_3E:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x3EU / 2U));
        break;
    case BH_FE_LABEL_GLYPH_BAR:
        text_fn.fmt_text_fn("%@%c", -1, -1, 0x7C);
        break;
    case BH_FE_LABEL_GLYPH_BRACE:
        text_fn.fmt_text_fn("%@%c", -1, -1, 0x7B);
        break;
    case BH_FE_LABEL_PLAYER_NAME:
        text_fn.fmt_text_fn("%@%s", -1, -1, &gBhState_0162);
        break;
    case BH_FE_LABEL_LOC_40:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x40U / 2U));
        break;
    case BH_FE_LABEL_LOC_42:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x42U / 2U));
        break;
    case BH_FE_LABEL_LOC_44:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x44U / 2U));
        break;
    case BH_FE_LABEL_LOC_46:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x46U / 2U));
        break;
    case BH_FE_LABEL_LOC_48:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x48U / 2U));
        break;
    case BH_FE_LABEL_LOC_4A:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x4AU / 2U));
        break;
    case BH_FE_LABEL_GADGET_GRID:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x4CU / 2U));
        Fe_Task_022(0x4F, 0x7E, scale_x, scale_y);
        break;
    case BH_FE_LABEL_WEAPON_GRID:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x4EU / 2U));
        Fe_Task_028(0xB4, -0x3C, -0x190, scale_x);
        break;
    case BH_FE_LABEL_LOC_50:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x50U / 2U));
        break;
    case BH_FE_LABEL_MISSION_STATS:
        Fe_DrawMissionStats(x, win->text_offset_x);
        break;
    case BH_FE_LABEL_GADGET_GRID_ALT:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x4CU / 2U));
        Fe_Task_022(0x4F, 0x83, scale_x, scale_y);
        break;
    case BH_FE_LABEL_WEAPON_GRID_ALT:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x4EU / 2U));
        Fe_Task_028(0xB4, -0x3C, -0x190, scale_x);
        break;
    case BH_FE_LABEL_LOC_56:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x56U / 2U));
        break;
    case BH_FE_LABEL_LOC_58:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x58U / 2U));
        break;
    case BH_FE_LABEL_LOC_5A:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x5AU / 2U));
        break;
    case BH_FE_LABEL_LOC_5C:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x5CU / 2U));
        break;
    case BH_FE_LABEL_GADGET_PREVIEW:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x5EU / 2U));
        Fe_Task_023(0xD7, 0x78, scale_x, scale_y);
        break;
    case BH_FE_LABEL_WEAPON_PREVIEW:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0x60U / 2U));
        if (gFeData_0194 == BH_FE_WEAPON_SLOT_MULTI_B) {
            Fe_DrawEraAlienBreakdown();
        }
        Fe_Task_027(-0xC8, -0x32, -0x190, Fe_PackFloatPtr(scale_x));
        break;
    case BH_FE_LABEL_GADGET_NAME:
        Fe_DrawSelectedGadgetName();
        break;
    case BH_FE_LABEL_WEAPON_NAME:
        Fe_DrawSelectedWeaponName();
        break;
    case BH_FE_LABEL_LOC_BA:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0xBAU / 2U));
        break;
    case BH_FE_LABEL_BOSS_LEVIATHAN:
        text_fn.fmt_text_fn("%@Leviathan", -1, -1);
        break;
    case BH_FE_LABEL_BOSS_CERBERUS:
        text_fn.fmt_text_fn("%@Cerberus", -1, -1);
        break;
    case BH_FE_LABEL_BOSS_MOLOCH:
        text_fn.fmt_text_fn("%@Moloch", -1, -1);
        break;
    case BH_FE_LABEL_BOSS_BEELZEBUB:
        text_fn.fmt_text_fn("%@Beelzebub", -1, -1);
        break;
    case BH_FE_LABEL_BOSS_TOMEGATHERION:
        text_fn.fmt_text_fn("%@Tomegatherion", -1, -1);
        break;
    case BH_FE_LABEL_LANG_DEUTSCH:
        text_fn.fmt_text_fn("%@Deutsch", -1, -1);
        break;
    case BH_FE_LABEL_LANG_ENGLISH:
        text_fn.fmt_text_fn("%@English", -1, -1);
        break;
    case BH_FE_LABEL_LANG_DYNAMIC: {
        void *dyn_raw = &gFeData_0158;
        const char *dyn_fmt = dyn_raw;

        text_fn.fmt_text_fn(dyn_fmt, -1, -1);
        break;
    }
    case BH_FE_LABEL_LOC_C0:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0xC0U / 2U));
        break;
    case BH_FE_LABEL_LOC_BC:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0xBCU / 2U));
        break;
    case BH_FE_LABEL_LOC_BE:
        text_fn.fmt_text_fn("%@%s", -1, -1, Fe_GetLocString(0xBEU / 2U));
        break;
    default:
        break;
    }
}

/* Advances a window's open/close animation progress and closes it on underflow/instant-close. */
static void Fe_StepWindowAnimation(FrontendFlowOpsBhFeWindow *win) {
    s32 next_progress = (s32)win->anim_progress + (s32)win->anim_speed;

    if (next_progress >= BH_FE_ANIM_COMPLETE_LIMIT) {
        win->anim_speed = 0;
        win->anim_progress = (u16)BH_FE_ANIM_FULL_PROGRESS;
        if (win->state == BH_FE_WIN_STATE_CLOSE_ON_FULL) {
            (void)Fe_Task_010(win, 1);
        }
    } else if (next_progress <= 0) {
        win->anim_speed = 0;
        win->anim_progress = 0U;
        win->state = BH_FE_WIN_STATE_FREE;
    } else {
        win->anim_progress = (u16)next_progress;
    }
}

/* Runs one full-screen intro/kiss sequence loop until the transition effect finishes. */
static s32 Fe_RunIntroSequenceLoop(s32 seq_mode, s32 cur_result) {
    s32 result = cur_result;

    do {
        s32 skip_pressed;

        Fe_Task_055(1);
        Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_04, 0U);
        skip_pressed = Fe_Task_076(seq_mode);
        Fe_EmitGfxCmd(BH_FE_GFX_RDFULLSYNC, 0U);
        Fe_EmitGfxCmd(BH_FE_GFX_ENDDL, 0U);
        osSendMesg(&gBhState_0317, &gBhConst_0035, 1);
        if (skip_pressed != 0) {
            result = 2;
            Render_Routine_035(0U, 0U, 0U, 0x10);
        }
    } while (Render_Routine_036() == 0);

    return result;
}

/* Resets fade/wipe state before launching an intro/kiss display sequence. */
static void Fe_PrepareIntroSequence(void) {
    gBhState_0039 = 6U;
    gBhState_0139 = 0xFF;
    gBhState_0140 = 0x40;
    gBhState_0141 = 0;
    gBhState_0144 = 0U;
    gBhState_0143 = 0U;
    gBhState_0142 = 0U;
    gFeData_0193 = 0;
    gFeData_0177 = 1;
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_04, 0x20U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_06, 0x40U);
}

void Fe_Task_024(void) {
    BhFeFnBridge sdk_bridge;
    void *unlocked_raw = &gFeData_0172;
    u8 *weapons_unlocked = unlocked_raw;
    void *fb_raw = &gBhState_0269;
    const s32 *frame_buffers = fb_raw;
    u16 persp_norm;
    u32 persp_mtx_addr;
    u32 lookat_mtx_addr;
    s16 slot_idx;

    for (slot_idx = 0; slot_idx < BH_FE_WEAPON_UNLOCK_BITS; slot_idx++) {
        weapons_unlocked[slot_idx] = Fe_TestWeaponBit(slot_idx >> 31, slot_idx);
    }
    weapons_unlocked[BH_FE_WEAPON_SLOT_MULTI_A] = gBhState_0197;
    weapons_unlocked[BH_FE_WEAPON_SLOT_MULTI_B] = (u8)gBhState_0198;

    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_DL, Fe_PhysAddr(&gBhConst_0180));
    Render_Routine_027();
    Fe_EmitGfxCmd(BH_FE_GFX_DL, Fe_PhysAddr(&gBhConst_0181));
    Fe_EmitGfxCmd(
        BH_FE_GFX_SETTIMG_FRAMEBUF,
        (u32)frame_buffers[gBhConst_0050] & BH_FE_PHYS_ADDR_MASK
    );

    /* bh_sdk.h has guRotate/guPerspective swapped relative to the binary's libultra routines. */
    persp_mtx_addr = (u32)gBhState_0263 + 0x180U;
    sdk_bridge.sdk_rotate_fn = guRotate;
    sdk_bridge.persp_fn(Fe_ResolveAddr(persp_mtx_addr), &persp_norm, 45.0f, 1.3333334f, 5.0f, 1000.0f, 1.0f);
    Fe_EmitGfxCmd(BH_FE_GFX_SP_PERSPNORM, (u32)persp_norm);

    lookat_mtx_addr = (u32)gBhState_0263 + 0x200U;
    sdk_bridge.sdk_persp_fn = guPerspective;
    sdk_bridge.lookat_fn(Fe_ResolveAddr(lookat_mtx_addr), 0.0f, 0.0f, 100.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);

    Fe_EmitGfxCmd(BH_FE_GFX_MTX_PROJ_LOAD, persp_mtx_addr & BH_FE_PHYS_ADDR_MASK);
    Fe_EmitGfxCmd(BH_FE_GFX_MTX_MV_LOAD, lookat_mtx_addr & BH_FE_PHYS_ADDR_MASK);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_14, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_L_MODE, 0x00552078U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETCOMBINE_MODEL_HI, BH_FE_GFX_SETCOMBINE_MODEL_LO);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SP_MOVEWORD_NUML, BH_FE_GFX_NUMLIGHTS_1);
    Fe_EmitGfxCmd(BH_FE_GFX_MOVEMEM_LIGHT_0, Fe_ExtractAddr(&gFeData_0013));
    Fe_EmitGfxCmd(BH_FE_GFX_MOVEMEM_LIGHT_1, Fe_ExtractAddr(sFeAmbientLight));
    Fe_EmitGfxCmd(BH_FE_GFX_CLEAR_GEOM, 0xFFFFFFFFU);
    Fe_EmitGfxCmd(BH_FE_GFX_SET_GEOM, 0x00020205U);
}

void Fe_Task_025(s16 *base_x_ptr, s32 pos_y, s32 pos_z, f32 scale) {
    s16 base_x = Fe_UnpackCoordPtr(base_x_ptr);
    u16 step_x = 0U;
    u8 remaining = gBhState_0197;
    s16 idx;

    gFeData_0034 += 0x2D8U;
    if (remaining == 1U) {
        base_x = (s16)(base_x - 0x78);
        step_x = 0x50U;
    } else if (remaining == 2U) {
        base_x = (s16)(base_x - 0x55);
        step_x = 0x50U;
    } else if (remaining == 3U) {
        base_x = (s16)(base_x - 0x28);
        step_x = 0x50U;
    }

    for (idx = 0; idx < (s32)gBhState_0197; idx++) {
        u32 dl_addr = gFeData_0017;

        if (dl_addr != 0U) {
            s32 x_offset = (s32)step_x * (3 - (s32)remaining);
            s32 fixed_scale = (s32)(BH_FE_TEXT_SCALE_FIXED_MUL * (1.0f * (f32)((f64)scale * 1.5)));

            remaining -= 1U;
            Fe_DrawPreviewModel(
                dl_addr,
                (s16)(x_offset + (s32)base_x),
                (s16)pos_y,
                (s16)pos_z,
                (s16)gFeData_0034,
                0,
                0,
                (s16)fixed_scale,
                BH_FE_GFX_SETCOMBINE_LIT_LO
            );
        }
    }
}

void Fe_Task_026(s16 pos_x, s16 pos_y, s16 pos_z, f32 scale) {
    s32 fixed_scale = (s32)(BH_FE_TEXT_SCALE_FIXED_MUL * (f32)((f64)scale * 0.7));
    u16 lit_remaining = gBhState_0198;
    s32 yaw_offset = 0;
    s16 idx;

    for (idx = 0; idx < BH_FE_ARTIFACT_COUNT; idx++) {
        u32 dl_addr = gFeData_0016;
        u32 combine_lo = BH_FE_GFX_SETCOMBINE_DIM_LO;

        if ((lit_remaining != 0U) && (dl_addr != 0U)) {
            lit_remaining -= 1U;
            combine_lo = BH_FE_GFX_SETCOMBINE_LIT_LO;
        }
        Fe_DrawPreviewModel(
            dl_addr,
            pos_x,
            pos_y,
            pos_z,
            0,
            (s16)((s32)gFeData_0035 + yaw_offset),
            0x2000,
            (s16)fixed_scale,
            combine_lo
        );
        yaw_offset += 0x1555;
    }
    gFeData_0035 += 0xB6U;
}

void Fe_Task_027(s32 pos_x, s32 pos_y, s32 pos_z, s16 *scale_ptr) {
    f32 scale = Fe_UnpackFloatPtr(scale_ptr);

    Fe_Task_024();
    if (gFeData_0194 == BH_FE_WEAPON_SLOT_MULTI_A) {
        Fe_Task_025(Fe_PackCoordPtr(-0xE6), -0x32, -0x190, scale);
        return;
    }
    if (gFeData_0194 == BH_FE_WEAPON_SLOT_MULTI_B) {
        Fe_Task_026(-0xB4, -0x32, -0x190, scale);
        return;
    }

    if (gFeData_0194 != BH_FE_WEAPON_SLOT_NONE) {
        void *era_raw = &gFeData_0018;
        const FrontendFlowOpsBhFeEraItemRow *era_rows = era_raw;
        const FrontendFlowOpsBhFeEraItemEntry *item = &era_rows[gBhState_0004 - 1].entries[gFeData_0194];
        void *unlocked_raw = &gFeData_0172;
        const u8 *weapons_unlocked = unlocked_raw;

        if ((weapons_unlocked[gFeData_0194] != 0U) && (item->item_ref != 0)) {
            s32 fixed_scale = (s32)(BH_FE_TEXT_SCALE_FIXED_MUL * (item->scale_04 * 2.0f * scale));

            gFeData_0036 += 0x16CU;
            Fe_DrawPreviewModel(
                (u32)item->item_ref,
                (s16)pos_x,
                (s16)pos_y,
                (s16)pos_z,
                (s16)gFeData_0036,
                0,
                0,
                (s16)fixed_scale,
                BH_FE_GFX_SETCOMBINE_LIT_LO
            );
        }
    }
}

s32 *Fe_Task_028(s32 pos_x, s32 pos_y, s32 pos_z, f32 scale) {
    void *era_raw = &gFeData_0018;
    const FrontendFlowOpsBhFeEraItemRow *era_rows = era_raw;
    const FrontendFlowOpsBhFeEraItemEntry *era_entries = era_rows[gBhState_0004 - 1].entries;
    void *unlocked_raw = &gFeData_0172;
    const u8 *weapons_unlocked = unlocked_raw;
    s32 *last_mtx_cmd = NULL;
    s32 grid_idx = 0;
    s16 slot_idx;

    Fe_Task_024();
    gFeData_0037 += 0x2D8U;

    for (slot_idx = 0; slot_idx < BH_FE_WEAPON_SLOT_COUNT; slot_idx++) {
        s32 dl_addr = era_entries[slot_idx].item_ref;

        if ((weapons_unlocked[slot_idx] != 0U) && (dl_addr != 0)) {
            u16 grid_x = (u16)(((grid_idx % BH_FE_GRID_COLS) * BH_FE_GRID_STEP_X) - BH_FE_GRID_STEP_X);
            u16 grid_y = (u16)(((grid_idx / BH_FE_GRID_COLS) * BH_FE_GRID_STEP_Y) + BH_FE_GRID_BASE_Y);
            s32 fixed_scale = (s32)(BH_FE_TEXT_SCALE_FIXED_MUL * (era_entries[slot_idx].scale_04 * scale));
            Vec3s pos;
            Vec3s rot;
            Vec3s scl;

            grid_idx += 1;
            Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
            Fe_EmitGfxCmd(BH_FE_GFX_SETCOMBINE_WHITE_HI, BH_FE_GFX_SETCOMBINE_LIT_LO);
            Fe_EmitGfxCmd(BH_FE_GFX_SP_TEXTURE, 0x80008000U);

            Render_Routine_003(NULL, NULL, &gBhConst_0186, Fe_ResolveAddr((u32)gBhState_0024));
            Fe_EmitGfxCmd(BH_FE_GFX_MTX_MV_MUL, (u32)gBhState_0024 & BH_FE_PHYS_ADDR_MASK);
            gBhState_0024 += BH_FE_MTX_SIZE_BYTES;

            pos.x = (s16)(s32)((f32)pos_x + ((f32)grid_x * scale));
            pos.y = (s16)(s32)((f32)pos_y + ((f32)grid_y * scale));
            pos.z = (s16)pos_z;
            rot.x = (s16)gFeData_0037;
            rot.y = 0;
            rot.z = 0;
            scl.x = (s16)fixed_scale;
            scl.y = (s16)fixed_scale;
            scl.z = (s16)fixed_scale;
            Render_Routine_003(&pos.x, &rot, &scl.x, Fe_ResolveAddr((u32)gBhState_0024));

            last_mtx_cmd = Fe_EmitGfxCmd(BH_FE_GFX_MTX_MODEL_MUL, (u32)gBhState_0024 & BH_FE_PHYS_ADDR_MASK);
            gBhState_0024 += BH_FE_MTX_SIZE_BYTES;

            Fe_EmitGfxCmd(BH_FE_GFX_DL, (u32)dl_addr & BH_FE_PHYS_ADDR_MASK);
            Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
        }
    }

    return last_mtx_cmd;
}

void Fe_Task_029(void) {
    BhFeFnBridge text_fn;
    void *windows_raw = &gFeData_0187;
    FrontendFlowOpsBhFeWindow *win = windows_raw;
    void *pulse_angle_raw = &gFeData_0021;
    s16 *pulse_angle = pulse_angle_raw;
    s32 remaining;

    text_fn.raw_render_fn = Render_Routine_057;
    Core_Routine_037();
    *pulse_angle = (s16)(*pulse_angle + BH_FE_SELECT_PULSE_STEP);

    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_13, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SP_TEXTURE_ON, 0x80008000U);
    Fe_EmitGfxCmd(BH_FE_GFX_CLEAR_GEOM, 0x00020001U);

    remaining = BH_FE_WINDOW_LAST_IDX;
    do {
        if (win->state != BH_FE_WIN_STATE_FREE) {
            s16 x = (s16)Render_Routine_043(win->start_x, win->end_x, (s32)win->anim_progress, 0, 0);
            s16 y = (s16)Render_Routine_043(win->start_y, win->end_y, (s32)win->anim_progress, 0, 0);
            s16 h = (s16)Render_Routine_043(win->start_h, win->end_h, (s32)win->anim_progress, 0, 0);
            s16 w = (s16)Render_Routine_043(win->start_w, win->end_w, (s32)win->anim_progress, 0, 0);
            f32 scale_x = (win->end_w == 0) ? 0.0f : ((f32)w / (f32)win->end_w);
            f32 scale_y = (win->end_h == 0) ? 0.0f : ((f32)h / (f32)win->end_h);
            u8 text_r = 0x26U;
            u8 text_g = 0x94U;
            u8 text_b = 0x46U;

            Fe_DrawWindowPanel(win, x, y, w, h, &text_r, &text_g, &text_b);

            if (((s32)win->anim_progress >= BH_FE_ANIM_HALF_PROGRESS) ||
                ((win->end_w == win->start_w) && (win->end_h == win->start_h)) ||
                (win->window_id == BH_FE_WINDOW_ID_ALWAYS_TEXT)) {
                s16 text_scale_x;
                s16 text_scale_y;

                if ((win->window_id == BH_FE_WINDOW_ID_ALWAYS_TEXT) && (win->start_w != 0) && (win->end_w != 0)) {
                    text_scale_x = BH_FE_TEXT_SCALE_DEFAULT;
                } else {
                    text_scale_x = (s16)(s32)((f32)((s32)w << 10) / (f32)win->end_w);
                }
                text_scale_y = (s16)(s32)((f32)((s32)h << 10) / (f32)win->end_h);

                text_fn.fmt_text_fn("%C%a", (s32)text_r, (s32)text_g, (s32)text_b, 0xFF);
                text_fn.fmt_text_fn(
                    "%H%V%X%Y",
                    (s32)text_scale_x,
                    (s32)text_scale_y,
                    (s32)x + (s32)win->text_offset_x + (s32)gFeData_0039,
                    (s32)y + (s32)win->text_offset_y
                );
                Fe_SelectLocalizedTables();
                Fe_DrawWindowContent(win, x, scale_x, scale_y);
            }

            Fe_StepWindowAnimation(win);
        }
        win += 1;
        remaining -= 1;
    } while (remaining >= 0);

    text_fn.fmt_text_fn("%H%V%X%Y", BH_FE_TEXT_SCALE_DEFAULT, BH_FE_TEXT_SCALE_DEFAULT, 0, 0);
}

void Fe_Task_030(void) {
    BhFeFnBridge sdk_bridge;
    s32 row_y_end = BH_FE_BG_TILE_STEP;
    s32 row_y = 0;
    s32 row_stride_idx = 0;

    /* bh_sdk.h swaps guLookAt/guOrtho relative to the binary's guOrtho/guRotate routines. */
    sdk_bridge.sdk_lookat_fn = guLookAt;
    sdk_bridge.ortho_fn(Fe_ResolveAddr((u32)gBhState_0024), 0.0f, 160.0f, 120.0f, 0.0f, -10000.0f, 10000.0f, 1.0f);
    Fe_EmitGfxCmd(BH_FE_GFX_MTX_PROJ_LOAD, (u32)gBhState_0024 & BH_FE_PHYS_ADDR_MASK);
    gBhState_0024 += BH_FE_MTX_SIZE_BYTES;

    sdk_bridge.sdk_ortho_fn = guOrtho;
    sdk_bridge.rotate_fn(Fe_ResolveAddr((u32)gBhState_0024), 0.0f, 1.0f, 0.0f, 0.0f);
    Fe_EmitGfxCmd(BH_FE_GFX_MTX_MV_MUL, (u32)gBhState_0024 + BH_FE_KSEG0_HIGH_BIT);
    gBhState_0024 += BH_FE_MTX_SIZE_BYTES;

    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPLOADSYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_14, 0x00200000U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_13, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SP_TEXTURE_ON, 0x80008000U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETCOMBINE_WHITE_HI, BH_FE_GFX_SETCOMBINE_BG_LO);

    do {
        u32 tile_addr = Fe_ExtractAddr(&gFeData_0173) + ((u32)row_stride_idx << 11);
        u32 y_hi = (u32)((row_y_end * 4) - 1) & 0xFFFU;
        u32 y_lo = (u32)(row_y * 4) & 0xFFFU;
        s32 col_x;

        for (col_x = 0; col_x != BH_FE_SCREEN_W; col_x += BH_FE_BG_TILE_STEP) {
            u32 x_hi = (u32)(((col_x + BH_FE_BG_TILE_STEP) * 4) - 1) & 0xFFFU;
            u32 x_lo = (u32)(col_x * 4) & 0xFFFU;

            Fe_EmitGfxCmd(BH_FE_GFX_SETTIMG_RGBA16_320, tile_addr);
            tile_addr += BH_FE_BG_TILE_BYTES;
            Fe_EmitGfxCmd(BH_FE_GFX_RDPTILESYNC, 0U);
            Fe_EmitGfxCmd(BH_FE_GFX_SETTILE_RGBA16_LOAD, 0U);
            Fe_EmitGfxCmd(BH_FE_GFX_RDPLOADSYNC, 0U);
            Fe_EmitGfxCmd(BH_FE_GFX_LOADBLOCK, 0x003FF100U);
            Fe_EmitGfxCmd(BH_FE_GFX_RDPTILESYNC, 0U);
            Fe_EmitGfxCmd(BH_FE_GFX_SETTILE_RGBA16_DRAW, 0U);
            Fe_EmitGfxCmd(BH_FE_GFX_SETTILESIZE, 0x0007C07CU);
            Fe_EmitGfxCmd(BH_FE_GFX_TEXRECT | (x_hi << 12) | y_hi, (x_lo << 12) | y_lo);
            Fe_EmitGfxCmd(BH_FE_GFX_RDPHALF_1, 0U);
            Fe_EmitGfxCmd(BH_FE_GFX_RDPHALF_2, 0x10000400U);
        }

        row_y_end += BH_FE_BG_TILE_STEP;
        row_y += BH_FE_BG_TILE_STEP;
        row_stride_idx += BH_FE_BG_ROW_STRIDE_WORDS;
    } while (row_y_end != (BH_FE_SCREEN_H + (2 * BH_FE_BG_TILE_STEP)));

    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_14, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_13, 0x00080000U);
    Fe_EmitGfxCmd(BH_FE_GFX_SP_TEXTURE, 0x80008000U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETCOMBINE_WHITE_HI, BH_FE_GFX_SETCOMBINE_LIT_LO);
}

void Fe_Task_031(s16 alpha) {
    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_14, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_CLEAR_GEOM, 0x00010001U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_L_MODE, 0x00504240U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_0E, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETCOMBINE_WHITE_HI, BH_FE_GFX_SETCOMBINE_DIM_LO);
    Fe_EmitGfxCmd(BH_FE_GFX_SETPRIMCOLOR, (u32)alpha & 0xFFU);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_FILLRECT_FULLSCREEN, 0U);
}

void Fe_Task_032(void) {
    void *name_raw = &gFeData_0184;
    const u8 *name_bytes = name_raw;

    if ((name_bytes[0x0E] == 0x47U) &&
        (name_bytes[0x0F] == 0x52U) &&
        (name_bytes[0x13] == 0x4EU) &&
        (name_bytes[0x11] == 0x4DU) &&
        (name_bytes[0x12] == 0x4CU) &&
        (name_bytes[0x10] == 0x49U)) {
        BhFeFnBridge text_fn;

        text_fn.raw_render_fn = Render_Routine_057;
        text_fn.fmt_text_fn("%W", 0x14, 0x14, BH_FE_SCREEN_W, BH_FE_SCREEN_H);
        text_fn.fmt_text_fn("%@Made: %s on %s\n", 1, 0, "19:43:03", "Aug 27 1998");
        text_fn.fmt_text_fn("%@version B6.5 Midway", 1, 1);
    }
}

void Fe_Task_033(s32 freeze_anim) {
    BhFeFnBridge sdk_bridge;
    void *pos_raw = &gBhState_0020;
    Vec3s *pos = pos_raw;
    void *rot_raw = &gBhState_0021;
    Vec3s *rot = rot_raw;
    void *scale_raw = &gBhState_0022;
    Vec3s *scale = scale_raw;
    u16 persp_norm;
    u32 lookat_addr_a;
    u32 lookat_addr_b;

    Audio_Routine_024();
    if ((s16)gFeData_0020 != BH_FE_TITLE_READY_TIMER) {
        Fe_Task_055(3);
        return;
    }

    Fe_Task_055(2);

    /* bh_sdk.h swaps guRotate/guPerspective/guRotateRPY relative to binary libultra functions. */
    sdk_bridge.sdk_rotate_fn = guRotate;
    sdk_bridge.persp_fn(Fe_ResolveAddr((u32)gBhState_0024), &persp_norm, 73.0f, 1.25f, 150.0f, 1500.0f, 1.0f);
    Fe_EmitGfxCmd(BH_FE_GFX_SP_PERSPNORM, (u32)persp_norm);
    Fe_EmitGfxCmd(BH_FE_GFX_MTX_PROJ_LOAD, (u32)gBhState_0024 & BH_FE_PHYS_ADDR_MASK);
    gBhState_0024 += BH_FE_MTX_SIZE_BYTES;

    sdk_bridge.sdk_persp_fn = guPerspective;
    sdk_bridge.lookat_fn(Fe_ResolveAddr((u32)gBhState_0024), 0.0f, 300.0f, 370.0f, 0.0f, 0.0f, 0.0f, 0.2f, 1.0f, 0.0f);
    Fe_EmitGfxCmd(BH_FE_GFX_MTX_MV_LOAD, (u32)gBhState_0024 & BH_FE_PHYS_ADDR_MASK);
    gBhState_0024 += BH_FE_MTX_SIZE_BYTES;

    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_14, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_L_MODE, 0x00552078U);
    Fe_EmitGfxCmd(BH_FE_GFX_CLEAR_GEOM, 0xFFFFFFFFU);
    Fe_EmitGfxCmd(BH_FE_GFX_SET_GEOM, 0x00000205U);
    Fe_EmitGfxCmd(BH_FE_GFX_SP_CLIPRATIO_RNX, 4U);
    Fe_EmitGfxCmd(BH_FE_GFX_SP_CLIPRATIO_RNY, 4U);
    Fe_EmitGfxCmd(BH_FE_GFX_SP_CLIPRATIO_RPX, 0xFFFCU);
    Fe_EmitGfxCmd(BH_FE_GFX_SP_CLIPRATIO_RPY, 0xFFFCU);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_06, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_13, 0x00080000U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_0E, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_L_PIPE, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SP_TEXTURE, 0x80008000U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETCOMBINE_WHITE_HI, BH_FE_GFX_SETCOMBINE_LIT_LO);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);

    pos->x = 10;
    pos->y = 120;
    pos->z = 0;
    rot->x = (s16)((freeze_anim != 0) ? (((s32)gFeData_0040 * -0x1E) + 0x1E) : ((s32)gFeData_0040 * -0x1E));
    rot->y = 0;
    rot->z = 0;
    scale->x = 200;
    scale->y = 200;
    scale->z = 200;

    lookat_addr_a = Fe_ExtractAddr(&gFeData_0197) + (gBhConst_0050 * BH_FE_LOOKAT_STRIDE_BYTES);
    sdk_bridge.sdk_rotate_rpy_fn = guRotateRPY;
    sdk_bridge.lookat_reflect_fn(
        Fe_ResolveAddr((u32)gBhState_0024),
        Fe_ResolveAddr(lookat_addr_a),
        0.0f, 300.0f, 370.0f,
        (f32)pos->x, (f32)pos->y, (f32)pos->z,
        0.0f, 1.0f, 0.0f
    );
    Fe_EmitGfxCmd(BH_FE_GFX_MOVEMEM_LOOKATY, lookat_addr_a);
    Fe_EmitGfxCmd(BH_FE_GFX_MOVEMEM_LOOKATX, lookat_addr_a + 0x10U);
    Render_Routine_003(&pos->x, rot, &scale->x, Fe_ResolveAddr((u32)gBhState_0024));
    Fe_EmitGfxCmd(BH_FE_GFX_MTX_MV_MUL, (u32)gBhState_0024 & BH_FE_PHYS_ADDR_MASK);
    gBhState_0024 += BH_FE_MTX_SIZE_BYTES;
    Fe_EmitGfxCmd(BH_FE_GFX_DL, Fe_ExtractAddr(gRspSegment_0040));
    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETCOMBINE_WHITE_HI, BH_FE_GFX_SETCOMBINE_LIT_LO);

    rot->x = (s16)((freeze_anim != 0) ? (((s32)gFeData_0040 * 0x3F) - 0x3F) : ((s32)gFeData_0040 * 0x3F));
    rot->y = 0;
    rot->z = 0;
    lookat_addr_b = Fe_ExtractAddr(&gFeData_0198) + (gBhConst_0050 * BH_FE_LOOKAT_STRIDE_BYTES);
    sdk_bridge.lookat_reflect_fn(
        Fe_ResolveAddr((u32)gBhState_0024),
        Fe_ResolveAddr(lookat_addr_b),
        0.0f, 300.0f, 370.0f,
        (f32)pos->x, (f32)pos->y, (f32)pos->z,
        0.0f, 1.0f, 0.0f
    );
    Fe_EmitGfxCmd(BH_FE_GFX_MOVEMEM_LOOKATY, lookat_addr_b);
    Fe_EmitGfxCmd(BH_FE_GFX_MOVEMEM_LOOKATX, lookat_addr_b + 0x10U);
    Render_Routine_003(&pos->x, rot, &scale->x, Fe_ResolveAddr((u32)gBhState_0024));
    Fe_EmitGfxCmd(BH_FE_GFX_MTX_MV_MUL, (u32)gBhState_0024 & BH_FE_PHYS_ADDR_MASK);
    gBhState_0024 += BH_FE_MTX_SIZE_BYTES;
    Fe_EmitGfxCmd(BH_FE_GFX_DL, Fe_ExtractAddr(gRspSegment_0041));

    Fe_Task_032();
    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    if (freeze_anim == 0) {
        gFeData_0040 += 1U;
    }
}

s32 Fe_Task_034(void) {
    s32 countdown = 3;
    s32 ret_val;

    do {
        Fe_Task_033(0);
        Fe_Task_029();
        Render_Routine_059();
        BhDisplay_FinishFrameList();
        ret_val = countdown;
    } while (countdown-- != 0);

    return ret_val;
}

s32 Fe_Task_035(void) {
    BhFeFnBridge text_fn;
    s32 result;

    text_fn.raw_render_fn = Render_Routine_057;
    Fe_Task_057(Fe_Task_001(), 0);
    Fe_PrepareIntroSequence();
    text_fn.fmt_text_fn("%C%a", 0xE6, 0xE6, 0xE6, 0xFF);
    Fe_Task_075();
    osSyncPrintf("startup\n");
    Audio_Routine_035();

    result = Fe_RunIntroSequenceLoop(1, 1);

    Fe_Task_070();
    Fe_Task_072();
    Fe_PrepareIntroSequence();
    Fe_Task_075();
    osSyncPrintf("kiss sequence\n");

    result = Fe_RunIntroSequenceLoop(2, result);

    gBhState_0039 = 3U;
    BhDisplay_ClearDefaultTask();
    BhDisplay_ClearDefaultTask();
    Fe_Task_009();
    return result;
}
