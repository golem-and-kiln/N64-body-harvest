/* Actor-relative distance, facing-cone, line-of-sight, melee hit, and alert-flag helpers. */
#include "game_api.h"
#include "render/camera_and_projection_helpers.h"

STATIC_ASSERT(sizeof(BhCameraActorSlot) == 0x50, "BhCameraActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhCameraPlayerEntity) == 0x08, "BhCameraPlayerEntity must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhCameraPartNode) == 0x10, "BhCameraPartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhCameraActorWeaponSlot) == 0x68, "BhCameraActorWeaponSlot must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhCameraWeaponDamageSlot) == 0x18, "BhCameraWeaponDamageSlot must be 0x18 bytes");

/* Converts a 32-bit guest virtual address into a generic pointer without pointer casts. */
static void *BhCamera_AddrToPtr(u32 addr) {
    BhCameraAddrConv conv = { 0 };

    conv.addr = addr;
    return conv.ptr;
}

/* Returns a pointer to the actor slot at actor_idx in gBhState_0007. */
static BhCameraActorSlot *BhCamera_GetActorSlot(s32 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhCameraActorSlot *actors = actors_raw;

    return &actors[(u32)actor_idx & BH_CAMERA_ACTOR_INDEX_MASK];
}

/* Returns a pointer to the active player or vehicle entity referenced by gBhState_0019. */
static BhCameraPlayerEntity *BhCamera_GetActivePlayer(void) {
    return BhCamera_AddrToPtr(gBhState_0019);
}

/* Returns TRUE when the 2D heading (dx, dz) lies within max_angle of ref_yaw. */
static s32 BhCamera_IsWithinYawCone(s32 dx, s32 dz, s16 ref_yaw, u16 max_angle) {
    s16 bearing = Core_Routine_035((f32)dx, (f32)dz);
    s32 angle_diff = (s32)bearing - (s32)ref_yaw;

    return (ABS(angle_diff) < (s32)max_angle) ? TRUE : FALSE;
}

s16 CameraAnd_013(s16 *pos_a_ptr, s16 *pos_b_ptr) {
    void *a_raw = pos_a_ptr;
    void *b_raw = pos_b_ptr;
    const Vec3s *pos_a = a_raw;
    const Vec3s *pos_b = b_raw;
    s32 diff_x = (s32)pos_a->x - (s32)pos_b->x;
    s32 diff_y = (s32)pos_a->y - (s32)pos_b->y;
    s32 diff_z = (s32)pos_a->z - (s32)pos_b->z;
    s32 half_x = ABS(diff_x) >> BH_CAMERA_HALF_SHIFT_BITS;
    s32 half_y = ABS(diff_y) >> BH_CAMERA_HALF_SHIFT_BITS;
    s32 half_z = ABS(diff_z) >> BH_CAMERA_HALF_SHIFT_BITS;
    s32 dist_sq_quartered = (half_x * half_x) + (half_y * half_y) + (half_z * half_z);

    return (s16)((s32)sqrtf((f32)dist_sq_quartered) * BH_CAMERA_DIST_UNPACK_MUL);
}

s32 CameraAnd_014(u8 actor_idx, u16 max_angle) {
    const BhCameraActorSlot *actor = BhCamera_GetActorSlot((s32)actor_idx);
    const BhCameraPlayerEntity *player = BhCamera_GetActivePlayer();
    s32 dx = (s32)player->pos_x - (s32)actor->pos_x;
    s32 dz = (s32)player->pos_z - (s32)actor->pos_z;

    return BhCamera_IsWithinYawCone(dx, dz, actor->yaw, max_angle);
}

s32 CameraAnd_015(s32 actor_idx, u16 max_angle) {
    const BhCameraActorSlot *actor = BhCamera_GetActorSlot(actor_idx);
    s32 dx = (s32)actor->target_x - (s32)actor->pos_x;
    s32 dz = (s32)actor->target_z - (s32)actor->pos_z;

    return BhCamera_IsWithinYawCone(dx, dz, actor->yaw, max_angle);
}

s32 CameraAnd_016(u8 actor_idx, u8 part_idx, u16 max_angle) {
    void *parts_raw = &gArenaWork_0002;
    const BhCameraPartNode *parts = parts_raw;
    const BhCameraPartNode *part = &parts[part_idx];
    BhCameraActorSlot *actor = BhCamera_GetActorSlot((s32)actor_idx);
    const BhCameraPlayerEntity *player = BhCamera_GetActivePlayer();
    s32 world_x = 0;
    s32 world_y = 0;
    s32 world_z = 0;
    f32 dx;
    f32 dz;
    s16 bearing;
    s16 angle_diff;

    WeaponsAnd_070(&actor->pos_x, part->pos_x, 0, part->pos_z, &world_x, &world_y, &world_z);
    dx = (f32)((s32)player->pos_x - world_x);
    dz = (f32)((s32)player->pos_z - world_z);
    bearing = Core_Routine_035(dx, dz);
    angle_diff = (s16)(((s32)bearing - (s32)actor->yaw) + (s32)part->rot_z);

    return (ABS((s32)angle_diff) < (s32)max_angle) ? TRUE : FALSE;
}

