#ifndef WORLD_DESTRUCTIBLES_AND_PROPS_CORE_H
#define WORLD_DESTRUCTIBLES_AND_PROPS_CORE_H

#include "common.h"

/* N64 KSEG0 physical address mask and byte/halfword bitmasks. */
#define BH_DPC_K0_PHYS_MASK              0x1FFFFFFFU
#define BH_DPC_BYTE_MASK                 0xFFU
#define BH_DPC_HALF_MASK                 0xFFFFU

/* Dynamic and permanent effect pool sizes and sentinel values. */
#define BH_DPC_DYN_SLOT_COUNT            0x1E
#define BH_DPC_PERM_SLOT_COUNT           0x16
#define BH_DPC_PERM_TYPE_MIN             0x0AU
#define BH_DPC_FX_TYPE_FREE              0xFAU
#define BH_DPC_SORT_EMPTY                0xFEU
#define BH_DPC_UNIT_INVALID              (-3)
#define BH_DPC_UNIT_LIST_TAIL            (-5)
#define BH_DPC_UNIT_LIST_EMPTY           (-6)

/* Player sparkle effect spawn constants (DestructiblesAnd_001). */
#define BH_DPC_SPARKLE_DURATION          0x28
#define BH_DPC_SPARKLE_Y_OFFSET          0x50
#define BH_DPC_SPARKLE_KIND              9U
#define BH_DPC_SPARKLE_SCALE             0x78
#define BH_DPC_SPARKLE_SLOT_SPRITE       0

/* Building fire-extinguish and regeneration constants (DestructiblesAnd_002). */
#define BH_DPC_BLD_FLAG_BURNING          0x00010000U
#define BH_DPC_BLD_FIRE_SLOT             0x0B
#define BH_DPC_BLD_FIRE_POOL_PERM        1
#define BH_DPC_BLD_EXTINGUISH_DONE       0xF8
#define BH_DPC_BLD_EXTINGUISH_STEP       6U
#define BH_DPC_BLD_REGEN_TICK_MASK       7U

/* Spurt burst limits (DestructiblesAnd_004). */
#define BH_DPC_SPURT_BURST_MOD           3
#define BH_DPC_SPURT_MAX_UNITS           0x96

/* Billboard quad vertex / RSP display list constants (DestructiblesAnd_005 - 010). */
#define BH_DPC_QUAD_VERT_COUNT           4
#define BH_DPC_FAN_VERT_COUNT            5
#define BH_DPC_TEX_COORD_SHIFT           6
#define BH_DPC_FAN_CENTER_TC             0x400
#define BH_DPC_FAN_OUTER_TC              0x800
#define BH_DPC_GFX_VTX_4                 0x0400103FU
#define BH_DPC_GFX_VTX_5                 0x0400144FU
#define BH_DPC_GFX_TRI2_QUAD             0xB1000206U
#define BH_DPC_GFX_TRI2_QUAD_W1          0x00060204U
#define BH_DPC_GFX_TRI2_FAN_0            0xB1000208U
#define BH_DPC_GFX_TRI2_FAN_0_W1         0x00080204U
#define BH_DPC_GFX_TRI2_FAN_1            0xB1080406U
#define BH_DPC_GFX_TRI2_FAN_1_W1         0x00000608U

/* Distance-sort sentinels and camera scaling (DestructiblesAnd_009). */
#define BH_DPC_WORLD_POS_SCALE           4.0f
#define BH_DPC_DIST_FREE                 (-1.0f)
#define BH_DPC_DIST_UNSORTED             (-2.0f)
#define BH_DPC_FX_FLAG_SORTABLE          0x01U

