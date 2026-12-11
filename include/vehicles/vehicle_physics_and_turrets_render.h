#ifndef VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_RENDER_H
#define VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_RENDER_H

#include "common.h"

/* Submersion/hazard damage thresholds, game states, and arena flags. */
#define BH_VEH_RND_STATE_3                  3
#define BH_VEH_RND_STATE_11                 0x0B
#define BH_VEH_RND_ERA_COMET                5
#define BH_VEH_RND_ERA_GREECE               4
#define BH_VEH_RND_SUBMERGE_MAX             0xC8
#define BH_VEH_RND_SUBMERGE_ACTIVE          0xC9
#define BH_VEH_RND_COMMS_HAZARD             5
#define BH_VEH_RND_ARENA_FLAG_HAZARD        0x20000U
#define BH_VEH_RND_ARENA_FLAG_200000        0x200000
#define BH_VEH_RND_GAMEOVER_STATE_3         3
#define BH_VEH_RND_MIN_DEPTH_32             0x32
#define BH_VEH_RND_TIMER_40                 0x28U
#define BH_VEH_RND_VTYPE_FLAG_HAZARD_IMMUNE 0x10000000U

/* Hazard particle, SFX, and damage parameters used in VehiclePhysics_086/087. */
#define BH_VEH_RND_DMG_4                    4
#define BH_VEH_RND_DMG_8                    8
#define BH_VEH_RND_DMG_40                   0x28
#define BH_VEH_RND_SFX_HAZARD_FE            0xFE
#define BH_VEH_RND_SFX_PITCH_HALF           0.5f
#define BH_VEH_RND_HUD_STAR_SCALE           5
#define BH_VEH_RND_HUD_STAR_SPREAD          0x28
#define BH_VEH_RND_HUD_STAR_LIFE            5U
#define BH_VEH_RND_FOOT_SPARK_RAD           0x1E
#define BH_VEH_RND_VEH_SPARK_RAD            0xC8
#define BH_VEH_RND_VEH_SPARK_Y_OFF          0x32
#define BH_VEH_RND_SPARK_KIND_4             4
#define BH_VEH_RND_SPARK_CNT_FOOT           2
#define BH_VEH_RND_SPARK_CNT_VEH            4
#define BH_VEH_RND_SPARK_SPEED_FOOT         0x1EU
#define BH_VEH_RND_SPARK_SPEED_VEH          0x28U
#define BH_VEH_RND_SPARK_LIFE_200           0xC8U
#define BH_VEH_RND_SPARK_R                  0xFFU
#define BH_VEH_RND_SPARK_G                  0xD2U
#define BH_VEH_RND_SPARK_B                  0xAAU
#define BH_VEH_RND_IMPACT_MULT_HEAVY        40.0f
#define BH_VEH_RND_IMPACT_MULT_LIGHT        25.0f
#define BH_VEH_RND_WOBBLE_MASK              0x400

/* Building edge/portal boundary and actor collision scan constants. */
#define BH_VEH_RND_BLD_GLOBAL_ERA           0x1FU
#define BH_VEH_RND_BLD_FLAG_AXIS_X          1U
#define BH_VEH_RND_BLD_EDGE_MIN             9
#define BH_VEH_RND_BLD_EDGE_MAX             0x38
#define BH_VEH_RND_PROP_BILLBOARD_MIN       0x0E
#define BH_VEH_RND_REPEL_IMPULSE_GAIN       10.0f
#define BH_VEH_RND_ACTOR_SCAN_MAX_IDX       0xFE
#define BH_VEH_RND_BYTE_MASK                0xFF
#define BH_VEH_RND_FLAG_GROUNDED            0x0002U
#define BH_VEH_RND_FLAG_SURFACE_SNAP        0x0800U
#define BH_VEH_RND_ACTOR_ACTIVE_MASK        0x00000600U
#define BH_VEH_RND_ACTOR_DEAD_BIT           0x00100000U
#define BH_VEH_RND_ACTOR_TYPE_1A            0x1AU
#define BH_VEH_RND_ACTOR_TYPE_1B            0x1BU
#define BH_VEH_RND_ACTOR_TYPE_20            0x20U
#define BH_VEH_RND_ACTOR_TYPE_NON_SOLID_MAX 3U
#define BH_VEH_RND_ATYPE_FLAG_SOLID         0x00000008U
#define BH_VEH_RND_VEH_TYPE_CRAFT_0E        0x0EU
#define BH_VEH_RND_HIT_RET_GROUNDED         4U
#define BH_VEH_RND_HIT_RET_UNGROUNDED       6U

