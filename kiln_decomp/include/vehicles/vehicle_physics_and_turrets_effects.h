#ifndef VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_EFFECTS_H
#define VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_EFFECTS_H

#include "common.h"
#include "types/bh_structs.h"

/* Building spatial hash table, pool limits, and sentinel values. */
#define BH_VPTE_HASH_TABLE_SIZE             6500
#define BH_VPTE_HASH_STEP_INIT              0x17
#define BH_VPTE_MAX_HASH_PROBES             0x11
#define BH_VPTE_MAX_HASH_WARNINGS           0x10U
#define BH_VPTE_HASH_KEY_EMPTY              0xFFFFU
#define BH_VPTE_INDEX_NONE                  0xFFU
#define BH_VPTE_BLD_INVALID                 (-1)
#define BH_VPTE_BUILDING_LAST_IDX           254
#define BH_VPTE_BLD_TYPE_EMPTY              0x1FU
#define BH_VPTE_MAX_HEIGHTMAP_TYPE          0x19
#define BH_VPTE_TAG_TYPE_MASK               0x7F
#define BH_VPTE_TAG_DESTROYED_BIT           0x80U
#define BH_VPTE_TERRAIN_BUILDING_FLAG       0x0800
#define BH_VPTE_TILE_SHIFT                  8
#define BH_VPTE_COORD_BYTE_MASK             0xFF
#define BH_VPTE_SUBTILE_SHIFT               2

/* Building flags and archetype capability bits. */
#define BH_VPTE_BLD_FLAG_SWAP_EXTENTS       0x00000001U
#define BH_VPTE_BLD_FLAG_ROT_MASK           0x00000003U
#define BH_VPTE_BLD_FLAG_ACTIVE             0x00001000U
#define BH_VPTE_BLD_FLAG_INDESTRUCTIBLE     0x01000000U
#define BH_VPTE_BLD_FLAG_SHIFT              12U
#define BH_VPTE_BTYPE_FLAG_HEIGHTMAP_EXACT  0x08U
#define BH_VPTE_BTYPE_FLAG_RENDERED         0x10U

/* Building heightmap cache ring buffer and depth-decode constants. */
#define BH_VPTE_HEIGHTMAP_SLOT_COUNT        8
#define BH_VPTE_HEIGHTMAP_DIM               64
#define BH_VPTE_HEIGHTMAP_SAMPLES           4096
#define BH_VPTE_HEIGHTMAP_STRIDE_SHIFT      6
#define BH_VPTE_HEIGHTMAP_SLOT_SHIFT        12
#define BH_VPTE_HEIGHTMAP_RENDER_DELAY      2
#define BH_VPTE_HEIGHTMAP_INVALID_VAL       0xFFFFU
#define BH_VPTE_DEPTH_BAND_SHIFT            13
#define BH_VPTE_DEPTH_MANTISSA_SHIFT        2
#define BH_VPTE_DEPTH_MANTISSA_MASK         0x7FF
#define BH_VPTE_DEPTH_RESULT_SHIFT          3
#define BH_VPTE_DEPTH_MAX_NORM              32767.0
#define BH_VPTE_F64_TO_U32_LIMIT            4294967296.0

