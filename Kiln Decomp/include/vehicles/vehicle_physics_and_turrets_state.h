#ifndef VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_STATE_H
#define VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_STATE_H

#include "common.h"
#include "types/bh_structs.h"

/* Era identifiers tested during vehicle physics and turret updates. */
typedef enum BhVehEraId {
    BH_VEH_ERA_1 = 1,
    BH_VEH_ERA_2 = 2,
    BH_VEH_ERA_3 = 3,
    BH_VEH_ERA_4 = 4
} BhVehEraId;

/* Surface tile slope categories sampled under ground vehicles in VehiclePhysics_044. */
typedef enum BhVehSlopeTileKind {
    BH_VEH_TILE_SLOPE_10 = 10,
    BH_VEH_TILE_SLOPE_11 = 11,
    BH_VEH_TILE_SLOPE_14 = 14,
    BH_VEH_TILE_SLOPE_15 = 15
} BhVehSlopeTileKind;

/* Engine audio pitch profile selectors (index into 7-entry gear pitch table). */
typedef enum BhVehEngineProfileId {
    BH_VEH_ENGINE_PROFILE_0 = 0,
    BH_VEH_ENGINE_PROFILE_1 = 1,
    BH_VEH_ENGINE_PROFILE_2 = 2,
    BH_VEH_ENGINE_PROFILE_3 = 3,
    BH_VEH_ENGINE_PROFILE_4 = 4,
    BH_VEH_ENGINE_PROFILE_5 = 5,
    BH_VEH_ENGINE_PROFILE_6 = 6
} BhVehEngineProfileId;

/* Cardinal tile-navigation directions used by AI vehicles in VehiclePhysics_045. */
typedef enum BhVehNavDir {
    BH_VEH_NAV_DIR_NORTH = 1,
    BH_VEH_NAV_DIR_SOUTH = 2,
    BH_VEH_NAV_DIR_WEST  = 4,
    BH_VEH_NAV_DIR_EAST  = 8
} BhVehNavDir;

/* Special vehicle archetype IDs and sentinel values. */
#define BH_VEH_TYPE_ON_FOOT               0U
#define BH_VEH_TYPE_ID_3                  3U
#define BH_VEH_TYPE_ID_5                  5U
#define BH_VEH_TYPE_ID_8                  8U
#define BH_VEH_TYPE_ID_D                  0x0DU
#define BH_VEH_TYPE_ID_E                  0x0EU
#define BH_VEH_TYPE_ID_11                 0x11U
#define BH_VEH_TYPE_ID_12                 0x12U
#define BH_VEH_TYPE_ID_13                 0x13U
#define BH_VEH_DETACH_SENTINEL            (-2)
#define BH_VEH_WEAPON_NONE                0x41
#define BH_VEH_HULL_CLASS_RIGID           1U

/* Vehicle slot status flags at BhVehEntity.flags_20. */
#define BH_VEH_FLAG_ACTIVE                0x0001U
#define BH_VEH_FLAG_AIRBORNE              0x0002U
#define BH_VEH_FLAG_LOCKED_10             0x0010U
#define BH_VEH_FLAG_DISABLE_DRIVE         0x0400U
#define BH_VEH_FLAG_HALF_SPEED            0x0800U

/* Vehicle archetype capability bitmasks at BhVehArchetype.flags_4C. */
#define BH_VEH_TYPE_FLAG_GROUND_CTL       0x00000020U
#define BH_VEH_TYPE_FLAG_HANDBRAKE_ALT    0x00400100U
#define BH_VEH_TYPE_FLAG_NO_WATER_FLY     0x00010000U
#define BH_VEH_TYPE_FLAG_FLYER            0x00100000U
#define BH_VEH_TYPE_FLAG_TANK_STEER       0x00400000U
#define BH_VEH_TYPE_FLAG_HAS_ALT_WEAPON   0x00800000U
#define BH_VEH_TYPE_FLAG_FLIP_RECOIL      0x08000000U
#define BH_VEH_TYPE_FLAG_LAND_VEHICLE     0x10000000U
#define BH_VEH_TYPE_FLAG_AIRCRAFT         0x20000000U

/* Global arena/player control bitmasks in gArenaWork_0031 and gArenaWork_0467. */
#define BH_VEH_ARENA_FLAG_NO_TURRET       0x00010000U
#define BH_VEH_ARENA_FLAG_FREEZE_VEH      0x00040000U
#define BH_VEH_ARENA_FLAG_ALT_FIRE_ACTIVE 0x00080000U
#define BH_VEH_ARENA_FLAG_NO_ONFOOT       0x00200000U
#define BH_VEH_ARENA_FLAG_HANDBRAKE       0x04000000U
#define BH_VEH_FLAG_467_NO_ASCEND         0x0008U

