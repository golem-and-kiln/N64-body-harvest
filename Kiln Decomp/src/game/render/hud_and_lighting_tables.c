/* Nuke explosion layer sequencing, terrain flash lighting, and mini photon effect rendering. */
#include "game_api.h"
#include "render/hud_and_lighting_tables.h"

STATIC_ASSERT(sizeof(BhHudTblGfxCmd) == 0x08, "BhHudTblGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhHudTblVtx) == 0x10, "BhHudTblVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhHudTblEffectSlot) == 0x0C, "BhHudTblEffectSlot must be 12 bytes");
STATIC_ASSERT(sizeof(BhHudTblNukeKeyframe) == 0x14, "BhHudTblNukeKeyframe must be 20 bytes");
STATIC_ASSERT(sizeof(BhHudTblNukeLayer) == 0x20, "BhHudTblNukeLayer must be 32 bytes");
STATIC_ASSERT(sizeof(BhHudTblUnitPayload) == 0x14, "BhHudTblUnitPayload must be 20 bytes");
STATIC_ASSERT(sizeof(BhHudTblUnit) == 0x1C, "BhHudTblUnit must be 28 bytes");
STATIC_ASSERT(sizeof(BhHudTblBillboardBasis) == 0x18, "BhHudTblBillboardBasis must be 24 bytes");
STATIC_ASSERT(sizeof(BhHudTblVec3f) == 0x0C, "BhHudTblVec3f must be 12 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *HudTbl_AddrToPtr(u32 addr) {
    BhHudTblAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without casts. */
static u32 HudTbl_PtrToAddr(const void *ptr) {
    BhHudTblAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base pointer to the 5-layer nuke state array at gArenaWork_0347. */
static BhHudTblNukeLayer *HudTbl_GetNukeLayers(void) {
    void *raw = &gArenaWork_0347;

    return raw;
}

/* Returns the base pointer to the shared effect unit pool at gArenaWork_0024. */
static BhHudTblUnit *HudTbl_GetUnits(void) {
    void *raw = &gArenaWork_0024;

    return raw;
}

/* Returns the base pointer to the effect slot header array at gArenaWork_0364. */
static BhHudTblEffectSlot *HudTbl_GetEffectSlots(void) {
    void *raw = &gArenaWork_0364;

    return raw;
}

/* Appends one 8-byte RSP/RDP command pair to the primary display list cursor at gBhState_0023. */
static void HudTbl_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = HudTbl_AddrToPtr(gBhState_0023);
    BhHudTblGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhHudTblGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Writes a single F3DEX vertex into the output vertex buffer slot. */
static void HudTbl_WriteVtx(BhHudTblVtx *dst, s16 x, s16 y, s16 z, s16 s, s16 t, u8 r, u8 g, u8 b, u8 a) {
    dst->x = x;
    dst->y = y;
    dst->z = z;
    dst->flag = 0;
    dst->s = s;
    dst->t = t;
    dst->r = r;
    dst->g = g;
    dst->b = b;
    dst->a = a;
}

/* Initializes one nuke explosion animation layer from its keyframe and display list tables. */
void HudAnd_109(s32 layer_idx) {
    u32 idx = (u32)layer_idx & BH_HUD_TBL_BYTE_MASK;
    BhHudTblNukeLayer *layers = HudTbl_GetNukeLayers();
    BhHudTblNukeLayer *layer = &layers[idx];
    void *counts_raw = &gGameData_0223;
    const u8 *step_counts = counts_raw;
    void *kf_tables_raw = &gGameData_0224;
    const u32 *kf_tables = kf_tables_raw;
    void *dl_table_raw = &gGameData_0225;
    const u32 *dl_table = dl_table_raw;

    layer->phase = 0U;
    layer->tick = 0U;
    layer->keyframe_addr = kf_tables[idx];
    layer->step_count = step_counts[idx];
    layer->dl_addr = dl_table[idx];
}

/* Spawns a multi-layer nuke explosion effect at the given world position and scale. */
void HudAnd_110(s16 pos_x, s16 pos_y, s16 pos_z, s16 scale) {
    u8 slot_id;

    if (gArenaWork_0343 == 1U) {
        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
        osSyncPrintf("Can't create a nuke - one already in progress\n");
        return;
    }

    slot_id = PlayerControl_069(BH_HUD_TBL_FX_TYPE_NUKE);
    if (slot_id != BH_HUD_TBL_FX_SLOT_NONE) {
        s16 unit_idx = PlayerControl_072(slot_id, 0);
        BhHudTblUnit *units = HudTbl_GetUnits();
        BhHudTblUnit *unit;
        s32 i;

        if (unit_idx == BH_HUD_TBL_UNIT_INVALID) {
            PlayerControl_067(slot_id);
            return;
        }

        gArenaWork_0343 = 1U;
        unit = &units[unit_idx];
        unit->payload.nuke.age = 0U;
        unit->param_02 = scale;
        unit->payload.nuke.pos_x = pos_x;
        unit->payload.nuke.pos_y = pos_y;
        unit->payload.nuke.pos_z = pos_z;

        for (i = 0; i < BH_HUD_TBL_NUKE_LAYER_COUNT; i++) {
            HudAnd_109(i);
        }

        Audio_Routine_055(NULL, BH_HUD_TBL_SFX_NUKE_SPAWN, 0.0f, 0, 0.4f);
        WaveAnd_045(3.0f, 1, 0x3C, 1);
    }
}

/* Advances keyframe interpolation for a single nuke explosion layer. */
void HudAnd_111(s16 unit_idx, s32 layer_idx) {
    BhHudTblNukeLayer *layers = HudTbl_GetNukeLayers();
    BhHudTblNukeLayer *layer = &layers[(u32)layer_idx & BH_HUD_TBL_BYTE_MASK];
    u8 phase = layer->phase;
    u8 active_phase = phase;

    (void)unit_idx;

    if (phase == 0U) {
        void *kf_raw = HudTbl_AddrToPtr(layer->keyframe_addr);
        const BhHudTblNukeKeyframe *kf = kf_raw;

        layer->pos_x = kf->pos_x;
        layer->pos_y = kf->pos_y;
        layer->pos_z = kf->pos_z;
        layer->data_06 = 0;
        layer->rot_x = 0U;
        layer->data_0A = 0;
        layer->scale_x = kf->scale_x;
        layer->scale_y = kf->scale_y;
        layer->scale_z = kf->scale_z;
        layer->phase = (u8)(phase + 1U);
        layer->tick = 0U;
        layer->keyframe_addr += (u32)sizeof(BhHudTblNukeKeyframe);
        return;
    }

    {
        void *kf_raw = HudTbl_AddrToPtr(layer->keyframe_addr);
        const BhHudTblNukeKeyframe *kf = kf_raw;

        if (layer->tick == kf->duration) {
            u8 next_phase = (u8)(phase + 1U);

            layer->phase = next_phase;
            layer->tick = 0U;
            layer->keyframe_addr += (u32)sizeof(BhHudTblNukeKeyframe);
            active_phase = next_phase;
        }
    }

    if ((s32)active_phase < (s32)layer->step_count) {
        void *kf_raw = HudTbl_AddrToPtr(layer->keyframe_addr);
        const BhHudTblNukeKeyframe *kf = kf_raw;
        s32 duration = (s32)kf->duration;

        layer->pos_x = (s16)(layer->pos_x + ((s32)kf->pos_x / duration));
        layer->pos_y = (s16)(layer->pos_y + ((s32)kf->pos_y / duration));
        layer->pos_z = (s16)(layer->pos_z + ((s32)kf->pos_z / duration));
        layer->rot_x = (u16)(layer->rot_x + ((s32)kf->rot_x / duration));
        layer->scale_x = (s16)(layer->scale_x + ((s32)kf->scale_x / duration));
        layer->scale_y = (s16)(layer->scale_y + ((s32)kf->scale_y / duration));
        layer->scale_z = (s16)(layer->scale_z + ((s32)kf->scale_z / duration));
        layer->tick = (u8)(layer->tick + 1U);
    }
}

/* Updates an active nuke explosion effect, retiring it after 55 ticks. */
void HudAnd_112(u8 slot_id) {
    BhHudTblEffectSlot *slots = HudTbl_GetEffectSlots();
    BhHudTblUnit *units = HudTbl_GetUnits();
    s16 unit_idx = slots[slot_id].head_unit;
    BhHudTblUnit *unit;
    s32 i;

    if ((unit_idx == BH_HUD_TBL_UNIT_LIST_TAIL) || (unit_idx == BH_HUD_TBL_UNIT_LIST_EMPTY)) {
        PlayerControl_068(slot_id, 0);
        PlayerControl_067(slot_id);
        return;
    }

    unit = &units[unit_idx];
    if (unit->payload.nuke.age == BH_HUD_TBL_NUKE_MAX_AGE) {
        PlayerControl_076(unit_idx, slot_id, 0);
        PlayerControl_067(slot_id);
        gArenaWork_0343 = 0U;
        return;
    }

    unit->payload.nuke.age = (u8)(unit->payload.nuke.age + 1U);
    for (i = 0; i < BH_HUD_TBL_NUKE_LAYER_COUNT; i++) {
        HudAnd_111(unit_idx, i);
    }

    if ((gBhState_0017 & 1U) == 0U) {
        WaveAnd_045(10.0f, 1, 1, 1);
        Audio_Routine_055(NULL, BH_HUD_TBL_SFX_NUKE_RUMBLE, 0.0f, 0, 0.8f);
    }
}

/* Emits transform matrix, primitive alpha, and display list commands for one nuke layer. */
void HudAnd_113(s16 unit_idx, s32 layer_idx) {
    u32 idx = (u32)layer_idx & BH_HUD_TBL_BYTE_MASK;
    BhHudTblNukeLayer *layers = HudTbl_GetNukeLayers();
    BhHudTblNukeLayer *layer = &layers[idx];
    BhHudTblUnit *units = HudTbl_GetUnits();
    BhHudTblUnit *unit = &units[unit_idx];
    s16 scale_mul = unit->param_02;
    s16 pos[3];
    u16 rot[3];
    s16 scale[3];
    s32 age;
    s32 alpha;

    scale[0] = (s16)(layer->scale_x * scale_mul);
    scale[1] = (s16)(layer->scale_y * scale_mul);
    scale[2] = (s16)(layer->scale_z * scale_mul);

    rot[0] = layer->rot_x;
    rot[1] = 0U;
    rot[2] = 0U;

    pos[0] = (s16)((scale_mul * layer->pos_x) + unit->payload.nuke.pos_x);
    pos[1] = (s16)((scale_mul * layer->pos_y) + unit->payload.nuke.pos_y);
    pos[2] = (s16)((scale_mul * layer->pos_z) + unit->payload.nuke.pos_z);

    age = (s32)unit->payload.nuke.age;
    if ((idx == BH_HUD_TBL_NUKE_INNER_LAYER_A) || (idx == BH_HUD_TBL_NUKE_INNER_LAYER_B)) {
        if (age < BH_HUD_TBL_NUKE_FADE_IN_END) {
            alpha = (s32)BH_HUD_TBL_BYTE_MASK;
        } else if (age >= BH_HUD_TBL_NUKE_FADE_OUT_END) {
            alpha = 0;
        } else {
            alpha = (BH_HUD_TBL_NUKE_INNER_A_BASE - (age * BH_HUD_TBL_NUKE_INNER_A_STEP)) & (s32)BH_HUD_TBL_BYTE_MASK;
        }
    } else {
        if (age < BH_HUD_TBL_NUKE_OUTER_FADE) {
            alpha = (s32)BH_HUD_TBL_BYTE_MASK;
        } else {
            alpha = (BH_HUD_TBL_NUKE_OUTER_A_BASE - (age * BH_HUD_TBL_NUKE_OUTER_A_STEP)) & (s32)BH_HUD_TBL_BYTE_MASK;
        }
    }

    HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_SETPRIMCOLOR, ((u32)alpha & BH_HUD_TBL_BYTE_MASK) | 0xFFFFFF00U);
    HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_PIPESYNC, 0U);
    Render_Routine_003(pos, rot, scale, HudTbl_AddrToPtr((u32)gBhState_0024));
    HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_MTX, (u32)gBhState_0024 & BH_HUD_TBL_K0_PHYS_MASK);
    gBhState_0024 += BH_HUD_TBL_MTX_STRIDE;
    HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_DL, layer->dl_addr);
    HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_POPMTX, 0U);
}

