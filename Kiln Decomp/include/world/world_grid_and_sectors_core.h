#ifndef WORLD_WORLD_GRID_AND_SECTORS_CORE_H
#define WORLD_WORLD_GRID_AND_SECTORS_CORE_H

#include "common.h"

/* World sector/cell grid dimensions and coordinate conversion constants. */
#define BH_WG_SECTOR_GRID_DIM           64
#define BH_WG_CELL_GRID_HALF            0x80
#define BH_WG_WORLD_ORIGIN_OFFSET       0x8000
#define BH_WG_CELL_SHIFT                8
#define BH_WG_SUBCELL_SHIFT             7
#define BH_WG_SECTOR_CELLS              16
#define BH_WG_SECTOR_EMPTY              0xFFU
#define BH_WG_PROP_POOL_COUNT           0x96

/* Packed 16-bit cell nibble encoding (4 sub-props per 256x256 cell). */
#define BH_WG_NIBBLE_BITS               4
#define BH_WG_NIBBLE_MASK               0xF
#define BH_WG_GROWTH_STAGE_STRIDE       3
#define BH_WG_PROP_BILLBOARD_MIN        0x0E
#define BH_WG_PROP_BILLBOARD_HEAVY      0x0E
#define BH_WG_PROP_BILLBOARD_LIGHT      0x0F

/* Sub-quadrant indices within a 256x256 world cell. */
enum BhWgSubQuadrant {
    BH_WG_SUBQUAD_NW = 0,
    BH_WG_SUBQUAD_NE = 1,
    BH_WG_SUBQUAD_SW = 2,
    BH_WG_SUBQUAD_SE = 3
};

/* Prop destruction hardness and era table strides in gGameData_0031. */
#define BH_WG_ERA_PROP_STRIDE           16
#define BH_WG_PROP_HARDNESS_INDESTRUCTIBLE 2
#define BH_WG_PROP_HARDNESS_11          0x11
#define BH_WG_PROP_HARDNESS_15          0x15

/* Impact orientation, terrain slope sampling, and prop animation kinds. */
#define BH_WG_QUADRANT_BIAS             0x2000
#define BH_WG_QUADRANT_SHIFT            14
#define BH_WG_SLOPE_SAMPLE_DIST         100.0f
#define BH_WG_SLOPE_SAMPLE_DIST_D       100.0
#define BH_WG_TRIG_SCALE                32768.0
#define BH_WG_TRIG_SCALE_F              32768.0f
#define BH_WG_HALF_CIRCLE_DEG           180.0
#define BH_WG_RIGHT_ANGLE_DEG           90.0
#define BH_WG_ANIM_SWAY                 2
#define BH_WG_ANIM_FALL                 3

/* Billboard barrier collision thresholds and fall yaw outputs in WorldGrid_012. */
#define BH_WG_ERA_3                     3
#define BH_WG_ENTITY_TYPE_8             8U
#define BH_WG_ENTITY_TYPE_9             9U
#define BH_WG_VEHICLE_MODE_TAG          (-2)
#define BH_WG_IMPULSE_THRESH_LIGHT      0x7531
#define BH_WG_IMPULSE_THRESH_HEAVY      0x249F1
#define BH_WG_YAW_EAST                  0
#define BH_WG_YAW_SOUTH                 0x4000
#define BH_WG_YAW_WEST                  0x8000
#define BH_WG_YAW_NORTH                 (-0x4000)

/* 16-byte N64 vertex record used by billboard wall/fence props. */
typedef struct BhWorldPropVtx {
    s16 x;                      /* 0x00: World X coordinate */
    s16 y;                      /* 0x02: World Y coordinate */
    s16 z;                      /* 0x04: World Z coordinate */
    s16 flag;                   /* 0x06: Vertex flag */
    s16 s;                      /* 0x08: Texture S coordinate */
    s16 t;                      /* 0x0A: Texture T coordinate */
    u8 r;                       /* 0x0C: Vertex red shade */
    u8 g;                       /* 0x0D: Vertex green shade */
    u8 b;                       /* 0x0E: Vertex blue shade */
    u8 a;                       /* 0x0F: Vertex alpha */
} BhWorldPropVtx;

/* Shared 0x40-byte render payload within each prop pool slot. */
typedef union BhWorldPropRender {
    u8 mtx_bytes[0x40];         /* Model transform matrix bytes for 3D mesh props */
    BhWorldPropVtx vtx[4];      /* Quad vertices for billboard props */
} BhWorldPropRender;

/* 0x50-byte prop pool slot stored in the 150-entry table at gArenaWork_0851. */
typedef struct BhWorldPropSlot {
    s8 type_id;                 /* 0x00: Prop type ID (1..13 = mesh, 14..15 = billboard) */
    s8 cell_idx;                /* 0x01: 4x4 sub-cell index within sector (0..15) */
    s8 sector_slot;             /* 0x02: Active 5x5 sector slot (0..24), or -1 if unused */
    s8 sub_idx;                 /* 0x03: Sub-prop nibble index within cell (0..3) */
    s16 pos_x;                  /* 0x04: World X coordinate */
    s16 pos_z;                  /* 0x06: World Z coordinate */
    u32 gfx_addr;               /* 0x08: Segment display list (mesh) or texture (billboard) */
    u32 slot_0C;                /* 0x0C: Unused prop header word */
    BhWorldPropRender render;   /* 0x10..0x4F: Matrix or 4-vertex billboard quad */
} BhWorldPropSlot;

/* 0x5C-byte dynamic actor/vehicle entity record passed to WorldGrid_012. */
typedef struct BhWorldEntity {
    s16 pos_x;                  /* 0x00: Integer world X coordinate */
    s16 pos_y;                  /* 0x02: Integer world Y coordinate */
    s16 pos_z;                  /* 0x04: Integer world Z coordinate */
    u8 data_06[7];              /* 0x06..0x0C: Heading and orientation bytes */
    s8 mode_tag_0D;             /* 0x0D: Low byte of mode tag (-2 = vehicle speed helper) */
    s16 move_yaw;               /* 0x0E: Movement heading binary angle */
    s16 move_pitch;             /* 0x10: Movement pitch binary angle */
    s16 speed_fixed;            /* 0x12: Signed forward speed */
    u8 data_14[6];              /* 0x14..0x19: Intermediate entity bytes */
    u8 type_id;                 /* 0x1A: Actor or vehicle archetype index */
    u8 data_1B[0x41];           /* 0x1B..0x5B: Remaining entity state bytes */
} BhWorldEntity;

/* 0x70-byte actor/vehicle archetype descriptor returned by AlienHarvesters_101. */
typedef struct BhWorldArchetype {
    u8 data_00[0x32];           /* 0x00..0x31: Leading archetype fields */
    u16 mass_32;                /* 0x32: Mass / collision impulse scale factor */
    u8 data_34[0x3C];           /* 0x34..0x6F: Trailing archetype fields */
} BhWorldArchetype;

/* Typed ABI adapters for AlienHarvesters_101 and AlienHarvesters_104 whose bh_prototypes.h stubs omit args/returns. */
typedef void *(*BhWgArchetypeLookupFn)(s16 *entity_words);
typedef f32 (*BhWgHorizSpeedFn)(s16 *entity_words);

typedef union BhWgFnBridge {
    void (*void_noarg_fn)(void);
    void (*void_entity_fn)(s16 *entity_words);
    BhWgArchetypeLookupFn lookup_fn;
    BhWgHorizSpeedFn speed_fn;
} BhWgFnBridge;

#endif /* WORLD_WORLD_GRID_AND_SECTORS_CORE_H */
