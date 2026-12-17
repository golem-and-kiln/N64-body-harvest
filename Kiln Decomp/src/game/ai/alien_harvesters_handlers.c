/* Alien harvester walker leg/shadow rendering, falling leg physics, and terrain/building height probe handlers. */
#include "game_api.h"
#include "ai/alien_harvesters_handlers.h"

STATIC_ASSERT(sizeof(BhHarvesterGfxCmd) == 8, "BhHarvesterGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhHarvesterVtx) == 16, "BhHarvesterVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhHarvesterLegColors) == 9, "BhHarvesterLegColors must be 9 bytes");
STATIC_ASSERT(sizeof(BhHarvesterLeg) == 0x24, "BhHarvesterLeg must be 0x24 bytes");
STATIC_ASSERT(sizeof(BhHarvesterLookAt) == 0x20, "BhHarvesterLookAt must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhHarvesterWalker) == 0x170, "BhHarvesterWalker must be 0x170 bytes");
STATIC_ASSERT(sizeof(BhHarvesterTypeInfo) == 0x16, "BhHarvesterTypeInfo must be 0x16 bytes");
STATIC_ASSERT(sizeof(BhHarvesterActorSlot) == 0x50, "BhHarvesterActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhHarvesterPartNode) == 0x10, "BhHarvesterPartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhHarvesterZoneEntry) == 0x18, "BhHarvesterZoneEntry must be 0x18 bytes");

