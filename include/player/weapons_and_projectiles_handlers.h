#ifndef PLAYER_WEAPONS_AND_PROJECTILES_HANDLERS_H
#define PLAYER_WEAPONS_AND_PROJECTILES_HANDLERS_H

#include "common.h"
#include "types/bh_structs.h"

/* F3DEX display list commands and vertex constants for beam tracer rendering (WeaponsAnd_073). */
#define BH_WH_GFX_SETOTHERMODE_L         0xB900031DU
#define BH_WH_GFX_RENDERMODE_TRACER      0x00407858U
#define BH_WH_GFX_SETOTHERMODE_H         0xBA001402U
#define BH_WH_GFX_SETCOMBINE_TRACER_W0   0xFCFFFFFFU
#define BH_WH_GFX_SETCOMBINE_TRACER_W1   0xFFFE793CU
#define BH_WH_GFX_CLR_GEOM_MODE          0xB6000000U
#define BH_WH_GEOM_FOG                   0x00010000U
#define BH_WH_GFX_RDPPIPESYNC            0xE7000000U
#define BH_WH_GFX_VTX_TRACER_3           0x04000C2FU
#define BH_WH_GFX_LINE3D                 0xB5000000U
#define BH_WH_LINE3D_0_TO_1              0x00000200U
#define BH_WH_LINE3D_1_TO_2              0x00020400U
#define BH_WH_TRACER_RAND_PCT_MOD        30
#define BH_WH_TRACER_PCT_DIVISOR         100.0f
#define BH_WH_TRACER_MID_RATIO           0.7
#define BH_WH_TRACER_START_R             0x6EU
#define BH_WH_TRACER_START_G             0xD2U
#define BH_WH_TRACER_MID_R               0xFFU
#define BH_WH_TRACER_MID_G               0xFFU
#define BH_WH_TRACER_MID_A               0x96U
#define BH_WH_TRACER_END_R               0x50U
#define BH_WH_TRACER_END_G               0x28U

/* Weapon definition bitflags stored in (BhWhWeaponDef.flags_08 >> 8). */
#define BH_WH_WPN_FLAG_ALLOW_UNDERWATER  0x000001U
#define BH_WH_WPN_FLAG_HITSCAN_A         0x000002U
#define BH_WH_WPN_FLAG_HITSCAN_B         0x000004U
#define BH_WH_WPN_FLAG_HITSCAN_MASK      (BH_WH_WPN_FLAG_HITSCAN_A | BH_WH_WPN_FLAG_HITSCAN_B)
#define BH_WH_WPN_FLAG_MULTI_RAY_OR_GRAV 0x000008U
#define BH_WH_WPN_FLAG_PLAY_HIT_SFX      0x000040U
#define BH_WH_WPN_FLAG_BEAM_EFFECT       0x000080U
#define BH_WH_WPN_FLAG_CLAMP_WATER_Y     0x000200U
#define BH_WH_WPN_FLAG_SKIP_IMPACT_FX    0x000400U
#define BH_WH_WPN_FLAG_SPREAD_FAN        0x000800U
#define BH_WH_WPN_FLAG_FIXED_RANGE       0x004000U
#define BH_WH_WPN_FLAG_SPAWN_MUZZLE_FX   0x008000U
#define BH_WH_WPN_FLAG_ON_FOOT_DUST      0x020000U
#define BH_WH_WPN_FLAG_SPECIAL_BEAM      0x040000U
#define BH_WH_WPN_FLAG_SPARK_RING        0x100000U
#define BH_WH_WPN_FLAG_PELLET_MASK       0x020000U

