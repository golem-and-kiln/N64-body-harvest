#ifndef PLAYER_PLAYER_CONTROL_AND_COMBAT_OPS_H
#define PLAYER_PLAYER_CONTROL_AND_COMBAT_OPS_H

#include "common.h"

/* Physical/KSEG0 address masks and shared pool dimensions. */
#define BH_PC_OPS_K0_PHYS_MASK          0x1FFFFFFFU
#define BH_PC_OPS_LAND_RING_MAX         0x0F
#define BH_PC_OPS_RING_SPAWN_COUNT      5
#define BH_PC_OPS_RING_DELAY_STEP       0x0FU
#define BH_PC_OPS_RING_PARAM_A          0xC8
#define BH_PC_OPS_RING_PARAM_B          0x1F4
#define BH_PC_OPS_RING_STATE_INIT       0xFFU
#define BH_PC_OPS_RING_STEP_A           0x41
#define BH_PC_OPS_RING_STEP_B           7

/* Terrain sector grid streaming constants (PlayerControl_027). */
#define BH_PC_OPS_SECTOR_DIM            5
#define BH_PC_OPS_SECTOR_TILE_DIM       4
#define BH_PC_OPS_SECTOR_ROW_STRIDE     6
#define BH_PC_OPS_SECTOR_CULL_EXTENT    0x400
#define BH_PC_OPS_SECTOR_VTX_STRIDE     18
#define BH_PC_OPS_SECTOR_VTX_BYTES      0x10
#define BH_PC_OPS_SECTOR_ROW_BYTES      0x120
#define BH_PC_OPS_SECTOR_BOX_OFFSET     0x8000
#define BH_PC_OPS_SECTOR_NIBBLE_MAX     0xF0U
#define BH_PC_OPS_SECTOR_NIBBLE_STEP    0x10U
#define BH_PC_OPS_ROAD_BACK_CAP         0x8FU
#define BH_PC_OPS_LIGHT_STRUCT_BACK_OFF 8U

/* Water grid, wave animation, and boundary forcefield constants (PlayerControl_029..032). */
#define BH_PC_OPS_ALPHA_BASE            0xC8
#define BH_PC_OPS_ALPHA_DIST_DIV        75000
#define BH_PC_OPS_WATER_ALPHA_DEFAULT   0x64
#define BH_PC_OPS_WATER_ALPHA_ERA1      0xC8
#define BH_PC_OPS_WATER_ERA_GREECE      1
#define BH_PC_OPS_WATER_SUBSTATE_CAM_A  3
#define BH_PC_OPS_WATER_SUBSTATE_CAM_B  0x0B
#define BH_PC_OPS_WATER_GRID_DIM        9
#define BH_PC_OPS_WATER_QUAD_DIM        8
#define BH_PC_OPS_WATER_STRIP_COUNT     4
#define BH_PC_OPS_WATER_STRIP_BYTES     0x120U
#define BH_PC_OPS_WATER_TILE_SIZE       512
#define BH_PC_OPS_WATER_UV_WRAP         4096
#define BH_PC_OPS_WATER_OFFSET_STEP     0x100
#define BH_PC_OPS_WATER_WAVE_TIME_SCALE 0x2BCU
#define BH_PC_OPS_WATER_PHASE_X         0x58AC
#define BH_PC_OPS_WATER_PHASE_Z         0x9B14
#define BH_PC_OPS_WATER_TRIG_SCALE      32768.0
#define BH_PC_OPS_WATER_PROXIMITY_F     128.0f
#define BH_PC_OPS_WATER_PLAYER_RANGE    0x100
#define BH_PC_OPS_WATER_PLAYER_Y_PAD    0x10
#define BH_PC_OPS_WATER_SHALLOW_PAD     0x20
#define BH_PC_OPS_WATER_FLAG_VISIBLE    0x01U
#define BH_PC_OPS_WATER_FLAG_SHALLOW    0x02U
#define BH_PC_OPS_WATER_FLAG_INIT       0x04U
#define BH_PC_OPS_WATER_FLAG_CLR_INIT   0xFBU
#define BH_PC_OPS_WATER_LOD_HALF        0x40
#define BH_PC_OPS_WATER_LOD_BASE        0x78
#define BH_PC_OPS_WATER_ERA_STRIDE      6U