/* Impact calculation thresholds in VehiclePhysics_095. */
#define BH_VEH_RND_IMPACT_MASS_MIN          0x1770U
#define BH_VEH_RND_IMPACT_MASS_THRESH       0x1771U
#define BH_VEH_RND_IMPACT_SPEED_MIN_D       20.0
#define BH_VEH_RND_IMPACT_ACTOR_MASS_MAX    0x7D1U
#define BH_VEH_RND_IMPACT_DMG_DIV_D         3000.0
#define BH_VEH_RND_SHIELD_TIMER_MIN         0x33
#define BH_VEH_RND_SHIELD_IMPULSE           (-0x63C0)
#define BH_VEH_RND_CRUSH_DAMAGE             0x7FFE

/* Deferred collision response opcodes queued by VehiclePhysics_094 and processed by VehiclePhysics_095. */
typedef enum BhVehRndCollisionCmdId {
    BH_VEH_RND_CMD_REPEL_VEC3S       = 1,
    BH_VEH_RND_CMD_CLEAR_FLAGS       = 2,
    BH_VEH_RND_CMD_SET_FLAGS         = 3,
    BH_VEH_RND_CMD_SNAP_SURFACE      = 4,
    BH_VEH_RND_CMD_CLEAR_SURFACE_BIT = 5,
    BH_VEH_RND_CMD_SNAP_Y_ZERO_VEL   = 6,
    BH_VEH_RND_CMD_ACTOR_IMPACT      = 7,
    BH_VEH_RND_CMD_ACTOR_CRUSH       = 9,
    BH_VEH_RND_CMD_REPEL_DIRECT      = 10,
    BH_VEH_RND_CMD_REPEL_FIXED16     = 11,
    BH_VEH_RND_CMD_REPEL_PROP        = 12
} BhVehRndCollisionCmdId;

/* Union for converting between 32-bit guest addresses, host pointers, and status codes without plain casts. */
typedef union BhVehRndAddrConv {
    uintptr_t addr;
    void *ptr;
    s16 *s16_ptr;
} BhVehRndAddrConv;

/* Union for invoking functions whose bh_prototypes.h declaration omits their binary return type. */
typedef union BhVehRndFnBridge {
    void (*ah104_void_fn)(s16 *entity_words);
    f32 (*ah104_f32_fn)(s16 *entity_words);
    void (*wg041_void_fn)(s16 *actor_words, s16 *vehicle_words);
    s32 (*wg041_s32_fn)(s16 *actor_words, s16 *vehicle_words);
} BhVehRndFnBridge;

/* 6-byte signed 16-bit target coordinate vector passed to VehiclePhysics_090 / CMD_REPEL_DIRECT. */
typedef struct BhVehRndVec3s {
    s16 x;                  /* 0x00: Target world X */
    s16 y;                  /* 0x02: Target world Y */
    s16 z;                  /* 0x04: Target world Z */
} BhVehRndVec3s;

/* 12-byte 16.16 fixed-point target coordinate vector passed to VehiclePhysics_091. */
typedef struct BhVehRndFixedVec3 {
    s32 x;                  /* 0x00: Target world X (16.16 fixed-point) */
    s32 y;                  /* 0x04: Target world Y (16.16 fixed-point) */
    s32 z;                  /* 0x08: Target world Z (16.16 fixed-point) */
} BhVehRndFixedVec3;

