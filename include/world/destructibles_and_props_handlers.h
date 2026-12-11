#ifndef WORLD_DESTRUCTIBLES_AND_PROPS_HANDLERS_H
#define WORLD_DESTRUCTIBLES_AND_PROPS_HANDLERS_H

#include "common.h"

/* Beam pool capacities, timing constants, and slot dispatch kinds (gArenaWork_0340). */
#define BH_BEAM_POOL_COUNT           64
#define BH_BEAM_TARGETED_AGE         10
#define BH_BEAM_LIGHT_RGB_BYTES      3
#define BH_BEAM_XZ_COORD_COUNT       2

typedef enum BhDestrHndBeamKind {
    BH_DESTR_BEAM_FREE     = 0,
    BH_DESTR_BEAM_SEGMENT  = 1,
    BH_DESTR_BEAM_TARGETED = 2
} BhDestrHndBeamKind;

/* Active shield pool limits, timing, and target flags (gArenaWork_0338 / gArenaWork_0339). */
#define BH_SHIELD_MAX_SLOTS          32
#define BH_SHIELD_FLASH_TICKS        100
#define BH_SHIELD_VEH_FLAG_ACTIVE    0x0080U
#define BH_SHIELD_BLDG_FLAG_ACTIVE   0x01000000U
#define BH_SHIELD_VEH_SIZE_SCALE     0x1C
#define BH_SHIELD_BLDG_SIZE_SCALE    0x0F
#define BH_SHIELD_TEX_FRAME_COUNT    8
#define BH_SHIELD_TEX_FRAME_BYTES    0x80
#define BH_SHIELD_PULSE_HALF_PERIOD  0x40
#define BH_SHIELD_ALPHA_MUL          1.7
#define BH_SHIELD_FLASH_SCALE_DIV    200
#define BH_SHIELD_MTX_STRIDE         0x40
#define BH_SHIELD_K0_PHYS_MASK       0x1FFFFFFFU

/* Shield target types stored in BhShieldEntry.kind. */
typedef enum BhShieldTargetKind {
    BH_SHIELD_TARGET_NONE     = 0,
    BH_SHIELD_TARGET_BUILDING = 1,
    BH_SHIELD_TARGET_VEHICLE  = 2
} BhShieldTargetKind;

/* F3DEX / RDP display list command words for shield dome rendering. */
#define BH_SHIELD_GFX_MTX            0x01040040U
#define BH_SHIELD_GFX_DL             0x06000000U
#define BH_SHIELD_GFX_SETGEOMMODE    0xB7000000U
#define BH_SHIELD_GFX_SETGEOM_VAL    0x00020000U
#define BH_SHIELD_GFX_SETOTHERMODE_L 0xB900031DU
#define BH_SHIELD_GFX_RENDERMODE_VAL 0x00504A50U
#define BH_SHIELD_GFX_TEXTURE_ON     0xBB000001U
#define BH_SHIELD_GFX_TEXTURE_SCALE  0x10001000U
#define BH_SHIELD_GFX_POPMTX         0xBD000000U
#define BH_SHIELD_GFX_LOADSYNC       0xE6000000U
#define BH_SHIELD_GFX_PIPESYNC       0xE7000000U
#define BH_SHIELD_GFX_SETTILESIZE    0xF2000000U
#define BH_SHIELD_GFX_SETTILESIZE_W1 0x0003C03CU
#define BH_SHIELD_GFX_LOADBLOCK      0xF3000000U
#define BH_SHIELD_GFX_LOADBLOCK_W1   0x0707F400U
#define BH_SHIELD_GFX_SETTILE_LOAD   0xF5700000U
#define BH_SHIELD_GFX_SETTILE_LOAD_W1 0x07010040U
#define BH_SHIELD_GFX_SETTILE_DRAW   0xF5680400U
#define BH_SHIELD_GFX_SETTILE_DRAW_W1 0x00010040U
#define BH_SHIELD_GFX_SETPRIMCOLOR   0xFA000000U
#define BH_SHIELD_GFX_PRIM_RGB_BASE  0x64A0F000U
#define BH_SHIELD_GFX_SETCOMBINE_W0  0xFC11FFFFU
#define BH_SHIELD_GFX_SETCOMBINE_W1  0xFFFFF638U
#define BH_SHIELD_GFX_SETTIMG        0xFD700000U

/* Ambient flock/swarm cluster spawning constants (gArenaWork_0341). */
#define BH_FLOCK_COORD_BOUND         0x7A00
#define BH_FLOCK_ERA_GREECE          1
#define BH_FLOCK_ERA_AMERICA         3
#define BH_FLOCK_SKIP_SUBMODE        2U
#define BH_FLOCK_MAX_NODES           16
#define BH_FLOCK_FIXED_SHIFT         8
#define BH_FLOCK_WATER_Y_OFFSET      0xC8
#define BH_FLOCK_WATER_Y_JITTER_MOD  100
#define BH_FLOCK_PHASE_MASK          0x1FU
#define BH_FLOCK_SPEED_SCALE         100U
#define BH_FLOCK_TRIG_SCALE          32768.0
#define BH_FLOCK_DEFAULT_LIFETIME    0x708
#define BH_FLOCK_DEFAULT_RADIUS      0x32

/* Address/pointer bridge union for zero-cast pointer-integer conversion. */
typedef union BhDestrHndAddrConv {
    uintptr_t addr;
    void *ptr;
} BhDestrHndAddrConv;

/* 8-byte RSP/RDP display list command entry emitted into gBhState_0023. */
typedef struct BhDestrHndGfxCmd {
    u32 w0; /* 0x00: Upper display list command word */
    u32 w1; /* 0x04: Lower display list command word */
} BhDestrHndGfxCmd;

