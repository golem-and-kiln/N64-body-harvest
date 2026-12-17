/* Smoke trail, ground splatter decal, spurt particle burst, and light marker effect operations. */
#include "game_api.h"
#include "render/hud_and_lighting_ops.h"

STATIC_ASSERT(sizeof(BhHudOpsGfxCmd) == 0x08, "BhHudOpsGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhHudOpsVtx) == 0x10, "BhHudOpsVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhHudOpsEffectSlot) == 0x0C, "BhHudOpsEffectSlot must be 12 bytes");
STATIC_ASSERT(sizeof(BhHudOpsUnitPayload) == 0x14, "BhHudOpsUnitPayload must be 20 bytes");
STATIC_ASSERT(sizeof(BhHudOpsUnit) == 0x1C, "BhHudOpsUnit must be 28 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *HudOps_AddrToPtr(u32 addr) {
    BhHudOpsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without casts. */
static u32 HudOps_PtrToAddr(const void *ptr) {
    BhHudOpsAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Encodes an 8-bit spurt slot index into the s16* return convention of HudAnd_033. */
static s16 *HudOps_SlotToS16Ptr(u8 slot_idx) {
    BhHudOpsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)slot_idx;
    return conv.s16_ptr;
}

/* Returns the base pointer to the 30-slot dynamic effect table at gArenaWork_0364. */
static BhHudOpsEffectSlot *HudOps_GetDynEffects(void) {
    void *raw = &gArenaWork_0364;

    return raw;
}

/* Returns the base pointer to the shared 0x1C-byte effect unit pool at gArenaWork_0024. */
static BhHudOpsUnit *HudOps_GetUnits(void) {
    void *raw = &gArenaWork_0024;

    return raw;
}

/* Appends one 8-byte RSP/RDP display list command pair into gBhState_0023. */
static void HudOps_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = HudOps_AddrToPtr(gBhState_0023);
    BhHudOpsGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhHudOpsGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Writes one 16-byte F3DEX vertex record into a pre-allocated vertex buffer slot. */
static void HudOps_WriteVtx(
    BhHudOpsVtx *dst,
    s16 x,
    s16 y,
    s16 z,
    s16 s,
    s16 t,
    u8 r,
    u8 g,
    u8 b,
    u8 a
) {
    dst->x = x;
    dst->y = y;
    dst->z = z;
    dst->flag = 0U;
    dst->s = s;
    dst->t = t;
    dst->r = r;
    dst->g = g;
    dst->b = b;
    dst->a = a;
}

/* Emits the 7-command TMEM load and tile descriptor setup sequence for particle textures. */
static void HudOps_EmitTileSetup(
    u32 timg_cmd,
    u32 timg_phys,
    u32 load_cmd,
    u32 load_w1,
    u32 loadblock_w1,
    u32 draw_cmd,
    u32 draw_w1,
    u32 tilesize_w1
) {
    HudOps_EmitGfxCmd(timg_cmd, timg_phys);
    HudOps_EmitGfxCmd(load_cmd, load_w1);
    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_LOADSYNC, 0U);
    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_LOADBLOCK, loadblock_w1);
    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_PIPESYNC, 0U);
    HudOps_EmitGfxCmd(draw_cmd, draw_w1);
    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_SETTILESIZE, tilesize_w1);
}

/* Checks whether a world-space sphere falls inside the active camera frustum. */
static s32 HudOps_IsVisible(s16 pos_x, s16 pos_z, u16 radius) {
    return PlayerControl_021(
        pos_x,
        pos_z,
        radius,
        (s16)(s32)(gBhConstFlt_0062 * BH_HUD_OPS_WORLD_SCALE),
        (s16)(s32)(gBhConstFlt_0064 * BH_HUD_OPS_WORLD_SCALE),
        BH_HUD_OPS_CAM_YAW_OFFSET - (s32)gBhState_0416
    );
}

/* Perturbs a normalized spurt direction axis by a signed random spread offset. */
static f32 HudOps_JitterAxis(f32 base, u8 spread) {
    f32 offset = (f32)((f64)(f32)(Core_Routine_037() % (s32)spread) / BH_HUD_OPS_SPURT_SPREAD_DIV);

    if ((Core_Routine_037() % BH_HUD_OPS_SPURT_SIGN_MOD) < BH_HUD_OPS_SPURT_SIGN_THRESH) {
        offset = 0.0f - offset;
    }
    return base + offset;
}

/* Offsets a primary RGB channel downward by 0x78 and clamps negative results to zero. */
static u8 HudOps_SubtractColorFloor(u8 channel) {
    s16 shifted = (s16)((s32)channel - BH_HUD_OPS_SPURT_COLOR_FLOOR);

    if (shifted < 0) {
        return 0U;
    }
    return (u8)shifted;
}

/* Releases all units in a dynamic effect slot and frees the slot header. */
static void HudOps_FreeDynEffect(u8 slot_idx) {
    PlayerControl_068(slot_idx, BH_HUD_OPS_POOL_DYNAMIC);
    PlayerControl_067(slot_idx);
}

