#ifndef RENDER_SCENE_AND_MODELS_CORE_H
#define RENDER_SCENE_AND_MODELS_CORE_H

#include "common.h"

/* Physical address mask and N64 fixed-point / trig conversion constants. */
#define BH_SCENE_K0_PHYS_MASK          0x1FFFFFFFU
#define BH_SCENE_MTX_BYTES             0x40U
#define BH_SCENE_TRIG_SCALE            32768.0
#define BH_SCENE_FIXED16_ONE           65536.0f
#define BH_SCENE_QUARTER_TURN          0x4000
#define BH_SCENE_HALF_TURN             0x8000
#define BH_SCENE_ANGLE_WRAP_THRESH     0x8001

/* Map wall, grid tile, cloud, and radar overlay dimensions. */
#define BH_SCENE_MAP_WALL_COUNT        32
#define BH_SCENE_WALL_GROUP_SHIFT      3
#define BH_SCENE_WALL_ERA_STRIDE       64U
#define BH_SCENE_WALL_PTS_ERA_STRIDE   48U
#define BH_SCENE_MAP_GRID_DIM          8
#define BH_SCENE_MAP_TILE_BYTES        0x800
#define BH_SCENE_MAP_TILE_HALF         0x100
#define BH_SCENE_MAP_TILE_ORIGIN_BIAS  4
#define BH_SCENE_CLOUD_ROW_COUNT       9
#define BH_SCENE_CLOUD_ROW0_COLS       8
#define BH_SCENE_CLOUD_HALF_EXTENT     0x40
#define BH_SCENE_TEX_COORD_MIN         (-0x20)
#define BH_SCENE_TEX_COORD_MAX         0x7E0
#define BH_SCENE_MARKER_TEX_MAX        0x800

/* Map camera overview / zoom / fade constants (SceneAnd_008 / SceneAnd_009). */
#define BH_SCENE_ERA_STAGE_COUNT       5
#define BH_SCENE_MAP_FADE_FRAMES       0x6E
#define BH_SCENE_MAP_REVEAL_CUTOFF     0x32
#define BH_SCENE_MAP_BOUND_LIMIT       256.0f
#define BH_SCENE_MAP_DIST_MIN          0x78
#define BH_SCENE_MAP_DIST_MAX          0x352
#define BH_SCENE_PLAYER_DIST_MIN       0x50
#define BH_SCENE_PLAYER_DIST_MAX       0x12C
#define BH_SCENE_OVERVIEW_DIST_INIT    0x384
#define BH_SCENE_GEN_VIEW_DIST         0x154
#define BH_SCENE_PLAYER_VIEW_FAR       0x2710
#define BH_SCENE_ZOOM_STEP             0x0F
#define BH_SCENE_INTERP_STEP           0x200
#define BH_SCENE_INTERP_DONE           0x3FFF
#define BH_SCENE_BANNER_SLIDE_MAX      0x3C
#define BH_SCENE_BANNER_SLIDE_STEP     4
#define BH_SCENE_BANNER_Y_BASE         0xAE
#define BH_SCENE_BANNER_Y_BOTTOM       0xD4
#define BH_SCENE_WARP_DIST_DISABLED    0x186A0
#define BH_SCENE_ZONE_SEARCH_MAX_DIST  0x40
#define BH_SCENE_ACTOR_SLOT_COUNT      255
#define BH_SCENE_RADAR_SLOT_COUNT      32
#define BH_SCENE_RADAR_SLOT_WORDS      8
#define BH_SCENE_MINIMAP_CENTER        0x10
#define BH_SCENE_MINIMAP_HALF_SPAN     0x10
#define BH_SCENE_MINIMAP_RADIUS_SQ     0x100
#define BH_SCENE_MINIMAP_INNER_SQ      0x80
#define BH_SCENE_MINIMAP_ROW_STRIDE    0x10
#define BH_SCENE_HERO_MODEL_PARTS      0x10

/* Map interaction bitflags and button masks. */
#define BH_SCENE_FLAG_TELEPORT_READY   0x04
#define BH_SCENE_FLAG_WARP_ACTIVE      0x20
#define BH_SCENE_BTN_EXIT_MASK         0x5000
#define BH_SCENE_BTN_TOGGLE_VIEW       0x8000
#define BH_SCENE_BTN_NEXT_STAGE        0x20
#define BH_SCENE_BTN_WARP              0x10
#define BH_SCENE_BTN_ZOOM_IN           0x08
#define BH_SCENE_BTN_ZOOM_OUT          0x04

