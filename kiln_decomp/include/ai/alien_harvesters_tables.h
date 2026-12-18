#ifndef AI_ALIEN_HARVESTERS_TABLES_H
#define AI_ALIEN_HARVESTERS_TABLES_H

#include "common.h"

/* Actor position/speed setters, target-lock aiming raycast, grapple tether particles, and tile corner lookup. */

/* Ring buffer and particle emitter capacities. */
#define BH_TABLE_RING_CAPACITY              0x20
#define BH_TABLE_PARTICLE_COUNT             12
#define BH_TABLE_LINE_SEGMENT_COUNT         11

/* Arena actor search table bounds and target filtering constants. */
#define BH_TABLE_ACTOR_LAST_INDEX           0xFE
#define BH_TABLE_ACTOR_TYPE_MIN             2
#define BH_TABLE_ACTOR_FLAG_SKIP_A          0x00100000U
#define BH_TABLE_ACTOR_FLAG_SKIP_B          0x00400000U
#define BH_TABLE_TARGET_MAX_DIST_SQ         0x3C8000U
#define BH_TABLE_INIT_BEST_ANGLE            0x17E8
#define BH_TABLE_ANGLE_HALF_TURN            0x8000
#define BH_TABLE_ANGLE_FULL_TURN            0x10000
#define BH_TABLE_ANGLE_QUARTER_TURN         0x4000

/* Vehicle archetype flags at offset 0x4C in gArenaWork_0017. */
#define BH_TABLE_VTYPE_FLAG_YAW_AIM         0x00010000U
#define BH_TABLE_VTYPE_FLAG_PITCH_ONLY      0x00080000U
#define BH_TABLE_VTYPE_FLAG_NO_TURRET       0x00800000U
#define BH_TABLE_VTYPE_FLAG_FLIP_ANIM       0x08000000U
#define BH_TABLE_VTYPE_FLAG_LOCK_PITCH      0x20000000U

/* Global state and entity flags. */
#define BH_TABLE_ARENA_FLAG_TETHER_ACTIVE   0x0002
#define BH_TABLE_ARENA_FLAG_AIM_ACTIVE      0x00040000
#define BH_TABLE_ARENA_MASK_HIGH_BIT        0x7FFFFFFF
#define BH_TABLE_CFG_MANUAL_AIM             0x0010U
#define BH_TABLE_INPUT_INVERT_PITCH         0x0004
#define BH_TABLE_ACTOR_FLAG_GROUNDED        0x0002U

/* Era and vehicle type selectors checked during aiming. */
#define BH_TABLE_ERA_JAVA                   2
#define BH_TABLE_ERA_SIBERIA                4
#define BH_TABLE_VTYPE_PLAYER               0
#define BH_TABLE_VTYPE_HOVER                1
#define BH_TABLE_VTYPE_SPECIAL_C            0x0C
#define BH_TABLE_VTYPE_HARVESTER_NPC        0x12U
#define BH_TABLE_WEAPON_MODE_ALT            1

/* Aiming, pitch slew, raycast, and tether thresholds. */
#define BH_TABLE_STICK_YAW_SHIFT            8
#define BH_TABLE_STICK_PITCH_SHIFT          9
#define BH_TABLE_PITCH_MAX                  0x1F40
#define BH_TABLE_PITCH_MIN_DEFAULT          (-0x7D0)
#define BH_TABLE_PITCH_MIN_FULL             (-0x1F40)
#define BH_TABLE_PITCH_SLEW_STEP            0x190
#define BH_TABLE_TRIG_SCALE                 32768.0
#define BH_TABLE_RAY_RANGE                  2000.0
#define BH_TABLE_ERA4_PITCH_SCALE           2608.0
#define BH_TABLE_BOUNDS_SHIFT               8
#define BH_TABLE_AIM_WORK_TAG               0x2C
#define BH_TABLE_MAX_WEAPON_RANGE           0x1194U
#define BH_TABLE_TETHER_DIST_LIMIT          0x384
#define BH_TABLE_TETHER_DIST_SHIFT          4
#define BH_TABLE_TETHER_WARN_COOLDOWN       0x3DU
#define BH_TABLE_PROMPT_TETHER_LOST         0x0D
#define BH_TABLE_PROMPT_TETHER_LOCK         0x09
#define BH_TABLE_TETHER_DEFAULT_DIST        400.0f

