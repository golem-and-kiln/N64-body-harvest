#ifndef WORLD_DESTRUCTIBLES_AND_PROPS_UPDATE_H
#define WORLD_DESTRUCTIBLES_AND_PROPS_UPDATE_H

#include "common.h"

/* Frame mask, pool limits, and slot sentinels for particle/explosion updates. */
#define BH_DESTRUCT_UPD_FRAME_MASK_2BIT     3
#define BH_DESTRUCT_UPD_DYN_SLOT_COUNT      30
#define BH_DESTRUCT_UPD_SLOT_NONE           0xFB
#define BH_DESTRUCT_UPD_SLOT_IDX_MASK       0xFF
#define BH_DESTRUCT_UPD_EFFECT_TYPE_SPURT   4U
#define BH_DESTRUCT_UPD_SPURT_SPLAT_OFF     1U

/* Era indices (gBhState_0004). */
typedef enum BhDestructUpdEra {
    BH_DESTRUCT_UPD_ERA_GREECE  = 1,
    BH_DESTRUCT_UPD_ERA_JAVA    = 2,
    BH_DESTRUCT_UPD_ERA_AMERICA = 3,
    BH_DESTRUCT_UPD_ERA_SIBERIA = 4
} BhDestructUpdEra;

/* Vehicle type IDs checked by engine-smoke emission in DestructiblesAnd_056. */
typedef enum BhDestructUpdSmokeVehType {
    BH_DESTRUCT_UPD_VEH_TYPE_01 = 0x01U,
    BH_DESTRUCT_UPD_VEH_TYPE_02 = 0x02U,
    BH_DESTRUCT_UPD_VEH_TYPE_04 = 0x04U,
    BH_DESTRUCT_UPD_VEH_TYPE_05 = 0x05U,
    BH_DESTRUCT_UPD_VEH_TYPE_07 = 0x07U,
    BH_DESTRUCT_UPD_VEH_TYPE_08 = 0x08U,
    BH_DESTRUCT_UPD_VEH_TYPE_0E = 0x0EU,
    BH_DESTRUCT_UPD_VEH_TYPE_10 = 0x10U,
    BH_DESTRUCT_UPD_VEH_TYPE_11 = 0x11U
} BhDestructUpdSmokeVehType;

/* Explosion / impact effect type IDs passed to DestructiblesAnd_054. */
typedef enum BhDestructUpdExplosionType {
    BH_DESTRUCT_UPD_FX_PUFF_SMALL       = 0x00,
    BH_DESTRUCT_UPD_FX_SPLASH_SMALL     = 0x01,
    BH_DESTRUCT_UPD_FX_PUFF_RING_A      = 0x02,
    BH_DESTRUCT_UPD_FX_PUFF_RING_B      = 0x03,
    BH_DESTRUCT_UPD_FX_RING_A           = 0x04,
    BH_DESTRUCT_UPD_FX_RING_B           = 0x05,
    BH_DESTRUCT_UPD_FX_ERA_DEBRIS_A     = 0x06,
    BH_DESTRUCT_UPD_FX_BLAST_A          = 0x07,
    BH_DESTRUCT_UPD_FX_SPLASH_MED_A     = 0x08,
    BH_DESTRUCT_UPD_FX_BLAST_B          = 0x09,
    BH_DESTRUCT_UPD_FX_BLAST_C          = 0x0A,
    BH_DESTRUCT_UPD_FX_BLAST_RING_A     = 0x0B,
    BH_DESTRUCT_UPD_FX_BLAST_RING_B     = 0x0C,
    BH_DESTRUCT_UPD_FX_ERA_DEBRIS_B     = 0x0D,
    BH_DESTRUCT_UPD_FX_BURST_A          = 0x0E,
    BH_DESTRUCT_UPD_FX_SPLASH_MED_B     = 0x0F,
    BH_DESTRUCT_UPD_FX_BURST_B          = 0x10,
    BH_DESTRUCT_UPD_FX_BURST_C          = 0x11,
    BH_DESTRUCT_UPD_FX_BURST_RING_A     = 0x12,
    BH_DESTRUCT_UPD_FX_BURST_RING_B     = 0x13,
    BH_DESTRUCT_UPD_FX_ERA_DEBRIS_C     = 0x14,
    BH_DESTRUCT_UPD_FX_TABLE_MIN        = 0x15,
    BH_DESTRUCT_UPD_FX_TABLE_END        = 0x1D,
    BH_DESTRUCT_UPD_FX_PLASMA_BLAST     = 0x1D,
    BH_DESTRUCT_UPD_FX_WATER_SURFACE    = 0x1E,
    BH_DESTRUCT_UPD_FX_NOOP             = 0x1F
} BhDestructUpdExplosionType;