/* Converts a 32-bit guest virtual address integer into a host void pointer without casts. */
static void *Harvester_ResolveAddr(u32 addr) {
    BhHarvesterAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest/segment address integer without casts. */
static u32 Harvester_EncodeAddr(void *ptr) {
    BhHarvesterAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Appends an 8-byte display list command to gBhState_0023. */
static void Harvester_EmitGfxCmd(u32 w0, u32 w1) {
    void *dl_raw = Harvester_ResolveAddr(gBhState_0023);
    BhHarvesterGfxCmd *cmd = dl_raw;

    gBhState_0023 += (u32)sizeof(BhHarvesterGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Appends a 16-byte vertex record to gBhState_0040. */
static void Harvester_EmitVtx(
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
    void *vtx_raw = Harvester_ResolveAddr(gBhState_0040);
    BhHarvesterVtx *vtx = vtx_raw;

    vtx->x = x;
    vtx->y = y;
    vtx->z = z;
    vtx->flag = 0U;
    vtx->s = s;
    vtx->t = t;
    vtx->r = r;
    vtx->g = g;
    vtx->b = b;
    vtx->a = a;
    gBhState_0040 += (u32)sizeof(BhHarvesterVtx);
}

/* Calls WeaponsAnd_001 with its real signed $v0 query return (-1 when outside buildings). */
static s32 Harvester_QueryGroundZone(s16 pos_x, s16 pos_z, s16 *out_y) {
    void *fn_raw = WeaponsAnd_001;
    BhHarvesterGroundQueryFn query_fn = fn_raw;

    return query_fn(pos_x, pos_z, out_y);
}

/* Evaluates normalized fixed-16 sine in [-1.0, 1.0]. */
static f64 Harvester_FixedSinNorm(u16 angle) {
    return (f64)(f32)sins(angle) / BH_HARVESTER_TRIG_SCALE;
}

/* Evaluates normalized fixed-16 cosine in [-1.0, 1.0]. */
static f64 Harvester_FixedCosNorm(u16 angle) {
    return (f64)(f32)coss(angle) / BH_HARVESTER_TRIG_SCALE;
}

/* Dispatches leg geometry rendering for a hip/knee/foot point triple by archetype style. */
static void Harvester_DrawLegStyle(
    s32 *hip_pos,
    s32 *knee_pos,
    s32 *foot_pos,
    u8 type_id,
    u8 render_style
) {
    switch (render_style) {
    case BH_HARVESTER_STYLE_SEGMENTED_SPIKE:
        AlienHarvesters_073(hip_pos, knee_pos, foot_pos, type_id);
        break;
    case BH_HARVESTER_STYLE_TAPERED_CLAW:
        AlienHarvesters_071(hip_pos, knee_pos, foot_pos, type_id);
        break;
    case BH_HARVESTER_STYLE_JOINTED_BLADE:
        AlienHarvesters_072(hip_pos, knee_pos, foot_pos, type_id);
        break;
    default:
        break;
    }
}

void AlienHarvesters_073(s32 *hip_pos, s32 *knee_pos, s32 *foot_pos, u8 type_id) {
    void *types_raw = &gArenaWork_0797;
    const BhHarvesterTypeInfo *type_table = types_raw;
    void *colors_raw = &gGameData_0263;
    const BhHarvesterLegColors *color_table = colors_raw;
    const BhHarvesterLegColors *era_colors;
    void *hip_raw = hip_pos;
    const BhHarvesterPoint3i *hip = hip_raw;
    void *knee_raw = knee_pos;
    const BhHarvesterPoint3i *knee = knee_raw;
    void *foot_raw = foot_pos;
    const BhHarvesterPoint3i *foot = foot_raw;
    f32 dir[3];
    f32 scaled_dir[3];
    f32 thickness;
    f32 half_width;
    f32 sin_perp;
    f32 cos_perp;
    u16 perp_angle;
    s16 perp_x;
    s16 perp_z;
    s16 half_perp_x;
    s16 half_perp_z;
    s16 fwd_x;
    s16 fwd_y;
    s16 fwd_z;
    u8 dark_r;
    u8 dark_g;
    u8 dark_b;
    s32 axis;

    thickness = (f32)type_table[type_id].leg_thickness;
    half_width = (thickness * 3.0f) / 4.0f;
    if (gGameData_0262 != 0U) {
        half_width *= 4.0f;
        thickness *= 2.0f;
    }

    dir[0] = (f32)(knee->x - hip->x);
    dir[1] = (f32)(knee->y - hip->y);
    dir[2] = (f32)(knee->z - hip->z);
    AlienHarvesters_070(dir, dir);

    perp_angle = (u16)(Core_Routine_035((f32)(hip->z - foot->z), (f32)(hip->x - foot->x)) + BH_HARVESTER_ANGLE_90);
    sin_perp = (f32)Harvester_FixedSinNorm(perp_angle);
    cos_perp = (f32)Harvester_FixedCosNorm(perp_angle);

    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_RDPPIPESYNC, 0U);

    for (axis = 0; axis < 3; axis++) {
        scaled_dir[axis] = dir[axis] * BH_HARVESTER_DIR_SCALE;
    }
    (void)scaled_dir;

    era_colors = &color_table[gBhState_0004 - 1];
    dark_r = (era_colors->foot_r >= BH_HARVESTER_SHADE_BIAS)
        ? (u8)(era_colors->foot_r - BH_HARVESTER_SHADE_BIAS)
        : 0U;
    dark_g = (era_colors->foot_g >= BH_HARVESTER_SHADE_BIAS)
        ? (u8)(era_colors->foot_g - BH_HARVESTER_SHADE_BIAS)
        : 0U;
    dark_b = (era_colors->foot_b >= BH_HARVESTER_SHADE_BIAS)
        ? (u8)(era_colors->foot_b - BH_HARVESTER_SHADE_BIAS)
        : 0U;

    perp_x = (s16)(half_width * sin_perp);
    perp_z = (s16)(half_width * cos_perp);
    half_perp_x = (s16)(perp_x / 2);
    half_perp_z = (s16)(perp_z / 2);
    fwd_x = (s16)(dir[0] * thickness);
    fwd_y = (s16)(dir[1] * thickness);
    fwd_z = (s16)(dir[2] * thickness);

    Harvester_EmitVtx(
        (s16)hip->x,
        (s16)hip->y,
        (s16)hip->z,
        0,
        0,
        era_colors->upper_r,
        era_colors->upper_g,
        era_colors->upper_b,
        BH_HARVESTER_COLOR_ALPHA_OPAQUE
    );
    Harvester_EmitVtx(
        (s16)(knee->x + perp_x + (fwd_x * 3)),
        (s16)(knee->y + fwd_y),
        (s16)(knee->z + perp_z + (fwd_z * 3)),
        BH_HARVESTER_VTX_S_UNIT,
        BH_HARVESTER_VTX_T_HALF,
        era_colors->upper_r,
        era_colors->upper_g,
        era_colors->upper_b,
        BH_HARVESTER_COLOR_ALPHA_OPAQUE
    );
    Harvester_EmitVtx(
        (s16)((knee->x - perp_x) + (fwd_x * 3)),
        (s16)(knee->y + fwd_y),
        (s16)((knee->z - perp_z) + (fwd_z * 3)),
        BH_HARVESTER_VTX_S_UNIT,
        BH_HARVESTER_VTX_T_HALF,
        era_colors->upper_r,
        era_colors->upper_g,
        era_colors->upper_b,
        BH_HARVESTER_COLOR_ALPHA_OPAQUE
    );
    Harvester_EmitVtx(
        (s16)(knee->x + (fwd_x * 4)),
        (s16)(knee->y + (fwd_y * 4) + 5),
        (s16)(knee->z + (fwd_z * 4)),
        BH_HARVESTER_VTX_S_UNIT,
        0,
        era_colors->tip_r,
        era_colors->tip_g,
        era_colors->tip_b,
        BH_HARVESTER_COLOR_ALPHA_OPAQUE
    );
    Harvester_EmitVtx(
        (s16)knee->x,
        (s16)knee->y,
        (s16)knee->z,
        BH_HARVESTER_VTX_S_UNIT,
        0,
        dark_r,
        dark_g,
        dark_b,
        BH_HARVESTER_COLOR_ALPHA_OPAQUE
    );
    Harvester_EmitVtx(
        (s16)(knee->x + half_perp_x),
        (s16)((f32)knee->y - thickness),
        (s16)(knee->z + half_perp_z),
        BH_HARVESTER_VTX_S_UNIT,
        BH_HARVESTER_VTX_T_HALF,
        dark_r,
        dark_g,
        dark_b,
        BH_HARVESTER_COLOR_ALPHA_OPAQUE
    );
    Harvester_EmitVtx(
        (s16)(knee->x - half_perp_x),
        (s16)((f32)knee->y - thickness),
        (s16)(knee->z - half_perp_z),
        BH_HARVESTER_VTX_S_UNIT,
        BH_HARVESTER_VTX_T_HALF,
        dark_r,
        dark_g,
        dark_b,
        BH_HARVESTER_COLOR_ALPHA_OPAQUE
    );
    Harvester_EmitVtx(
        (s16)foot->x,
        (s16)foot->y,
        (s16)foot->z,
        0,
        0,
        era_colors->foot_r,
        era_colors->foot_g,
        era_colors->foot_b,
        BH_HARVESTER_COLOR_ALPHA_OPAQUE
    );
    Harvester_EmitVtx(
        (s16)(foot->x + half_perp_x),
        (s16)((f32)foot->y - thickness),
        (s16)(foot->z + half_perp_z),
        0,
        BH_HARVESTER_VTX_T_HALF,
        era_colors->foot_r,
        era_colors->foot_g,
        era_colors->foot_b,
        BH_HARVESTER_COLOR_ALPHA_OPAQUE
    );
    Harvester_EmitVtx(
        (s16)(foot->x - half_perp_x),
        (s16)((f32)foot->y - thickness),
        (s16)(foot->z - half_perp_z),
        0,
        BH_HARVESTER_VTX_T_HALF,
        era_colors->foot_r,
        era_colors->foot_g,
        era_colors->foot_b,
        BH_HARVESTER_COLOR_ALPHA_OPAQUE
    );

    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_RDPPIPESYNC, 0U);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SET_GEOM, BH_HARVESTER_GFX_GEOM_SHADE);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_CLEAR_GEOM, BH_HARVESTER_GFX_GEOM_SHADING_SM);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_TEXTURE, BH_HARVESTER_GFX_TEX_SCALE_HALF);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETCOMBINE_LEG_HI, BH_HARVESTER_GFX_SETCOMBINE_LEG_LO);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_RDPPIPESYNC, 0U);

    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETTIMG_TEX16, Harvester_EncodeAddr(gRspSegment_0073));
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETTILE_LOAD, BH_HARVESTER_TEX_TILE_LOAD_LEG);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_RDPLOADSYNC, 0U);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_LOADBLOCK, BH_HARVESTER_TEX_LOAD_16X16);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_RDPPIPESYNC, 0U);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETTILE_DRAW_32, BH_HARVESTER_TEX_TILE_DRAW_16X16);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETTILESIZE, BH_HARVESTER_TEX_SIZE_16X16);
    Harvester_EmitGfxCmd(
        BH_HARVESTER_GFX_VTX_LEG_10,
        (gBhState_0040 - (BH_HARVESTER_LEG_VERT_COUNT * BH_HARVESTER_VTX_STRIDE_BYTES)) & BH_HARVESTER_PHYS_ADDR_MASK
    );
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_TRI1, BH_HARVESTER_TRI_LEG_UPPER_0);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_TRI1, BH_HARVESTER_TRI_LEG_UPPER_1);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_TRI1, BH_HARVESTER_TRI_LEG_UPPER_2);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_TRI1, BH_HARVESTER_TRI_LEG_UPPER_3);

    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETTIMG_TEX16, Harvester_EncodeAddr(gRspSegment_0074));
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETTILE_LOAD, BH_HARVESTER_TEX_TILE_LOAD_LEG);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_RDPLOADSYNC, 0U);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_LOADBLOCK, BH_HARVESTER_TEX_LOAD_16X16);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_RDPPIPESYNC, 0U);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETTILE_DRAW_32, BH_HARVESTER_TEX_TILE_DRAW_16X16);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETTILESIZE, BH_HARVESTER_TEX_SIZE_16X16);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_RDPPIPESYNC, 0U);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_TRI1, BH_HARVESTER_TRI_LEG_LOWER_0);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_TRI1, BH_HARVESTER_TRI_LEG_LOWER_1);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_TRI1, BH_HARVESTER_TRI_LEG_LOWER_2);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_TRI1, BH_HARVESTER_TRI_LEG_LOWER_3);

    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_RDPPIPESYNC, 0U);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_TEXTURE_OFF, BH_HARVESTER_GFX_TEX_SCALE_HALF);
}

