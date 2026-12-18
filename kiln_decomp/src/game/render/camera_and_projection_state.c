/* Actor weapon aiming, friendly line-of-fire checks, muzzle dispatch, and patrol-fire state. */
#include "game_api.h"
#include "render/camera_and_projection_state.h"

STATIC_ASSERT(sizeof(BhCamStateActorSlot) == 0x50, "BhCamStateActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhCamStateActorType) == 0x68, "BhCamStateActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhCamStateWeaponDef) == 0x18, "BhCamStateWeaponDef must be 0x18 bytes");
STATIC_ASSERT(offsetof(BhCamStateActorSlot, speed_fixed) == 0x12, "BhCamStateActorSlot.speed_fixed must be at 0x12");
STATIC_ASSERT(offsetof(BhCamStateActorSlot, type_id) == 0x1A, "BhCamStateActorSlot.type_id must be at 0x1A");
STATIC_ASSERT(offsetof(BhCamStateActorSlot, fire_cooldown) == 0x1E, "BhCamStateActorSlot.fire_cooldown must be at 0x1E");
STATIC_ASSERT(offsetof(BhCamStateActorSlot, flags_20) == 0x20, "BhCamStateActorSlot.flags_20 must be at 0x20");
STATIC_ASSERT(offsetof(BhCamStateActorSlot, target_actor_idx) == 0x38, "BhCamStateActorSlot.target_actor_idx must be at 0x38");
STATIC_ASSERT(offsetof(BhCamStateActorType, col_dist_limit) == 0x08, "BhCamStateActorType.col_dist_limit must be at 0x08");
STATIC_ASSERT(offsetof(BhCamStateActorType, primary_muzzle_x) == 0x20, "BhCamStateActorType.primary_muzzle_x must be at 0x20");
STATIC_ASSERT(offsetof(BhCamStateActorType, alt_muzzle_x) == 0x2C, "BhCamStateActorType.alt_muzzle_x must be at 0x2C");
STATIC_ASSERT(offsetof(BhCamStateActorType, max_elev_angle) == 0x3C, "BhCamStateActorType.max_elev_angle must be at 0x3C");
STATIC_ASSERT(offsetof(BhCamStateActorType, flags_54) == 0x54, "BhCamStateActorType.flags_54 must be at 0x54");
STATIC_ASSERT(offsetof(BhCamStateWeaponDef, homing_turn_rate) == 0x0E, "BhCamStateWeaponDef.homing_turn_rate must be at 0x0E");
STATIC_ASSERT(offsetof(BhCamStateProjectile, target_addr) == 0x18, "BhCamStateProjectile.target_addr must be at 0x18");
STATIC_ASSERT(offsetof(BhCamStateProjectile, weapon_id) == 0x20, "BhCamStateProjectile.weapon_id must be at 0x20");

