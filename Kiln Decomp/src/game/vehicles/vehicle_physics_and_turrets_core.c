/* Vehicle sub-part transform, turret/beacon effect, and matrix-basis orientation callbacks. */
#include "game_api.h"
#include "vehicles/vehicle_physics_and_turrets_core.h"

STATIC_ASSERT(sizeof(BhVehModelPart) == 0x10, "BhVehModelPart must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhVehPlayerSlot) == 0x10, "BhVehPlayerSlot prefix must be 0x10 bytes");

static void *BhVeh_ResolveGuestAddr(u32 addr) {
    BhVehAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

static void BhVeh_RenderPart(s32 part_idx, s16 rot_x, s16 rot_y, s16 rot_z, Vec3s *scale) {
    void *parts_raw = &gGameData_0269;
    BhVehModelPart *parts = parts_raw;
    void *rot_raw = &gBhState_0021;
    Vec3s *rot = rot_raw;
    s16 *scale_ptr = (scale != NULL) ? &scale->x : NULL;

    rot->x = rot_x;
    rot->y = rot_y;
    rot->z = rot_z;
    Render_Routine_003(&parts[part_idx].pos_x, rot, scale_ptr, BhVeh_ResolveGuestAddr((u32)gBhState_0024));
}

static void BhVeh_TransformByWorkMtx(f32 x, f32 y, f32 z, f32 *out_x, f32 *out_y, f32 *out_z) {
    BhVehSdkBridge sdk_bridge;

    sdk_bridge.sdk_mtx_cat_fn = guMtxCatL;
    sdk_bridge.mtx_xfm_fn(&gArenaWork_0626, x, y, z, out_x, out_y, out_z);
}

static void BhVeh_ConcatActiveMatrix(void) {
    BhVehSdkBridge sdk_bridge;

    sdk_bridge.sdk_align_fn = guAlign;
    sdk_bridge.mtx_cat_fn(BhVeh_ResolveGuestAddr((u32)gBhState_0024), &gArenaWork_0626, &gArenaWork_0626);
}

static s16 BhVeh_ComputeAxisSlope(f32 dx, f32 dy, f32 dz) {
    f32 horiz_dist = sqrtf((dx * dx) + (dz * dz));

    return (s16)(-Core_Routine_035(horiz_dist, dy));
}

void VehiclePhysics_001(u8 part_idx) {
    BhVeh_RenderPart((s32)part_idx, 0, 0, gArenaWork_0596, NULL);
}

void VehiclePhysics_002(s32 part_idx) {
    f32 beacon_x;
    f32 beacon_y;
    f32 beacon_z;

    BhVeh_TransformByWorkMtx(
        BH_VEH_BEACON_LOCAL_X,
        BH_VEH_BEACON_LOCAL_Y,
        BH_VEH_BEACON_LOCAL_Z,
        &beacon_x,
        &beacon_y,
        &beacon_z
    );

    if (((u32)gArenaWork_0031 & BH_VEH_FLAG_BEACON_ACTIVE) != 0U) {
        u8 color_r = BH_VEH_SPARK_R_ALT;
        u8 color_g;
        u8 color_b;

        if (((u32)gArenaWork_0031 & BH_VEH_FLAG_BEACON_ALT_COLOR) != 0U) {
            color_r = BH_VEH_SPARK_R_PRIMARY;
            color_g = BH_VEH_SPARK_G_PRIMARY;
            color_b = BH_VEH_SPARK_B_PRIMARY;
        } else {
            color_g = BH_VEH_SPARK_G_ALT;
            color_b = BH_VEH_SPARK_B_ALT;
        }

        if (gBhState_0068 == BH_VEH_GAME_STATE_PLAYING) {
            s16 beacon_xs = (s16)(s32)beacon_x;
            s16 beacon_ys = (s16)(s32)beacon_y;
            s16 beacon_zs = (s16)(s32)beacon_z;
            void *player_raw = BhVeh_ResolveGuestAddr(gBhState_0019);
            BhVehPlayerSlot *player = player_raw;
            u16 trig_angle = (u16)(((u32)(s32)player->pitch_0E + BH_VEH_ANGLE_90) & BH_VEH_ANGLE_U16_MASK);
            f32 sin_norm = (f32)((f64)(f32)sins(trig_angle) / BH_VEH_TRIG_SCALE);
            f32 neg_cos_norm = (f32)(-((f64)(f32)coss(trig_angle) / BH_VEH_TRIG_SCALE));
            s8 dir_x = (s8)(s32)(sin_norm * BH_VEH_DIR_BYTE_SCALE);

            (void)HudAnd_033(
                beacon_xs,
                beacon_ys,
                beacon_zs,
                0,
                BH_VEH_SPARK_VEL_Y,
                0,
                BH_VEH_SPARK_SPEED,
                BH_VEH_SPARK_SCALE,
                BH_VEH_SPARK_BURST,
                BH_VEH_SPARK_SPREAD,
                color_r,
                color_g,
                color_b,
                BH_VEH_ALPHA_FULL
            );
            (void)HudAnd_033(
                player->pos_x,
                player->pos_y,
                player->pos_z,
                dir_x,
                BH_VEH_PLUME_VEL_Y,
                (s8)(s32)(neg_cos_norm * BH_VEH_DIR_BYTE_SCALE),
                BH_VEH_PLUME_SPEED,
                BH_VEH_PLUME_SCALE,
                BH_VEH_PLUME_BURST_A,
                BH_VEH_PLUME_SPREAD,
                0U,
                BH_VEH_ALPHA_FULL,
                0U,
                BH_VEH_ALPHA_FULL
            );
            if (((u32)gArenaWork_0031 & BH_VEH_FLAG_PLUME_EXTRA_BURST) != 0U) {
                gArenaWork_0031 = (s32)((u32)gArenaWork_0031 & ~BH_VEH_FLAG_PLUME_EXTRA_BURST);
                (void)HudAnd_033(
                    player->pos_x,
                    player->pos_y,
                    player->pos_z,
                    dir_x,
                    BH_VEH_PLUME_VEL_Y,
                    (s8)(s32)(neg_cos_norm * BH_VEH_DIR_BYTE_SCALE),
                    BH_VEH_PLUME_SPEED,
                    BH_VEH_PLUME_SCALE,
                    BH_VEH_PLUME_BURST_B,
                    BH_VEH_PLUME_SPREAD,
                    0U,
                    BH_VEH_ALPHA_FULL,
                    0U,
                    BH_VEH_ALPHA_FULL
                );
            }
            WaveAnd_056(NULL, BH_VEH_SFX_BEACON_A, beacon_xs, beacon_ys, beacon_zs);
            WaveAnd_056(NULL, BH_VEH_SFX_BEACON_B, beacon_xs, beacon_ys, beacon_zs);
        }
    }

    BhVeh_RenderPart(
        part_idx,
        0,
        0,
        (s16)((gBhState_0017 * BH_VEH_SPIN_MULT) & BH_VEH_SPIN_MASK),
        NULL
    );
}

void VehiclePhysics_003(u8 part_idx) {
    BhVeh_RenderPart((s32)part_idx, 0, 0, (s16)(-gArenaWork_0526), NULL);
}

void VehiclePhysics_004(s32 part_idx) {
    s16 roll_angle = Render_Routine_040(
        0,
        BH_VEH_OSCILLATE_AMP,
        (s32)(((u32)gArenaWork_0609 << BH_VEH_OSCILLATE_SHIFT) & BH_VEH_ANGLE_U16_MASK)
    );

    BhVeh_RenderPart(part_idx, 0, 0, roll_angle, NULL);
    BhVeh_ConcatActiveMatrix();
}

void VehiclePhysics_005(s32 part_idx) {
    BhVeh_RenderPart(part_idx, 0, (s16)Core_Routine_037(), 0, NULL);
}

void VehiclePhysics_006(s32 part_idx) {
    void *scale_raw = &gBhState_0022;
    Vec3s *scale = scale_raw;
    s16 rand_yaw = (s16)Core_Routine_037();

    scale->x = BH_VEH_PART_SCALE_3A1;
    scale->y = BH_VEH_PART_SCALE_3A1;
    scale->z = BH_VEH_PART_SCALE_3A1;
    BhVeh_RenderPart(part_idx, 0, rand_yaw, 0, scale);
}

void VehiclePhysics_007(u8 part_idx) {
    BhVeh_RenderPart((s32)part_idx, 0, gArenaWork_0631, 0, NULL);
}

void VehiclePhysics_008(u8 part_idx) {
    void *parts_raw = &gGameData_0269;
    BhVehModelPart *parts = parts_raw;
    BhVehModelPart *part = &parts[part_idx];
    void *pos_raw = &gBhState_0020;
    Vec3s *pos = pos_raw;
    f32 origin_x;
    f32 origin_y;
    f32 origin_z;
    f32 probe_x;
    f32 probe_y;
    f32 probe_z;

    pos->x = part->pos_x;
    pos->y = part->pos_y;
    pos->z = (s16)(part->pos_z + gArenaWork_0635);
    Render_Routine_003(&pos->x, NULL, NULL, BhVeh_ResolveGuestAddr((u32)gBhState_0024));

    BhVeh_ConcatActiveMatrix();
    BhVeh_TransformByWorkMtx(0.0f, 0.0f, 0.0f, &origin_x, &origin_y, &origin_z);

    BhVeh_TransformByWorkMtx(0.0f, 0.0f, BH_VEH_BASIS_PROBE_LEN, &probe_x, &probe_y, &probe_z);
    probe_x -= origin_x;
    probe_y -= origin_y;
    probe_z -= origin_z;
    gArenaWork_0613 = Core_Routine_035(probe_x, probe_z);
    gArenaWork_0614 = BhVeh_ComputeAxisSlope(probe_x, probe_y, probe_z);

    BhVeh_TransformByWorkMtx(BH_VEH_BASIS_PROBE_LEN, 0.0f, 0.0f, &probe_x, &probe_y, &probe_z);
    probe_x -= origin_x;
    probe_y -= origin_y;
    probe_z -= origin_z;
    gArenaWork_0615 = BhVeh_ComputeAxisSlope(probe_x, probe_y, probe_z);

    BhVeh_TransformByWorkMtx(0.0f, BH_VEH_MOUNT_LOCAL_Y, 0.0f, &gArenaWork_0616, &gArenaWork_0617, &gArenaWork_0618);
}

void VehiclePhysics_009(s32 part_idx) {
    BhVeh_RenderPart(part_idx, gArenaWork_0631, 0, 0, NULL);
}

void VehiclePhysics_010(s32 part_idx) {
    BhVeh_RenderPart(part_idx, (s16)(-gArenaWork_0631), 0, 0, NULL);
}

void VehiclePhysics_011(s32 part_idx) {
    BhVeh_RenderPart(part_idx, gArenaWork_0590, 0, 0, NULL);
}

void VehiclePhysics_012(s32 part_idx) {
    BhVeh_RenderPart(part_idx, (s16)(-gArenaWork_0590), 0, 0, NULL);
}