void AlienHarvesters_074(s32 walker_idx) {
    void *active_raw = &gArenaWork_0514;
    const s8 *walker_active = active_raw;
    void *walkers_raw = &gArenaWork_0516;
    BhHarvesterWalker *walkers = walkers_raw;
    void *types_raw = &gArenaWork_0797;
    const BhHarvesterTypeInfo *type_table = types_raw;
    BhHarvesterWalker *walker;
    const BhHarvesterTypeInfo *type_info;
    s16 radial_step;
    s32 leg_idx;

    if (walker_active[walker_idx] != BH_HARVESTER_WALKER_ACTIVE) {
        return;
    }

    walker = &walkers[walker_idx];
    type_info = &type_table[walker->type_id];
    radial_step = (s16)(type_info->body_height / BH_HARVESTER_STEP_DIVISOR);

    for (leg_idx = 0; leg_idx < BH_HARVESTER_LEG_FALL_COUNT; leg_idx++) {
        BhHarvesterLeg *leg = &walker->legs[leg_idx];

        if (leg->state == BH_HARVESTER_LEG_STATE_FALLING) {
            Vec3s pos;
            Vec3s rot;
            s16 ground_y;
            s16 knee_horiz;
            s16 knee_y;
            s32 hip_pos[3];
            s32 knee_pos[3];
            s32 foot_pos[3];
            s32 radial_dist;
            s32 tri_idx;
            s16 leg_yaw;
            u16 leg_angle;
            f64 cos_leg;
            f64 sin_leg;

            Harvester_EmitGfxCmd(BH_HARVESTER_GFX_RDPPIPESYNC, 0U);

            if (leg_idx < 3) {
                leg_yaw = (s16)(BH_HARVESTER_ANGLE_90 - ((type_info->leg_angle_step * leg_idx) + type_info->base_leg_angle));
            } else {
                leg_yaw = (s16)(((type_info->leg_angle_step * (leg_idx - 3)) + type_info->base_leg_angle) - BH_HARVESTER_ANGLE_90);
            }
            leg_angle = (u16)leg_yaw;

            rot.x = (s16)(walker->yaw + BH_HARVESTER_ANGLE_90);
            if ((leg_idx % 2) == 1) {
                rot.y = (s16)(walker->anim_timer * BH_HARVESTER_FALL_YAW_ODD);
            } else {
                rot.y = (s16)((s32)walker->anim_timer * BH_HARVESTER_FALL_YAW_EVEN);
            }
            tri_idx = leg_idx % 3;
            rot.z = (s16)(walker->anim_timer * BH_HARVESTER_FALL_ROLL_STEP * tri_idx);
            radial_dist = (tri_idx * radial_step) + BH_HARVESTER_RADIAL_BASE;

            pos.x = (s16)(s32)((f64)walker->pos_x - (Harvester_FixedCosNorm(leg_angle) * (f64)((s32)walker->anim_timer * radial_dist)));
            (void)Harvester_QueryGroundZone((s16)walker->pos_x, (s16)walker->pos_z, &ground_y);
            pos.y = (s16)(ground_y + walker->y_offset);
            pos.z = (s16)(s32)((f64)walker->pos_z - (Harvester_FixedSinNorm(leg_angle) * (f64)((s32)walker->anim_timer * radial_dist)));

            if (walker->state == BH_HARVESTER_STATE_SINKING) {
                s16 max_y = (s16)(gArenaWork_0009 - BH_HARVESTER_FALL_CEILING_OFFSET);

                if (pos.y > max_y) {
                    pos.y = max_y;
                }
            }

            gBhState_0024 += (s32)BH_HARVESTER_MTX_SIZE_BYTES;
            Render_Routine_003(&pos.x, &rot.x, NULL, Harvester_ResolveAddr((u32)gBhState_0024));
            Harvester_EmitGfxCmd(BH_HARVESTER_GFX_MTX_MODEL_PUSH, (u32)gBhState_0024 & BH_HARVESTER_PHYS_ADDR_MASK);
            gBhState_0024 += (s32)BH_HARVESTER_MTX_SIZE_BYTES;

            cos_leg = Harvester_FixedCosNorm(leg_angle);
            sin_leg = Harvester_FixedSinNorm(leg_angle);

            foot_pos[0] = (s32)(cos_leg * (f64)type_info->foot_radius);
            foot_pos[1] = (s32)type_info->body_height;
            foot_pos[2] = (s32)(sin_leg * (f64)type_info->foot_radius);

            hip_pos[0] = (s32)(Harvester_FixedCosNorm(leg_angle) * (f64)type_info->leg_reach_radius);
            hip_pos[1] = 0;
            hip_pos[2] = (s32)(Harvester_FixedSinNorm(leg_angle) * (f64)type_info->leg_reach_radius);

            AlienHarvesters_065(
                walker,
                type_info->foot_radius,
                (s16)foot_pos[1],
                (s16)type_info->leg_reach_radius,
                0,
                &knee_horiz,
                &knee_y
            );

            knee_pos[0] = (s32)(Harvester_FixedCosNorm(leg_angle) * (f64)knee_horiz);
            knee_pos[1] = (s32)knee_y;
            knee_pos[2] = (s32)(Harvester_FixedSinNorm(leg_angle) * (f64)knee_horiz);

            Harvester_DrawLegStyle(hip_pos, knee_pos, foot_pos, walker->type_id, type_info->render_style);

            if (walker->state == BH_HARVESTER_STATE_SHATTERING) {
                s16 tip_x = (s16)(foot_pos[0] + pos.x);
                s16 tip_y = (s16)(foot_pos[1] + pos.y);
                s16 tip_z = (s16)(foot_pos[2] + pos.z);

                if (walker->anim_timer == 1U) {
                    (void)DestructiblesAnd_034(tip_x, tip_y, tip_z, BH_HARVESTER_SPLASH_SCALE, 0U, NULL);
                }
                PlayerControl_079(tip_x, tip_y, tip_z, leg->leg_type, 0U);
                (void)Harvester_QueryGroundZone(pos.x, pos.z, &ground_y);
                if (ground_y >= pos.y) {
                    leg->state = BH_HARVESTER_LEG_STATE_DEAD;
                    (void)DestructiblesAnd_034(pos.x, ground_y, pos.z, BH_HARVESTER_SPLASH_SCALE, 0U, NULL);
                }
            }

            Harvester_EmitGfxCmd(BH_HARVESTER_GFX_POPMTX, 0U);
        }
    }
}