/* Entity type IDs checked during map blip and vehicle rendering. */
#define BH_SCENE_TYPE_ON_FOOT          0U
#define BH_SCENE_TYPE_BOMB_12          0x12U
#define BH_SCENE_TYPE_SKIP_18          0x18U
#define BH_SCENE_TYPE_SKIP_1A          0x1AU
#define BH_SCENE_ACTOR_DEAD_MASK       0x00100000U
#define BH_SCENE_SECTOR_ACTIVE_MASK    0xF0U

/* F3DEX / RDP display list command words used by map and model rendering. */
#define BH_SCENE_GFX_SP_MTX_MV_PUSH    0x01000040U
#define BH_SCENE_GFX_SP_MTX_PROJ_LOAD  0x01010040U
#define BH_SCENE_GFX_SP_MTX_MV_LOAD    0x01020040U
#define BH_SCENE_GFX_SP_MTX_PROJ_PUSH  0x01030040U
#define BH_SCENE_GFX_SP_MTX_MV_MUL     0x01040040U
#define BH_SCENE_GFX_SP_MOVEMEM_L1     0x03820010U
#define BH_SCENE_GFX_SP_MOVEMEM_L2     0x03840010U
#define BH_SCENE_GFX_SP_VTX_4          0x0400103FU
#define BH_SCENE_GFX_SP_DL             0x06000000U
#define BH_SCENE_GFX_SP_2TRIS          0xB1000204U
#define BH_SCENE_GFX_SP_CLEAR_GEOM     0xB6000000U
#define BH_SCENE_GFX_SP_SET_GEOM       0xB7000000U
#define BH_SCENE_GFX_SP_SETOTHERMODE_L 0xB900031DU
#define BH_SCENE_GFX_SP_SETOTHERMODE_L0 0xB9000002U
#define BH_SCENE_GFX_SP_SETOTHERMODE_H 0xBA000000U
#define BH_SCENE_GFX_SP_TEXTURE_OFF    0xBB000000U
#define BH_SCENE_GFX_SP_TEXTURE_ON     0xBB000001U
#define BH_SCENE_GFX_SP_PERSPNORM      0xBC00000EU
#define BH_SCENE_GFX_SP_SEG_BASE_06    0xBC001806U
#define BH_SCENE_GFX_SP_SEG_BASE_07    0xBC001C06U
#define BH_SCENE_GFX_SP_POPMTX         0xBD000000U
#define BH_SCENE_GFX_SP_1TRI           0xBF000000U
#define BH_SCENE_GFX_DP_LOADSYNC       0xE6000000U
#define BH_SCENE_GFX_DP_PIPESYNC       0xE7000000U
#define BH_SCENE_GFX_DP_TILESYNC       0xE8000000U
#define BH_SCENE_GFX_DP_LOADTLUT       0xF0000000U
#define BH_SCENE_GFX_DP_SETTILESIZE    0xF2000000U
#define BH_SCENE_GFX_DP_LOADBLOCK      0xF3000000U
#define BH_SCENE_GFX_DP_SETTILE_16B_LD 0xF5100000U
#define BH_SCENE_GFX_DP_SETTILE_16B_DR 0xF5101000U
#define BH_SCENE_GFX_DP_SETTILE_8B_LD  0xF5900000U
#define BH_SCENE_GFX_DP_SETTILE_8B_DR  0xF5800400U
#define BH_SCENE_GFX_DP_SETTILE_4B_LD  0xF5500000U
#define BH_SCENE_GFX_DP_SETTILE_4B_DR  0xF5400400U
#define BH_SCENE_GFX_DP_SETTILE_CI4_LD 0xF5700000U
#define BH_SCENE_GFX_DP_SETTILE_CI4_DR 0xF5600400U
#define BH_SCENE_GFX_DP_SETTILE_TLUT   0xF5000100U
#define BH_SCENE_GFX_DP_TEXRECT        0xF6000000U
#define BH_SCENE_GFX_DP_SETFILLCOLOR   0xF7000000U
#define BH_SCENE_GFX_DP_SETFOGCOLOR    0xF8000000U
#define BH_SCENE_GFX_DP_SETPRIMCOLOR   0xFA000000U
#define BH_SCENE_GFX_DP_SETCOMBINE     0xFCFFFFFFU
#define BH_SCENE_GFX_DP_SETCOMBINE_TXT 0xFC119623U
#define BH_SCENE_GFX_DP_SETCOMBINE_BLD 0xFCFF97FFU
#define BH_SCENE_GFX_DP_SETTIMG_16B    0xFD100000U
#define BH_SCENE_GFX_DP_SETTIMG_8B     0xFD900000U
#define BH_SCENE_GFX_DP_SETTIMG_4B     0xFD500000U
#define BH_SCENE_GFX_DP_SETTIMG_CI4    0xFD700000U
#define BH_SCENE_GFX_DP_SETZIMG        0xFE000000U
#define BH_SCENE_GFX_DP_SETCIMG_16B    0xFF10013FU

