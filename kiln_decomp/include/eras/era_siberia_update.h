#ifndef ERAS_ERA_SIBERIA_UPDATE_H
#define ERAS_ERA_SIBERIA_UPDATE_H

#include "common.h"

/* Actor state bitmasks in BhSiberiaActor.flags. */
#define BH_SIBERIA_FLAG_CHARGING          0x00000010U /* Close-range charge/burst active flag */
#define BH_SIBERIA_FLAG_MOVE_40           0x00000040U /* Close-range movement mode flag */
#define BH_SIBERIA_FLAG_CHASE_100         0x00000100U /* Long-range chase mode flag */
#define BH_SIBERIA_FLAG_ACTIVE_MASK       0x00000600U /* Active state mask checked in explosion/speed tasks */
#define BH_SIBERIA_FLAG_HOLD_800          0x00000800U /* Mid-range hold/strafe flag */
#define BH_SIBERIA_FLAG_ATTACK_1000       0x00001000U /* Primary attack sequence active flag */
#define BH_SIBERIA_FLAG_SWEEP_2000        0x00002000U /* Secondary sweep/dive attack flag */
#define BH_SIBERIA_FLAG_DIVE_4000         0x00004000U /* Diving attack phase flag */
#define BH_SIBERIA_FLAG_BIT_8000          0x00008000U /* Auxiliary attack/scene trigger flag */
#define BH_SIBERIA_FLAG_BIT_10000         0x00010000U /* Alternating phase toggle bit */
#define BH_SIBERIA_FLAG_BIT_40000         0x00040000U /* Mid-range engagement bit */
#define BH_SIBERIA_FLAG_DEAD              0x00100000U /* Entity destroyed / dying sequence bit */
#define BH_SIBERIA_FLAG_BIT_4000000       0x04000000U /* Part branch selector bit */
#define BH_SIBERIA_FLAG_TARGET_PLAYER     0x08000000U /* Tracks player position instead of home */

/* Auxiliary animation flag byte at BhSiberiaActor.anim_flags. */
#define BH_SIBERIA_ANIM_FLAG_BIT_0        0x01U

/* Range, angle, timing, and physics constants for Siberia actor updates. */
#define BH_SIBERIA_ACTOR_NONE             0xFF
#define BH_SIBERIA_PARENT_TYPE_26         0x1A
#define BH_SIBERIA_FX_HANDLE_NONE         (-3)
#define BH_SIBERIA_FIXED16_SCALE          32768.0
#define BH_SIBERIA_HOVER_BOB_FREQ         0x5DCU
#define BH_SIBERIA_HOVER_BOB_AMP          20.0
#define BH_SIBERIA_ANGLE_180_DEG          0x8000
#define BH_SIBERIA_SPIN_OFFSET            0x3A98
#define BH_SIBERIA_SPIN_STEP              0x96
#define BH_SIBERIA_WATER_Y_OFFSET         0x28
#define BH_SIBERIA_DETECT_RANGE           0x7D0
#define BH_SIBERIA_FIRE_RANGE_MAX         0xBB8
#define BH_SIBERIA_RANGE_FAR_MIN          0x321
#define BH_SIBERIA_RANGE_MID_MIN          0x191
#define BH_SIBERIA_RANGE_ATTACK_MAX       0x3E8
#define BH_SIBERIA_SIGHT_RANGE_400        0x400U
#define BH_SIBERIA_SIGHT_RANGE_800        0x800U
#define BH_SIBERIA_SIGHT_RANGE_1000       0x1000U
#define BH_SIBERIA_DIST_SQ_198K           0x31705
#define BH_SIBERIA_DIST_SQ_360K           0x57E40
#define BH_SIBERIA_DIST_SQ_360K_INC       0x57E41
#define BH_SIBERIA_DIST_SQ_540K           540000.0
#define BH_SIBERIA_DIST_SQ_720K           0xAFC80
#define BH_SIBERIA_DIST_SQ_1210K          0x127691
#define BH_SIBERIA_DIST_SQ_1250K          0x1312D0
#define BH_SIBERIA_SCENE_SCALE_BITS       0x3D4CCCCD
#define BH_SIBERIA_BLAST_KIND_6           6U
#define BH_SIBERIA_BLAST_KIND_0           0U
#define BH_SIBERIA_SFX_EXPLODE_10         0x10
#define BH_SIBERIA_SFX_SWEEP_192          0x192
#define BH_SIBERIA_SFX_DYING_193          0x193
#define BH_SIBERIA_SFX_ATTACK_25B         0x25B
#define BH_SIBERIA_SFX_IDLE_26A           0x26A