/* Controller button masks and stick thresholds. */
#define BH_VEH_BTN_A                      0x8000U
#define BH_VEH_BTN_B                      0x4000U
#define BH_VEH_BTN_A_B                    0xC000U
#define BH_VEH_BTN_Z                      0x2000U
#define BH_VEH_BTN_R                      0x0010U
#define BH_VEH_DEADZONE_STICK             0x0B

/* Tether chain, physics integration, and audio/rumble tuning constants. */
#define BH_VEH_TETHER_NODE_COUNT          12
#define BH_VEH_TETHER_LAST_IDX            11
#define BH_VEH_TETHER_LOOP_START          10
#define BH_VEH_TETHER_TAIL_Y_OFF          0x26
#define BH_VEH_TETHER_DAMPING             0.9
#define BH_VEH_TETHER_PULL_HALF           0.5
#define BH_VEH_TETHER_GRAVITY             4.0
#define BH_VEH_TETHER_VEL_SCALE           0.1666666667
#define BH_VEH_TETHER_MIN_CLEARANCE       15.0f
#define BH_VEH_TETHER_MAX_HEIGHT_DIFF     0x78
#define BH_VEH_TOW_SNAP_ANGLE_MASK        0x4000U
#define BH_VEH_TOW_ANGLE_QUARTER          0x2000

/* Physics, fuel, steering, and engine-pitch calculation constants. */
#define BH_VEH_TRIG_SCALE                 32768.0
#define BH_VEH_ANGLE_90                   0x4000
#define BH_VEH_ANGLE_180                  0x8000
#define BH_VEH_ANGLE_U16_MASK             0xFFFFU
#define BH_VEH_FUEL_WARN_TICK             0x05DC
#define BH_VEH_FUEL_LOW_TICK              2
#define BH_VEH_FUEL_STEP                  2
#define BH_VEH_STICK_SPEED_DIV            300.0
#define BH_VEH_SPEED_SQRT_SCALE           0.008333333
#define BH_VEH_HANDBRAKE_SPEED_THRESH     0.05
#define BH_VEH_HANDBRAKE_DRAG             0.94
#define BH_VEH_BRAKE_DECEL_HALF           0.5
#define BH_VEH_SKID_SPEED_THRESH          5.0f
#define BH_VEH_FAST_SKID_THRESH           10.0
#define BH_VEH_STEER_DIVISOR              16.0f
#define BH_VEH_THROTTLE_ACCEL_SCALE       0.1666666667
#define BH_VEH_THROTTLE_SLOPE_THRESH      16.0f
#define BH_VEH_THROTTLE_SLOPE_INV         0.0625
#define BH_VEH_STEER_TURN_BIAS            40.0
#define BH_VEH_STEER_SPEED_BIAS           30.0
#define BH_VEH_AIR_THRUST_STEP            20.0f
#define BH_VEH_AIR_VEL_DRAG               0.9
#define BH_VEH_AIR_BRAKE_DRAG             0.97
#define BH_VEH_AIR_TILT_DIV               12.0
#define BH_VEH_PITCH_LIMIT_3BB8           0x0BB8
#define BH_VEH_FLIGHT_ALT_THRESHOLD       0x97
#define BH_VEH_COLLISION_IMPULSE_SCALE    1.5
#define BH_VEH_COLLISION_TORQUE_SCALE     0.001
#define BH_VEH_COLLISION_SLIP_SCALE       2.0f
#define BH_VEH_COLLISION_DAMAGE_MULT      5
#define BH_VEH_LASER_SPEED                60.0
#define BH_VEH_LASER_TTL                  0x1E
#define BH_VEH_LASER_LOST                 (-0x0D)
#define BH_VEH_COOLDOWN_20                0x14
#define BH_VEH_GEAR_SHIFT_DELAY           0x0A
#define BH_VEH_MAX_GEAR_INDEX             7
#define BH_VEH_ENGINE_SPEED_SCALE         16.0f
#define BH_VEH_TILE_GRID_COLS             256
#define BH_VEH_TILE_HIGH_BIT_SHIFT        15
#define BH_VEH_TILE_BLOCKED_BIT           0x0400U
#define BH_VEH_TILE_KIND_SHIFT            6
#define BH_VEH_TILE_KIND_MASK             0x0FU
#define BH_VEH_TILE_SLOPE_SPEED_MIN       0x11
#define BH_VEH_SLOT_SIZE_BYTES            92