/* Display list command words, vertex stride, and RGBA colors. */
#define BH_TABLE_G_VTX_TRI_W0               0x04000C2FU
#define BH_TABLE_G_TRI1_W0                  0xBF000000U
#define BH_TABLE_G_TRI1_012_W1              0x00000204U
#define BH_TABLE_G_RDPPIPESYNC_W0           0xE7000000U
#define BH_TABLE_G_VTX_12_W0                0x040030BFU
#define BH_TABLE_G_LINE3D_W0                0xB5000000U
#define BH_TABLE_PHYS_ADDR_MASK             0x1FFFFFFFU
#define BH_TABLE_BEAM_HALF_WIDTH            0x32
#define BH_TABLE_TETHER_RGBA_R              0x8EU
#define BH_TABLE_TETHER_RGBA_G              0x63U
#define BH_TABLE_TETHER_RGBA_B              0x3CU
#define BH_TABLE_TETHER_RGBA_A              0xFFU

/* Tile grid geometry and corner lookup constants. */
#define BH_TABLE_TILE_GRID_COLS_SHIFT       8
#define BH_TABLE_TILE_SHAPE_SHIFT           6
#define BH_TABLE_TILE_SHAPE_MASK            0x0FU
#define BH_TABLE_TILE_ALT_BANK_BIT          0x0400U
#define BH_TABLE_TILE_ALT_BANK_OFFSET       0x10U
#define BH_TABLE_TILE_INDEX_MASK            0xFFU
#define BH_TABLE_TILE_DEFAULT_MASK          0xFFFFU
#define BH_TABLE_TILE_FLAG_FLIP_X           0x4000
#define BH_TABLE_TILE_FLAG_FLIP_Z           0x2000
#define BH_TABLE_TILE_CELL_SPAN             0x100

/* Union for converting between guest 32-bit addresses and host pointers without casts. */
typedef union BhTablePtrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
} BhTablePtrConv;

/* 3-axis signed 16-bit integer coordinate vector (0x06 bytes). */
typedef struct BhTablePos3s {
    s16 x;
    s16 y;
    s16 z;
} BhTablePos3s;

/* 3-axis floating-point vector (0x0C bytes). */
typedef struct BhTableVec3f {
    f32 x;
    f32 y;
    f32 z;
} BhTableVec3f;

/* Active player/vehicle entity record (0x5C bytes, gBhState_0019). */
typedef struct BhTableActorPosWork {
    s16 pos_x;           /* 0x00 */
    s16 pos_y;           /* 0x02 */
    s16 pos_z;           /* 0x04 */
    s16 aim_yaw_06;      /* 0x06 */
    u8 data_08[0x02];    /* 0x08 */
    s16 pitch_0A;        /* 0x0A */
    u8 data_0C[0x06];    /* 0x0C */
    s16 speed_fixed;     /* 0x12 */
    u8 data_14[0x06];    /* 0x14 */
    u8 type_id;          /* 0x1A */
    u8 data_1B[0x05];    /* 0x1B */
    u16 flags_20;        /* 0x20 */
    u8 data_22[0x2A];    /* 0x22 */
    f32 world_x;         /* 0x4C */
    f32 world_y;         /* 0x50 */
    f32 world_z;         /* 0x54 */
    f32 world_speed;     /* 0x58 */
} BhTableActorPosWork;