/* WorldGrid_075 sequence result codes for Siberia_Task_048. */
typedef enum BhSiberiaStep048Result {
    BH_SIBERIA_STEP048_PLAY_SFX = 1,
    BH_SIBERIA_STEP048_FIRE_A   = 4,
    BH_SIBERIA_STEP048_FIRE_B   = 7,
    BH_SIBERIA_STEP048_FIRE_C   = 10,
    BH_SIBERIA_STEP048_FINISH   = 13
} BhSiberiaStep048Result;

/* WorldGrid_075 sequence result code for Siberia_Task_054. */
typedef enum BhSiberiaStep054Result {
    BH_SIBERIA_STEP054_RESET_SUBSTATE = 5
} BhSiberiaStep054Result;

/* WorldGrid_075 sequence result code for Siberia_Task_059. */
typedef enum BhSiberiaStep059Result {
    BH_SIBERIA_STEP059_COMPLETE = 2
} BhSiberiaStep059Result;

/* Typed adapter for CameraAnd_045 when callers test its return status in $v0. */
typedef s32 (*BhSiberiaAttackStartFn)(u8 actor_idx, s32 mode, u32 flags);

/* Union for converting a 32-bit guest address to a pointer without pointer casts. */
typedef union BhSiberiaAddrConv {
    uintptr_t addr;
    void *ptr;
} BhSiberiaAddrConv;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct EraSiberiaUpdateBhSiberiaActor {
    s16 pos_x;                   /* 0x00: World X coordinate */
    s16 pos_y;                   /* 0x02: World Y coordinate */
    s16 pos_z;                   /* 0x04: World Z coordinate */
    u16 yaw;                     /* 0x06: Facing yaw angle */
    s16 rot_x;                   /* 0x08: Roll/pitch rotation angle */
    s16 rot_y;                   /* 0x0A: Secondary rotation angle */
    s16 root_part_idx;           /* 0x0C: Root index into gArenaWork_0002 part table */
    s16 base_yaw;                /* 0x0E: Heading yaw passed to WorldGrid_060 */
    s16 slot_10;                 /* 0x10: Unidentified halfword field */
    s16 speed;                   /* 0x12: Current movement speed */
    s16 home_x;                  /* 0x14: Home/anchor world X coordinate */
    s16 slot_16;                 /* 0x16: Unidentified halfword field */
    s16 home_z;                  /* 0x18: Home/anchor world Z coordinate */
    u8 type_id;                  /* 0x1A: Index into gArenaWork_0010 archetype table */
    u8 slot_1b;                  /* 0x1B: Unidentified byte field */
    s16 health;                  /* 0x1C: Current actor hit points */
    s16 timer;                   /* 0x1E: General frame countdown timer */
    u32 flags;                   /* 0x20: Actor state bitmask */
    u8 child_count;              /* 0x24: Attached child part counter */
    u8 parent_idx;               /* 0x25: Linked parent actor index in gBhState_0007 */
    u8 charge_timer;             /* 0x26: Close-range charge cooldown counter */
    u8 slot_27[5];               /* 0x27..0x2B: Unidentified byte fields */
    s16 phase_timer;             /* 0x2C: Phase/sequence countdown timer */
    u8 slot_2e[6];               /* 0x2E..0x33: Unidentified byte fields */
    s16 sway_timer;              /* 0x34: Sway/mode duration counter */
    u8 phase_substate;           /* 0x36: Substate byte cleared on step trigger */
    u8 slot_37;                  /* 0x37: Unidentified byte field */
    s16 fx_handle;               /* 0x38: HUD/effect handle returned by HudAnd_001 */
    u8 slot_3a[2];               /* 0x3A..0x3B: Unidentified byte fields */
    s8 dive_timer;               /* 0x3C: Dive attack countdown timer */
    u8 slot_3d[10];              /* 0x3D..0x46: Unidentified byte fields */
    u8 anim_flags;               /* 0x47: Animation/grid walk flag byte */
    u8 slot_48[3];               /* 0x48..0x4A: Unidentified byte fields */
    u8 attack_mode;              /* 0x4B: Current attack/speed submode selector */
    u8 slot_4c[2];               /* 0x4C..0x4D: Unidentified byte fields */
    s8 engaged;                  /* 0x4E: Target engagement flag */
    u8 slot_4f;                  /* 0x4F: Trailing unidentified byte */
} EraSiberiaUpdateBhSiberiaActor;