/* Weapon table indices in gGameData_0348. */
#define BH_WH_WPN_IDX_DEFAULT            0x00
#define BH_WH_WPN_IDX_SPREAD_ALT         0x02
#define BH_WH_WPN_IDX_HEAVY_15           0x0F
#define BH_WH_WPN_IDX_OVERRIDE_16        0x10
#define BH_WH_WPN_IDX_MULTI_RAY_20       0x14
#define BH_WH_WPN_IDX_LASER_32           0x20
#define BH_WH_WPN_IDX_LASER_33           0x21
#define BH_WH_WPN_IDX_LASER_34           0x22
#define BH_WH_WPN_IDX_LASER_35           0x23
#define BH_WH_WPN_IDX_SPECIAL_43         0x2B
#define BH_WH_WPN_IDX_EXPLOSIVE_56       0x38
#define BH_WH_WPN_IDX_SNIPER_70          0x46
#define BH_WH_WPN_IDX_HEAVY_90           0x5A
#define BH_WH_WPN_IDX_LASER_93           0x5D
#define BH_WH_WPN_IDX_SHRAPNEL_95        0x5F
#define BH_WH_WPN_IDX_SPARK_102          0x66
#define BH_WH_WPN_IDX_SPARK_104          0x68
#define BH_WH_WPN_IDX_ALPHA_CHAINGUN     0x69
#define BH_WH_WPN_IDX_EXPLOSIVE_112      0x70

/* Arena, actor, vehicle, trail, and hitbox constants. */
#define BH_WH_AMMO_INFINITE              (-0x8000)
#define BH_WH_ARENA_FLAG_WATER_BLOCKED   0x00010000
#define BH_WH_ARENA_FLAG_RAY_CLEAR_MASK  (~0x40)
#define BH_WH_PLAYER_COOLDOWN_CAP        0x1E
#define BH_WH_SFX_LOCAL_MAX              0x7E
#define BH_WH_RAY_DIST_MIN_SQ            100.0f
#define BH_WH_RAY_RANGE_CAP              0x0BB9U
#define BH_WH_RAY_RANGE_CAP_F            3000.0f
#define BH_WH_TRIG_SCALE                 32768.0
#define BH_WH_ANGLE_QUARTER_TURN         0x4000
#define BH_WH_ANGLE_HALF_TURN            0x8000
#define BH_WH_ANGLE_PITCH_COS_OFFSET     0x0FA0
#define BH_WH_ANGLE_PITCH_SIN_OFFSET     0x1770
#define BH_WH_GRAVITY_STEP_Y             3.0f
#define BH_WH_MAX_FALL_VEL_Y             100.0f
#define BH_WH_ALT_ARC_VEL_SCALE          2000.0f
#define BH_WH_BEAM_DIR_SCALE             127.0f
#define BH_WH_RUMBLE_HOLD_FRAMES         5
#define BH_WH_RUMBLE_STRENGTH_MAX        0xC8
#define BH_WH_RUMBLE_DECAY_BASE          0x64
#define BH_WH_RUMBLE_DECAY_CAP           0x50
#define BH_WH_SPREAD_RAYS_SMALL          5
#define BH_WH_SPREAD_RAYS_LARGE          9

#define BH_WH_ACTOR_LAST_INDEX           0xFE
#define BH_WH_ACTOR_FLAG_SHIELDED        0x00400000U
#define BH_WH_ACTOR_FLAG_WEAKSPOT_HIT    0x00800000U
#define BH_WH_ACTOR_TYPE_SPECIAL_MIN     0x1B
#define BH_WH_ACTOR_TYPE_SPECIAL_MAX     0x20
#define BH_WH_ATYPE_FLAG_ARMORED         0x40000000U
#define BH_WH_ATYPE_IDX_ONE              1
#define BH_WH_ATYPE_IDX_TWO              2
#define BH_WH_ATYPE_IDX_EIGHTEEN         0x12
#define BH_WH_ERA_SIBERIA_OR_FIVE        5
#define BH_WH_VEH_FLAG_ACTIVE            0x40U
#define BH_WH_COL_SHAPE_MASK             0x0FU
#define BH_WH_COL_SHAPE_BOX_HEIGHT       2
#define BH_WH_COL_FLAG_OFFSET_Y          0x10U
#define BH_WH_TRAIL_RING_LEN             0x32
#define BH_WH_TRAIL_SLOT_COUNT           0x0F
#define BH_WH_TRAIL_HIST_LEN             5
#define BH_WH_TRAIL_FLAG_FADING          0x0001U
#define BH_WH_TRAIL_FLAG_ACTIVE          0x0002U
#define BH_WH_TRAIL_FLAG_MASK            0x0003U
#define BH_WH_HITBOX_SLOT_LAST           0x18
#define BH_WH_HITBOX_KIND_SHIELD_SKIP    0x0A
#define BH_WH_HITBOX_KIND_PASS_THROUGH   0x0D
#define BH_WH_SHRAPNEL_COUNT             8
#define BH_WH_SHRAPNEL_SPEED             100.0
#define BH_WH_NONE                       (-1)

