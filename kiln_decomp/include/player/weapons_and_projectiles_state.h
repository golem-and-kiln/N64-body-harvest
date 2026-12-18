#ifndef PLAYER_WEAPONS_AND_PROJECTILES_STATE_H
#define PLAYER_WEAPONS_AND_PROJECTILES_STATE_H

#include "common.h"

/* Game state and world bitmask identifiers used by gate, bridge, and projectile handlers. */
#define BH_WA_STATE_GAME_PLAYING          1
#define BH_WA_STATE_BITMASK_D             0x0DU
#define BH_WA_STATE_BITMASK_F             0x0FU

/* Energy gate / security barrier geometry, audio, and hitbox constants (WeaponsAnd_037). */
#define BH_WA_STATE_BLD_FLAG_HIDDEN       0x00000001U
#define BH_WA_STATE_GATE_Z_MIN            0x5300
#define BH_WA_STATE_GATE_ROT_FLIP_X       ((s16)0x8000)
#define BH_WA_STATE_QUADRANT_MASK         0x0FU
#define BH_WA_STATE_QUAD_RIGHT_FRONT      0x01
#define BH_WA_STATE_QUAD_LEFT_FRONT       0x02
#define BH_WA_STATE_QUAD_RIGHT_BACK       0x04
#define BH_WA_STATE_QUAD_LEFT_BACK        0x08
#define BH_WA_STATE_WING_OFFSET_X         0x60
#define BH_WA_STATE_WING_OFFSET_Z         0x1A1
#define BH_WA_STATE_WING_SCALE            0x0100
#define BH_WA_STATE_GATE_OPEN_MAX         0xBE
#define BH_WA_STATE_GATE_OPEN_STEP        5
#define BH_WA_STATE_SFX_KEY_HANDLE        0x0064U
#define BH_WA_STATE_SFX_GATE_MOVE         0x0138
#define BH_WA_STATE_SFX_GATE_STOP         0x00E9
#define BH_WA_STATE_GATE_SFX_PITCH        0.333f
#define BH_WA_STATE_BLD_HITBOX_STRIDE     0x10
#define BH_WA_STATE_HITBOX_KIND_1         1U
#define BH_WA_STATE_HITBOX_KIND_6         6U
#define BH_WA_STATE_HITBOX_KIND_D         0x0DU
#define BH_WA_STATE_HALFWORD_MASK         0xFFFF
#define BH_WA_STATE_GATE_HB_Y_OFFSET      0x8C
#define BH_WA_STATE_GATE_HB_HALF_X        0x60
#define BH_WA_STATE_GATE_HB_HALF_Y        0x26
#define BH_WA_STATE_GATE_HB_HALF_Z        0x8C

/* Collapsible bridge / barrier constants (WeaponsAnd_038 .. WeaponsAnd_040). */
#define BH_WA_STATE_BRIDGE_ZONE_X         0x45
#define BH_WA_STATE_BRIDGE_ZONE_Z         0x12
#define BH_WA_STATE_BRIDGE_RETRACT_INIT   (-0x0A)
#define BH_WA_STATE_BRIDGE_TIMER_MAX      0x14
#define BH_WA_STATE_BRIDGE_FLAG_ACTIVE    0x00000001
#define BH_WA_STATE_BRIDGE_REST_Z         0x0144
#define BH_WA_STATE_BRIDGE_COLLAPSED_ANG  0x4001
#define BH_WA_STATE_BRIDGE_FALL_STEP      (-0x14)
#define BH_WA_STATE_BRIDGE_FALL_BASE      (-0xC8)
#define BH_WA_STATE_BRIDGE_Z_STEP         0xD0
#define BH_WA_STATE_BRIDGE_SCALE_X        0x88
#define BH_WA_STATE_BRIDGE_SCALE_Y        0x0123
#define BH_WA_STATE_BRIDGE_SCALE_Z        0x3E
#define BH_WA_STATE_WEAPON_TRIGGER_IDX    20