/* Heightmap ortho camera, scaling, and special-case height override constants. */
#define BH_VPTE_ORTHO_HALF_EXTENT           64.0f
#define BH_VPTE_ORTHO_SCALE_NUM             256.0
#define BH_VPTE_ORTHO_SCALE_UNIT            128.0
#define BH_VPTE_SCALE_Y_UNIT                0x100
#define BH_VPTE_ROT_Y_180                   (-0x8000)
#define BH_VPTE_ROT_Z_90                    0x4000
#define BH_VPTE_RADAR_THRESHOLD_ANGLE       0x0401
#define BH_VPTE_RADAR_DEFAULT_HEIGHT        0x03E8
#define BH_VPTE_BRIDGE_WALL_SUBTILE_MAX     7
#define BH_VPTE_BRIDGE_GAP_OFFSET           0xE6
#define BH_VPTE_GAME_STATE_3                3
#define BH_VPTE_WALL_EMPTY_GRID_X           5.0f
#define BH_VPTE_GRID_HALF_SPAN              32.0
#define BH_VPTE_GRID_MAX_COORD              63.0f
#define BH_VPTE_GRID_MAX_COORD_D            63.0
#define BH_VPTE_SLOPE_GRID_Z_MIN            48.0
#define BH_VPTE_SLOPE_GRID_Z_TOP            64.0
#define BH_VPTE_SLOPE_HEIGHT_SCALE          1.93333
#define BH_VPTE_SLOPE_HEIGHT_BASE           16.0
#define BH_VPTE_ERA1_DOOR_X_MIN             23.0f
#define BH_VPTE_ERA1_DOOR_X_MAX             41.0f
#define BH_VPTE_ERA1_DOOR_Z_MIN             45.0f
#define BH_VPTE_ERA2_DOOR_X_MIN             26.0f
#define BH_VPTE_ERA2_DOOR_X_MAX             38.0f
#define BH_VPTE_ERA2_DOOR_Z_MIN             55.0f
#define BH_VPTE_ERA2_ALT_X_MIN              21.0f
#define BH_VPTE_ERA2_ALT_X_MAX              43.0f
#define BH_VPTE_ERA2_ALT_Z_MIN              51.0f
#define BH_VPTE_ERA2_GATE_TILE_X            0x45
#define BH_VPTE_ERA2_GATE_TILE_Z            0x12
#define BH_VPTE_ERA2_GATE_BIT_IDX           0x0F
#define BH_VPTE_ERA3_DOOR_X_MIN             19.0f
#define BH_VPTE_ERA3_DOOR_X_MAX             45.0f

/* F3DEX / RDP display list opcodes and parameters for heightmap offscreen rendering. */
#define BH_VPTE_PHYS_ADDR_MASK              0x1FFFFFFFU
#define BH_VPTE_MTX_BYTES                   0x40
#define BH_VPTE_GFX_MTX_MV_NOPUSH           0x01030040U
#define BH_VPTE_GFX_MTX_MV_PUSH             0x01040040U
#define BH_VPTE_GFX_MTX_PROJ_LOAD           0x01060040U
#define BH_VPTE_GFX_SEGMENT                 0x03800010U
#define BH_VPTE_GFX_DL                      0x06000000U
#define BH_VPTE_GFX_CLR_GEOM                0xB6000000U
#define BH_VPTE_GFX_SET_GEOM                0xB7000000U
#define BH_VPTE_GFX_SETOTHERMODE_L          0xB900031DU
#define BH_VPTE_GFX_SETOTHERMODE_H          0xBA001402U
#define BH_VPTE_GFX_TEXTURE                 0xBB000000U
#define BH_VPTE_GFX_SETCONVERT              0xBC000404U
#define BH_VPTE_GFX_SETCONVERT_K1           0xBC000C04U
#define BH_VPTE_GFX_SETCONVERT_K2           0xBC001404U
#define BH_VPTE_GFX_SETCONVERT_K3           0xBC001C04U
#define BH_VPTE_GFX_POPMTX                  0xBD000000U
#define BH_VPTE_GFX_RDPPIPESYNC             0xE7000000U
#define BH_VPTE_GFX_SETSCISSOR              0xED000000U
#define BH_VPTE_GFX_FILLRECT                0xF60FC0FCU
#define BH_VPTE_GFX_SETFILLCOLOR            0xF7000000U
#define BH_VPTE_GFX_SETCOMBINE_HI           0xFCFFFFFFU
#define BH_VPTE_GFX_SETCOMBINE_LO           0xFFFE793CU
#define BH_VPTE_GFX_SETZIMG                 0xFE000000U
#define BH_VPTE_GFX_SETCIMG_16B             0xFF10003FU
#define BH_VPTE_GFX_GEOM_ALL                0xFFFFFFFFU
#define BH_VPTE_GFX_GEOM_ZBUF_CULL          0x00000204U
#define BH_VPTE_GFX_GEOM_SHADE_ZBUF         0x00020001U
#define BH_VPTE_GFX_SCISSOR_64X64           0x00100100U
#define BH_VPTE_GFX_OMH_FILL_MODE           0x00300000U
#define BH_VPTE_GFX_OML_Z_OPA_SURF          0x00552078U
#define BH_VPTE_GFX_FILL_Z_MAX              0xFFFCFFFCU
#define BH_VPTE_GFX_TEX_HALF_SCALE          0x80008000U