void AlienHarvesters_075(s32 walker_idx) {
    void *active_raw = &gArenaWork_0514;
    const s8 *walker_active = active_raw;
    void *walkers_raw = &gArenaWork_0516;
    BhHarvesterWalker *walkers = walkers_raw;
    void *types_raw = &gArenaWork_0797;
    const BhHarvesterTypeInfo *type_table = types_raw;
    void *player_raw = Harvester_ResolveAddr(gBhState_0214);
    const BhHarvesterPlayerPos *player_pos = player_raw;
    BhHarvesterWalker *walker;
    const BhHarvesterTypeInfo *type_info;
    u8 actor_idx;
    s32 leg_count;
    s32 leg_idx;

    if (walker_active[walker_idx] != BH_HARVESTER_WALKER_ACTIVE) {
        return;
    }

    walker = &walkers[walker_idx];
    actor_idx = walker->actor_idx;
    type_info = &type_table[walker->type_id];

    if ((PlayerControl_021(
             (s16)walker->pos_x,
             (s16)walker->pos_z,
             type_info->leg_reach_radius,
             (s16)(s32)player_pos->x,
             (s16)(s32)player_pos->z,
             BH_HARVESTER_CAMERA_RANGE_BASE - gBhState_0416
         ) == 0) &&
        (walker->state != BH_HARVESTER_STATE_SINKING)) {
        return;
    }

    if (type_info->render_style != BH_HARVESTER_STYLE_SEGMENTED_SPIKE) {
        u8 mtx_scratch[BH_HARVESTER_MTX_SIZE_BYTES];
        BhHarvesterLookAtReflectBridge lookat_bridge;
        u32 lookat_y_addr = Harvester_EncodeAddr(walker->lookat.light_y);
        u32 lookat_x_addr = Harvester_EncodeAddr(walker->lookat.light_x);

        Harvester_EmitGfxCmd(BH_HARVESTER_GFX_RDPPIPESYNC, 0U);
        lookat_bridge.sdk_rotate_rpy_fn = guRotateRPY;
        lookat_bridge.lookat_reflect_fn(
            mtx_scratch,
            &walker->lookat,
            0.0f,
            0.0f,
            0.0f,
            0.0f,
            0.0f,
            50.0f,
            0.0f,
            1.0f,
            0.0f
        );
        Harvester_EmitGfxCmd(BH_HARVESTER_GFX_MOVEMEM_LOOKATY, lookat_y_addr);
        Harvester_EmitGfxCmd(BH_HARVESTER_GFX_MOVEMEM_LOOKATX, lookat_x_addr);
        Harvester_EmitGfxCmd(BH_HARVESTER_GFX_RDPPIPESYNC, 0U);
    }

    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETPRIMCOLOR_0, BH_HARVESTER_GFX_PRIM_WHITE);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETPRIMCOLOR_4, BH_HARVESTER_GFX_PRIM_WHITE);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETPRIMCOLOR_20, BH_HARVESTER_GFX_PRIM_SHADOW_GRAY);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETPRIMCOLOR_24, BH_HARVESTER_GFX_PRIM_SHADOW_GRAY);

    if ((walker->state == BH_HARVESTER_STATE_COLLAPSING) ||
        (walker->state == BH_HARVESTER_STATE_SHATTERING) ||
        (walker->state == BH_HARVESTER_STATE_SINKING)) {
        AlienHarvesters_074(walker_idx);
    }

    if (walker->state == BH_HARVESTER_STATE_STATIONARY) {
        void *actors_raw = &gBhState_0007;
        const BhHarvesterActorSlot *actors = actors_raw;
        const BhHarvesterActorSlot *actor = &actors[actor_idx];
        void *parts_raw = &gArenaWork_0002;
        const BhHarvesterPartNode *parts = parts_raw;
        const BhHarvesterPartNode *root_part = &parts[actor->root_part_idx];
        Vec3s base_pos;
        Vec3s base_rot;

        base_pos.x = actor->pos_x;
        base_pos.y = (s16)(root_part->pos_y + actor->pos_y);
        base_pos.z = actor->pos_z;
        Render_Routine_003(&base_pos.x, NULL, NULL, Harvester_ResolveAddr((u32)gBhState_0024));
        Harvester_EmitGfxCmd(BH_HARVESTER_GFX_MTX_MODEL_PUSH, (u32)gBhState_0024 & BH_HARVESTER_PHYS_ADDR_MASK);
        gBhState_0024 += (s32)BH_HARVESTER_MTX_SIZE_BYTES;

        base_rot.x = (s16)-walker->yaw;
        base_rot.y = (s16)-(s16)root_part->rot_y;
        base_rot.z = 0;
        Render_Routine_003(NULL, &base_rot.x, NULL, Harvester_ResolveAddr((u32)gBhState_0024));
        Harvester_EmitGfxCmd(BH_HARVESTER_GFX_MTX_MODEL_NOPUSH, (u32)gBhState_0024 & BH_HARVESTER_PHYS_ADDR_MASK);
        gBhState_0024 += (s32)BH_HARVESTER_MTX_SIZE_BYTES;

        base_pos.y = walker->y_offset;
        base_pos.x = (s16)-base_pos.x;
        base_pos.y = (s16)-base_pos.y;
        base_pos.z = (s16)-base_pos.z;
        Render_Routine_003(&base_pos.x, NULL, NULL, Harvester_ResolveAddr((u32)gBhState_0024));
        Harvester_EmitGfxCmd(BH_HARVESTER_GFX_MTX_MODEL_NOPUSH, (u32)gBhState_0024 & BH_HARVESTER_PHYS_ADDR_MASK);
        gBhState_0024 += (s32)BH_HARVESTER_MTX_SIZE_BYTES;
    }

    leg_count = (s32)type_info->leg_count;
    for (leg_idx = 0; leg_idx < leg_count; leg_idx++) {
        const BhHarvesterLeg *leg = &walker->legs[leg_idx];

        if (leg->state == BH_HARVESTER_LEG_STATE_ACTIVE) {
            s32 hip_pos[3];
            s32 knee_pos[3];
            s32 foot_pos[3];

            hip_pos[0] = (s32)leg->hip_x;
            hip_pos[1] = (walker->state == BH_HARVESTER_STATE_STATIONARY)
                ? (s32)walker->y_offset
                : (s32)leg->hip_y;
            hip_pos[2] = (s32)leg->hip_z;

            foot_pos[0] = (s32)leg->foot_x;
            foot_pos[1] = (s32)leg->foot_y;
            foot_pos[2] = (s32)leg->foot_z;

            knee_pos[0] = (s32)leg->knee_x;
            knee_pos[1] = (s32)leg->knee_y;
            knee_pos[2] = (s32)leg->knee_z;

            if (walker->state == BH_HARVESTER_STATE_SHATTERING) {
                knee_pos[0] += (Core_Routine_037() % BH_HARVESTER_JITTER_MOD) - BH_HARVESTER_JITTER_BIAS;
                knee_pos[2] += (Core_Routine_037() % BH_HARVESTER_JITTER_MOD) - BH_HARVESTER_JITTER_BIAS;
            }

            Harvester_DrawLegStyle(hip_pos, knee_pos, foot_pos, walker->type_id, type_info->render_style);
        }
    }

    if ((walker->state & BH_HARVESTER_STATE_STATIONARY) != 0U) {
        Harvester_EmitGfxCmd(BH_HARVESTER_GFX_POPMTX, 0U);
    }
}