/* 0x10-byte articulated part entry in gArenaWork_0002. */
typedef struct EraSiberiaUpdateBhSiberiaPartNode {
    s16 pos_x;                   /* 0x00: Local X offset */
    s16 pos_y;                   /* 0x02: Local Y offset */
    s16 pos_z;                   /* 0x04: Local Z offset */
    s16 rot_z;                   /* 0x06: Local Z rotation angle */
    s16 rot_x;                   /* 0x08: Local X rotation angle */
    u16 rot_y;                   /* 0x0A: Local Y rotation angle */
    s8 child_idx;                /* 0x0C: Child part index */
    s8 sibling_idx;              /* 0x0D: Sibling part index */
    u16 slot_0e;                 /* 0x0E: Trailing halfword */
} EraSiberiaUpdateBhSiberiaPartNode;

/* 0x68-byte actor archetype entry in gArenaWork_0010. */
typedef struct EraSiberiaUpdateBhSiberiaActorTypeInfo {
    u8 slot_00[0x0C];            /* 0x00..0x0B: Leading archetype fields */
    s16 explosion_scale;         /* 0x0C: Explosion radius scale (gArenaWork_0011) */
    u8 slot_0e[0x2A];            /* 0x0E..0x37: Intermediate archetype fields */
    s16 hud_height_38;           /* 0x38: HUD effect vertical offset */
    u16 max_health;              /* 0x3A: Maximum health (gArenaWork_0012) */
    u8 slot_3c[2];               /* 0x3C..0x3D: Intermediate archetype fields */
    s16 speed_step;              /* 0x3E: Speed acceleration step (gArenaWork_0013) */
    s16 target_speed;            /* 0x40: Target forward speed */
    u8 slot_42[0x16];            /* 0x42..0x57: Intermediate archetype fields */
    s16 hover_height;            /* 0x58: Base hover height offset (gArenaWork_0015) */
    u8 slot_5a[0x0E];            /* 0x5A..0x67: Trailing archetype fields */
} EraSiberiaUpdateBhSiberiaActorTypeInfo;

/* Runtime view of the active player/vehicle entity pointed to by gBhState_0019. */
typedef struct EraSiberiaUpdateBhSiberiaPlayer {
    s16 pos_x;                   /* 0x00: World X coordinate */
    s16 pos_y;                   /* 0x02: World Y coordinate */
    s16 pos_z;                   /* 0x04: World Z coordinate */
    u8 slot_06[0x14];            /* 0x06..0x19: Intermediate player fields */
    u8 type_id;                  /* 0x1A: Vehicle/player form identifier */
} EraSiberiaUpdateBhSiberiaPlayer;

#endif /* ERAS_ERA_SIBERIA_UPDATE_H */