/* Allocates and initializes a dynamic smoke trail slot linked to a parent unit, returning its slot ID or 0xFB. */
s8 HudAnd_025(s16 pos_x, s16 pos_y, s16 pos_z, s16 parent_unit_idx, s16 ref_unit_idx) {
    u8 slot_idx;
    s8 result;

    if (ref_unit_idx == BH_HUD_OPS_UNIT_INVALID) {
        return (s8)BH_HUD_OPS_SLOT_NONE;
    }

    slot_idx = PlayerControl_069(BH_HUD_OPS_TYPE_TRAIL);
    result = (s8)slot_idx;

    if (slot_idx != BH_HUD_OPS_SLOT_NONE) {
        s16 head_idx = PlayerControl_072(slot_idx, BH_HUD_OPS_POOL_DYNAMIC);

        if (head_idx == BH_HUD_OPS_UNIT_INVALID) {
            PlayerControl_067(slot_idx);
            result = (s8)BH_HUD_OPS_SLOT_NONE;
        } else {
            BhHudOpsEffectSlot *effects = HudOps_GetDynEffects();
            BhHudOpsUnit *units = HudOps_GetUnits();
            BhHudOpsUnit *head = &units[head_idx];

            if (ref_unit_idx == BH_HUD_OPS_REF_UNIT_DEFAULT) {
                head->payload.trail_head.color_r = BH_HUD_OPS_TRAIL_DEFAULT_RGB;
                head->payload.trail_head.color_g = BH_HUD_OPS_TRAIL_DEFAULT_RGB;
                head->payload.trail_head.color_b = BH_HUD_OPS_TRAIL_DEFAULT_RGB;
                head->payload.trail_head.fade_r = BH_HUD_OPS_TRAIL_DEFAULT_FADE;
                head->payload.trail_head.fade_g = BH_HUD_OPS_TRAIL_DEFAULT_FADE;
                head->payload.trail_head.fade_b = BH_HUD_OPS_TRAIL_DEFAULT_FADE;
            } else {
                BhHudOpsUnit *ref_unit = &units[ref_unit_idx];
                BhHudOpsUnit *ref_target = &units[ref_unit->next_idx];

                head->payload.trail_head.color_r = ref_unit->payload.trail_head.color_r;
                head->payload.trail_head.color_g = ref_unit->payload.trail_head.color_g;
                head->payload.trail_head.color_b = ref_unit->payload.trail_head.color_b;
                head->payload.trail_head.fade_r = ref_target->payload.trail_target.target_r;
                head->payload.trail_head.fade_g = ref_target->payload.trail_target.target_g;
                head->payload.trail_head.fade_b = ref_target->payload.trail_target.target_b;
            }

            head->payload.trail_head.pos_x = pos_x;
            head->payload.trail_head.pos_y = pos_y;
            head->payload.trail_head.pos_z = pos_z;
            effects[slot_idx].parent_unit_idx = parent_unit_idx;
        }
    }

    return result;
}

/* Emits a new smoke puff particle along an active smoke trail effect when not throttled. */
void HudAnd_026(s16 pos_x, s16 pos_y, s16 pos_z, u8 slot_idx) {
    BhHudOpsEffectSlot *effects;
    BhHudOpsEffectSlot *slot;

    if ((gArenaWork_0410 == BH_HUD_OPS_LOAD_HIGH) &&
        ((Core_Routine_037() % BH_HUD_OPS_TRAIL_THROTTLE_MOD) < BH_HUD_OPS_TRAIL_THROTTLE_CUT)) {
        return;
    }

    if (((s32)slot_idx >= (s32)BH_HUD_OPS_MAX_DYN_SLOTS) || (slot_idx == BH_HUD_OPS_SLOT_NONE)) {
        return;
    }

    effects = HudOps_GetDynEffects();
    slot = &effects[slot_idx];
    if (slot->effect_type == BH_HUD_OPS_TYPE_TRAIL) {
        s16 puff_idx = PlayerControl_072(slot_idx, BH_HUD_OPS_POOL_DYNAMIC);

        if (puff_idx != BH_HUD_OPS_UNIT_INVALID) {
            BhHudOpsUnit *units = HudOps_GetUnits();
            BhHudOpsUnit *puff = &units[puff_idx];
            BhHudOpsUnit *head = &units[slot->head_idx];

            puff->payload.trail_puff.pos_x = pos_x;
            puff->payload.trail_puff.pos_y = pos_y;
            puff->payload.trail_puff.pos_z = pos_z;
            puff->scale = (s16)((Core_Routine_037() % BH_HUD_OPS_TRAIL_SCALE_MOD) + BH_HUD_OPS_TRAIL_SCALE_BASE);
            puff->payload.trail_puff.alpha = BH_HUD_OPS_TRAIL_ALPHA_INIT;
            puff->payload.trail_puff.color_r = head->payload.trail_head.color_r;
            puff->payload.trail_puff.color_g = head->payload.trail_head.color_g;
            puff->payload.trail_puff.color_b = head->payload.trail_head.color_b;
        }
    }
}