/* Delayed era spurt constants (DestructiblesAnd_049, DestructiblesAnd_050). */
#define BH_DESTRUCT_UPD_SPURT_VEL_MOD       50
#define BH_DESTRUCT_UPD_SPURT_VEL_BIAS      0x19
#define BH_DESTRUCT_UPD_SPURT49_VEL_Y       0x7F
#define BH_DESTRUCT_UPD_SPURT49_SPEED       0x50U
#define BH_DESTRUCT_UPD_SPURT49_SCALE       8U
#define BH_DESTRUCT_UPD_SPURT49_CNT_MOD     10
#define BH_DESTRUCT_UPD_SPURT49_CNT_BASE    0x14
#define BH_DESTRUCT_UPD_SPURT49_LIFE_MOD    55
#define BH_DESTRUCT_UPD_SPURT49_LIFE_BASE   0x23
#define BH_DESTRUCT_UPD_SPURT50_VEL_Y       0x50
#define BH_DESTRUCT_UPD_SPURT50_SPEED       0x19U
#define BH_DESTRUCT_UPD_SPURT50_SCALE       5U
#define BH_DESTRUCT_UPD_SPURT50_CNT_MOD     8
#define BH_DESTRUCT_UPD_SPURT50_CNT_BASE    0x0C
#define BH_DESTRUCT_UPD_SPURT50_LIFE_MOD    35
#define BH_DESTRUCT_UPD_SPURT50_LIFE_BASE   0x69

/* Explosion sound IDs and effect parameters (DestructiblesAnd_053, DestructiblesAnd_054). */
#define BH_DESTRUCT_UPD_SFX_CUTOFF_LOW      0x16
#define BH_DESTRUCT_UPD_SFX_CUTOFF_HIGH     0x19
#define BH_DESTRUCT_UPD_SFX_EXPLOSION_LOW   0xEA
#define BH_DESTRUCT_UPD_SFX_EXPLOSION_MID   0xE9
#define BH_DESTRUCT_UPD_SFX_EXPLOSION_HIGH  0xE8
#define BH_DESTRUCT_UPD_UNDERWATER_DEPTH    0xC8
#define BH_DESTRUCT_UPD_FLASH_LIFE_MOD      50
#define BH_DESTRUCT_UPD_FLASH_LIFE_BASE     0x78
#define BH_DESTRUCT_UPD_RING_ALPHA_SCALE    0x50U
#define BH_DESTRUCT_UPD_RING_RAD_MOD        40
#define BH_DESTRUCT_UPD_RING_RAD_BASE       0x28
#define BH_DESTRUCT_UPD_BURST_RAD_MOD       8
#define BH_DESTRUCT_UPD_BURST_RAD_BASE      8

/* Engine-smoke damage thresholds and probability (DestructiblesAnd_056). */
#define BH_DESTRUCT_UPD_SMOKE_CHANCE_MOD    100
#define BH_DESTRUCT_UPD_SMOKE_CHANCE_BIAS   0x1E
#define BH_DESTRUCT_UPD_SMOKE_HP_LIMIT_STD  0xA7
#define BH_DESTRUCT_UPD_SMOKE_HP_LIMIT_WIDE 0xC9
#define BH_DESTRUCT_UPD_SMOKE_HP_CLAMP_WIDE 0xC8U

/* Water-wake / splash emitter constants (DestructiblesAnd_057, DestructiblesAnd_058). */
#define BH_DESTRUCT_UPD_FOOT_WAKE_MOD       30
#define BH_DESTRUCT_UPD_FOOT_WAKE_XY_MOD    28
#define BH_DESTRUCT_UPD_FOOT_WAKE_XY_BIAS   0x0E
#define BH_DESTRUCT_UPD_FOOT_WAKE_SZ_MOD    5
#define BH_DESTRUCT_UPD_FOOT_WAKE_SZ_BASE   0x0A
#define BH_DESTRUCT_UPD_FOOT_WAKE_LIFE_MOD  10
#define BH_DESTRUCT_UPD_FOOT_WAKE_LIFE_BASE 0x2D
#define BH_DESTRUCT_UPD_VEH_WAKE_MOD        40
#define BH_DESTRUCT_UPD_VEH_WAKE_XY_MOD     40
#define BH_DESTRUCT_UPD_VEH_WAKE_XY_BIAS    0x14
#define BH_DESTRUCT_UPD_VEH_WAKE_FLAG_LARGE 0x00020000U
#define BH_DESTRUCT_UPD_VEH_WAKE_SZ_STD_MOD 20
#define BH_DESTRUCT_UPD_VEH_WAKE_LIFE_BASE  0x3C
#define BH_DESTRUCT_UPD_ACT_WAKE_MOD        40
#define BH_DESTRUCT_UPD_ACT_WAKE_XY_MOD     30
#define BH_DESTRUCT_UPD_ACT_WAKE_XY_BIAS    0x0F
#define BH_DESTRUCT_UPD_ACT_WAKE_SZ_MOD     20
#define BH_DESTRUCT_UPD_ACT_WAKE_LIFE_BASE  0x32
#define BH_DESTRUCT_UPD_WAKE_CHANCE_BIAS    0x0A
#define BH_DESTRUCT_UPD_WAKE_SPEED_SHIFT    5
#define BH_DESTRUCT_UPD_SMOKE_VEH_ROW_LEN   23

