#ifndef PLAYER_WEAPONS_AND_PROJECTILES_UPDATE_H
#define PLAYER_WEAPONS_AND_PROJECTILES_UPDATE_H

#include "common.h"

/* Projectile, blast, and spark pool capacities. */
#define BH_WA_UPD_PROJ_POOL_CAP        64
#define BH_WA_UPD_OWNER_SLOT_CAP       16
#define BH_WA_UPD_SPARK_POOL_CAP       8
#define BH_WA_UPD_ACTOR_SCAN_MAX_IDX   0xFE
#define BH_WA_UPD_BLDG_SCAN_MAX_IDX    0xFE
#define BH_WA_UPD_TRAIL_MAX_IDX        0x17
#define BH_WA_UPD_TRAIL_SEG_MAX_IDX    0x16

/* Sentinel values and bitmasks. */
#define BH_WA_UPD_OWNER_NONE           (-1)
#define BH_WA_UPD_ACTOR_GROUP_ANY      0xFFU
#define BH_WA_UPD_ACTOR_DETACH_STATE   (-2)
#define BH_WA_UPD_TRAIL_SENTINEL       0x7FFF
#define BH_WA_UPD_BYTE_MASK            0xFF
#define BH_WA_UPD_HALFWORD_MASK        0xFFFF
#define BH_WA_UPD_PHYS_ADDR_MASK       0x1FFFFFFFU
#define BH_WA_UPD_MTX_SIZE_BYTES       0x40
#define BH_WA_UPD_BEAM_VTX_BYTES       0x40U
#define BH_WA_UPD_TRAIL_VTX_BYTES      0x180U

/* Game mode, era, and player state constants. */
#define BH_WA_UPD_GAME_STATE_PLAYING   1
#define BH_WA_UPD_GAME_STATE_3         3
#define BH_WA_UPD_GAME_STATE_B         0x0B
#define BH_WA_UPD_GAME_STATE_DEAD      0x0C
#define BH_WA_UPD_ERA_JAVA             1
#define BH_WA_UPD_ERA_SIBERIA          2
#define BH_WA_UPD_ERA_COMET            4
#define BH_WA_UPD_ERA_STATE_5          5

/* Vehicle and actor type identifiers. */
#define BH_WA_UPD_TYPE_ON_FOOT         0
#define BH_WA_UPD_TYPE_SCUD_BOSS       0x0D
#define BH_WA_UPD_TYPE_CIVILIAN        0x12

/* Vehicle flags (BhWaUpdVehicleSlot.flags_20) and arena flags. */
#define BH_WA_UPD_VEH_FLAG_CRASHING    0x0002U
#define BH_WA_UPD_VEH_FLAG_NO_SCUD     0x0010U
#define BH_WA_UPD_VEH_FLAG_TARGETABLE  0x0040U
#define BH_WA_UPD_VEH_FLAG_INVULN      0x0080U
#define BH_WA_UPD_VEH_FLAG_EXPLODE_FX  0x0400U
#define BH_WA_UPD_VEH_FLAG_HIT_FLASH   0x2000U
#define BH_WA_UPD_VEH_FLAG_ACTIVE      0x8000U
#define BH_WA_UPD_ARENA_FLAG_TRAIL     0x0040
#define BH_WA_UPD_ARENA_FLAG_TUMBLE    0x0800
#define BH_WA_UPD_PLAYER_FLAG_DMG_AMP  0x40U
#define BH_WA_UPD_PLAYER_FLAG_SHIELD   0x04
#define BH_WA_UPD_SHIELD_MAX           0xC8
#define BH_WA_UPD_SHIELD_OVERFLOW      0x190
#define BH_WA_UPD_SHIELD_ACTIVE_MIN    0xC9
#define BH_WA_UPD_RUMBLE_HOLD_FRAMES   0x0A
#define BH_WA_UPD_RUMBLE_DECAY_STEP    0x14
#define BH_WA_UPD_HIT_INDICATOR_TICKS  8
#define BH_WA_UPD_DISEMBARK_COOLDOWN   0x0A
#define BH_WA_UPD_MAX_DAMAGE           0x7FFF

/* Weapon table flags (BhWaUpdWeaponEntry.flags_08 >> 8) and render kinds. */
#define BH_WA_UPD_WPN_FLAG_M89         0x1000
#define BH_WA_UPD_WPN_FLAG_SMOKE       0x10000
#define BH_WA_UPD_WPN_FLAG_HUD139      0x400000
#define BH_WA_UPD_RENDER_BEAM_RIBBON   0x80U
#define BH_WA_UPD_BEAM_TABLE_BASE_ID   0x54