/* Updates all puff units in a smoke trail, rising, expanding, fading colors, and freeing dead puffs. */
void HudAnd_027(s32 slot_idx_raw) {
    u8 slot_idx = (u8)(slot_idx_raw & (s32)BH_HUD_OPS_BYTE_MASK);
    BhHudOpsEffectSlot *effects = HudOps_GetDynEffects();
    BhHudOpsEffectSlot *slot = &effects[slot_idx];
    BhHudOpsUnit *units = HudOps_GetUnits();
    BhHudOpsUnit *parent = &units[slot->parent_unit_idx];
    BhHudOpsUnit *head = &units[slot->head_idx];
    s16 node_idx;

    head->payload.trail_head.pos_x = parent->payload.trail_head.pos_x;
    head->payload.trail_head.pos_y = parent->payload.trail_head.pos_y;
    head->payload.trail_head.pos_z = parent->payload.trail_head.pos_z;

    node_idx = head->next_idx;
    if ((node_idx == BH_HUD_OPS_UNIT_LIST_TAIL) || (node_idx == BH_HUD_OPS_UNIT_LIST_EMPTY)) {
        HudOps_FreeDynEffect(slot_idx);
        return;
    }

    while ((node_idx != BH_HUD_OPS_UNIT_LIST_TAIL) && (node_idx != BH_HUD_OPS_UNIT_LIST_EMPTY)) {
        BhHudOpsUnit *node = &units[node_idx];

        if ((s32)node->payload.trail_puff.alpha < BH_HUD_OPS_TRAIL_ALPHA_MIN) {
            s16 next_idx = node->next_idx;

            PlayerControl_076(node_idx, slot_idx, BH_HUD_OPS_POOL_DYNAMIC);
            if (slot->unit_count == 1U) {
                PlayerControl_076(slot->head_idx, slot_idx, BH_HUD_OPS_POOL_DYNAMIC);
                PlayerControl_067(slot_idx);
                return;
            }
            node_idx = next_idx;
        } else {
            s8 steps_left = (s8)(BH_HUD_OPS_TRAIL_MAX_AGE - (s32)node->payload.trail_puff.age);

            if (steps_left > 0) {
                node->payload.trail_puff.color_r = (u8)(
                    node->payload.trail_puff.color_r -
                    ((s32)(node->payload.trail_puff.color_r - head->payload.trail_head.fade_r) / (s32)steps_left)
                );
                node->payload.trail_puff.color_g = (u8)(
                    node->payload.trail_puff.color_g -
                    ((s32)(node->payload.trail_puff.color_g - head->payload.trail_head.fade_g) / (s32)steps_left)
                );
                node->payload.trail_puff.color_b = (u8)(
                    node->payload.trail_puff.color_b -
                    ((s32)(node->payload.trail_puff.color_b - head->payload.trail_head.fade_b) / (s32)steps_left)
                );
            }

            node->payload.trail_puff.pos_y = (s16)(node->payload.trail_puff.pos_y + (Core_Routine_037() % 2) + 1);
            node->scale = (s16)(node->scale + (Core_Routine_037() % 3) + 2);
            node->payload.trail_puff.age = (u8)(node->payload.trail_puff.age + 1U);
            node->payload.trail_puff.alpha = (u8)(node->payload.trail_puff.alpha - BH_HUD_OPS_TRAIL_ALPHA_STEP);
            node_idx = node->next_idx;
        }
    }
}

/* Sets up RDP texture state and renders all puff billboards belonging to a smoke trail slot. */
void HudAnd_028(u8 slot_idx) {
    BhHudOpsEffectSlot *effects = HudOps_GetDynEffects();
    BhHudOpsEffectSlot *slot = &effects[slot_idx];
    BhHudOpsUnit *units = HudOps_GetUnits();
    s16 node_idx;

    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_PIPESYNC, 0U);
    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_COMBINE_TRAIL_W0, BH_HUD_OPS_DL_COMBINE_TRAIL_W1);
    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_PIPESYNC, 0U);
    HudOps_EmitTileSetup(
        BH_HUD_OPS_DL_SETTIMG_IA8,
        HudOps_PtrToAddr(gRspSegment_0029) & BH_HUD_OPS_K0_PHYS_MASK,
        BH_HUD_OPS_DL_SETTILE_LOAD_IA8,
        0x07080200U,
        0x070FF400U,
        BH_HUD_OPS_DL_SETTILE_DRAW_32,
        0x00080200U,
        0x0007C07CU
    );

    gArenaWork_0359 = BH_HUD_OPS_TRAIL_TILE_DIM;
    gArenaWork_0360 = BH_HUD_OPS_TRAIL_TILE_DIM;

    node_idx = units[slot->head_idx].next_idx;
    while ((node_idx != BH_HUD_OPS_UNIT_LIST_TAIL) && (node_idx != BH_HUD_OPS_UNIT_LIST_EMPTY)) {
        BhHudOpsUnit *node = &units[node_idx];

        gBhConstFlt_0103 = (f32)node->payload.trail_puff.pos_x;
        gArenaWork_0357 = HudOps_PtrToAddr(&node->payload.trail_puff.color_r);
        gArenaWork_0358 = node->payload.trail_puff.alpha;
        gBhConstFlt_0104 = (f32)node->payload.trail_puff.pos_y;
        gBhConstFlt_0105 = (f32)node->payload.trail_puff.pos_z;
        gBhConstFlt_0106 = (f32)node->scale;
        DestructiblesAnd_006();
        node_idx = node->next_idx;
    }

    gArenaWork_0412 = (s16)(gArenaWork_0412 + (slot->unit_count * BH_HUD_OPS_TRAIL_VTX_PER_QUAD));
}

/* Allocates and initializes a ground/water splatter decal unit in permanent slot 3. */
void HudAnd_029(s16 pos_x, s16 pos_z, u16 scale, u8 color_r, u8 color_g, u8 color_b, u8 alpha) {
    s16 unit_idx;
    BhHudOpsUnit *units;
    BhHudOpsUnit *unit;
    s16 ground_y;
    s32 half_scale;

    if (gArenaWork_0375 >= BH_HUD_OPS_DECAL_MAX_UNITS) {
        return;
    }

    unit_idx = PlayerControl_072(BH_HUD_OPS_PERM_DECAL_SLOT, BH_HUD_OPS_POOL_PERMANENT);
    if (unit_idx == BH_HUD_OPS_UNIT_INVALID) {
        return;
    }

    units = HudOps_GetUnits();
    unit = &units[unit_idx];
    ground_y = (s16)(PlayerControl_012(pos_x, pos_z) >> 8);

    if (gArenaWork_0009 >= ground_y) {
        unit->payload.decal.pos_y = (s16)(gArenaWork_0009 + 1);
        unit->payload.decal.on_water = 1U;
    } else {
        unit->payload.decal.pos_y = ground_y;
        unit->payload.decal.on_water = 0U;
    }

    unit->payload.decal.pos_x = pos_x;
    unit->payload.decal.pos_z = pos_z;
    unit->payload.decal.alpha = alpha;
    unit->scale = (s16)scale;
    unit->payload.decal.color_r = color_r;
    unit->payload.decal.color_g = color_g;
    unit->payload.decal.age = 0U;
    unit->payload.decal.color_b = color_b;

    half_scale = (s32)scale / 2;
    unit->payload.decal.grow_step = (u8)half_scale;
    if ((half_scale & (s32)BH_HUD_OPS_BYTE_MASK) == 0) {
        unit->payload.decal.grow_step = 1U;
    }
}