#define BH_SCENE_GFX_MODE_OPA_DECAL    0x00504240U
#define BH_SCENE_GFX_MODE_XLU_SURF     0x005041C8U
#define BH_SCENE_GFX_MODE_XLU_ZB       0x00552048U
#define BH_SCENE_GFX_MODE_LINE         0xC8112078U

/* Map camera view state in gArenaWork_0243 / gArenaWork_0244. */
typedef enum BhSceneMapCameraMode {
    BH_SCENE_CAM_OVERVIEW  = 0,
    BH_SCENE_CAM_PLAYER    = 1,
    BH_SCENE_CAM_STAGE     = 2,
    BH_SCENE_CAM_GENERATOR = 3
} BhSceneMapCameraMode;

/* Zone highlight color categories in BhSceneEraZoneEntry.color_type. */
typedef enum BhSceneZoneColorType {
    BH_SCENE_ZONE_COLOR_YELLOW = 0,
    BH_SCENE_ZONE_COLOR_WHITE  = 1,
    BH_SCENE_ZONE_COLOR_RED    = 2
} BhSceneZoneColorType;

/* Special objective actor types rendered on the map. */
typedef enum BhSceneObjectiveActorType {
    BH_SCENE_OBJECTIVE_TYPE_18 = 24,
    BH_SCENE_OBJECTIVE_TYPE_19 = 25,
    BH_SCENE_OBJECTIVE_TYPE_1A = 26
} BhSceneObjectiveActorType;

/* Function-pointer types for variadic / imperfectly-prototyped engine helpers. */
typedef void (*BhSceneFmtTextFn)(const char *fmt, ...);
typedef void (*BhSceneCopyFbFn)(void *src, void *dst);

/* Union converting between 32-bit guest addresses, pointers, and function pointers. */
typedef union BhSceneAddrConv {
    uintptr_t addr;
    void *ptr;
    BhSceneFmtTextFn fmt_text_fn;
    BhSceneCopyFbFn copy_fb_fn;
} BhSceneAddrConv;

/* 8-byte RSP/RDP display list command pair. */
typedef struct BhSceneGfxCmd {
    u32 word0;                  /* 0x00: High command word */
    u32 word1;                  /* 0x04: Low command word / physical address */
} BhSceneGfxCmd;

/* 16-byte N64 RSP vertex record. */
typedef struct BhSceneVtx {
    s16 x;                      /* 0x00: Local X coordinate */
    s16 y;                      /* 0x02: Local Y coordinate */
    s16 z;                      /* 0x04: Local Z coordinate */
    u16 flag;                   /* 0x06: Vertex flag */
    s16 s;                      /* 0x08: Texture S coordinate */
    s16 t;                      /* 0x0A: Texture T coordinate */
    u8 r;                       /* 0x0C: Vertex red / normal X */
    u8 g;                       /* 0x0D: Vertex green / normal Y */
    u8 b;                       /* 0x0E: Vertex blue / normal Z */
    u8 a;                       /* 0x0F: Vertex alpha */
} BhSceneVtx;

/* 20-byte (0x14) map camera view descriptor used by SceneAnd_007..009. */
typedef struct BhSceneMapView {
    s16 dist;                   /* 0x00: Camera orbit distance */
    s16 yaw;                    /* 0x02: Camera yaw angle */
    s16 pitch;                  /* 0x04: Camera pitch angle */
    s16 slot_06;                /* 0x06: Alignment halfword */
    f32 target_x;               /* 0x08: Look-at target X */
    f32 target_z;               /* 0x0C: Look-at target Z */
    f32 target_y;               /* 0x10: Look-at target Y */
} BhSceneMapView;

/* 10-byte (0x0A) stage camera definition in gGameData_0093 (5 per era). */
typedef struct BhSceneStageDef {
    s16 center_x;               /* 0x00: Stage map center X */
    s16 center_z;               /* 0x02: Stage map center Z */
    s16 span_x;                 /* 0x04: Stage camera pan span X */
    s16 span_z;                 /* 0x06: Stage camera pan span Z */
    s16 yaw;                    /* 0x08: Stage camera yaw angle (nonzero if valid) */
} BhSceneStageDef;

/* 50-byte (0x32) per-era stage camera block in gGameData_0093. */
typedef struct BhSceneEraStages {
    BhSceneStageDef stages[BH_SCENE_ERA_STAGE_COUNT];
} BhSceneEraStages;