/* Weapon IDs dispatched by WeaponsAnd_050 and WeaponsAnd_058. */
typedef enum BhWaUpdWeaponType {
    BH_WA_UPD_WPN_0C            = 0x0C,
    BH_WA_UPD_WPN_1D            = 0x1D,
    BH_WA_UPD_WPN_2A            = 0x2A,
    BH_WA_UPD_WPN_SMOKE_ALT     = 0x5B,
    BH_WA_UPD_WPN_BEAM_5C       = 0x5C,
    BH_WA_UPD_WPN_BEAM_5D       = 0x5D,
    BH_WA_UPD_WPN_BEAM_5E       = 0x5E,
    BH_WA_UPD_WPN_BEAM_5F       = 0x5F,
    BH_WA_UPD_WPN_BEAM_60       = 0x60,
    BH_WA_UPD_WPN_BEAM_61       = 0x61,
    BH_WA_UPD_WPN_BEAM_63       = 0x63,
    BH_WA_UPD_WPN_BEAM_66       = 0x66,
    BH_WA_UPD_WPN_BEAM_68       = 0x68,
    BH_WA_UPD_WPN_BEAM_6C       = 0x6C,
    BH_WA_UPD_WPN_BEAM_6F       = 0x6F
} BhWaUpdWeaponType;

/* Blast, line-of-sight, and prop damage constants. */
#define BH_WA_UPD_LOS_QUARTER_DMG      3
#define BH_WA_UPD_LOS_BLOCKED          8
#define BH_WA_UPD_SPECIAL_DMG_10001    0x2711
#define BH_WA_UPD_DESTROY_PROP_DMG     0x10001
#define BH_WA_UPD_DEFAULT_BLAST_RADIUS 0x100
#define BH_WA_UPD_SPARK_INIT_TIMER     4
#define BH_WA_UPD_EXPLOSION_FX_ID      0x185
#define BH_WA_UPD_EXPLOSION_FX_SCALE   0.25f

/* F3DEX RSP/RDP display list commands emitted by WeaponsAnd_058. */
#define BH_WA_UPD_GFX_VTX_BEAM         0x0400103FU
#define BH_WA_UPD_GFX_VTX_TRAIL        0x0400617FU
#define BH_WA_UPD_GFX_MTX_NOPUSH       0x01020040U
#define BH_WA_UPD_GFX_MTX_PUSH         0x01040040U
#define BH_WA_UPD_GFX_DL               0x06000000U
#define BH_WA_UPD_GFX_QUAD_LINE        0xB5000000U
#define BH_WA_UPD_GFX_QUAD_BEAM_A      0x0004060DU
#define BH_WA_UPD_GFX_QUAD_BEAM_B      0x00000204U
#define BH_WA_UPD_GFX_CLR_GEOM         0xB6000000U
#define BH_WA_UPD_GFX_SET_GEOM         0xB7000000U
#define BH_WA_UPD_GFX_SET_OTHER_LO     0xB900031DU
#define BH_WA_UPD_GFX_SET_OTHER_LO_ALT 0xB9000002U
#define BH_WA_UPD_GFX_SET_OTHER_HI     0xBA000E02U
#define BH_WA_UPD_GFX_SET_OTHER_HI_ALT 0xBA001402U
#define BH_WA_UPD_GFX_TEXTURE          0xBB000000U
#define BH_WA_UPD_GFX_POP_MTX          0xBD000000U
#define BH_WA_UPD_GFX_RDPPIPESYNC      0xE7000000U
#define BH_WA_UPD_GFX_SETPRIMCOLOR     0xFA000000U
#define BH_WA_UPD_GFX_SETCOMBINE       0xFCFFFFFFU

#define BH_WA_UPD_COMBINE_PROJ_MAIN    0xFFFE7838U
#define BH_WA_UPD_COMBINE_PROJ_ALT     0xFFFE793CU
#define BH_WA_UPD_COMBINE_SPARKS       0xFFFDF6FBU
#define BH_WA_UPD_OTHER_LO_PROJ_MAIN   0xC8112078U
#define BH_WA_UPD_OTHER_LO_PROJ_ALT    0x00407858U
#define BH_WA_UPD_OTHER_LO_END         0xC8442478U
#define BH_WA_UPD_OTHER_HI_Z_NONE      0x00008000U
#define BH_WA_UPD_OTHER_HI_ALT_VAL     0x00100000U
#define BH_WA_UPD_GEOM_CLR_LIGHTING    0x00010000U
#define BH_WA_UPD_GEOM_SET_END         0x00030000U
#define BH_WA_UPD_TEXTURE_RESET        0x80008000U
#define BH_WA_UPD_QUARTER_TURN         0x4000

/* Union for converting between 32-bit guest addresses and host pointers without casts. */
typedef union BhWaUpdAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
} BhWaUpdAddrConv;

