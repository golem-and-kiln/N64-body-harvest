#ifndef VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_TABLES_H
#define VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_TABLES_H

#include "common.h"

/* Era IDs and global vehicle/game loop modes. */
#define BH_VEH_TAB_ERA_AMERICA               1
#define BH_VEH_TAB_ERA_JAVA                  2
#define BH_VEH_TAB_ERA_SIBERIA               3
#define BH_VEH_TAB_ERA_COMET                 4
#define BH_VEH_TAB_ERA_5                     5

#define BH_VEH_TAB_GAME_STATE_3              3
#define BH_VEH_TAB_GAME_STATE_ACTIVE         2
#define BH_VEH_TAB_GAME_STATE_PAUSED_ALT     11

#define BH_VEH_TAB_STATE_6                   6
#define BH_VEH_TAB_COMET_SUBTYPE_KEY         0x012E

/* Vehicle archetype IDs and special building/entity tags. */
#define BH_VEH_TAB_TYPE_ON_FOOT              0U
#define BH_VEH_TAB_TYPE_1                    1U
#define BH_VEH_TAB_TYPE_3                    3U
#define BH_VEH_TAB_TYPE_5                    5U
#define BH_VEH_TAB_TYPE_8                    8U
#define BH_VEH_TAB_TYPE_C                    0x0CU
#define BH_VEH_TAB_TYPE_D                    0x0DU
#define BH_VEH_TAB_TYPE_E                    0x0EU
#define BH_VEH_TAB_TYPE_F                    0x0FU
#define BH_VEH_TAB_TYPE_11                   0x11U
#define BH_VEH_TAB_TYPE_12                   0x12U
#define BH_VEH_TAB_TYPE_13                   0x13U

#define BH_VEH_TAB_BLD_BRIDGE_SPAN           0x1FU
#define BH_VEH_TAB_BLD_INVALID               (-1)
#define BH_VEH_TAB_WEAPON_NONE               0x41

/* Vehicle slot status flags (flags_20) and archetype capability flags (flags_4C). */
#define BH_VEH_TAB_FLAG_ACTIVE_MOTION        0x0001U
#define BH_VEH_TAB_FLAG_AIRBORNE             0x0002U
#define BH_VEH_TAB_FLAG_IN_WORLD             0x0040U
#define BH_VEH_TAB_FLAG_AI_CONTROL           0x0400U
#define BH_VEH_TAB_FLAG_ACTIVE               0x8000U
#define BH_VEH_TAB_FLAG_SPAWN_INIT           0x8040U
#define BH_VEH_TAB_FLAG_TURRET_INIT          0x8041U

#define BH_VEH_TAB_VTYPE_FLAG_BUOYANT        0x00000100U
#define BH_VEH_TAB_VTYPE_FLAG_NO_WATER_DMG   0x00020000U
#define BH_VEH_TAB_VTYPE_FLAG_TANK_STEER     0x00400000U
#define BH_VEH_TAB_VTYPE_FLAG_LAND_HULL      0x10000000U
#define BH_VEH_TAB_VTYPE_FLAG_AIRCRAFT       0x20000000U

/* Global arena bitflags (gArenaWork_0031), input bits, and mission flags. */
#define BH_VEH_TAB_ARENA_FLAG_CAMERA_LINK    0x00000002
#define BH_VEH_TAB_ARENA_FLAG_TARGET_GUIDE   0x00000400
#define BH_VEH_TAB_ARENA_FLAG_SUBMERGED      0x00001000
#define BH_VEH_TAB_ARENA_FLAG_HUD_REFRESH    0x00002000
#define BH_VEH_TAB_ARENA_FLAG_WATER_BURN     0x00020000
#define BH_VEH_TAB_ARENA_FLAG_CLEAR_MOUNT    0x00100000
#define BH_VEH_TAB_ARENA_FLAG_LOCK_ON_FOOT   0x00200000
#define BH_VEH_TAB_ARENA_FLAG_WAVE_SPAWNED   0x00400000
#define BH_VEH_TAB_ARENA_FLAG_TURRET_READY   0x10000000
#define BH_VEH_TAB_ARENA_FLAG_DUAL_CRAFT     0x20000000
#define BH_VEH_TAB_ARENA_FLAG_TOP_BIT        0x80000000U

#define BH_VEH_TAB_FLAG_467_WATER_ALLOW      4
#define BH_VEH_TAB_BTN_A                     0x8000U
#define BH_VEH_TAB_BTN_B                     0x4000U