/* AI vehicle tile navigation thresholds and turn rates (VehiclePhysics_045). */
#define BH_VEH_NAV_ARRIVAL_DIST           0x61
#define BH_VEH_NAV_FLIP_X_BIT             0x4000U
#define BH_VEH_NAV_FLIP_Z_BIT             0x2000U
#define BH_VEH_NAV_DIR_WEST_BIT           0x04U
#define BH_VEH_NAV_DIR_EAST_BIT           0x08U
#define BH_VEH_NAV_DIR_SOUTH_BIT          0x02U
#define BH_VEH_NAV_DIR_NORTH_BIT          0x01U
#define BH_VEH_NAV_NS_MASK                0x03U
#define BH_VEH_NAV_EW_MASK                0x0CU
#define BH_VEH_NAV_RAND_THRESH            0xC351
#define BH_VEH_NAV_RAND_HALF              0x8000
#define BH_VEH_NAV_TILE_SPECIAL_F         0x0FU
#define BH_VEH_NAV_TILE_SPECIAL_12        0x12U
#define BH_VEH_NAV_TILE_SPECIAL_13        0x13U
#define BH_VEH_NAV_TILE_ROAD_A            0x0AU
#define BH_VEH_NAV_TILE_ROAD_B            0x0BU
#define BH_VEH_NAV_TILE_DIAGONAL          0x0EU
#define BH_VEH_NAV_TILE_OFFSET            0x10
#define BH_VEH_NAV_FLAG_CLEAR_TOP         0x3FU
#define BH_VEH_NAV_FLAG_STRAIGHT          0x40U
#define BH_VEH_NAV_FLAG_CORNER            0x80U
#define BH_VEH_NAV_SPEED_FAST             0x28U
#define BH_VEH_NAV_SPEED_NORMAL           0x1EU
#define BH_VEH_NAV_SPEED_SLOW_20          0x14U
#define BH_VEH_NAV_SPEED_SLOW_10          0x0AU
#define BH_VEH_NAV_SPEED_SHARP            0x05U
#define BH_VEH_NAV_TURN_SNAP_THRESH       0x0222
#define BH_VEH_NAV_TURN_STEP_SMALL        0x016C
#define BH_VEH_NAV_TURN_STEP_MED          0x02D8
#define BH_VEH_NAV_TURN_STEP_LARGE        0x0444
#define BH_VEH_NAV_TURN_STEP_SHARP        0x05B0
#define BH_VEH_NAV_ANG_DIFF_LOW           0x11C8
#define BH_VEH_NAV_ANG_DIFF_MID           0x238F
#define BH_VEH_NAV_ANG_DIFF_HIGH          0x3556
#define BH_VEH_NAV_BOOST_SPEED_PCT        0x3D

/* Audio, comms, and rumble parameter constants. */
#define BH_VEH_COMMS_FUEL_WARN            3
#define BH_VEH_COMMS_LOCKED_A             0x0A
#define BH_VEH_COMMS_FUEL_EMPTY           0x0E
#define BH_VEH_SFX_SKID                   0x018B
#define BH_VEH_RUMBLE_HOLD_20             0x14
#define BH_VEH_RUMBLE_DECAY_5             5
#define BH_VEH_RUMBLE_STRENGTH_40         0x28
#define BH_VEH_RUMBLE_STRENGTH_30         0x1E
#define BH_VEH_RUMBLE_STRENGTH_20         0x14
#define BH_VEH_RUMBLE_HOLD_5              5
#define BH_VEH_RUMBLE_DECAY_3             3

/* Union for converting 32-bit guest virtual addresses to host pointers without casts. */
typedef union BhVehStateAddrConv {
    uintptr_t addr;
    void *ptr;
} BhVehStateAddrConv;

/* Function-pointer adapters for callees whose bh_prototypes.h declarations differ from the binary ABI. */
typedef void *(*BhVehGetArchetypeFn)(s16 *entity_words);
typedef f32 (*BhVehGetHorizSpeedFn)(s16 *entity_words);
typedef s32 (*BhVehTestBitmaskPairFn)(s32 high_word, s32 bit_index);
typedef s16 (*BhVehQuerySlopePitchFn)(s16 *vehicle_pos, s16 heading, s32 span);
typedef void (*BhVehFireWeaponFn)(s16 *actor_words, s32 weapon_slot, void *muzzle_pos, void *target_pos);

