#ifndef VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_UPDATE_H
#define VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_UPDATE_H

#include "common.h"

/* Fixed-point binary angle constants and trigonometric scale. */
#define BH_VEH_UPD_TRIG_SCALE_D             32768.0
#define BH_VEH_UPD_ANGLE_QUARTER_TURN       0x4000
#define BH_VEH_UPD_ANGLE_HALF_TURN          0x8000
#define BH_VEH_UPD_LOW16_MASK               0xFFFF
#define BH_VEH_UPD_BYTE_MASK                0xFFU

/* Water, terrain, and collision probe thresholds. */
#define BH_VEH_UPD_FALL_SPLASH_SPEED_MIN    0x15
#define BH_VEH_UPD_FALL_SPLASH_SFX          0xD2
#define BH_VEH_UPD_SPLASH_PARAM_64          0x64
#define BH_VEH_UPD_WATER_LAND_DAMPING       0.7
#define BH_VEH_UPD_ZONE_FLOOR_MARGIN        0x0A
#define BH_VEH_UPD_WATER_EXIT_MARGIN        0x24
#define BH_VEH_UPD_WATER_EXIT_DIST_LIMIT    0x0A
#define BH_VEH_UPD_MIN_CLEARANCE_20         0x14
#define BH_VEH_UPD_WATER_SURFACE_WAKE_SFX   4
#define BH_VEH_UPD_WAKE_SOUND_MODE_5        5
#define BH_VEH_UPD_SFX_PITCH_DEFAULT        (-1.0f)

/* Impact damage, splash particle, and angular clamp thresholds. */
#define BH_VEH_UPD_IMPACT_TILT_DEADZONE     0x1555
#define BH_VEH_UPD_IMPACT_DAMAGE_DIV        240
#define BH_VEH_UPD_IMPACT_PARTICLE_SCALE    3.0f
#define BH_VEH_UPD_MAX_TILT_ANGLE_ERR       0x1555
#define BH_VEH_UPD_MAX_SLIP_PITCH_STEP      0x1555
#define BH_VEH_UPD_ANG_VEL_CLAMP            0x7D0
#define BH_VEH_UPD_PITCH_SLEW_STEP          0x6A8
#define BH_VEH_UPD_PITCH_DAMP_TARGET        (-0x1333)
#define BH_VEH_UPD_PITCH_DAMP_DIV           20
#define BH_VEH_UPD_PITCH_DAMP_FACTOR        0.7
#define BH_VEH_UPD_GRAVITY_WATER_STEP       1.95
#define BH_VEH_UPD_GRAVITY_AIR_STEP         3.0f
#define BH_VEH_UPD_GRAVITY_HEAVY_STEP       5.0f
#define BH_VEH_UPD_BUOYANCY_STEP            6.0f
#define BH_VEH_UPD_VERT_VEL_LIMIT           20.0f
#define BH_VEH_UPD_AIR_RESTORE_TORQUE       0x32
#define BH_VEH_UPD_CRASH_RESTORE_TORQUE     0x3E8
#define BH_VEH_UPD_AIR_SPIN_STEP            0x28
#define BH_VEH_UPD_YAW_FOLLOW_DIV           5
#define BH_VEH_UPD_TILT_IMPULSE_THRESHOLD   0x961
#define BH_VEH_UPD_GRIP_IMPULSE_SCALE       2.5
#define BH_VEH_UPD_TILT_SPEED_DIV_D         10000.0
#define BH_VEH_UPD_TILT_FACTOR_MAX_D        0.05
#define BH_VEH_UPD_TILT_FACTOR_MAX_F        0.05f
#define BH_VEH_UPD_TILT_RATE_SCALE          0.0625
#define BH_VEH_UPD_MAX_TILT_SCALE           240

/* Fixed-point damping scales and physical constants. */
#define BH_VEH_UPD_INV_256                  0.00390625
#define BH_VEH_UPD_INV_255                  255.0
#define BH_VEH_UPD_VEL_DECAY_DEFAULT        0.9
#define BH_VEH_UPD_SLOPE_SPEED_SCALE        221920.0
#define BH_VEH_UPD_SLIP_FORCE_GAIN          30.0f
#define BH_VEH_UPD_PIVOT_SCALE_SHIFT        2

/* Particle emission parameters for VehiclePhysics_049. */
#define BH_VEH_UPD_PARTICLE_VEL_Y           0x4B
#define BH_VEH_UPD_PARTICLE_PARAM_6         0x5A
#define BH_VEH_UPD_PARTICLE_PARAM_7         0x64
#define BH_VEH_UPD_PARTICLE_PARAM_9         3U
#define BH_VEH_UPD_PARTICLE_COLOR_A         0xB4U
#define BH_VEH_UPD_PARTICLE_COLOR_B         0xA0U
#define BH_VEH_UPD_PARTICLE_LIFE            0x3CU