/* Updates all ground/water splatter decals, growing them initially and fading alpha until freed. */
void HudAnd_030(void) {
    BhHudOpsUnit *units = HudOps_GetUnits();
    s16 node_idx = gArenaWork_0376;

    if ((node_idx == BH_HUD_OPS_UNIT_LIST_TAIL) || (node_idx == BH_HUD_OPS_UNIT_LIST_EMPTY)) {
        PlayerControl_068(BH_HUD_OPS_PERM_DECAL_SLOT, BH_HUD_OPS_POOL_PERMANENT);
        return;
    }

    while ((node_idx != BH_HUD_OPS_UNIT_LIST_TAIL) && (node_idx != BH_HUD_OPS_UNIT_LIST_EMPTY)) {
        BhHudOpsUnit *unit = &units[node_idx];

        if (unit->payload.decal.alpha < BH_HUD_OPS_DECAL_ALPHA_MIN) {
            s16 next_idx = unit->next_idx;

            PlayerControl_076(node_idx, BH_HUD_OPS_PERM_DECAL_SLOT, BH_HUD_OPS_POOL_PERMANENT);
            node_idx = next_idx;
        } else {
            if (unit->payload.decal.age < BH_HUD_OPS_DECAL_GROW_TICKS) {
                unit->scale = (s16)(unit->scale + (s16)unit->payload.decal.grow_step);
            }
            unit->payload.decal.age = (u8)(unit->payload.decal.age + 1U);
            unit->payload.decal.alpha = (u8)(unit->payload.decal.alpha - BH_HUD_OPS_DECAL_ALPHA_STEP);
            node_idx = unit->next_idx;
        }
    }
}