/* Era boundary barrier rendering constants (PlayerControl_032). */
#define BH_PC_OPS_WALL_ERA_TABLE_BYTES  0x80U
#define BH_PC_OPS_WALL_PTS_ERA_BYTES    0xC0U
#define BH_PC_OPS_WALL_COUNT_PER_ENTRY  8
#define BH_PC_OPS_WALL_SUBDIVS          4
#define BH_PC_OPS_WALL_SUBDIV_PROBES    9
#define BH_PC_OPS_WALL_MIN_Y_INIT       0x7D00
#define BH_PC_OPS_WALL_MID_Y            0x0BB8
#define BH_PC_OPS_WALL_TOP_Y            0x0FA0
#define BH_PC_OPS_WALL_UV_MOD           32000U
#define BH_PC_OPS_WALL_VTX_BATCH_BYTES  0x80U
#define BH_PC_OPS_WALL_RGB_R            0x46U
#define BH_PC_OPS_WALL_RGB_G            0x46U
#define BH_PC_OPS_WALL_RGB_B            0x96U

/* Hazard tile interaction and aura effect constants (PlayerControl_033..036). */
#define BH_PC_OPS_HAZARD_TYPE_MIN       8
#define BH_PC_OPS_HAZARD_TYPE_MAX       0x0D
#define BH_PC_OPS_HAZARD_SECTOR_ID      7
#define BH_PC_OPS_HAZARD_TILE_CLEAR     0xFC3FU
#define BH_PC_OPS_HAZARD_TILE_MARK      0x0380U
#define BH_PC_OPS_HAZARD_STICK_MIN      0x11
#define BH_PC_OPS_HAZARD_ERA_JAVA       2
#define BH_PC_OPS_HAZARD_VEH_KIND_AIR   7
#define BH_PC_OPS_HAZARD_VEH_KIND_FOOT  0
#define BH_PC_OPS_AURA_RING_SEGMENTS    10
#define BH_PC_OPS_AURA_VTX_COUNT        21
#define BH_PC_OPS_AURA_VTX_BATCH_BYTES  0x150U
#define BH_PC_OPS_AURA_MTX_BYTES        0x40U
#define BH_PC_OPS_AURA_ALPHA_MAX        0x80
#define BH_PC_OPS_PORTAL_WORD_STRIDE    0x0CU
#define BH_PC_OPS_PORTAL_ERA_STRIDE     0x50U
#define BH_PC_OPS_PORTAL_MAX_BITS       16
#define BH_PC_OPS_PORTAL_STATE_DONE     0x50