/* Pendulum / beacon / damage-sector constants (WeaponsAnd_041 .. WeaponsAnd_046). */
#define BH_WA_STATE_TRIG_SCALE            32768.0
#define BH_WA_STATE_PENDULUM_FREQ         0x2EEU
#define BH_WA_STATE_PENDULUM_AMP          2600.0
#define BH_WA_STATE_PENDULUM_BASE_X       217.0
#define BH_WA_STATE_PENDULUM_BASE_Y       461.0
#define BH_WA_STATE_PENDULUM_RADIUS       362.0
#define BH_WA_STATE_PENDULUM_PIVOT_X      0xD9
#define BH_WA_STATE_PENDULUM_PIVOT_Y      0x1CD
#define BH_WA_STATE_PENDULUM_ALIGN_Y      45.0f
#define BH_WA_STATE_PENDULUM_ALIGN_Z      (-99.0f)
#define BH_WA_STATE_PENDULUM_SCALE        0xC8
#define BH_WA_STATE_BEACON_PERIOD         35U
#define BH_WA_STATE_SPECIAL_PTR_COUNT     5
#define BH_WA_STATE_ACTOR_FLAG_IGNORED    0x00100000U
#define BH_WA_STATE_ACTOR_PHASE_ANY       0xFFU
#define BH_WA_STATE_ACTOR_KIND_VEHICLE    (-2)
#define BH_WA_STATE_ACTOR_STATE_SHIELD    0x12U
#define BH_WA_STATE_DAMAGE_SECTOR_BIAS    0x2000
#define BH_WA_STATE_DAMAGE_SECTOR_REAR    (-2)
#define BH_WA_STATE_DAMAGE_SECTOR_FRONT   0

/* Trail and projectile pool constants (WeaponsAnd_047 / WeaponsAnd_048). */
#define BH_WA_STATE_TRAIL_MAX_SLOTS       0x10
#define BH_WA_STATE_TRAIL_POINT_COUNT     4
#define BH_WA_STATE_TRAIL_FLAG_ACTIVE     0x02U
#define BH_WA_STATE_TRAIL_INIT_MASK       0x03U
#define BH_WA_STATE_TRAIL_INIT_BITS       0x14U
#define BH_WA_STATE_TRAIL_FLAG_BIT0       0xFEU
#define BH_WA_STATE_WEAPON_FLAG_TRAIL     0x100
#define BH_WA_STATE_PROJECTILE_MAX_SLOTS  0x40
#define BH_WA_STATE_LAUNCH_PITCH_NONE     0xFFU
#define BH_WA_STATE_ANGLE_90_FIXED        0x4000
#define BH_WA_STATE_GUIDED_GRAVITY_FLAG   0x08
#define BH_WA_STATE_BALLISTIC_GRAVITY_FLG 0x2000
#define BH_WA_STATE_FLAG_SPAWN_FX_A       0x10000
#define BH_WA_STATE_FLAG_SPAWN_FX_B       0x400000
#define BH_WA_STATE_FLAG_SPAWN_FX_C       0x1000
#define BH_WA_STATE_AUX_CREATE_FAILED     0xFBU
#define BH_WA_STATE_FX_CREATE_FAILED      (-3)

/* F3DEX display list command constants. */
#define BH_WA_STATE_PHYS_ADDR_MASK        0x1FFFFFFFU
#define BH_WA_STATE_MTX_SIZE_BYTES        0x40
#define BH_WA_STATE_GFX_MTX_MODEL_NOPUSH  0x01000040U
#define BH_WA_STATE_GFX_MTX_MODEL_LOAD    0x01020040U
#define BH_WA_STATE_GFX_MTX_MODEL_PUSH    0x01040040U
#define BH_WA_STATE_GFX_DL_CALL           0x06000000U
#define BH_WA_STATE_GFX_SET_GEOM_MODE     0xB7000000U
#define BH_WA_STATE_GFX_CLR_GEOM_MODE     0xB6000000U
#define BH_WA_STATE_GFX_POP_MTX           0xBD000000U
#define BH_WA_STATE_GEOM_ZBUFFER          0x00001000U
#define BH_WA_STATE_GEOM_CULL_BACK        0x00002000U

/* Weapon table indices dispatched during projectile creation (WeaponsAnd_048). */
typedef enum BhWaStateProjectileType {
    BH_WA_PROJ_TYPE_0C = 0x0C,
    BH_WA_PROJ_TYPE_1D = 0x1D,
    BH_WA_PROJ_TYPE_26 = 0x26,
    BH_WA_PROJ_TYPE_27 = 0x27,
    BH_WA_PROJ_TYPE_28 = 0x28,
    BH_WA_PROJ_TYPE_2A = 0x2A,
    BH_WA_PROJ_TYPE_5B = 0x5B,
    BH_WA_PROJ_TYPE_5C = 0x5C,
    BH_WA_PROJ_TYPE_5E = 0x5E,
    BH_WA_PROJ_TYPE_5F = 0x5F,
    BH_WA_PROJ_TYPE_60 = 0x60,
    BH_WA_PROJ_TYPE_61 = 0x61,
    BH_WA_PROJ_TYPE_63 = 0x63,
    BH_WA_PROJ_TYPE_66 = 0x66,
    BH_WA_PROJ_TYPE_68 = 0x68,
    BH_WA_PROJ_TYPE_6C = 0x6C,
    BH_WA_PROJ_TYPE_6D = 0x6D,
    BH_WA_PROJ_TYPE_6F = 0x6F
} BhWaStateProjectileType;