/* Converts a 32-bit guest virtual address into an opaque pointer without casts. */
static void *CamState_AddrToPtr(u32 addr) {
    BhCamStateAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Returns a pointer to the actor slot at actor_idx in gBhState_0007. */
static BhCamStateActorSlot *CamState_GetActorSlot(s32 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhCamStateActorSlot *actors = actors_raw;

    return &actors[actor_idx];
}

/* Returns a mutable pointer to the actor archetype record at type_id in gArenaWork_0010. */
static BhCamStateActorType *CamState_GetActorType(u8 type_id) {
    void *types_raw = &gArenaWork_0010;
    BhCamStateActorType *types = types_raw;

    return &types[type_id];
}

/* Evaluates 2D distance from a segment (a->b) to point t via WeaponsAnd_064. */
static s32 CamState_SegmentPointDist(s32 ax, s32 ay, s32 bx, s32 by, s32 tx, s32 ty) {
    return WeaponsAnd_064(
        (ax < 0) ? -1 : 0, (u32)ax,
        (ay < 0) ? -1 : 0, (u32)ay,
        (bx < 0) ? -1 : 0, (u32)bx,
        (by < 0) ? -1 : 0, (u32)by,
        (tx < 0) ? -1 : 0, (u32)tx,
        (ty < 0) ? -1 : 0, (u32)ty
    );
}

/* Resolves the active aiming target position, honoring per-actor target overrides. */
static const Vec3s *CamState_ResolveAimTarget(const BhCamStateActorSlot *actor) {
    void *target_raw = CamState_AddrToPtr(gBhState_0019);

    if (((actor->flags_20 & BH_CAM_STATE_ACT_FLAG_SKIP_OVERRIDE) == 0U) &&
        ((actor->flags_20 & BH_CAM_STATE_ACT_FLAG_USE_SLOT_TARGET) != 0U) &&
        (actor->target_actor_idx != BH_CAM_STATE_TARGET_NONE)) {
        target_raw = CamState_GetActorSlot((s32)actor->target_actor_idx);
    }

    return target_raw;
}

/* Aims along the actor's heading plus yaw_offset, clamps target elevation, and fires via CameraAnd_040. */
static s32 CamState_AimAndFireFromOrigin(
    u8 actor_idx,
    const BhCamStateActorSlot *actor,
    s32 weapon_slot,
    s16 yaw_offset,
    s32 origin_x,
    s32 origin_y,
    s32 origin_z,
    const Vec3s *target_pos
) {
    const BhCamStateActorType *atype = CamState_GetActorType(actor->type_id);
    s16 quarter_dx = (s16)((origin_x - (s32)target_pos->x) >> BH_CAM_STATE_DIST_SHIFT);
    s16 quarter_dz = (s16)((origin_z - (s32)target_pos->z) >> BH_CAM_STATE_DIST_SHIFT);
    f32 elev_rad = (f32)(((f64)(f32)atype->max_elev_angle * BH_CAM_STATE_PI_D) / BH_CAM_STATE_TRIG_SCALE_D);
    f32 cot_max_elev = cosf(elev_rad) / sinf(elev_rad);
    s16 horiz_dist = (s16)((s32)sqrtf((f32)((quarter_dx * quarter_dx) + (quarter_dz * quarter_dz))) * BH_CAM_STATE_DIST_UNPACK_MUL);
    u16 aim_yaw = (u16)(actor->heading_yaw + yaw_offset);
    s16 aim_x = (s16)(s32)((((f64)(f32)coss(aim_yaw) / BH_CAM_STATE_TRIG_SCALE_D) * (f64)horiz_dist) + (f64)origin_x);
    s16 aim_z = (s16)(s32)((((f64)(f32)sins(aim_yaw) / BH_CAM_STATE_TRIG_SCALE_D) * (f64)horiz_dist) + (f64)origin_z);
    s16 aim_y = (s16)(target_pos->y + BH_CAM_STATE_AIM_Y_OFFSET);
    f32 horiz_dist_f;
    f32 dy;
    f32 max_dy;

    if (horiz_dist == 0) {
        return FALSE;
    }

    horiz_dist_f = (f32)horiz_dist;
    dy = (f32)(origin_y - (s32)aim_y);
    max_dy = cot_max_elev * horiz_dist_f;

    if (max_dy < dy) {
        aim_y = (s16)(s32)((f32)origin_y - max_dy);
        dy = (f32)(origin_y - (s32)aim_y);
    }

    if (dy < (-cot_max_elev * horiz_dist_f)) {
        aim_y = (s16)(s32)((f32)origin_y + max_dy);
    }

    return CameraAnd_040(actor_idx, weapon_slot, (s32)aim_x, (s32)aim_y, (s32)aim_z);
}

void CameraAnd_037(u8 actor_idx, s16 target_yaw, s32 steer_param) {
    CameraAnd_036(actor_idx, target_yaw);
    CameraAnd_033(actor_idx, target_yaw, steer_param);
}

void CameraAnd_038(void *proj_ptr) {
    void *weapons_raw = &gGameData_0348;
    const BhCamStateWeaponDef *weapons = weapons_raw;
    void *proj_raw = proj_ptr;
    BhCamStateProjectile *proj = proj_raw;

    if ((proj != NULL) && (weapons[proj->weapon_id].homing_turn_rate != 0)) {
        proj->target_addr = gBhState_0019;
    }
}

s32 CameraAnd_039(
    s32 shooter_idx,
    s32 start_x,
    s32 start_y,
    s32 start_z,
    s32 end_x,
    s32 end_y,
    s32 end_z
) {
    const BhCamStateActorSlot *shooter = CamState_GetActorSlot(shooter_idx);
    const BhCamStateActorType *shooter_type = CamState_GetActorType(shooter->type_id);
    s32 min_x;
    s32 max_x;
    s32 min_z;
    s32 max_z;
    s32 other_idx;

    if ((shooter_type->flags_54 & BH_CAM_STATE_TYPE_FLAG_NO_ALLY_BLOCK) != 0U) {
        return FALSE;
    }

    min_x = MIN(start_x, end_x) - BH_CAM_STATE_BBOX_PAD;
    max_x = MAX(start_x, end_x) + BH_CAM_STATE_BBOX_PAD;
    min_z = MIN(start_z, end_z) - BH_CAM_STATE_BBOX_PAD;
    max_z = MAX(start_z, end_z) + BH_CAM_STATE_BBOX_PAD;

    for (other_idx = 0; other_idx < BH_CAM_STATE_MAX_ACTORS; other_idx++) {
        const BhCamStateActorSlot *other;
        const BhCamStateActorType *other_type;
        s32 abs_dx;
        s32 abs_dz;
        s32 vert_dist;

        if (other_idx == shooter_idx) {
            continue;
        }

        other = CamState_GetActorSlot(other_idx);
        if (((s32)other->pos_x < min_x) || ((s32)other->pos_x > max_x) ||
            ((s32)other->pos_z < min_z) || ((s32)other->pos_z > max_z) ||
            ((s32)other->type_id < BH_CAM_STATE_MIN_SOLID_TYPE)) {
            continue;
        }

        other_type = CamState_GetActorType(other->type_id);
        if (CamState_SegmentPointDist(start_x, start_z, end_x, end_z, (s32)other->pos_x, (s32)other->pos_z) >=
            other_type->col_dist_limit) {
            continue;
        }

        abs_dx = ABS(start_x - end_x);
        abs_dz = ABS(start_z - end_z);
        if (abs_dz < abs_dx) {
            vert_dist = CamState_SegmentPointDist(start_x, start_y, end_x, end_y, (s32)other->pos_x, (s32)other->pos_y);
        } else {
            vert_dist = CamState_SegmentPointDist(start_z, start_y, end_z, end_y, (s32)other->pos_z, (s32)other->pos_y);
        }

        if (vert_dist < other_type->col_dist_limit) {
            return TRUE;
        }
    }

    return FALSE;
}

s32 CameraAnd_040(u8 actor_idx, s32 weapon_slot, s32 target_x, s32 target_y, s32 target_z) {
    BhCamStateActorSlot *actor = CamState_GetActorSlot((s32)actor_idx);
    BhCamStateActorType *atype;
    s32 muzzle_x = 0;
    s32 muzzle_y = 0;
    s32 muzzle_z = 0;

    if (actor->fire_cooldown != 0) {
        return FALSE;
    }

    atype = CamState_GetActorType(actor->type_id);
    if (((atype->flags_54 & BH_CAM_STATE_TYPE_FLAG_ALT_SIDES) != 0U) &&
        ((actor->flags_20 & BH_CAM_STATE_ACT_FLAG_ALT_MUZZLE_SIDE) != 0U)) {
        atype->primary_muzzle_x = (s16)(-atype->primary_muzzle_x);
        atype->alt_muzzle_x = (s16)(-atype->alt_muzzle_x);
    }

    WeaponsAnd_071(&actor->pos_x, weapon_slot, &muzzle_x, &muzzle_y, &muzzle_z);
    if (CameraAnd_039((s32)actor_idx, muzzle_x, muzzle_y, muzzle_z, target_x, target_y, target_z) != 0) {
        return FALSE;
    }

    if ((atype->flags_54 & BH_CAM_STATE_TYPE_FLAG_DUAL_PRIMARY) != 0U) {
        s32 mirror_x = 0;
        s32 mirror_y = 0;
        s32 mirror_z = 0;

        WeaponsAnd_070(
            &actor->pos_x,
            (s16)(-atype->primary_muzzle_x),
            atype->primary_muzzle_y,
            atype->primary_muzzle_z,
            &mirror_x,
            &mirror_y,
            &mirror_z
        );
        if (CameraAnd_039((s32)actor_idx, mirror_x, mirror_y, mirror_z, target_x, target_y, target_z) != 0) {
            return FALSE;
        }
    }

    CameraAnd_038(WeaponsAnd_074(&actor->pos_x, weapon_slot, target_x, target_y, target_z));

    if ((atype->flags_54 & BH_CAM_STATE_TYPE_FLAG_ALT_SIDES) != 0U) {
        u32 flags = actor->flags_20;

        if ((flags & BH_CAM_STATE_ACT_FLAG_ALT_MUZZLE_SIDE) != 0U) {
            atype->primary_muzzle_x = (s16)(-atype->primary_muzzle_x);
            atype->alt_muzzle_x = (s16)(-atype->alt_muzzle_x);
        }
        actor->flags_20 = flags ^ BH_CAM_STATE_ACT_FLAG_ALT_MUZZLE_SIDE;
    }

    if ((weapon_slot == 0) && ((atype->flags_54 & BH_CAM_STATE_TYPE_FLAG_DUAL_PRIMARY) != 0U)) {
        actor->fire_cooldown = 0;
        atype->primary_muzzle_x = (s16)(-atype->primary_muzzle_x);
        CameraAnd_038(WeaponsAnd_074(&actor->pos_x, weapon_slot, target_x, target_y, target_z));
        atype->primary_muzzle_x = (s16)(-atype->primary_muzzle_x);
    }

    if ((weapon_slot == 1) && ((atype->flags_54 & BH_CAM_STATE_TYPE_FLAG_DUAL_SECONDARY) != 0U)) {
        actor->fire_cooldown = 0;
        atype->alt_muzzle_x = (s16)(-atype->alt_muzzle_x);
        CameraAnd_038(WeaponsAnd_074(&actor->pos_x, weapon_slot, target_x, target_y, target_z));
        atype->alt_muzzle_x = (s16)(-atype->alt_muzzle_x);
    }

    return TRUE;
}

void CameraAnd_041(u8 actor_idx, s32 weapon_slot, s16 yaw_offset, s16 pitch_angle) {
    const BhCamStateActorSlot *actor = CamState_GetActorSlot((s32)actor_idx);
    u16 aim_yaw = (u16)(actor->heading_yaw + yaw_offset);
    s32 target_x = (s32)((f64)actor->pos_x + (BH_CAM_STATE_RAY_FAR_D * ((f64)(f32)coss(aim_yaw) / BH_CAM_STATE_TRIG_SCALE_D)));
    s32 target_z = (s32)((f64)actor->pos_z + (BH_CAM_STATE_RAY_FAR_D * ((f64)(f32)sins(aim_yaw) / BH_CAM_STATE_TRIG_SCALE_D)));
    f32 pitch_rad = (f32)(((f64)(f32)pitch_angle * BH_CAM_STATE_PI_D) / BH_CAM_STATE_TRIG_SCALE_D);
    f32 sin_pitch = sinf(pitch_rad);
    s32 target_y = (s32)((f32)actor->pos_y + (BH_CAM_STATE_RAY_NEG_FAR_F * (cosf(pitch_rad) / sin_pitch)));

    CameraAnd_040(actor_idx, weapon_slot, target_x, target_y, target_z);
}

s32 CameraAnd_042(u8 actor_idx, s32 weapon_slot, s16 yaw_offset) {
    const BhCamStateActorSlot *actor = CamState_GetActorSlot((s32)actor_idx);
    const Vec3s *target_pos;

    if (actor->fire_cooldown != 0) {
        return FALSE;
    }

    target_pos = CamState_ResolveAimTarget(actor);
    return CamState_AimAndFireFromOrigin(
        actor_idx,
        actor,
        weapon_slot,
        yaw_offset,
        (s32)actor->pos_x,
        (s32)actor->pos_y,
        (s32)actor->pos_z,
        target_pos
    );
}

s32 CameraAnd_043(u8 actor_idx, s32 weapon_slot, s16 yaw_offset) {
    BhCamStateActorSlot *actor = CamState_GetActorSlot((s32)actor_idx);
    const Vec3s *target_pos;
    s32 muzzle_x = 0;
    s32 muzzle_y = 0;
    s32 muzzle_z = 0;

    if (actor->fire_cooldown != 0) {
        return FALSE;
    }

    target_pos = CamState_ResolveAimTarget(actor);
    WeaponsAnd_071(&actor->pos_x, weapon_slot, &muzzle_x, &muzzle_y, &muzzle_z);
    return CamState_AimAndFireFromOrigin(
        actor_idx,
        actor,
        weapon_slot,
        yaw_offset,
        muzzle_x,
        muzzle_y,
        muzzle_z,
        target_pos
    );
}

s16 CameraAnd_044(s32 step, u32 period) {
    u32 phase = (period != 0U) ? (gBhState_0017 % period) : 0U;

    if (((s32)period / 2) < (s32)phase) {
        return (s16)((s32)(phase * (u32)step) - (((s32)period * 3 * step) / 4));
    }
    return (s16)((((s32)period * step) / 4) - (s32)(phase * (u32)step));
}

void CameraAnd_045(u8 actor_idx, s32 weapon_slot, u32 sweep_period) {
    CameraAnd_042(actor_idx, weapon_slot, CameraAnd_044(BH_CAM_STATE_SWEEP_ANGLE_STEP, sweep_period));
}

s32 CameraAnd_046(u8 actor_idx, s32 weapon_slot, u32 sweep_period) {
    const BhCamStateActorSlot *actor = CamState_GetActorSlot((s32)actor_idx);
    void *player_raw = CamState_AddrToPtr(gBhState_0019);
    const Vec3s *player = player_raw;
    s16 sweep_yaw = CameraAnd_044(BH_CAM_STATE_SWEEP_ANGLE_STEP, sweep_period);
    s16 dx = (s16)(player->x - actor->pos_x);
    s16 dz = (s16)(player->z - actor->pos_z);
    f64 cos_norm = (f64)(f32)coss((u16)sweep_yaw) / BH_CAM_STATE_TRIG_SCALE_D;
    f64 sin_norm = (f64)(f32)sins((u16)sweep_yaw) / BH_CAM_STATE_TRIG_SCALE_D;
    s32 target_x = (s32)((sin_norm * (f64)dz) + ((f64)actor->pos_x + ((f64)dx * cos_norm)));
    s32 target_z = (s32)((cos_norm * (f64)dz) + ((f64)actor->pos_z - ((f64)dx * sin_norm)));

    if (CameraAnd_040(actor_idx, weapon_slot, target_x, (s32)player->y, target_z) != 0) {
        return TRUE;
    }

    return FALSE;
}

void CameraAnd_047(u8 actor_idx) {
    BhCamStateActorSlot *actor = CamState_GetActorSlot((s32)actor_idx);

    actor->flags_20 |= BH_CAM_STATE_ACT_FLAG_ALERT;
    WorldGrid_057(actor_idx);
}

void CameraAnd_048(u8 actor_idx) {
    BhCamStateActorSlot *actor = CamState_GetActorSlot((s32)actor_idx);

    if (((actor->flags_20 & BH_CAM_STATE_ACT_FLAG_ALERT) != 0U) && (CameraAnd_025(actor_idx) != 0)) {
        CameraAnd_047(actor_idx);
        return;
    }

    actor->speed_fixed = 0;
}
