#ifndef RENDER_CAMERA_AND_PROJECTION_STATE_H
#define RENDER_CAMERA_AND_PROJECTION_STATE_H

#include "common.h"

/* Shared actor pool, projectile aiming, and patrol-fire constants. */
#define BH_CAM_STATE_MAX_ACTORS             0xFF
#define BH_CAM_STATE_MIN_SOLID_TYPE         3
#define BH_CAM_STATE_TARGET_NONE            0x100
#define BH_CAM_STATE_BBOX_PAD               0xC8
#define BH_CAM_STATE_AIM_Y_OFFSET           0x14
#define BH_CAM_STATE_DIST_SHIFT             2
#define BH_CAM_STATE_DIST_UNPACK_MUL        4
#define BH_CAM_STATE_SWEEP_ANGLE_STEP       0x80
#define BH_CAM_STATE_TRIG_SCALE_D           32768.0
#define BH_CAM_STATE_PI_D                   3.141592654
#define BH_CAM_STATE_RAY_FAR_D              15000.0
#define BH_CAM_STATE_RAY_NEG_FAR_F          (-15000.0f)

/* Actor state flags (BhCamStateActorSlot.flags_20). */
#define BH_CAM_STATE_ACT_FLAG_USE_SLOT_TARGET 0x00000020U
#define BH_CAM_STATE_ACT_FLAG_ALERT           0x00000100U
#define BH_CAM_STATE_ACT_FLAG_ALT_MUZZLE_SIDE 0x04000000U
#define BH_CAM_STATE_ACT_FLAG_SKIP_OVERRIDE   0x08000000U

/* Actor archetype capability flags (BhCamStateActorType.flags_54). */
#define BH_CAM_STATE_TYPE_FLAG_DUAL_PRIMARY   0x00000100U
#define BH_CAM_STATE_TYPE_FLAG_ALT_SIDES      0x00000200U
#define BH_CAM_STATE_TYPE_FLAG_NO_ALLY_BLOCK  0x00400000U
#define BH_CAM_STATE_TYPE_FLAG_DUAL_SECONDARY 0x01000000U

/* Union bridging 32-bit guest virtual addresses and host pointers without casts. */
typedef union BhCamStateAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCamStateAddrConv;

/* 0x50-byte actor slot record anchored at gBhState_0007. */
typedef struct BhCamStateActorSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 heading_yaw;            /* 0x06: Facing yaw angle */
    u8 data_08[0x0A];           /* 0x08..0x11: Intermediate motion fields */
    s16 speed_fixed;            /* 0x12: Signed forward speed */
    u8 data_14[0x06];           /* 0x14..0x19: Navigation target coordinates */
    u8 type_id;                 /* 0x1A: Actor archetype index */
    u8 data_1B[0x03];           /* 0x1B..0x1D: Alignment and health bytes */
    s16 fire_cooldown;          /* 0x1E: Weapon fire cooldown timer */
    u32 flags_20;               /* 0x20: Active, alert, and muzzle-side flags */
    u8 data_24[0x14];           /* 0x24..0x37: Intermediate navigation state */
    s16 target_actor_idx;       /* 0x38: Override target actor index (0x100 = none) */
    u8 data_3A[0x16];           /* 0x3A..0x4F: Trailing actor fields */
} BhCamStateActorSlot;

/* 0x68-byte actor archetype record anchored at gArenaWork_0010. */
typedef struct BhCamStateActorType {
    u8 data_00[0x08];           /* 0x00..0x07: Leading archetype fields */
    s32 col_dist_limit;         /* 0x08: Line-of-fire blocking distance threshold */
    u8 data_0C[0x14];           /* 0x0C..0x1F: Intermediate geometry fields */
    s16 primary_muzzle_x;       /* 0x20: Primary weapon local X muzzle offset */
    s16 primary_muzzle_y;       /* 0x22: Primary weapon local Y muzzle offset */
    s16 primary_muzzle_z;       /* 0x24: Primary weapon local Z muzzle offset */
    u8 data_26[0x06];           /* 0x26..0x2B: Intermediate muzzle metadata */
    s16 alt_muzzle_x;           /* 0x2C: Secondary weapon local X muzzle offset */
    u8 data_2E[0x0E];           /* 0x2E..0x3B: Remaining secondary muzzle fields */
    s16 max_elev_angle;         /* 0x3C: Maximum pitch cone angle for aimed fire */
    u8 data_3E[0x16];           /* 0x3E..0x53: Intermediate archetype fields */
    u32 flags_54;               /* 0x54: Archetype combat and muzzle flags */
    u8 data_58[0x10];           /* 0x58..0x67: Trailing archetype fields */
} BhCamStateActorType;

/* 0x18-byte weapon definition record anchored at gGameData_0348. */
typedef struct BhCamStateWeaponDef {
    u8 data_00[0x0E];           /* 0x00..0x0D: Range, damage, radius, flags, and SFX */
    s16 homing_turn_rate;       /* 0x0E: Homing turn rate (nonzero enables tracking) */
    u8 data_10[0x08];           /* 0x10..0x17: Trailing weapon timing fields */
} BhCamStateWeaponDef;

/* Active projectile record returned by WeaponsAnd_074. */
typedef struct BhCamStateProjectile {
    u8 data_00[0x18];           /* 0x00..0x17: Position, ramp, and velocity fields */
    u32 target_addr;            /* 0x18: Guest address of homing target entity */
    u8 data_1C[0x04];           /* 0x1C..0x1F: Auxiliary projectile state */
    s32 weapon_id;              /* 0x20: Weapon definition table index */
} BhCamStateProjectile;

#endif /* RENDER_CAMERA_AND_PROJECTION_STATE_H */