void AlienHarvesters_076(s32 walker_idx) {
    void *active_raw = &gArenaWork_0514;
    const s8 *walker_active = active_raw;
    void *walkers_raw = &gArenaWork_0516;
    BhHarvesterWalker *walkers = walkers_raw;
    void *types_raw = &gArenaWork_0797;
    const BhHarvesterTypeInfo *type_table = types_raw;
    void *player_raw = Harvester_ResolveAddr(gBhState_0214);
    const BhHarvesterPlayerPos *player_pos = player_raw;
    BhHarvesterWalker *walker;
    const BhHarvesterTypeInfo *type_info;
    s16 ground_y;
    s16 shadow_half_width;
    s32 leg_count;
    s32 leg_idx;

    if (walker_active[walker_idx] != BH_HARVESTER_WALKER_ACTIVE) {
        return;
    }

    walker = &walkers[walker_idx];
    if (Harvester_QueryGroundZone((s16)walker->pos_x, (s16)walker->pos_z, &ground_y) != BH_HARVESTER_ZONE_NONE) {
        return;
    }
    if (walker->state == BH_HARVESTER_STATE_STATIONARY) {
        return;
    }

    type_info = &type_table[walker->type_id];
    shadow_half_width = type_info->leg_thickness;
    if (gGameData_0262 != 0U) {
        shadow_half_width *= 2;
    }

    if (PlayerControl_021(
            (s16)walker->pos_x,
            (s16)walker->pos_z,
            type_info->leg_reach_radius,
            (s16)(s32)player_pos->x,
            (s16)(s32)player_pos->z,
            BH_HARVESTER_CAMERA_RANGE_BASE - gBhState_0416
        ) == 0) {
        return;
    }

    if (DestructiblesAnd_107(
            (s16)walker->pos_x,
            PlayerControl_012((s16)walker->pos_x, (s16)walker->pos_z) >> BH_HARVESTER_HEIGHT_SHIFT,
            (s16)walker->pos_z
        ) != 0) {
        return;
    }

    leg_count = (s32)type_info->leg_count;
    for (leg_idx = 0; leg_idx < leg_count; leg_idx++) {
        const BhHarvesterLeg *leg = &walker->legs[leg_idx];

        if (leg->state == BH_HARVESTER_LEG_STATE_ACTIVE) {
            s16 yaw_angle = ((walker->state & BH_HARVESTER_STATE_FLAG_ALT_YAW) != 0U)
                ? walker->target_yaw
                : walker->yaw;
            u16 dir_angle;
            s16 dx;
            s16 dz;
            s16 third_dx;
            s16 third_dz;
            s16 foot_y;
            s16 knee_y_ground;
            s16 hip_y_ground;

            if (leg_idx >= (leg_count / 2)) {
                yaw_angle = (s16)(yaw_angle + BH_HARVESTER_ANGLE_180);
            }
            dir_angle = (u16)yaw_angle;

            dx = (s16)(s32)(Harvester_FixedCosNorm(dir_angle) * (f64)shadow_half_width);
            dz = (s16)(s32)(Harvester_FixedSinNorm(dir_angle) * (f64)shadow_half_width);
            foot_y = (s16)(PlayerControl_012(leg->foot_x, leg->foot_z) >> BH_HARVESTER_HEIGHT_SHIFT);
            third_dx = (s16)(dx / 3);
            third_dz = (s16)(dz / 3);

            Harvester_EmitVtx(
                (s16)(leg->foot_x + third_dx),
                foot_y,
                (s16)(leg->foot_z + third_dz),
                BH_HARVESTER_SHAD_VTX_S_1,
                0,
                0U,
                0U,
                0U,
                0U
            );
            Harvester_EmitVtx(
                (s16)(leg->foot_x - third_dx),
                foot_y,
                (s16)(leg->foot_z - third_dz),
                BH_HARVESTER_SHAD_VTX_S_2,
                0,
                0U,
                0U,
                0U,
                0U
            );

            (void)Harvester_QueryGroundZone(leg->hip_x, leg->hip_z, &hip_y_ground);
            Harvester_EmitVtx(
                leg->hip_x,
                hip_y_ground,
                leg->hip_z,
                BH_HARVESTER_SHAD_VTX_S_0,
                0,
                0U,
                0U,
                0U,
                BH_HARVESTER_SHADOW_ALPHA
            );

            (void)Harvester_QueryGroundZone((s16)(leg->knee_x + dx), (s16)(leg->knee_z + dz), &knee_y_ground);
            Harvester_EmitVtx(
                (s16)(leg->knee_x + dx),
                knee_y_ground,
                (s16)(leg->knee_z + dz),
                0,
                BH_HARVESTER_SHAD_VTX_T_1,
                0U,
                0U,
                0U,
                BH_HARVESTER_SHADOW_ALPHA
            );

            (void)Harvester_QueryGroundZone((s16)(leg->knee_x - dx), (s16)(leg->knee_z - dz), &knee_y_ground);
            Harvester_EmitVtx(
                (s16)(leg->knee_x - dx),
                knee_y_ground,
                (s16)(leg->knee_z - dz),
                BH_HARVESTER_SHAD_VTX_S_1,
                BH_HARVESTER_SHAD_VTX_T_1,
                0U,
                0U,
                0U,
                BH_HARVESTER_SHADOW_ALPHA
            );

            if (leg_idx >= ((s32)type_info->leg_count / 2)) {
                u16 side_angle = (u16)(yaw_angle + BH_HARVESTER_ANGLE_90);

                (void)coss(side_angle);
                (void)sins(side_angle);
            } else {
                u16 side_angle = (u16)(yaw_angle - BH_HARVESTER_ANGLE_90);

                (void)coss(side_angle);
                (void)sins(side_angle);
            }

            if (leg_count != BH_HARVESTER_LEG_MAX_COUNT) {
                Harvester_EmitGfxCmd(
                    BH_HARVESTER_GFX_VTX_SHADOW_5,
                    (gBhState_0040 - (BH_HARVESTER_SHAD_VERT_COUNT * BH_HARVESTER_VTX_STRIDE_BYTES)) & BH_HARVESTER_PHYS_ADDR_MASK
                );
                Harvester_EmitGfxCmd(BH_HARVESTER_GFX_TRI1, BH_HARVESTER_TRI_SHADOW_0);
                Harvester_EmitGfxCmd(BH_HARVESTER_GFX_TRI1, BH_HARVESTER_TRI_SHADOW_1);
                Harvester_EmitGfxCmd(BH_HARVESTER_GFX_TRI1, BH_HARVESTER_TRI_SHADOW_2);
            }
        }
    }
}