/* Union for invoking functions whose bh_prototypes.h declarations omit parameters. */
typedef union BhWaUpdFnBridge {
    void (*void_fn)(void);
    void (*harvester141_fn)(void *player_stats, s32 mode);
} BhWaUpdFnBridge;

/* 3-axis signed 16-bit vector (0x06 bytes). */
typedef struct BhWaUpdVec3s {
    s16 x;
    s16 y;
    s16 z;
} BhWaUpdVec3s;

/* 8-byte RSP/RDP display list command pair. */
typedef struct BhWaUpdGfxCmd {
    u32 w0;
    u32 w1;
} BhWaUpdGfxCmd;

/* 16-byte N64 vertex record emitted into gBhState_0040. */
typedef struct BhWaUpdVtx {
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
} BhWaUpdVtx;

/* Linear velocity view of projectile motion bytes 0x10..0x1B. */
typedef struct BhWaUpdProjVel {
    f32 x;
    f32 y;
    f32 z;
} BhWaUpdProjVel;

/* Directional/euler view of projectile motion bytes 0x10..0x1B. */
typedef struct BhWaUpdProjDir {
    s16 x;
    s16 y;
    s16 z;
    s16 data_16[3];
} BhWaUpdProjDir;

/* Overlaid motion payload inside BhWaUpdProjSlot (0x0C bytes). */
typedef union BhWaUpdProjMotion {
    BhWaUpdProjVel vel;
    BhWaUpdProjDir dir;
} BhWaUpdProjMotion;

/* 0x30-byte active projectile slot in gArenaWork_0721 (64 entries). */
typedef struct BhWaUpdProjSlot {
    f32 pos_x;                  /* 0x00: World X coordinate */
    f32 pos_y;                  /* 0x04: World Y coordinate */
    f32 pos_z;                  /* 0x08: World Z coordinate */
    s32 data_0C;                /* 0x0C: Auxiliary projectile word */
    BhWaUpdProjMotion motion;   /* 0x10..0x1B: Velocity or directional vector */
    u8 rot_x_1C;                /* 0x1C: Quantized pitch rotation */
    u8 rot_y_1D;                /* 0x1D: Quantized yaw rotation */
    u8 data_1E[2];              /* 0x1E..0x1F: Auxiliary rotation/state bytes */
    s32 weapon_type;            /* 0x20: Weapon index into gGameData_0348 */
    s32 data_24;                /* 0x24: Lifetime/timer word */
    s16 data_28;                /* 0x28: Auxiliary state halfword */
    s16 owner_slot;             /* 0x2A: Index into gArenaWork_0723 owner slots (-1 if none) */
    s16 fx_id;                  /* 0x2C: Attached beam/HUD effect handle */
    u8 emitter_param;           /* 0x2E: Particle/emitter parameter byte */
    u8 data_2F;                 /* 0x2F: Trailing alignment byte */
} BhWaUpdProjSlot;

/* 0x24-byte projectile owner tracking slot in gArenaWork_0723 (16 entries). */
typedef struct BhWaUpdOwnerSlot {
    u8 data_00[0x1F];           /* 0x00..0x1E: Leading owner tracking fields */
    u8 flags_1F;                /* 0x1F: Bit 0 set on despawn, bits 0..1 cleared on init */
    u32 proj_ptr_20;            /* 0x20: 32-bit guest pointer to swapped BhWaUpdProjSlot */
} BhWaUpdOwnerSlot;

/* 0x18-byte weapon definition entry in gGameData_0348. */
typedef struct BhWaUpdWeaponEntry {
    u8 data_00[8];              /* 0x00..0x07: Leading weapon parameters */
    s32 flags_08;               /* 0x08..0x0B: Upper 24 bits = flags (>> 8), low byte = light */
    u8 data_0C[2];              /* 0x0C..0x0D: Intermediate weapon bytes */
    s16 is_ballistic_0E;        /* 0x0E: Non-zero if projectile orients along velocity dir */
    u8 data_10[6];              /* 0x10..0x15: Intermediate weapon bytes */
    u8 render_kind_16;          /* 0x16: Display-list index or 0x80 for beam ribbon */
    u8 data_17;                 /* 0x17: Trailing weapon byte */
} BhWaUpdWeaponEntry;

/* 0x0B-byte beam ribbon vertex color entry in gGameData_0291 (indexed by weapon_type - 0x54). */
typedef struct BhWaUpdBeamColor {
    u8 tip_r;                   /* 0x00: Tip vertex red channel */
    u8 tip_g;                   /* 0x01: Tip vertex green channel */
    u8 tip_b;                   /* 0x02: Tip vertex blue channel */
    u8 data_03[3];              /* 0x03..0x05: Intermediate color bytes */
    u8 base_r;                  /* 0x06: Base vertex red channel */
    u8 base_g;                  /* 0x07: Base vertex green channel */
    u8 base_b;                  /* 0x08: Base vertex blue channel */
    u8 base_a;                  /* 0x09: Base vertex alpha channel */
    u8 mid_a;                   /* 0x0A: Ribbon fade alpha channel */
} BhWaUpdBeamColor;