/* Renders all visible ground and water splatter decals using 5-vertex textured diamond fans. */
void HudAnd_031(void) {
    BhHudOpsUnit *units = HudOps_GetUnits();
    s32 skip_toggle = 0;

    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_PIPESYNC, 0U);
    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_CLR_GEOMMODE, 0xFFFFFFFFU);
    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_SET_GEOMMODE, 0x00000004U);
    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_SETOTHERMODE_H_14, 0U);
    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_SP_TEXTURE_ON, BH_HUD_OPS_DL_SP_TEXTURE_SCALE);
    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_SETOTHERMODE_H_0C, 0x00002000U);
    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_SETOTHERMODE_H_06, 0U);
    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_SETOTHERMODE_H_13, 0x00080000U);
    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_SETOTHERMODE_H_0E, 0U);
    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_COMBINE_TRAIL_W0, BH_HUD_OPS_DL_COMBINE_TRAIL_W1);
    HudOps_EmitTileSetup(
        BH_HUD_OPS_DL_SETTIMG_IA8,
        HudOps_PtrToAddr(gRspSegment_0029) & BH_HUD_OPS_K0_PHYS_MASK,
        BH_HUD_OPS_DL_SETTILE_LOAD_IA8,
        0x07080200U,
        0x070FF400U,
        BH_HUD_OPS_DL_SETTILE_DRAW_32,
        0x00080200U,
        0x0007C07CU
    );
    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_PIPESYNC, 0U);

    if (gArenaWork_0411 != BH_HUD_OPS_LOAD_HIGH) {
        s16 node_idx = gArenaWork_0376;

        while ((node_idx != BH_HUD_OPS_UNIT_LIST_EMPTY) && (node_idx != BH_HUD_OPS_UNIT_LIST_TAIL)) {
            BhHudOpsUnit *unit = &units[node_idx];
            BhHudOpsDecalPayload *decal = &unit->payload.decal;
            s32 prev_toggle = skip_toggle;

            if (((gArenaWork_0411 == BH_HUD_OPS_LOAD_MEDIUM) && (skip_toggle == 0)) ||
                (gArenaWork_0411 == BH_HUD_OPS_LOAD_NONE)) {
                if ((GameLoop_003(decal->pos_x, decal->pos_z) != 0) &&
                    (HudOps_IsVisible(decal->pos_x, decal->pos_z, (u16)unit->scale) != 0)) {
                    s16 half_span = unit->scale;
                    s16 x_hi = (s16)(decal->pos_x + half_span);
                    s16 x_lo = (s16)(decal->pos_x - half_span);
                    s16 z_hi = (s16)(decal->pos_z + half_span);
                    s16 z_lo = (s16)(decal->pos_z - half_span);
                    s16 y_xp_zp;
                    s16 y_xm_zp;
                    s16 y_xm_zm;
                    s16 y_xp_zm;
                    void *vtx_raw;
                    BhHudOpsVtx *vtx;
                    u32 vtx_phys;

                    if (decal->on_water == 1U) {
                        HudOps_EmitGfxCmd(BH_HUD_OPS_DL_PIPESYNC, 0U);
                        HudOps_EmitGfxCmd(BH_HUD_OPS_DL_SET_GEOMMODE, 0x00000001U);
                        HudOps_EmitGfxCmd(BH_HUD_OPS_DL_SETOTHERMODE_L, 0x00504A50U);
                        HudOps_EmitGfxCmd(BH_HUD_OPS_DL_PIPESYNC, 0U);

                        y_xp_zp = (s16)gArenaWork_0009;
                        y_xm_zp = (s16)gArenaWork_0009;
                        y_xm_zm = (s16)gArenaWork_0009;
                        y_xp_zm = (s16)gArenaWork_0009;
                    } else {
                        HudOps_EmitGfxCmd(BH_HUD_OPS_DL_PIPESYNC, 0U);
                        HudOps_EmitGfxCmd(BH_HUD_OPS_DL_CLR_GEOMMODE, 0x00000001U);
                        HudOps_EmitGfxCmd(BH_HUD_OPS_DL_SETOTHERMODE_L, 0x00504240U);
                        HudOps_EmitGfxCmd(BH_HUD_OPS_DL_PIPESYNC, 0U);

                        y_xp_zp = (s16)((PlayerControl_012(x_hi, z_hi) >> 8) + 1);
                        y_xm_zp = (s16)((PlayerControl_012(x_lo, z_hi) >> 8) + 1);
                        y_xm_zm = (s16)((PlayerControl_012(x_lo, z_lo) >> 8) + 1);
                        y_xp_zm = (s16)((PlayerControl_012(x_hi, z_lo) >> 8) + 1);
                    }

                    vtx_raw = HudOps_AddrToPtr(gBhState_0040);
                    vtx = vtx_raw;
                    vtx_phys = gBhState_0040 & BH_HUD_OPS_K0_PHYS_MASK;
                    gBhState_0040 += (u32)(BH_HUD_OPS_DECAL_VTX_PER_FAN * (s32)sizeof(BhHudOpsVtx));

                    HudOps_WriteVtx(
                        &vtx[0],
                        (s16)(s32)(f32)x_hi,
                        (s16)(s32)(f32)y_xp_zp,
                        (s16)(s32)(f32)z_hi,
                        0,
                        0,
                        decal->color_r,
                        decal->color_g,
                        decal->color_b,
                        decal->alpha
                    );
                    HudOps_WriteVtx(
                        &vtx[1],
                        (s16)(s32)(f32)x_lo,
                        (s16)(s32)(f32)y_xm_zp,
                        (s16)(s32)(f32)z_hi,
                        BH_HUD_OPS_DECAL_TC_MAX,
                        0,
                        decal->color_r,
                        decal->color_g,
                        decal->color_b,
                        decal->alpha
                    );
                    HudOps_WriteVtx(
                        &vtx[2],
                        (s16)(s32)(f32)x_lo,
                        (s16)(s32)(f32)y_xm_zm,
                        (s16)(s32)(f32)z_lo,
                        BH_HUD_OPS_DECAL_TC_MAX,
                        BH_HUD_OPS_DECAL_TC_MAX,
                        decal->color_r,
                        decal->color_g,
                        decal->color_b,
                        decal->alpha
                    );
                    HudOps_WriteVtx(
                        &vtx[3],
                        (s16)(s32)(f32)x_hi,
                        (s16)(s32)(f32)y_xp_zm,
                        (s16)(s32)(f32)z_lo,
                        0,
                        BH_HUD_OPS_DECAL_TC_MAX,
                        decal->color_r,
                        decal->color_g,
                        decal->color_b,
                        decal->alpha
                    );
                    HudOps_WriteVtx(
                        &vtx[4],
                        (s16)(s32)(f32)decal->pos_x,
                        (s16)(s32)(f32)decal->pos_y,
                        (s16)(s32)(f32)decal->pos_z,
                        BH_HUD_OPS_DECAL_TC_HALF,
                        BH_HUD_OPS_DECAL_TC_HALF,
                        decal->color_r,
                        decal->color_g,
                        decal->color_b,
                        decal->alpha
                    );

                    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_VTX_5, vtx_phys);
                    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_TRI2_DECAL_0, BH_HUD_OPS_DL_TRI2_DECAL_0_W1);
                    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_TRI2_DECAL_1, BH_HUD_OPS_DL_TRI2_DECAL_1_W1);
                    gArenaWork_0412 = (s16)(gArenaWork_0412 + BH_HUD_OPS_DECAL_VTX_PER_FAN);
                }
            }

            node_idx = unit->next_idx;
            skip_toggle = (1 - prev_toggle) & (s32)BH_HUD_OPS_BYTE_MASK;
        }
    }

    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_PIPESYNC, 0U);
    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_SETOTHERMODE_H_14, 0x00100000U);
    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_SET_GEOMMODE, 0x00010000U);
    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_PIPESYNC, 0U);
}