/* 4-byte mission objective marker entry at gGameData_0095. */
typedef struct BhSceneMissionEntry {
    s8 pos_x;                   /* 0x00: Map marker X coordinate */
    s8 pos_z;                   /* 0x01: Map marker Z coordinate */
    u8 marker_size;             /* 0x02: Marker scale */
    u8 msg_id;                  /* 0x03: Comms dialogue/objective message ID */
} BhSceneMissionEntry;

/* 16-byte (0x10) era zone entry in gGameData_0364 (32 zones per era). */
typedef struct BhSceneEraZoneEntry {
    s8 map_x;                   /* 0x00: Zone map X coordinate */
    s8 map_z;                   /* 0x01: Zone map Z coordinate */
    s8 radius;                  /* 0x02: Zone marker radius */
    s8 color_type;              /* 0x03: Zone color category (BhSceneZoneColorType) */
    u32 name_addr;              /* 0x04: Guest address of zone name string */
    u8 data_08[4];              /* 0x08..0x0B: Intermediate zone fields */
    s16 kill_count;             /* 0x0C: Enemies killed in zone */
    u8 data_0E[2];              /* 0x0E..0x0F: Trailing zone bytes */
} BhSceneEraZoneEntry;

/* 512-byte (0x200) per-era table of 32 zone entries. */
typedef struct BhSceneEraZoneTable {
    BhSceneEraZoneEntry entries[0x20];
} BhSceneEraZoneTable;

/* 2-byte boundary wall segment index pair in gGameData_0369. */
typedef struct BhSceneWallSegment {
    s8 start_idx;               /* 0x00: Start point index (-1 if unused) */
    s8 end_idx;                 /* 0x01: End point index */
} BhSceneWallSegment;

/* 4-byte boundary wall vertex point in gGameData_0368. */
typedef struct BhSceneWallPoint {
    s16 x;                      /* 0x00: World X coordinate / 8 */
    s16 z;                      /* 0x02: World Z coordinate / -8 */
} BhSceneWallPoint;

/* 64-byte (0x40) skeletal animation part state anchored at gArenaWork_0463. */
typedef struct BhSceneAnimPart {
    s16 rot_x;                  /* 0x00: Part X rotation */
    s16 rot_y;                  /* 0x02: Part Y rotation */
    s16 rot_z;                  /* 0x04: Part Z rotation */
    s16 slot_06;                /* 0x06: Alignment halfword */
    f32 pos_x;                  /* 0x08: Part X translation */
    f32 pos_y;                  /* 0x0C: Part Y translation */
    f32 pos_z;                  /* 0x10: Part Z translation */
    u8 data_14[0x2C];           /* 0x14..0x3F: Keyframe interpolation tail */
} BhSceneAnimPart;

/* 80-byte (0x50) dynamic actor slot anchored at gBhState_0007. */
typedef struct BhSceneActor {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 yaw;                    /* 0x06: Heading yaw angle */
    u8 data_08[0x12];           /* 0x08..0x19: Intermediate actor fields */
    u8 type_id;                 /* 0x1A: Actor archetype ID */
    u8 data_1B;                 /* 0x1B: Zone filter byte */
    s16 health;                 /* 0x1C: Actor hit points */
    u8 data_1E[2];              /* 0x1E..0x1F: Alignment / timer bytes */
    u32 flags_20;               /* 0x20: Actor state bitflags */
    u8 data_24[0x2C];           /* 0x24..0x4F: Trailing actor fields */
} BhSceneActor;

/* 92-byte (0x5C) vehicle slot anchored at gBhState_0011 and pointed to by gBhState_0019. */
typedef struct BhSceneVehicle {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 yaw;                    /* 0x06: Heading yaw angle */
    u8 data_08[0x12];           /* 0x08..0x19: Intermediate vehicle fields */
    u8 type_id;                 /* 0x1A: Vehicle archetype ID (0 when on foot) */
    u8 data_1B[0x41];           /* 0x1B..0x5B: Trailing vehicle fields */
} BhSceneVehicle;

/* Dual framebuffer pointer table anchored at gBhState_0269. */
typedef struct BhSceneFbPair {
    u32 buffers[2];             /* 0x00: Active and inactive framebuffer addresses */
} BhSceneFbPair;

/* 32-byte (0x20) radar slot cleared by SceneAnd_010. */
typedef struct BhSceneRadarSlot {
    u32 words[BH_SCENE_RADAR_SLOT_WORDS];
} BhSceneRadarSlot;

#endif /* RENDER_SCENE_AND_MODELS_CORE_H */