/* Projectile and weapon type IDs used across firing and impact handlers. */
typedef enum BhWhProjectileId {
    BH_WH_PROJ_SPREAD_PRIMARY  = 0x02,
    BH_WH_PROJ_ACID_A          = 0x0B,
    BH_WH_PROJ_ENERGY_C        = 0x0C,
    BH_WH_PROJ_BEAM_ORANGE_A   = 0x0D,
    BH_WH_PROJ_BEAM_ORANGE_B   = 0x0E,
    BH_WH_PROJ_BEAM_YELLOW_A   = 0x0F,
    BH_WH_PROJ_BEAM_YELLOW_B   = 0x10,
    BH_WH_PROJ_HIT_SPARK_12    = 0x12,
    BH_WH_PROJ_ENERGY_14       = 0x14,
    BH_WH_PROJ_BLAST_SMALL_15  = 0x15,
    BH_WH_PROJ_BLAST_SMALL_16  = 0x16,
    BH_WH_PROJ_BLAST_SMALL_17  = 0x17,
    BH_WH_PROJ_BLAST_SMALL_18  = 0x18,
    BH_WH_PROJ_BLAST_LARGE_19  = 0x19,
    BH_WH_PROJ_CRATER_1A       = 0x1A,
    BH_WH_PROJ_SHOCKWAVE_1D    = 0x1D,
    BH_WH_PROJ_SHOCKWAVE_1F    = 0x1F,
    BH_WH_PROJ_FLASH_RED_20    = 0x20,
    BH_WH_PROJ_FLASH_GREEN_21  = 0x21,
    BH_WH_PROJ_FLASH_BLUE_22   = 0x22,
    BH_WH_PROJ_FLASH_WHITE_23  = 0x23,
    BH_WH_PROJ_FLAME_24        = 0x24,
    BH_WH_PROJ_BLAST_LARGE_25  = 0x25,
    BH_WH_PROJ_BLAST_LARGE_26  = 0x26,
    BH_WH_PROJ_BLAST_LARGE_27  = 0x27,
    BH_WH_PROJ_BLAST_LARGE_28  = 0x28,
    BH_WH_PROJ_BLAST_LARGE_29  = 0x29,
    BH_WH_PROJ_ENERGY_2A       = 0x2A,
    BH_WH_PROJ_HOMING_2B       = 0x2B,
    BH_WH_PROJ_BLAST_SMALL_2E  = 0x2E,
    BH_WH_PROJ_BLAST_LARGE_2F  = 0x2F,
    BH_WH_PROJ_BLAST_LARGE_30  = 0x30,
    BH_WH_PROJ_BLAST_SMALL_31  = 0x31,
    BH_WH_PROJ_BLAST_LARGE_32  = 0x32,
    BH_WH_PROJ_BLAST_LARGE_33  = 0x33,
    BH_WH_PROJ_BLAST_SMALL_34  = 0x34,
    BH_WH_PROJ_BLAST_LARGE_35  = 0x35,
    BH_WH_PROJ_MORTAR_39       = 0x39,
    BH_WH_PROJ_FLASH_WHITE_4A  = 0x4A,
    BH_WH_PROJ_PING_4B         = 0x4B,
    BH_WH_PROJ_FLARE_4F        = 0x4F,
    BH_WH_PROJ_PLASMA_54       = 0x54,
    BH_WH_PROJ_PLASMA_55       = 0x55,
    BH_WH_PROJ_PLASMA_56       = 0x56,
    BH_WH_PROJ_PLASMA_57       = 0x57,
    BH_WH_PROJ_GREEN_SPORE_59  = 0x59,
    BH_WH_PROJ_BLAST_MED_5B    = 0x5B,
    BH_WH_PROJ_BLAST_MED_5C    = 0x5C,
    BH_WH_PROJ_FLASH_PURPLE_5D = 0x5D,
    BH_WH_PROJ_BLAST_MED_5E    = 0x5E,
    BH_WH_PROJ_FLASH_CYAN_5F   = 0x5F,
    BH_WH_PROJ_ACID_60         = 0x60,
    BH_WH_PROJ_SHELL_61        = 0x61,
    BH_WH_PROJ_BEAM_RED_62     = 0x62,
    BH_WH_PROJ_ACID_63         = 0x63,
    BH_WH_PROJ_SHELL_64        = 0x64,
    BH_WH_PROJ_AMBER_SPORE_65  = 0x65,
    BH_WH_PROJ_CLUSTER_66      = 0x66,
    BH_WH_PROJ_SUN_LASER_67    = 0x67,
    BH_WH_PROJ_FLASH_ROSE_68   = 0x68,
    BH_WH_PROJ_SPREAD_ALT_6A   = 0x6A,
    BH_WH_PROJ_MELEE_PLAYER_6B = 0x6B,
    BH_WH_PROJ_SHELL_6D        = 0x6D,
    BH_WH_PROJ_MELEE_VEH_6E    = 0x6E,
    BH_WH_PROJ_BLAST_MED_6F    = 0x6F,
    BH_WH_PROJ_FLASH_WHITE_HI  = 0x1000
} BhWhProjectileId;