/* Sun/light-source glare and lens-flare constants (DestructiblesAnd_011). */
#define BH_DPC_FLARE_TILE_DIM            0x20U
#define BH_DPC_FLARE_QUARTER_TURN        0x4000
#define BH_DPC_FLARE_TRIG_HALF_DEG       180.0
#define BH_DPC_FLARE_TRIG_SCALE          32768.0
#define BH_DPC_FLARE_CONE_FULL_DEG       2.5
#define BH_DPC_FLARE_CONE_MID_DEG        5.0
#define BH_DPC_FLARE_CONE_NEAR_DEG       15.0f
#define BH_DPC_FLARE_CONE_MAX_DEG        22.0f
#define BH_DPC_FLARE_MID_SLOPE           102.0
#define BH_DPC_FLARE_DIST_NEAR           150.0f
#define BH_DPC_FLARE_DIST_MID            330.0f
#define BH_DPC_FLARE_DIST_MAX            3000.0f
#define BH_DPC_FLARE_DIST_FALLOFF_BASE   3001.0
#define BH_DPC_FLARE_DIST_FALLOFF_F      3001.0f
#define BH_DPC_FLARE_DIST_INV_SPAN       0.00035714285714285714
#define BH_DPC_FLARE_PCT_DIV             100.0f
#define BH_DPC_FLARE_ALPHA_OPAQUE        0xFFU
#define BH_DPC_FLARE_ALPHA_LIMIT         0x100U
#define BH_DPC_FLARE_FLASH_CAP_CHECK     0xB5
#define BH_DPC_FLARE_FLASH_MAX           0xB4U
#define BH_DPC_FLARE_ALPHA_SCALE_DIV     16.0
#define BH_DPC_FLARE_INV_255             0.003921569f
#define BH_DPC_FLARE_CONE_NORM_DIV       4.0f
#define BH_DPC_FLARE_BASE_RADIUS_DIV     20.0f
#define BH_DPC_FLARE_DISC_COUNT          6
#define BH_DPC_FLARE_RAY_QUARTER         4.0f
#define BH_DPC_FLARE_RAY_THIRD           3.0f
#define BH_DPC_FLARE_HALO_OFFSET_0       0.8
#define BH_DPC_FLARE_HALO_OFFSET_1       2.0f
#define BH_DPC_FLARE_HALO_SCALE_1        3.0

/* Lens-flare F3DEX / RDP texture & combiner commands (DestructiblesAnd_011). */
#define BH_DPC_GFX_PIPESYNC              0xE7000000U
#define BH_DPC_GFX_LOADSYNC              0xE6000000U
#define BH_DPC_GFX_SETCOMBINE_FLARE_W0   0xFCFF99FFU
#define BH_DPC_GFX_SETCOMBINE_FLARE_W1   0xFF327F3FU
#define BH_DPC_GFX_SETOTHERMODE_L        0xB900031DU
#define BH_DPC_GFX_RM_FLARE              0x005049D8U
#define BH_DPC_GFX_SETTIMG_IA8           0xFD900000U
#define BH_DPC_GFX_SETTILE_LOAD_IA8      0xF5900000U
#define BH_DPC_GFX_SETTILE_LOAD_W1       0x07080200U
#define BH_DPC_GFX_LOADBLOCK             0xF3000000U
#define BH_DPC_GFX_LOADBLOCK_32X32_IA8   0x070FF400U
#define BH_DPC_GFX_SETTILE_DRAW_32       0xF5800400U
#define BH_DPC_GFX_SETTILE_DRAW_W1       0x00080200U
#define BH_DPC_GFX_SETTILESIZE           0xF2000000U
#define BH_DPC_GFX_SETTILESIZE_32X32     0x0007C07CU

/* Dynamic effect archetypes (0..9) in gArenaWork_0364 (DestructiblesAnd_003 / 009). */
typedef enum BhDpcDynamicEffectType {
    BH_DPC_FX_SMOKE_TRAIL  = 0,
    BH_DPC_FX_PHOTON_BURST = 1,
    BH_DPC_FX_ELECTRIC_ARC = 2,
    BH_DPC_FX_SMOKE_PUFFS  = 3,
    BH_DPC_FX_SPURT        = 4,
    BH_DPC_FX_JET_STREAM   = 5,
    BH_DPC_FX_RIBBON_TRAIL = 6,
    BH_DPC_FX_NUKE         = 7,
    BH_DPC_FX_LIGHTNING    = 8,
    BH_DPC_FX_BEAM_STREAM  = 9
} BhDpcDynamicEffectType;