/* Renders all five nuke explosion layers and triggers terrain lighting and screen flash. */
void HudAnd_114(u8 slot_id) {
    BhHudTblEffectSlot *slots = HudTbl_GetEffectSlots();
    BhHudTblUnit *units = HudTbl_GetUnits();
    s16 unit_idx = slots[slot_id].head_unit;
    BhHudTblUnit *unit = &units[unit_idx];

    if (PlayerControl_021(
            unit->payload.nuke.pos_x,
            unit->payload.nuke.pos_z,
            (u16)unit->param_02,
            (s16)(s32)(gBhConstFlt_0062 * BH_HUD_TBL_WORLD_SCALE),
            (s16)(s32)(gBhConstFlt_0064 * BH_HUD_TBL_WORLD_SCALE),
            BH_HUD_TBL_CAM_YAW_OFFSET - (s32)gBhState_0416
        ) != 0) {
        void *cam_pos_raw = &gArenaWork_0353;
        const BhHudTblVec3f *cam_pos = cam_pos_raw;
        s16 light_xz[2];
        u8 light_rgb[3];
        u8 age;
        f32 dx;
        f32 dy;
        f32 dz;
        s32 i;

        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_PIPESYNC, 0U);
        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_COMB_NUKE_W0, BH_HUD_TBL_GFX_COMB_NUKE_W1);
        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_PIPESYNC, 0U);
        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_SETTIMG_IA8, HudTbl_PtrToAddr(gRspSegment_0062) & BH_HUD_TBL_K0_PHYS_MASK);
        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_SETTILE_LOAD, BH_HUD_TBL_GFX_SETTILE_LD_W1);
        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_LOADSYNC, 0U);
        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_LOADBLOCK, BH_HUD_TBL_GFX_LOADBLK_32);
        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_PIPESYNC, 0U);
        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_SETTILE_DR_32, BH_HUD_TBL_GFX_SETTILE_DR_W1);
        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_SETTILESIZE, BH_HUD_TBL_GFX_TILESIZE_32);
        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_PIPESYNC, 0U);

        for (i = 0; i < BH_HUD_TBL_NUKE_LAYER_COUNT; i++) {
            HudAnd_113(unit_idx, i);
        }

        light_xz[0] = unit->payload.nuke.pos_x;
        light_xz[1] = unit->payload.nuke.pos_z;
        light_rgb[0] = (u8)BH_HUD_TBL_BYTE_MASK;
        light_rgb[1] = (u8)BH_HUD_TBL_BYTE_MASK;
        light_rgb[2] = (u8)BH_HUD_TBL_BYTE_MASK;
        age = unit->payload.nuke.age;

        if (age < BH_HUD_TBL_NUKE_LIGHT_AGE_A) {
            TerrainCollision_112(
                light_xz,
                light_rgb,
                BH_HUD_TBL_NUKE_LIGHT_RAD_A,
                (s16)(((s32)age << BH_HUD_TBL_NUKE_LIGHT_SHIFT) + BH_HUD_TBL_NUKE_LIGHT_RAD_A)
            );
        } else if (age < BH_HUD_TBL_NUKE_LIGHT_AGE_B) {
            TerrainCollision_112(
                light_xz,
                light_rgb,
                BH_HUD_TBL_NUKE_LIGHT_RAD_B,
                (s16)(BH_HUD_TBL_NUKE_LIGHT_INT_B - ((s32)age << BH_HUD_TBL_NUKE_LIGHT_SHIFT))
            );
        }

        dx = (f32)unit->payload.nuke.pos_x - (cam_pos->x * BH_HUD_TBL_WORLD_SCALE);
        dy = (f32)unit->payload.nuke.pos_y - (cam_pos->y * BH_HUD_TBL_WORLD_SCALE);
        dz = (f32)unit->payload.nuke.pos_z - (cam_pos->z * BH_HUD_TBL_WORLD_SCALE);
        (void)sqrtf((dx * dx) + (dy * dy) + (dz * dz));

        if ((s32)unit->payload.nuke.age < BH_HUD_TBL_NUKE_FLASH_AGE_MAX) {
            s32 flash = (s32)BH_HUD_TBL_BYTE_MASK - ((s32)unit->payload.nuke.age * 2);

            if (flash < 0) {
                flash = 0;
            }
            DestructiblesAnd_067(flash & (s32)BH_HUD_TBL_BYTE_MASK);
        }
    }
}

