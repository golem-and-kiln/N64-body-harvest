/* Lighting arc, fireball blast sprite, and 3D explosion debris particle helpers. */
#include "game_api.h"
#include "render/hud_and_lighting_helpers.h"

STATIC_ASSERT(sizeof(BhHudLgtGfxCmd) == 0x08, "BhHudLgtGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhHudLgtVtx) == 0x10, "BhHudLgtVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhHudLgtEffectSlot) == 0x0C, "BhHudLgtEffectSlot must be 12 bytes");
STATIC_ASSERT(sizeof(BhHudLgtUnitPayload) == 0x14, "BhHudLgtUnitPayload must be 20 bytes");
STATIC_ASSERT(sizeof(BhHudLgtUnit) == 0x1C, "BhHudLgtUnit must be 28 bytes");
STATIC_ASSERT(sizeof(BhHudLgtVec3f) == 0x0C, "BhHudLgtVec3f must be 12 bytes");
STATIC_ASSERT(sizeof(BhHudLgtRgbPreset) == 0x0C, "BhHudLgtRgbPreset must be 12 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *HudLgt_AddrToPtr(u32 addr) {
    BhHudLgtAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest address without casts. */
static u32 HudLgt_PtrToAddr(const void *ptr) {
    BhHudLgtAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base array of 0x0C-byte dynamic effect headers at gArenaWork_0364. */
static BhHudLgtEffectSlot *HudLgt_GetEffects(void) {
    void *raw = &gArenaWork_0364;

    return raw;
}

/* Returns the base array of 0x1C-byte shared effect units at gArenaWork_0024. */
static BhHudLgtUnit *HudLgt_GetUnits(void) {
    void *raw = &gArenaWork_0024;

    return raw;
}

/* Appends one 8-byte RSP/RDP command pair to the primary display list cursor at gBhState_0023. */
static void HudLgt_EmitMainGfx(u32 word0, u32 word1) {
    void *cmd_raw = HudLgt_AddrToPtr(gBhState_0023);
    BhHudLgtGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhHudLgtGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Appends one 8-byte RSP/RDP command pair to the secondary display list cursor at gBhState_0266. */
static void HudLgt_EmitAltGfx(u32 word0, u32 word1) {
    void *cmd_raw = HudLgt_AddrToPtr((u32)gBhState_0266);
    BhHudLgtGfxCmd *cmd = cmd_raw;

    gBhState_0266 += (s32)sizeof(BhHudLgtGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Appends one 16-byte F3DEX vertex to the vertex buffer cursor at gBhState_0040. */
static void HudLgt_EmitVtx(s16 x, s16 y, s16 z, u8 r, u8 g, u8 b, u8 a) {
    void *vtx_raw = HudLgt_AddrToPtr(gBhState_0040);
    BhHudLgtVtx *vtx = vtx_raw;

    gBhState_0040 += (u32)sizeof(BhHudLgtVtx);
    vtx->x = x;
    vtx->y = y;
    vtx->z = z;
    vtx->flag = 0;
    vtx->s = 0;
    vtx->t = 0;
    vtx->r = r;
    vtx->g = g;
    vtx->b = b;
    vtx->a = a;
}

/* Emits the two-tile IA8 texture load and draw setup used for fireball sprites. */
static void HudLgt_LoadDualIa8Tile(u32 addr, u32 load_cmd, u32 draw_cmd, u32 draw_w1, u32 size_w1) {
    HudLgt_EmitMainGfx(BH_HL_GFX_SETTIMG_IA8, addr);
    HudLgt_EmitMainGfx(load_cmd, 0x04080200U | (load_cmd == BH_HL_GFX_SETTILE_LOAD_B ? 0x01000000U : 0U));
    HudLgt_EmitMainGfx(BH_HL_GFX_LOADSYNC, 0U);
    HudLgt_EmitMainGfx(BH_HL_GFX_LOADBLOCK,
                       (load_cmd == BH_HL_GFX_SETTILE_LOAD_B) ? 0x050FF400U : 0x040FF400U);
    HudLgt_EmitMainGfx(BH_HL_GFX_PIPESYNC, 0U);
    HudLgt_EmitMainGfx(draw_cmd, draw_w1);
    HudLgt_EmitMainGfx(BH_HL_GFX_SETTILESIZE, size_w1);
}

/* Invokes BhWorld_TestBitmaskPair with its two-argument signature via a void-pointer bridge. */
static s32 HudLgt_TestBitmaskPair(s32 group_idx, s32 bit_idx) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhHudLgtBitmaskTestFn test_fn = fn_raw;

    return test_fn(group_idx, bit_idx);
}

/* Clamps a non-negative float light channel to an unsigned byte, matching N64 cvt.w.s. */
static u8 HudLgt_FloatChannelToU8(f32 value) {
    if (value < 0.0f) {
        return 0xFFU;
    }
    return (u8)(u32)value;
}

/* Advances all segments of an electric arc / lightning trail effect and frees spent segments. */
void HudAnd_013(s32 effect_id_raw) {
    u8 effect_id = (u8)(effect_id_raw & (s32)BH_HL_EFFECT_ID_MASK);
    BhHudLgtEffectSlot *effects = HudLgt_GetEffects();
    BhHudLgtEffectSlot *effect = &effects[effect_id];
    BhHudLgtUnit *units = HudLgt_GetUnits();
    BhHudLgtUnit *head_unit = &units[effect->head_unit];
    BhHudLgtArcPayload *head = &head_unit->payload.arc;
    s16 node_idx = head_unit->next_unit;

    if ((node_idx == BH_HL_UNIT_LIST_TAIL) || (node_idx == BH_HL_UNIT_LIST_EMPTY)) {
        PlayerControl_068(effect_id, BH_HL_POOL_DYNAMIC);
        PlayerControl_067(effect_id);
        return;
    }

    while ((node_idx != BH_HL_UNIT_LIST_TAIL) && (node_idx != BH_HL_UNIT_LIST_EMPTY)) {
        BhHudLgtUnit *node_unit = &units[node_idx];
        BhHudLgtArcPayload *node = &node_unit->payload.arc;

        if (head->age == BH_HL_ARC_MODE_CONVERGE) {
            s16 prev_x;
            s16 prev_y;
            s16 prev_z;

            if (head->alpha == 0U) {
                PlayerControl_068(effect_id, BH_HL_POOL_DYNAMIC);
                PlayerControl_067(effect_id);
                return;
            }

            prev_x = node->pos_x;
            prev_y = node->pos_y;
            prev_z = node->pos_z;

            node->vel_x = (s8)((head->pos_x - prev_x) / (s32)head->alpha);
            node->vel_y = (s8)((head->pos_y - prev_y) / (s32)head->alpha);
            node->vel_z = (s8)((head->pos_z - prev_z) / (s32)head->alpha);

            node->pos_x = (s16)(prev_x + node->vel_x);
            node->pos_y = (s16)(prev_y + node->vel_y);
            node->pos_z = (s16)(prev_z + node->vel_z);

            if ((s32)node->alpha < BH_HL_ARC_ALPHA_MAX_INC) {
                node->alpha = (u8)(node->alpha + BH_HL_ARC_ALPHA_INC);
            }

            node_idx = node_unit->next_unit;
        } else if (((s32)node->alpha < BH_HL_ARC_ALPHA_MIN) || ((s32)node->pos_y <= gArenaWork_0009)) {
            if ((s32)effect->unit_count < BH_HL_MIN_ARC_SEGMENTS) {
                PlayerControl_068(effect_id, BH_HL_POOL_DYNAMIC);
                PlayerControl_067(effect_id);
                return;
            } else {
                s16 next_idx = node_unit->next_unit;

                PlayerControl_076(node_idx, effect_id, BH_HL_POOL_DYNAMIC);
                node_idx = next_idx;
            }
        } else {
            s32 next_alpha;
            s16 ground_y;

            node->pos_x = (s16)(node->pos_x + node->vel_x);
            node->pos_z = (s16)(node->pos_z + node->vel_z);
            node->pos_y = (s16)(node->pos_y + node->vel_y);

            ground_y = (s16)(PlayerControl_012(node->pos_x, node->pos_z) >> 8);
            node->age = (u8)(node->age + 1U);

            if ((s32)node->age >= (s32)BH_HL_ARC_ALPHA_DECAY_TICK) {
                next_alpha = (s32)node->alpha - BH_HL_ARC_ALPHA_DECAY;
                node->alpha = (next_alpha < 0) ? 0U : (u8)next_alpha;
            }

            if (ground_y >= node->pos_y) {
                node->pos_y = (s16)(ground_y + BH_HL_ARC_GROUND_LIFT);
                node->vel_y = 0;
            }

            if (node->vel_y >= BH_HL_ARC_GRAVITY_FLOOR) {
                node->vel_y = (s8)(node->vel_y - 1);
            } else {
                node->vel_y = BH_HL_ARC_VEL_Y_MIN;
            }

            node_idx = node_unit->next_unit;
        }
    }

    if (head->age == BH_HL_ARC_MODE_CONVERGE) {
        head->alpha = (u8)(head->alpha - 1U);
        head->vel_x = (s8)((Core_Routine_037() % BH_HL_ARC_RGB_MOD) + BH_HL_ARC_RGB_BASE);
        head->vel_y = (s8)((Core_Routine_037() % BH_HL_ARC_RGB_MOD) + BH_HL_ARC_RGB_BASE);
        head->vel_z = (s8)((Core_Routine_037() % BH_HL_ARC_RGB_MOD) + BH_HL_ARC_RGB_BASE);
    }
}

/* Emits 3D line segments into the secondary display list for an electric arc effect. */
void HudAnd_014(u8 effect_id) {
    BhHudLgtEffectSlot *effects = HudLgt_GetEffects();
    BhHudLgtEffectSlot *effect = &effects[effect_id];
    BhHudLgtUnit *units = HudLgt_GetUnits();
    BhHudLgtUnit *head_unit = &units[effect->head_unit];
    BhHudLgtArcPayload *head = &head_unit->payload.arc;
    s16 node_idx = head_unit->next_unit;
    u8 color_r;
    u8 color_g;
    u8 color_b;

    if ((gArenaWork_0412 >= BH_HL_ARC_BUDGET_VTX_MAX) ||
        (gArenaWork_0411 == BH_HL_ARC_MODE_DISABLED) ||
        (gArenaWork_0351 >= BH_HL_ARC_BUDGET_SLOT_MAX)) {
        return;
    }

    color_r = (u8)head->vel_x;
    if ((color_r == 0U) && (head->vel_y == 0) && (head->vel_z == 0)) {
        color_r = (u8)((Core_Routine_037() % BH_HL_ARC_RGB_MOD) + BH_HL_ARC_RGB_BASE);
        color_g = (u8)((Core_Routine_037() % BH_HL_ARC_RGB_MOD) + BH_HL_ARC_RGB_BASE);
        color_b = (u8)((Core_Routine_037() % BH_HL_ARC_RGB_MOD) + BH_HL_ARC_RGB_BASE);
    } else {
        color_g = (u8)head->vel_y;
        color_b = (u8)head->vel_z;
    }

    while ((node_idx != BH_HL_UNIT_LIST_TAIL) && (node_idx != BH_HL_UNIT_LIST_EMPTY)) {
        BhHudLgtUnit *node_unit = &units[node_idx];
        BhHudLgtArcPayload *node = &node_unit->payload.arc;

        HudLgt_EmitVtx(node->pos_x, node->pos_y, node->pos_z, color_r, color_g, color_b, node->alpha);
        HudLgt_EmitVtx(
            (s16)(node->pos_x - node->vel_x),
            (s16)(node->pos_y - node->vel_y),
            (s16)(node->pos_z - node->vel_z),
            color_r,
            color_g,
            color_b,
            BH_HL_ARC_TAIL_ALPHA
        );

        HudLgt_EmitAltGfx(BH_HL_GFX_VTX_2, (gBhState_0040 - BH_HL_ARC_VTX_BATCH_BYTES) & BH_HL_K0_PHYS_MASK);
        HudLgt_EmitAltGfx(BH_HL_GFX_LINE3D, ((u32)node_unit->param_02 & BH_HL_BYTE_MASK) | BH_HL_GFX_LINE3D_FLAG);
        HudLgt_EmitAltGfx(BH_HL_GFX_PIPESYNC, 0U);

        node_idx = node_unit->next_unit;
    }

    gArenaWork_0412 = (s16)(gArenaWork_0412 + (effect->unit_count * 2));
    gArenaWork_0351 = (s16)(gArenaWork_0351 + effect->unit_count);
}

/* Allocates and initializes a 3-unit fireball blast sprite and light effect. */
s16 HudAnd_015(s16 pos_x, s16 pos_y, s16 pos_z, u16 scale, void *palette_ptr) {
    s16 first_idx = PlayerControl_074(BH_HL_PERM_FIREBALL_SLOT, BH_HL_POOL_PERMANENT);

    if (first_idx != BH_HL_EFFECT_ALLOC_FAIL) {
        BhHudLgtUnit *units = HudLgt_GetUnits();
        BhHudLgtUnit *unit0 = &units[first_idx];
        BhHudLgtUnit *unit1 = &units[unit0->next_unit];
        BhHudLgtUnit *unit2 = &units[unit1->next_unit];
        u8 default_palette[BH_HL_FIRE_PALETTE_BYTES];
        const u8 *palette;
        s32 idx;

        unit0->param_02 = (s16)scale;

        if (palette_ptr == NULL) {
            DestructiblesAnd_038(default_palette);
            palette = default_palette;
        } else {
            void *pal_raw = palette_ptr;

            palette = pal_raw;
        }

        for (idx = 0; idx < BH_HL_FIRE_PALETTE_HALF; idx++) {
            unit0->payload.fire_head.color_cur[idx] = palette[idx];
            unit1->payload.fire_color.color_tgt[idx] = palette[idx + BH_HL_FIRE_PALETTE_HALF];
        }

        unit0->payload.fire_head.pos_x = pos_x;
        unit0->payload.fire_head.pos_y = pos_y;
        unit0->payload.fire_head.pos_z = pos_z;
        unit0->payload.fire_head.age = 0U;

        unit1->payload.fire_color.frame_idx = (u8)(Core_Routine_037() % BH_HL_FIRE_FRAME_COUNT);
        unit1->payload.fire_color.data_07 = 0U;
        unit1->payload.fire_color.roll_byte = (u8)(Core_Routine_037() % BH_HL_FIRE_ANGLE_MOD);
        unit1->payload.fire_color.env_alpha = BH_HL_FIRE_ALPHA_INIT;
        unit1->payload.fire_color.prim_alpha = BH_HL_FIRE_ALPHA_INIT;

        if ((s32)scale < BH_HL_FIRE_TIER_1_LIMIT) {
            unit1->payload.fire_color.speed_tier = BH_HL_FIRE_SPEED_FAST;
        } else if ((s32)scale < BH_HL_FIRE_TIER_2_LIMIT) {
            unit1->payload.fire_color.speed_tier = BH_HL_FIRE_SPEED_MED;
        } else {
            unit1->payload.fire_color.speed_tier = BH_HL_FIRE_SPEED_SLOW;
        }

        unit2->payload.fire_size.radius_scale = 0U;

        unit2->payload.fire_size.tint_r =
            ((Core_Routine_037() % BH_HL_FIRE_RGB_CHANCE) == 1) ? (u8)(Core_Routine_037() % BH_HL_FIRE_RGB_MOD) : 0U;
        unit2->payload.fire_size.tint_g =
            ((Core_Routine_037() % BH_HL_FIRE_RGB_CHANCE) == 1) ? (u8)(Core_Routine_037() % BH_HL_FIRE_RGB_MOD) : 0U;
        unit2->payload.fire_size.tint_b =
            ((Core_Routine_037() % BH_HL_FIRE_RGB_CHANCE) == 1) ? (u8)(Core_Routine_037() % BH_HL_FIRE_RGB_MOD) : 0U;

        unit2->payload.fire_size.dtint_r =
            ((Core_Routine_037() % BH_HL_FIRE_DRGB_CHANCE) == 1) ? (s8)(Core_Routine_037() % BH_HL_FIRE_DRGB_MOD) : 0;
        unit2->payload.fire_size.dtint_g =
            ((Core_Routine_037() % BH_HL_FIRE_DRGB_CHANCE) == 1) ? (s8)(Core_Routine_037() % BH_HL_FIRE_DRGB_MOD) : 0;
        unit2->payload.fire_size.dtint_b =
            ((Core_Routine_037() % BH_HL_FIRE_DRGB_CHANCE) == 1) ? (s8)(Core_Routine_037() % BH_HL_FIRE_DRGB_MOD) : 0;
    }

    return first_idx;
}

/* Updates active fireball sprite animation, scale growth, and alpha/color fades. */
void HudAnd_016(s8 unused_mode) {
    BhHudLgtUnit *units = HudLgt_GetUnits();
    s16 unit_idx = gArenaWork_0372;

    (void)unused_mode;

    if ((unit_idx == BH_HL_UNIT_LIST_TAIL) || (unit_idx == BH_HL_UNIT_LIST_EMPTY)) {
        PlayerControl_068(BH_HL_PERM_FIREBALL_SLOT, BH_HL_POOL_PERMANENT);
        return;
    }

    while ((unit_idx != BH_HL_UNIT_LIST_TAIL) && (unit_idx != BH_HL_UNIT_LIST_EMPTY)) {
        BhHudLgtUnit *unit0 = &units[unit_idx];
        BhHudLgtUnit *unit1 = &units[unit0->next_unit];
        BhHudLgtUnit *unit2 = &units[unit1->next_unit];
        BhHudLgtFireHeadPayload *head = &unit0->payload.fire_head;
        BhHudLgtFireColorPayload *color = &unit1->payload.fire_color;
        BhHudLgtFireSizePayload *size_data = &unit2->payload.fire_size;

        if ((s32)head->age >= (BH_HL_FIRE_MAX_LIFE_NUM / (s32)color->speed_tier)) {
            s16 next_idx = unit2->next_unit;

            PlayerControl_077(unit_idx, BH_HL_PERM_FIREBALL_SLOT, BH_HL_POOL_PERMANENT);
            unit_idx = next_idx;
        } else {
            u8 age = head->age;
            u8 speed = color->speed_tier;

            if (age == 0U) {
                size_data->radius_scale =
                    (u16)((Core_Routine_037() % BH_HL_FIRE_PHASE_RAND11) + BH_HL_FIRE_PHASE_INIT_SCALE);
            } else if (age == 1U) {
                size_data->radius_scale = (u16)(size_data->radius_scale +
                                                (Core_Routine_037() % BH_HL_FIRE_PHASE_RAND11) +
                                                BH_HL_FIRE_PHASE_STEP1_ADD);
            } else if ((s32)age < (7 / (s32)speed)) {
                size_data->radius_scale = (u16)(size_data->radius_scale +
                                                (((Core_Routine_037() % BH_HL_FIRE_PHASE_RAND5) + 5) * speed));
            } else if ((s32)age < (0x0F / (s32)speed)) {
                size_data->radius_scale = (u16)(size_data->radius_scale +
                                                (((Core_Routine_037() % BH_HL_FIRE_PHASE_RAND4) + 4) * speed));
                color->prim_alpha = (u8)(color->prim_alpha -
                                         (((Core_Routine_037() % BH_HL_FIRE_PHASE_RAND7) + 7) * speed));
            } else if ((s32)age < (0x18 / (s32)speed)) {
                size_data->radius_scale = (u16)(size_data->radius_scale +
                                                (((Core_Routine_037() % BH_HL_FIRE_PHASE_RAND4) + 3) * speed));
                color->env_alpha = (u8)(color->env_alpha -
                                        (((Core_Routine_037() % BH_HL_FIRE_PHASE_RAND5) + 3) * speed));
                if ((speed * 0x0F) < (s32)color->prim_alpha) {
                    color->prim_alpha = (u8)(color->prim_alpha -
                                             (((Core_Routine_037() % BH_HL_FIRE_PHASE_RAND7) + 7) * speed));
                }
            } else if ((s32)age < (0x1C / (s32)speed)) {
                size_data->radius_scale = (u16)(size_data->radius_scale +
                                                (((Core_Routine_037() % BH_HL_FIRE_PHASE_RAND3) + 2) * speed));
                color->env_alpha = (u8)(color->env_alpha -
                                        (((Core_Routine_037() % BH_HL_FIRE_PHASE_RAND5) + 3) * speed));
                if ((speed * 0x19) < (s32)color->prim_alpha) {
                    color->prim_alpha = (u8)(color->prim_alpha -
                                             (((Core_Routine_037() % BH_HL_FIRE_PHASE_RAND14) + 0x0C) * speed));
                }
            } else {
                size_data->radius_scale = (u16)(size_data->radius_scale +
                                                (((Core_Routine_037() % BH_HL_FIRE_PHASE_RAND2) + 2) * speed));
                if ((speed * 0x19) < (s32)color->prim_alpha) {
                    color->prim_alpha = (u8)(color->prim_alpha -
                                             (((Core_Routine_037() % BH_HL_FIRE_PHASE_RAND14) + 0x0C) * speed));
                }
                if ((speed * 0x25) < (s32)color->env_alpha) {
                    color->env_alpha = (u8)(color->env_alpha -
                                            (((Core_Routine_037() % BH_HL_FIRE_PHASE_RAND15) + 0x16) * speed));
                }
            }

            if (age >= BH_HL_FIRE_COLOR_BLEND_START) {
                s32 remaining = ((BH_HL_FIRE_MAX_LIFE_NUM / (s32)speed) - (s32)age) & (s32)BH_HL_BYTE_MASK;
                s32 ch;

                for (ch = 0; ch < BH_HL_FIRE_PALETTE_HALF; ch++) {
                    head->color_cur[ch] = (u8)(head->color_cur[ch] -
                                               ((s32)(head->color_cur[ch] - color->color_tgt[ch]) / remaining));
                }
            }

            size_data->tint_r = (u8)(size_data->tint_r + size_data->dtint_r);
            size_data->tint_g = (u8)(size_data->tint_g + size_data->dtint_g);
            size_data->tint_b = (u8)(size_data->tint_b + size_data->dtint_b);

            color->frame_idx = (u8)(color->frame_idx + 1U);
            if (color->frame_idx == BH_HL_FIRE_FRAME_COUNT) {
                color->frame_idx = 0U;
            }

            head->age = (u8)(head->age + 1U);
            unit_idx = unit2->next_unit;
        }
    }
}

/* Renders all active fireball blast sprites and applies terrain illumination. */
void HudAnd_017(void) {
    BhHudLgtUnit *units = HudLgt_GetUnits();
    void *cam_dir_raw = &gArenaWork_0352;
    const BhHudLgtVec3f *cam_dir = cam_dir_raw;
    void *cam_pos_raw = &gArenaWork_0353;
    const BhHudLgtVec3f *cam_pos = cam_pos_raw;
    s16 unit_idx = gArenaWork_0372;

    HudLgt_EmitMainGfx(BH_HL_GFX_PIPESYNC, 0U);
    HudLgt_EmitMainGfx(BH_HL_GFX_SETOTHERMODE_H_14, 0x00100000U);
    HudLgt_EmitMainGfx(BH_HL_GFX_CLR_GEOMMODE, 0x00010000U);
    HudLgt_EmitMainGfx(BH_HL_GFX_PIPESYNC, 0U);
    HudLgt_EmitMainGfx(BH_HL_GFX_SET_GEOMMODE, 0x00000001U);
    HudLgt_EmitMainGfx(BH_HL_GFX_SP_TEXTURE_ON, BH_HL_GFX_SP_TEXTURE_SCALE);
    HudLgt_EmitMainGfx(BH_HL_GFX_SETOTHERMODE_H_0C, 0x00002000U);
    HudLgt_EmitMainGfx(BH_HL_GFX_SETOTHERMODE_H_06, 0U);
    HudLgt_EmitMainGfx(BH_HL_GFX_SETOTHERMODE_H_13, 0x00080000U);
    HudLgt_EmitMainGfx(BH_HL_GFX_SETOTHERMODE_L, 0x0C1849D8U);
    HudLgt_EmitMainGfx(BH_HL_GFX_SETOTHERMODE_H_0E, 0U);
    HudLgt_EmitMainGfx(BH_HL_GFX_SETOTHERMODE_H_10, 0U);
    HudLgt_EmitMainGfx(BH_HL_GFX_SETCOMBINE_FIRE_W0, BH_HL_GFX_SETCOMBINE_FIRE_W1);
    HudLgt_EmitMainGfx(BH_HL_GFX_PIPESYNC, 0U);

    while ((unit_idx != BH_HL_UNIT_LIST_EMPTY) && (unit_idx != BH_HL_UNIT_LIST_TAIL)) {
        BhHudLgtUnit *unit0 = &units[unit_idx];
        BhHudLgtUnit *unit1 = &units[unit0->next_unit];
        BhHudLgtUnit *unit2 = &units[unit1->next_unit];
        BhHudLgtFireHeadPayload *head = &unit0->payload.fire_head;
        BhHudLgtFireColorPayload *color = &unit1->payload.fire_color;
        BhHudLgtFireSizePayload *size_data = &unit2->payload.fire_size;
        s32 scaled_size = (s32)((f64)(f32)unit0->param_02 * ((f64)(f32)size_data->radius_scale * BH_HL_FIRE_RADIUS_DIV) * BH_HL_FIRE_SIZE_SCALE);
        s16 pos_vec[3];
        s16 rot_vec[3];
        s16 roll_vec[3];
        s16 scale_vec[3];

        scale_vec[0] = (s16)scaled_size;
        scale_vec[1] = (s16)scaled_size;
        scale_vec[2] = (s16)scaled_size;

        if (PlayerControl_021(
                head->pos_x,
                head->pos_z,
                (u16)(scaled_size & (s32)BH_HL_HALFWORD_MASK),
                (s16)(s32)(gBhConstFlt_0062 * BH_HL_FIRE_WORLD_SCALE),
                (s16)(s32)(gBhConstFlt_0064 * BH_HL_FIRE_WORLD_SCALE),
                BH_HL_FIRE_CAM_YAW_OFFSET - (s32)gBhState_0416
            ) != 0) {
            f32 dx;
            f32 dz;
            f32 horiz_dist;
            u32 tex_offset;
            s16 base_scale;

            scale_vec[2] = (s16)(s32)((f32)(((f64)(f32)size_data->tint_r / BH_HL_FIRE_COLOR_NORM) + 1.0) * (f32)scale_vec[2]);
            scale_vec[1] = (s16)(s32)((f32)(((f64)(f32)size_data->tint_g / BH_HL_FIRE_COLOR_NORM) + 1.0) * (f32)scale_vec[1]);
            scale_vec[0] = (s16)(s32)((f32)(((f64)(f32)size_data->tint_b / BH_HL_FIRE_COLOR_NORM) + 1.0) * (f32)scale_vec[0]);

            pos_vec[0] = head->pos_x;
            pos_vec[1] = head->pos_y;
            pos_vec[2] = head->pos_z;

            dx = (cam_pos->x * BH_HL_FIRE_WORLD_SCALE) - (f32)head->pos_x;
            dz = (cam_pos->z * BH_HL_FIRE_WORLD_SCALE) - (f32)head->pos_z;
            horiz_dist = sqrtf((dx * dx) + (dz * dz));

            roll_vec[0] = 0;
            roll_vec[1] = (s16)((u32)color->roll_byte << 8);
            roll_vec[2] = 0;

            rot_vec[0] = (s16)(Core_Routine_035(cam_dir->z, cam_dir->x) + 0x8000);
            rot_vec[1] = (s16)(-0x8000);
            rot_vec[2] = (s16)(BH_HL_FIRE_CAM_YAW_OFFSET -
                               Core_Routine_035((gBhConstFlt_0102 * BH_HL_FIRE_WORLD_SCALE) - (f32)head->pos_y, horiz_dist));

            if ((s32)head->age < 3) {
                HudLgt_EmitMainGfx(BH_HL_GFX_SETPRIMCOLOR, 0xFFFFFFFFU);
                HudLgt_EmitMainGfx(BH_HL_GFX_SETENVCOLOR, 0xFFFFFFFFU);
            } else {
                u32 prim_rgba = ((u32)head->color_cur[0] << 24) |
                                ((u32)head->color_cur[1] << 16) |
                                ((u32)head->color_cur[2] << 8) |
                                (u32)color->env_alpha;
                u32 env_rgba = ((u32)head->color_cur[3] << 24) |
                               ((u32)head->color_cur[4] << 16) |
                               ((u32)head->color_cur[5] << 8) |
                               (u32)color->prim_alpha;

                HudLgt_EmitMainGfx(BH_HL_GFX_SETPRIMCOLOR, prim_rgba);
                HudLgt_EmitMainGfx(BH_HL_GFX_SETENVCOLOR, env_rgba);
            }

            tex_offset = (u32)color->frame_idx << BH_HL_FIRE_TEX_FRAME_SHIFT;
            HudLgt_LoadDualIa8Tile(
                (tex_offset + HudLgt_PtrToAddr(gRspSegment_0123)) & BH_HL_K0_PHYS_MASK,
                BH_HL_GFX_SETTILE_LOAD_A,
                BH_HL_GFX_SETTILE_DRAW_A,
                0x00080200U,
                0x0007C07CU
            );
            HudLgt_LoadDualIa8Tile(
                (tex_offset + HudLgt_PtrToAddr(gRspSegment_0124)) & BH_HL_K0_PHYS_MASK,
                BH_HL_GFX_SETTILE_LOAD_B,
                BH_HL_GFX_SETTILE_DRAW_B,
                0x01080200U,
                0x0107C07CU
            );

            gBhState_0024 += BH_HL_FIRE_MTX_STRIDE;
            Render_Routine_003(pos_vec, rot_vec, scale_vec, HudLgt_AddrToPtr((u32)gBhState_0024));
            HudLgt_EmitMainGfx(BH_HL_GFX_MTX, (u32)gBhState_0024 & BH_HL_K0_PHYS_MASK);

            gBhState_0024 += BH_HL_FIRE_MTX_STRIDE * 2;
            Render_Routine_003(NULL, roll_vec, NULL, HudLgt_AddrToPtr((u32)gBhState_0024));
            HudLgt_EmitMainGfx(BH_HL_GFX_MTX, (u32)gBhState_0024 & BH_HL_K0_PHYS_MASK);

            gBhState_0024 += BH_HL_FIRE_MTX_STRIDE;
            HudLgt_EmitMainGfx(BH_HL_GFX_DL, HudLgt_PtrToAddr(gRspSegment_0125));
            HudLgt_EmitMainGfx(BH_HL_GFX_POPMTX, 0U);
            HudLgt_EmitMainGfx(BH_HL_GFX_POPMTX, 0U);

            base_scale = unit0->param_02;
            gArenaWork_0412 = (s16)(gArenaWork_0412 + BH_HL_FIRE_VTX_BUDGET_STEP);

            if (base_scale >= BH_HL_FIRE_LIGHT_MIN_SCALE) {
                s16 light_xz[2];
                u8 light_rgb[3];

                light_rgb[0] = BH_HL_FIRE_LIGHT_R;
                light_rgb[1] = BH_HL_FIRE_LIGHT_G;
                light_rgb[2] = BH_HL_FIRE_LIGHT_B;
                light_xz[0] = head->pos_x;
                light_xz[1] = head->pos_z;

                if (base_scale >= BH_HL_FIRE_LIGHT_ATTEN_MIN) {
                    f32 scale_factor = 1.0f;
                    f32 atten;
                    s16 light_radius;

                    if (base_scale < BH_HL_FIRE_LIGHT_MID_SCALE) {
                        light_radius = (s16)((head->age * 5) + BH_HL_FIRE_LIGHT_RAD_BASE);
                        scale_factor = (f32)base_scale / BH_HL_FIRE_LIGHT_SCALE_DIV;
                    } else {
                        light_radius = (s16)((head->age * 8) + (base_scale >> 1) + BH_HL_FIRE_LIGHT_RAD_BASE);
                    }

                    atten = ((f32)(BH_HL_FIRE_LIGHT_AGE_LIMIT - (s32)head->age) / BH_HL_FIRE_LIGHT_AGE_DIV) * scale_factor;
                    light_rgb[0] = HudLgt_FloatChannelToU8((f32)BH_HL_FIRE_LIGHT_R * atten);
                    light_rgb[1] = HudLgt_FloatChannelToU8((f32)BH_HL_FIRE_LIGHT_G * atten);
                    light_rgb[2] = HudLgt_FloatChannelToU8((f32)BH_HL_FIRE_LIGHT_B * atten);

                    TerrainCollision_112(
                        light_xz,
                        light_rgb,
                        light_radius,
                        (s16)((head->age * BH_HL_FIRE_LIGHT_PARAM_MUL) + BH_HL_FIRE_LIGHT_RAD_BASE)
                    );
                }
            }
        }

        unit_idx = unit2->next_unit;
    }
}

/* Spawns a 3-unit 3D debris chunk with randomized velocity, spin, and optional smoke trail. */
s16 HudAnd_018(
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s16 scale,
    s16 parent_id,
    u16 speed,
    void *model_dl,
    u8 mode
) {
    s16 first_idx;

    if ((s32)gArenaWork_0373 >= BH_HL_DEBRIS_MAX_ACTIVE) {
        return BH_HL_EFFECT_ALLOC_FAIL;
    }

    if (parent_id == BH_HL_EXPLOSION_NONE) {
        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
        osSyncPrintf("EFFECTS WARNING : Trapped call to create chunk for explosion which does not exist.\n");
        return BH_HL_EFFECT_ALLOC_FAIL;
    }

    first_idx = PlayerControl_074(BH_HL_PERM_DEBRIS_SLOT, BH_HL_POOL_PERMANENT);
    if (first_idx != BH_HL_EFFECT_ALLOC_FAIL) {
        BhHudLgtUnit *units = HudLgt_GetUnits();
        BhHudLgtUnit *unit0 = &units[first_idx];
        BhHudLgtUnit *unit1 = &units[unit0->next_unit];
        BhHudLgtUnit *unit2 = &units[unit1->next_unit];
        BhHudLgtDebrisHeadPayload *head = &unit0->payload.debris_head;
        BhHudLgtDebrisKinPayload *kin = &unit2->payload.debris_kin;
        BhHudLgtVec3f launch_dir;
        s32 y_rand;
        f32 launch_speed;
        s16 vel_y;

        unit0->param_02 = (s16)(scale * BH_HL_DEBRIS_SCALE_SHIFT);
        head->pos_x = pos_x;
        head->pos_y = pos_y;
        head->pos_z = pos_z;
        head->color_r = (s8)((Core_Routine_037() % BH_HL_DEBRIS_COLOR_MOD) + BH_HL_DEBRIS_COLOR_BASE);
        head->color_g = (s8)((Core_Routine_037() % BH_HL_DEBRIS_COLOR_MOD) + BH_HL_DEBRIS_COLOR_BASE);
        head->color_b = (s8)((Core_Routine_037() % BH_HL_DEBRIS_COLOR_MOD) + BH_HL_DEBRIS_COLOR_BASE);

        unit1->payload.debris_model.model_dl_addr = HudLgt_PtrToAddr(model_dl);

        speed = (u16)(((Core_Routine_037() % BH_HL_DEBRIS_SPEED_MOD) + ((s32)speed / BH_HL_DEBRIS_SPEED_DIV)) -
                      BH_HL_DEBRIS_SPEED_BIAS);

        launch_dir.x = (f32)((Core_Routine_037() % BH_HL_DEBRIS_DIR_XZ_MOD) - BH_HL_DEBRIS_DIR_XZ_BIAS);
        y_rand = (Core_Routine_037() % BH_HL_DEBRIS_DIR_Y_MOD) + BH_HL_DEBRIS_DIR_Y_BASE;
        if (y_rand >= 0) {
            launch_dir.y = (f32)((Core_Routine_037() % BH_HL_DEBRIS_DIR_Y_MOD) + BH_HL_DEBRIS_DIR_Y_BASE);
        } else {
            launch_dir.y = (f32)(-BH_HL_DEBRIS_DIR_Y_BASE - (Core_Routine_037() % BH_HL_DEBRIS_DIR_Y_MOD));
        }
        launch_dir.z = (f32)((Core_Routine_037() % BH_HL_DEBRIS_DIR_XZ_MOD) - BH_HL_DEBRIS_DIR_XZ_BIAS);

        if (model_dl == gRspSegment_0013) {
            launch_dir.z /= 2.0f;
            launch_dir.x /= 2.0f;
            launch_dir.y /= 2.0f;
        }

        PlayerControl_059(&launch_dir.x, &launch_dir.x);

        launch_speed = (f32)speed;
        kin->vel_x = (s8)(s32)(launch_speed * launch_dir.x);
        vel_y = (s16)(s32)(launch_speed * launch_dir.y);
        kin->vel_y = (vel_y >= 0) ? (s8)vel_y : (s8)(-vel_y);
        kin->vel_z = (s8)(s32)(launch_speed * launch_dir.z);

        kin->rot_x = (u8)(s8)(Core_Routine_037() % BH_HL_DEBRIS_ROT_MOD);
        kin->rot_y = (u8)(s8)(Core_Routine_037() % BH_HL_DEBRIS_ROT_MOD);
        kin->rot_z = (u8)(s8)(Core_Routine_037() % BH_HL_DEBRIS_ROT_MOD);

        kin->ang_vel_x = (s8)((Core_Routine_037() % BH_HL_DEBRIS_ANG_VEL_MOD) - BH_HL_DEBRIS_ANG_VEL_BIAS);
        kin->ang_vel_y = (s8)((Core_Routine_037() % BH_HL_DEBRIS_ANG_VEL_MOD) - BH_HL_DEBRIS_ANG_VEL_BIAS);
        kin->ang_vel_z = (s8)((Core_Routine_037() % BH_HL_DEBRIS_ANG_VEL_MOD) - BH_HL_DEBRIS_ANG_VEL_BIAS);

        if (mode == 0U) {
            head->flags = 0U;
        } else if (mode == 3U) {
            head->flags = BH_HL_DEBRIS_FLAG_SPLASH;
        } else {
            head->flags = BH_HL_DEBRIS_FLAG_SOLID;
        }

        if (((Core_Routine_037() % BH_HL_DEBRIS_TRAIL_CHANCE) < BH_HL_DEBRIS_TRAIL_CUTOFF) || (mode != 0U)) {
            head->flags = (u8)(head->flags | BH_HL_DEBRIS_FLAG_BOUNCE);
        }

        if (mode != 0U) {
            if (parent_id != BH_HL_EXPLOSION_SKIP_TRAIL) {
                s8 trail_id = HudAnd_025(pos_x, pos_y, pos_z, first_idx, parent_id);

                head->trail_id = (u8)trail_id;
                if (head->trail_id != BH_HL_DEBRIS_TRAIL_SKIP_0) {
                    head->flags = (u8)(head->flags | BH_HL_DEBRIS_FLAG_TRAIL);
                }
                head->trail_timer = 0U;
            }
        } else if ((Core_Routine_037() % BH_HL_DEBRIS_TRAIL_CHANCE) >= BH_HL_DEBRIS_TRAIL_ALT_MIN) {
            s8 trail_id = HudAnd_025(pos_x, pos_y, pos_z, first_idx, parent_id);

            head->trail_id = (u8)trail_id;
            if (head->trail_id != BH_HL_DEBRIS_TRAIL_SKIP_1) {
                head->flags = (u8)(head->flags | BH_HL_DEBRIS_FLAG_TRAIL);
            }
            head->trail_timer = 0U;
        }

        if (mode == 2U) {
            head->flags = (u8)(head->flags | BH_HL_DEBRIS_FLAG_LIT);
        }
    }

    return first_idx;
}

/* Spawns a burst of 12 preset debris chunks using randomized model entries from gGameData_0203. */
void HudAnd_019(void) {
    void *table_raw = &gGameData_0203;
    const u32 *model_table = table_raw;
    s32 i;

    for (i = 0; i < BH_HL_DEBRIS_DEMO_COUNT; i++) {
        s32 scale_rand = Core_Routine_037() & (s32)BH_HL_HALFWORD_MASK;
        s16 chunk_idx = HudAnd_018(
            BH_HL_DEBRIS_DEMO_X,
            BH_HL_DEBRIS_DEMO_Y,
            BH_HL_DEBRIS_DEMO_Z,
            (s16)((scale_rand % BH_HL_DEBRIS_DEMO_SCALE_MOD) + BH_HL_DEBRIS_DEMO_SCALE_BASE),
            BH_HL_DEBRIS_DEMO_PARENT,
            BH_HL_DEBRIS_DEMO_SPEED,
            HudLgt_AddrToPtr(model_table[Core_Routine_037() % BH_HL_DEBRIS_DEMO_TEX_COUNT]),
            2U
        );
        s32 vx_rand = Core_Routine_037() & (s32)BH_HL_HALFWORD_MASK;
        s32 vy_rand = Core_Routine_037() & (s32)BH_HL_HALFWORD_MASK;
        s32 vz_rand = Core_Routine_037();
        s32 avx_rand;
        s32 avy_rand;
        s32 avz_rand;

        HudAnd_021(
            (s8)((vx_rand % 30) - 15),
            (s8)((vy_rand % 20) - 5),
            (s8)((vz_rand % 30) - 15),
            chunk_idx
        );

        avx_rand = Core_Routine_037() & (s32)BH_HL_HALFWORD_MASK;
        avy_rand = Core_Routine_037() & (s32)BH_HL_HALFWORD_MASK;
        avz_rand = Core_Routine_037();

        HudAnd_022(
            (s8)((avx_rand % 20) - 10),
            (s8)((avy_rand % 20) - 10),
            (s8)((avz_rand % 20) - 10),
            chunk_idx
        );
    }
}

/* Sets the packed 8-bit Euler rotation angles on a debris chunk's kinematics unit. */
void HudAnd_020(s32 rot_x, s32 rot_y, s32 rot_z, s16 unit_idx) {
    if (unit_idx != BH_HL_EFFECT_ALLOC_FAIL) {
        BhHudLgtUnit *units = HudLgt_GetUnits();
        BhHudLgtUnit *unit0 = &units[unit_idx];
        BhHudLgtUnit *unit1 = &units[unit0->next_unit];
        BhHudLgtUnit *unit2 = &units[unit1->next_unit];
        BhHudLgtDebrisKinPayload *kin = &unit2->payload.debris_kin;

        kin->rot_x = (u8)(s8)(((rot_x & (s32)BH_HL_HALFWORD_MASK) >> 8));
        kin->rot_y = (u8)(s8)(((rot_y & (s32)BH_HL_HALFWORD_MASK) >> 8));
        kin->rot_z = (u8)(s8)(((rot_z & (s32)BH_HL_HALFWORD_MASK) >> 8));
    }
}

/* Sets the linear velocity components on a debris chunk's kinematics unit. */
void HudAnd_021(s8 vel_x, s8 vel_y, s8 vel_z, s16 unit_idx) {
    if (unit_idx != BH_HL_EFFECT_ALLOC_FAIL) {
        BhHudLgtUnit *units = HudLgt_GetUnits();
        BhHudLgtUnit *unit0 = &units[unit_idx];
        BhHudLgtUnit *unit1 = &units[unit0->next_unit];
        BhHudLgtUnit *unit2 = &units[unit1->next_unit];
        BhHudLgtDebrisKinPayload *kin = &unit2->payload.debris_kin;

        kin->vel_x = vel_x;
        kin->vel_y = vel_y;
        kin->vel_z = vel_z;
    }
}

/* Sets the angular velocity components on a debris chunk's kinematics unit. */
void HudAnd_022(s8 ang_vel_x, s8 ang_vel_y, s8 ang_vel_z, s16 unit_idx) {
    if (unit_idx != BH_HL_EFFECT_ALLOC_FAIL) {
        BhHudLgtUnit *units = HudLgt_GetUnits();
        BhHudLgtUnit *unit0 = &units[unit_idx];
        BhHudLgtUnit *unit1 = &units[unit0->next_unit];
        BhHudLgtUnit *unit2 = &units[unit1->next_unit];
        BhHudLgtDebrisKinPayload *kin = &unit2->payload.debris_kin;

        kin->ang_vel_x = ang_vel_x;
        kin->ang_vel_y = ang_vel_y;
        kin->ang_vel_z = ang_vel_z;
    }
}

/* Updates debris chunk kinematics, smoke trails, water splashes, and ground impacts. */
void HudAnd_023(void) {
    BhHudLgtUnit *units = HudLgt_GetUnits();
    void *preset_raw = &gGameData_0216;
    const BhHudLgtRgbPreset *preset_src = preset_raw;
    BhHudLgtRgbPreset rgb_preset;
    s16 unit_idx = gArenaWork_0374;

    rgb_preset.r = preset_src->r;
    rgb_preset.g = preset_src->g;
    rgb_preset.b = preset_src->b;

    if ((unit_idx == BH_HL_UNIT_LIST_TAIL) || (unit_idx == BH_HL_UNIT_LIST_EMPTY)) {
        PlayerControl_068(BH_HL_PERM_DEBRIS_SLOT, BH_HL_POOL_PERMANENT);
        return;
    }

    while ((unit_idx != BH_HL_UNIT_LIST_TAIL) && (unit_idx != BH_HL_UNIT_LIST_EMPTY)) {
        BhHudLgtUnit *unit0 = &units[unit_idx];
        BhHudLgtUnit *unit1 = &units[unit0->next_unit];
        BhHudLgtUnit *unit2 = &units[unit1->next_unit];
        BhHudLgtDebrisHeadPayload *head = &unit0->payload.debris_head;
        BhHudLgtDebrisKinPayload *kin = &unit2->payload.debris_kin;
        s16 ground_y;

        head->pos_x = (s16)(head->pos_x + kin->vel_x);
        head->pos_z = (s16)(head->pos_z + kin->vel_z);
        head->pos_y = (s16)(head->pos_y + kin->vel_y);

        WaveAnd_061(head->pos_x, head->pos_y, head->pos_z, BH_HL_DEBRIS_WAVE_ID, unit_idx);

        ground_y = (s16)(PlayerControl_012(head->pos_x, head->pos_z) >> 8);

        if (kin->vel_y >= BH_HL_DEBRIS_GRAV_FLOOR) {
            kin->vel_y = (s8)(kin->vel_y - 1);
        } else {
            kin->vel_y = BH_HL_DEBRIS_VEL_Y_MIN;
        }

        kin->rot_x = (u8)(kin->rot_x + kin->ang_vel_x);
        kin->rot_y = (u8)(kin->rot_y + kin->ang_vel_y);
        kin->rot_z = (u8)(kin->rot_z + kin->ang_vel_z);

        if (((head->flags & BH_HL_DEBRIS_FLAG_TRAIL) != 0U) && (head->trail_timer == 0U)) {
            HudAnd_026(head->pos_x, head->pos_y, head->pos_z, head->trail_id);
        }

        head->trail_timer = (u8)(head->trail_timer + 1U);
        if (head->trail_timer == BH_HL_DEBRIS_TRAIL_PERIOD) {
            head->trail_timer = 0U;
        }

        if (gArenaWork_0009 >= (s32)head->pos_y) {
            if ((head->flags & BH_HL_DEBRIS_FLAG_SPLASH) != 0U) {
                DestructiblesAnd_028(
                    head->pos_x,
                    (s16)gArenaWork_0009,
                    head->pos_z,
                    0xC8,
                    0x0A,
                    8,
                    0x28U,
                    0xDCU,
                    0x96U,
                    0x96U,
                    0x96U
                );
                WaveAnd_058(NULL, BH_HL_DEBRIS_SPLASH_SFX, head->pos_x, (s16)gArenaWork_0009, head->pos_z, -1.0f);
            }
            DestructiblesAnd_053(head->pos_x, head->pos_z, (u16)(unit0->param_02 >> 2));
            PlayerControl_077(unit_idx, BH_HL_PERM_DEBRIS_SLOT, BH_HL_POOL_PERMANENT);
            unit_idx = unit2->next_unit;
        } else if (ground_y >= head->pos_y) {
            s16 next_idx = unit2->next_unit;

            if ((head->flags & BH_HL_DEBRIS_FLAG_BOUNCE) != 0U) {
                if ((head->flags & (BH_HL_DEBRIS_FLAG_SOLID | BH_HL_DEBRIS_FLAG_SPLASH)) != 0U) {
                    if (HudLgt_AddrToPtr(unit1->payload.debris_model.model_dl_addr) == gRspSegment_0013) {
                        if ((gBhConst_0001 & 3) == 3) {
                            if ((gBhState_0004 == BH_HL_DEBRIS_GAME_MODE_4) &&
                                ((HudLgt_TestBitmaskPair(0, BH_HL_DEBRIS_BIT_TEST_B) == 0) ||
                                 (HudLgt_TestBitmaskPair(0, BH_HL_DEBRIS_BIT_TEST_C) != 0))) {
                                HudAnd_033(
                                    head->pos_x,
                                    (s16)(PlayerControl_012(head->pos_x, head->pos_z) >> 8),
                                    head->pos_z,
                                    0,
                                    0x7F,
                                    0,
                                    0x28U,
                                    5U,
                                    0x19U,
                                    0xFFU,
                                    0U,
                                    0xFFU,
                                    0U,
                                    0xFFU
                                );
                            } else {
                                DestructiblesAnd_036(head->pos_x, head->pos_y, head->pos_z, 0x32, 0U, &rgb_preset);
                                HudAnd_033(
                                    head->pos_x,
                                    (s16)(PlayerControl_012(head->pos_x, head->pos_z) >> 8),
                                    head->pos_z,
                                    0,
                                    0x7F,
                                    0,
                                    0x28U,
                                    5U,
                                    0x19U,
                                    0xFFU,
                                    0xFFU,
                                    0U,
                                    0U,
                                    0xFFU
                                );
                            }

                            WaveAnd_056(&head->pos_x, 0xF4, head->pos_x, head->pos_y, head->pos_z);
                            WaveAnd_056(&head->pos_x, 0xAD, head->pos_x, head->pos_y, head->pos_z);
                        }
                    } else {
                        DestructiblesAnd_034(
                            head->pos_x,
                            head->pos_y,
                            head->pos_z,
                            (u16)(unit0->param_02 / 2),
                            0U,
                            NULL
                        );
                    }
                } else {
                    DestructiblesAnd_034(
                        head->pos_x,
                        head->pos_y,
                        head->pos_z,
                        (u16)(unit0->param_02 / 6),
                        0U,
                        NULL
                    );
                }
            }

            PlayerControl_077(unit_idx, BH_HL_PERM_DEBRIS_SLOT, BH_HL_POOL_PERMANENT);
            unit_idx = next_idx;
        } else {
            unit_idx = unit2->next_unit;
        }
    }
}

/* Renders all active 3D debris chunks within the camera frustum. */
void HudAnd_024(void) {
    BhHudLgtUnit *units = HudLgt_GetUnits();
    s16 unit_idx = gArenaWork_0374;

    while ((unit_idx != BH_HL_UNIT_LIST_EMPTY) && (unit_idx != BH_HL_UNIT_LIST_TAIL)) {
        BhHudLgtUnit *unit0 = &units[unit_idx];
        BhHudLgtUnit *unit1 = &units[unit0->next_unit];
        BhHudLgtUnit *unit2 = &units[unit1->next_unit];
        BhHudLgtDebrisHeadPayload *head = &unit0->payload.debris_head;
        BhHudLgtDebrisKinPayload *kin = &unit2->payload.debris_kin;
        s16 scale_vec[3];
        s16 rot_vec[3];
        s16 pos_vec[3];
        s16 scale_val = unit0->param_02;

        scale_vec[0] = scale_val;
        scale_vec[1] = scale_val;
        scale_vec[2] = scale_val;

        if (PlayerControl_021(
                head->pos_x,
                head->pos_z,
                (u16)scale_val,
                (s16)(s32)(gBhConstFlt_0062 * BH_HL_FIRE_WORLD_SCALE),
                (s16)(s32)(gBhConstFlt_0064 * BH_HL_FIRE_WORLD_SCALE),
                BH_HL_FIRE_CAM_YAW_OFFSET - (s32)gBhState_0416
            ) != 0) {
            u32 prim_rgba = (((u32)(u8)head->color_r) << 24) |
                            (((u32)(u8)head->color_g) << 16) |
                            (((u32)(u8)head->color_b) << 8) |
                            0xFFU;

            HudLgt_EmitMainGfx(BH_HL_GFX_SETPRIMCOLOR, prim_rgba);

            pos_vec[0] = head->pos_x;
            pos_vec[1] = head->pos_y;
            pos_vec[2] = head->pos_z;

            rot_vec[0] = (s16)((u32)kin->rot_x << 8);
            rot_vec[1] = (s16)((u32)kin->rot_y << 8);
            rot_vec[2] = (s16)((u32)kin->rot_z << 8);

            if ((head->flags & BH_HL_DEBRIS_FLAG_SOLID) == 0U) {
                HudLgt_EmitMainGfx(BH_HL_GFX_PIPESYNC, 0U);
                HudLgt_EmitMainGfx(BH_HL_GFX_SETOTHERMODE_H_14, 0U);
                HudLgt_EmitMainGfx(BH_HL_GFX_SETOTHERMODE_H_0E, 0U);
                HudLgt_EmitMainGfx(BH_HL_GFX_DL, HudLgt_PtrToAddr(&gBhConst_0181));
                HudLgt_EmitMainGfx(BH_HL_GFX_SETCOMBINE_FULL_W0, BH_HL_GFX_SETCOMBINE_DEB_A);
                HudLgt_EmitMainGfx(BH_HL_GFX_SETOTHERMODE_L, 0x00552078U);
                HudLgt_EmitMainGfx(BH_HL_GFX_SET_GEOMMODE, 0x00020000U);
                HudLgt_EmitMainGfx(BH_HL_GFX_PIPESYNC, 0U);
            } else {
                HudLgt_EmitMainGfx(BH_HL_GFX_PIPESYNC, 0U);
                HudLgt_EmitMainGfx(BH_HL_GFX_SETOTHERMODE_H_14, 0x00100000U);
                HudLgt_EmitMainGfx(BH_HL_GFX_SETOTHERMODE_H_0E, 0x00008000U);
                HudLgt_EmitMainGfx(BH_HL_GFX_SETOTHERMODE_L, 0xC8112078U);
                HudLgt_EmitMainGfx(BH_HL_GFX_SET_GEOMMODE, 0x00030001U);
                HudLgt_EmitMainGfx(BH_HL_GFX_SETCOMBINE_FULL_W0, BH_HL_GFX_SETCOMBINE_DEB_B);

                if ((head->flags & BH_HL_DEBRIS_FLAG_LIT) == 0U) {
                    HudLgt_EmitMainGfx(BH_HL_GFX_CLR_GEOMMODE, 0x00020000U);
                } else {
                    HudLgt_EmitMainGfx(BH_HL_GFX_SET_GEOMMODE, 0x00020000U);
                }

                HudLgt_EmitMainGfx(BH_HL_GFX_PIPESYNC, 0U);
            }

            Render_Routine_003(pos_vec, rot_vec, scale_vec, HudLgt_AddrToPtr((u32)gBhState_0024));
            HudLgt_EmitMainGfx(BH_HL_GFX_MTX, (u32)gBhState_0024 & BH_HL_K0_PHYS_MASK);
            gBhState_0024 += BH_HL_DEBRIS_MTX_STRIDE;

            HudLgt_EmitMainGfx(BH_HL_GFX_DL, unit1->payload.debris_model.model_dl_addr);
            HudLgt_EmitMainGfx(BH_HL_GFX_POPMTX, 0U);
        }

        unit_idx = unit2->next_unit;
    }
}