/* F3DEX / RDP display list command words used by terrain, water, barriers, and auras. */
#define BH_PC_OPS_GFX_SP_MTX_PUSH_MUL   0x01040040U
#define BH_PC_OPS_GFX_SP_MOVEMEM_L1     0x03860010U
#define BH_PC_OPS_GFX_SP_MOVEMEM_L2     0x03880010U
#define BH_PC_OPS_GFX_SP_VTX_27         0x04006DAFU
#define BH_PC_OPS_GFX_SP_VTX_8          0x0400207FU
#define BH_PC_OPS_GFX_SP_VTX_21         0x0400554FU
#define BH_PC_OPS_GFX_SP_DL             0x06000000U
#define BH_PC_OPS_GFX_SP_2TRIS          0xB1000000U
#define BH_PC_OPS_GFX_SP_CLEAR_GEOM     0xB6000000U
#define BH_PC_OPS_GFX_SP_SET_GEOM       0xB7000000U
#define BH_PC_OPS_GFX_SP_SETOTHERMODE_L 0xB900031DU
#define BH_PC_OPS_GFX_SP_SETOTHERMODE_H 0xBA000000U
#define BH_PC_OPS_GFX_SP_TEXTURE_ON     0xBB000001U
#define BH_PC_OPS_GFX_SP_TEXTURE_TILE1  0xBB000101U
#define BH_PC_OPS_GFX_SP_TEXTURE_MIP    0xBB000801U
#define BH_PC_OPS_GFX_SP_NUMLIGHTS_2    0xBC000002U
#define BH_PC_OPS_NUMLIGHTS_2_ARG       0x80000040U
#define BH_PC_OPS_GFX_SP_POPMTX         0xBD000000U
#define BH_PC_OPS_GFX_SP_1TRI           0xBF000000U
#define BH_PC_OPS_GFX_DP_LOADSYNC       0xE6000000U
#define BH_PC_OPS_GFX_DP_PIPESYNC       0xE7000000U
#define BH_PC_OPS_GFX_DP_TILESYNC       0xE8000000U
#define BH_PC_OPS_GFX_DP_SETBLENDCOLOR  0xEA000000U
#define BH_PC_OPS_GFX_DP_SETPRIMDEPTH   0xEB000000U
#define BH_PC_OPS_GFX_DP_LOADTLUT       0xF0000000U
#define BH_PC_OPS_GFX_DP_SETTILESIZE    0xF2000000U
#define BH_PC_OPS_GFX_DP_LOADBLOCK      0xF3000000U
#define BH_PC_OPS_GFX_DP_SETTILE        0xF5000000U
#define BH_PC_OPS_GFX_DP_SETPRIMCOLOR   0xFA00FFFFU
#define BH_PC_OPS_GFX_DP_SETENVCOLOR    0xFB000000U
#define BH_PC_OPS_GFX_DP_SETCOMBINE     0xFC000000U
#define BH_PC_OPS_GFX_DP_SETTIMG_TLUT   0xFD100000U
#define BH_PC_OPS_GFX_DP_SETTIMG_CI8    0xFD700000U
#define BH_PC_OPS_GFX_DP_SETTIMG_RGBA16 0xFD900000U

/* Union for converting between 32-bit guest addresses and typed pointers without casts. */
typedef union BhPcOpsAddrConv {
    u32 u32_val;
    s32 s32_val;
    uintptr_t addr;
    void *ptr;
} BhPcOpsAddrConv;

/* 8-byte RSP/RDP display list command entry. */
typedef struct BhPcOpsGfxCmd {
    u32 word0;
    u32 word1;
} BhPcOpsGfxCmd;

/* 16-byte N64 RSP terrain/effect vertex entry. */
typedef struct BhPcOpsVtx {
    s16 x;
    s16 y;
    s16 z;
    s16 flag;
    s16 s;
    s16 t;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} BhPcOpsVtx;

/* 0x12-byte land-ring visual effect slot in gArenaWork_0335. */
typedef struct BhPcOpsLandRing {
    s16 coord_00;       /* 0x00: Origin X coordinate */
    s16 coord_02;       /* 0x02: Origin Z coordinate */
    s16 param_04;       /* 0x04: Current inner radius/size parameter */
    s16 param_06;       /* 0x06: Outer radius/size parameter */
    u8 state_08;        /* 0x08: Active intensity/state (0 = free slot) */
    u8 color_r;         /* 0x09: Base red color channel */
    u8 color_g;         /* 0x0A: Base green color channel */
    u8 color_b;         /* 0x0B: Base blue color channel */
    s16 param_0C;       /* 0x0C: Radius growth step */
    s16 param_0E;       /* 0x0E: Intensity fade step */
    u16 flags_10;       /* 0x10: Start delay countdown in frames */
} BhPcOpsLandRing;

/* 0x968-byte terrain ring buffer header/origin view at gArenaWork_0332. */
typedef struct BhPcOpsTerrainRingView {
    u8 data_000[0x964]; /* 0x000..0x963: Cell array and ring indices */
    u8 origin_x;        /* 0x964: Active grid origin X tile */
    u8 origin_z;        /* 0x965: Active grid origin Z tile */
    u8 data_966[2];     /* 0x966..0x967: Wave offset and reserved byte */
} BhPcOpsTerrainRingView;

/* 0x44-byte camera/viewpoint target slot in gBhState_0213. */
typedef struct BhPcOpsCamTargetSlot {
    u8 data_00[0x3C];   /* 0x00..0x3B: Preceding camera target fields */
    s16 target_x;       /* 0x3C: Water grid center X */
    s16 target_z;       /* 0x3E: Water grid center Z */
    u8 data_40[4];      /* 0x40..0x43: Trailing camera target bytes */
} BhPcOpsCamTargetSlot;