/* Vehicle slot flags (BhVehUpdVehicleSlot.flags_20) and archetype flags (flags_4C). */
#define BH_VEH_UPD_SLOT_FLAG_WATER_ACTIVE   0x0002U
#define BH_VEH_UPD_SLOT_FLAG_DISABLED       0x0004U
#define BH_VEH_UPD_SLOT_FLAG_SPECIAL_SURF   0x0800U
#define BH_VEH_UPD_VTYPE_FLAG_BUOYANT       0x00000100U
#define BH_VEH_UPD_VTYPE_FLAG_ALT_PHYSICS   0x00020000U
#define BH_VEH_UPD_VTYPE_FLAG_HYDRO_PITCH   0x00200000U
#define BH_VEH_UPD_VTYPE_FLAG_HEAVY_LAND    0x20000000U

/* Global state flags, era IDs, and flip recovery parameters. */
#define BH_VEH_UPD_TYPE_ON_FOOT             0U
#define BH_VEH_UPD_TYPE_SPECIAL_CRAFT       0x0EU
#define BH_VEH_UPD_ERA_COMET                4
#define BH_VEH_UPD_STATE_FIVE               5
#define BH_VEH_UPD_SHIELD_KIND              2
#define BH_VEH_UPD_ARENA_FLAG_WATER_TILT    0x00080000
#define BH_VEH_UPD_ARENA_FLAG_CLEAR_BIT     0x0800
#define BH_VEH_UPD_PLAYER_FLAG_GROUNDED     0x4000
#define BH_VEH_UPD_FLIP_TIMER_PITCH         0xBB8
#define BH_VEH_UPD_FLIP_TIMER_DONE          0x7D0
#define BH_VEH_UPD_FLIP_TARGET_X            0x3600
#define BH_VEH_UPD_FLIP_TARGET_Z            0x5000
#define BH_VEH_UPD_FLIP_YAW_SLEW_STEP       0x1F4
#define BH_VEH_UPD_FLIP_ROLL_STEPS          0x10
#define BH_VEH_UPD_FLIP_ROLL_SHIFT          12
#define BH_VEH_UPD_FLIP_PITCH_TARGET_CLAMP  0x4000
#define BH_VEH_UPD_FLIP_PITCH_TARGET_MIN    (-0x2000)
#define BH_VEH_UPD_FLIP_PITCH_MIN_LIMIT     (-0x1555)
#define BH_VEH_UPD_FLIP_ROLL_RECOVER_Y      (-25.0f)
#define BH_VEH_UPD_TURN_RATE_DEFAULT        6
#define BH_VEH_UPD_TURN_RATE_COMET_CRAFT    0x10
#define BH_VEH_UPD_WATER_TILT_CAP           0x180
#define BH_VEH_UPD_FULL_DAMAGE_MARK         0x7FFF

/* Flip/recovery state machine values in gArenaWork_0606. */
typedef enum BhVehUpdFlipState {
    BH_VEH_UPD_FLIP_IDLE       = 0,
    BH_VEH_UPD_FLIP_PITCH_OVER = 1,
    BH_VEH_UPD_FLIP_ROLL_BACK  = 2,
    BH_VEH_UPD_FLIP_FINISH     = 4
} BhVehUpdFlipState;

/* Union for converting between 32-bit guest addresses and host pointers without casts. */
typedef union BhVehUpdAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
} BhVehUpdAddrConv;

/* Union for calling functions whose bh_prototypes.h declaration omits the binary return type. */
typedef union BhVehUpdFnBridge {
    void (*slope_void_fn)(s16 *vehicle_words, s16 heading, s32 span);
    s16 (*slope_s16_fn)(s16 *vehicle_words, s16 heading, s32 span);
    void (*speed_void_fn)(s16 *entity_words);
    f32 (*speed_f32_fn)(s16 *entity_words);
    u8 (*zone_u8_fn)(s16 pos_x, s16 pos_z, s16 *out_y);
    s32 (*zone_s32_fn)(s16 pos_x, s16 pos_z, s16 *out_y);
} BhVehUpdFnBridge;