/* 0x18-byte spring tether node in gArenaWork_0650 (12 nodes). */
typedef struct BhVehTetherNode {
    f32 pos_x;                  /* 0x00: World X coordinate */
    f32 pos_y;                  /* 0x04: World Y coordinate */
    f32 pos_z;                  /* 0x08: World Z coordinate */
    f32 vel_x;                  /* 0x0C: X velocity */
    f32 vel_y;                  /* 0x10: Y velocity */
    f32 vel_z;                  /* 0x14: Z velocity */
} BhVehTetherNode;

/* 0x5C-byte dynamic vehicle/player entity record in gBhState_0011. */
typedef struct BhVehEntity {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 yaw;                    /* 0x06: Current heading yaw */
    s16 roll_08;                /* 0x08: Current roll angle */
    s16 pitch_0A;               /* 0x0A: Current pitch angle */
    s16 mode_tag_0C;            /* 0x0C: Tow/detach tag (-2 when towed) */
    s16 move_yaw_0E;            /* 0x0E: Velocity heading yaw */
    s16 move_pitch_10;          /* 0x10: Velocity pitch angle */
    s16 speed_fixed_12;         /* 0x12: Signed fixed-point speed */
    u8 data_14[6];              /* 0x14..0x19: Intermediate entity bytes */
    u8 type_id;                 /* 0x1A: Index into 0x70-byte BhVehArchetype table */
    u8 slot_1B;                 /* 0x1B: Reserved slot byte */
    s16 slot_1C;                /* 0x1C: Reserved slot halfword */
    s16 cooldown_1E;            /* 0x1E: Weapon/action cooldown timer */
    u16 flags_20;               /* 0x20: Status bitflags (BH_VEH_FLAG_*) */
    s16 yaw_rate_22;            /* 0x22: Angular yaw velocity */
    s16 pitch_vel_24;           /* 0x24: Angular pitch velocity */
    s16 roll_vel_26;            /* 0x26: Angular roll velocity */
    s16 pitch_rate_28;          /* 0x28: Target pitch torque */
    s16 roll_rate_2A;           /* 0x2A: Target roll torque */
    s16 slot_2C;                /* 0x2C: Reserved angular state */
    s16 alt_timer_2E;           /* 0x2E: Altitude / jump counter */
    f32 vel_x;                  /* 0x30: Linear X velocity */
    f32 vel_y;                  /* 0x34: Linear Y velocity */
    f32 vel_z;                  /* 0x38: Linear Z velocity */
    s16 fuel_3C;                /* 0x3C: Remaining fuel / energy */
    s16 slot_3E;                /* 0x3E: Reserved halfword */
    s16 target_x_40;            /* 0x40: AI navigation target X */
    s16 target_z_42;            /* 0x42: AI navigation target Z */
    u8 nav_dir_44;              /* 0x44: AI cardinal direction bitmask */
    u8 speed_pct_45;            /* 0x45: AI speed throttle percentage */
    u8 nav_flags_46;            /* 0x46: AI road/corner flags (bits 6..7) */
    s8 tile_x_47;               /* 0x47: Current AI tile X index */
    s8 tile_z_48;               /* 0x48: Current AI tile Z index */
    u8 data_49[0x0F];           /* 0x49..0x57: Intermediate runtime fields */
    f32 forward_speed_58;       /* 0x58: Forward drive speed */
} BhVehEntity;

