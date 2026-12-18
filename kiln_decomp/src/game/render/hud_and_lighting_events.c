/* Fireball trail, rising water droplet, and timed model attachment effect updating and rendering. */
#include "game_api.h"
#include "render/hud_and_lighting_events.h"

STATIC_ASSERT(sizeof(BhHleGfxCmd) == 0x08, "BhHleGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhHleVtx) == 0x10, "BhHleVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhHleUnitPayload) == 0x14, "BhHleUnitPayload must be 20 bytes");
STATIC_ASSERT(sizeof(BhHleEffectUnit) == 0x1C, "BhHleEffectUnit must be 28 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *BhHle_AddrToPtr(u32 addr) {
    BhHleAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without casts. */
static u32 BhHle_PtrToAddr(void *ptr) {
    BhHleAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base pointer to the 0x1C-byte shared effect unit pool at gArenaWork_0024. */
static BhHleEffectUnit *BhHle_GetUnits(void) {
    void *raw = &gArenaWork_0024;

    return raw;
}

/* Returns the base pointer to the fireball vertex color palette at gGameData_0226. */
static const BhHleFireballPalette *BhHle_GetFireballPalette(void) {
    void *raw = &gGameData_0226;

    return raw;
}

/* Returns whether a unit index represents a valid active entry in an effect chain. */
static s32 BhHle_IsChainValid(s16 unit_idx) {
    return (unit_idx != BH_HLE_UNIT_LIST_TAIL) && (unit_idx != BH_HLE_UNIT_LIST_EMPTY);
}

/* Appends one 8-byte RSP/RDP display list command pair into gBhState_0023. */
static void BhHle_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhHle_AddrToPtr(gBhState_0023);
    BhHleGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhHleGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Allocates vertex storage from gBhState_0040 and returns a pointer to count vertices. */
static BhHleVtx *BhHle_AllocVtx(s32 count) {
    void *vtx_raw = BhHle_AddrToPtr(gBhState_0040);

    gBhState_0040 += (u32)(count * (s32)sizeof(BhHleVtx));
    return vtx_raw;
}

/* Populates a single F3DEX textured/colored vertex entry. */
static void BhHle_WriteVtx(
    BhHleVtx *dst,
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

/* Releases an active fireball trail effect unit back to the permanent pool. */
void HudAnd_121(s16 unit_idx) {
    if (unit_idx == BH_HLE_UNIT_INVALID) {
        osSyncPrintf("DYNAMIC EFFECTS : Tried to kill fire ball effect which does not exist!\n");
        return;
    }
    PlayerControl_076(unit_idx, BH_HLE_SLOT_FIREBALL, BH_HLE_POOL_PERMANENT);
}

/* Updates an active fireball trail effect position while preserving its previous position. */
void HudAnd_122(s16 pos_x, s16 pos_y, s16 pos_z, s16 unit_idx) {
    BhHleEffectUnit *units = BhHle_GetUnits();
    BhHleEffectUnit *unit;
    BhHleFireballPayload *fb;

    if (unit_idx == BH_HLE_UNIT_INVALID) {
        osSyncPrintf("DYNAMIC EFFECTS : Tried to update fire ball effect which does not exist!\n");
        return;
    }

    unit = &units[unit_idx];
    if ((unit->flags & BH_HLE_UNIT_FLAG_ACTIVE) == 0U) {
        osSyncPrintf("DYNAMIC EFFECTS : Tried to update fire ball effect which does not exist!\n");
        return;
    }

    fb = &unit->payload.fireball;
    fb->prev_x = fb->pos_x;
    fb->prev_y = fb->pos_y;
    fb->prev_z = fb->pos_z;
    fb->pos_x = pos_x;
    fb->pos_y = pos_y;
    fb->pos_z = pos_z;
}

/* Emits smoke trails and wave disturbances for all active fireball effects. */
void HudAnd_123(void) {
    BhHleEffectUnit *units = BhHle_GetUnits();
    s16 unit_idx = gArenaWork_0393;

    if (!BhHle_IsChainValid(unit_idx)) {
        PlayerControl_068(BH_HLE_SLOT_FIREBALL, BH_HLE_POOL_PERMANENT);
        return;
    }

    while (BhHle_IsChainValid(unit_idx)) {
        BhHleEffectUnit *unit = &units[unit_idx];
        BhHleFireballPayload *fb = &unit->payload.fireball;

        PlayerControl_079(fb->pos_x, fb->pos_y, fb->pos_z, fb->trail_effect_id, 0U);
        WaveAnd_061(fb->pos_x, fb->pos_y, fb->pos_z, BH_HLE_FIREBALL_WAVE_TYPE, unit_idx);
        unit_idx = unit->next_unit;
    }
}

/* Renders crossed flame quads and inner flare pyramids for all active fireball effects. */
void HudAnd_124(void) {
    BhHleEffectUnit *units = BhHle_GetUnits();
    const BhHleFireballPalette *palette = BhHle_GetFireballPalette();
    s16 unit_idx = gArenaWork_0393;
    u32 tex_offset = (u32)((Core_Routine_037() % BH_HLE_FIREBALL_TEX_VARIANTS) << BH_HLE_FIREBALL_TEX_SHIFT);
    u32 tex_phys = BhHle_PtrToAddr(&gRspSegment_0022[tex_offset]) & BH_HLE_K0_PHYS_MASK;

    BhHle_EmitGfxCmd(BH_HLE_DL_PIPESYNC, 0U);
    BhHle_EmitGfxCmd(BH_HLE_DL_COMBINE_FIRE_W0, BH_HLE_DL_COMBINE_FIRE_W1);
    BhHle_EmitGfxCmd(BH_HLE_DL_PIPESYNC, 0U);
    BhHle_EmitGfxCmd(BH_HLE_DL_PIPESYNC, 0U);
    BhHle_EmitGfxCmd(BH_HLE_DL_SETTIMG_IA8, tex_phys);
    BhHle_EmitGfxCmd(BH_HLE_DL_SETTILE_LOAD, BH_HLE_DL_SETTILE_LOAD_W1);
    BhHle_EmitGfxCmd(BH_HLE_DL_LOADSYNC, 0U);
    BhHle_EmitGfxCmd(BH_HLE_DL_LOADBLOCK, BH_HLE_DL_LOADBLOCK_32X32);
    BhHle_EmitGfxCmd(BH_HLE_DL_PIPESYNC, 0U);
    BhHle_EmitGfxCmd(BH_HLE_DL_SETTILE_DRAW_32, BH_HLE_DL_SETTILE_DRAW_W1);
    BhHle_EmitGfxCmd(BH_HLE_DL_SETTILESIZE, BH_HLE_DL_SETTILESIZE_32X32);
    BhHle_EmitGfxCmd(BH_HLE_DL_PIPESYNC, 0U);

    while (BhHle_IsChainValid(unit_idx)) {
        BhHleEffectUnit *unit = &units[unit_idx];
        BhHleFireballPayload *fb = &unit->payload.fireball;
        Vec3f dir;
        s16 scale = unit->scale;

        dir.x = (f32)(fb->pos_x - fb->prev_x);
        dir.y = (f32)(fb->pos_y - fb->prev_y);
        dir.z = (f32)(fb->pos_z - fb->prev_z);

        if ((dir.x != 0.0f) || (dir.y != 0.0f) || (dir.z != 0.0f)) {
            s16 half_dx;
            s16 half_dz;
            s32 half_y;
            s16 tip_x;
            s16 tip_y;
            s16 tip_z;
            s16 q_tip_xp;
            s16 q_tip_xm;
            s16 q_tip_yp;
            s16 q_tip_ym;
            s16 q_tip_zm;
            s16 q_tip_zp;
            s16 core_x;
            s16 core_y;
            s16 core_z;
            s16 core_dx;
            s16 core_dz;
            s32 core_dy;
            s16 c_xp;
            s16 c_xm;
            s16 c_yp;
            s16 c_ym;
            s16 c_zm;
            s16 c_zp;
            BhHleVtx *vtx;

            PlayerControl_059(&dir.x, &dir.x);
            PlayerControl_063((f32)scale, &dir.x, &dir.x);

            half_dx = (s16)(s32)(dir.z / BH_HLE_FIREBALL_HALF_DIV);
            half_dz = (s16)(s32)(dir.x / BH_HLE_FIREBALL_HALF_DIV);
            half_y = (s32)scale / 2;

            tip_x = (s16)(fb->pos_x + (s32)(dir.x * BH_HLE_FIREBALL_LENGTH_MULT));
            tip_y = (s16)(fb->pos_y + (s32)(dir.y * BH_HLE_FIREBALL_LENGTH_MULT));
            tip_z = (s16)(fb->pos_z + (s32)(dir.z * BH_HLE_FIREBALL_LENGTH_MULT));

            q_tip_xp = (s16)(tip_x + half_dx);
            q_tip_xm = (s16)(tip_x - half_dx);
            q_tip_yp = (s16)(tip_y + half_y);
            q_tip_ym = (s16)(tip_y - half_y);
            q_tip_zm = (s16)(tip_z - half_dz);
            q_tip_zp = (s16)(tip_z + half_dz);

            /* First flame ribbon quad. */
            vtx = BhHle_AllocVtx(4);
            BhHle_WriteVtx(
                &vtx[0], (s16)(fb->pos_x + half_dx), (s16)(fb->pos_y + half_y), (s16)(fb->pos_z - half_dz),
                0, 0, palette->base_r, palette->base_g, palette->base_b, BH_HLE_FIREBALL_BASE_ALPHA);
            BhHle_WriteVtx(
                &vtx[1], (s16)(fb->pos_x - half_dx), (s16)(fb->pos_y - half_y), (s16)(fb->pos_z + half_dz),
                BH_HLE_FIREBALL_TC_MAX, 0, palette->base_r, palette->base_g, palette->base_b, BH_HLE_FIREBALL_BASE_ALPHA);
            BhHle_WriteVtx(
                &vtx[2], q_tip_xp, q_tip_yp, q_tip_zm,
                0, BH_HLE_FIREBALL_TC_MAX, palette->tip_r, palette->tip_g, palette->tip_b, BH_HLE_FIREBALL_TIP_ALPHA);
            BhHle_WriteVtx(
                &vtx[3], q_tip_xm, q_tip_ym, q_tip_zp,
                BH_HLE_FIREBALL_TC_MAX, BH_HLE_FIREBALL_TC_MAX,
                palette->tip_r, palette->tip_g, palette->tip_b, BH_HLE_FIREBALL_TIP_ALPHA);

            BhHle_EmitGfxCmd(BH_HLE_DL_VTX_4, BhHle_PtrToAddr(vtx) & BH_HLE_K0_PHYS_MASK);
            BhHle_EmitGfxCmd(BH_HLE_DL_TRI2_FIRE, BH_HLE_DL_TRI2_FIRE_W1);
            BhHle_EmitGfxCmd(BH_HLE_DL_PIPESYNC, 0U);

            /* Second perpendicular flame ribbon quad. */
            vtx = BhHle_AllocVtx(4);
            BhHle_WriteVtx(
                &vtx[0], (s16)(fb->pos_x + half_dx), (s16)(fb->pos_y - half_y), (s16)(fb->pos_z - half_dz),
                0, 0, palette->base_r, palette->base_g, palette->base_b, BH_HLE_FIREBALL_BASE_ALPHA);
            BhHle_WriteVtx(
                &vtx[1], (s16)(fb->pos_x - half_dx), (s16)(fb->pos_y + half_y), (s16)(fb->pos_z + half_dz),
                BH_HLE_FIREBALL_TC_MAX, 0, palette->base_r, palette->base_g, palette->base_b, BH_HLE_FIREBALL_BASE_ALPHA);
            BhHle_WriteVtx(
                &vtx[2], q_tip_xp, q_tip_ym, q_tip_zm,
                0, BH_HLE_FIREBALL_TC_MAX, palette->tip_r, palette->tip_g, palette->tip_b, BH_HLE_FIREBALL_TIP_ALPHA);
            BhHle_WriteVtx(
                &vtx[3], q_tip_xm, q_tip_yp, q_tip_zp,
                BH_HLE_FIREBALL_TC_MAX, BH_HLE_FIREBALL_TC_MAX,
                palette->tip_r, palette->tip_g, palette->tip_b, BH_HLE_FIREBALL_TIP_ALPHA);

            BhHle_EmitGfxCmd(BH_HLE_DL_VTX_4, BhHle_PtrToAddr(vtx) & BH_HLE_K0_PHYS_MASK);
            BhHle_EmitGfxCmd(BH_HLE_DL_TRI2_FIRE, BH_HLE_DL_TRI2_FIRE_W1);

            /* Inner core 5-vertex pyramid flare. */
            core_x = (s16)(fb->pos_x + (s32)((f64)dir.x * BH_HLE_FIREBALL_CORE_MULT));
            core_y = (s16)(fb->pos_y + (s32)((f64)dir.y * BH_HLE_FIREBALL_CORE_MULT));
            core_z = (s16)(fb->pos_z + (s32)((f64)dir.z * BH_HLE_FIREBALL_CORE_MULT));
            core_dx = (s16)(s32)(dir.z / BH_HLE_FIREBALL_CORE_DIV);
            core_dz = (s16)(s32)(dir.x / BH_HLE_FIREBALL_CORE_DIV);
            core_dy = (s32)scale / 3;

            c_xp = (s16)(core_x + core_dx);
            c_xm = (s16)(core_x - core_dx);
            c_yp = (s16)(core_y + core_dy);
            c_ym = (s16)(core_y - core_dy);
            c_zm = (s16)(core_z - core_dz);
            c_zp = (s16)(core_z + core_dz);

            vtx = BhHle_AllocVtx(5);
            BhHle_WriteVtx(
                &vtx[0], c_xp, c_yp, c_zm,
                0, BH_HLE_FIREBALL_TC_MAX, palette->tip_r, palette->tip_g, palette->tip_b, BH_HLE_FIREBALL_CORE_ALPHA);
            BhHle_WriteVtx(
                &vtx[1], c_xp, c_ym, c_zm,
                BH_HLE_FIREBALL_TC_MAX, BH_HLE_FIREBALL_TC_MAX,
                palette->tip_r, palette->tip_g, palette->tip_b, BH_HLE_FIREBALL_CORE_ALPHA);
            BhHle_WriteVtx(
                &vtx[2], c_xm, c_yp, c_zp,
                0, BH_HLE_FIREBALL_TC_MAX, palette->tip_r, palette->tip_g, palette->tip_b, BH_HLE_FIREBALL_CORE_ALPHA);
            BhHle_WriteVtx(
                &vtx[3], c_xm, c_ym, c_zp,
                BH_HLE_FIREBALL_TC_MAX, BH_HLE_FIREBALL_TC_MAX,
                palette->tip_r, palette->tip_g, palette->tip_b, BH_HLE_FIREBALL_CORE_ALPHA);
            BhHle_WriteVtx(
                &vtx[4], core_x, core_y, core_z,
                BH_HLE_FIREBALL_TC_MID, 0, palette->tip_r, palette->tip_g, palette->tip_b, BH_HLE_FIREBALL_TIP_ALPHA);

            BhHle_EmitGfxCmd(BH_HLE_DL_VTX_5, BhHle_PtrToAddr(vtx) & BH_HLE_K0_PHYS_MASK);
            BhHle_EmitGfxCmd(BH_HLE_DL_TRI1, BH_HLE_DL_TRI1_CORE_0);
            BhHle_EmitGfxCmd(BH_HLE_DL_TRI1, BH_HLE_DL_TRI1_CORE_1);
            BhHle_EmitGfxCmd(BH_HLE_DL_TRI1, BH_HLE_DL_TRI1_CORE_2);
            BhHle_EmitGfxCmd(BH_HLE_DL_TRI1, BH_HLE_DL_TRI1_CORE_3);

            gArenaWork_0412 = (s16)(gArenaWork_0412 + BH_HLE_FIREBALL_VTX_STEP);
        }

        unit_idx = unit->next_unit;
    }
}

/* Spawns a rising underwater droplet / bubble effect with randomized drift velocity. */
void HudAnd_125(s16 pos_x, s16 pos_y, s16 pos_z) {
    s16 unit_idx = PlayerControl_072(BH_HLE_SLOT_DROPLET, BH_HLE_POOL_PERMANENT);

    if (unit_idx != BH_HLE_UNIT_INVALID) {
        BhHleEffectUnit *units = BhHle_GetUnits();
        BhHleEffectUnit *unit = &units[unit_idx];
        BhHleDropletPayload *drop = &unit->payload.droplet;

        unit->scale = (s16)((Core_Routine_037() % BH_HLE_DROPLET_SCALE_MOD) + 1);
        drop->pos_x = pos_x;
        drop->pos_y = pos_y;
        drop->pos_z = pos_z;
        drop->vel_x = (s8)((Core_Routine_037() % BH_HLE_DROPLET_VEL_MOD) - BH_HLE_DROPLET_VEL_XZ_BIAS);
        drop->vel_y = (s8)((Core_Routine_037() % BH_HLE_DROPLET_VEL_MOD) + BH_HLE_DROPLET_VEL_Y_BIAS);
        drop->vel_z = (s8)((Core_Routine_037() % BH_HLE_DROPLET_VEL_MOD) - BH_HLE_DROPLET_VEL_XZ_BIAS);
        WaveAnd_060(pos_x, pos_y, pos_z, BH_HLE_DROPLET_WAVE_SFX);
    }
}

/* Advances rising underwater droplet positions and retires droplets that reach the water surface. */
void HudAnd_126(void) {
    BhHleEffectUnit *units = BhHle_GetUnits();
    s16 unit_idx = gArenaWork_0394;

    if (!BhHle_IsChainValid(unit_idx)) {
        PlayerControl_068(BH_HLE_SLOT_DROPLET, BH_HLE_POOL_PERMANENT);
        return;
    }

    while (BhHle_IsChainValid(unit_idx)) {
        BhHleEffectUnit *unit = &units[unit_idx];
        BhHleDropletPayload *drop = &unit->payload.droplet;
        s16 next_idx;

        drop->pos_x = (s16)((drop->pos_x + drop->vel_x + (Core_Routine_037() % BH_HLE_DROPLET_JITTER_MOD)) -
                            BH_HLE_DROPLET_JITTER_BIAS);
        drop->pos_y = (s16)((drop->pos_y + drop->vel_y + (Core_Routine_037() % BH_HLE_DROPLET_JITTER_MOD)) -
                            BH_HLE_DROPLET_JITTER_BIAS);
        drop->pos_z = (s16)((drop->pos_z + drop->vel_z + (Core_Routine_037() % BH_HLE_DROPLET_JITTER_MOD)) -
                            BH_HLE_DROPLET_JITTER_BIAS);

        next_idx = unit->next_unit;
        if ((s32)drop->pos_y >= gArenaWork_0009) {
            PlayerControl_076(unit_idx, BH_HLE_SLOT_DROPLET, BH_HLE_POOL_PERMANENT);
        }
        unit_idx = next_idx;
    }
}

/* Renders billboarded 16x16 IA8 sprites for all active rising water droplets. */
void HudAnd_127(void) {
    BhHleEffectUnit *units = BhHle_GetUnits();
    s16 unit_idx = gArenaWork_0394;
    u32 tex_phys = BhHle_PtrToAddr(gRspSegment_0058) & BH_HLE_K0_PHYS_MASK;

    BhHle_EmitGfxCmd(BH_HLE_DL_PIPESYNC, 0U);
    BhHle_EmitGfxCmd(BH_HLE_DL_SETPRIMCOLOR, BH_HLE_DL_DROPLET_PRIM_RGBA);
    BhHle_EmitGfxCmd(BH_HLE_DL_COMBINE_DROP_W0, BH_HLE_DL_COMBINE_DROP_W1);
    BhHle_EmitGfxCmd(BH_HLE_DL_SETTIMG_IA8, tex_phys);
    BhHle_EmitGfxCmd(BH_HLE_DL_SETTILE_LOAD, BH_HLE_DL_SETTILE_LOAD_W1);
    BhHle_EmitGfxCmd(BH_HLE_DL_LOADSYNC, 0U);
    BhHle_EmitGfxCmd(BH_HLE_DL_LOADBLOCK, BH_HLE_DL_LOADBLOCK_16X16);
    BhHle_EmitGfxCmd(BH_HLE_DL_PIPESYNC, 0U);
    BhHle_EmitGfxCmd(BH_HLE_DL_SETTILE_DRAW_16, BH_HLE_DL_SETTILE_DRAW_W1);
    BhHle_EmitGfxCmd(BH_HLE_DL_SETTILESIZE, BH_HLE_DL_SETTILESIZE_16X16);
    BhHle_EmitGfxCmd(BH_HLE_DL_PIPESYNC, 0U);

    gArenaWork_0357 = BhHle_PtrToAddr(&gArenaWork_0348);
    gArenaWork_0359 = BH_HLE_DROPLET_SPRITE_SIZE;
    gArenaWork_0360 = BH_HLE_DROPLET_SPRITE_SIZE;
    gArenaWork_0358 = BH_HLE_DROPLET_SPRITE_ALPHA;

    while (BhHle_IsChainValid(unit_idx)) {
        BhHleEffectUnit *unit = &units[unit_idx];
        BhHleDropletPayload *drop = &unit->payload.droplet;

        gBhConstFlt_0103 = (f32)drop->pos_x;
        gBhConstFlt_0104 = (f32)drop->pos_y;
        gBhConstFlt_0105 = (f32)drop->pos_z;
        gBhConstFlt_0106 = (f32)unit->scale;
        DestructiblesAnd_006();

        gArenaWork_0412 = (s16)(gArenaWork_0412 + BH_HLE_DROPLET_VTX_STEP);
        unit_idx = unit->next_unit;
    }
}

/* Allocates and initializes a 2-unit timed model effect with display list pointer, transform, and lifetime. */
s16 HudAnd_128(
    void *gfx_ptr,
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s16 rot_x,
    s16 rot_y,
    s16 rot_z,
    s16 timer
) {
    s16 head_idx = PlayerControl_075(BH_HLE_SLOT_TIMED_MODEL, BH_HLE_POOL_PERMANENT);

    if (head_idx != BH_HLE_UNIT_INVALID) {
        BhHleEffectUnit *units = BhHle_GetUnits();
        BhHleEffectUnit *head = &units[head_idx];
        BhHleEffectUnit *tail = &units[head->next_unit];

        head->payload.timed_head.gfx_addr = BhHle_PtrToAddr(gfx_ptr);
        head->payload.timed_head.timer = (s32)timer;

        tail->payload.timed_tail.pos_x = pos_x;
        tail->payload.timed_tail.pos_y = pos_y;
        tail->payload.timed_tail.pos_z = pos_z;
        tail->payload.timed_tail.rot_x = rot_x;
        tail->payload.timed_tail.rot_y = rot_y;
        tail->payload.timed_tail.rot_z = rot_z;
    }

    return head_idx;
}

/* Counts down lifetimes for active timed model effects and frees expired pairs. */
void HudAnd_129(void) {
    BhHleEffectUnit *units = BhHle_GetUnits();
    s16 unit_idx = gArenaWork_0395;

    if (!BhHle_IsChainValid(unit_idx)) {
        PlayerControl_068(BH_HLE_SLOT_TIMED_MODEL, BH_HLE_POOL_PERMANENT);
        return;
    }

    while (BhHle_IsChainValid(unit_idx)) {
        BhHleEffectUnit *head = &units[unit_idx];
        BhHleEffectUnit *tail = &units[head->next_unit];
        s16 next_idx = tail->next_unit;

        if (head->payload.timed_head.timer != 0) {
            head->payload.timed_head.timer -= 1;
        } else {
            PlayerControl_078(unit_idx, (s8)BH_HLE_SLOT_TIMED_MODEL, BH_HLE_POOL_PERMANENT);
        }

        unit_idx = next_idx;
    }
}

/* Updates the world position of an active timed model effect's transform tail unit. */
void HudAnd_130(s16 unit_idx, s16 pos_x, s16 pos_y, s16 pos_z) {
    BhHleEffectUnit *units = BhHle_GetUnits();
    BhHleEffectUnit *tail = &units[units[unit_idx].next_unit];

    tail->payload.timed_tail.pos_x = pos_x;
    tail->payload.timed_tail.pos_y = pos_y;
    tail->payload.timed_tail.pos_z = pos_z;
}

/* Updates the rotation angles of an active timed model effect's transform tail unit. */
void HudAnd_131(s16 unit_idx, s16 rot_x, s16 rot_y, s16 rot_z) {
    BhHleEffectUnit *units = BhHle_GetUnits();
    BhHleEffectUnit *tail = &units[units[unit_idx].next_unit];

    tail->payload.timed_tail.rot_x = rot_x;
    tail->payload.timed_tail.rot_y = rot_y;
    tail->payload.timed_tail.rot_z = rot_z;
}

/* Releases an active 2-unit timed model effect pair back to the permanent pool. */
void HudAnd_132(s16 unit_idx) {
    if (unit_idx != BH_HLE_UNIT_INVALID) {
        PlayerControl_078(unit_idx, (s8)BH_HLE_SLOT_TIMED_MODEL, BH_HLE_POOL_PERMANENT);
    }
}