/* Permanent effect archetypes (10..31) in gArenaWork_0370 (DestructiblesAnd_003). */
typedef enum BhDpcPermanentEffectType {
    BH_DPC_PFX_BLAST_PUFF     = 0x0A,
    BH_DPC_PFX_SLOT_0B        = 0x0B,
    BH_DPC_PFX_SLOT_0C        = 0x0C,
    BH_DPC_PFX_SLOT_0D        = 0x0D,
    BH_DPC_PFX_SLOT_0E        = 0x0E,
    BH_DPC_PFX_EXPAND_RING    = 0x0F,
    BH_DPC_PFX_STARBURST      = 0x10,
    BH_DPC_PFX_SLOT_11        = 0x11,
    BH_DPC_PFX_SCORE_POPUP    = 0x12,
    BH_DPC_PFX_SLOT_13        = 0x13,
    BH_DPC_PFX_SLOT_14        = 0x14,
    BH_DPC_PFX_BARRIER        = 0x15,
    BH_DPC_PFX_FIRE           = 0x16,
    BH_DPC_PFX_SLOT_17        = 0x17,
    BH_DPC_PFX_ELECTRIC_BEAM  = 0x18,
    BH_DPC_PFX_BEAM_TRAIL     = 0x19,
    BH_DPC_PFX_TRIPLE_SPINNER = 0x1A,
    BH_DPC_PFX_MINI_PHOTON    = 0x1B,
    BH_DPC_PFX_FIREBALL       = 0x1C,
    BH_DPC_PFX_WATER_DROPLET  = 0x1D,
    BH_DPC_PFX_MODEL          = 0x1E,
    BH_DPC_PFX_SLOT_1F        = 0x1F
} BhDpcPermanentEffectType;

/* Union for converting between 32-bit guest addresses, host pointers, and ABI-adapted fn ptrs. */
typedef union BhDpcAddrConv {
    uintptr_t addr;
    void *ptr;
    void (*void_fn)(void);
    s16 (*create_group_fn)(void (*callback)(s16, s16), s16 duration, s16 pos_x, s16 pos_y, s16 pos_z);
    f32 (*f32_void_fn)(void);
    f32 (*vec3_len_fn)(f32 *vec);
} BhDpcAddrConv;

/* 3-byte RGB color triplet. */
typedef struct BhDpcColorRgb {
    u8 r; /* 0x00: Red channel */
    u8 g; /* 0x01: Green channel */
    u8 b; /* 0x02: Blue channel */
} BhDpcColorRgb;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhDpcGfxCmd {
    u32 word0; /* 0x00: Upper display list command word */
    u32 word1; /* 0x04: Lower display list command word */
} BhDpcGfxCmd;

/* 16-byte F3DEX vertex record emitted into gBhState_0040. */
typedef struct BhDpcVtx {
    s16 x;    /* 0x00: World X coordinate */
    s16 y;    /* 0x02: World Y coordinate */
    s16 z;    /* 0x04: World Z coordinate */
    u16 flag; /* 0x06: Vertex flag */
    s16 s;    /* 0x08: S texture coordinate */
    s16 t;    /* 0x0A: T texture coordinate */
    u8 r;     /* 0x0C: Red channel */
    u8 g;     /* 0x0D: Green channel */
    u8 b;     /* 0x0E: Blue channel */
    u8 a;     /* 0x0F: Alpha channel */
} BhDpcVtx;

/* Leading world position of the active player/vehicle entity pointed to by gBhState_0019. */
typedef struct BhDpcEntityPos {
    s16 pos_x; /* 0x00: World X coordinate */
    s16 pos_y; /* 0x02: World Y coordinate */
    s16 pos_z; /* 0x04: World Z coordinate */
} BhDpcEntityPos;