/* Allocates and initializes a mini photon projectile glow effect unit. */
s16 HudAnd_115(s16 pos_x, s16 pos_y, s16 pos_z) {
    s16 unit_idx = PlayerControl_072(BH_HUD_TBL_PERM_PHOTON_SLOT, 1);

    if (unit_idx != BH_HUD_TBL_UNIT_INVALID) {
        BhHudTblUnit *units = HudTbl_GetUnits();
        BhHudTblUnit *unit = &units[unit_idx];

        unit->param_02 = BH_HUD_TBL_PHOTON_SIZE;
        unit->payload.photon.frame = 0U;
        unit->payload.photon.pos_x = pos_x;
        unit->payload.photon.pos_y = pos_y;
        unit->payload.photon.pos_z = pos_z;
    }
    return unit_idx;
}

/* Releases an active mini photon effect unit back to the pool. */
void HudAnd_116(s16 unit_idx) {
    if (unit_idx == BH_HUD_TBL_UNIT_INVALID) {
        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
        osSyncPrintf("DYNAMIC EFFECTS : Tried to kill minin photon effect which does not exist!\n");
        return;
    }
    PlayerControl_076(unit_idx, BH_HUD_TBL_PERM_PHOTON_SLOT, 1);
}

/* Updates the world position of an active mini photon effect unit. */
void HudAnd_117(s16 pos_x, s16 pos_y, s16 pos_z, s16 unit_idx) {
    BhHudTblUnit *units = HudTbl_GetUnits();
    BhHudTblUnit *unit;

    if (unit_idx == BH_HUD_TBL_UNIT_INVALID) {
        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
        osSyncPrintf("DYNAMIC EFFECTS : Tried to update mini photon effect which does not exist!\n");
        return;
    }

    unit = &units[unit_idx];
    if ((unit->flags & BH_HUD_TBL_UNIT_ACTIVE) == 0U) {
        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
        osSyncPrintf("DYNAMIC EFFECTS : Tried to update mini photon effect which does not exist!\n");
        return;
    }

    unit->payload.photon.pos_x = pos_x;
    unit->payload.photon.pos_y = pos_y;
    unit->payload.photon.pos_z = pos_z;
}