/* Union for converting between 32-bit guest addresses/values and host pointers without plain casts. */
typedef union BhWaStateAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
} BhWaStateAddrConv;

/* Union for invoking functions whose shared header declarations omit parameters or swap libgu signatures. */
typedef union BhWaStateFnBridge {
    void (*void_fn)(void);
    void (*sdk_pos_fn)(void *, f32, f32, f32, f32, f32, f32, f32);
    void (*align_fn)(void *, f32, f32, f32, f32);
    void *(*damage_profile_fn)(void);
    s32 (*bitmask_test_fn)(s32 high_word, u32 bit_index);
    s32 (*register_hitbox_fn)(
        u8 kind,
        u16 hitbox_id,
        s16 pos_x,
        s16 pos_y,
        s16 pos_z,
        s32 vel_x,
        s32 vel_y,
        s32 vel_z,
        s16 half_x,
        s16 half_y,
        s16 half_z,
        void (*on_hit)(s16, s16),
        void (*on_tick)(s32, s16)
    );
} BhWaStateFnBridge;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhWaStateGfxCmd {
    u32 word0;          /* 0x00: Upper command word */
    u32 word1;          /* 0x04: Lower command word */
} BhWaStateGfxCmd;

/* 3D s16 vector matching gBhState_0020 / gBhState_0021 / gBhState_0022. */
typedef struct BhWaStateVec3s {
    s16 x;              /* 0x00: X component */
    s16 y;              /* 0x02: Y component */
    s16 z;              /* 0x04: Z component */
} BhWaStateVec3s;

/* 3-byte RGB color tuple loaded from gGameData_0286. */
typedef struct BhWaStateColorRgb {
    u8 r;               /* 0x00: Red channel */
    u8 g;               /* 0x01: Green channel */
    u8 b;               /* 0x02: Blue channel */
} BhWaStateColorRgb;

/* 0x18-byte building/gate instance record anchored at gBhState_0015. */
typedef struct BhWaStateBuilding {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 type_id;         /* 0x06: Building archetype index */
    u8 data_07;         /* 0x07: Auxiliary building byte */
    u32 flags;          /* 0x08: Building visibility/placement flags */
    u8 data_0c;         /* 0x0C: Auxiliary building byte */
    u8 state;           /* 0x0D: Quadrant / destruction state bitmask */
    u8 data_0e[0x07];   /* 0x0E..0x14: Intermediate building bytes */
    u8 anim_offset;     /* 0x15: Sliding gate wing open distance (0..0xBE) */
    u8 data_16[0x02];   /* 0x16..0x17: Trailing building bytes */
} BhWaStateBuilding;

/* Actor/vehicle/player record view accessed by targeting, damage, and projectile spawn routines. */
typedef struct BhWaStateActor {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    s16 yaw;            /* 0x06: Facing yaw angle */
    u8 data_08[0x04];   /* 0x08..0x0B: Intermediate actor bytes */
    s16 kind_0c;        /* 0x0C: Actor/vehicle category (-2 = vehicle) */
    u16 pitch_0e;       /* 0x0E: Pitch angle (player/vehicle) */
    u16 yaw_10;         /* 0x10: Heading angle (player/vehicle) */
    u8 data_12[0x08];   /* 0x12..0x19: Intermediate actor bytes */
    u8 state_1a;        /* 0x1A: Activity state or vehicle type index */
    u8 phase_1b;        /* 0x1B: Era/phase filter byte (0xFF = always valid) */
    u8 data_1c[0x04];   /* 0x1C..0x1F: Intermediate actor bytes */
    u32 flags_20;       /* 0x20: Actor status flags (bit 20 = untargetable) */
    u8 data_24[0x0C];   /* 0x24..0x2F: Intermediate actor bytes */
    f32 vel_x;          /* 0x30: World X velocity */
    f32 vel_y;          /* 0x34: World Y velocity */
    f32 vel_z;          /* 0x38: World Z velocity */
    u8 data_3c[0x1C];   /* 0x3C..0x57: Intermediate actor bytes */
    f32 speed_58;       /* 0x58: Forward speed magnitude */
} BhWaStateActor;