s32 CameraAnd_017(s32 actor_idx, u16 max_angle) {
    const BhCameraActorSlot *actor = BhCamera_GetActorSlot(actor_idx);
    const BhCameraPlayerEntity *player = BhCamera_GetActivePlayer();
    s32 dx = (s32)actor->pos_x - (s32)player->pos_x;
    s32 dz = (s32)actor->pos_z - (s32)player->pos_z;

    return BhCamera_IsWithinYawCone(dx, dz, player->yaw, max_angle);
}

s32 CameraAnd_018(s32 actor_idx) {
    const BhCameraActorSlot *actor = BhCamera_GetActorSlot(actor_idx);
    const BhCameraPlayerEntity *player = BhCamera_GetActivePlayer();
    s32 dx = (s32)player->pos_x - (s32)actor->pos_x;
    s32 dz = (s32)player->pos_z - (s32)actor->pos_z;
    s32 max_horiz = MAX(ABS(dx), ABS(dz));

    if ((player->pos_y < actor->pos_y) && (max_horiz < BH_CAMERA_UNDERNEATH_RANGE)) {
        return TRUE;
    }
    return FALSE;
}

s32 CameraAnd_019(u8 actor_idx) {
    return ((((u32)actor_idx + gBhState_0017) % BH_CAMERA_VIS_FRAME_PERIOD) == 0U) ? TRUE : FALSE;
}

void CameraAnd_020(u8 actor_idx) {
    BhCameraActorSlot *actor = BhCamera_GetActorSlot((s32)actor_idx);
    const BhCameraPlayerEntity *player = BhCamera_GetActivePlayer();
    s32 src_x = (s32)actor->pos_x;
    s32 src_y = ((actor->flags & BH_CAMERA_ACTOR_FLAG_NO_EYE_LIFT) != 0U)
                    ? (s32)actor->pos_y
                    : ((s32)actor->pos_y + BH_CAMERA_ACTOR_EYE_OFFSET_Y);
    s32 src_z = (s32)actor->pos_z;
    s32 dst_x = (s32)player->pos_x;
    s32 dst_y = (gArenaWork_0009 >= (s32)player->pos_y)
                    ? (s32)player->pos_y
                    : ((s32)player->pos_y + BH_CAMERA_PLAYER_EYE_OFFSET_Y);
    s32 dst_z = (s32)player->pos_z;

    if (CameraAnd_019(actor_idx) == 0) {
        return;
    }

    if ((CameraAnd_039((s32)actor_idx, src_x, src_y, src_z, dst_x, dst_y, dst_z) != 0) ||
        (WeaponsAnd_062(
             (s16)src_x,
             (s16)src_y,
             (s16)src_z,
             &dst_x,
             &dst_y,
             &dst_z,
             0,
             BH_CAMERA_LOS_COLLIDE_MASK
         ) != 0)) {
        actor->los_clear = FALSE;
        return;
    }

    actor->los_clear = TRUE;
}

void CameraAnd_021(u8 actor_idx, s32 max_angle) {
    BhCameraActorSlot *actor;
    BhCameraPlayerEntity *player;
    void *archetypes_raw;
    const BhCameraActorWeaponSlot *archetypes;
    void *weapons_raw;
    const BhCameraWeaponDamageSlot *weapons;
    s32 weapon_idx;

    if (CameraAnd_014(actor_idx, (u16)max_angle) == 0) {
        return;
    }

    actor = BhCamera_GetActorSlot((s32)actor_idx);
    if (actor->attack_cooldown != 0) {
        return;
    }

    player = BhCamera_GetActivePlayer();
    archetypes_raw = &gArenaWork_0813;
    archetypes = archetypes_raw;
    weapons_raw = &gGameData_0349;
    weapons = weapons_raw;
    weapon_idx = archetypes[actor->type_id].weapon_id;

    WeaponsAnd_046(&player->pos_x, weapons[weapon_idx].damage, actor->pos_x, actor->pos_z);
    actor->attack_cooldown = BH_CAMERA_MELEE_COOLDOWN_TICKS;
}

void CameraAnd_022(s32 actor_idx) {
    BhCameraActorSlot *actor = BhCamera_GetActorSlot(actor_idx);

    actor->flags |= BH_CAMERA_ACTOR_FLAG_ALERT;
}

s32 CameraAnd_023(s32 actor_idx) {
    BhCameraActorSlot *actor = BhCamera_GetActorSlot(actor_idx);

    if ((actor->flags & BH_CAMERA_ACTOR_FLAG_HOSTILE) != 0U) {
        actor->flags |= BH_CAMERA_ACTOR_FLAG_ALERT;
        return TRUE;
    }
    return FALSE;
}

s32 CameraAnd_024(s32 actor_idx) {
    BhCameraActorSlot *actor = BhCamera_GetActorSlot(actor_idx);
    const BhCameraActorSlot *parent = BhCamera_GetActorSlot((s32)actor->parent_idx);

    if ((parent->flags & BH_CAMERA_ACTOR_FLAG_HOSTILE) != 0U) {
        actor->flags |= BH_CAMERA_ACTOR_FLAG_ALERT;
        return TRUE;
    }
    return FALSE;
}