void AlienHarvesters_077(void) {
    s32 walker_idx;

    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_RDPPIPESYNC, 0U);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETCOMBINE_SHD_HI, BH_HARVESTER_GFX_SETCOMBINE_SHD_LO);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_TEXTURE_OFF, BH_HARVESTER_GFX_TEX_SCALE_HALF);

    for (walker_idx = 0; walker_idx < BH_HARVESTER_WALKER_COUNT; walker_idx++) {
        AlienHarvesters_076(walker_idx);
    }

    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_RDPPIPESYNC, 0U);
}

void AlienHarvesters_078(void) {
    s32 walker_idx;

    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_RDPPIPESYNC, 0U);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_CLEAR_GEOM, BH_HARVESTER_GFX_GEOM_ALL_LOWER);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETOTHERMODE_H_13, BH_HARVESTER_GFX_OMH_TLUT_NONE);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_RDPPIPESYNC, 0U);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETOTHERMODE_H_14, BH_HARVESTER_GFX_OMH_CYCLE_2);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_CLEAR_GEOM, BH_HARVESTER_GFX_GEOM_LOD_TEXGEN);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SET_GEOM, BH_HARVESTER_GFX_GEOM_Z_LIGHT_TEX);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETOTHERMODE_L, BH_HARVESTER_GFX_RMODE_TRN_Z);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETOTHERMODE_H_06, BH_HARVESTER_GFX_OMH_TEX_PERSP);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETOTHERMODE_H_13, BH_HARVESTER_GFX_OMH_TLUT_NONE);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETOTHERMODE_H_10, 0U);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETOTHERMODE_H_0C, BH_HARVESTER_GFX_OMH_TF_BILERP);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETCOMBINE_BDY_HI, BH_HARVESTER_GFX_SETCOMBINE_BDY_LO);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETTILESIZE, BH_HARVESTER_TEX_SIZE_32X32);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_TEXTURE, BH_HARVESTER_GFX_TEX_SCALE_SHADOW);
    Harvester_EmitGfxCmd(
        BH_HARVESTER_GFX_SETTIMG_TEX16,
        Harvester_EncodeAddr(gRspSegment_0122) & BH_HARVESTER_PHYS_ADDR_MASK
    );
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETTILE_LOAD, BH_HARVESTER_TEX_TILE_LOAD_32X32);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_RDPLOADSYNC, 0U);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_LOADBLOCK, BH_HARVESTER_TEX_LOAD_32X32);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_RDPPIPESYNC, 0U);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETTILE_DRAW_64, BH_HARVESTER_TEX_TILE_DRAW_32X32);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETTILESIZE, BH_HARVESTER_TEX_SIZE_32_ST);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_RDPPIPESYNC, 0U);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_RDPTILESYNC, 0U);

    for (walker_idx = 0; walker_idx < BH_HARVESTER_WALKER_COUNT; walker_idx++) {
        AlienHarvesters_075(walker_idx);
    }

    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_RDPPIPESYNC, 0U);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_CLEAR_GEOM, BH_HARVESTER_GFX_GEOM_TEXGEN);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SET_GEOM, BH_HARVESTER_GFX_GEOM_FOG_SHADE);
    Harvester_EmitGfxCmd(BH_HARVESTER_GFX_SETOTHERMODE_H_14, BH_HARVESTER_GFX_OMH_CYCLE_2);
}