/* 0x70-byte vehicle spec record anchored at gArenaWork_0017. */
typedef struct BhWaStateVehicleSpec {
    u8 data_00[0x50];   /* 0x00..0x4F: Leading vehicle spec bytes */
    u8 launch_pitch_50; /* 0x50: Fixed launch elevation byte (0xFF = use vel_y) */
    u8 data_51[0x1F];   /* 0x51..0x6F: Trailing vehicle spec bytes */
} BhWaStateVehicleSpec;

/* Directional damage percentage table returned by AlienHarvesters_101. */
typedef struct BhWaStateDamageProfile {
    u8 data_00[0x0E];   /* 0x00..0x0D: Leading damage profile fields */
    s16 rear_pct;       /* 0x0E: Rear-aspect damage reduction percentage */
    s16 side_pct;       /* 0x10: Side-aspect damage reduction percentage */
    s16 front_pct;      /* 0x12: Front-aspect damage reduction percentage */
} BhWaStateDamageProfile;

/* 0x18-byte weapon/projectile spec record anchored at gGameData_0348. */
typedef struct BhWaStateWeaponSpec {
    u16 lifetime_00;    /* 0x00: Base projectile range/lifetime numerator */
    u8 data_02[0x06];   /* 0x02..0x07: Leading weapon spec bytes */
    u32 flags_08;       /* 0x08: Projectile behavior bitflags */
    u8 data_0c[0x02];   /* 0x0C..0x0D: Intermediate weapon bytes */
    s16 guided_mode_0e; /* 0x0E: Non-zero for guided/beam angle representation */
    u8 data_10[0x03];   /* 0x10..0x12: Intermediate weapon bytes */
    u8 step_rate_13;    /* 0x13: Speed/step divisor */
    u8 data_14[0x02];   /* 0x14..0x15: Intermediate weapon bytes */
    u8 spawn_param_16;  /* 0x16: Secondary effect/particle parameter */
    u8 data_17;         /* 0x17: Trailing weapon spec byte */
} BhWaStateWeaponSpec;

/* 0x30-byte active projectile slot anchored at gArenaWork_0721. */
typedef struct BhWaStateProjectile {
    f32 pos_x;          /* 0x00: World X position */
    f32 pos_y;          /* 0x04: World Y position */
    f32 pos_z;          /* 0x08: World Z position */
    f32 gravity_0c;     /* 0x0C: Gravity enable weight (0.0f or 1.0f) */
    union {
        struct {
            f32 vel_x;         /* 0x10: X velocity */
            f32 vel_y;         /* 0x14: Y velocity */
            f32 vel_z;         /* 0x18: Z velocity */
            s8 yaw_byte_1c;    /* 0x1C: Quantized yaw byte */
            s8 pitch_byte_1d;  /* 0x1D: Quantized pitch byte */
            u8 data_1e[0x02];  /* 0x1E..0x1F: Trailing ballistic motion bytes */
        } ballistic;
        struct {
            s16 yaw_10;        /* 0x10: Heading angle */
            s16 pitch_12;      /* 0x12: Elevation angle */
            s16 step_14;       /* 0x14: Guided step rate */
            s16 data_16;       /* 0x16: Auxiliary guided halfword */
            f32 vel_z;         /* 0x18: Cleared velocity slot */
            u8 data_1c[0x04];  /* 0x1C..0x1F: Trailing guided motion bytes */
        } guided;
    } motion;
    u32 weapon_type;    /* 0x20: Index into gGameData_0348 weapon table */
    u32 owner_addr;     /* 0x24: 32-bit guest address of spawning actor/building */
    s16 life_28;        /* 0x28: Remaining tick lifetime */
    s16 trail_idx_2a;   /* 0x2A: Allocated trail slot index or -1 */
    s16 fx_handle_2c;   /* 0x2C: Attached particle/FX handle */
    u8 aux_handle_2e;   /* 0x2E: Attached effect handle byte */
    u8 data_2f;         /* 0x2F: Trailing projectile byte */
} BhWaStateProjectile;

/* 0x24-byte projectile trail history slot anchored at gArenaWork_0723. */
typedef struct BhWaStateTrail {
    s16 pos_x[5];       /* 0x00..0x09: Trail X history samples */
    s16 pos_y[5];       /* 0x0A..0x13: Trail Y history samples */
    s16 pos_z[5];       /* 0x14..0x1D: Trail Z history samples */
    u8 state_1e;        /* 0x1E: Trail state byte */
    u8 flags_1f;        /* 0x1F: Trail active/mode flags */
    u32 owner_addr;     /* 0x20: 32-bit guest address of owning projectile */
} BhWaStateTrail;

#endif /* PLAYER_WEAPONS_AND_PROJECTILES_STATE_H */