/* 8-byte queued collision response entry in gArenaWork_0542. */
typedef struct BhVehRndCollisionCmd {
    u8 cmd_type;            /* 0x00: Command opcode (BhVehRndCollisionCmdId) */
    u8 data_01[3];          /* 0x01..0x03: Alignment bytes */
    u32 arg_word;           /* 0x04: Guest pointer, bitmask, prop index, or height value */
} BhVehRndCollisionCmd;

/* 0x5C-byte dynamic vehicle/player slot entry in gBhState_0011 (pointed to by gBhState_0019). */
typedef struct BhVehRndEntity {
    s16 pos_x;              /* 0x00: World X coordinate */
    s16 pos_y;              /* 0x02: World Y coordinate */
    s16 pos_z;              /* 0x04: World Z coordinate */
    s16 yaw;                /* 0x06: Facing heading angle */
    s16 roll;               /* 0x08: Roll angle */
    s16 pitch;              /* 0x0A: Pitch angle */
    s16 mode_tag_0C;        /* 0x0C: Entity mode/table selector tag */
    s16 move_yaw;           /* 0x0E: Movement heading angle */
    s16 move_pitch;         /* 0x10: Movement pitch angle */
    s16 speed_fixed;        /* 0x12: Signed integer forward speed */
    u8 data_14[6];          /* 0x14..0x19: Intermediate vehicle motion fields */
    u8 type_id;             /* 0x1A: Vehicle archetype index into gArenaWork_0017 */
    u8 slot_1B;             /* 0x1B: Reserved slot byte */
    s16 health_1C;          /* 0x1C: Current hull/health points */
    s16 slot_1E;            /* 0x1E: Auxiliary state halfword */
    u16 flags_20;           /* 0x20: Active, grounded, surface-snap, and state bitflags */
    s16 rot_vel_yaw_22;     /* 0x22: Yaw angular velocity */
    s16 ang_vel_y_24;       /* 0x24: Roll angular velocity */
    s16 ang_vel_x_26;       /* 0x26: Pitch angular velocity */
    u8 data_28[6];          /* 0x28..0x2D: Target orientation and timer fields */
    s16 slot_2E;            /* 0x2E: Submersion/clearance height offset */
    f32 vel_x;              /* 0x30: Linear world X velocity */
    f32 vel_y;              /* 0x34: Linear world Y velocity */
    f32 vel_z;              /* 0x38: Linear world Z velocity */
    u8 data_3C[0x1C];       /* 0x3C..0x57: Fuel, AI navigation, and world position fields */
    f32 forward_speed;      /* 0x58: Floating-point forward speed magnitude */
} BhVehRndEntity;

/* 0x50-byte dynamic actor slot entry anchored at gBhState_0007 (ending at gBhState_0443). */
typedef struct BhVehRndActorSlot {
    s16 pos_x;              /* 0x00: World X coordinate */
    s16 pos_y;              /* 0x02: World Y coordinate */
    s16 pos_z;              /* 0x04: World Z coordinate */
    s16 heading_yaw;        /* 0x06: Facing yaw angle */
    u8 data_08[6];          /* 0x08..0x0D: Intermediate orientation/part fields */
    s16 move_yaw;           /* 0x0E: Movement heading angle */
    u8 data_10[0x0A];       /* 0x10..0x19: Velocity and target fields */
    u8 type_id;             /* 0x1A: Actor archetype index into gArenaWork_0010 */
    u8 era_zone_1B;         /* 0x1B: Active zone/era index */
    s16 health;             /* 0x1C: Current actor hit points */
    s16 slot_1E;            /* 0x1E: Cooldown timer */
    u32 flags_20;           /* 0x20: Actor status and death bitflags */
    u8 data_24[0x2C];       /* 0x24..0x4F: Trailing actor runtime fields */
} BhVehRndActorSlot;