/* Ambient/fog reset constants (DestructiblesAnd_059). */
#define BH_DESTRUCT_UPD_FOG_JAVA_R          0x96U
#define BH_DESTRUCT_UPD_FOG_JAVA_G          0xDCU
#define BH_DESTRUCT_UPD_FOG_JAVA_B          0xF0U
#define BH_DESTRUCT_UPD_FOG_SIBERIA_RGB     0xF0U
#define BH_DESTRUCT_UPD_WEATHER_RESET_VAL   0x34

/* Union for converting between integer addresses/slot indices and opaque pointers without casts. */
typedef union BhDestructUpdAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
} BhDestructUpdAddrConv;

/* 3-byte RGB color triplet used by era palettes and ambient/fog colors. */
typedef struct BhDestructUpdRgbColor {
    u8 r;
    u8 g;
    u8 b;
} BhDestructUpdRgbColor;

/* 12-byte 4-color explosion palette matching gGameData_0231..gGameData_0233. */
typedef struct BhDestructUpdPalette4 {
    BhDestructUpdRgbColor colors[4];
} BhDestructUpdPalette4;

/* 0x0C-byte dynamic effect slot header in gArenaWork_0364. */
typedef struct BhDestructUpdEffectSlot {
    u8 effect_type;    /* 0x00: Effect archetype ID */
    u8 flags;          /* 0x01: Active/state flags */
    u16 reserved_02;   /* 0x02..0x03: Unused header halfword */
    u8 unit_count;     /* 0x04: Active units linked in this slot */
    u8 reserved_05;    /* 0x05: Unused alignment byte */
    s16 head_unit;     /* 0x06: First unit index */
    s16 tail_unit;     /* 0x08: Last unit index (gArenaWork_0368) */
    s16 anchor_unit;   /* 0x0A: Anchor/emitter unit index */
} BhDestructUpdEffectSlot;

/* 0x14-byte payload for spurt head unit 0 (HudAnd_033). */
typedef struct BhDestructUpdSpurtHead {
    s16 pos_x;         /* 0x00 (+0x08): Origin world X coordinate */
    s16 pos_y;         /* 0x02 (+0x0A): Origin world Y coordinate */
    s16 pos_z;         /* 0x04 (+0x0C): Origin world Z coordinate */
    u8 color_r;        /* 0x06 (+0x0E): Primary red channel */
    u8 color_g;        /* 0x07 (+0x0F): Primary green channel */
    u8 color_b;        /* 0x08 (+0x10): Primary blue channel */
    u8 env_r;          /* 0x09 (+0x11): Environment red channel */
    u8 env_g;          /* 0x0A (+0x12): Environment green channel */
    u8 env_b;          /* 0x0B (+0x13): Environment blue channel */
    u8 splat_flag;     /* 0x0C (+0x14): Non-zero disables ground decal spawning */
    u8 data_0D[7];     /* 0x0D..0x13: Remaining payload bytes */
} BhDestructUpdSpurtHead;

/* 0x14-byte payload for spurt emitter unit 1 (HudAnd_033). */
typedef struct BhDestructUpdSpurtEmit {
    s8 dir_x;          /* 0x00 (+0x08): Base X direction */
    s8 dir_y;          /* 0x01 (+0x09): Base Y direction */
    s8 dir_z;          /* 0x02 (+0x0A): Base Z direction */
    u8 speed;          /* 0x03 (+0x0B): Launch speed */
    u8 spread;         /* 0x04 (+0x0C): Spread factor */
    u8 burst_count;    /* 0x05 (+0x0D): Remaining bursts */
    u16 delay_ticks;   /* 0x06 (+0x0E): Ticks before emission begins (gArenaWork_0405) */
    u8 alpha;          /* 0x08 (+0x10): Particle alpha */
    u8 data_09[11];    /* 0x09..0x13: Remaining payload bytes */
} BhDestructUpdSpurtEmit;