/* 0x18-byte building slot entry in gBhState_0015. */
typedef struct BhDpcBuildingSlot {
    s16 pos_x;     /* 0x00: World X coordinate */
    s16 pos_y;     /* 0x02: World Y coordinate */
    s16 pos_z;     /* 0x04: World Z coordinate */
    u8 type_id;    /* 0x06: Building archetype index */
    u8 slot_07;    /* 0x07: Auxiliary building byte */
    u32 flags;     /* 0x08: Building status bitmask */
    u8 data_0C[3]; /* 0x0C..0x0E: Intermediate building bytes */
    s8 health;     /* 0x0F: Current structural health */
    u8 data_10[8]; /* 0x10..0x17: Trailing building bytes */
} BhDpcBuildingSlot;

/* 0x20-byte building archetype entry anchored at gArenaWork_0019 (max_health_05). */
typedef struct BhDpcBuildingTypeMaxHp {
    s8 max_health;  /* 0x00: Maximum building health */
    u8 data_01[31]; /* 0x01..0x1F: Remaining building archetype bytes */
} BhDpcBuildingTypeMaxHp;

/* 0x0C-byte effect descriptor slot in gArenaWork_0364 (dynamic) or gArenaWork_0370 (permanent). */
typedef struct BhDpcEffectSlot {
    u8 effect_type; /* 0x00: Effect archetype ID (0xFA when free) */
    u8 flags;       /* 0x01: Behavior/sortability bitmask */
    u16 slot_02;    /* 0x02..0x03: Unused alignment halfword */
    u8 unit_count;  /* 0x04: Active units linked to this effect */
    u8 slot_05;     /* 0x05: Alignment byte */
    s16 head_unit;  /* 0x06: First unit index in linked list (-6 when empty) */
    s16 tail_unit;  /* 0x08: Last unit index in linked list (-6 when empty) */
    s16 anchor_unit;/* 0x0A: Primary/anchor unit index */
} BhDpcEffectSlot;

/* 0x14-byte payload view for building-fire units (DestructiblesAnd_002). */
typedef struct BhDpcBuildingFirePayload {
    u8 data_00[6];      /* 0x00..0x05: Leading payload bytes */
    u8 extinguish_prog; /* 0x06: Extinguish progress counter (unit +0x0E) */
    u8 slot_07;         /* 0x07: Alignment byte */
    s16 building_idx;   /* 0x08: Target building slot index (unit +0x10) */
    u8 data_0A[10];     /* 0x0A..0x13: Trailing payload bytes */
} BhDpcBuildingFirePayload;

/* 0x14-byte payload view for position-bearing effect units (DestructiblesAnd_009). */
typedef struct BhDpcPosPayload {
    s16 pos_x;      /* 0x00: World X coordinate (unit +0x08) */
    s16 pos_y;      /* 0x02: World Y coordinate (unit +0x0A) */
    s16 pos_z;      /* 0x04: World Z coordinate (unit +0x0C) */
    u8 data_06[14]; /* 0x06..0x13: Trailing payload bytes */
} BhDpcPosPayload;

/* 0x14-byte overlay union for effect unit payloads at offset 0x08. */
typedef union BhDpcUnitPayload {
    BhDpcBuildingFirePayload bld_fire;
    BhDpcPosPayload pos;
} BhDpcUnitPayload;

/* 0x1C-byte shared effect unit slot in gArenaWork_0024. */
typedef struct BhDpcEffectUnit {
    u8 flags;             /* 0x00: Status bitmask */
    u8 effect_idx;        /* 0x01: Owning effect slot index */
    s16 scale;            /* 0x02: Unit scale/timer */
    s16 next_unit;        /* 0x04: Next unit index in linked list (-5 = tail) */
    s16 prev_unit;        /* 0x06: Previous unit index in linked list (-4 = head) */
    BhDpcUnitPayload data;/* 0x08..0x1B: Variant-specific payload */
} BhDpcEffectUnit;

/* 0x18-byte billboard diagonal basis vectors anchored at gArenaWork_0344 / gArenaWork_0345. */
typedef struct BhDpcBillboardBasis {
    Vec3f diag_a; /* 0x00: First diagonal basis vector */
    Vec3f diag_b; /* 0x0C: Second diagonal basis vector */
} BhDpcBillboardBasis;

#endif /* WORLD_DESTRUCTIBLES_AND_PROPS_CORE_H */