s32 AlienHarvesters_079(s32 value) {
    return value * value;
}

s16 AlienHarvesters_080(s16 angle_a, s16 angle_b) {
    s32 diff = (s32)(s16)(angle_a - angle_b);

    if (diff >= BH_HARVESTER_ANGLE_WRAP_HALF) {
        return (s16)(BH_HARVESTER_ANGLE_WRAP_FULL - diff);
    }
    if (diff < -BH_HARVESTER_ANGLE_WRAP_HALF) {
        return (s16)(diff + BH_HARVESTER_ANGLE_WRAP_FULL);
    }
    return (s16)diff;
}

void AlienHarvesters_081(s16 pos_x, s16 *out_y, s16 pos_z) {
    s32 dx_sq = AlienHarvesters_079((s32)pos_x - (s32)gArenaWork_0584);
    s32 dz_sq = AlienHarvesters_079((s32)pos_z - (s32)gArenaWork_0585);

    if ((u32)(dz_sq + dx_sq) < BH_HARVESTER_PROXIMITY_DIST_SQ) {
        *out_y = (s16)(*out_y + BH_HARVESTER_PROXIMITY_Y_BOOST);
    }
}

s16 AlienHarvesters_082(s16 pos_x, s16 pos_z) {
    return (s16)(PlayerControl_012(pos_x, pos_z) >> BH_HARVESTER_HEIGHT_SHIFT);
}