/* Vehicle archetype entry in gArenaWork_0017 (0x70 bytes). */
typedef struct BhTableVehicleTypeInfo {
    u8 data_00[0x1C];          /* 0x00 */
    s32 weapon_slot_primary;   /* 0x1C */
    s16 anim_20;               /* 0x20 */
    u8 data_22[0x06];          /* 0x22 */
    s32 weapon_slot_alt;       /* 0x28 */
    s16 anim_2C;               /* 0x2C */
    u8 data_2E[0x0E];          /* 0x2E */
    s16 yaw_limit;             /* 0x3C */
    u8 data_3E[0x0E];          /* 0x3E */
    u32 flags_4C;              /* 0x4C */
    u8 data_50[0x20];          /* 0x50 */
} BhTableVehicleTypeInfo;

/* Player stats/aiming slice pointed to by gBhState_0214 (0x38 bytes). */
typedef struct BhTablePlayerStats {
    u8 data_00[0x36];    /* 0x00 */
    s16 aim_yaw;         /* 0x36 */
} BhTablePlayerStats;

/* Generic actor slot entry in gBhState_0007 (0x50 bytes). */
typedef struct BhTableActorSlot {
    s16 pos_x;           /* 0x00 */
    s16 pos_y;           /* 0x02 */
    s16 pos_z;           /* 0x04 */
    u8 data_06[0x14];    /* 0x06 */
    u8 type_id;          /* 0x1A */
    u8 data_1B[0x05];    /* 0x1B */
    u32 flags_20;        /* 0x20 */
    u8 data_24[0x2C];    /* 0x24 */
} BhTableActorSlot;

/* Vehicle slot entry in gBhState_0011 (0x5C bytes). */
typedef struct BhTableVehicleSlot {
    s16 pos_x;           /* 0x00 */
    s16 pos_y;           /* 0x02 */
    s16 pos_z;           /* 0x04 */
    u8 data_06[0x14];    /* 0x06 */
    u8 type_id;          /* 0x1A */
    u8 data_1B[0x41];    /* 0x1B */
} BhTableVehicleSlot;

/* Weapon range table entry anchored at gGameData_0348 (0x18 bytes). */
typedef struct BhTableWeaponEntry {
    u16 range_00;        /* 0x00 */
    u8 data_02[0x16];    /* 0x02 */
} BhTableWeaponEntry;

/* Weapon raycast hit result record at gArenaWork_0582 (0x0C bytes). */
typedef struct BhTableHitResult {
    s16 hit_x;           /* 0x00 */
    s16 hit_y;           /* 0x02 */
    s16 hit_z;           /* 0x04 */
    u8 data_06[0x02];    /* 0x06 */
    s32 hit_status;      /* 0x08 */
} BhTableHitResult;

/* Tether/beam particle node entry at gArenaWork_0650 (0x18 bytes). */
typedef struct BhTableParticle {
    f32 pos_x;           /* 0x00 */
    f32 pos_y;           /* 0x04 */
    f32 pos_z;           /* 0x08 */
    f32 vel_x;           /* 0x0C */
    f32 vel_y;           /* 0x10 */
    f32 vel_z;           /* 0x14 */
} BhTableParticle;

/* 16-byte N64 vertex record emitted into gBhState_0040. */
typedef struct BhTableVtx {
    s16 x;
    s16 y;
    s16 z;
    u16 flag;
    s16 s;
    s16 t;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} BhTableVtx;

/* 8-byte RSP display list command pair emitted into gBhState_0023 / gBhState_0266. */
typedef struct BhTableGfxCmd {
    u32 w0;
    u32 w1;
} BhTableGfxCmd;

/* 6-byte tile corner lookup entry in gGameData_0272. */
typedef struct BhTableTileCornerEntry {
    u8 coord_x;
    u8 coord_z;
    u8 data_02[4];
} BhTableTileCornerEntry;

/* Function-pointer adapter matching WeaponsAnd_077's 4-argument binary signature. */
typedef void (*BhTableWeaponFireFn)(s16 *actor, s32 slot, void *muzzle_pos, void *target_pos);

#endif /* AI_ALIEN_HARVESTERS_TABLES_H */