/* 0x14-byte union of spurt unit payload variants. */
typedef union BhDestructUpdUnitPayload {
    BhDestructUpdSpurtHead spurt_head;
    BhDestructUpdSpurtEmit spurt_emit;
} BhDestructUpdUnitPayload;

/* 0x1C-byte shared effect unit record in gArenaWork_0024. */
typedef struct BhDestructUpdEffectUnit {
    u8 flags;                          /* 0x00: Allocation/active flags */
    u8 effect_id;                      /* 0x01: Owning effect slot index */
    s16 scale;                         /* 0x02: Effect scale */
    s16 next_idx;                      /* 0x04: Next unit index in chain */
    s16 prev_idx;                      /* 0x06: Previous unit index in chain */
    BhDestructUpdUnitPayload payload;  /* 0x08..0x1B: Effect payload */
} BhDestructUpdEffectUnit;

/* 0x10-byte explosion parameter table entry in gGameData_0204. */
typedef struct BhDestructUpdExplosionDef {
    u8 data_00[8];      /* 0x00..0x07: Leading explosion table bytes */
    u8 radius_08;       /* 0x08: Primary blast radius */
    u8 flash_09;        /* 0x09: Screen/point flash radius (0 = none) */
    s16 splash_scale_0A;/* 0x0A: Underwater water-splash radius multiplier */
    u8 data_0C[4];      /* 0x0C..0x0F: Trailing explosion table bytes */
} BhDestructUpdExplosionDef;

/* 0x5C-byte player/vehicle state record pointed to by gBhState_0019 and DestructiblesAnd_057 arg. */
typedef struct BhDestructUpdVehicle {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 data_06[0x14];   /* 0x06..0x19: Orientation and kinematics bytes */
    u8 type_id;         /* 0x1A: Vehicle type index (0 = on foot) */
    u8 data_1B[0x21];   /* 0x1B..0x3B: Health, flags, and intermediate fields */
    s16 smoke_flag_3C;  /* 0x3C: Non-zero enables damaged engine smoke emission */
    u8 data_3E[0x1A];   /* 0x3E..0x57: Intermediate vehicle state */
    f32 forward_speed;  /* 0x58: Floating-point forward speed magnitude */
} BhDestructUpdVehicle;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct BhDestructUpdActor {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 data_06[0x0C];   /* 0x06..0x11: Orientation and part link bytes */
    s16 speed;          /* 0x12: Signed forward speed */
    u8 data_14[6];      /* 0x14..0x19: Home/target bytes */
    u8 type_id;         /* 0x1A: Index into gArenaWork_0010/gArenaWork_0011 */
    u8 data_1B[0x35];   /* 0x1B..0x4F: Remaining actor fields */
} BhDestructUpdActor;

/* 0x68-byte actor archetype tail anchored at gArenaWork_0011 (+0x0C of gArenaWork_0010). */
typedef struct BhDestructUpdActorTypeTail {
    s16 wake_radius_00; /* 0x00 (+0x0C): Base water-wake / debris radius */
    u8 data_02[0x66];   /* 0x02..0x67: Remaining archetype bytes */
} BhDestructUpdActorTypeTail;

/* 0x70-byte vehicle archetype tail anchored at gArenaWork_0018 (+0x0C of gArenaWork_0017). */
typedef struct BhDestructUpdVehicleSpecTail {
    s16 wake_spread_00; /* 0x00 (+0x0C): Base water-wake / scatter size */
    u8 data_02[0x3E];   /* 0x02..0x3F: Intermediate vehicle spec bytes */
    u32 flags_40;       /* 0x40 (+0x4C): Vehicle spec flags (gArenaWork_0835) */
    u8 data_44[0x2C];   /* 0x44..0x6F: Trailing vehicle spec bytes */
} BhDestructUpdVehicleSpecTail;

/* 4-byte per-vehicle smoke offset entry in gGameData_0180. */
typedef struct BhDestructUpdSmokeEntry {
    s8 lateral_offset;  /* 0x00 (+0x02 in 4-byte record): Signed lateral emitter offset */
    u8 data_01[3];      /* 0x01..0x03: Adjacent smoke table bytes */
} BhDestructUpdSmokeEntry;

/* 0x5C-byte per-era row of 23 vehicle smoke entries in gGameData_0180. */
typedef struct BhDestructUpdSmokeEraRow {
    BhDestructUpdSmokeEntry vehicles[BH_DESTRUCT_UPD_SMOKE_VEH_ROW_LEN];
} BhDestructUpdSmokeEraRow;

#endif /* WORLD_DESTRUCTIBLES_AND_PROPS_UPDATE_H */
