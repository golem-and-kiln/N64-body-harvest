/* Ground shadow projection, shadow visibility culling, player/partner animation setup, and look-pitch blending. */
#include "game_api.h"
#include "world/destructibles_and_props_tables.h"

STATIC_ASSERT(sizeof(BhDptGfxCmd) == 0x08, "BhDptGfxCmd must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhDptVtx) == 0x10, "BhDptVtx must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhDptPos3s) == 0x06, "BhDptPos3s must be 0x06 bytes");
STATIC_ASSERT(sizeof(BhDptVec3f) == 0x0C, "BhDptVec3f must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhDptShadowEntity) == 0x5C, "BhDptShadowEntity must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhDptModelInfo) == 0x68, "BhDptModelInfo must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhDptVehicleType) == 0x70, "BhDptVehicleType must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhDptCameraAnchor) == 0x0C, "BhDptCameraAnchor must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhDptAnimClip) == 0xE58, "BhDptAnimClip must be 0xE58 bytes");
STATIC_ASSERT(sizeof(BhDptAnimDef) == 0x34, "BhDptAnimDef must be 0x34 bytes");
STATIC_ASSERT(sizeof(BhDptSkeletalState) == 0x420, "BhDptSkeletalState must be 0x420 bytes");
STATIC_ASSERT(sizeof(BhDptTransitionState) == 0x18, "BhDptTransitionState must be 0x18 bytes");

