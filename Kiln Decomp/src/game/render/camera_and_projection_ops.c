/* Actor proximity checks, alert-flag updates, and articulated turret yaw/pitch tracking toward targets or the player. */
#include "game_api.h"
#include "render/camera_and_projection_ops.h"

STATIC_ASSERT(sizeof(BhCamOpsActorSlot) == 0x50, "BhCamOpsActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhCamOpsEntity) == 0x06, "BhCamOpsEntity must be 0x06 bytes");
STATIC_ASSERT(sizeof(BhCamOpsPartNode) == 0x10, "BhCamOpsPartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhCamOpsActorType) == 0x68, "BhCamOpsActorType must be 0x68 bytes");
STATIC_ASSERT(offsetof(BhCamOpsActorSlot, type_id) == 0x1A, "BhCamOpsActorSlot.type_id must be at 0x1A");
STATIC_ASSERT(offsetof(BhCamOpsActorSlot, flags) == 0x20, "BhCamOpsActorSlot.flags must be at 0x20");
STATIC_ASSERT(offsetof(BhCamOpsPartNode, rot_z) == 0x06, "BhCamOpsPartNode.rot_z must be at 0x06");
STATIC_ASSERT(offsetof(BhCamOpsPartNode, rot_y) == 0x0A, "BhCamOpsPartNode.rot_y must be at 0x0A");
STATIC_ASSERT(offsetof(BhCamOpsActorType, aim_turn_rate) == 0x42, "BhCamOpsActorType.aim_turn_rate must be at 0x42");
STATIC_ASSERT(offsetof(BhCamOpsActorType, vision_cone_scale) == 0x51, "BhCamOpsActorType.vision_cone_scale must be at 0x51");

/* Converts a 32-bit guest virtual address into a generic host pointer without casts. */
static void *BhCamOps_AddrToPtr(u32 addr) {
    BhCamOpsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Returns a pointer to the actor slot at actor_idx in gBhState_0007. */
static BhCamOpsActorSlot *BhCamOps_GetActorSlot(s32 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhCamOpsActorSlot *actors = actors_raw;

    return &actors[(u32)actor_idx & BH_CAM_OPS_ACTOR_INDEX_MASK];
}

/* Returns a pointer to the active player or vehicle entity referenced by gBhState_0019. */
static const BhCamOpsEntity *BhCamOps_GetActivePlayer(void) {
    return BhCamOps_AddrToPtr(gBhState_0019);
}

/* Returns the base pointer to the 0x10-byte articulated part table at gArenaWork_0002. */
static BhCamOpsPartNode *BhCamOps_GetParts(void) {
    void *parts_raw = &gArenaWork_0002;

    return parts_raw;
}

/* Returns the base pointer to the 0x68-byte actor archetype table at gArenaWork_0010. */
static const BhCamOpsActorType *BhCamOps_GetActorTypes(void) {
    void *types_raw = &gArenaWork_0010;

    return types_raw;
}

/* Computes the horizontal Chebyshev (max(|dx|, |dz|)) distance between actor and player. */
static s32 BhCamOps_ChebyshevDistXZ(const BhCamOpsActorSlot *actor, const BhCamOpsEntity *player) {
    s32 dx = (s32)player->pos_x - (s32)actor->pos_x;
    s32 dz = (s32)player->pos_z - (s32)actor->pos_z;

    return MAX(ABS(dx), ABS(dz));
}

/* Computes the 16-bit elevation pitch angle from origin to target. */
static s16 BhCamOps_ComputeElevationPitch(s16 origin_x, s16 origin_y, s16 origin_z,
                                          s16 target_x, s16 target_y, s16 target_z) {
    s16 dx = (s16)(target_x - origin_x);
    s16 dy = (s16)(target_y - origin_y);
    s16 dz = (s16)(target_z - origin_z);
    f32 horiz_dist = sqrtf((f32)(((s32)dx * (s32)dx) + ((s32)dz * (s32)dz)));

    return Core_Routine_035(horiz_dist, (f32)(-dy));
}

/* Advances an articulated part's yaw toward rel_yaw and returns TRUE while outside 2*turn_rate. */
static s32 BhCamOps_StepPartYaw(BhCamOpsPartNode *part, s16 rel_yaw, s32 max_yaw, s16 turn_rate) {
    s32 remaining_err;

    part->rot_z = CameraAnd_028(part->rot_z, (s16)(-rel_yaw), max_yaw, -max_yaw, turn_rate);
    remaining_err = (s32)part->rot_z + (s32)rel_yaw;

    return (ABS(remaining_err) > ((s32)turn_rate * BH_CAM_OPS_TRACK_ERR_MULT)) ? TRUE : FALSE;
}

/* Advances an articulated part's pitch toward (target_x, target_y, target_z) within turret limits. */
static void BhCamOps_StepPartPitch(u8 actor_idx, s16 part_idx, s16 target_x, s16 target_y, s16 target_z) {
    const BhCamOpsActorSlot *actor = BhCamOps_GetActorSlot((s32)actor_idx);
    BhCamOpsPartNode *part = &BhCamOps_GetParts()[part_idx];
    const BhCamOpsActorType *actor_type = &BhCamOps_GetActorTypes()[actor->type_id];
    s16 target_pitch = BhCamOps_ComputeElevationPitch(
        actor->pos_x,
        (s16)(part->pos_y + actor->pos_y),
        actor->pos_z,
        target_x,
        target_y,
        target_z
    );

    part->rot_y = CameraAnd_028(
        part->rot_y,
        target_pitch,
        BH_CAM_OPS_PITCH_MAX,
        BH_CAM_OPS_PITCH_MIN,
        actor_type->aim_turn_rate
    );
}

s32 CameraAnd_025(u8 actor_idx) {
    const BhCamOpsActorSlot *actor = BhCamOps_GetActorSlot((s32)actor_idx);
    const BhCamOpsEntity *player = BhCamOps_GetActivePlayer();

    return (BhCamOps_ChebyshevDistXZ(actor, player) < BH_CAM_OPS_PROXIMITY_RANGE) ? TRUE : FALSE;
}

s32 CameraAnd_026(s32 actor_idx, s32 max_range) {
    BhCamOpsActorSlot *actor = BhCamOps_GetActorSlot(actor_idx);
    const BhCamOpsEntity *player = BhCamOps_GetActivePlayer();

    if (BhCamOps_ChebyshevDistXZ(actor, player) > max_range) {
        actor->flags |= BH_CAM_OPS_ACTOR_FLAG_ALERT;
        return TRUE;
    }

    actor->flags &= ~BH_CAM_OPS_ACTOR_FLAG_RANGE_ALERT;
    return FALSE;
}

s32 CameraAnd_027(s32 actor_idx) {
    u8 idx = (u8)((u32)actor_idx & BH_CAM_OPS_ACTOR_INDEX_MASK);
    BhCamOpsActorSlot *actor = BhCamOps_GetActorSlot((s32)idx);
    const BhCamOpsActorType *actor_type = &BhCamOps_GetActorTypes()[actor->type_id];
    u16 half_fov = (u16)((u32)actor_type->vision_cone_scale * BH_CAM_OPS_VISION_CONE_STEP);

    if (CameraAnd_014(idx, half_fov) != 0) {
        actor->flags |= BH_CAM_OPS_ACTOR_FLAG_ALERT;
        return TRUE;
    }

    return FALSE;
}

s16 CameraAnd_028(s16 current_angle, s16 target_angle, s32 max_angle, s32 min_angle, s16 step) {
    s16 delta = (s16)(target_angle - current_angle);
    s16 next_angle = current_angle;

    if ((delta > step) && ((s32)current_angle < max_angle)) {
        return (s16)(current_angle + step);
    }

    if ((delta < -step) && (min_angle < (s32)next_angle)) {
        next_angle = (s16)(next_angle - step);
    }

    return next_angle;
}

s32 CameraAnd_029(u8 actor_idx, s16 part_idx, s32 max_yaw, s16 target_x, s16 target_z) {
    const BhCamOpsActorSlot *actor = BhCamOps_GetActorSlot((s32)actor_idx);
    const BhCamOpsActorType *actor_type = &BhCamOps_GetActorTypes()[actor->type_id];
    BhCamOpsPartNode *part = &BhCamOps_GetParts()[part_idx];
    s16 bearing = Core_Routine_035((f32)((s32)target_x - (s32)actor->pos_x),
                                   (f32)((s32)target_z - (s32)actor->pos_z));
    s16 rel_yaw = (s16)(bearing - actor->yaw);

    return BhCamOps_StepPartYaw(part, rel_yaw, max_yaw, actor_type->aim_turn_rate);
}

void CameraAnd_030(s16 origin_x, s16 origin_y, s16 origin_z, s16 target_x, s16 target_y, s16 target_z) {
    /* Core_Routine_035 leaves the s16 pitch in $v0 in the binary; prototype here is void. */
    BhCamOps_ComputeElevationPitch(origin_x, origin_y, origin_z, target_x, target_y, target_z);
}

void CameraAnd_031(u8 actor_idx, s16 part_idx, s16 target_x, s16 target_y, s16 target_z) {
    BhCamOps_StepPartPitch(actor_idx, part_idx, target_x, target_y, target_z);
}

void CameraAnd_032(u8 actor_idx, s16 part_idx, s16 target_x, s16 target_y, s16 target_z) {
    CameraAnd_031(actor_idx, part_idx, target_x, target_y, target_z);
    CameraAnd_029(actor_idx, part_idx, BH_CAM_OPS_TURRET_YAW_LIMIT, target_x, target_z);
}

s32 CameraAnd_033(u8 actor_idx, s16 part_idx, s32 max_yaw) {
    const BhCamOpsActorSlot *actor = BhCamOps_GetActorSlot((s32)actor_idx);
    const BhCamOpsEntity *player = BhCamOps_GetActivePlayer();
    const BhCamOpsActorType *actor_type = &BhCamOps_GetActorTypes()[actor->type_id];
    BhCamOpsPartNode *part = &BhCamOps_GetParts()[part_idx];
    s16 bearing = Core_Routine_035((f32)((s32)player->pos_x - (s32)actor->pos_x),
                                   (f32)((s32)player->pos_z - (s32)actor->pos_z));
    s16 rel_yaw = (s16)(bearing - actor->yaw);

    return BhCamOps_StepPartYaw(part, rel_yaw, max_yaw, actor_type->aim_turn_rate);
}

s32 CameraAnd_034(u8 actor_idx, s16 part_idx, s32 max_yaw) {
    BhCamOpsActorSlot *actor = BhCamOps_GetActorSlot((s32)actor_idx);
    const BhCamOpsEntity *player = BhCamOps_GetActivePlayer();
    const BhCamOpsActorType *actor_type = &BhCamOps_GetActorTypes()[actor->type_id];
    BhCamOpsPartNode *part = &BhCamOps_GetParts()[part_idx];
    s32 world_x = 0;
    s32 world_y = 0;
    s32 world_z = 0;
    s16 bearing;
    s16 rel_yaw;

    WeaponsAnd_070(&actor->pos_x, part->pos_x, 0, part->pos_z, &world_x, &world_y, &world_z);
    bearing = Core_Routine_035((f32)((s32)player->pos_x - world_x),
                               (f32)((s32)player->pos_z - world_z));
    rel_yaw = (s16)(bearing - actor->yaw);

    return BhCamOps_StepPartYaw(part, rel_yaw, max_yaw, actor_type->aim_turn_rate);
}

void CameraAnd_035(s16 origin_x, s16 origin_y, s16 origin_z) {
    const BhCamOpsEntity *player = BhCamOps_GetActivePlayer();

    /* Core_Routine_035 leaves the s16 pitch in $v0 in the binary; prototype here is void. */
    BhCamOps_ComputeElevationPitch(origin_x, origin_y, origin_z,
                                   player->pos_x, player->pos_y, player->pos_z);
}

void CameraAnd_036(u8 actor_idx, s16 part_idx) {
    const BhCamOpsEntity *player = BhCamOps_GetActivePlayer();

    BhCamOps_StepPartPitch(actor_idx, part_idx, player->pos_x, player->pos_y, player->pos_z);
}