/* 6-byte per-era water environment and primary RGB entry preceding gGameData_0168. */
typedef struct BhPcOpsWaterColorEntry {
    u8 env_r;           /* 0x00: Environment color red */
    u8 env_g;           /* 0x01: Environment color green */
    u8 env_b;           /* 0x02: Environment color blue */
    u8 prim_r;          /* 0x03: Primary color red */
    u8 prim_g;          /* 0x04: Primary color green */
    u8 prim_b;          /* 0x05: Primary color blue */
} BhPcOpsWaterColorEntry;

/* Floating-point camera eye position view at gArenaWork_0485 and gBhState_0214. */
typedef struct BhPcOpsCamPos {
    f32 pos_x;          /* 0x00: Camera world X */
    f32 pos_y;          /* 0x04: Camera world Y */
    f32 pos_z;          /* 0x08: Camera world Z */
} BhPcOpsCamPos;

/* Player/vehicle runtime state view pointed to by gBhState_0019. */
typedef struct BhPcOpsPlayerVehicle {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 data_06[0x14];   /* 0x06..0x19: Intermediate vehicle/player state */
    u8 kind_1A;         /* 0x1A: Vehicle/player kind (0 = on foot, 7 = aircraft) */
    u8 data_1B[5];      /* 0x1B..0x1F: Intermediate vehicle/player bytes */
    u16 flags_20;       /* 0x20: Status bitmask (bit 1 blocks hazard trigger) */
    s16 rot_22;         /* 0x22: Pitch rotation perturbation */
    s16 rot_24;         /* 0x24: Roll rotation perturbation */
    s16 rot_26;         /* 0x26: Yaw rotation perturbation */
    u8 data_28[0x30];   /* 0x28..0x57: Remaining physics state */
    f32 vel_y_58;       /* 0x58: Vertical velocity */
} BhPcOpsPlayerVehicle;

/* 4-byte era boundary endpoint coordinate in gGameData_0368. */
typedef struct BhPcOpsWallPoint {
    s16 tile_x;         /* 0x00: Boundary point tile X */
    s16 tile_z;         /* 0x02: Boundary point tile Z */
} BhPcOpsWallPoint;

/* 2-byte era boundary segment index pair in gGameData_0369. */
typedef struct BhPcOpsWallSegment {
    s8 start_idx;       /* 0x00: Start point index (-1 = empty) */
    s8 end_idx;         /* 0x01: End point index */
} BhPcOpsWallSegment;

/* 4-byte controller stick input view at gBhState_0025. */
typedef struct BhPcOpsInputStick {
    u8 data_00[2];      /* 0x00..0x01: Button state bytes */
    s8 stick_x;         /* 0x02: Analog stick X axis */
    s8 stick_y;         /* 0x03: Analog stick Y axis */
} BhPcOpsInputStick;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct BhPcOpsActor {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 data_06[0x14];   /* 0x06..0x19: Intermediate actor fields */
    u8 type_id;         /* 0x1A: Actor archetype index */
    u8 data_1B[0x35];   /* 0x1B..0x4F: Trailing actor fields */
} BhPcOpsActor;

/* 0x68-byte actor archetype descriptor in gArenaWork_0011. */
typedef struct BhPcOpsActorTypeInfo {
    u16 radius;         /* 0x00: Destruction/bounding radius */
    u8 data_02[0x66];   /* 0x02..0x67: Remaining archetype data */
} BhPcOpsActorTypeInfo;

/* 0x0A-byte era portal entry in gBhConst_0002. */
typedef struct BhPcOpsPortalEntry {
    s16 tile_x;         /* 0x00: Portal map tile X */
    s16 pos_y;          /* 0x02: Portal world Y */
    s16 tile_z;         /* 0x04: Portal map tile Z */
    s8 anim_state;      /* 0x06: Activation animation counter */
    u8 data_07[3];      /* 0x07..0x09: Trailing portal bytes */
} BhPcOpsPortalEntry;

#endif /* PLAYER_PLAYER_CONTROL_AND_COMBAT_OPS_H */