/* Collision response categories returned by VehiclePhysics_101. */
typedef enum BhVehTabHitKind {
    BH_VEH_TAB_HIT_NONE            = 0,
    BH_VEH_TAB_HIT_BOUNCE_REVERSE  = 2,
    BH_VEH_TAB_HIT_SLIDE           = 3,
    BH_VEH_TAB_HIT_4               = 4,
    BH_VEH_TAB_HIT_5               = 5,
    BH_VEH_TAB_HIT_6               = 6,
    BH_VEH_TAB_HIT_8               = 8,
    BH_VEH_TAB_HIT_9               = 9,
    BH_VEH_TAB_HIT_IGNORE          = 10
} BhVehTabHitKind;

/* Sub-mode dispatch IDs stored in gArenaWork_0565. */
typedef enum BhVehTabSubMode {
    BH_VEH_TAB_SUBMODE_0 = 0,
    BH_VEH_TAB_SUBMODE_2 = 2,
    BH_VEH_TAB_SUBMODE_4 = 4
} BhVehTabSubMode;

/* Fixed-point trig, damping, spatial, and timer constants. */
#define BH_VEH_TAB_TRIG_SCALE                32768.0
#define BH_VEH_TAB_PI                        3.141592654
#define BH_VEH_TAB_ANGLE_90                  0x4000
#define BH_VEH_TAB_ANGLE_180                 0x8000
#define BH_VEH_TAB_LOW16_MASK                0xFFFF
#define BH_VEH_TAB_BYTE_MASK                 0xFF
#define BH_VEH_TAB_TILE_SHIFT                8
#define BH_VEH_TAB_TILE_SNAP_MASK            0xFF00

#define BH_VEH_TAB_HIGH_SPEED_THRESH         8.0f
#define BH_VEH_TAB_BOUNCE_GAIN               121.0f
#define BH_VEH_TAB_SPEED_DAMP_73             0.73
#define BH_VEH_TAB_BOUNCE_DAMP_9375          0.9375
#define BH_VEH_TAB_SLIDE_DAMP_90             0.9
#define BH_VEH_TAB_YAW_RATE_DAMP_95          0.95
#define BH_VEH_TAB_TILT_DAMP_69              0.69
#define BH_VEH_TAB_BOUNCE_RESTITUTION        0.6

#define BH_VEH_TAB_WARP_OUT_SPEED_FAST       40.0f
#define BH_VEH_TAB_WARP_OUT_SPEED_NORM       8.0f
#define BH_VEH_TAB_WARP_DROP_PITCH           (-0.05f)
#define BH_VEH_TAB_MILLI_TO_SEC_SCALE        1000.0

#define BH_VEH_TAB_SUBMERGE_WARN_DEPTH       0x24
#define BH_VEH_TAB_SUBMERGE_DAMAGE_DEPTH     0x28
#define BH_VEH_TAB_SUBMERGE_WARN_TICK        0x1E
#define BH_VEH_TAB_SUBMERGE_SPLASH_STEP      0x0A
#define BH_VEH_TAB_WATER_BURN_MARGIN         0xC8
#define BH_VEH_TAB_ACTIVE_CULL_DIST          0x1200
#define BH_VEH_TAB_LAND_IMPULSE_LIMIT        (-4)
#define BH_VEH_TAB_ANG_VEL_LIMIT             0x190
#define BH_VEH_TAB_TANK_STEER_STEP           0x0415
#define BH_VEH_TAB_TANK_STEER_CLAMP          0x2619
#define BH_VEH_TAB_ROTOR_STEP_DEC            0x29
#define BH_VEH_TAB_BOUNCE_GRAVITY            0xA3
#define BH_VEH_TAB_BOUNCE_HEIGHT_MAX         0x1770
#define BH_VEH_TAB_SPIN_DECEL_STEP           0xFA
#define BH_VEH_TAB_STATIC_MAX_COUNT          0x15
#define BH_VEH_TAB_TRAIL_RING_LEN            50
#define BH_VEH_TAB_SLOT_POOL_COUNT           128
#define BH_VEH_TAB_BLD_REF_COUNT             32
#define BH_VEH_TAB_PROBE_CORNERS             4
#define BH_VEH_TAB_SQUAD_COUNT               6