/* Segment coordinate pair occupying bytes 0x08..0x0B of BhDestrHndBeamSlot. */
typedef struct BhDestrHndBeamSeg {
    s16 start_z; /* 0x00: Beam start Z coordinate */
    s16 end_x;   /* 0x02: Beam end X coordinate */
} BhDestrHndBeamSeg;

/* Shared 4-byte middle field of BhDestrHndBeamSlot (segment endpoints vs target pointer). */
typedef union BhDestrHndBeamMid {
    BhDestrHndBeamSeg seg; /* 0x00..0x03: Start Z and end X for segment beams */
    u32 target_ptr;        /* 0x00..0x03: Guest actor pointer for targeted beams */
} BhDestrHndBeamMid;

/* 0x18-byte beam slot entry in gArenaWork_0340. */
typedef struct BhDestrHndBeamSlot {
    s16 kind;              /* 0x00: Slot dispatch kind (BhDestrHndBeamKind) */
    s16 age;               /* 0x02: Remaining ticks / beam age */
    s16 start_x;           /* 0x04: Beam start X coordinate */
    s16 start_y;           /* 0x06: Beam start Y coordinate */
    BhDestrHndBeamMid mid; /* 0x08: Segment Z/end_x or targeted actor pointer */
    s16 end_y;             /* 0x0C: Beam end Y coordinate */
    s16 end_z;             /* 0x0E: Beam end Z coordinate */
    s32 alt_blend;         /* 0x10: Alternate translucent blend flag */
    u8 beam_kind;          /* 0x14: Beam visual style index */
    u8 reserved_15[3];     /* 0x15..0x17: Alignment tail bytes */
} BhDestrHndBeamSlot;

/* 0x03-byte active shield entry in gArenaWork_0339. */
typedef struct BhShieldEntry {
    u8 slot_idx;    /* 0x00: Vehicle or building table index */
    u8 kind;        /* 0x01: Target type (BhShieldTargetKind) */
    u8 flash_timer; /* 0x02: Hit-flash/fadeout countdown (0 = steady) */
} BhShieldEntry;

/* 0x5C-byte vehicle instance slot in gBhState_0011. */
typedef struct BhShieldVehicleSlot {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 data_06[0x14];   /* 0x06..0x19: Rotation, velocity, and runtime fields */
    u8 type_id;         /* 0x1A: Vehicle archetype index into gArenaWork_0018 */
    u8 data_1B[0x05];   /* 0x1B..0x1F: Intermediate vehicle state */
    u16 shield_flags;   /* 0x20: Bit 0x80 marks an active energy shield */
    u8 data_22[0x3A];   /* 0x22..0x5B: Remaining vehicle slot fields */
} BhShieldVehicleSlot;

/* 0x70-byte vehicle archetype entry in gArenaWork_0018. */
typedef struct BhShieldVehicleSpec {
    s16 shield_radius; /* 0x00: Base shield dome radius multiplier */
    u8 data_02[0x6E];  /* 0x02..0x6F: Remaining archetype fields */
} BhShieldVehicleSpec;

/* 0x18-byte building instance slot in gBhState_0015. */
typedef struct BhShieldBuildingSlot {
    s16 pos_x;         /* 0x00: World X coordinate */
    s16 pos_y;         /* 0x02: World Y coordinate */
    s16 pos_z;         /* 0x04: World Z coordinate */
    u8 type_id;        /* 0x06: Building archetype index into gArenaWork_0845 */
    u8 data_07;        /* 0x07: Alignment/status byte */
    u32 flags_08;      /* 0x08: Bit 24 (0x01000000) marks an active energy shield */
    u8 data_0C[0x0C];  /* 0x0C..0x17: Remaining building slot fields */
} BhShieldBuildingSlot;

/* 0x20-byte building archetype entry in gArenaWork_0845. */
typedef struct BhShieldBuildingSpec {
    s16 shield_radius; /* 0x00: Base shield dome radius multiplier */
    u8 data_02[0x1E];  /* 0x02..0x1F: Remaining building archetype fields */
} BhShieldBuildingSpec;

/* 0x1C-byte member or leader node in an ambient flock/swarm cluster. */
typedef struct BhFlockNode {
    s32 pos_x;       /* 0x00: Fixed-point world X (<< 8) */
    s32 pos_y;       /* 0x04: Fixed-point world Y (<< 8) */
    s32 pos_z;       /* 0x08: Fixed-point world Z (<< 8) */
    s32 vel_x;       /* 0x0C: Fixed-point velocity X */
    s32 vel_y;       /* 0x10: Fixed-point velocity Y */
    s32 vel_z;       /* 0x14: Fixed-point velocity Z */
    s16 phase_18;    /* 0x18: Randomized animation phase (0..31) */
    s16 reserved_1A; /* 0x1A: Alignment tail halfword */
} BhFlockNode;

/* 0x1EC-byte ambient flock/swarm cluster record in gArenaWork_0341. */
typedef struct BhFlockCluster {
    BhFlockNode nodes[BH_FLOCK_MAX_NODES]; /* 0x000..0x1BF: Child member nodes */
    BhFlockNode leader;                    /* 0x1C0..0x1DB: Cluster anchor/leader state */
    s32 timer_1DC;                         /* 0x1DC: Elapsed cluster timer */
    s32 lifetime_1E0;                      /* 0x1E0: Cluster duration ticks */
    s16 seed_1E4;                          /* 0x1E4: Randomized cluster seed */
    s16 node_count;                        /* 0x1E6: Active member count (0 = free slot) */
    s16 radius_1E8;                        /* 0x1E8: Cluster wander radius */
    s16 reserved_1EA;                      /* 0x1EA: Alignment tail halfword */
} BhFlockCluster;

#endif /* WORLD_DESTRUCTIBLES_AND_PROPS_HANDLERS_H */