/* Raycast collision hit kinds stored in gArenaWork_0726.hit_kind. */
typedef enum BhWhHitResultKind {
    BH_WH_HIT_WALL       = 2,
    BH_WH_HIT_BUILDING   = 3,
    BH_WH_HIT_ACTOR      = 5,
    BH_WH_HIT_SHIELD_A   = 6,
    BH_WH_HIT_VEHICLE    = 7,
    BH_WH_HIT_WEAKSPOT   = 8,
    BH_WH_HIT_TERRAIN    = 9,
    BH_WH_HIT_NONE       = 10,
    BH_WH_HIT_PARTICLE   = 13,
    BH_WH_HIT_SHIELD_B   = 14
} BhWhHitResultKind;

/* Union for converting between 32-bit guest virtual addresses and host pointers without casts. */
typedef union BhWhAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
} BhWhAddrConv;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0266. */
typedef struct BhWhGfxCmd {
    u32 w0;             /* 0x00: Upper F3DEX command word */
    u32 w1;             /* 0x04: Lower F3DEX command word */
} BhWhGfxCmd;

/* 16-byte N64 vertex record emitted into gBhState_0040. */
typedef struct BhWhVtx {
    s16 x;              /* 0x00: World X position */
    s16 y;              /* 0x02: World Y position */
    s16 z;              /* 0x04: World Z position */
    u16 flag;           /* 0x06: Vertex flag */
    s16 s;              /* 0x08: Texture S coordinate */
    s16 t;              /* 0x0A: Texture T coordinate */
    u8 r;               /* 0x0C: Red color component */
    u8 g;               /* 0x0D: Green color component */
    u8 b;               /* 0x0E: Blue color component */
    u8 a;               /* 0x0F: Alpha component */
} BhWhVtx;