/* 0x5C-byte dynamic vehicle/player slot entry in gBhState_0011. */
typedef struct BhVehUpdVehicleSlot {
    s16 pos_x;                  /* 0x00: Integer world X coordinate */
    s16 pos_y;                  /* 0x02: Integer world Y coordinate */
    s16 pos_z;                  /* 0x04: Integer world Z coordinate */
    s16 yaw;                    /* 0x06: Current heading angle */
    s16 roll_08;                /* 0x08: Current roll angle */
    s16 pitch_0A;               /* 0x0A: Current pitch angle */
    s16 mode_tag_0C;            /* 0x0C: Entity mode/table selector tag */
    s16 move_yaw;               /* 0x0E: Movement velocity heading angle */
    s16 move_pitch;             /* 0x10: Movement velocity pitch angle */
    s16 speed_fixed;            /* 0x12: Signed integer forward speed */
    s16 slot_14;                /* 0x14: Auxiliary motion halfword */
    s16 tilt_16;                /* 0x16: Banking/steering yaw tilt offset */
    s16 slot_18;                /* 0x18: Auxiliary motion halfword */
    u8 type_id;                 /* 0x1A: Vehicle archetype index into gArenaWork_0017 */
    u8 slot_1B;                 /* 0x1B: Reserved slot byte */
    s16 health_1C;              /* 0x1C: Current hull/health points */
    s16 slot_1E;                /* 0x1E: Auxiliary state halfword */
    u16 flags_20;               /* 0x20: Active, grounded, water, and state bitflags */
    s16 rot_vel_yaw_22;         /* 0x22: Yaw angular velocity */
    s16 ang_vel_y_24;           /* 0x24: Roll angular velocity */
    s16 ang_vel_x_26;           /* 0x26: Pitch angular velocity */
    s16 rot_target_y_28;        /* 0x28: Target roll angle */
    s16 rot_target_x_2A;        /* 0x2A: Target pitch angle */
    s16 slot_2C;                /* 0x2C: Auxiliary timer/counter halfword */
    s16 slot_2E;                /* 0x2E: Submersion/clearance height offset */
    f32 vel_x;                  /* 0x30: Linear world X velocity */
    f32 vel_y;                  /* 0x34: Linear world Y velocity */
    f32 vel_z;                  /* 0x38: Linear world Z velocity */
    u8 data_3C[0x10];           /* 0x3C..0x4B: Auxiliary state fields */
    f32 world_x;                /* 0x4C: Floating-point world X position */
    f32 world_y;                /* 0x50: Floating-point world Y position */
    f32 world_z;                /* 0x54: Floating-point world Z position */
    f32 forward_speed;          /* 0x58: Floating-point forward speed magnitude */
} BhVehUpdVehicleSlot;

/* 0x70-byte vehicle archetype entry in gArenaWork_0017. */
typedef struct BhVehUpdVehicleType {
    u8 data_00[0x0C];           /* 0x00..0x0B: Leading archetype fields */
    s16 spread_0C;              /* 0x0C: Splash/dust XZ scatter range (gArenaWork_0018) */
    u8 data_0E[0x26];           /* 0x0E..0x33: Intermediate archetype fields */
    s16 dim_34;                 /* 0x34: Lateral width span for roll probe (gArenaWork_0830) */
    s16 dim_36;                 /* 0x36: Longitudinal length span for pitch probe */
    s16 height_38;              /* 0x38: Vertical height span checked against water level */
    u8 data_3A[0x0A];           /* 0x3A..0x43: Intermediate archetype fields */
    u8 turn_inertia_44;         /* 0x44: Angular acceleration divisor and slip-pitch gain */
    u8 rot_decay_45;            /* 0x45: Fixed-point 1/256 angular velocity damping */
    u8 grip_angle_46;           /* 0x46: Byte shifted << 8 for lateral/longitudinal grip */
    u8 vel_decay_47;            /* 0x47: Fixed-point 1/255 linear velocity damping */
    s16 max_tilt_48;            /* 0x48: Tilt limit scaled by 240 */
    u8 data_4A[0x02];           /* 0x4A..0x4B: Alignment bytes before flags */
    u32 flags_4C;               /* 0x4C: Archetype capability flags (gArenaWork_0835) */
    u8 data_50[0x02];           /* 0x50..0x51: Intermediate archetype bytes */
    s8 pivot_offset_52;         /* 0x52: Signed pivot offset scaled by 4 */
    u8 data_53[0x02];           /* 0x53..0x54: Intermediate archetype bytes */
    u8 mode_table_idx_55;       /* 0x55: Index into 0x0A-byte gGameData_0270 table */
    u8 data_56[0x0C];           /* 0x56..0x61: Intermediate archetype bytes */
    u8 splash_mode_62;          /* 0x62: Wake sound mode (5 emits wake SFX) */
    u8 data_63[0x0D];           /* 0x63..0x6F: Trailing archetype bytes */
} BhVehUpdVehicleType;

/* 0x0A-byte vehicle handling mode entry in gGameData_0270. */
typedef struct BhVehUpdModeTableEntry {
    s16 slot_00;                /* 0x00: Leading mode halfword */
    s16 pitch_speed_thresh_02;  /* 0x02: Speed threshold for pitch-up compensation */
    s16 splash_speed_04;        /* 0x04: Minimum speed for water wake splash */
    u8 data_06[4];              /* 0x06..0x09: Trailing mode bytes */
} BhVehUpdModeTableEntry;

/* 0x10-byte surface friction/grip descriptor in gBhConst_0216 / gBhConst_0218. */
typedef struct BhVehUpdSurfaceInfo {
    u8 data_00[0x04];           /* 0x00..0x03: Leading surface descriptor bytes */
    f32 grip_scale_04;          /* 0x04: Surface traction / impulse multiplier */
    u8 data_08[0x08];           /* 0x08..0x0F: Trailing surface descriptor bytes */
} BhVehUpdSurfaceInfo;

#endif /* VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_UPDATE_H */
