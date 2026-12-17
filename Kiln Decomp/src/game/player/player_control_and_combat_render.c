/* Dynamic photon burst effect allocation, beam animation updates, and F3DEX billboard rendering. */
#include "game_api.h"
#include "player/player_control_and_combat_render.h"

STATIC_ASSERT(sizeof(BhPhotonColorRgb) == 0x03, "BhPhotonColorRgb must be 3 bytes");
STATIC_ASSERT(sizeof(BhPhotonEffect) == 0x0C, "BhPhotonEffect must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhPhotonEmitter) == 0x14, "BhPhotonEmitter must be 0x14 bytes");
STATIC_ASSERT(sizeof(BhPhotonBeam) == 0x14, "BhPhotonBeam must be 0x14 bytes");
STATIC_ASSERT(sizeof(BhPhotonUnit) == 0x1C, "BhPhotonUnit must be 0x1C bytes");
STATIC_ASSERT(sizeof(BhPhotonGfxCmd) == 0x08, "BhPhotonGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhPhotonVtx) == 0x10, "BhPhotonVtx must be 16 bytes");

/* Converts a 32-bit guest address into a host void pointer without pointer casts. */
static void *BhPhoton_AddrToPtr(u32 addr) {
    BhPhotonAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest address without pointer casts. */
static u32 BhPhoton_PtrToAddr(const void *ptr) {
    BhPhotonAddrConv conv = { 0 };

    conv.addr = (uintptr_t)ptr;
    return (u32)conv.addr;
}

/* Returns the base pointer to the 30-slot dynamic effect table at gArenaWork_0364. */
static BhPhotonEffect *BhPhoton_GetEffects(void) {
    void *raw = &gArenaWork_0364;

    return raw;
}

/* Returns the base pointer to the 400-slot effect unit pool at gArenaWork_0024. */
static BhPhotonUnit *BhPhoton_GetUnits(void) {
    void *raw = &gArenaWork_0024;

    return raw;
}

/* Emits one 64-bit RSP/RDP display list command at gBhState_0023 and advances the cursor. */
static void BhPhoton_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhPhoton_AddrToPtr(gBhState_0023);
    BhPhotonGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhPhotonGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Writes one untextured F3DEX vertex with the specified position and alpha. */
static void BhPhoton_WriteVtx(BhPhotonVtx *dst, s16 x, s16 y, s16 z, u8 alpha) {
    dst->x = x;
    dst->y = y;
    dst->z = z;
    dst->flag = 0;
    dst->s = 0;
    dst->t = 0;
    dst->r = 0;
    dst->g = 0;
    dst->b = 0;
    dst->a = alpha;
}

/* Advances angular position, alpha fade, and length oscillation for a single photon beam unit. */
static void BhPhoton_UpdateBeamMotion(BhPhotonBeam *beam) {
    if (beam->vel_t > 0) {
        if ((s32)beam->pos_t < (s32)BH_PHOTON_T_MAX) {
            beam->pos_t = (u8)(beam->pos_t + beam->vel_t);
        } else {
            beam->pos_t = BH_PHOTON_T_MIN;
            beam->quadrant = (s8)(beam->quadrant + 1);
            if (beam->quadrant >= BH_PHOTON_QUADRANT_COUNT) {
                beam->quadrant = BH_PHOTON_QUADRANT_POS_AB;
            }
        }
    } else if ((s32)beam->pos_t >= BH_PHOTON_T_LOW_BOUND) {
        beam->pos_t = (u8)(beam->pos_t + beam->vel_t);
    } else {
        beam->pos_t = BH_PHOTON_T_MAX;
        beam->quadrant = (s8)(beam->quadrant - 1);
        if (beam->quadrant < 0) {
            beam->quadrant = BH_PHOTON_QUADRANT_NEG_B_A;
        }
    }

    if ((beam->vel_alpha > 0) && ((s32)beam->alpha >= BH_PHOTON_MAX_ALPHA)) {
        beam->vel_alpha = (s8)(-beam->vel_alpha);
    }

    beam->alpha = (u8)(beam->alpha + beam->vel_alpha);
    beam->len_scale = (u8)(beam->len_scale + beam->vel_len);

    if (beam->vel_len > 0) {
        if (beam->len_scale >= BH_PHOTON_LEN_MAX) {
            beam->vel_len = (s8)(-beam->vel_len);
        }
    } else if ((s32)beam->len_scale < BH_PHOTON_LEN_MIN) {
        beam->vel_len = (s8)(-beam->vel_len);
    }
}

/* Allocates and randomizes a single photon beam ray unit attached to the given effect. */
void PlayerControl_085(s32 effect_id_arg, u8 initial_alpha) {
    u8 effect_id = (u8)(effect_id_arg & BH_PHOTON_BYTE_MASK);
    s16 unit_idx;

    if ((effect_id == BH_PHOTON_EFFECT_ID_NONE) || (gArenaWork_0410 == BH_PHOTON_POOL_SATURATED)) {
        return;
    }

    unit_idx = PlayerControl_072(effect_id, 0);
    if (unit_idx != BH_PHOTON_UNIT_ALLOC_FAIL) {
        BhPhotonUnit *units = BhPhoton_GetUnits();
        BhPhotonBeam *beam = &units[unit_idx].data.beam;
        s8 vel_len;

        beam->quadrant = (s8)(Core_Routine_037() % BH_PHOTON_QUADRANT_MOD);
        beam->pos_t = (u8)((Core_Routine_037() % BH_PHOTON_POS_T_MOD) + BH_PHOTON_POS_T_BASE);
        beam->vel_t = (s8)((Core_Routine_037() % BH_PHOTON_VEL_T_MOD) + BH_PHOTON_VEL_T_BASE);
        if ((Core_Routine_037() % BH_PHOTON_COIN_FLIP_MOD) == 1) {
            beam->vel_t = (s8)(-beam->vel_t);
        }

        beam->vel_alpha = (s8)((Core_Routine_037() % BH_PHOTON_VEL_ALPHA_MOD) + BH_PHOTON_VEL_ALPHA_BASE);
        if (((s32)initial_alpha >= BH_PHOTON_ALPHA_FLIP_THRESH) &&
            ((Core_Routine_037() % BH_PHOTON_COIN_FLIP_MOD) == 1)) {
            beam->vel_alpha = (s8)(-beam->vel_alpha);
        }

        beam->alpha = initial_alpha;
        beam->len_scale = (u8)((Core_Routine_037() % BH_PHOTON_LEN_SCALE_MOD) + BH_PHOTON_LEN_SCALE_BASE);
        vel_len = (s8)((Core_Routine_037() % BH_PHOTON_VEL_LEN_MOD) - BH_PHOTON_VEL_LEN_BIAS);
        if (vel_len < 0) {
            beam->vel_len = (s8)(vel_len - BH_PHOTON_VEL_LEN_STEP);
        } else {
            beam->vel_len = (s8)(vel_len + BH_PHOTON_VEL_LEN_STEP);
        }
    }
}

/* Creates a new photon burst effect at (pos_x, pos_y, pos_z) with preset color and 8 initial beams. */
u8 PlayerControl_086(s16 pos_x, s16 pos_y, s16 pos_z, s32 radius_arg, u8 color_idx, u8 mode) {
    u16 radius = (u16)(radius_arg & BH_PHOTON_BYTE_MASK);
    u8 effect_id;
    s16 head_idx;

    if (radius == 0U) {
        return BH_PHOTON_EFFECT_ID_NONE;
    }

    /* PlayerControl_070 wraps PlayerControl_069(1) directly in asm; call PlayerControl_069 to read its return value. */
    effect_id = PlayerControl_069((u8)BH_PHOTON_EFFECT_TYPE_LIGHT);
    if (effect_id != BH_PHOTON_EFFECT_ID_NONE) {
        /* PlayerControl_073 wraps PlayerControl_072(effect_id, 0) in asm; call PlayerControl_072 directly. */
        head_idx = PlayerControl_072(effect_id, 0);
        if (head_idx == BH_PHOTON_UNIT_ALLOC_FAIL) {
            PlayerControl_067(effect_id);
            effect_id = BH_PHOTON_EFFECT_ID_NONE;
            osSyncPrintf("DYNAMIC EFFECTS : Cancelled new photon effect - couldn't allocated any effect units\n");
        } else {
            BhPhotonEffect *effects = BhPhoton_GetEffects();
            BhPhotonUnit *units = BhPhoton_GetUnits();
            void *palette_raw = &gGameData_0211;
            const BhPhotonColorRgb *palette = palette_raw;
            BhPhotonEffect *effect = &effects[effect_id];
            BhPhotonUnit *head = &units[head_idx];
            const BhPhotonColorRgb *color = &palette[color_idx];
            s32 beam_idx;

            effect->head_unit = head_idx;
            effect->flags = (u8)(effect->flags | BH_PHOTON_EFFECT_FLAG_ACTIVE);
            head->scale = radius;
            head->data.emitter.pos_x = pos_x;
            head->data.emitter.pos_y = pos_y;
            head->data.emitter.pos_z = pos_z;
            head->data.emitter.color_r = color->r;
            head->data.emitter.color_g = color->g;
            head->data.emitter.color_b = color->b;
            head->data.emitter.mode = mode;

            for (beam_idx = 0; beam_idx < BH_PHOTON_INITIAL_BEAMS; beam_idx++) {
                PlayerControl_085((s32)effect_id, (u8)(Core_Routine_037() % BH_PHOTON_INIT_ALPHA_MOD));
            }
        }
    }

    return effect_id;
}

/* Advances all beam units belonging to a photon effect, retiring or respawning faded rays. */
void PlayerControl_087(s32 effect_id_arg) {
    u8 effect_id = (u8)(effect_id_arg & BH_PHOTON_BYTE_MASK);
    BhPhotonEffect *effects = BhPhoton_GetEffects();
    BhPhotonUnit *units = BhPhoton_GetUnits();
    BhPhotonEffect *effect = &effects[effect_id];
    s16 head_idx = effect->head_unit;
    BhPhotonUnit *head;
    s16 unit_idx;

    if (head_idx == BH_PHOTON_UNIT_LIST_NULL) {
        PlayerControl_067(effect_id);
        return;
    }

    head = &units[head_idx];
    unit_idx = head->next_unit;
    if ((unit_idx == BH_PHOTON_UNIT_LIST_END) || (unit_idx == BH_PHOTON_UNIT_LIST_NULL)) {
        PlayerControl_068(effect_id, 0);
        PlayerControl_067(effect_id);
        return;
    }

    while ((unit_idx != BH_PHOTON_UNIT_LIST_END) && (unit_idx != BH_PHOTON_UNIT_LIST_NULL)) {
        BhPhotonUnit *unit = &units[unit_idx];
        BhPhotonBeam *beam = &unit->data.beam;

        if ((beam->vel_alpha < 0) && ((s32)beam->alpha < BH_PHOTON_MIN_ALPHA)) {
            s16 next_idx = unit->next_unit;

            if (head->data.emitter.mode == BH_PHOTON_MODE_NO_RESPAWN) {
                if ((s32)effect->unit_count < BH_PHOTON_MIN_UNIT_COUNT) {
                    PlayerControl_068(effect_id, 0);
                    PlayerControl_067(effect_id);
                    return;
                }
                PlayerControl_076(unit_idx, effect_id, 0);
            } else {
                PlayerControl_076(unit_idx, effect_id, 0);
                PlayerControl_085((s32)effect_id, 0U);
            }
            unit_idx = next_idx;
        } else {
            BhPhoton_UpdateBeamMotion(beam);
            unit_idx = unit->next_unit;
        }
    }
}

/* Updates the world origin of an active photon burst effect and notifies wave tracking. */
void PlayerControl_088(s16 pos_x, s16 pos_y, s16 pos_z, u8 effect_id) {
    BhPhotonEffect *effects = BhPhoton_GetEffects();
    BhPhotonUnit *units = BhPhoton_GetUnits();
    BhPhotonEffect *effect;
    BhPhotonUnit *head;

    if ((s32)effect_id >= BH_PHOTON_EFFECT_CAP) {
        osSyncPrintf("DYNAMIC EFFECTS : Tried to update photon effect which does not exist!\n");
        return;
    }

    effect = &effects[effect_id];
    if (effect->type != BH_PHOTON_EFFECT_TYPE_LIGHT) {
        osSyncPrintf("DYNAMIC EFFECTS : Tried to update photon effect which does not exist!\n");
        return;
    }

    head = &units[effect->head_unit];
    if ((head->flags & BH_PHOTON_UNIT_FLAG_ACTIVE) == 0U) {
        osSyncPrintf("DYNAMIC EFFECTS : Tried to update photon effect which does not exist!\n");
        return;
    }

    head->data.emitter.pos_x = pos_x;
    head->data.emitter.pos_y = pos_y;
    head->data.emitter.pos_z = pos_z;
    WaveAnd_061(pos_x, pos_y, pos_z, 0, effect->head_unit);
}

/* Terminates an active photon effect and frees all of its allocated units. */
void PlayerControl_089(s8 effect_id_arg, s32 unused_arg) {
    u8 effect_id = (u8)effect_id_arg;
    BhPhotonEffect *effects = BhPhoton_GetEffects();

    (void)unused_arg;

    if (((s32)effect_id >= BH_PHOTON_EFFECT_CAP) || (effects[effect_id].type != BH_PHOTON_EFFECT_TYPE_LIGHT)) {
        osSyncPrintf("DYNAMIC EFFECTS : Tried to kill photon effect which does not exist!\n");
        return;
    }

    PlayerControl_068(effect_id, 0);
    PlayerControl_067(effect_id);
}

/* Culls and renders a photon burst effect's billboarded beam triangles and core glow sprite. */
void PlayerControl_090(u8 effect_id) {
    BhPhotonEffect *effects = BhPhoton_GetEffects();
    BhPhotonUnit *units = BhPhoton_GetUnits();
    BhPhotonEffect *effect = &effects[effect_id];
    BhPhotonUnit *unit = &units[effect->head_unit];
    BhPhotonUnit *head = unit;
    u8 remaining = (u8)(effect->unit_count - 1U);
    void *cam_anchor_raw = &gArenaWork_0353;
    const BhPhotonVec3f *cam_anchor = cam_anchor_raw;
    BhPhotonVec3f center;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 cam_dist;
    u32 prim_rgb;

    if (PlayerControl_021(head->data.emitter.pos_x,
                          head->data.emitter.pos_z,
                          (u16)(head->scale * 4U),
                          (s16)(s32)(gBhConstFlt_0062 * BH_PHOTON_WORLD_SCALE),
                          (s16)(s32)(gBhConstFlt_0064 * BH_PHOTON_WORLD_SCALE),
                          BH_PHOTON_CAM_YAW_OFFSET - (s32)gBhState_0416) == 0) {
        return;
    }

    center.x = (f32)head->data.emitter.pos_x;
    center.y = (f32)head->data.emitter.pos_y;
    center.z = (f32)head->data.emitter.pos_z;

    dx = center.x - (cam_anchor->x * BH_PHOTON_WORLD_SCALE);
    dy = center.y - (cam_anchor->y * BH_PHOTON_WORLD_SCALE);
    dz = center.z - (cam_anchor->z * BH_PHOTON_WORLD_SCALE);
    cam_dist = sqrtf((dx * dx) + (dy * dy) + (dz * dz));

    if (head->data.emitter.mode == BH_PHOTON_MODE_FLASH) {
        DestructiblesAnd_011(&center.x, cam_dist, -1, -1);
    }

    prim_rgb = ((u32)head->data.emitter.color_r << 24) |
               ((u32)head->data.emitter.color_g << 16) |
               ((u32)head->data.emitter.color_b << 8);

    BhPhoton_EmitGfxCmd(BH_PHOTON_DL_PIPESYNC, 0U);
    BhPhoton_EmitGfxCmd(BH_PHOTON_DL_CLR_GEOMODE, BH_PHOTON_DL_GEOM_ZBUFFER);
    BhPhoton_EmitGfxCmd(BH_PHOTON_DL_SETOTHERMODE_L, BH_PHOTON_DL_RM_BEAM);
    BhPhoton_EmitGfxCmd(BH_PHOTON_DL_COMBINE_BEAM_W0, BH_PHOTON_DL_COMBINE_BEAM_W1);
    BhPhoton_EmitGfxCmd(BH_PHOTON_DL_SETPRIMCOLOR, prim_rgb);
    BhPhoton_EmitGfxCmd(BH_PHOTON_DL_PIPESYNC, 0U);

    if (remaining > 0U) {
        f64 ray_base_len = (f64)(f32)((f64)(cam_dist / BH_PHOTON_RAY_DIST_DIV) + BH_PHOTON_RAY_BASE_LEN);

        do {
            BhPhotonVec3f diag_a;
            BhPhotonVec3f diag_b;
            BhPhotonVec3f edge_start;
            BhPhotonVec3f edge_end;
            const BhPhotonBeam *beam;
            f32 ray_len;
            f32 t_start;
            f32 t_end;
            f32 edge_dx;
            f32 edge_dy;
            f32 edge_dz;
            void *vtx_raw;
            BhPhotonVtx *vtx;
            u32 tri_vtx_addr;

            unit = &units[unit->next_unit];
            beam = &unit->data.beam;
            ray_len = (f32)(ray_base_len * ((f64)beam->len_scale * BH_PHOTON_INV_256));

            PlayerControl_063(ray_len, &gArenaWork_0344, &diag_a.x);
            PlayerControl_063(ray_len, &gArenaWork_0345, &diag_b.x);

            t_start = (f32)beam->pos_t / BH_PHOTON_T_SCALE_F;
            t_end = (f32)(beam->pos_t + BH_PHOTON_BEAM_T_SPAN) / BH_PHOTON_T_SCALE_F;

            switch ((BhPhotonQuadrant)beam->quadrant) {
            case BH_PHOTON_QUADRANT_POS_AB:
                PlayerControl_062(&center.x, &diag_a.x, &edge_start.x);
                PlayerControl_062(&center.x, &diag_b.x, &edge_end.x);
                break;

            case BH_PHOTON_QUADRANT_POS_B_A:
                PlayerControl_062(&center.x, &diag_b.x, &edge_start.x);
                PlayerControl_061(&center.x, &diag_a.x, &edge_end.x);
                break;

            case BH_PHOTON_QUADRANT_NEG_AB:
                PlayerControl_061(&center.x, &diag_a.x, &edge_start.x);
                PlayerControl_061(&center.x, &diag_b.x, &edge_end.x);
                break;

            default:
                PlayerControl_061(&center.x, &diag_b.x, &edge_start.x);
                PlayerControl_062(&center.x, &diag_a.x, &edge_end.x);
                break;
            }

            edge_dx = edge_end.x - edge_start.x;
            edge_dy = edge_end.y - edge_start.y;
            edge_dz = edge_end.z - edge_start.z;

            vtx_raw = BhPhoton_AddrToPtr(gBhState_0040);
            vtx = vtx_raw;
            tri_vtx_addr = gBhState_0040 & BH_PHOTON_K0_PHYS_MASK;
            gBhState_0040 += (u32)(3U * sizeof(BhPhotonVtx));

            BhPhoton_WriteVtx(&vtx[0], (s16)(s32)center.x, (s16)(s32)center.y, (s16)(s32)center.z, beam->alpha);
            BhPhoton_WriteVtx(&vtx[1],
                              (s16)(s32)((edge_dx * t_end) + edge_start.x),
                              (s16)(s32)((edge_dy * t_end) + edge_start.y),
                              (s16)(s32)((edge_dz * t_end) + edge_start.z),
                              BH_PHOTON_EDGE_ALPHA);
            BhPhoton_WriteVtx(&vtx[2],
                              (s16)(s32)((edge_dx * t_start) + edge_start.x),
                              (s16)(s32)((edge_dy * t_start) + edge_start.y),
                              (s16)(s32)((edge_dz * t_start) + edge_start.z),
                              BH_PHOTON_EDGE_ALPHA);

            BhPhoton_EmitGfxCmd(BH_PHOTON_DL_PIPESYNC, 0U);
            BhPhoton_EmitGfxCmd(BH_PHOTON_DL_VTX_3, tri_vtx_addr);
            BhPhoton_EmitGfxCmd(BH_PHOTON_DL_TRI1, BH_PHOTON_DL_TRI_0_1_2);

            gArenaWork_0412 = (s16)(gArenaWork_0412 + 3);
            remaining = (u8)(remaining - 1U);
        } while (remaining > 0U);
    }

    BhPhoton_EmitGfxCmd(BH_PHOTON_DL_PIPESYNC, 0U);
    BhPhoton_EmitGfxCmd(BH_PHOTON_DL_COMBINE_GLOW_W0, BH_PHOTON_DL_COMBINE_GLOW_W1);
    BhPhoton_EmitGfxCmd(BH_PHOTON_DL_SETTIMG_GLOW, BhPhoton_PtrToAddr(gRspSegment_0034) & BH_PHOTON_K0_PHYS_MASK);
    BhPhoton_EmitGfxCmd(BH_PHOTON_DL_SETTILE_LOAD_GLOW, BH_PHOTON_DL_SETTILE_GLOW_W1);
    BhPhoton_EmitGfxCmd(BH_PHOTON_DL_LOADSYNC, 0U);
    BhPhoton_EmitGfxCmd(BH_PHOTON_DL_LOADBLOCK, BH_PHOTON_DL_LOADBLOCK_32X32);
    BhPhoton_EmitGfxCmd(BH_PHOTON_DL_PIPESYNC, 0U);
    BhPhoton_EmitGfxCmd(BH_PHOTON_DL_SETTILE_DRAW_GLOW, BH_PHOTON_DL_SETTILE_DRAW_W1);
    BhPhoton_EmitGfxCmd(BH_PHOTON_DL_SETTILESIZE, BH_PHOTON_DL_SETTILESIZE_32X32);

    if (head->data.emitter.mode != BH_PHOTON_MODE_NO_RESPAWN) {
        DestructiblesAnd_010(&center.x, &head->data.emitter.color_r, &gArenaWork_0348, head->scale,
                             BH_PHOTON_FLASH_ALPHA);
        gArenaWork_0412 = (s16)(gArenaWork_0412 + 4);
    }

    BhPhoton_EmitGfxCmd(BH_PHOTON_DL_PIPESYNC, 0U);
    BhPhoton_EmitGfxCmd(BH_PHOTON_DL_SET_GEOMODE, BH_PHOTON_DL_GEOM_ZBUFFER);
    BhPhoton_EmitGfxCmd(BH_PHOTON_DL_SETOTHERMODE_L, BH_PHOTON_DL_RM_GLOW);
    BhPhoton_EmitGfxCmd(BH_PHOTON_DL_PIPESYNC, 0U);
}