/* 0x50-byte actor slot record anchored at gBhState_0007 (tail at gBhState_0443). */
typedef struct BhWhActor {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    s16 yaw_06;         /* 0x06: Facing yaw angle */
    u8 data_08[0x12];   /* 0x08..0x19: Leading physics and animation fields */
    u8 type_id;         /* 0x1A: Actor or vehicle archetype index */
    u8 data_1B[0x03];   /* 0x1B..0x1D: Auxiliary actor state bytes */
    s16 fire_cooldown;  /* 0x1E: Weapon fire cooldown timer */
    u32 flags_20;       /* 0x20: Active and damage state bitmask */
    u8 data_24[0x2C];   /* 0x24..0x4F: Trailing actor state fields */
} BhWhActor;

/* 0x5C-byte vehicle slot record anchored at gBhState_0011. */
typedef struct BhWhVehicleSlot {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    s16 yaw_06;         /* 0x06: Facing yaw angle */
    u8 data_08[0x12];   /* 0x08..0x19: Leading vehicle state bytes */
    u8 type_id;         /* 0x1A: Vehicle archetype index */
    u8 data_1B[0x03];   /* 0x1B..0x1D: Auxiliary vehicle state bytes */
    s16 fire_cooldown;  /* 0x1E: Weapon fire cooldown timer */
    u32 flags_20;       /* 0x20: Vehicle status flags */
    u8 data_24[0x38];   /* 0x24..0x5B: Trailing vehicle physics fields */
} BhWhVehicleSlot;

/* 0x70-byte vehicle archetype entry anchored at gArenaWork_0017. */
typedef struct BhWhVehicleType {
    u8 data_00[0x08];       /* 0x00..0x07: Leading vehicle archetype bytes */
    s32 col_dist_limit;     /* 0x08: Manhattan collision distance threshold */
    u8 data_0C[0x0A];       /* 0x0C..0x15: Auxiliary geometry fields */
    u8 col_flags_16;        /* 0x16: Collision shape flags */
    u8 data_17[0x05];       /* 0x17..0x1B: Auxiliary vehicle type bytes */
    s32 weapon_slot_primary;/* 0x1C: Primary weapon slot (low s16 = fire id) */
    u8 data_20[0x08];       /* 0x20..0x27: Primary muzzle/anim metadata */
    s32 weapon_slot_alt;    /* 0x28: Alternate weapon slot (low s16 = fire id) */
    u8 data_2C[0x0C];       /* 0x2C..0x37: Alternate muzzle/anim metadata */
    s16 col_height_38;      /* 0x38: Vertical collision height */
    u8 data_3A[0x36];       /* 0x3A..0x6F: Trailing vehicle archetype bytes */
} BhWhVehicleType;

/* 0x68-byte actor archetype entry anchored at gArenaWork_0010. */
typedef struct BhWhActorType {
    u8 data_00[0x08];   /* 0x00..0x07: Leading actor archetype bytes */
    s32 col_dist_limit; /* 0x08: Manhattan collision distance threshold */
    u8 data_0C[0x0A];   /* 0x0C..0x15: Auxiliary geometry fields */
    u8 col_flags_16;    /* 0x16: Collision shape flags */
    u8 data_17[0x21];   /* 0x17..0x37: Auxiliary actor archetype fields */
    s16 col_height_38;  /* 0x38: Vertical collision height */
    u8 data_3A[0x1A];   /* 0x3A..0x53: Trailing physics/render descriptors */
    u32 flags_54;       /* 0x54: Archetype combat/armor flags */
    u8 data_58[0x02];   /* 0x58..0x59: Auxiliary combat bytes */
    s8 weakspot_idx;    /* 0x5A: Index into gGameData_0365 (-1 if none) */
    u8 data_5B[0x0D];   /* 0x5B..0x67: Trailing archetype bytes */
} BhWhActorType;

