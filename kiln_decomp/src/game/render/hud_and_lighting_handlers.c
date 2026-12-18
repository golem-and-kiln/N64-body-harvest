/* Glow/flare billboard emitters, jagged lightning bolt ribbons, and energy column particle handlers. */
#include "game_api.h"
#include "render/hud_and_lighting_handlers.h"

STATIC_ASSERT(sizeof(BhHudHhVec3f) == 0x0C, "BhHudHhVec3f must be 12 bytes");
STATIC_ASSERT(sizeof(BhHudHhGfxCmd) == 0x08, "BhHudHhGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhHudHhVtx) == 0x10, "BhHudHhVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhHudHhEffectSlot) == 0x0C, "BhHudHhEffectSlot must be 12 bytes");
STATIC_ASSERT(sizeof(BhHudHhUnitPayload) == 0x14, "BhHudHhUnitPayload must be 20 bytes");
STATIC_ASSERT(sizeof(BhHudHhUnit) == 0x1C, "BhHudHhUnit must be 28 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *HudHh_AddrToPtr(u32 addr) {
    BhHudHhAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest address without casts. */
static u32 HudHh_PtrToAddr(const void *ptr) {
    BhHudHhAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base array of 0x0C-byte dynamic effect headers at gArenaWork_0364. */
static BhHudHhEffectSlot *HudHh_GetEffects(void) {
    void *raw = &gArenaWork_0364;

    return raw;
}

/* Returns the base array of 0x1C-byte shared effect units at gArenaWork_0024. */
static BhHudHhUnit *HudHh_GetUnits(void) {
    void *raw = &gArenaWork_0024;

    return raw;
}

/* Appends one 64-bit RSP/RDP display list command pair into gBhState_0023. */
static void HudHh_EmitGfx(u32 word0, u32 word1) {
    void *cmd_raw = HudHh_AddrToPtr(gBhState_0023);
    BhHudHhGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhHudHhGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Emits one 16-byte F3DEX vertex into gBhState_0040. */
static void HudHh_EmitVtx(s16 x, s16 y, s16 z, s16 s, s16 t, u8 r, u8 g, u8 b, u8 a) {
    void *vtx_raw = HudHh_AddrToPtr(gBhState_0040);
    BhHudHhVtx *vtx = vtx_raw;

    gBhState_0040 += (u32)sizeof(BhHudHhVtx);
    vtx->x = x;
    vtx->y = y;
    vtx->z = z;
    vtx->flag = 0;
    vtx->s = s;
    vtx->t = t;
    vtx->r = r;
    vtx->g = g;
    vtx->b = b;
    vtx->a = a;
}

/* Emits the 32x32 IA8 texture load and tile setup commands used by glow and lightning billboards. */
static void HudHh_LoadIa8Tex32(u32 tex_phys) {
    HudHh_EmitGfx(BH_HH_GFX_SETTIMG_IA8, tex_phys);
    HudHh_EmitGfx(BH_HH_GFX_SETTILE_LOAD, BH_HH_GFX_SETTILE_LOAD_W1);
    HudHh_EmitGfx(BH_HH_GFX_LOADSYNC, 0U);
    HudHh_EmitGfx(BH_HH_GFX_LOADBLOCK, BH_HH_GFX_LOADBLOCK_32X32);
    HudHh_EmitGfx(BH_HH_GFX_PIPESYNC, 0U);
    HudHh_EmitGfx(BH_HH_GFX_SETTILE_DRAW, BH_HH_GFX_SETTILE_DRAW_W1);
    HudHh_EmitGfx(BH_HH_GFX_SETTILESIZE, BH_HH_GFX_SETTILESIZE_32X32);
    HudHh_EmitGfx(BH_HH_GFX_PIPESYNC, 0U);
}

/* Jitters a scalar coordinate symmetrically by a random signed offset in +-20..36. */
static void HudHh_JitterCoordPair(s16 center, f32 *out_plus, f32 *out_minus) {
    f32 offset = (f32)(((Core_Routine_037() % BH_HH_LIGHTNING_JITTER_MOD) * BH_HH_LIGHTNING_JITTER_STEP) +
                       BH_HH_LIGHTNING_JITTER_BASE);

    if ((Core_Routine_037() % BH_HH_LIGHTNING_SIGN_MOD) < BH_HH_LIGHTNING_SIGN_THRESH) {
        offset = -offset;
    }

    *out_plus = (f32)center + offset;
    *out_minus = (f32)center - offset;
}

/* Allocates a permanent glow/corona billboard and linked ground sparkle if within view frustum. */
s16 HudAnd_073(s16 pos_x, s16 pos_y, s16 pos_z, u16 radius, u8 color_r, u8 color_g, u8 color_b) {
    s16 cull_x = (s16)(s32)(gBhConstFlt_0062 * BH_HH_WORLD_SCALE);
    s16 cull_z = (s16)(s32)(gBhConstFlt_0064 * BH_HH_WORLD_SCALE);
    s32 cam_yaw = BH_HH_CAM_YAW_OFFSET - (s32)gBhState_0416;

    if (PlayerControl_021(pos_x, pos_z, (u16)((radius * 2U) & BH_HH_HALFWORD_MASK), cull_x, cull_z, cam_yaw) != 0) {
        s16 unit_idx = PlayerControl_072((u8)BH_HH_PERM_SLOT_GLOW, BH_HH_POOL_PERMANENT);

        if (unit_idx != BH_HH_UNIT_INVALID) {
            BhHudHhUnit *units = HudHh_GetUnits();
            BhHudHhUnit *unit = &units[unit_idx];
            BhHudHhGlowPayload *glow = &unit->payload.glow;
            u8 sprite_id;

            unit->scale = (s16)radius;
            glow->scale_stage = BH_HH_GLOW_STAGE_DEFAULT;
            glow->alpha = BH_HH_GLOW_ALPHA_OPAQUE;
            glow->pos_x = pos_x;
            glow->pos_y = pos_y;
            glow->pos_z = pos_z;
            glow->color_r = color_r;
            glow->color_g = color_g;
            glow->color_b = color_b;

            sprite_id = DestructiblesAnd_015(pos_x, pos_y, pos_z, BH_HH_GLOW_SPARKLE_TYPE, (u16)((s32)radius / 2));
            glow->sprite_id = sprite_id;
            DestructiblesAnd_021(sprite_id, BH_HH_GLOW_KILL_PARAM_B, BH_HH_GLOW_KILL_PARAM_B);
            DestructiblesAnd_020(glow->sprite_id, BH_HH_GLOW_KILL_PARAM_B);
        }

        return unit_idx;
    }

    return BH_HH_UNIT_INVALID;
}

/* Updates the world position of an active glow unit and its linked sparkle sprite. */
void HudAnd_074(s16 unit_idx, s16 pos_x, s16 pos_y, s16 pos_z) {
    if (unit_idx != BH_HH_UNIT_INVALID) {
        BhHudHhUnit *units = HudHh_GetUnits();
        BhHudHhGlowPayload *glow = &units[unit_idx].payload.glow;

        glow->pos_x = pos_x;
        glow->pos_y = pos_y;
        glow->pos_z = pos_z;
        DestructiblesAnd_016(glow->sprite_id, pos_x, pos_y, pos_z);
    }
}

/* Updates the radius of an active glow unit and its linked sparkle sprite. */
void HudAnd_075(s16 unit_idx, s32 radius_raw) {
    s16 radius = (s16)(radius_raw & (s32)BH_HH_HALFWORD_MASK);

    if (unit_idx != BH_HH_UNIT_INVALID) {
        BhHudHhUnit *units = HudHh_GetUnits();
        BhHudHhUnit *unit = &units[unit_idx];

        unit->scale = radius;
        DestructiblesAnd_018(unit->payload.glow.sprite_id, (s32)((radius / 2) & (s32)BH_HH_BYTE_MASK));
    }
}

/* Fades out the linked sparkle sprite and releases a glow unit back to permanent slot 7. */
void HudAnd_076(s16 unit_idx) {
    if (unit_idx != BH_HH_UNIT_INVALID) {
        BhHudHhUnit *units = HudHh_GetUnits();
        u8 sprite_id = units[unit_idx].payload.glow.sprite_id;

        DestructiblesAnd_021(sprite_id, BH_HH_GLOW_KILL_PARAM_A, BH_HH_GLOW_KILL_PARAM_B);
        DestructiblesAnd_020(sprite_id, BH_HH_GLOW_KILL_RATE);
        PlayerControl_076(unit_idx, (u8)BH_HH_PERM_SLOT_GLOW, BH_HH_POOL_PERMANENT);
    }
}

/* Renders all active glow/corona billboards in permanent slot 7 and emits terrain lighting. */
void HudAnd_077(void) {
    BhHudHhUnit *units = HudHh_GetUnits();
    void *cam_dir_raw = &gArenaWork_0352;
    const BhHudHhVec3f *cam_dir = cam_dir_raw;
    void *cam_pos_raw = &gArenaWork_0353;
    const BhHudHhVec3f *cam_pos = cam_pos_raw;
    s16 unit_idx = gArenaWork_0382;

    HudHh_EmitGfx(BH_HH_GFX_PIPESYNC, 0U);
    HudHh_EmitGfx(BH_HH_GFX_SETOTHERMODE_H_14, 0x00100000U);
    HudHh_EmitGfx(BH_HH_GFX_CLR_GEOMMODE, 0x00010000U);
    HudHh_EmitGfx(BH_HH_GFX_PIPESYNC, 0U);
    HudHh_EmitGfx(BH_HH_GFX_SET_GEOMMODE, 0x00000001U);
    HudHh_EmitGfx(BH_HH_GFX_SP_TEXTURE_ON, BH_HH_GFX_SP_TEXTURE_SCALE);
    HudHh_EmitGfx(BH_HH_GFX_SETOTHERMODE_H_0C, 0x00002000U);
    HudHh_EmitGfx(BH_HH_GFX_SETOTHERMODE_H_06, 0U);
    HudHh_EmitGfx(BH_HH_GFX_SETOTHERMODE_H_13, 0x00080000U);
    HudHh_EmitGfx(BH_HH_GFX_SETOTHERMODE_L, 0x0C1849D8U);
    HudHh_EmitGfx(BH_HH_GFX_SETOTHERMODE_H_0E, 0U);
    HudHh_EmitGfx(BH_HH_GFX_SETOTHERMODE_H_10, 0U);
    HudHh_EmitGfx(BH_HH_GFX_SETCOMBINE_GLOW_W0, BH_HH_GFX_SETCOMBINE_GLOW_W1);

    while ((unit_idx != BH_HH_UNIT_LIST_EMPTY) && (unit_idx != BH_HH_UNIT_LIST_TAIL)) {
        BhHudHhUnit *unit = &units[unit_idx];
        BhHudHhGlowPayload *glow = &unit->payload.glow;
        s16 eff_radius;
        s16 quad_scale;
        s16 scale_vec[3];

        if ((s32)glow->scale_stage < BH_HH_GLOW_STAGE_SCALE_MAX) {
            eff_radius = (s16)(((s32)unit->scale * (s32)glow->scale_stage) / 2);
        } else {
            eff_radius = unit->scale;
        }

        quad_scale = (s16)(eff_radius * BH_HH_GLOW_CULL_SCALE_MUL);
        scale_vec[0] = quad_scale;
        scale_vec[1] = quad_scale;
        scale_vec[2] = quad_scale;

        if (PlayerControl_021(
                glow->pos_x,
                glow->pos_z,
                (u16)((u32)quad_scale & BH_HH_HALFWORD_MASK),
                (s16)(s32)(gBhConstFlt_0062 * BH_HH_WORLD_SCALE),
                (s16)(s32)(gBhConstFlt_0064 * BH_HH_WORLD_SCALE),
                BH_HH_CAM_YAW_OFFSET - (s32)gBhState_0416
            ) != 0) {
            s16 pos_vec[3];
            s16 rot_vec[3];
            f32 dx;
            f32 dz;
            f32 horiz_dist;
            u32 prim_rgba;
            s16 light_xz[2];
            u8 light_rgb[3];

            pos_vec[0] = glow->pos_x;
            pos_vec[1] = glow->pos_y;
            pos_vec[2] = glow->pos_z;

            dx = (cam_pos->x * BH_HH_WORLD_SCALE) - (f32)glow->pos_x;
            dz = (cam_pos->z * BH_HH_WORLD_SCALE) - (f32)glow->pos_z;
            horiz_dist = sqrtf((dx * dx) + (dz * dz));

            rot_vec[0] = (s16)(Core_Routine_035(cam_dir->z, cam_dir->x) + 0x8000);
            rot_vec[1] = (s16)(-0x8000);
            rot_vec[2] = (s16)(BH_HH_CAM_YAW_OFFSET -
                               Core_Routine_035((cam_pos->y * BH_HH_WORLD_SCALE) - (f32)glow->pos_y, horiz_dist));

            prim_rgba = ((u32)glow->color_r << 24) |
                        ((u32)glow->color_g << 16) |
                        ((u32)glow->color_b << 8) |
                        (u32)glow->alpha;
            HudHh_EmitGfx(BH_HH_GFX_SETPRIMCOLOR, prim_rgba);

            HudHh_LoadIa8Tex32(HudHh_PtrToAddr(gRspSegment_0063) & BH_HH_K0_PHYS_MASK);

            gBhState_0024 += (s32)0x40;
            Render_Routine_003(pos_vec, rot_vec, scale_vec, HudHh_AddrToPtr((u32)gBhState_0024));
            HudHh_EmitGfx(BH_HH_GFX_MTX, (u32)gBhState_0024 & BH_HH_K0_PHYS_MASK);

            gBhState_0024 += (s32)0x40;
            HudHh_EmitGfx(BH_HH_GFX_DL, HudHh_PtrToAddr(gRspSegment_0125));
            HudHh_EmitGfx(BH_HH_GFX_POPMTX, 0U);

            gArenaWork_0412 = (s16)(gArenaWork_0412 + BH_HH_GLOW_VTX_BUDGET_STEP);

            light_rgb[0] = glow->color_r;
            light_rgb[1] = glow->color_g;
            light_rgb[2] = glow->color_b;
            light_xz[0] = glow->pos_x;
            light_xz[1] = glow->pos_z;
            TerrainCollision_112(light_xz, light_rgb, eff_radius, BH_HH_GLOW_TERRAIN_LIGHT_PARAM);
        }

        unit_idx = unit->next_unit;
    }
}

/* Creates a segmented lightning bolt effect between two 3D endpoints and returns its effect ID. */
u8 HudAnd_078(s16 start_x, s16 start_y, s16 start_z, s16 end_x, s16 end_y, s16 end_z, s16 duration) {
    /* PlayerControl_070 wraps PlayerControl_069(8) in asm; call PlayerControl_069 to read its return value. */
    u8 effect_id = PlayerControl_069(BH_HH_FX_TYPE_LIGHTNING);

    if (effect_id != BH_HH_FX_SLOT_NONE) {
        BhHudHhUnit *units = HudHh_GetUnits();
        s16 dx = (s16)(end_x - start_x);
        s16 dy = (s16)(end_y - start_y);
        s16 dz = (s16)(end_z - start_z);
        f32 dist_units = sqrtf((f32)(((s32)dx * (s32)dx) + ((s32)dy * (s32)dy) + ((s32)dz * (s32)dz))) /
                         BH_HH_LIGHTNING_STEP_DIV;
        s32 seg_count = (s32)dist_units & (s32)BH_HH_BYTE_MASK;
        s16 step_x;
        s16 step_y;
        s16 step_z;
        s32 seg_idx;

        if (seg_count < BH_HH_LIGHTNING_SEG_MIN) {
            seg_count = BH_HH_LIGHTNING_SEG_MIN;
        }
        if (seg_count >= BH_HH_LIGHTNING_SEG_LIMIT) {
            seg_count = BH_HH_LIGHTNING_SEG_MAX;
        }

        step_x = (s16)(dx / seg_count);
        step_y = (s16)(dy / seg_count);
        step_z = (s16)(dz / seg_count);

        for (seg_idx = 0; seg_idx <= seg_count; seg_idx = (seg_idx + 1) & (s32)BH_HH_BYTE_MASK) {
            /* PlayerControl_073 wraps PlayerControl_072(effect_id, 0) in asm; call PlayerControl_072 directly. */
            s16 unit_idx = PlayerControl_072(effect_id, BH_HH_POOL_DYNAMIC);
            BhHudHhLightningPayload *seg;

            if (unit_idx == BH_HH_UNIT_INVALID) {
                /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
                osSyncPrintf("EFFECTS WARNING: Failed to create lightning - could not allocate enough units\n");
                PlayerControl_068(effect_id, BH_HH_POOL_DYNAMIC);
                PlayerControl_067(effect_id);
                return BH_HH_FX_SLOT_NONE;
            }

            seg = &units[unit_idx].payload.lightning;
            seg->timer = (u8)duration;
            seg->bolt_passes = 1U;
            seg->pos_x = (s16)(start_x + (step_x * seg_idx));
            seg->pos_y = (s16)(start_y + (step_y * seg_idx));
            seg->pos_z = (s16)(start_z + (step_z * seg_idx));
        }
    }

    return effect_id;
}

/* Sets the bolt pass count stored on the head unit of a lightning effect. */
void HudAnd_079(s32 effect_id_raw, u8 bolt_passes) {
    BhHudHhEffectSlot *effects = HudHh_GetEffects();
    BhHudHhUnit *units = HudHh_GetUnits();
    u8 effect_id = (u8)(effect_id_raw & (s32)BH_HH_BYTE_MASK);
    s16 head_idx = effects[effect_id].head_unit;

    units[head_idx].payload.lightning.bolt_passes = bolt_passes;
}

/* Frees an active lightning effect if valid, or logs a retail debug warning otherwise. */
void HudAnd_080(u8 effect_id, s32 unused_arg) {
    BhHudHhEffectSlot *effects = HudHh_GetEffects();

    (void)unused_arg;

    if ((effect_id != BH_HH_FX_SLOT_NONE) && (effects[effect_id].effect_type == BH_HH_FX_TYPE_LIGHTNING)) {
        PlayerControl_068(effect_id, BH_HH_POOL_DYNAMIC);
        PlayerControl_067(effect_id);
        return;
    }

    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
    osSyncPrintf("EFFECTS WARNING : You have tried to kill a lightning effect which doesn't exist.\n");
}

/* Ticks the lifetime of a lightning effect and emits terrain strip lighting and sound. */
void HudAnd_081(u8 effect_id) {
    BhHudHhEffectSlot *effects = HudHh_GetEffects();
    BhHudHhUnit *units = HudHh_GetUnits();
    BhHudHhEffectSlot *effect = &effects[effect_id];
    s16 unit_idx = effect->head_unit;
    BhHudHhLightningPayload *head_seg;
    BhHudHhLightningPayload *tail_seg;
    s16 head_xz[2];
    s16 tail_xz[2];
    u8 light_rgb[3];

    if ((unit_idx == BH_HH_UNIT_LIST_TAIL) || (unit_idx == BH_HH_UNIT_LIST_EMPTY)) {
        PlayerControl_068(effect_id, BH_HH_POOL_DYNAMIC);
        PlayerControl_067(effect_id);
        return;
    }

    while ((unit_idx != BH_HH_UNIT_LIST_TAIL) && (unit_idx != BH_HH_UNIT_LIST_EMPTY)) {
        BhHudHhUnit *unit = &units[unit_idx];
        BhHudHhLightningPayload *seg = &unit->payload.lightning;

        if (seg->timer != BH_HH_LIGHTNING_TIMER_INF) {
            if (seg->timer == 0U) {
                PlayerControl_068(effect_id, BH_HH_POOL_DYNAMIC);
                PlayerControl_067(effect_id);
                return;
            }
            seg->timer = (u8)(seg->timer - 1U);
        }

        unit_idx = unit->next_unit;
    }

    head_seg = &units[effect->head_unit].payload.lightning;
    tail_seg = &units[effect->tail_unit].payload.lightning;

    light_rgb[0] = BH_HH_LIGHTNING_LIGHT_RGB;
    light_rgb[1] = BH_HH_LIGHTNING_LIGHT_RGB;
    light_rgb[2] = BH_HH_LIGHTNING_LIGHT_RGB;
    head_xz[0] = head_seg->pos_x;
    head_xz[1] = head_seg->pos_z;
    tail_xz[0] = tail_seg->pos_x;
    tail_xz[1] = tail_seg->pos_z;

    TerrainCollision_111(head_xz, tail_xz, light_rgb);
    WaveAnd_061(head_seg->pos_x, head_seg->pos_y, head_seg->pos_z, BH_HH_LIGHTNING_WAVE_KIND, (s16)effect_id);
}

/* Renders jagged textured lightning bolt ribbon quads for all bolt passes of an effect. */
void HudAnd_082(u8 effect_id) {
    BhHudHhEffectSlot *effects = HudHh_GetEffects();
    BhHudHhUnit *units = HudHh_GetUnits();
    BhHudHhEffectSlot *effect = &effects[effect_id];
    s16 head_idx = effect->head_unit;
    s32 tint_mode;
    u8 color_r;
    u8 color_g;
    u8 color_b;
    s32 pass_count = 1;
    f32 x_plus = 0.0f;
    f32 x_minus = 0.0f;
    f32 y_plus = 0.0f;
    f32 y_minus = 0.0f;
    f32 z_plus = 0.0f;
    f32 z_minus = 0.0f;

    HudHh_EmitGfx(BH_HH_GFX_PIPESYNC, 0U);
    HudHh_EmitGfx(BH_HH_GFX_SETCOMBINE_BOLT_W0, BH_HH_GFX_SETCOMBINE_BOLT_W1);
    HudHh_EmitGfx(BH_HH_GFX_PIPESYNC, 0U);

    tint_mode = (Core_Routine_037() % BH_HH_LIGHTNING_TINT_MOD) & (s32)BH_HH_BYTE_MASK;
    switch (tint_mode) {
    case BH_HH_BOLT_TINT_GREEN:
        color_r = BH_HH_LIGHTNING_COLOR_DIM;
        color_g = BH_HH_LIGHTNING_COLOR_FULL;
        color_b = BH_HH_LIGHTNING_COLOR_DIM;
        break;
    case BH_HH_BOLT_TINT_BLUE:
        color_r = BH_HH_LIGHTNING_COLOR_DIM;
        color_g = BH_HH_LIGHTNING_COLOR_DIM;
        color_b = BH_HH_LIGHTNING_COLOR_FULL;
        break;
    default:
        color_r = BH_HH_LIGHTNING_COLOR_FULL;
        color_g = BH_HH_LIGHTNING_COLOR_FULL;
        color_b = BH_HH_LIGHTNING_COLOR_FULL;
        break;
    }

    if ((head_idx != BH_HH_UNIT_LIST_TAIL) && (head_idx != BH_HH_UNIT_LIST_EMPTY)) {
        pass_count = (s32)units[head_idx].payload.lightning.bolt_passes;
    }

    pass_count -= 1;
    if (pass_count != 0) {
        do {
            s16 cur_idx = effect->head_unit;

            if ((cur_idx != BH_HH_UNIT_LIST_TAIL) && (cur_idx != BH_HH_UNIT_LIST_EMPTY)) {
                BhHudHhLightningPayload *head_seg = &units[cur_idx].payload.lightning;

                HudHh_JitterCoordPair(head_seg->pos_x, &x_plus, &x_minus);
                HudHh_JitterCoordPair(head_seg->pos_y, &y_plus, &y_minus);
                HudHh_JitterCoordPair(head_seg->pos_z, &z_plus, &z_minus);
            }

            while ((cur_idx != BH_HH_UNIT_LIST_TAIL) && (cur_idx != BH_HH_UNIT_LIST_EMPTY)) {
                s16 next_idx = units[cur_idx].next_unit;

                if (next_idx != BH_HH_UNIT_LIST_TAIL) {
                    BhHudHhLightningPayload *next_seg = &units[next_idx].payload.lightning;
                    u32 tex_offset = (u32)(Core_Routine_037() % BH_HH_LIGHTNING_TEX_COUNT) << BH_HH_LIGHTNING_TEX_SHIFT;
                    u32 tex_phys = (HudHh_PtrToAddr(gRspSegment_0033) + tex_offset) & BH_HH_K0_PHYS_MASK;
                    f32 next_x_plus;
                    f32 next_x_minus;
                    f32 next_y_plus;
                    f32 next_y_minus;
                    f32 next_z_plus;
                    f32 next_z_minus;

                    HudHh_EmitGfx(BH_HH_GFX_PIPESYNC, 0U);
                    HudHh_LoadIa8Tex32(tex_phys);

                    HudHh_EmitVtx(
                        (s16)(s32)x_plus,
                        (s16)(s32)y_plus,
                        (s16)(s32)z_plus,
                        0,
                        0,
                        color_r,
                        color_g,
                        color_b,
                        BH_HH_LIGHTNING_COLOR_FULL
                    );
                    HudHh_EmitVtx(
                        (s16)(s32)x_minus,
                        (s16)(s32)y_minus,
                        (s16)(s32)z_minus,
                        0,
                        BH_HH_LIGHTNING_QUAD_TC_MAX,
                        color_r,
                        color_g,
                        color_b,
                        BH_HH_LIGHTNING_COLOR_FULL
                    );

                    HudHh_JitterCoordPair(next_seg->pos_x, &next_x_plus, &next_x_minus);
                    HudHh_JitterCoordPair(next_seg->pos_y, &next_y_plus, &next_y_minus);
                    HudHh_JitterCoordPair(next_seg->pos_z, &next_z_plus, &next_z_minus);

                    HudHh_EmitVtx(
                        (s16)(s32)next_x_plus,
                        (s16)(s32)next_y_plus,
                        (s16)(s32)next_z_plus,
                        BH_HH_LIGHTNING_QUAD_TC_MAX,
                        BH_HH_LIGHTNING_QUAD_TC_MAX,
                        color_r,
                        color_g,
                        color_b,
                        BH_HH_LIGHTNING_COLOR_FULL
                    );
                    HudHh_EmitVtx(
                        (s16)(s32)next_x_minus,
                        (s16)(s32)next_y_minus,
                        (s16)(s32)next_z_minus,
                        BH_HH_LIGHTNING_QUAD_TC_MAX,
                        0,
                        color_r,
                        color_g,
                        color_b,
                        BH_HH_LIGHTNING_COLOR_FULL
                    );

                    x_plus = next_x_minus;
                    y_plus = next_y_minus;
                    z_plus = next_z_minus;
                    x_minus = next_x_plus;
                    y_minus = next_y_plus;
                    z_minus = next_z_plus;

                    HudHh_EmitGfx(BH_HH_GFX_VTX_4, (gBhState_0040 - 0x40U) & BH_HH_K0_PHYS_MASK);
                    HudHh_EmitGfx(BH_HH_GFX_TRI2, BH_HH_GFX_TRI2_QUAD_W1);

                    gArenaWork_0412 = (s16)(gArenaWork_0412 + BH_HH_LIGHTNING_QUAD_VTX_COUNT);
                }

                cur_idx = next_idx;
            }

            pass_count -= 1;
        } while (pass_count != 0);
    }
}

/* Allocates and initializes a 2-unit energy column / beam effect in permanent slot 0x0B. */
s16 HudAnd_083(
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s16 height,
    s16 radius_x,
    s16 radius_z,
    s16 owner_id,
    u8 style
) {
    s16 head_idx = PlayerControl_075((u8)BH_HH_PERM_SLOT_BEAM, BH_HH_POOL_PERMANENT);

    if (head_idx != BH_HH_UNIT_INVALID) {
        BhHudHhUnit *units = HudHh_GetUnits();
        BhHudHhUnit *head_unit = &units[head_idx];
        BhHudHhBeamHeadPayload *head = &head_unit->payload.beam_head;
        BhHudHhUnit *ext_unit = &units[head_unit->next_unit];
        BhHudHhBeamExtPayload *ext = &ext_unit->payload.beam_ext;
        s32 panel_idx;

        head_unit->scale = height;
        head->alpha = BH_HH_BEAM_ALPHA_INIT;
        head->damage_active = 0U;
        head->pos_x = pos_x;
        head->pos_y = pos_y;
        head->pos_z = pos_z;
        head->owner_id = owner_id;
        head->style = style;

        ext_unit->scale = 0;
        ext->radius_x = radius_x;
        ext->radius_z = radius_z;

        for (panel_idx = 0; panel_idx < BH_HH_BEAM_PANEL_COUNT; panel_idx++) {
            ext->panel_frames[panel_idx] = (u8)(Core_Routine_037() % BH_HH_BEAM_PANEL_FRAME_MOD);
        }
    }

    return head_idx;
}

/* Enables collision damage on an active energy column / beam effect unit. */
void HudAnd_084(s16 unit_idx) {
    BhHudHhUnit *units = HudHh_GetUnits();

    units[unit_idx].payload.beam_head.damage_active = 1U;
}