/* Spawns a single spurt particle unit with randomized directional velocity for a spurt effect slot. */
void HudAnd_032(s32 slot_idx_raw) {
    u8 slot_idx = (u8)(slot_idx_raw & (s32)BH_HUD_OPS_BYTE_MASK);
    BhHudOpsEffectSlot *effects = HudOps_GetDynEffects();
    BhHudOpsUnit *units = HudOps_GetUnits();
    BhHudOpsUnit *head = &units[effects[slot_idx].head_idx];
    BhHudOpsUnit *emitter = &units[head->next_idx];
    BhHudOpsSpurtEmitPayload *emit_data = &emitter->payload.spurt_emit;
    s16 part_idx;

    if (gArenaWork_0410 == BH_HUD_OPS_LOAD_MEDIUM) {
        if ((Core_Routine_037() % BH_HUD_OPS_SPURT_MOD_9) < BH_HUD_OPS_SPURT_CUTOFF_3) {
            return;
        }
        if ((Core_Routine_037() % BH_HUD_OPS_SPURT_MOD_10) <= 0) {
            return;
        }
    }

    part_idx = PlayerControl_072(slot_idx, BH_HUD_OPS_POOL_DYNAMIC);
    if (part_idx != BH_HUD_OPS_UNIT_INVALID) {
        BhHudOpsUnit *part = &units[part_idx];
        f32 base_dir[3];
        f32 jitter_dir[3];
        f32 speed_scale;

        part->payload.spurt_part.pos_x = head->payload.spurt_head.pos_x;
        part->payload.spurt_part.pos_y = head->payload.spurt_head.pos_y;
        part->payload.spurt_part.pos_z = head->payload.spurt_head.pos_z;
        part->payload.spurt_part.alpha = emit_data->alpha;
        part->scale = (s16)((Core_Routine_037() % ((s32)head->scale * 2)) + head->scale);

        base_dir[0] = (f32)emit_data->dir_x;
        base_dir[1] = (f32)emit_data->dir_y;
        base_dir[2] = (f32)emit_data->dir_z;
        PlayerControl_059(base_dir, base_dir);

        jitter_dir[0] = HudOps_JitterAxis(base_dir[0], emit_data->spread);
        jitter_dir[1] = HudOps_JitterAxis(base_dir[1], emit_data->spread);
        jitter_dir[2] = HudOps_JitterAxis(base_dir[2], emit_data->spread);
        PlayerControl_059(jitter_dir, jitter_dir);

        speed_scale = (f32)((s32)emit_data->speed / 4);
        part->payload.spurt_part.vel_x = (s8)(s32)(speed_scale * jitter_dir[0]);
        part->payload.spurt_part.vel_y = (s8)(s32)(speed_scale * jitter_dir[1]);
        part->payload.spurt_part.vel_z = (s8)(s32)(speed_scale * jitter_dir[2]);
    }
}

/* Allocates and initializes a spurt emitter slot with head and emitter control units, returning slot ID or 0xFB. */
s16 *HudAnd_033(
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s8 dir_x,
    s8 dir_y,
    s8 dir_z,
    u8 speed,
    u16 scale,
    u8 burst_count,
    u8 spread,
    u8 color_r,
    u8 color_g,
    u8 color_b,
    u8 alpha
) {
    u8 slot_idx;
    s16 head_idx;
    BhHudOpsUnit *units;
    BhHudOpsUnit *head;
    BhHudOpsUnit *emitter;
    u8 clamped_bursts;

    if (gArenaWork_0411 == BH_HUD_OPS_LOAD_HIGH) {
        return HudOps_SlotToS16Ptr(BH_HUD_OPS_SLOT_NONE);
    }
    if (HudOps_IsVisible(pos_x, pos_z, BH_HUD_OPS_SPURT_VIS_RADIUS) == 0) {
        return HudOps_SlotToS16Ptr(BH_HUD_OPS_SLOT_NONE);
    }

    slot_idx = PlayerControl_069(BH_HUD_OPS_TYPE_SPURT);
    if (slot_idx == BH_HUD_OPS_SLOT_NONE) {
        return HudOps_SlotToS16Ptr(BH_HUD_OPS_SLOT_NONE);
    }

    head_idx = PlayerControl_075(slot_idx, BH_HUD_OPS_POOL_DYNAMIC);
    if (head_idx == BH_HUD_OPS_UNIT_INVALID) {
        osSyncPrintf("EFFECTS WARNING : Spurt effect not created - could not allocated any units\n");
        PlayerControl_067(slot_idx);
        return HudOps_SlotToS16Ptr(BH_HUD_OPS_SLOT_NONE);
    }

    units = HudOps_GetUnits();

    head = &units[head_idx];
    head->scale = (s16)scale;
    head->payload.spurt_head.pos_x = pos_x;
    head->payload.spurt_head.pos_y = pos_y;
    head->payload.spurt_head.pos_z = pos_z;
    head->payload.spurt_head.color_r = color_r;
    head->payload.spurt_head.color_g = color_g;
    head->payload.spurt_head.color_b = color_b;
    head->payload.spurt_head.env_r = HudOps_SubtractColorFloor(color_r);
    head->payload.spurt_head.env_g = HudOps_SubtractColorFloor(color_g);
    head->payload.spurt_head.env_b = HudOps_SubtractColorFloor(color_b);
    head->payload.spurt_head.splat_flag = 0U;

    emitter = &units[head->next_idx];
    emitter->payload.spurt_emit.dir_x = dir_x;
    emitter->payload.spurt_emit.dir_y = dir_y;
    emitter->payload.spurt_emit.dir_z = dir_z;
    emitter->payload.spurt_emit.speed = speed;
    emitter->payload.spurt_emit.spread = spread;
    emitter->payload.spurt_emit.alpha = alpha;

    clamped_bursts = burst_count;
    if (clamped_bursts > BH_HUD_OPS_SPURT_MAX_BURSTS) {
        clamped_bursts = BH_HUD_OPS_SPURT_MAX_BURSTS;
    } else if (clamped_bursts == 0U) {
        clamped_bursts = 1U;
    }
    emitter->payload.spurt_emit.remaining_bursts = clamped_bursts;
    emitter->payload.spurt_emit.delay_ticks = 0U;

    return HudOps_SlotToS16Ptr(slot_idx);
}

