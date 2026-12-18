/* Vehicle sub-part turret matrix composition, aim vector/muzzle transform calculation, vehicle placement, and exhaust flame rendering. */
#include "game_api.h"
#include "vehicles/vehicle_physics_and_turrets_helpers.h"

STATIC_ASSERT(sizeof(BhVhModelPart) == 0x10, "BhVhModelPart must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhVhPlayerStats) == 0x38, "BhVhPlayerStats must be 0x38 bytes");
STATIC_ASSERT(sizeof(BhVhEntity) == 0x5C, "BhVhEntity must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhVhVehicleType) == 0x70, "BhVhVehicleType must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhVhRenderTableEntry) == 0x0A, "BhVhRenderTableEntry must be 0x0A bytes");
STATIC_ASSERT(sizeof(BhVhGfxCmd) == 0x08, "BhVhGfxCmd must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhVhVtx) == 0x10, "BhVhVtx must be 0x10 bytes");

/* Converts a 32-bit guest virtual address to a host pointer without plain casts. */
static void *BhVh_AddrToPtr(u32 addr) {
    BhVhAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer to a 32-bit guest virtual address without plain casts. */
static u32 BhVh_PtrToAddr(const void *ptr) {
    BhVhAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base pointer to the gGameData_0269 vehicle/model part descriptor array. */
static BhVhModelPart *BhVh_GetModelParts(void) {
    void *parts_raw = &gGameData_0269;

    return parts_raw;
}

/* Returns a typed Vec3s view of the shared gBhState_0020 translation scratchpad. */
static Vec3s *BhVh_GetPosVec(void) {
    void *pos_raw = &gBhState_0020;

    return pos_raw;
}

/* Returns a typed Vec3s view of the shared gBhState_0021 rotation scratchpad. */
static Vec3s *BhVh_GetRotVec(void) {
    void *rot_raw = &gBhState_0021;

    return rot_raw;
}

/* Invokes the binary's 3-argument guMtxCatL mapped under guAlign in bh_sdk.h. */
static void BhVh_MtxCatL(void *m, void *n, void *res) {
    BhVhSdkFnBridge bridge;

    bridge.sdk_align_fn = guAlign;
    bridge.mtx_cat_l_fn(m, n, res);
}

/* Invokes the binary's 7-argument guMtxXFML mapped under guMtxCatL in bh_sdk.h. */
static void BhVh_MtxXfmL(void *m, f32 x, f32 y, f32 z, f32 *out_x, f32 *out_y, f32 *out_z) {
    BhVhSdkFnBridge bridge;

    bridge.sdk_mtx_cat_l_fn = guMtxCatL;
    bridge.mtx_xfm_l_fn(m, x, y, z, out_x, out_y, out_z);
}

/* Appends an 8-byte display list command to gBhState_0023. */
static void BhVh_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhVh_AddrToPtr(gBhState_0023);
    BhVhGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhVhGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Emits a matrix display list command for the current gBhState_0024 matrix and advances the matrix cursor. */
static void BhVh_EmitCurrentMtxCmd(u32 mtx_cmd_w0) {
    BhVh_EmitGfxCmd(mtx_cmd_w0, (u32)gBhState_0024 & BH_VH_PHYS_ADDR_MASK);
    gBhState_0024 += (s32)BH_VH_MTX_SIZE_BYTES;
}

void VehiclePhysics_013(u8 part_idx) {
    BhVhModelPart *parts = BhVh_GetModelParts();
    Vec3s *rot = BhVh_GetRotVec();
    void *mtx_raw = BhVh_AddrToPtr((u32)gBhState_0024);

    rot->x = 0;
    rot->y = 0;
    rot->z = gArenaWork_0630;
    Render_Routine_003(&parts[part_idx].pos_x, rot, NULL, mtx_raw);
    BhVh_MtxCatL(mtx_raw, &gArenaWork_0626, &gArenaWork_0626);
}

void VehiclePhysics_014(u8 part_idx) {
    BhVhModelPart *parts = BhVh_GetModelParts();
    void *stats_raw = BhVh_AddrToPtr(gBhState_0214);
    const BhVhPlayerStats *stats = stats_raw;
    Vec3s *rot = BhVh_GetRotVec();
    void *mtx_raw = BhVh_AddrToPtr((u32)gBhState_0024);

    rot->y = 0;
    rot->z = 0;
    rot->x = stats->aim_yaw;
    Render_Routine_003(&parts[part_idx].pos_x, rot, NULL, mtx_raw);
    BhVh_MtxCatL(mtx_raw, &gArenaWork_0626, &gArenaWork_0626);
}

void VehiclePhysics_015(s32 part_idx) {
    BhVhModelPart *parts = BhVh_GetModelParts();
    void *stats_raw = BhVh_AddrToPtr(gBhState_0214);
    BhVhPlayerStats *stats = stats_raw;
    Vec3s *rot = BhVh_GetRotVec();
    s16 yaw = stats->aim_yaw;

    if (yaw < 0) {
        yaw = 0;
    }
    if (yaw >= BH_VH_TURRET_YAW_MAX_EXCL) {
        stats->aim_yaw = BH_VH_TURRET_YAW_CLAMP;
        yaw = BH_VH_TURRET_YAW_CLAMP;
    }

    rot->x = yaw;
    rot->y = 0;
    rot->z = 0;
    Render_Routine_003(&parts[part_idx].pos_x, rot, NULL, BhVh_AddrToPtr((u32)gBhState_0024));
}

void VehiclePhysics_016(s32 part_idx) {
    BhVhModelPart *parts = BhVh_GetModelParts();
    void *stats_raw = BhVh_AddrToPtr(gBhState_0214);
    BhVhPlayerStats *stats = stats_raw;
    Vec3s *rot = BhVh_GetRotVec();
    s16 yaw = stats->aim_yaw;

    if (yaw < -BH_VH_TURRET_YAW_CLAMP) {
        stats->aim_yaw = -BH_VH_TURRET_YAW_CLAMP;
        yaw = -BH_VH_TURRET_YAW_CLAMP;
    }
    if (yaw > 0) {
        yaw = 0;
    }

    rot->x = yaw;
    rot->y = 0;
    rot->z = 0;
    Render_Routine_003(&parts[part_idx].pos_x, rot, NULL, BhVh_AddrToPtr((u32)gBhState_0024));
}

void VehiclePhysics_017(u8 part_idx) {
    BhVhModelPart *parts = BhVh_GetModelParts();
    Vec3s *rot = BhVh_GetRotVec();
    void *mtx_raw = BhVh_AddrToPtr((u32)gBhState_0024);

    rot->x = 0;
    rot->y = 0;
    rot->z = (s16)(-gArenaWork_0638);
    Render_Routine_003(&parts[part_idx].pos_x, rot, NULL, mtx_raw);
    BhVh_MtxCatL(&gArenaWork_0626, mtx_raw, &gArenaWork_0626);
}

void VehiclePhysics_018(u8 part_idx) {
    BhVhModelPart *parts = BhVh_GetModelParts();
    Vec3s *rot = BhVh_GetRotVec();
    void *mtx_raw = BhVh_AddrToPtr((u32)gBhState_0024);

    rot->x = 0;
    rot->y = 0;
    rot->z = (s16)(BH_VH_PITCH_OFFSET_NEG_FB4 - gArenaWork_0638);
    Render_Routine_003(&parts[part_idx].pos_x, rot, NULL, mtx_raw);
    BhVh_MtxCatL(&gArenaWork_0626, mtx_raw, &gArenaWork_0626);
}

void VehiclePhysics_019(u8 part_idx) {
    BhVhModelPart *parts = BhVh_GetModelParts();
    BhVhModelPart *part = &parts[part_idx];
    void *player_raw = BhVh_AddrToPtr(gBhState_0019);
    const BhVhEntity *player = player_raw;
    Vec3s *rot = BhVh_GetRotVec();
    void *mtx_raw = BhVh_AddrToPtr((u32)gBhState_0024);
    f32 base_x;
    f32 base_y;
    f32 base_z;
    f32 tip_x;
    f32 tip_y;
    f32 tip_z;
    f32 dx;
    f32 dz;
    f32 horiz_dist;

    rot->x = 0;
    rot->y = 0;
    if (player->type_id == BH_VH_VTYPE_TURRET_13) {
        rot->z = (s16)(-gArenaWork_0638);
    } else {
        rot->z = 0;
    }

    Render_Routine_003(&part->pos_x, rot, NULL, mtx_raw);
    BhVh_MtxCatL(mtx_raw, &gArenaWork_0626, &gArenaWork_0626);

    BhVh_MtxXfmL(&gArenaWork_0626, 0.0f, 0.0f, 0.0f, &base_x, &base_y, &base_z);
    BhVh_MtxXfmL(&gArenaWork_0626, 0.0f, 0.0f, BH_VH_AIM_PROBE_DIST, &tip_x, &tip_y, &tip_z);

    dx = tip_x - base_x;
    tip_y -= base_y;
    dz = tip_z - base_z;

    gArenaWork_0613 = (s16)(BH_VH_ANGLE_90 - Core_Routine_035(dx, dz));
    horiz_dist = sqrtf((dx * dx) + (dz * dz));
    gArenaWork_0614 = (s16)(-Core_Routine_035(horiz_dist, tip_y));

    /* Adjacent model part entries (+1 and +4) supply local emitter/muzzle offsets. */
    BhVh_MtxXfmL(
        &gArenaWork_0626,
        (f32)parts[part_idx + 1].pos_x,
        (f32)parts[part_idx + 1].pos_y,
        (f32)parts[part_idx + 1].pos_z,
        &gArenaWork_0616,
        &gArenaWork_0617,
        &gArenaWork_0618
    );
    BhVh_MtxXfmL(
        &gArenaWork_0626,
        (f32)parts[part_idx + 4].pos_x,
        (f32)parts[part_idx + 4].pos_y,
        (f32)parts[part_idx + 4].pos_z,
        &gArenaWork_0619,
        &gArenaWork_0620,
        &gArenaWork_0621
    );
}

void VehiclePhysics_020(s32 part_idx) {
    BhVhModelPart *parts = BhVh_GetModelParts();
    Vec3s *rot = BhVh_GetRotVec();

    rot->x = 0;
    if ((part_idx & 1) != 0) {
        rot->y = gArenaWork_0574;
    } else {
        rot->y = (s16)(-gArenaWork_0574);
    }
    rot->z = 0;

    Render_Routine_003(&parts[part_idx].pos_x, rot, NULL, BhVh_AddrToPtr((u32)gBhState_0024));
}

void VehiclePhysics_021(s32 part_idx) {
    BhVhModelPart *parts = BhVh_GetModelParts();
    const BhVhModelPart *part = &parts[part_idx];
    Vec3s *pos = BhVh_GetPosVec();

    pos->x = part->pos_x;
    pos->y = part->pos_y;
    pos->z = (s16)(part->pos_z - gArenaWork_0570);
    Render_Routine_003(&pos->x, NULL, NULL, BhVh_AddrToPtr((u32)gBhState_0024));
}

void VehiclePhysics_022(void *vehicle_raw) {
    const BhVhEntity *vehicle = vehicle_raw;
    void *vtypes_raw = &gArenaWork_0017;
    const BhVhVehicleType *vehicle_types = vtypes_raw;
    const BhVhVehicleType *vtype = &vehicle_types[vehicle->type_id];
    void *ytable_raw = &gGameData_0270;
    const BhVhRenderTableEntry *y_table = ytable_raw;
    Vec3s *pos = BhVh_GetPosVec();
    Vec3s *rot = BhVh_GetRotVec();
    void *player_raw = BhVh_AddrToPtr(gBhState_0019);
    void *aux_vehicle_raw = BhVh_AddrToPtr(gArenaWork_0532);
    u8 y_offset_idx;

    Render_Routine_003(NULL, NULL, &gBhConst_0186, BhVh_AddrToPtr((u32)gBhState_0024));
    BhVh_EmitCurrentMtxCmd(BH_VH_GFX_MTX_MODEL_LOAD);

    pos->x = vehicle->pos_x;
    pos->y = vehicle->pos_y;
    pos->z = vehicle->pos_z;

    rot->x = (s16)(BH_VH_ANGLE_90 - vehicle->yaw);
    rot->y = (s16)(-vehicle->roll);
    rot->z = vehicle->pitch;

    if ((gArenaWork_0009 == (s32)vehicle->pos_y) && ((vtype->flags_4C & BH_VH_VTYPE_FLAG_NO_BOB) == 0U)) {
        u16 bob_angle = (u16)((gBhState_0482 << BH_VH_BOB_ANGLE_SHIFT) & BH_VH_HALFWORD_MASK);

        rot->y = (s16)((s32)(((f64)(f32)sins(bob_angle) / BH_VH_TRIG_SCALE) * BH_VH_BOB_AMP) + rot->y);
        rot->z = (s16)((s32)(((f64)(f32)coss(bob_angle) / BH_VH_TRIG_SCALE) * BH_VH_BOB_AMP) + rot->z);
    }

    y_offset_idx = vtype->y_offset_idx;
    if (y_offset_idx != 0U) {
        pos->y = (s16)(pos->y + y_table[y_offset_idx].y_offset);
    }

    if ((vehicle->type_id == BH_VH_VTYPE_BOAT) && (gBhState_0004 == BH_VH_ERA_AMERICA)) {
        s16 water_delta = (s16)(vehicle->pos_y - (s16)gArenaWork_0009);

        if (water_delta >= BH_VH_WATER_CLAMP_LIMIT) {
            water_delta = BH_VH_WATER_CLAMP_MAX;
        }
        if (water_delta < 0) {
            water_delta = 0;
        }
        pos->y = (s16)(pos->y + water_delta);
    }

    if ((gBhState_0004 == BH_VH_ERA_JAVA) && (vehicle->type_id == BH_VH_VTYPE_HOVER)) {
        pos->y = (s16)(pos->y + BH_VH_JAVA_HOVER_Y_OFFSET);
    }

    if (vehicle_raw == player_raw) {
        s16 player_y_boost = gArenaWork_0572;

        gArenaWork_0572 = 0;
        pos->y = (s16)(pos->y + player_y_boost);
    }

    Render_Routine_003(&pos->x, rot, NULL, BhVh_AddrToPtr((u32)gBhState_0024));
    BhVh_EmitCurrentMtxCmd(BH_VH_GFX_MTX_MODEL_NOPUSH);

    if (((vehicle_raw == player_raw) || (vehicle_raw == aux_vehicle_raw)) &&
        (gBhState_0004 == BH_VH_ERA_AMERICA) &&
        (vehicle->type_id == BH_VH_VTYPE_SPECIAL_11)) {
        if (vehicle_raw == player_raw) {
            rot->x = gArenaWork_0631;
        } else {
            rot->x = gArenaWork_0590;
        }
        rot->y = 0;
        rot->z = 0;
        Render_Routine_003(NULL, rot, NULL, BhVh_AddrToPtr((u32)gBhState_0024));
        BhVh_EmitCurrentMtxCmd(BH_VH_GFX_MTX_MODEL_NOPUSH);
    }
}

void VehiclePhysics_023(void *vehicle_raw) {
    const BhVhEntity *vehicle = vehicle_raw;
    Vec3s *pos = BhVh_GetPosVec();
    Vec3s *rot = BhVh_GetRotVec();
    void *mtx_out_raw = &gArenaWork_0626;

    pos->x = (s16)(s32)vehicle->world_x;
    pos->y = (s16)(s32)vehicle->world_y;
    pos->z = (s16)(s32)vehicle->world_z;

    rot->x = (s16)(BH_VH_ANGLE_90 - vehicle->yaw);
    rot->y = (s16)(-vehicle->roll);
    rot->z = vehicle->pitch;

    Render_Routine_003(&pos->x, rot, NULL, mtx_out_raw);
}

/* Sets a single flame vertex position and opaque white vertex color. */
static void BhVh_SetFlameVtx(BhVhVtx *vtx, s16 x, s16 y, s16 z) {
    vtx->x = x;
    vtx->y = y;
    vtx->z = z;
    vtx->r = BH_VH_FLAME_COLOR_WHITE;
    vtx->g = BH_VH_FLAME_COLOR_WHITE;
    vtx->b = BH_VH_FLAME_COLOR_WHITE;
    vtx->a = BH_VH_FLAME_COLOR_WHITE;
}

void VehiclePhysics_024(void) {
    void *ring_x_raw = &gArenaWork_0641;
    s16 *ring_x = ring_x_raw;
    void *ring_y_raw = &gArenaWork_0643;
    s16 *ring_y = ring_y_raw;
    void *ring_z_raw = &gArenaWork_0645;
    s16 *ring_z = ring_z_raw;
    s32 idx;

    BhVh_EmitGfxCmd(BH_VH_GFX_SET_OTHERMODE_H, BH_VH_GFX_OTHERMODE_H_INIT);
    BhVh_EmitGfxCmd(BH_VH_GFX_SET_COMBINE_HI, BH_VH_GFX_SET_COMBINE_LO);
    BhVh_EmitGfxCmd(BH_VH_GFX_SET_OTHERMODE_L, BH_VH_GFX_RENDERMODE_INIT);
    BhVh_EmitGfxCmd(BH_VH_GFX_CLR_GEOM_MODE, BH_VH_GFX_GEOM_FOG_SHADE);
    BhVh_EmitGfxCmd(BH_VH_GFX_SET_GEOM_MODE, BH_VH_GFX_GEOM_ZBUFFER);
    BhVh_EmitGfxCmd(BH_VH_GFX_TEXTURE_DISABLE, BH_VH_GFX_TEXTURE_SCALE_HALF);
    BhVh_EmitGfxCmd(BH_VH_GFX_MTX_MODEL_LOAD, BhVh_PtrToAddr(&gBhConst_0179) & BH_VH_PHYS_ADDR_MASK);

    for (idx = BH_VH_RING_CAPACITY - 1; idx >= 0; idx--) {
        s16 px = ring_x[idx];
        s16 py = ring_y[idx];
        s16 pz = ring_z[idx];

        if ((px != 0) || (py != 0) || (pz != 0)) {
            void *vtx_raw = BhVh_AddrToPtr(gBhState_0040);
            BhVhVtx *vtx = vtx_raw;
            s16 top_y = (s16)(py + BH_VH_FLAME_HEIGHT);

            gBhState_0040 += (u32)(BH_VH_FLAME_VERT_COUNT * sizeof(BhVhVtx));

            BhVh_SetFlameVtx(&vtx[0], px, py, pz);
            BhVh_SetFlameVtx(&vtx[1], (s16)(px + BH_VH_FLAME_HALF_WIDTH), top_y, pz);
            BhVh_SetFlameVtx(&vtx[2], (s16)(px - BH_VH_FLAME_HALF_WIDTH), top_y, pz);
            BhVh_SetFlameVtx(&vtx[3], px, top_y, (s16)(pz + BH_VH_FLAME_HALF_WIDTH));
            BhVh_SetFlameVtx(&vtx[4], px, top_y, (s16)(pz - BH_VH_FLAME_HALF_WIDTH));

            BhVh_EmitGfxCmd(BH_VH_GFX_VTX_FLAME_5, BhVh_PtrToAddr(vtx) & BH_VH_PHYS_ADDR_MASK);
            BhVh_EmitGfxCmd(BH_VH_GFX_RDP_PIPESYNC, 0U);
            BhVh_EmitGfxCmd(BH_VH_GFX_TRI2_FLAME_HI, BH_VH_GFX_TRI2_FLAME_LO);
            BhVh_EmitGfxCmd(BH_VH_GFX_POP_MTX, 0U);
        }
    }

    BhVh_EmitGfxCmd(BH_VH_GFX_SET_OTHERMODE_H, BH_VH_GFX_OTHERMODE_H_RESTORE);
    BhVh_EmitGfxCmd(BH_VH_GFX_SET_OTHERMODE_L, BH_VH_GFX_RENDERMODE_RESTORE);
    BhVh_EmitGfxCmd(BH_VH_GFX_RDP_PIPESYNC, 0U);

    for (idx = BH_VH_RING_CAPACITY - 1; idx >= 0; idx--) {
        ring_x[idx] = 0;
        ring_y[idx] = 0;
        ring_z[idx] = 0;
    }
    gArenaWork_0647 = 0;
}