/* Formation placement constants in VehiclePhysics_115 and VehiclePhysics_116. */
#define BH_VEH_TAB_SPAWN_SEED                0xFEEDABEDU
#define BH_VEH_TAB_SPAWN_X_MOD               12
#define BH_VEH_TAB_SPAWN_X_BASE              0x4B
#define BH_VEH_TAB_SPAWN_Z_MOD               10
#define BH_VEH_TAB_SPAWN_Z_BASE              (-0x66)
#define BH_VEH_TAB_SPAWN_Y_OFFSET            0x190
#define BH_VEH_TAB_SPAWN_EXCL_MIN_X          0x4E00
#define BH_VEH_TAB_SPAWN_EXCL_MAX_X          0x5501
#define BH_VEH_TAB_SPAWN_EXCL_MIN_Z          (-0x6400)
#define BH_VEH_TAB_SPAWN_EXCL_MAX_Z          0x5E01
#define BH_VEH_TAB_FORMATION_X_OFF           0xC3
#define BH_VEH_TAB_FORMATION_Z_OFF           0x37
#define BH_VEH_TAB_FORMATION_LEAD_DIST       452.0f
#define BH_VEH_TAB_FORMATION_STEP_DIST       0x165
#define BH_VEH_TAB_TURRET_OSC_AMP            (-0x0A9F)
#define BH_VEH_TAB_TURRET_OSC_SHIFT          11

/* Union for converting 32-bit guest virtual addresses to host pointers without casts. */
typedef union BhVehTabAddrConv {
    uintptr_t addr;
    void *ptr;
    void (*void_fn)(void);
} BhVehTabAddrConv;

/* Union for reinterpreting 32-bit float bit patterns stored in u32 globals. */
typedef union BhVehTabBitsF32 {
    u32 bits;
    f32 fval;
} BhVehTabBitsF32;

/* Union for invoking callees whose bh_prototypes.h declarations differ from the binary ABI. */
typedef union BhVehTabFnBridge {
    s16 *(*collision_s16p_fn)(s16 *veh_words, s32 mode);
    s32 (*collision_s32_fn)(s16 *veh_words, s32 mode);
    void (*bitmask_void_fn)(void);
    s32 (*bitmask_s32_fn)(s32 high_word, s32 bit_index);
    void (*unmount_void_fn)(void);
    void (*unmount_args_fn)(void *player_state, s32 mode);
} BhVehTabFnBridge;

/* 6-byte signed 16-bit 3D vector used for target positions and trail ring entries. */
typedef struct BhVehTabVec3s {
    s16 x;
    s16 y;
    s16 z;
} BhVehTabVec3s;

/* 0x5C-byte dynamic vehicle/actor slot in gBhState_0011 and gBhState_0460. */
typedef struct BhVehTabVehicleSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 yaw;                    /* 0x06: Facing yaw angle */
    s16 roll_08;                /* 0x08: Roll angle */
    s16 pitch_0A;               /* 0x0A: Pitch angle */
    s16 mode_tag_0C;            /* 0x0C: Mode/tag halfword */
    s16 move_yaw_0E;            /* 0x0E: Movement heading angle */
    u16 move_pitch_10;          /* 0x10: Movement pitch angle */
    s16 speed_fixed;            /* 0x12: Signed integer speed */
    u8 data_14[6];              /* 0x14..0x19: Intermediate motion bytes */
    u8 type_id;                 /* 0x1A: Vehicle archetype index into gArenaWork_0017 */
    u8 slot_1B;                 /* 0x1B: Reserved slot byte */
    s16 health_1C;              /* 0x1C: Current hull/health value */
    s16 cooldown_1E;            /* 0x1E: Weapon/action cooldown counter */
    u16 flags_20;               /* 0x20: Active, airborne, and control bitflags */
    s16 yaw_rate_22;            /* 0x22: Angular yaw velocity */
    s16 pitch_vel_24;           /* 0x24: Angular pitch velocity */
    s16 roll_vel_26;            /* 0x26: Angular roll velocity */
    u8 data_28[8];              /* 0x28..0x2F: Intermediate angular/timer fields */
    f32 vel_x;                  /* 0x30: Linear X velocity */
    f32 vel_y;                  /* 0x34: Linear Y velocity */
    f32 vel_z;                  /* 0x38: Linear Z velocity */
    s16 fuel_3C;                /* 0x3C: Remaining fuel / engine run state */
    u8 data_3E[8];              /* 0x3E..0x45: Intermediate state fields */
    u8 nav_flags_46;            /* 0x46: AI navigation flags */
    u8 data_47[5];              /* 0x47..0x4B: Intermediate tile/alignment bytes */
    f32 world_x;                /* 0x4C: Floating-point world X position */
    f32 world_y;                /* 0x50: Floating-point world Y position */
    f32 world_z;                /* 0x54: Floating-point world Z position */
    f32 forward_speed;          /* 0x58: Floating-point forward speed magnitude */
} BhVehTabVehicleSlot;