/* Advances spurt particle physics, spawns ground/water splatters on impact, and emits bursts. */
void HudAnd_034(s32 slot_idx_raw) {
    u8 slot_idx = (u8)(slot_idx_raw & (s32)BH_HUD_OPS_BYTE_MASK);
    BhHudOpsEffectSlot *effects = HudOps_GetDynEffects();
    BhHudOpsEffectSlot *slot = &effects[slot_idx];
    BhHudOpsUnit *units = HudOps_GetUnits();
    BhHudOpsUnit *head = &units[slot->head_idx];
    BhHudOpsUnit *emitter = &units[head->next_idx];
    BhHudOpsSpurtHeadPayload *head_data = &head->payload.spurt_head;
    BhHudOpsSpurtEmitPayload *emit_data = &emitter->payload.spurt_emit;
    s16 part_idx = emitter->next_idx;
    u8 burst_count;
    u8 i;

    while ((part_idx != BH_HUD_OPS_UNIT_LIST_TAIL) && (part_idx != BH_HUD_OPS_UNIT_LIST_EMPTY)) {
        BhHudOpsUnit *part = &units[part_idx];
        BhHudOpsSpurtPartPayload *part_data = &part->payload.spurt_part;
        s16 next_idx;

        if (gArenaWork_0009 >= part_data->pos_y) {
            DestructiblesAnd_033(
                part_data->pos_x,
                (s16)(gArenaWork_0009 + 3),
                part_data->pos_z,
                BH_HUD_OPS_SPURT_SPLASH_ARG,
                1U
            );
            HudAnd_029(
                part_data->pos_x,
                part_data->pos_z,
                (u16)part->scale,
                head_data->color_r,
                head_data->color_g,
                head_data->color_b,
                part_data->alpha
            );

            if ((slot->unit_count < BH_HUD_OPS_SPURT_MIN_KEEP_UNITS) && (emit_data->remaining_bursts == 0U)) {
                HudOps_FreeDynEffect(slot_idx);
                return;
            }
            next_idx = part->next_idx;
            PlayerControl_076(part_idx, slot_idx, BH_HUD_OPS_POOL_DYNAMIC);
            part_idx = next_idx;
        } else {
            s8 vel_y = part_data->vel_y;

            part_data->pos_x = (s16)(part_data->pos_x + part_data->vel_x);
            part_data->pos_z = (s16)(part_data->pos_z + part_data->vel_z);
            part_data->pos_y = (s16)(part_data->pos_y + vel_y);

            if (vel_y >= BH_HUD_OPS_SPURT_GRAV_FLOOR) {
                part_data->vel_y = (s8)(vel_y - 1);
            } else {
                part_data->vel_y = BH_HUD_OPS_SPURT_VEL_Y_MIN;
            }

            if ((s16)(PlayerControl_012(part_data->pos_x, part_data->pos_z) >> 8) >= part_data->pos_y) {
                if (head_data->splat_flag == 0U) {
                    HudAnd_029(
                        part_data->pos_x,
                        part_data->pos_z,
                        (u16)part->scale,
                        head_data->color_r,
                        head_data->color_g,
                        head_data->color_b,
                        part_data->alpha
                    );
                }

                if ((slot->unit_count < BH_HUD_OPS_SPURT_MIN_KEEP_UNITS) && (emit_data->remaining_bursts == 0U)) {
                    HudOps_FreeDynEffect(slot_idx);
                    return;
                }
                next_idx = part->next_idx;
                PlayerControl_076(part_idx, slot_idx, BH_HUD_OPS_POOL_DYNAMIC);
                part_idx = next_idx;
            } else {
                part_idx = part->next_idx;
            }
        }
    }

    if (emit_data->delay_ticks > 0U) {
        emit_data->delay_ticks = (u16)(emit_data->delay_ticks - 1U);
        return;
    }

    burst_count = (u8)((Core_Routine_037() % BH_HUD_OPS_SPURT_BURST_MOD) + BH_HUD_OPS_SPURT_BURST_BASE);
    for (i = 0U; i < burst_count; i++) {
        if (emit_data->remaining_bursts > 0U) {
            HudAnd_032((s32)slot_idx);
            emit_data->remaining_bursts = (u8)(emit_data->remaining_bursts - 1U);
        }
    }

    if (slot->unit_count < BH_HUD_OPS_SPURT_MIN_ALIVE_UNITS) {
        HudOps_FreeDynEffect(slot_idx);
        return;
    }

    WaveAnd_061(head_data->pos_x, head_data->pos_y, head_data->pos_z, BH_HUD_OPS_SPURT_WAVE_KIND, (s16)slot_idx);
}