/* Advances sprite animation frames and triggers dynamic lights for all mini photon effects. */
void HudAnd_118(void) {
    BhHudTblUnit *units = HudTbl_GetUnits();
    s16 unit_idx = gArenaWork_0392;

    if ((unit_idx == BH_HUD_TBL_UNIT_LIST_TAIL) || (unit_idx == BH_HUD_TBL_UNIT_LIST_EMPTY)) {
        PlayerControl_068(BH_HUD_TBL_PERM_PHOTON_SLOT, 1);
        return;
    }

    while ((unit_idx != BH_HUD_TBL_UNIT_LIST_TAIL) && (unit_idx != BH_HUD_TBL_UNIT_LIST_EMPTY)) {
        BhHudTblUnit *unit = &units[unit_idx];
        u8 frame = (u8)(unit->payload.photon.frame + 1U);

        if ((s32)frame >= BH_HUD_TBL_PHOTON_FRAMES) {
            frame = 0U;
        }
        unit->payload.photon.frame = frame;

        WaveAnd_061(
            unit->payload.photon.pos_x,
            unit->payload.photon.pos_y,
            unit->payload.photon.pos_z,
            BH_HUD_TBL_PHOTON_WAVE_KIND,
            unit_idx
        );
        unit_idx = unit->next_unit;
    }
}