/* 0x70-byte vehicle archetype entry in gArenaWork_0017. */
typedef struct BhVehRndVehicleType {
    u8 data_00[0x32];       /* 0x00..0x31: Leading archetype fields */
    u16 mass_32;            /* 0x32: Vehicle mass for collision impulse */
    u8 data_34[0x18];       /* 0x34..0x4B: Dimensions, damping, and speed limits */
    u32 flags_4C;           /* 0x4C: Archetype capability flags (gArenaWork_0835) */
    u8 data_50[5];          /* 0x50..0x54: Intermediate archetype bytes */
    u8 mode_table_idx_55;   /* 0x55: Index into 0x0A-byte gGameData_0270 table (gArenaWork_0836) */
    u8 data_56[0x1A];       /* 0x56..0x6F: Trailing archetype fields */
} BhVehRndVehicleType;

/* 0x68-byte actor archetype entry in gArenaWork_0010. */
typedef struct BhVehRndActorType {
    u8 data_00[0x32];       /* 0x00..0x31: Leading archetype fields */
    u16 speed_scale_32;     /* 0x32: Collision resistance / speed threshold */
    u8 data_34[0x20];       /* 0x34..0x53: Intermediate archetype fields */
    u32 flags_54;           /* 0x54: Archetype capability/solid bitflags */
    u8 data_58[0x10];       /* 0x58..0x67: Trailing archetype fields */
} BhVehRndActorType;

/* 0x0A-byte vehicle handling mode entry in gGameData_0270 (0x02 offset aliases gGameData_0271). */
typedef struct BhVehRndModeEntry {
    s16 slot_00;                /* 0x00: Leading mode halfword */
    s16 pitch_speed_thresh_02;  /* 0x02: Speed/impact threshold (gGameData_0271) */
    u8 data_04[6];              /* 0x04..0x09: Trailing mode bytes */
} BhVehRndModeEntry;

/* 0x18-byte building slot entry in gBhState_0015. */
typedef struct BhVehRndBuildingSlot {
    s16 pos_x;              /* 0x00: Building world X */
    s16 pos_y;              /* 0x02: Building floor/threshold Y */
    s16 pos_z;              /* 0x04: Building world Z */
    u8 era_06;              /* 0x06: Era/zone match ID (0x1F = global) */
    u8 slot_07;             /* 0x07: Reserved byte */
    u32 flags_08;           /* 0x08: Building orientation and collision flags */
    u8 data_0C[0x0C];       /* 0x0C..0x17: Trailing building fields */
} BhVehRndBuildingSlot;

/* 0x10-byte F3DEX billboard prop corner vertex inside BhVehRndPropSlot. */
typedef struct BhVehRndPropVtx {
    s16 x;                  /* 0x00: World X */
    s16 y;                  /* 0x02: World Y */
    s16 z;                  /* 0x04: World Z */
    u8 data_06[0x0A];       /* 0x06..0x0F: Flags, UVs, and RGBA shade */
} BhVehRndPropVtx;

/* 0x50-byte prop pool slot in gArenaWork_0851. */
typedef struct BhVehRndPropSlot {
    s8 type_id;             /* 0x00: Prop type ID (>= 0x0E = billboard) */
    s8 cell_idx;            /* 0x01: Sub-cell index */
    s8 sector_slot;         /* 0x02: Active sector slot */
    s8 sub_idx;             /* 0x03: Sub-prop nibble index */
    s16 pos_x;              /* 0x04: World X coordinate */
    s16 pos_z;              /* 0x06: World Z coordinate */
    u32 gfx_addr;           /* 0x08: Display list or texture address */
    u32 slot_0C;            /* 0x0C: Unused header word */
    BhVehRndPropVtx vtx[4]; /* 0x10..0x4F: Matrix or 4-vertex billboard quad */
} BhVehRndPropSlot;

#endif /* VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_RENDER_H */