static const BhDptShadowCornerSpec sShadowCorners[4] = {
    {  1,  1, 0,                    BH_DPT_SHADOW_TC_MAX },
    { -1,  1, 0,                    0                    },
    {  1, -1, BH_DPT_SHADOW_TC_MAX, BH_DPT_SHADOW_TC_MAX },
    { -1, -1, BH_DPT_SHADOW_TC_MAX, 0                    },
};

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *BhDpt_AddrToPtr(u32 addr) {
    BhDptAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without casts. */
static u32 BhDpt_PtrToAddr(const void *ptr) {
    BhDptAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Converts a host pointer into a signed 32-bit guest virtual address without casts. */
static s32 BhDpt_PtrToAddrS32(const void *ptr) {
    BhDptAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (s32)conv.addr;
}

/* Bridges DestructiblesAnd_108's prototype to the (s16, s16) terrain-sampling signature. */
static BhDptHeightSampleFn BhDpt_GetIndoorFloorSampler(void) {
    BhDptAddrConv conv = { 0 };

    conv.height_f32_fn = DestructiblesAnd_108;
    return conv.height_s16_fn;
}

/* Invokes Render_Routine_064 using its binary return convention (clip handle in $v0). */
static u32 BhDpt_AllocAnimClip(void) {
    BhDptAddrConv conv = { 0 };

    conv.void_fn = Render_Routine_064;
    return conv.alloc_clip_fn();
}

/* Appends one 8-byte RSP/RDP command pair to gBhState_0023. */
static void BhDpt_EmitGfxCmd(u32 w0, u32 w1) {
    void *cmd_raw = BhDpt_AddrToPtr(gBhState_0023);
    BhDptGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhDptGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Populates a single black shadow fan vertex with the given world position and texcoords. */
static void BhDpt_WriteShadowVertex(BhDptVtx *vtx, s16 pos_x, s16 pos_y, s16 pos_z, s16 tc_s, s16 tc_t) {
    vtx->x = pos_x;
    vtx->y = pos_y;
    vtx->z = pos_z;
    vtx->s = tc_s;
    vtx->t = tc_t;
    vtx->r = 0U;
    vtx->g = 0U;
    vtx->b = 0U;
    vtx->a = BH_DPT_SHADOW_ALPHA_OPAQUE;
}

/* Initializes one skeletal animation workspace (player or partner) with default idle state. */
static void BhDpt_InitSkeletalWork(BhDptSkeletalState *skel, s16 *init_bones) {
    skel->clip_a_addr = BhDpt_AllocAnimClip();
    skel->clip_b_addr = BhDpt_AllocAnimClip();
    skel->anim_dt = BH_DPT_DEFAULT_ANIM_DT;
    Render_Routine_066(skel, init_bones, BH_DPT_SKELETAL_PART_COUNT);
    skel->anim_id = BH_DPT_ANIM_INIT_TAG;
    AlienHarvesters_008(skel, BH_DPT_ANIM_IDLE, BH_DPT_ANIM_INIT_RESET, 0.0f);
    skel->root_motion_x = 0.0f;
    skel->root_motion_z = 0.0f;
    skel->root_motion_y = BH_DPT_DEFAULT_ROOT_Y;
}

void DestructiblesAnd_109(void *entity_ptr, void *model_info_ptr) {
    const BhDptShadowEntity *entity = entity_ptr;
    const BhDptModelInfo *model_info = model_info_ptr;
    void *player_raw = BhDpt_AddrToPtr(gBhState_0019);
    const BhDptShadowEntity *player = player_raw;
    void *vtypes_raw = &gArenaWork_0017;
    const BhDptVehicleType *vtypes = vtypes_raw;
    f32 sin_yaw = (f32)((f64)(f32)sins(entity->yaw) / BH_DPT_TRIG_SCALE);
    f32 cos_yaw = (f32)((f64)(f32)coss(entity->yaw) / BH_DPT_TRIG_SCALE);
    s16 mode_tag;
    s16 half_x;
    s16 half_z;
    s32 ground_y_plus5;
    BhDptHeightSampleFn height_fn;
    u32 tex_addr;
    s16 dx_z;
    s16 dx_x;
    s16 dz_z;
    s16 dz_x;
    BhDptVtx *vtx_base;
    u32 vtx_phys;
    s32 i;

    if ((entity == player) && (gArenaWork_0001 == 0)) {
        return;
    }

    mode_tag = entity->mode_tag;
    if ((mode_tag == BH_DPT_PLAYER_MODE_TAG) && ((entity->flags & BH_DPT_ENTITY_FLAG_HIDDEN_SHADOW) != 0U)) {
        return;
    }
    if ((mode_tag != BH_DPT_PLAYER_MODE_TAG) && (entity->type_id == BH_DPT_ACTOR_TYPE_SKIP_SHADOW)) {
        return;
    }

    if (mode_tag == BH_DPT_PLAYER_MODE_TAG) {
        const BhDptVehicleType *vtype = &vtypes[entity->type_id];

        half_x = (s16)(vtype->shadow_half_x * 2);
        half_z = (s16)(vtype->shadow_half_z * 2);
    } else {
        half_x = (s16)(model_info->shadow_size_x >> 1);
        half_z = (s16)(model_info->shadow_size_z >> 1);
    }

    ground_y_plus5 = (PlayerControl_012(entity->pos_x, entity->pos_z) >> BH_DPT_TERRAIN_SHIFT) +
                     BH_DPT_TERRAIN_CLEAR_OFFSET;
    if (DestructiblesAnd_107(entity->pos_x, ground_y_plus5, entity->pos_z) != 0) {
        return;
    }

    if ((gArenaWork_0445 & BH_DPT_ARENA_INDOOR_FLAG) != 0) {
        height_fn = BhDpt_GetIndoorFloorSampler();
    } else {
        height_fn = (gArenaWork_0009 >= entity->pos_y) ? AlienHarvesters_085 : AlienHarvesters_086;
    }

    if ((height_fn == AlienHarvesters_085) && (entity == player) &&
        ((vtypes[entity->type_id].flags & BH_DPT_VTYPE_FLAG_CLAMP_WATER) != 0U)) {
        height_fn = AlienHarvesters_086;
    }

    tex_addr = model_info->shadow_tex_addr;
    if (entity == player) {
        u8 vtype_id = player->type_id;

        if ((vtype_id == BH_DPT_VTYPE_ON_FOOT) || (vtype_id == BH_DPT_VTYPE_SPECIAL_SHADOW)) {
            tex_addr = BhDpt_PtrToAddr(gRspSegment_0077);
            if (vtype_id == BH_DPT_VTYPE_ON_FOOT) {
                half_x = (s16)(s32)((f64)model_info->shadow_size_x * BH_DPT_PLAYER_SHADOW_SCALE);
                half_z = (s16)(s32)((f64)model_info->shadow_size_z * BH_DPT_PLAYER_SHADOW_SCALE);
            }
        } else {
            tex_addr = BhDpt_PtrToAddr(&gArenaWork_0869);
        }
    } else if (mode_tag == BH_DPT_PLAYER_MODE_TAG) {
        u8 vtype_id = entity->type_id;

        if (vtype_id == BH_DPT_VTYPE_SPECIAL_SHADOW) {
            tex_addr = BhDpt_PtrToAddr(gRspSegment_0077);
        } else {
            tex_addr = BhDpt_PtrToAddr(&gArenaWork_0869) + ((u32)vtype_id << BH_DPT_SHADOW_TEX_STRIDE_SHIFT);
        }
    }

    if (tex_addr != 0U) {
        BhDpt_EmitGfxCmd(BH_DPT_GFX_SETCOMBINE_TEX_W0, BH_DPT_GFX_SETCOMBINE_TEX_W1);
        BhDpt_EmitGfxCmd(BH_DPT_GFX_SETTIMG_IA, tex_addr);
        BhDpt_EmitGfxCmd(BH_DPT_GFX_SETTILE_LOAD_W0, BH_DPT_GFX_SETTILE_LOAD_W1);
        BhDpt_EmitGfxCmd(BH_DPT_GFX_RDPLOADSYNC, 0U);
        BhDpt_EmitGfxCmd(BH_DPT_GFX_LOADBLOCK, BH_DPT_GFX_LOADBLOCK_SHADOW);
        BhDpt_EmitGfxCmd(BH_DPT_GFX_RDPPIPESYNC, 0U);
        BhDpt_EmitGfxCmd(BH_DPT_GFX_SETTILE_DRAW_W0, 0U);
        BhDpt_EmitGfxCmd(BH_DPT_GFX_SETTILESIZE, BH_DPT_GFX_SETTILESIZE_32X32);
    } else {
        BhDpt_EmitGfxCmd(BH_DPT_GFX_SETCOMBINE_FLAT_W0, BH_DPT_GFX_SETCOMBINE_FLAT_W1);
    }

    dx_z = (s16)(s32)((f32)half_z * cos_yaw);
    dx_x = (s16)(s32)((f32)half_x * -sin_yaw);
    dz_z = (s16)(s32)((f32)half_z * sin_yaw);
    dz_x = (s16)(s32)((f32)half_x * cos_yaw);

    vtx_base = BhDpt_AddrToPtr(gBhState_0040);
    for (i = 0; i < 4; i++) {
        s16 vx = (s16)(entity->pos_x + (sShadowCorners[i].sign_z_axis * dx_z) + (sShadowCorners[i].sign_x_axis * dx_x));
        s16 vz = (s16)(entity->pos_z + (sShadowCorners[i].sign_z_axis * dz_z) + (sShadowCorners[i].sign_x_axis * dz_x));

        BhDpt_WriteShadowVertex(
            &vtx_base[i],
            vx,
            height_fn(vx, vz),
            vz,
            sShadowCorners[i].tc_s,
            sShadowCorners[i].tc_t);
    }

    BhDpt_WriteShadowVertex(
        &vtx_base[4],
        entity->pos_x,
        height_fn(entity->pos_x, entity->pos_z),
        entity->pos_z,
        BH_DPT_SHADOW_TC_CENTER,
        BH_DPT_SHADOW_TC_CENTER);

    vtx_phys = gBhState_0040 & BH_DPT_K0_PHYS_MASK;
    gBhState_0040 += (u32)(BH_DPT_SHADOW_FAN_VERT_COUNT * (s32)sizeof(BhDptVtx));
    BhDpt_EmitGfxCmd(BH_DPT_GFX_VTX_5, vtx_phys);
    BhDpt_EmitGfxCmd(BH_DPT_GFX_TRI2_FAN_0_W0, BH_DPT_GFX_TRI2_FAN_0_W1);
    BhDpt_EmitGfxCmd(BH_DPT_GFX_TRI2_FAN_1_W0, BH_DPT_GFX_TRI2_FAN_1_W1);
    BhDpt_EmitGfxCmd(BH_DPT_GFX_RDPPIPESYNC, 0U);
}

void DestructiblesAnd_110(void) {
    BhDpt_EmitGfxCmd(BH_DPT_GFX_RDPPIPESYNC, 0U);
    BhDpt_EmitGfxCmd(BH_DPT_GFX_RDPTILESYNC, 0U);
    BhDpt_EmitGfxCmd(BH_DPT_GFX_TEXTURE_ON_W0, BH_DPT_GFX_TEXTURE_ON_W1);
    BhDpt_EmitGfxCmd(BH_DPT_GFX_SETOTHERMODE_L, BH_DPT_GFX_RM_SHADOW);
    BhDpt_EmitGfxCmd(BH_DPT_GFX_SETGEOMETRYMODE, BH_DPT_GFX_GEOM_SHADOW);
}

s16 DestructiblesAnd_111(void) {
    s16 count = gArenaWork_0543;
    s16 ret = count;
    s16 idx = (s16)(count - 1);

    if (count != 0) {
        void *active_list_raw = &gArenaWork_0535;
        const u8 *active_indices = active_list_raw;
        void *vehicles_raw = &gBhState_0011;
        BhDptShadowEntity *vehicles = vehicles_raw;
        void *vtypes_raw = &gArenaWork_0017;
        BhDptVehicleType *vtypes = vtypes_raw;
        void *cam_raw = BhDpt_AddrToPtr(gBhState_0214);
        const BhDptCameraAnchor *cam = cam_raw;
        const u8 *entry_ptr = &active_indices[idx];

        do {
            BhDptShadowEntity *slot = &vehicles[*entry_ptr];

            if (((slot->flags & BH_DPT_ENTITY_FLAG_ACTIVE_LISTED) != 0U) &&
                (GameLoop_003(slot->pos_x, slot->pos_z) != 0) &&
                (PlayerControl_021(
                     slot->pos_x,
                     slot->pos_z,
                     BH_DPT_SHADOW_CULL_RADIUS,
                     (s16)(s32)cam->eye_x,
                     (s16)(s32)cam->eye_z,
                     BH_DPT_SHADOW_CULL_YAW_BASE - (s32)gBhState_0416) != 0)) {
                DestructiblesAnd_109(slot, &vtypes[slot->type_id]);
            }

            ret = idx;
            entry_ptr--;
        } while (idx-- != 0);
    }

    return ret;
}

void DestructiblesAnd_112(void) {
    gBhState_0389 = 0;
    gArenaWork_0006 = BH_DPT_DEFAULT_WEAPON_SLOT;
}

void DestructiblesAnd_113(s16 yaw) {
    gArenaWork_0473 = (s16)(BH_DPT_AIM_YAW_OFFSET - yaw);
}

void DestructiblesAnd_114(s32 weapon_slot) {
    gArenaWork_0457 = weapon_slot;
}

void DestructiblesAnd_115(void) {
    void *player_raw = BhDpt_AddrToPtr(gBhState_0019);
    const BhDptShadowEntity *player = player_raw;

    if (player->type_id == BH_DPT_VTYPE_ON_FOOT) {
        AlienHarvesters_008(&gArenaWork_0463, BH_DPT_ANIM_ON_FOOT_ACTION, 0, 0.0f);
    }
}

void DestructiblesAnd_116(s16 anim_id) {
    void *skel_raw = &gArenaWork_0463;
    BhDptSkeletalState *skel = skel_raw;
    s32 skel_addr = BhDpt_PtrToAddrS32(skel);
    void *clip_a_raw = BhDpt_AddrToPtr(skel->clip_a_addr);
    const BhDptAnimClip *clip_a = clip_a_raw;

    if (anim_id >= BH_DPT_ANIM_COUNT) {
        (void)Render_Routine_070(
            clip_a_raw,
            skel_addr,
            BH_DPT_SKELETAL_PART_COUNT,
            (s32)gGameData_0253,
            1);
        return;
    }

    if ((anim_id != skel->anim_id) || (clip_a->asset_id == 0)) {
        void *table_raw = &gGameData_0250;
        const BhDptAnimDef *anim_table = table_raw;
        const BhDptAnimDef *desc = &anim_table[anim_id];

        skel->anim_id = (s32)anim_id;
        (void)Render_Routine_070(
            clip_a_raw,
            skel_addr,
            BH_DPT_SKELETAL_PART_COUNT,
            desc->clip_id,
            1);
        if ((desc->flags & BH_DPT_ANIM_FLAG_ADVANCE) != 0U) {
            Render_Routine_073(clip_a_raw, skel_addr, BH_DPT_SKELETAL_PART_COUNT, desc->init_ticks);
        }
    }
}

void *DestructiblesAnd_117(s16 anim_id) {
    void *table_raw = &gGameData_0250;
    BhDptAnimDef *anim_table = table_raw;

    if (anim_id >= BH_DPT_ANIM_COUNT) {
        return "NO ANIM STORED";
    }
    return anim_table[anim_id].name;
}

void DestructiblesAnd_118(void) {
    void *player_skel_raw = &gArenaWork_0463;
    BhDptSkeletalState *player_skel = player_skel_raw;
    void *partner_skel_raw = &gArenaWork_0474;
    BhDptSkeletalState *partner_skel = partner_skel_raw;
    void *init_bones_raw = &gBhConst_0185;
    s16 *init_bones = init_bones_raw;
    void *trans_raw = &gArenaWork_0458;
    BhDptTransitionState *trans = trans_raw;

    gBhState_0434 = 0;
    gArenaWork_0469 = 0;
    BhDpt_InitSkeletalWork(player_skel, init_bones);

    gArenaWork_0454 = 0;
    gArenaWork_0467 = BH_DPT_DEFAULT_CTRL_FLAGS;
    gArenaWork_0457 = (s32)gBhState_0389;
    gArenaWork_0470 = BH_DPT_DEFAULT_DEATH_MODE;
    gArenaWork_0471 = BH_DPT_DEFAULT_TIMER_471;

    gArenaWork_0477 = 0;
    BhDpt_InitSkeletalWork(partner_skel, init_bones);

    trans->mode = 0;
    trans->sub_state = 0;
    trans->pair_index = 0;
    trans->target_x[0] = 0;
    trans->target_x[1] = 0;
    trans->target_y[0] = 0;
    trans->target_y[1] = 0;
    trans->target_z[0] = 0;
    trans->target_z[1] = 0;
    trans->target_yaw[0] = 0;
    trans->target_yaw[1] = 0;
    trans->target_anim = 0;
}

void DestructiblesAnd_119(void) {
    Render_Routine_065(gArenaWork_0464);
    Render_Routine_065(gArenaWork_0465);
    Render_Routine_065(gArenaWork_0475);
    Render_Routine_065(gArenaWork_0476);
    gBhState_0433 = 0;
}

f32 DestructiblesAnd_120(s16 *origin_pos_ptr, f32 *target_pos_ptr) {
    void *origin_raw = origin_pos_ptr;
    const BhDptPos3s *origin = origin_raw;
    void *target_raw = target_pos_ptr;
    const BhDptVec3f *target = target_raw;
    f32 dx = target->x - (f32)(origin->x / BH_DPT_WORLD_COORD_DIV);
    f32 dy = target->y - (f32)((origin->y / BH_DPT_WORLD_COORD_DIV) + BH_DPT_AIM_ORIGIN_Y_OFFSET);
    f32 dz = target->z - (f32)(origin->z / BH_DPT_WORLD_COORD_DIV);
    f32 horiz_dist = sqrtf((dx * dx) + (dz * dz));
    f32 abs_dy = (dy >= 0.0f) ? dy : -dy;
    u32 pitch_angle = (u32)Core_Routine_035(horiz_dist, abs_dy) & 0xFFFFU;
    f32 pitch_ratio = (f32)((f64)(f32)(((f64)(f32)pitch_angle * BH_DPT_DEG_HALF_TURN) / BH_DPT_TRIG_SCALE) /
                            BH_DPT_AIM_MAX_PITCH_DEG);
    f32 blend;

    if (dy < 0.0f) {
        blend = (f32)(((f64)pitch_ratio * BH_DPT_AIM_CENTER_BLEND) + BH_DPT_AIM_CENTER_BLEND);
    } else {
        blend = (f32)(BH_DPT_AIM_CENTER_BLEND - ((f64)pitch_ratio * BH_DPT_AIM_CENTER_BLEND));
    }

    if (blend < 0.0f) {
        blend = 0.0f;
    }
    if (blend > 1.0f) {
        blend = 1.0f;
    }
    return blend;
}
