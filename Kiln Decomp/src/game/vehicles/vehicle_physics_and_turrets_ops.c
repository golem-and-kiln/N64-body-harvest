/* Vehicle and turret display-list rendering, directional impulse integration, and tether chain physics. */
#include "game_api.h"
#include "vehicles/vehicle_physics_and_turrets_ops.h"

STATIC_ASSERT(sizeof(BhPhysVec3s) == 0x06, "BhPhysVec3s must be 0x06 bytes");
STATIC_ASSERT(sizeof(BhPhysVec3f) == 0x0C, "BhPhysVec3f must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhPhysMtxBytes) == 0x40, "BhPhysMtxBytes must be 0x40 bytes");
STATIC_ASSERT(sizeof(BhPhysGfxCmd) == 0x08, "BhPhysGfxCmd must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhPhysVtx) == 0x10, "BhPhysVtx must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhPhysBeamTarget) == 0x08, "BhPhysBeamTarget must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhPhysVehicleSlot) == 0x5C, "BhPhysVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhPhysVehicleType) == 0x70, "BhPhysVehicleType must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhPhysModelPart) == 0x10, "BhPhysModelPart must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhPhysTetherNode) == 0x18, "BhPhysTetherNode must be 0x18 bytes");

/* Converts a 32-bit guest virtual address to a generic host pointer without pointer casts. */
static void *BhPhys_AddrToPtr(u32 addr) {
    BhPhysAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic host pointer to a 32-bit guest address without pointer casts. */
static u32 BhPhys_PtrToAddr(const void *ptr) {
    BhPhysAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Appends an 8-byte display-list command pair to gBhState_0023. */
static void BhPhys_EmitMainGfx(u32 w0, u32 w1) {
    void *cmd_raw = BhPhys_AddrToPtr(gBhState_0023);
    BhPhysGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhPhysGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Appends an 8-byte display-list command pair to gBhState_0266. */
static void BhPhys_EmitAuxGfx(u32 w0, u32 w1) {
    void *cmd_raw = BhPhys_AddrToPtr((u32)gBhState_0266);
    BhPhysGfxCmd *cmd = cmd_raw;

    gBhState_0266 += (s32)sizeof(BhPhysGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Pushes the current matrix from gBhState_0024 onto the RSP matrix stack and advances by 0x40. */
static void BhPhys_PushModelMtx(u32 mtx_cmd_w0) {
    BhPhys_EmitMainGfx(mtx_cmd_w0, (u32)gBhState_0024 & BH_PHYS_PHYS_ADDR_MASK);
    gBhState_0024 += BH_PHYS_MTX_BYTE_SIZE;
}

/* Emits `count` G_POPMTX commands onto gBhState_0023. */
static void BhPhys_EmitPopMtx(s32 count) {
    s32 i;

    for (i = 0; i < count; i++) {
        BhPhys_EmitMainGfx(BH_PHYS_GFX_POPMTX, 0U);
    }
}

/* Remaps damaged turret display-list segments when hull threshold is exceeded. */
static u32 BhPhys_RemapDamagedPartDl(u32 dl_addr) {
    if (dl_addr == BhPhys_PtrToAddr(gRspSegment_0096)) {
        return BhPhys_PtrToAddr(gRspSegment_0091);
    }
    if (dl_addr == BhPhys_PtrToAddr(gRspSegment_0095)) {
        return BhPhys_PtrToAddr(gRspSegment_0090);
    }
    if (dl_addr == BhPhys_PtrToAddr(gRspSegment_0094)) {
        return BhPhys_PtrToAddr(gRspSegment_0089);
    }
    if (dl_addr == BhPhys_PtrToAddr(gRspSegment_0093)) {
        return BhPhys_PtrToAddr(gRspSegment_0088);
    }
    if (dl_addr == BhPhys_PtrToAddr(gRspSegment_0092)) {
        return BhPhys_PtrToAddr(gRspSegment_0087);
    }
    return dl_addr;
}

/* Returns true if `pos_x`/`pos_z` lies within the expanded arena culling box. */
static s32 BhPhys_IsWithinCullBounds(s16 pos_x, s16 pos_z) {
    return (pos_x >= (gArenaWork_0133 - BH_PHYS_CULL_MARGIN)) &&
           (pos_x <= (gArenaWork_0132 + BH_PHYS_CULL_MARGIN)) &&
           (pos_z >= (gArenaWork_0135 - BH_PHYS_CULL_MARGIN)) &&
           (pos_z <= (gArenaWork_0134 + BH_PHYS_CULL_MARGIN));
}

/* Emits a vehicle shadow matrix + display list at the player vehicle's shadow offset. */
static void BhPhys_RenderVehicleShadow(const BhPhysVehicleType *type_info) {
    void *pos_raw = &gBhState_0020;
    BhPhysVec3s *pos = pos_raw;
    void *scale_raw = &gBhState_0022;
    BhPhysVec3s *scale = scale_raw;
    s32 *mtx_ptr = BhPhys_AddrToPtr((u32)gBhState_0024);

    pos->x = (s16)(type_info->shadow_off_x * 2);
    pos->y = (s16)(type_info->shadow_off_y * 2);
    pos->z = (s16)(type_info->shadow_off_z * 2);
    scale->x = BH_PHYS_SHADOW_SCALE_VAL;
    scale->y = BH_PHYS_SHADOW_SCALE_VAL;
    scale->z = BH_PHYS_SHADOW_SCALE_VAL;

    Render_Routine_003(&pos->x, NULL, &scale->x, mtx_ptr);
    BhPhys_PushModelMtx(BH_PHYS_GFX_MTX_MODEL_PUSH);
    BhPhys_EmitMainGfx(BH_PHYS_GFX_SET_GEOM, BH_PHYS_GFX_GEOM_LIGHTING);
    BhPhys_EmitMainGfx(BH_PHYS_GFX_DL, BhPhys_PtrToAddr(gRspSegment_0118));
    BhPhys_EmitMainGfx(BH_PHYS_GFX_CLEAR_GEOM, BH_PHYS_GFX_GEOM_LIGHTING);
    BhPhys_EmitMainGfx(BH_PHYS_GFX_POPMTX, 0U);
}

/* Registers the 7 Era-2 boss barrier/pod hitboxes relative to the active boss position. */
static void BhPhys_RegisterEra2BossHitboxes(void) {
    const s16 *boss_pos = VehiclePhysics_061();
    BhPhysWeaponsBridge weapons_bridge;

    weapons_bridge.void_fn = WeaponsAnd_084;

    weapons_bridge.register_hitbox_fn(
        BH_PHYS_BOSS_SHIELD_KIND_MAIN,
        BH_PHYS_BOSS_HITBOX_ID_0,
        (s16)(boss_pos[0] + BH_PHYS_BOSS_MAIN_OFF_X),
        (s16)(boss_pos[1] + BH_PHYS_BOSS_MAIN_OFF_Y),
        boss_pos[2],
        0,
        0,
        0,
        BH_PHYS_BOSS_MAIN_SZ_X,
        (s16)gGameData_0265,
        BH_PHYS_BOSS_MAIN_SZ_Z,
        VehiclePhysics_026,
        WaveAnd_003
    );
    weapons_bridge.register_hitbox_fn(
        BH_PHYS_BOSS_SHIELD_KIND_AUX,
        BH_PHYS_BOSS_HITBOX_ID_1,
        (s16)(boss_pos[0] + BH_PHYS_BOSS_WING_OFF_X_POS),
        (s16)(boss_pos[1] + BH_PHYS_BOSS_WING_OFF_Y),
        boss_pos[2],
        0,
        0,
        0,
        BH_PHYS_BOSS_WING_SZ_X,
        BH_PHYS_BOSS_WING_SZ_Y,
        BH_PHYS_BOSS_WING_SZ_Z,
        VehiclePhysics_025,
        NULL
    );
    weapons_bridge.register_hitbox_fn(
        BH_PHYS_BOSS_SHIELD_KIND_AUX,
        BH_PHYS_BOSS_HITBOX_ID_2,
        (s16)(boss_pos[0] + BH_PHYS_BOSS_WING_OFF_X_NEG),
        (s16)(boss_pos[1] + BH_PHYS_BOSS_WING_OFF_Y),
        boss_pos[2],
        0,
        0,
        0,
        BH_PHYS_BOSS_WING_SZ_X,
        BH_PHYS_BOSS_WING_SZ_Y,
        BH_PHYS_BOSS_WING_SZ_Z,
        VehiclePhysics_025,
        NULL
    );
    weapons_bridge.register_hitbox_fn(
        BH_PHYS_BOSS_SHIELD_KIND_AUX,
        BH_PHYS_BOSS_HITBOX_ID_3,
        (s16)(boss_pos[0] + BH_PHYS_BOSS_POD_OFF_X_POS),
        (s16)(boss_pos[1] + BH_PHYS_BOSS_WING_OFF_Y),
        (s16)(boss_pos[2] + BH_PHYS_BOSS_POD_OFF_Z_POS),
        0,
        0,
        0,
        (s16)gGameData_0264,
        BH_PHYS_BOSS_POD_SZ_Y,
        BH_PHYS_BOSS_POD_SZ_Z,
        VehiclePhysics_025,
        NULL
    );
    weapons_bridge.register_hitbox_fn(
        BH_PHYS_BOSS_SHIELD_KIND_AUX,
        BH_PHYS_BOSS_HITBOX_ID_4,
        (s16)(boss_pos[0] + BH_PHYS_BOSS_POD_OFF_X_NEG),
        (s16)(boss_pos[1] + BH_PHYS_BOSS_WING_OFF_Y),
        (s16)(boss_pos[2] + BH_PHYS_BOSS_POD_OFF_Z_POS),
        0,
        0,
        0,
        (s16)gGameData_0264,
        BH_PHYS_BOSS_POD_SZ_Y,
        BH_PHYS_BOSS_POD_SZ_Z,
        VehiclePhysics_025,
        NULL
    );
    weapons_bridge.register_hitbox_fn(
        BH_PHYS_BOSS_SHIELD_KIND_AUX,
        BH_PHYS_BOSS_HITBOX_ID_5,
        (s16)(boss_pos[0] + BH_PHYS_BOSS_POD_OFF_X_POS),
        (s16)(boss_pos[1] + BH_PHYS_BOSS_WING_OFF_Y),
        (s16)(boss_pos[2] + BH_PHYS_BOSS_POD_OFF_Z_NEG),
        0,
        0,
        0,
        (s16)gGameData_0264,
        BH_PHYS_BOSS_POD_SZ_Y,
        BH_PHYS_BOSS_POD_SZ_Z,
        VehiclePhysics_025,
        NULL
    );
    weapons_bridge.register_hitbox_fn(
        BH_PHYS_BOSS_SHIELD_KIND_AUX,
        BH_PHYS_BOSS_HITBOX_ID_6,
        (s16)(boss_pos[0] + BH_PHYS_BOSS_POD_OFF_X_NEG),
        (s16)(boss_pos[1] + BH_PHYS_BOSS_WING_OFF_Y),
        (s16)(boss_pos[2] + BH_PHYS_BOSS_POD_OFF_Z_NEG),
        0,
        0,
        0,
        (s16)gGameData_0264,
        BH_PHYS_BOSS_POD_SZ_Y,
        BH_PHYS_BOSS_POD_SZ_Z,
        VehiclePhysics_025,
        NULL
    );
}

/* Emits a beam target segment between ground and world elevation into gBhState_0040 / gBhState_0266. */
static void BhPhys_EmitBeamTargetLine(const BhPhysVehicleSlot *vehicle) {
    void *targets_raw = &gArenaWork_0519;
    BhPhysBeamTarget *targets = targets_raw;
    BhPhysBeamTarget *target = &targets[gArenaWork_0648];
    void *vtx_raw = BhPhys_AddrToPtr(gBhState_0040);
    BhPhysVtx *vtx = vtx_raw;

    target->x = vehicle->pos_x;
    target->z = vehicle->pos_z;
    target->ground_y = AlienHarvesters_082(vehicle->pos_x, vehicle->pos_z);
    target->y = vehicle->pos_y;

    vtx[0].x = vehicle->pos_x;
    vtx[0].y = target->ground_y;
    vtx[0].z = vehicle->pos_z;
    vtx[0].flag = 0U;
    vtx[0].s = 0;
    vtx[0].t = 0;
    vtx[0].r = BH_PHYS_BEAM_VTX_R;
    vtx[0].g = BH_PHYS_BEAM_VTX_G;
    vtx[0].b = BH_PHYS_BEAM_VTX_B;
    vtx[0].a = BH_PHYS_BEAM_VTX_A;

    vtx[1].x = vehicle->pos_x;
    vtx[1].y = vehicle->pos_y;
    vtx[1].z = vehicle->pos_z;
    vtx[1].flag = 0U;
    vtx[1].s = 0;
    vtx[1].t = 0;
    vtx[1].r = BH_PHYS_BEAM_VTX_R;
    vtx[1].g = BH_PHYS_BEAM_VTX_G;
    vtx[1].b = BH_PHYS_BEAM_VTX_B;
    vtx[1].a = BH_PHYS_BEAM_VTX_A;

    BhPhys_EmitAuxGfx(BH_PHYS_GFX_RDPPIPESYNC, 0U);
    BhPhys_EmitAuxGfx(BH_PHYS_GFX_VTX_LINE_PAIR, gBhState_0040);
    BhPhys_EmitAuxGfx(BH_PHYS_GFX_LINE3D_W0, BH_PHYS_GFX_LINE_VERT_01);
    BhPhys_EmitAuxGfx(BH_PHYS_GFX_RDPPIPESYNC, 0U);

    gBhState_0040 += (u32)(2 * sizeof(BhPhysVtx));
    gArenaWork_0648 += 1;
}

/* Evaluates and invokes the transform callback for a single vehicle sub-part. */
static u32 BhPhys_TransformVehiclePart(
    const BhPhysVehicleSlot *vehicle,
    u32 vehicle_addr,
    const BhPhysModelPart *part,
    u8 part_idx
) {
    u32 dl_addr = part->dl_addr;
    u32 render_fn_addr = part->render_fn_addr;
    u32 fn_veh009 = BhPhys_PtrToAddr(VehiclePhysics_009);
    u32 fn_harv147 = BhPhys_PtrToAddr(AlienHarvesters_147);
    BhPhysAddrConv fn_conv = { 0 };

    if ((vehicle_addr == gBhState_0019) ||
        (vehicle_addr == gArenaWork_0532) ||
        ((gBhState_0004 == BH_PHYS_ERA_2) && (vehicle->type_id == 5U))) {
        if ((vehicle_addr == gBhState_0019) && (render_fn_addr == fn_veh009)) {
            if (gArenaWork_0632 >= BH_PHYS_DAMAGE_THRESHOLD) {
                dl_addr = BhPhys_RemapDamagedPartDl(dl_addr);
            }
            if ((gBhState_0004 == BH_PHYS_ERA_4) &&
                (((vehicle->type_id == 5U) && (part_idx == BH_PHYS_TURRET_PART_A)) ||
                 ((vehicle->type_id == 9U) && (part_idx == BH_PHYS_TURRET_PART_B)))) {
                VehiclePhysics_010((s32)part_idx);
            } else {
                VehiclePhysics_009((s32)part_idx);
            }
        } else if ((vehicle_addr == gArenaWork_0532) && (render_fn_addr == fn_veh009)) {
            if (gArenaWork_0591 >= BH_PHYS_DAMAGE_THRESHOLD) {
                dl_addr = BhPhys_RemapDamagedPartDl(dl_addr);
            }
            if ((gBhState_0004 == BH_PHYS_ERA_4) &&
                (((vehicle->type_id == 5U) && (part_idx == BH_PHYS_TURRET_PART_A)) ||
                 ((vehicle->type_id == 9U) && (part_idx == BH_PHYS_TURRET_PART_B)))) {
                VehiclePhysics_012((s32)part_idx);
            } else {
                VehiclePhysics_011((s32)part_idx);
            }
        } else {
            fn_conv.addr = (uintptr_t)render_fn_addr;
            fn_conv.part_fn((s32)part_idx);
        }
    } else if (render_fn_addr == fn_harv147) {
        AlienHarvesters_147(part_idx);
    } else {
        AlienHarvesters_142((s32)part_idx);
    }

    return dl_addr;
}

/* Emits culling/scale state and display list for one rendered sub-part (or dispatches era ops). */
static void BhPhys_DrawPartGeometry(
    BhPhysModelPart *part,
    u8 part_idx,
    u32 dl_addr
) {
    u32 dl_mirror_118 = BhPhys_PtrToAddr(gRspSegment_0118);
    u32 dl_mirror_138 = BhPhys_PtrToAddr(gRspSegment_0138);

    switch (part_idx) {
    case BH_PHYS_PART_ERA_OP_18:
        BhEra_DispatchOp(BH_PHYS_ERA_OP_18, 0);
        break;
    case BH_PHYS_PART_ERA_OP_19:
        BhEra_DispatchOp(BH_PHYS_ERA_OP_19, 0);
        break;
    default:
        if ((part->flags & BH_PHYS_PART_FLAG_FLIP_X) != 0) {
            void *scale_raw = &gBhState_0022;
            BhPhysVec3s *scale = scale_raw;
            s32 *mtx_ptr = BhPhys_AddrToPtr((u32)gBhState_0024);

            BhPhys_EmitMainGfx(BH_PHYS_GFX_CLEAR_GEOM, BH_PHYS_GFX_GEOM_CULL_BOTH);
            scale->x = -BH_PHYS_SCALE_UNIT;
            scale->y = BH_PHYS_SCALE_UNIT;
            scale->z = BH_PHYS_SCALE_UNIT;
            Render_Routine_003(NULL, NULL, &scale->x, mtx_ptr);
            BhPhys_PushModelMtx(BH_PHYS_GFX_MTX_MODEL_NOPUSH);
        } else {
            BhPhys_EmitMainGfx(BH_PHYS_GFX_CLEAR_GEOM, BH_PHYS_GFX_GEOM_CULL_FRONT);
            BhPhys_EmitMainGfx(BH_PHYS_GFX_SET_GEOM, BH_PHYS_GFX_GEOM_CULL_BACK);
        }
        if ((dl_addr == dl_mirror_118) || (dl_addr == dl_mirror_138)) {
            BhPhys_EmitMainGfx(BH_PHYS_GFX_SET_GEOM, BH_PHYS_GFX_GEOM_LIGHTING);
        }
        BhPhys_EmitMainGfx(BH_PHYS_GFX_DL, dl_addr);
        if ((dl_addr == dl_mirror_118) || (dl_addr == dl_mirror_138)) {
            BhPhys_EmitMainGfx(BH_PHYS_GFX_CLEAR_GEOM, BH_PHYS_GFX_GEOM_LIGHTING);
        }
        break;
    }

    if ((part->flags & BH_PHYS_PART_FLAG_MIRROR) != 0) {
        BhPhys_EmitMainGfx(BH_PHYS_GFX_POPMTX, 0U);
        part->pos_x = (s16)(-part->pos_x);
        VehiclePhysics_005((s32)part_idx);
        BhPhys_PushModelMtx(BH_PHYS_GFX_MTX_MODEL_PUSH);
        BhPhys_EmitMainGfx(BH_PHYS_GFX_DL, dl_addr);
        part->pos_x = (s16)(-part->pos_x);
    }
}

/* Evaluates horizontal/vertical velocity blending and flips reverse headings beyond 90 degrees. */
static void BhPhys_ApplyPlanarImpulse(
    BhPhysVehicleSlot *vehicle,
    s16 *vehicle_words,
    u16 angle_yaw,
    f64 impulse_mag,
    s32 use_world_speed,
    s32 update_vel_xz
) {
    f64 cur_speed = use_world_speed ? (f64)vehicle->world_speed : (f64)vehicle->speed_fixed;
    f64 cos_cur = (f64)(f32)coss((u16)vehicle->move_yaw) / BH_PHYS_TRIG_SCALE;
    f64 cos_add = (f64)(f32)coss(angle_yaw) / BH_PHYS_TRIG_SCALE;
    f32 vx = (f32)((cos_add * impulse_mag) + (cos_cur * cur_speed));
    f64 sin_cur = (f64)(f32)sins((u16)vehicle->move_yaw) / BH_PHYS_TRIG_SCALE;
    f64 sin_add = (f64)(f32)sins(angle_yaw) / BH_PHYS_TRIG_SCALE;
    f32 vz = (f32)((sin_add * impulse_mag) + (sin_cur * cur_speed));
    f32 new_speed = sqrtf((vx * vx) + (vz * vz));
    s16 yaw_diff;

    if (use_world_speed != 0) {
        AlienHarvesters_111(vehicle_words, new_speed);
    } else {
        vehicle->speed_fixed = (s16)(s32)new_speed;
    }

    vehicle->move_yaw = Core_Routine_035(vx, vz);

    if (update_vel_xz != 0) {
        vehicle->vel_x += (f32)((s16)(s32)vx >> 1);
        vehicle->vel_z += (f32)((s16)(s32)vz >> 1);
    }

    yaw_diff = AlienHarvesters_080(vehicle->move_yaw, vehicle->yaw);
    if ((yaw_diff >= BH_PHYS_YAW_REVERSE_POS) || (yaw_diff < BH_PHYS_YAW_REVERSE_NEG)) {
        vehicle->move_yaw = (s16)((u16)vehicle->move_yaw + BH_PHYS_ANGLE_FLIP_180);
        if (use_world_speed != 0) {
            AlienHarvesters_111(vehicle_words, -vehicle->world_speed);
        } else {
            vehicle->speed_fixed = (s16)(-vehicle->speed_fixed);
        }
    }
}

void VehiclePhysics_025(s16 hit_x, s16 hit_z) {
    (void)hit_x;
    (void)hit_z;

    if ((gArenaWork_0031 & BH_PHYS_ARENA_FLAG_SHIELD_DOWN) == 0) {
        s16 *player_words = VehiclePhysics_061();

        gBhConstFlt_0154 = gBhConstFlt_0153;
        AlienHarvesters_114(player_words, gBhConstFlt_0153);
        gArenaWork_0597 = 0;
        AlienHarvesters_111(player_words, 0.0f);
    }
}

void VehiclePhysics_026(s16 hit_x, s16 hit_z) {
    (void)hit_x;
    (void)hit_z;

    gArenaWork_0031 |= BH_PHYS_ARENA_FLAG_SHIELD_DOWN;
}

void VehiclePhysics_027(s32 pass_mode) {
    void *vehicles_raw = &gBhState_0011;
    const BhPhysVehicleSlot *vehicles = vehicles_raw;
    void *types_raw = &gArenaWork_0017;
    const BhPhysVehicleType *types = types_raw;
    void *parts_raw = &gGameData_0269;
    BhPhysModelPart *parts = parts_raw;
    void *active_raw = &gArenaWork_0535;
    const u8 *active_indices = active_raw;
    void *visible_raw = &gArenaWork_0537;
    u8 *visible_indices = visible_raw;
    void *player_raw = BhPhys_AddrToPtr(gBhState_0019);
    const BhPhysVehicleSlot *player_vehicle = player_raw;
    void *cam_pos_raw = BhPhys_AddrToPtr(gBhState_0214);
    const BhPhysVec3f *cam_pos = cam_pos_raw;
    u32 dl_turret_hidden = BhPhys_PtrToAddr(gRspSegment_0086);
    u32 dl_mirror_118 = BhPhys_PtrToAddr(gRspSegment_0118);
    u32 dl_mirror_138 = BhPhys_PtrToAddr(gRspSegment_0138);
    void *mtx_src_raw = &gBhConst_0017;
    const BhPhysMtxBytes *mtx_src = mtx_src_raw;
    void *mtx_dst_raw = &gArenaWork_0626;
    BhPhysMtxBytes *mtx_dst = mtx_dst_raw;
    u8 player_type;
    s32 i;

    *mtx_dst = *mtx_src;

    BhPhys_EmitAuxGfx(BH_PHYS_GFX_RDPPIPESYNC, 0U);
    BhPhys_EmitAuxGfx(BH_PHYS_GFX_SETCOMBINE_LINE_HI, BH_PHYS_GFX_SETCOMBINE_LINE_LO);
    BhPhys_EmitAuxGfx(BH_PHYS_GFX_SETOTHERMODE_L, BH_PHYS_GFX_RMODE_LINE_PASS);
    BhPhys_EmitAuxGfx(BH_PHYS_GFX_SETOTHERMODE_H_14, BH_PHYS_GFX_OMH_CYCLE_2);
    BhPhys_EmitAuxGfx(BH_PHYS_GFX_SET_GEOM, BH_PHYS_GFX_GEOM_SHADE);

    if (pass_mode == 0) {
        VehiclePhysics_024();
    } else {
        AlienHarvesters_119();
    }

    BhPhys_EmitMainGfx(BH_PHYS_GFX_SETOTHERMODE_H_0E, BH_PHYS_GFX_OMH_TEX_PERSP);
    BhPhys_EmitMainGfx(BH_PHYS_GFX_CLEAR_GEOM, BH_PHYS_GFX_GEOM_LIGHTING);

    player_type = player_vehicle->type_id;
    if ((player_type != BH_PHYS_VTYPE_ON_FOOT) && (gArenaWork_0605 != 0)) {
        DestructiblesAnd_119();
        player_type = player_vehicle->type_id;
    }
    gArenaWork_0605 = (player_type == BH_PHYS_VTYPE_ON_FOOT) ? 1 : 0;

    if (pass_mode == 0) {
        void *targets_raw = &gArenaWork_0519;
        BhPhysBeamTarget *targets = targets_raw;
        BhPhysLookAtReflectBridge lookat_bridge;
        void *mtx_ptr = BhPhys_AddrToPtr((u32)gBhState_0024);

        for (i = BH_PHYS_BEAM_TARGET_COUNT - 1; i >= 0; i--) {
            targets[i].y = BH_PHYS_BEAM_Y_SENTINEL;
        }
        gArenaWork_0648 = 0;

        lookat_bridge.sdk_rotate_rpy_fn = guRotateRPY;
        lookat_bridge.lookat_reflect_fn(
            mtx_ptr,
            &gArenaWork_0624,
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
    }

    if ((gBhState_0004 == BH_PHYS_ERA_2) && (pass_mode == 0)) {
        BhPhys_RegisterEra2BossHitboxes();
    }

    if (pass_mode == 0) {
        gArenaWork_0545 = 0;
    }

    if (gArenaWork_0543 != 0) {
        for (i = (s32)gArenaWork_0543 - 1; i >= 0; i--) {
            u8 slot_idx = active_indices[i];
            const BhPhysVehicleSlot *vehicle = &vehicles[slot_idx];
            u32 vehicle_addr = BhPhys_PtrToAddr(vehicle);
            u8 vtype_id = vehicle->type_id;
            const BhPhysVehicleType *type_info = &types[vtype_id];
            void *veh_mut_raw = BhPhys_AddrToPtr(vehicle_addr);
            BhPhysVehicleSlot *vehicle_mut = veh_mut_raw;
            s32 mtx_depth;
            u8 part_idx;
            s32 parts_left;
            BhPhysModelPart *part;

            if ((pass_mode != 0) != (vehicle_addr == gBhState_0019)) {
                continue;
            }

            if ((gBhState_0004 == BH_PHYS_ERA_1) && (vtype_id == BH_PHYS_VTYPE_11)) {
                BhPhys_EmitBeamTargetLine(vehicle);
            }

            if (!BhPhys_IsWithinCullBounds(vehicle->pos_x, vehicle->pos_z)) {
                continue;
            }

            visible_indices[gArenaWork_0545] = slot_idx;
            gArenaWork_0545 += 1;

            if ((PlayerControl_021(
                     vehicle->pos_x,
                     vehicle->pos_z,
                     type_info->cull_radius,
                     (s16)(s32)cam_pos->x,
                     (s16)(s32)cam_pos->z,
                     BH_PHYS_CAMERA_RANGE_BASE - gBhState_0416
                 ) == 0) ||
                ((vehicle->flags_20 & BH_PHYS_FLAG_ACTIVE) == 0U) ||
                ((gArenaWork_0001 == 0) && (vehicle_addr == gBhState_0019))) {
                continue;
            }

            BhPhys_EmitMainGfx(BH_PHYS_GFX_MOVEMEM_LOOKATY, BhPhys_PtrToAddr(&gArenaWork_0624));
            BhPhys_EmitMainGfx(BH_PHYS_GFX_MOVEMEM_LOOKATX, BhPhys_PtrToAddr(&gArenaWork_0625));
            BhPhys_EmitMainGfx(BH_PHYS_GFX_SETPRIMCOLOR_0, BH_PHYS_GFX_PRIM_WHITE);
            BhPhys_EmitMainGfx(BH_PHYS_GFX_SETPRIMCOLOR_4, BH_PHYS_GFX_PRIM_WHITE);
            BhPhys_EmitMainGfx(BH_PHYS_GFX_SETPRIMCOLOR_20, BH_PHYS_GFX_PRIM_SHADOW_GRAY);
            BhPhys_EmitMainGfx(BH_PHYS_GFX_SETPRIMCOLOR_24, BH_PHYS_GFX_PRIM_SHADOW_GRAY);

            if (((vehicle->flags_20 & BH_PHYS_FLAG_FLASH_HIT) != 0U) &&
                ((((u32)i + gBhState_0017) & BH_PHYS_FRAME_FLASH_MASK) == 0U)) {
                GameLoop_009(BH_PHYS_FLASH_RGB_WHITE, BH_PHYS_FLASH_RGB_WHITE, BH_PHYS_FLASH_RGB_WHITE);
            }

            if ((gBhState_0004 == BH_PHYS_ERA_2) &&
                (vehicle->type_id == BH_PHYS_VTYPE_ERA2_SPECIAL) &&
                (vehicle_addr == gBhState_0019)) {
                BhPhys_EmitMainGfx(BH_PHYS_GFX_CLEAR_GEOM, BH_PHYS_GFX_GEOM_SHADE);
                BhPhys_EmitMainGfx(BH_PHYS_GFX_SETOTHERMODE_L, BH_PHYS_GFX_RMODE_OPA_Z);
            }

            if (vehicle->type_id == BH_PHYS_VTYPE_ON_FOOT) {
                BhPhys_EmitMainGfx(BH_PHYS_GFX_SET_GEOM, BH_PHYS_GFX_GEOM_LIGHTING);
                AlienHarvesters_109(BhPhys_AddrToPtr(gBhState_0019), gBhConstFlt_0125);
                AlienHarvesters_110(BhPhys_AddrToPtr(gBhState_0019), gBhConstFlt_0126);
                AlienHarvesters_029(BhPhys_AddrToPtr(gBhState_0019));
                AlienHarvesters_109(BhPhys_AddrToPtr(gBhState_0019), -gBhConstFlt_0125);
                AlienHarvesters_110(BhPhys_AddrToPtr(gBhState_0019), -gBhConstFlt_0126);
                BhPhys_EmitMainGfx(BH_PHYS_GFX_CLEAR_GEOM, BH_PHYS_GFX_GEOM_LIGHTING);
            } else {
                VehiclePhysics_022(veh_mut_raw);

                if (((gBhState_0004 == BH_PHYS_ERA_4) &&
                     ((vehicle->type_id == BH_PHYS_VTYPE_06) ||
                      (vehicle->type_id == BH_PHYS_VTYPE_0D))) ||
                    (vehicle->type_id == BH_PHYS_VTYPE_13)) {
                    VehiclePhysics_023(veh_mut_raw);
                }

                BhPhys_EmitMainGfx(BH_PHYS_GFX_SET_GEOM, BH_PHYS_GFX_GEOM_CULL_BACK);
                if (type_info->body_dl_addr != 0U) {
                    BhPhys_EmitMainGfx(BH_PHYS_GFX_DL, type_info->body_dl_addr);
                }

                if (((type_info->flags_4C & BH_PHYS_VTYPE_FLAG_SHADOW) != 0U) &&
                    (vehicle_addr == gBhState_0019)) {
                    BhPhys_RenderVehicleShadow(type_info);
                }

                mtx_depth = 0;
                part_idx = type_info->first_part_idx;
                parts_left = (s32)type_info->part_count;
                if (parts_left > 0) {
                    part = &parts[part_idx];
                    while (parts_left > 0) {
                        u32 dl_addr;
                        s32 show_part;

                        if ((part->flags & BH_PHYS_PART_FLAG_POP_3) != 0) {
                            BhPhys_EmitPopMtx(BH_PHYS_PART_POP_COUNT_3);
                            mtx_depth -= BH_PHYS_PART_POP_COUNT_3;
                        }
                        if ((part->flags & BH_PHYS_PART_FLAG_POP_4) != 0) {
                            BhPhys_EmitPopMtx(BH_PHYS_PART_POP_COUNT_4);
                            mtx_depth -= BH_PHYS_PART_POP_COUNT_4;
                        }
                        if ((part->flags & BH_PHYS_PART_FLAG_POP_5) != 0) {
                            BhPhys_EmitPopMtx(BH_PHYS_PART_POP_COUNT_5);
                            mtx_depth -= BH_PHYS_PART_POP_COUNT_5;
                        }

                        if ((gBhState_0004 == BH_PHYS_ERA_4) &&
                            (vehicle->type_id == BH_PHYS_VTYPE_0D) &&
                            ((vehicle->flags_20 & BH_PHYS_FLAG_ERA4_SKIP_LAST) != 0U)) {
                            parts_left -= 1;
                        }

                        dl_addr = BhPhys_TransformVehiclePart(vehicle, vehicle_addr, part, part_idx);

                        if ((part->flags & BH_PHYS_PART_FLAG_PUSH_MTX) != 0) {
                            BhPhys_PushModelMtx(BH_PHYS_GFX_MTX_MODEL_PUSH);
                            mtx_depth += 1;
                        } else {
                            BhPhys_PushModelMtx(BH_PHYS_GFX_MTX_MODEL_NOPUSH);
                        }

                        show_part = (part->dl_addr != dl_turret_hidden) || (vehicle_addr == gArenaWork_0533);
                        if (!show_part &&
                            ((((part_idx == type_info->turret_part_a) &&
                               ((gBhState_0394 == 0) || (vehicle_addr == gGameData_0007))) ||
                              ((part_idx == type_info->turret_part_b) &&
                               ((gBhState_0394 == 1) || (vehicle_addr == gGameData_0007)))) &&
                             ((gArenaWork_0031 & BH_PHYS_ARENA_FLAG_NO_TURRET) == 0) &&
                             (gBhConst_0006 == 0) &&
                             (vehicle_addr == gBhState_0019) &&
                             (gArenaWork_0633 == 0) &&
                             (gBhState_0068 == 1) &&
                             (vehicle->fade_timer_1E == 0) &&
                             ((gBhState_0025 & BH_PHYS_CFG_TURRET_ENABLED) != 0U))) {
                            show_part = 1;
                        }

                        if (show_part &&
                            ((vehicle_addr == gBhState_0019) ||
                             ((dl_addr != dl_mirror_118) && (dl_addr != dl_mirror_138)))) {
                            BhPhys_DrawPartGeometry(part, part_idx, dl_addr);
                        }

                        if (((part->flags & BH_PHYS_PART_FLAG_POP_COND) != 0) && (mtx_depth > 0)) {
                            BhPhys_EmitMainGfx(BH_PHYS_GFX_POPMTX, 0U);
                            mtx_depth -= 1;
                        }

                        part_idx += 1U;
                        part += 1;
                        parts_left -= 1;
                    }
                }

                if (mtx_depth > 0) {
                    BhPhys_EmitPopMtx(mtx_depth);
                }
            }

            if ((gBhState_0004 == BH_PHYS_ERA_2) &&
                (vehicle->type_id == BH_PHYS_VTYPE_ERA2_SPECIAL) &&
                (vehicle_addr == gBhState_0019)) {
                BhPhys_EmitMainGfx(BH_PHYS_GFX_SET_GEOM, BH_PHYS_GFX_GEOM_SHADE);
                BhPhys_EmitMainGfx(BH_PHYS_GFX_SETOTHERMODE_L, BH_PHYS_GFX_RMODE_TRN_Z);
            }

            if ((gArenaWork_0031 & BH_PHYS_ARENA_FLAG_HIT_FLASH) != 0) {
                GameLoop_008();
            }
            if ((vehicle->flags_20 & BH_PHYS_FLAG_FLASH_HIT) != 0U) {
                GameLoop_008();
                vehicle_mut->flags_20 = (u16)(vehicle_mut->flags_20 & BH_PHYS_FLAG_FLASH_CLEAR_MASK);
            }
        }
    }

    BhPhys_EmitMainGfx(BH_PHYS_GFX_RDPPIPESYNC, 0U);
    BhPhys_EmitMainGfx(BH_PHYS_GFX_SET_GEOM, BH_PHYS_GFX_GEOM_LIGHTING);
}

void VehiclePhysics_028(void) {
    void *vehicles_raw = &gBhState_0011;
    BhPhysVehicleSlot *vehicles = vehicles_raw;
    void *types_raw = &gArenaWork_0017;
    const BhPhysVehicleType *types = types_raw;
    void *indices_raw = &gArenaWork_0535;
    const u8 *slot_indices = indices_raw;
    void *cam_pos_raw = BhPhys_AddrToPtr(gBhState_0214);
    const BhPhysVec3f *cam_pos = cam_pos_raw;
    void *scale_raw = &gBhState_0022;
    BhPhysVec3s *scale = scale_raw;
    s32 i;

    BhPhys_EmitMainGfx(BH_PHYS_GFX_SETOTHERMODE_H_0E, BH_PHYS_GFX_OMH_TEX_PERSP);
    BhPhys_EmitMainGfx(BH_PHYS_GFX_CLEAR_GEOM, BH_PHYS_GFX_GEOM_LIGHTING);

    for (i = BH_PHYS_VEHICLE_SLOTS - 1; i >= 0; i--) {
        BhPhysVehicleSlot *vehicle = &vehicles[slot_indices[i]];
        u8 vtype_id = vehicle->type_id;
        const BhPhysVehicleType *type_info;
        s32 *mtx_ptr;

        if ((gBhState_0004 != BH_PHYS_ERA_1) ||
            (vtype_id != BH_PHYS_VTYPE_11) ||
            ((vehicle->flags_20 & BH_PHYS_FLAG_ACTIVE) != 0U) ||
            !BhPhys_IsWithinCullBounds(vehicle->pos_x, vehicle->pos_z) ||
            (PlayerControl_021(
                 vehicle->pos_x,
                 vehicle->pos_z,
                 types[vtype_id].cull_radius,
                 (s16)(s32)cam_pos->x,
                 (s16)(s32)cam_pos->z,
                 BH_PHYS_CAMERA_RANGE_BASE - gBhState_0416
             ) == 0) ||
            (vehicle->fade_timer_1E >= BH_PHYS_SINK_FADE_MAX)) {
            continue;
        }

        type_info = &types[vtype_id];
        VehiclePhysics_022(vehicle);

        scale->x = (s16)(BH_PHYS_SCALE_UNIT - (vehicle->fade_timer_1E * 2));
        scale->y = (s16)(BH_PHYS_SCALE_UNIT - (vehicle->fade_timer_1E * 2));
        scale->z = BH_PHYS_SCALE_UNIT;

        mtx_ptr = BhPhys_AddrToPtr((u32)gBhState_0024);
        Render_Routine_003(NULL, NULL, &scale->x, mtx_ptr);
        BhPhys_PushModelMtx(BH_PHYS_GFX_MTX_MODEL_PUSH);
        BhPhys_EmitMainGfx(BH_PHYS_GFX_DL, type_info->body_dl_addr);
        BhPhys_EmitMainGfx(BH_PHYS_GFX_POPMTX, 0U);
        BhPhys_EmitMainGfx(BH_PHYS_GFX_RDPPIPESYNC, 0U);
    }

    BhPhys_EmitMainGfx(BH_PHYS_GFX_SET_GEOM, BH_PHYS_GFX_GEOM_LIGHTING);
}

s32 VehiclePhysics_029(
    s16 vehicle_type,
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s16 rot_x,
    s16 rot_y,
    s16 rot_z
) {
    void *types_raw = &gArenaWork_0017;
    const BhPhysVehicleType *types = types_raw;
    const BhPhysVehicleType *type_info = &types[vehicle_type];
    void *parts_raw = &gGameData_0269;
    const BhPhysModelPart *parts = parts_raw;
    void *pos_raw = &gBhState_0020;
    BhPhysVec3s *pos = pos_raw;
    void *rot_raw = &gBhState_0021;
    BhPhysVec3s *rot = rot_raw;
    void *scale_raw = &gBhState_0022;
    BhPhysVec3s *scale = scale_raw;
    s32 *root_mtx = BhPhys_AddrToPtr((u32)gBhState_0024);
    u32 dl_turret_hidden = BhPhys_PtrToAddr(gRspSegment_0086);
    u32 dl_mirror_118 = BhPhys_PtrToAddr(gRspSegment_0118);
    u32 dl_mirror_138 = BhPhys_PtrToAddr(gRspSegment_0138);
    u8 part_idx = type_info->first_part_idx;
    u8 part_count = type_info->part_count;
    s16 uniform_scale;
    s32 mtx_depth = 0;
    s32 remaining;

    gBhState_0024 += BH_PHYS_MTX_BYTE_SIZE;

    pos->x = (s16)(pos_x >> 2);
    pos->y = (s16)(pos_y >> 2);
    pos->z = (s16)(pos_z >> 2);
    rot->x = rot_x;
    rot->y = rot_z;
    rot->z = rot_y;

    uniform_scale = (s16)(s32)(BH_PHYS_MODEL_SCALE_REF / ((f64)(f32)type_info->cull_radius * BH_PHYS_RADIUS_TO_SCALE));
    scale->x = uniform_scale;
    scale->y = uniform_scale;
    scale->z = uniform_scale;

    Render_Routine_003(&pos->x, &rot->x, &scale->x, root_mtx);
    BhPhys_EmitMainGfx(BH_PHYS_GFX_MTX_MODEL_LOAD, BhPhys_PtrToAddr(root_mtx) & BH_PHYS_PHYS_ADDR_MASK);
    BhPhys_EmitMainGfx(BH_PHYS_GFX_DL, type_info->body_dl_addr);

    if (part_count != 0U) {
        const BhPhysModelPart *part = &parts[part_idx];

        for (remaining = (s32)part_count; remaining > 0; remaining--) {
            AlienHarvesters_142((s32)part_idx);

            if ((part->flags & BH_PHYS_PART_FLAG_PUSH_MTX) != 0) {
                BhPhys_PushModelMtx(BH_PHYS_GFX_MTX_MODEL_PUSH);
                mtx_depth += 1;
            } else {
                BhPhys_PushModelMtx(BH_PHYS_GFX_MTX_MODEL_NOPUSH);
            }

            if (part->dl_addr != dl_turret_hidden) {
                switch (part_idx) {
                case BH_PHYS_PART_ERA_OP_18:
                    BhEra_DispatchOp(BH_PHYS_ERA_OP_19, 0);
                    break;
                case BH_PHYS_PART_ERA_OP_19:
                    BhEra_DispatchOp(BH_PHYS_ERA_OP_18, 0);
                    break;
                default:
                    if ((part->flags & BH_PHYS_PART_FLAG_FLIP_X) != 0) {
                        s32 *part_mtx = BhPhys_AddrToPtr((u32)gBhState_0024);

                        BhPhys_EmitMainGfx(BH_PHYS_GFX_CLEAR_GEOM, BH_PHYS_GFX_GEOM_CULL_BOTH);
                        scale->x = -BH_PHYS_SCALE_UNIT;
                        scale->y = BH_PHYS_SCALE_UNIT;
                        scale->z = BH_PHYS_SCALE_UNIT;
                        Render_Routine_003(NULL, NULL, &scale->x, part_mtx);
                        BhPhys_PushModelMtx(BH_PHYS_GFX_MTX_MODEL_NOPUSH);
                    } else {
                        BhPhys_EmitMainGfx(BH_PHYS_GFX_CLEAR_GEOM, BH_PHYS_GFX_GEOM_CULL_FRONT);
                        BhPhys_EmitMainGfx(BH_PHYS_GFX_SET_GEOM, BH_PHYS_GFX_GEOM_CULL_BACK);
                    }
                    if ((part->dl_addr != dl_mirror_118) && (part->dl_addr != dl_mirror_138)) {
                        BhPhys_EmitMainGfx(BH_PHYS_GFX_DL, part->dl_addr);
                    }
                    break;
                }
            }

            if ((part->flags & BH_PHYS_PART_FLAG_POP_COND) != 0) {
                BhPhys_EmitMainGfx(BH_PHYS_GFX_POPMTX, 0U);
                mtx_depth -= 1;
            }

            part_idx += 1U;
            part += 1;
        }
    }

    if (mtx_depth > 0) {
        BhPhys_EmitPopMtx(mtx_depth);
        return 0;
    }

    return mtx_depth;
}

void VehiclePhysics_030(s16 *vehicle_words, u16 angle_yaw, s16 impulse) {
    void *slot_raw = vehicle_words;
    BhPhysVehicleSlot *vehicle = slot_raw;

    if (vehicle->slot_0C == BH_PHYS_DETACH_SENTINEL) {
        BhPhys_ApplyPlanarImpulse(vehicle, vehicle_words, angle_yaw, (f64)impulse, 1, 0);
        if (BhPhys_PtrToAddr(vehicle_words) == gBhState_0019) {
            gArenaWork_0468 = (s16)angle_yaw;
        }
        vehicle->flags_20 |= BH_PHYS_FLAG_MOUNTED;
        return;
    }

    BhPhys_ApplyPlanarImpulse(vehicle, vehicle_words, angle_yaw, (f64)impulse, 0, 0);
}

void VehiclePhysics_031(s16 *vehicle_words, u16 angle_yaw, f32 impulse) {
    void *slot_raw = vehicle_words;
    BhPhysVehicleSlot *vehicle = slot_raw;

    BhPhys_ApplyPlanarImpulse(vehicle, vehicle_words, angle_yaw, (f64)impulse, 1, 1);

    if (BhPhys_PtrToAddr(vehicle_words) == gBhState_0019) {
        gArenaWork_0468 = (s16)angle_yaw;
    }
    vehicle->flags_20 |= BH_PHYS_FLAG_MOUNTED;
}

void VehiclePhysics_032(s16 *vehicle_words, f32 impulse_x, f32 impulse_y, f32 impulse_z) {
    void *slot_raw = vehicle_words;
    BhPhysVehicleSlot *vehicle = slot_raw;
    f64 cos_pitch = (f64)(f32)coss((u16)vehicle->pitch_10) / BH_PHYS_TRIG_SCALE;
    f64 sin_pitch = (f64)(f32)sins((u16)vehicle->pitch_10) / BH_PHYS_TRIG_SCALE;
    f64 cos_yaw = (f64)(f32)coss((u16)vehicle->move_yaw) / BH_PHYS_TRIG_SCALE;
    f64 sin_yaw = (f64)(f32)sins((u16)vehicle->move_yaw) / BH_PHYS_TRIG_SCALE;
    f32 vx = (f32)((cos_pitch * cos_yaw * (f64)vehicle->world_speed) + (f64)impulse_x);
    f32 vz = (f32)((cos_pitch * sin_yaw * (f64)vehicle->world_speed) + (f64)impulse_z);
    f32 vy = (f32)((sin_pitch * (f64)vehicle->world_speed) + (f64)impulse_y);
    f32 horiz_sq = (vx * vx) + (vz * vz);
    f32 total_speed = sqrtf((vy * vy) + horiz_sq);
    f32 horiz_speed = sqrtf(horiz_sq);
    s16 yaw_diff;

    vehicle->move_yaw = Core_Routine_035(vx, vz);
    vehicle->pitch_10 = Core_Routine_035(horiz_speed, vy);
    AlienHarvesters_111(vehicle_words, total_speed);

    yaw_diff = AlienHarvesters_080(vehicle->move_yaw, vehicle->yaw);
    if ((yaw_diff >= BH_PHYS_YAW_REVERSE_POS) || (yaw_diff < BH_PHYS_YAW_REVERSE_NEG)) {
        vehicle->move_yaw = (s16)((u16)vehicle->move_yaw + BH_PHYS_ANGLE_FLIP_180);
        AlienHarvesters_111(vehicle_words, (f32)(-vehicle->speed_fixed));
    }

    if (BhPhys_PtrToAddr(vehicle_words) == gBhState_0019) {
        gArenaWork_0468 = Core_Routine_035(impulse_x, impulse_z);
    }
    vehicle->flags_20 |= BH_PHYS_FLAG_MOUNTED;
}

void VehiclePhysics_033(s16 *vehicle_words, u16 angle_yaw, u16 angle_pitch, f32 impulse) {
    void *slot_raw = vehicle_words;
    BhPhysVehicleSlot *vehicle = slot_raw;
    f64 impulse_d;
    f32 vx;
    f32 vz;
    f32 vy;
    f32 horiz_sq;
    f32 total_speed;
    f32 horiz_speed;
    s16 yaw_diff;

    if ((vehicle->health <= 0) || ((gBhState_0068 != 1) && (BhPhys_PtrToAddr(vehicle_words) == gBhState_0019))) {
        return;
    }

    impulse_d = (f64)impulse;
    vx = (f32)((((f64)(f32)coss(angle_pitch) / BH_PHYS_TRIG_SCALE) *
                ((f64)(f32)coss(angle_yaw) / BH_PHYS_TRIG_SCALE) * impulse_d) +
               (((f64)(f32)coss((u16)vehicle->move_yaw) / BH_PHYS_TRIG_SCALE) *
                ((f64)(f32)coss((u16)vehicle->pitch_10) / BH_PHYS_TRIG_SCALE) * (f64)vehicle->world_speed));
    vz = (f32)((((f64)(f32)coss(angle_pitch) / BH_PHYS_TRIG_SCALE) *
                ((f64)(f32)sins(angle_yaw) / BH_PHYS_TRIG_SCALE) * impulse_d) +
               (((f64)(f32)sins((u16)vehicle->move_yaw) / BH_PHYS_TRIG_SCALE) *
                ((f64)(f32)coss((u16)vehicle->pitch_10) / BH_PHYS_TRIG_SCALE) * (f64)vehicle->world_speed));
    vy = (f32)((((f64)(f32)sins(angle_pitch) / BH_PHYS_TRIG_SCALE) * impulse_d) +
               (((f64)(f32)sins((u16)vehicle->pitch_10) / BH_PHYS_TRIG_SCALE) * (f64)vehicle->world_speed));

    horiz_sq = (vx * vx) + (vz * vz);
    total_speed = sqrtf((vy * vy) + horiz_sq);
    horiz_speed = sqrtf(horiz_sq);

    vehicle->move_yaw = Core_Routine_035(vx, vz);
    vehicle->pitch_10 = Core_Routine_035(horiz_speed, vy);
    AlienHarvesters_111(vehicle_words, total_speed);

    yaw_diff = AlienHarvesters_080(vehicle->move_yaw, vehicle->yaw);
    if ((yaw_diff >= BH_PHYS_YAW_REVERSE_POS) || (yaw_diff < BH_PHYS_YAW_REVERSE_NEG)) {
        vehicle->move_yaw = (s16)((u16)vehicle->move_yaw + BH_PHYS_ANGLE_FLIP_180);
        AlienHarvesters_111(vehicle_words, (f32)(-vehicle->speed_fixed));
    }

    if (BhPhys_PtrToAddr(vehicle_words) == gBhState_0019) {
        gArenaWork_0468 = (s16)angle_yaw;
    }
    vehicle->flags_20 |= BH_PHYS_FLAG_MOUNTED;
}

void VehiclePhysics_034(s16 *vehicle_words, f32 delta_vx, f32 delta_vy, f32 delta_vz) {
    void *slot_raw = vehicle_words;
    BhPhysVehicleSlot *vehicle = slot_raw;

    if ((vehicle->health <= 0) || ((gBhState_0068 != 1) && (BhPhys_PtrToAddr(vehicle_words) == gBhState_0019))) {
        return;
    }

    vehicle->vel_x += delta_vx;
    vehicle->vel_y += delta_vy;
    vehicle->vel_z += delta_vz;

    if ((delta_vy > 0.0f) && ((vehicle->flags_20 & BH_PHYS_FLAG_ON_GROUND) == 0U)) {
        vehicle->flags_20 |= BH_PHYS_FLAG_ON_GROUND;
        vehicle->pitch_10 = 0;
        AlienHarvesters_109(vehicle_words, 1.0f);
    }

    vehicle->flags_20 |= BH_PHYS_FLAG_MOUNTED;
    if (BhPhys_PtrToAddr(vehicle_words) == gBhState_0019) {
        gArenaWork_0468 = Core_Routine_035(delta_vx, delta_vz);
    }
}

void VehiclePhysics_035(s16 *vehicle_words, u16 angle_yaw, s16 angle_pitch, f32 impulse) {
    void *slot_raw = vehicle_words;
    BhPhysVehicleSlot *vehicle = slot_raw;
    u16 pitch_u;
    f64 impulse_d;

    if ((vehicle->health <= 0) || ((gBhState_0068 != 1) && (BhPhys_PtrToAddr(vehicle_words) == gBhState_0019))) {
        return;
    }

    pitch_u = (u16)angle_pitch;
    impulse_d = (f64)impulse;

    vehicle->vel_x = (f32)((f64)vehicle->vel_x +
                           (((f64)(f32)coss(angle_yaw) / BH_PHYS_TRIG_SCALE) *
                            ((f64)(f32)coss(pitch_u) / BH_PHYS_TRIG_SCALE) * impulse_d));
    vehicle->vel_y = (f32)((f64)vehicle->vel_y +
                           (((f64)(f32)sins(pitch_u) / BH_PHYS_TRIG_SCALE) * impulse_d));
    vehicle->vel_z = (f32)((f64)vehicle->vel_z +
                           (((f64)(f32)sins(angle_yaw) / BH_PHYS_TRIG_SCALE) *
                            ((f64)(f32)coss(pitch_u) / BH_PHYS_TRIG_SCALE) * impulse_d));

    if ((vehicle->vel_y > 0.0f) && ((vehicle->flags_20 & BH_PHYS_FLAG_ON_GROUND) == 0U)) {
        vehicle->flags_20 |= BH_PHYS_FLAG_ON_GROUND;
        vehicle->pitch_10 = 0;
        AlienHarvesters_109(vehicle_words, 1.0f);
    }

    vehicle->flags_20 |= BH_PHYS_FLAG_MOUNTED;
    if (BhPhys_PtrToAddr(vehicle_words) == gBhState_0019) {
        gArenaWork_0468 = (s16)angle_yaw;
    }
}

s32 *VehiclePhysics_036(void) {
    void *nodes_raw = &gArenaWork_0650;
    BhPhysTetherNode *nodes = nodes_raw;
    BhPhysTetherNode *tail = &nodes[BH_PHYS_TETHER_NODE_COUNT - 1];
    BhPhysTetherNode *head = &nodes[0];
    BhPhysAddrConv ret_conv = { 0 };
    f32 next_x;
    f32 next_y;
    f32 next_z;
    s32 i;

    tail->vel_x = (f32)((f64)tail->vel_x * BH_PHYS_TETHER_DAMPING);
    tail->vel_y = (f32)(((f64)tail->vel_y * BH_PHYS_TETHER_DAMPING) - BH_PHYS_TETHER_GRAVITY);
    tail->vel_z = (f32)((f64)tail->vel_z * BH_PHYS_TETHER_DAMPING);
    tail->pos_x += tail->vel_x;
    tail->pos_y += tail->vel_y;
    tail->pos_z += tail->vel_z;

    next_x = tail->pos_x;
    next_y = tail->pos_y;
    next_z = tail->pos_z;

    for (i = BH_PHYS_TETHER_NODE_COUNT - 2; i >= 1; i--) {
        f32 prev_x = nodes[i - 1].pos_x;
        f32 prev_y = nodes[i - 1].pos_y;
        f32 prev_z = nodes[i - 1].pos_z;
        f32 cur_x = nodes[i].pos_x;
        f32 cur_y = nodes[i].pos_y;
        f32 cur_z = nodes[i].pos_z;
        f32 mid_x = (f32)((f64)next_x - ((f64)(next_x - prev_x) * BH_PHYS_TETHER_MID_BLEND));
        f32 mid_y = (f32)((f64)next_y - ((f64)(next_y - prev_y) * BH_PHYS_TETHER_MID_BLEND));
        f32 mid_z = (f32)((f64)next_z - ((f64)(next_z - prev_z) * BH_PHYS_TETHER_MID_BLEND));

        nodes[i].vel_x = (f32)(((f64)nodes[i].vel_x * BH_PHYS_TETHER_DAMPING) + (f64)(mid_x - cur_x));
        nodes[i].vel_y = (f32)((((f64)nodes[i].vel_y * BH_PHYS_TETHER_DAMPING) + (f64)(mid_y - cur_y)) - BH_PHYS_TETHER_GRAVITY);
        nodes[i].vel_z = (f32)(((f64)nodes[i].vel_z * BH_PHYS_TETHER_DAMPING) + (f64)(mid_z - cur_z));

        next_x = (f32)((f64)cur_x + ((f64)nodes[i].vel_x * BH_PHYS_TETHER_VEL_STEP));
        next_y = (f32)((f64)cur_y + ((f64)nodes[i].vel_y * BH_PHYS_TETHER_VEL_STEP));
        next_z = (f32)((f64)cur_z + ((f64)nodes[i].vel_z * BH_PHYS_TETHER_VEL_STEP));

        nodes[i].pos_x = next_x;
        nodes[i].pos_y = next_y;
        nodes[i].pos_z = next_z;
    }

    head->vel_x = (f32)((f64)head->vel_x * BH_PHYS_TETHER_DAMPING);
    head->vel_y = (f32)(((f64)head->vel_y * BH_PHYS_TETHER_DAMPING) - BH_PHYS_TETHER_GRAVITY);
    head->vel_z = (f32)((f64)head->vel_z * BH_PHYS_TETHER_DAMPING);
    head->pos_x += head->vel_x;
    head->pos_y += head->vel_y;
    head->pos_z += head->vel_z;

    for (i = BH_PHYS_TETHER_CHECK_START; i >= 0; i--) {
        f32 terrain_y = (f32)AlienHarvesters_087((s16)(s32)nodes[i].pos_x, (s16)(s32)nodes[i].pos_z);

        if (terrain_y < nodes[i].pos_y) {
            ret_conv.addr = (uintptr_t)(u32)i;
            return ret_conv.s32_ptr;
        }
    }

    gArenaWork_0031 &= BH_PHYS_ARENA_MASK_TOP_BIT;
    return &gArenaWork_0031;
}
