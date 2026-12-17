#ifndef RENDER_CAMERA_AND_PROJECTION_HELPERS_H
#define RENDER_CAMERA_AND_PROJECTION_HELPERS_H

#include "common.h"

/* Spatial proximity, visibility, and actor flag bitmask constants. */
#define BH_CAMERA_HALF_SHIFT_BITS        1
#define BH_CAMERA_DIST_UNPACK_MUL        2
#define BH_CAMERA_ACTOR_INDEX_MASK       0xFFU
#define BH_CAMERA_UNDERNEATH_RANGE       0x200
#define BH_CAMERA_VIS_FRAME_PERIOD       5U
#define BH_CAMERA_LOS_COLLIDE_MASK       6
#define BH_CAMERA_ACTOR_EYE_OFFSET_Y     0x64
#define BH_CAMERA_PLAYER_EYE_OFFSET_Y    0x32
#define BH_CAMERA_MELEE_COOLDOWN_TICKS   0x1C

/* Actor state bitflags tested and updated in BhCameraActorSlot.flags. */
#define BH_CAMERA_ACTOR_FLAG_NO_EYE_LIFT 0x000000C0U
#define BH_CAMERA_ACTOR_FLAG_ALERT       0x08000100U
#define BH_CAMERA_ACTOR_FLAG_HOSTILE     0x80000000U

/* Union for converting 32-bit guest virtual addresses into host pointers without casts. */
typedef union BhCameraAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCameraAddrConv;

/* 0x50-byte actor slot entry anchored at gBhState_0007. */
typedef struct BhCameraActorSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 yaw;                    /* 0x06: Facing yaw angle */
    u8 data_08[0x0C];           /* 0x08..0x13: Intermediate actor fields */
    s16 target_x;               /* 0x14: Home/target world X coordinate */
    u16 data_16;                /* 0x16: Intermediate halfword field */
    s16 target_z;               /* 0x18: Home/target world Z coordinate */
    u8 type_id;                 /* 0x1A: Actor archetype index */
    u8 data_1B;                 /* 0x1B: Intermediate byte field */
    s16 health;                 /* 0x1C: Current actor hit points */
    s16 attack_cooldown;        /* 0x1E: Melee attack cooldown timer */
    u32 flags;                  /* 0x20: Actor state bitmask */
    u8 data_24;                 /* 0x24: Intermediate byte field */
    u8 parent_idx;              /* 0x25: Linked parent actor index */
    u8 data_26[0x28];           /* 0x26..0x4D: Trailing actor fields */
    u8 los_clear;               /* 0x4E: Line-of-sight flag (1 unobstructed, 0 blocked) */
    u8 data_4F;                 /* 0x4F: Trailing byte field */
} BhCameraActorSlot;

/* Leading position and yaw slice of the active player/vehicle entity pointed to by gBhState_0019. */
typedef struct BhCameraPlayerEntity {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 yaw;                    /* 0x06: Facing yaw angle */
} BhCameraPlayerEntity;

/* 0x10-byte articulated part entry anchored at gArenaWork_0002. */
typedef struct BhCameraPartNode {
    s16 pos_x;                  /* 0x00: Local X offset */
    s16 pos_y;                  /* 0x02: Local Y offset */
    s16 pos_z;                  /* 0x04: Local Z offset */
    u16 rot_z;                  /* 0x06: Local yaw/Z rotation offset */
    u8 data_08[0x08];           /* 0x08..0x0F: Trailing part fields */
} BhCameraPartNode;

/* 0x68-byte actor archetype weapon-index slice anchored at gArenaWork_0813. */
typedef struct BhCameraActorWeaponSlot {
    s32 weapon_id;              /* 0x00: Weapon table index for melee hit dispatch */
    u8 data_04[0x64];           /* 0x04..0x67: Remaining archetype bytes to next entry */
} BhCameraActorWeaponSlot;

/* 0x18-byte weapon table damage slice anchored at gGameData_0349. */
typedef struct BhCameraWeaponDamageSlot {
    s16 damage;                 /* 0x00: Damage/impact parameter passed to WeaponsAnd_046 */
    u8 data_02[0x16];           /* 0x02..0x17: Remaining weapon bytes to next entry */
} BhCameraWeaponDamageSlot;

#endif /* RENDER_CAMERA_AND_PROJECTION_HELPERS_H */