s16 AlienHarvesters_083(
    s16 pos_x,
    s16 pos_z,
    s16 *out_terrain_y,
    s16 *out_top_y,
    s16 *out_floor_y
) {
    s16 query_y;
    s32 zone_idx;

    *out_terrain_y = (s16)(PlayerControl_013(pos_x, pos_z) >> BH_HARVESTER_HEIGHT_SHIFT);
    zone_idx = Harvester_QueryGroundZone(pos_x, pos_z, &query_y);
    if (zone_idx != BH_HARVESTER_ZONE_NONE) {
        void *zones_raw = &gBhState_0034;
        const BhHarvesterZoneEntry *zones = zones_raw;

        *out_top_y = zones[zone_idx].top_y;
        *out_floor_y = query_y;
    } else {
        *out_top_y = *out_terrain_y;
        *out_floor_y = *out_terrain_y;
    }

    return (s16)zone_idx;
}

s16 AlienHarvesters_084(
    s16 pos_x,
    s16 pos_z,
    s16 *out_terrain_y,
    s16 *out_top_y,
    s16 *out_floor_y,
    s16 *out_snap_x,
    s32 out_snap_z_addr
) {
    void *fn_raw = WeaponsAnd_002;
    BhHarvesterSnapBuildingPosFn snap_fn = fn_raw;
    void *snap_z_raw = Harvester_ResolveAddr((u32)out_snap_z_addr);
    s16 *out_snap_z = snap_z_raw;
    s16 query_y;
    s16 zone_idx;

    *out_terrain_y = (s16)(PlayerControl_013(pos_x, pos_z) >> BH_HARVESTER_HEIGHT_SHIFT);
    zone_idx = snap_fn(pos_x, pos_z, &query_y, out_snap_x, out_snap_z);
    if (zone_idx != BH_HARVESTER_ZONE_NONE) {
        void *zones_raw = &gBhState_0034;
        const BhHarvesterZoneEntry *zones = zones_raw;

        *out_top_y = zones[zone_idx].top_y;
        *out_floor_y = query_y;
    } else {
        *out_top_y = *out_terrain_y;
        *out_floor_y = *out_terrain_y;
    }

    return zone_idx;
}