/* 0x70-byte vehicle archetype definition in gArenaWork_0017. */
typedef struct BhVehArchetype {
    u8 data_00[0x16];           /* 0x00..0x15: Leading archetype fields */
    u8 hull_class_16;           /* 0x16: Hull collision class (1 = rigid push) */
    u8 data_17[5];              /* 0x17..0x1B: Intermediate archetype bytes */
    s32 weapon_primary_1C;      /* 0x1C: Primary weapon table index */
    s16 recoil_anim_20;         /* 0x20: Primary turret recoil offset */
    u8 data_22[6];              /* 0x22..0x27: Intermediate archetype bytes */
    s32 weapon_alt_28;          /* 0x28: Secondary weapon table index */
    s16 recoil_anim_alt_2C;     /* 0x2C: Secondary turret recoil offset */
    u8 data_2E[4];              /* 0x2E..0x31: Intermediate archetype bytes */
    u16 mass_32;                /* 0x32: Vehicle mass for collision impulse */
    s16 wheelbase_34;           /* 0x34: Longitudinal wheelbase span */
    s16 half_width_36;          /* 0x36: Lateral half-width span */
    s16 height_38;              /* 0x38: Vertical mount / tether offset */
    u8 data_3A[4];              /* 0x3A..0x3D: Intermediate archetype bytes */
    u8 turn_rate_3E;            /* 0x3E: Steering / banking turn rate */
    u8 slot_3F;                 /* 0x3F: Reserved byte */
    s16 max_speed_40;           /* 0x40: Maximum forward speed */
    s16 min_reverse_speed_42;   /* 0x42: Minimum reverse speed */
    u8 data_44[4];              /* 0x44..0x47: Intermediate archetype bytes */
    s16 accel_48;               /* 0x48: Forward/reverse acceleration factor */
    u8 data_4A[2];              /* 0x4A..0x4B: Alignment bytes */
    u32 flags_4C;               /* 0x4C: Capability bitflags (BH_VEH_TYPE_FLAG_*) */
    u8 data_50[5];              /* 0x50..0x54: Intermediate archetype bytes */
    u8 flight_spec_55;          /* 0x55: Index into 0x0A-byte flight spec table */
    u8 data_56[0x0C];           /* 0x56..0x61: Intermediate archetype bytes */
    u8 engine_profile_62;       /* 0x62: Engine audio pitch curve selector (0..6) */
    u8 part_idx_primary_63;     /* 0x63: Primary turret model part index */
    u8 part_idx_alt_64;         /* 0x64: Secondary turret model part index */
    u8 slot_65;                 /* 0x65: Reserved byte */
    s16 wheel_grip_66;          /* 0x66: Steering traction / wheel grip factor */
    u8 data_68[8];              /* 0x68..0x6F: Trailing archetype bytes */
} BhVehArchetype;

/* Player control and aiming wrapper pointed to by gBhState_0214. */
typedef struct BhVehPlayerState {
    u8 data_00[0x36];           /* 0x00..0x35: Leading player state fields */
    s16 aim_yaw;                /* 0x36: Turret relative aim yaw */
    u32 vehicle_ptr;            /* 0x38: 32-bit guest pointer to active BhVehEntity */
} BhVehPlayerState;

/* 4-byte N64 controller pad slice starting at gBhState_0025. */
typedef struct BhVehPadInput {
    u16 buttons;                /* 0x00: Held button bitmask */
    s8 stick_y;                 /* 0x02: Analog throttle/pitch axis */
    s8 stick_x;                 /* 0x03: Analog steering/roll axis */
} BhVehPadInput;

/* 0x10-byte vehicle sub-part descriptor in gGameData_0269. */
typedef struct BhVehPartDesc {
    u32 dl_addr;                /* 0x00: Segmented display list address */
    u32 render_fn_addr;         /* 0x04: Sub-part render callback address */
    s16 pos_x;                  /* 0x08: Local X offset (negated on recoil) */
    s16 pos_y;                  /* 0x0A: Local Y offset */
    s16 pos_z;                  /* 0x0C: Local Z offset */
    s16 flags;                  /* 0x0E: Part flags */
} BhVehPartDesc;

/* 0x0A-byte flight and slope-limit descriptor in gGameData_0270. */
typedef struct BhVehFlightSpec {
    s16 data_00[3];             /* 0x00..0x05: Leading flight tuning values */
    s16 lift_accel_06;          /* 0x06: Vertical lift impulse */
    s16 pitch_limit_08;         /* 0x08: Maximum slope pitch margin */
} BhVehFlightSpec;

/* 0x06-byte tile road connectivity entry anchored at gGameData_0273. */
typedef struct BhVehTileNavEntry {
    u8 dir_mask;                /* 0x00: Cardinal exit bitmask */
    u8 data_01[5];              /* 0x01..0x05: Remaining tile entry bytes */
} BhVehTileNavEntry;

/* 0x18-byte weapon rate slice anchored at gGameData_0350 (+0x06 in weapon entry). */
typedef struct BhVehWeaponRateEntry {
    s16 recoil_00;              /* 0x00: Recoil impulse base value */
    u8 data_02[0x16];           /* 0x02..0x17: Remaining weapon entry bytes */
} BhVehWeaponRateEntry;

/* 0x2C-byte engine audio pitch profile entry. */
typedef struct BhVehEnginePitchProfile {
    f32 gear_scales[8];         /* 0x00..0x1F: Speed divisors per gear (0..7) */
    f32 max_pitch;              /* 0x20: Upper pitch clamp and upshift threshold */
    f32 downshift_pitch;        /* 0x24: Downshift pitch threshold */
    f32 min_pitch;              /* 0x28: Lower idle pitch clamp */
} BhVehEnginePitchProfile;

#endif /* VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_STATE_H */