/* Renders all active mini photon effects as 5-vertex camera-aligned billboard fans. */
void HudAnd_119(void) {
    BhHudTblUnit *units = HudTbl_GetUnits();
    void *basis_raw = &gArenaWork_0344;
    const BhHudTblBillboardBasis *basis = basis_raw;
    s16 unit_idx = gArenaWork_0392;

    HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_PIPESYNC, 0U);
    HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_COMB_PHT_W0, BH_HUD_TBL_GFX_COMB_PHT_W1);
    HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_PIPESYNC, 0U);

    while ((unit_idx != BH_HUD_TBL_UNIT_LIST_TAIL) && (unit_idx != BH_HUD_TBL_UNIT_LIST_EMPTY)) {
        BhHudTblUnit *unit = &units[unit_idx];
        u32 tex_offset = (u32)unit->payload.photon.frame << BH_HUD_TBL_PHOTON_TEX_SHIFT;
        u32 tex_phys = HudTbl_PtrToAddr(&gRspSegment_0061[tex_offset]) & BH_HUD_TBL_K0_PHYS_MASK;
        f32 scale_f = (f32)unit->param_02;
        f32 ax = scale_f * basis->axis_a_x;
        f32 ay = scale_f * basis->axis_a_y;
        f32 az = scale_f * basis->axis_a_z;
        f32 bx = scale_f * basis->axis_b_x;
        f32 by = scale_f * basis->axis_b_y;
        f32 bz = scale_f * basis->axis_b_z;
        f32 px = (f32)unit->payload.photon.pos_x;
        f32 py = (f32)unit->payload.photon.pos_y;
        f32 pz = (f32)unit->payload.photon.pos_z;
        void *vtx_raw;
        BhHudTblVtx *vtx;
        u32 vtx_phys;

        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_PIPESYNC, 0U);
        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_SETTIMG_IA8, tex_phys);
        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_SETTILE_LOAD, BH_HUD_TBL_GFX_SETTILE_LD_W1);
        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_LOADSYNC, 0U);
        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_LOADBLOCK, BH_HUD_TBL_GFX_LOADBLK_16);
        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_PIPESYNC, 0U);
        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_SETTILE_DR_16, BH_HUD_TBL_GFX_SETTILE_DR_W1);
        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_SETTILESIZE, BH_HUD_TBL_GFX_TILESIZE_16);
        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_PIPESYNC, 0U);

        vtx_raw = HudTbl_AddrToPtr(gBhState_0040);
        vtx = vtx_raw;
        vtx_phys = gBhState_0040 & BH_HUD_TBL_K0_PHYS_MASK;
        gBhState_0040 += BH_HUD_TBL_PHOTON_VTX_STRIDE;

        HudTbl_WriteVtx(
            &vtx[0],
            (s16)(s32)(px + ax),
            (s16)(s32)(py + ay),
            (s16)(s32)(pz + az),
            0,
            0,
            BH_HUD_TBL_PHOTON_RGB_R,
            BH_HUD_TBL_PHOTON_RGB_G,
            BH_HUD_TBL_PHOTON_RGB_B,
            (u8)BH_HUD_TBL_BYTE_MASK
        );
        HudTbl_WriteVtx(
            &vtx[1],
            (s16)(s32)(px + bx),
            (s16)(s32)(py + by),
            (s16)(s32)(pz + bz),
            BH_HUD_TBL_PHOTON_TC_MAX,
            0,
            BH_HUD_TBL_PHOTON_RGB_R,
            BH_HUD_TBL_PHOTON_RGB_G,
            BH_HUD_TBL_PHOTON_RGB_B,
            (u8)BH_HUD_TBL_BYTE_MASK
        );
        HudTbl_WriteVtx(
            &vtx[2],
            (s16)(s32)(px - ax),
            (s16)(s32)(py - ay),
            (s16)(s32)(pz - az),
            BH_HUD_TBL_PHOTON_TC_MAX,
            BH_HUD_TBL_PHOTON_TC_MAX,
            BH_HUD_TBL_PHOTON_RGB_R,
            BH_HUD_TBL_PHOTON_RGB_G,
            BH_HUD_TBL_PHOTON_RGB_B,
            (u8)BH_HUD_TBL_BYTE_MASK
        );
        HudTbl_WriteVtx(
            &vtx[3],
            (s16)(s32)(px - bx),
            (s16)(s32)(py - by),
            (s16)(s32)(pz - bz),
            0,
            BH_HUD_TBL_PHOTON_TC_MAX,
            BH_HUD_TBL_PHOTON_RGB_R,
            BH_HUD_TBL_PHOTON_RGB_G,
            BH_HUD_TBL_PHOTON_RGB_B,
            (u8)BH_HUD_TBL_BYTE_MASK
        );
        HudTbl_WriteVtx(
            &vtx[4],
            (s16)(s32)px,
            (s16)(s32)py,
            (s16)(s32)pz,
            BH_HUD_TBL_PHOTON_TC_MID,
            BH_HUD_TBL_PHOTON_TC_MID,
            (u8)BH_HUD_TBL_BYTE_MASK,
            (u8)BH_HUD_TBL_BYTE_MASK,
            (u8)BH_HUD_TBL_BYTE_MASK,
            (u8)BH_HUD_TBL_BYTE_MASK
        );

        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_VTX_5, vtx_phys);
        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_TRI2_A, BH_HUD_TBL_GFX_TRI2_A_W1);
        HudTbl_EmitGfxCmd(BH_HUD_TBL_GFX_TRI2_B, BH_HUD_TBL_GFX_TRI2_B_W1);

        gArenaWork_0412 = (s16)(gArenaWork_0412 + BH_HUD_TBL_PHOTON_VTX_COUNT);
        unit_idx = unit->next_unit;
    }
}

/* Allocates an effect unit recording a world position, offset point, size, and surface type. */
s16 HudAnd_120(s16 pos_x, s16 pos_y, s16 pos_z, s16 size) {
    s16 unit_idx = PlayerControl_072(BH_HUD_TBL_PERM_MARKER_SLOT, 1);

    if (unit_idx != BH_HUD_TBL_UNIT_INVALID) {
        BhHudTblUnit *units = HudTbl_GetUnits();
        BhHudTblUnit *unit = &units[unit_idx];

        unit->payload.marker.pos_x = pos_x;
        unit->payload.marker.pos_y = pos_y;
        unit->payload.marker.pos_z = pos_z;
        unit->payload.marker.target_x = (s16)(pos_x + BH_HUD_TBL_MARKER_OFFSET_XZ);
        unit->payload.marker.target_y = (s16)(pos_y + BH_HUD_TBL_MARKER_OFFSET_Y);
        unit->payload.marker.target_z = (s16)(pos_z + BH_HUD_TBL_MARKER_OFFSET_XZ);
        unit->param_02 = size;
        unit->payload.marker.surface_type = PlayerControl_081(pos_x, pos_y, pos_z, 0);
    }
    return unit_idx;
}