/* 0x0C-byte actor weakspot descriptor anchored at gGameData_0365. */
typedef struct BhWhWeakspotDef {
    s16 off_x;          /* 0x00: Local X offset */
    s16 off_y;          /* 0x02: Local Y offset */
    s16 off_z;          /* 0x04: Local Z offset */
    s16 radius;         /* 0x06: Weakspot sphere radius */
    s16 damage_scale;   /* 0x08: Fixed-point damage multiplier (>> 8) */
    s16 slot_0A;        /* 0x0A: Auxiliary weakspot field */
} BhWhWeakspotDef;

/* 0x3C-byte player aiming/lock-on state pointed to by gBhState_0214. */
typedef struct BhWhPlayerStats {
    u8 data_00[0x36];       /* 0x00..0x35: Leading player status fields */
    s16 aim_yaw;            /* 0x36: Manual turret aim yaw offset */
    u32 lock_target_addr;   /* 0x38: Guest pointer to locked target actor */
} BhWhPlayerStats;

/* 0x18-byte weapon/projectile definition entry anchored at gGameData_0348. */
typedef struct BhWhWeaponDef {
    u16 range_00;       /* 0x00: Effective raycast/shot range */
    s16 damage_02;      /* 0x02: Base damage value */
    s16 radius_04;      /* 0x04: Splash or blast radius */
    s16 impact_force_06;/* 0x06: Knockback / hit impulse */
    u32 flags_08;       /* 0x08: Weapon behavior bitflags */
    s16 sfx_id_0C;      /* 0x0C: Firing sound effect ID */
    s16 homing_turn_0E; /* 0x0E: Homing turn rate (0 = unguided) */
    s16 spread_10;      /* 0x10: Random spread jitter magnitude */
    u8 pitch_slew_12;   /* 0x12: Homing vertical speed slew step */
    u8 speed_13;        /* 0x13: Projectile travel speed */
    u8 cooldown_14;     /* 0x14: Post-shot cooldown ticks */
    u8 aux_param_15;    /* 0x15: Auxiliary weapon parameter */
    u8 data_16[0x02];   /* 0x16..0x17: Trailing weapon bytes */
} BhWhWeaponDef;

/* 0x18-byte building instance record anchored at gBhState_0015. */
typedef struct BhWhBuildingSlot {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 data_06[0x12];   /* 0x06..0x17: Remaining building fields */
} BhWhBuildingSlot;

/* 0x14-byte raycast hit result record at gArenaWork_0726 and gArenaWork_0582. */
typedef struct BhWhRaycastHit {
    s16 hit_x;          /* 0x00: World X hit coordinate */
    s16 hit_y;          /* 0x02: World Y hit coordinate */
    s16 hit_z;          /* 0x04: World Z hit coordinate */
    s16 slot_06;        /* 0x06: Auxiliary hit halfword */
    s32 hit_kind;       /* 0x08: Hit category (BhWhHitResultKind) */
    u32 hit_entity_addr;/* 0x0C: Guest pointer (hi) or s16 index (low 16 bits) */
    u8 surface_tag;     /* 0x10: Surface / material identifier */
    u8 data_11[0x03];   /* 0x11..0x13: Trailing hit bytes */
} BhWhRaycastHit;

/* 0x30-byte active projectile slot anchored at gArenaWork_0721. */
typedef struct BhWhProjectile {
    f32 pos_x;          /* 0x00: Current X position */
    f32 pos_y;          /* 0x04: Current Y position */
    f32 pos_z;          /* 0x08: Current Z position */
    f32 ramp_scale;     /* 0x0C: Launch velocity ramp scale (0..1) */
    union {
        struct {
            s16 yaw;            /* 0x10: Homing yaw angle */
            s16 vel_y;          /* 0x12: Homing vertical speed */
            s16 speed;          /* 0x14: Homing horizontal speed */
            s16 slot_16;        /* 0x16: Reserved homing halfword */
            u32 target_addr;    /* 0x18: Guest pointer to homing target actor */
        } homing;
        struct {
            f32 vel_x;          /* 0x10: Linear X velocity */
            f32 vel_y;          /* 0x14: Linear Y velocity */
            f32 vel_z;          /* 0x18: Linear Z velocity */
        } linear;
    } motion;
    u32 data_1C;        /* 0x1C: Auxiliary projectile word */
    s32 weapon_id;      /* 0x20: Weapon / projectile type ID */
    u32 owner_addr;     /* 0x24: Guest pointer to firing actor */
    s16 life_timer;     /* 0x28: Remaining lifetime ticks */
    u8 data_2A[0x06];   /* 0x2A..0x2F: Trail index and auxiliary bytes */
} BhWhProjectile;