/* 3-byte point-light tint entry in gGameData_0293. */
typedef struct BhWaUpdLightColor {
    u8 r;
    u8 g;
    u8 b;
} BhWaUpdLightColor;

/* 0x5C-byte vehicle/player slot in gBhState_0011. */
typedef struct BhWaUpdVehicleSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 yaw;                    /* 0x06: Heading angle */
    s16 slot_08;                /* 0x08: Roll/tilt state halfword */
    s16 pitch_0A;               /* 0x0A: Pitch state halfword */
    s16 slot_0C;                /* 0x0C: Detach state halfword */
    u8 data_0E[0x0C];           /* 0x0E..0x19: Intermediate vehicle fields */
    u8 type_id;                 /* 0x1A: Vehicle archetype index into gArenaWork_0017 */
    u8 slot_1B;                 /* 0x1B: Auxiliary status byte */
    s16 health_1C;              /* 0x1C: Current hull/health points */
    u8 data_1E[2];              /* 0x1E..0x1F: Intermediate vehicle bytes */
    u16 flags_20;               /* 0x20: Active/invuln/explosion status bitmask */
    s16 rot_22;                 /* 0x22: Tumble angular velocity X */
    s16 rot_24;                 /* 0x24: Tumble angular velocity Y */
    s16 rot_26;                 /* 0x26: Tumble angular velocity Z */
    u8 data_28[0x14];           /* 0x28..0x3B: Intermediate vehicle fields */
    s16 timer_3C;               /* 0x3C: Fuel or crash countdown timer */
    u8 data_3E[0x1E];           /* 0x3E..0x5B: Trailing vehicle fields */
} BhWaUpdVehicleSlot;

/* 0x70-byte vehicle archetype entry in gArenaWork_0017. */
typedef struct BhWaUpdVehicleType {
    u8 data_00[0x32];           /* 0x00..0x31: Leading archetype fields */
    u16 mass_32;                /* 0x32: Knockback mass divisor */
    s16 dim_34;                 /* 0x34: X bounding span */
    s16 radius_36;              /* 0x36: Explosion/effect radius scale */
    s16 aim_height_38;          /* 0x38: Line-of-sight target Y offset */
    u8 data_3A[0x36];           /* 0x3A..0x6F: Trailing archetype fields */
} BhWaUpdVehicleType;

/* 0x50-byte actor slot in gBhState_0007..gBhState_0443. */
typedef struct BhWaUpdActorSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 data_06[6];              /* 0x06..0x0B: Intermediate actor bytes */
    s16 state_0C;               /* 0x0C: Actor state (-2 triggers direct damage) */
    u8 data_0E[0x0C];           /* 0x0E..0x19: Intermediate actor bytes */
    u8 type_id;                 /* 0x1A: Actor species index into gArenaWork_0814 */
    u8 group_1B;                /* 0x1B: Active wave/group filter (0xFF = always) */
    u8 data_1C[0x34];           /* 0x1C..0x4F: Trailing actor bytes */
} BhWaUpdActorSlot;

/* 0x68-byte actor species height slice anchored at gArenaWork_0814. */
typedef struct BhWaUpdActorTypeHeight {
    s16 height_00;              /* 0x00: Line-of-sight target Y offset (table offset 0x30) */
    u8 data_02[0x66];           /* 0x02..0x67: Remaining species entry bytes */
} BhWaUpdActorTypeHeight;

/* 0x18-byte building/prop slot in gBhState_0015..gBhState_0472. */
typedef struct BhWaUpdBuildingSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 data_06[9];              /* 0x06..0x0E: Intermediate building bytes */
    s8 health_0F;               /* 0x0F: Destructible prop health (> 0 if intact) */
    u8 data_10[8];              /* 0x10..0x17: Trailing building bytes */
} BhWaUpdBuildingSlot;

/* 8-byte spark/flash ring slot in gArenaWork_0733 (8 entries). */
typedef struct BhWaUpdSparkSlot {
    s16 x;                      /* 0x00: World X coordinate */
    s16 y;                      /* 0x02: World Y coordinate */
    s16 z;                      /* 0x04: World Z coordinate */
    s16 timer;                  /* 0x06: Remaining flash frames */
} BhWaUpdSparkSlot;

#endif /* PLAYER_WEAPONS_AND_PROJECTILES_UPDATE_H */