/* 0x70-byte vehicle archetype entry in gArenaWork_0017. */
typedef struct BhVehTabVehicleType {
    u8 data_00[0x0C];           /* 0x00..0x0B: Leading archetype bytes */
    u16 spread_0C;              /* 0x0C: Effect scatter radius (gArenaWork_0018) */
    u8 data_0E[0x0E];           /* 0x0E..0x1B: Intermediate archetype fields */
    s32 weapon_primary_1C;      /* 0x1C: Primary weapon table index */
    u8 data_20[0x16];           /* 0x20..0x35: Intermediate archetype fields */
    s16 dim_36;                 /* 0x36: Longitudinal half-span (gArenaWork_0831) */
    s16 height_38;              /* 0x38: Vertical height span checked against water */
    u8 data_3A[0x12];           /* 0x3A..0x4B: Intermediate archetype fields */
    u32 flags_4C;               /* 0x4C: Archetype capability bitflags (gArenaWork_0835) */
    u8 data_50[0x05];           /* 0x50..0x54: Intermediate archetype bytes */
    u8 mode_table_idx_55;       /* 0x55: Auxiliary mode table index */
    u8 data_56[0x1A];           /* 0x56..0x6F: Trailing archetype bytes */
} BhVehTabVehicleType;

/* 0x18-byte weapon audio trigger entry anchored at gGameData_0352 (+0x06 in weapon entry). */
typedef struct BhVehTabWeaponAudioEntry {
    s16 sfx_id_00;              /* 0x00: Sound effect ID passed to Audio_Routine_063 (gGameData_0352) */
    u8 data_02[7];              /* 0x02..0x08: Intermediate weapon audio bytes */
    u8 trigger_tick_09;         /* 0x09: Cooldown tick at which SFX triggers (gGameData_0354) */
    u8 data_0A[0x0E];           /* 0x0A..0x17: Trailing weapon audio bytes */
} BhVehTabWeaponAudioEntry;

/* Player state slice pointed to by gBhState_0214. */
typedef struct BhVehTabPlayerState {
    u8 data_00[0x38];           /* 0x00..0x37: Leading player state fields */
    u32 vehicle_ptr;            /* 0x38: 32-bit guest pointer to active BhVehTabVehicleSlot */
} BhVehTabPlayerState;

/* 0x10-byte corner ground-height probe table entry in gArenaWork_0654. */
typedef struct BhVehTabCornerHeights {
    s32 heights[4];             /* 0x00..0x0F: Ground height sampled at each of 4 corners */
} BhVehTabCornerHeights;

/* 0x18-byte building slot entry in gBhState_0015. */
typedef struct BhVehTabBuildingSlot {
    s16 pos_x;                  /* 0x00: Building X coordinate */
    s16 pos_y;                  /* 0x02: Building Y elevation */
    s16 pos_z;                  /* 0x04: Building Z coordinate */
    u8 type_id;                 /* 0x06: Building archetype index (0x1F = bridge span) */
    u8 count_07;                /* 0x07: Auxiliary building counter */
    u32 flags_08;               /* 0x08: Building orientation and state flags */
    u8 slot_0C;                 /* 0x0C: Auxiliary byte */
    s8 span_steps_0D;           /* 0x0D: Bridge span step count */
    u8 slot_0E;                 /* 0x0E: Auxiliary byte */
    s8 health_0F;               /* 0x0F: Building hit points */
    u32 flags_10;               /* 0x10: Extended flags */
    u32 data_14;                /* 0x14: Trailing data word */
} BhVehTabBuildingSlot;

/* 0x20-byte building archetype record in gArenaWork_0019. */
typedef struct BhVehTabBuildingTypeInfo {
    s8 max_health;              /* 0x00: Default building hit points */
    u8 data_01[0x1F];           /* 0x01..0x1F: Remaining archetype bytes */
} BhVehTabBuildingTypeInfo;

/* 0x14-byte building door/interior anchor entry in gBhState_0473 table. */
typedef struct BhVehTabBuildingRef {
    s16 local_x;                /* 0x00: Local anchor X offset */
    s16 local_y;                /* 0x02: Local anchor Y offset */
    s16 local_z;                /* 0x04: Local anchor Z offset */
    s16 yaw_step;               /* 0x06: Quadrant yaw multiplier */
    u8 building_index;          /* 0x08: Building metadata table index */
    u8 data_09[3];              /* 0x09..0x0B: Alignment bytes */
    s32 building_type_0C;       /* 0x0C: Matching building archetype ID */
    u8 data_10[3];              /* 0x10..0x12: Intermediate door bytes */
    u8 active_13;               /* 0x13: Nonzero when anchor record is active */
} BhVehTabBuildingRef;

#endif /* VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_TABLES_H */