/* 0x24-byte projectile trail history slot anchored at gArenaWork_0723 (tail at gArenaWork_0725). */
typedef struct BhWhTrailSlot {
    s16 pos_x[BH_WH_TRAIL_HIST_LEN]; /* 0x00..0x09: X history ring */
    s16 pos_y[BH_WH_TRAIL_HIST_LEN]; /* 0x0A..0x13: Y history ring */
    s16 pos_z[BH_WH_TRAIL_HIST_LEN]; /* 0x14..0x1D: Z history ring */
    u16 life_and_flags;              /* 0x1E..0x1F: Bits 0..1 flags, bits 2..15 timer */
    u32 proj_addr;                   /* 0x20..0x23: Guest pointer to owning projectile */
} BhWhTrailSlot;

/* 0x08-byte weapon cooldown record between gArenaWork_0733 and gArenaWork_0734. */
typedef struct BhWhCooldownSlot {
    u8 data_00[0x06];   /* 0x00..0x05: Leading cooldown slot bytes */
    s16 timer_06;       /* 0x06: Remaining cooldown frames */
} BhWhCooldownSlot;

/* 0x30-byte registered world hitbox slot anchored at gArenaWork_0738 (tail at gArenaWork_0743). */
typedef struct BhWhHitboxSlot {
    s32 pos_x_fixed;    /* 0x00: X coordinate << 16 */
    s32 pos_y_fixed;    /* 0x04: Y coordinate << 16 */
    s32 pos_z_fixed;    /* 0x08: Z coordinate << 16 */
    s32 vel_x;          /* 0x0C: X velocity */
    s32 vel_y;          /* 0x10: Y velocity */
    s32 vel_z;          /* 0x14: Z velocity */
    s16 half_x;         /* 0x18: X half-extent */
    s16 half_y;         /* 0x1A: Y half-extent */
    s16 half_z;         /* 0x1C: Z half-extent */
    u16 hitbox_id;      /* 0x1E: Identifier tag */
    u32 on_hit_addr;    /* 0x20: Guest pointer to hit callback */
    u32 on_tick_addr;   /* 0x24: Guest pointer to tick callback */
    u32 timestamp;      /* 0x28: Allocation frame stamp (gBhState_0017) */
    u8 kind;            /* 0x2C: Hitbox category (0 = free) */
    u8 data_2D[0x03];   /* 0x2D..0x2F: Trailing alignment bytes */
} BhWhHitboxSlot;

/* Adapter typedefs for binary functions whose bh_prototypes.h declarations are simplified. */
typedef BhWhVehicleType *(*BhWhLookupVehTypeFn)(s16 *actor_words);
typedef void *(*BhWhSpawnProjFn)(
    s16 *base_pos,
    const void *weapon_def,
    s16 off_x,
    s16 off_y,
    s16 off_z,
    f32 vel_x,
    f32 vel_y,
    f32 vel_z
);
typedef void (*BhWhFireVec3sFn)(s16 *actor_words, s32 weapon_slot, const Vec3s *target_pos);
typedef void (*BhWhFireVec3sOwnerFn)(s16 *actor_words, s32 weapon_slot, const Vec3s *target_pos, void *owner_ptr);
typedef void (*BhWhFireTrailFn)(s16 *actor_words, s32 weapon_slot, s32 trail_offset);
typedef s32 (*BhWhRegisterHitboxFn)(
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

#endif /* PLAYER_WEAPONS_AND_PROJECTILES_HANDLERS_H */