/* Sets up RDP texture state and renders all active particles of a spurt effect as billboard quads. */
void HudAnd_035(u8 slot_idx) {
    BhHudOpsEffectSlot *effects = HudOps_GetDynEffects();
    BhHudOpsUnit *units = HudOps_GetUnits();
    BhHudOpsUnit *head = &units[effects[slot_idx].head_idx];
    BhHudOpsUnit *emitter = &units[head->next_idx];
    s16 part_idx = emitter->next_idx;

    if ((emitter->payload.spurt_emit.delay_ticks > 0U) ||
        (gArenaWork_0412 >= BH_HUD_OPS_SPURT_VTX_BUDGET_MAX) ||
        (gArenaWork_0411 == BH_HUD_OPS_LOAD_HIGH)) {
        return;
    }

    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_PIPESYNC, 0U);
    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_COMBINE_SPURT_W0, BH_HUD_OPS_DL_COMBINE_SPURT_W1);
    HudOps_EmitTileSetup(
        BH_HUD_OPS_DL_SETTIMG_4B,
        HudOps_PtrToAddr(gRspSegment_0025) & BH_HUD_OPS_K0_PHYS_MASK,
        BH_HUD_OPS_DL_SETTILE_LOAD_4B,
        0x07080200U,
        0x0707F400U,
        BH_HUD_OPS_DL_SETTILE_DRAW_16,
        0x00080200U,
        0x0003C03CU
    );
    HudOps_EmitGfxCmd(BH_HUD_OPS_DL_PIPESYNC, 0U);

    if ((part_idx != BH_HUD_OPS_UNIT_LIST_EMPTY) && (part_idx != BH_HUD_OPS_UNIT_LIST_TAIL)) {
        void *diag_a_raw = &gArenaWork_0344;
        void *diag_b_raw = &gArenaWork_0345;
        const Vec3f *diag_a = diag_a_raw;
        const Vec3f *diag_b = diag_b_raw;
        const BhHudOpsSpurtHeadPayload *head_data = &head->payload.spurt_head;

        while ((part_idx != BH_HUD_OPS_UNIT_LIST_EMPTY) && (part_idx != BH_HUD_OPS_UNIT_LIST_TAIL)) {
            BhHudOpsUnit *part = &units[part_idx];
            const BhHudOpsSpurtPartPayload *part_data = &part->payload.spurt_part;
            u32 prim_rgba = ((u32)head_data->color_r << 24) |
                            ((u32)head_data->color_g << 16) |
                            ((u32)head_data->color_b << 8) |
                            (u32)part_data->alpha;
            u32 env_rgba = ((u32)head_data->env_r << 24) |
                           ((u32)head_data->env_g << 16) |
                           ((u32)head_data->env_b << 8) |
                           (u32)part_data->alpha;
            f32 size = (f32)part->scale;
            f32 base_x = (f32)part_data->pos_x;
            f32 base_y = (f32)part_data->pos_y;
            f32 base_z = (f32)part_data->pos_z;
            f32 ax = size * diag_a->x;
            f32 ay = size * diag_a->y;
            f32 az = size * diag_a->z;
            f32 bx = size * diag_b->x;
            f32 by = size * diag_b->y;
            f32 bz = size * diag_b->z;
            void *vtx_raw = HudOps_AddrToPtr(gBhState_0040);
            BhHudOpsVtx *vtx = vtx_raw;
            u32 vtx_phys = gBhState_0040 & BH_HUD_OPS_K0_PHYS_MASK;

            HudOps_EmitGfxCmd(BH_HUD_OPS_DL_SETPRIMCOLOR, prim_rgba);
            HudOps_EmitGfxCmd(BH_HUD_OPS_DL_SETENVCOLOR, env_rgba);
            HudOps_EmitGfxCmd(BH_HUD_OPS_DL_PIPESYNC, 0U);

            gBhState_0040 += (u32)(BH_HUD_OPS_SPURT_VTX_PER_QUAD * (s32)sizeof(BhHudOpsVtx));

            HudOps_WriteVtx(
                &vtx[0],
                (s16)(s32)(base_x + ax),
                (s16)(s32)(base_y + ay),
                (s16)(s32)(base_z + az),
                0,
                0,
                0U,
                0U,
                0U,
                0U
            );
            HudOps_WriteVtx(
                &vtx[1],
                (s16)(s32)(base_x + bx),
                (s16)(s32)(base_y + by),
                (s16)(s32)(base_z + bz),
                BH_HUD_OPS_SPURT_TC_MAX,
                0,
                0U,
                0U,
                0U,
                0U
            );
            HudOps_WriteVtx(
                &vtx[2],
                (s16)(s32)(base_x - ax),
                (s16)(s32)(base_y - ay),
                (s16)(s32)(base_z - az),
                BH_HUD_OPS_SPURT_TC_MAX,
                BH_HUD_OPS_SPURT_TC_MAX,
                0U,
                0U,
                0U,
                0U
            );
            HudOps_WriteVtx(
                &vtx[3],
                (s16)(s32)(base_x - bx),
                (s16)(s32)(base_y - by),
                (s16)(s32)(base_z - bz),
                0,
                BH_HUD_OPS_SPURT_TC_MAX,
                0U,
                0U,
                0U,
                0U
            );

            HudOps_EmitGfxCmd(BH_HUD_OPS_DL_VTX_4, vtx_phys);
            HudOps_EmitGfxCmd(BH_HUD_OPS_DL_TRI2_A, BH_HUD_OPS_DL_TRI2_A_W1);
            gArenaWork_0412 = (s16)(gArenaWork_0412 + BH_HUD_OPS_SPURT_VTX_PER_QUAD);
            HudOps_EmitGfxCmd(BH_HUD_OPS_DL_PIPESYNC, 0U);

            part_idx = part->next_idx;
        }
    }
}

/* Allocates and initializes a white point light marker unit in permanent slot 4, returning its unit index or -3. */
s16 HudAnd_036(s16 pos_x, s16 pos_y, s16 pos_z, u8 alpha) {
    s16 unit_idx = PlayerControl_072(BH_HUD_OPS_PERM_LIGHT_SLOT, BH_HUD_OPS_POOL_PERMANENT);

    if (unit_idx != BH_HUD_OPS_UNIT_INVALID) {
        BhHudOpsUnit *units = HudOps_GetUnits();
        BhHudOpsUnit *unit = &units[unit_idx];

        unit->payload.light.color_r = 0xFFU;
        unit->payload.light.color_g = 0xFFU;
        unit->payload.light.color_b = 0xFFU;
        unit->payload.light.intensity = 0xFFU;
        unit->payload.light.state_0A = 0U;
        unit->payload.light.light_active_flag = 0U;
        unit->payload.light.pos_x = pos_x;
        unit->payload.light.pos_y = pos_y;
        unit->payload.light.pos_z = pos_z;
        unit->payload.light.alpha = alpha;
    }

    return unit_idx;
}