/* Building 90-degree rotation quadrants (flags & 3). */
typedef enum BhVpteRotQuadrant {
    BH_VPTE_ROT_0   = 0,
    BH_VPTE_ROT_90  = 1,
    BH_VPTE_ROT_180 = 2,
    BH_VPTE_ROT_270 = 3
} BhVpteRotQuadrant;

/* Era identifiers checked during heightmap cutout overrides. */
typedef enum BhVpteEraId {
    BH_VPTE_ERA_1 = 1,
    BH_VPTE_ERA_2 = 2,
    BH_VPTE_ERA_3 = 3
} BhVpteEraId;

/* Union for converting between addresses and pointers without plain pointer casts. */
typedef union BhVpteAddrConv {
    uintptr_t addr;
    void *ptr;
} BhVpteAddrConv;

/* Union bridges for bh_sdk.h / bh_prototypes.h declarations whose binary ABIs differ. */
typedef union BhVpteSdkOrthoBridge {
    void (*sdk_lookat_fn)(
        void *m,
        f32 x_eye,
        f32 y_eye,
        f32 z_eye,
        f32 x_at,
        f32 y_at,
        f32 z_at,
        f32 x_up,
        f32 y_up,
        f32 z_up
    );
    void (*ortho_fn)(void *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);
} BhVpteSdkOrthoBridge;

typedef union BhVpteFnBridge {
    void (*void_fn)(void);
    s32 (*test_bitmask_fn)(s32 group_idx, u32 bit_idx);
    void *(*void_ptr_one_fn)(void *p0);
    void *(*strip_bones_fn)(void *dl_ptr, s32 mode);
} BhVpteFnBridge;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhVpteGfxCmd {
    u32 word0;                  /* 0x00: Upper command word */
    u32 word1;                  /* 0x04: Lower command word or address */
} BhVpteGfxCmd;

/* 8-byte depth-buffer decode band entry in gGameData_0282. */
typedef struct BhVpteDepthDecodeEntry {
    s32 shift;                  /* 0x00: Mantissa left shift count */
    s32 bias;                   /* 0x04: Fixed-point band base bias */
} BhVpteDepthDecodeEntry;

/* 0x18-byte building instance entry in gBhState_0015. */
typedef struct BhVpteBuilding {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 type_id;                 /* 0x06: Building archetype index into gArenaWork_0105 */
    u8 occupant_count;          /* 0x07: Assigned occupant count */
    u32 flags;                  /* 0x08: Rotation quadrant and active/state flags */
    u8 data_0C[0x03];           /* 0x0C..0x0E: Animation timer and auxiliary state bytes */
    s8 health;                  /* 0x0F: Current structural health */
    u8 data_10[0x08];           /* 0x10..0x17: Zone and attachment state bytes */
} BhVpteBuilding;

/* 0x20-byte building archetype entry in gArenaWork_0105. */
typedef struct BhVpteBuildingType {
    u32 model_dl;               /* 0x00: Intact segmented display list */
    u32 destroyed_dl;           /* 0x04: Destroyed segmented display list */
    u8 data_08[0x08];           /* 0x08..0x0F: Intermediate archetype metadata */
    s16 half_width;             /* 0x10: Local X half-extent */
    s16 half_depth;             /* 0x12: Local Z half-extent */
    s16 height;                 /* 0x14: Vertical height */
    u8 data_16[0x04];           /* 0x16..0x19: Armor and durability metadata */
    u8 flags_1A;                /* 0x1A: Runtime heightmap/collision flags */
    u8 data_1B[0x05];           /* 0x1B..0x1F: Trailing archetype bytes */
} BhVpteBuildingType;

#endif /* VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_EFFECTS_H */
