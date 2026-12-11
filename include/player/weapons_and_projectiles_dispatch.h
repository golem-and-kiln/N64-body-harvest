#ifndef PLAYER_WEAPONS_AND_PROJECTILES_DISPATCH_H
#define PLAYER_WEAPONS_AND_PROJECTILES_DISPATCH_H

#include "common.h"
#include "types/bh_structs.h"

/* Prop billboard raycast constants (WeaponsAnd_061). */
#define BH_WD_PROP_POOL_COUNT           150
#define BH_WD_PROP_BILLBOARD_MIN_KIND   0x0E
#define BH_WD_ERA_BILLBOARD_STRIDE      2
#define BH_WD_TEX_COORD_SCALE           0.00390625
#define BH_WD_TEX_GRID_DIM              32.0
#define BH_WD_TEX_MAX_INDEX             31.0
#define BH_WD_TEX_DIM_MASK              0x1F
#define BH_WD_TEX_ROW_SHIFT             5
#define BH_WD_TEX_SOLID_MASK            1

/* Raymarch, collision, and coordinate scaling constants (WeaponsAnd_062..WeaponsAnd_072). */
#define BH_WD_FIXED_SHIFT               8
#define BH_WD_FIXED_STEP                0x100
#define BH_WD_CELL_INVALID              (-0x8000)
#define BH_WD_INDEX_NONE                (-1)
#define BH_WD_RAY_FLAG_WATER_PLANE      0x01
#define BH_WD_RAY_FLAG_SKIP_BILLBOARDS  0x02
#define BH_WD_RAY_FLAG_SKIP_WAVE_BOXES  0x04
#define BH_WD_WEAPON_FLAG_NO_WATER      0x0100
#define BH_WD_WEAPON_FLAG_CEILING       0x0200
#define BH_WD_TAG_VEHICLE               (-2)
#define BH_WD_PROBE_SHIFT_VEHICLE       5
#define BH_WD_PROBE_SHIFT_DEFAULT       7
#define BH_WD_BBOX_PAD                  0xC8
#define BH_WD_DIST_SHIFT                2
#define BH_WD_DIST_INF                  0x7FFFFFFF
#define BH_WD_ACTOR_POOL_LAST           0xFE
#define BH_WD_ACTOR_Y_PAD               0x14
#define BH_WD_SPHERE_MIN_DIST_SQ        10.0f
#define BH_WD_SPHERE_RADIUS_SHIFT       4
#define BH_WD_ERA_SIBERIA               4
#define BH_WD_ERA_SPECIAL               5
#define BH_WD_ACTOR_TYPE_JITTER         0x0CU
#define BH_WD_MUZZLE_JITTER_MOD         8
#define BH_WD_MUZZLE_JITTER_STEP        5
#define BH_WD_MUZZLE_JITTER_BIAS        0x14
#define BH_WD_KNOCKBACK_MAX             0x40
#define BH_WD_KNOCKBACK_ARMOR_SHIFT     6
#define BH_WD_KNOCKBACK_ANGLE_FLIP      0x7FFF
#define BH_WD_KNOCKBACK_ANGLE_MASK      0xFFFFU
#define BH_WD_TRIG_HALF_SCALE           32768.0
#define BH_WD_RIGHT_ANGLE               0x4000
#define BH_WD_ENTITY_FLAG_KNOCKBACK     0x0001U
#define BH_WD_TRAIL_POINT_COUNT         0x18
#define BH_WD_TRAIL_SENTINEL            0x7FFF
#define BH_WD_PROJ_ACTIVE_FLAG          0x40
#define BH_WD_PROJ_STEP_INC             0.05
#define BH_WD_PROJ_GRAVITY              3.0f
#define BH_WD_PROJ_MAX_VEL_Y            100.0f
#define BH_WD_BLAST_BLDG_HIT_STATE      8
#define BH_WD_BLDG_DAMAGE_SHIFT         7

/* Return codes for WeaponsAnd_066 projectile query. */
#define BH_WD_QUERY_HIT_VEHICLE         6
#define BH_WD_QUERY_HIT_ACTOR           7
#define BH_WD_QUERY_HIT_TERRAIN         8

/* Hit outcome identifiers stored in BhWdHitResult.hit_type (gArenaWork_0727). */
typedef enum BhWdHitKind {
    BH_WD_HIT_NONE             = 0,
    BH_WD_HIT_GROUND           = 1,
    BH_WD_HIT_WATER            = 2,
    BH_WD_HIT_BUILDING         = 3,
    BH_WD_HIT_WAVE_BOX         = 4,
    BH_WD_HIT_VEHICLE          = 5,
    BH_WD_HIT_TERRAIN_OR_WALL  = 6,
    BH_WD_HIT_ACTOR            = 7,
    BH_WD_HIT_WEAKPOINT        = 8,
    BH_WD_HIT_TERRAIN_RAY      = 9,
    BH_WD_HIT_MISS_END         = 10,
    BH_WD_HIT_ZERO_LEN         = 11,
    BH_WD_HIT_CEILING          = 12,
    BH_WD_HIT_DEFAULT_FALLBACK = 13,
    BH_WD_HIT_WAVE_ALT         = 14
} BhWdHitKind;

/* Archetype collision volume shape modes in shape_flags_16 & 0x0F. */
typedef enum BhWdCollideShape {
    BH_WD_SHAPE_SPHERE         = 0,
    BH_WD_SHAPE_CYLINDER       = 1,
    BH_WD_SHAPE_OBB            = 2,
    BH_WD_SHAPE_MASK           = 0x0F,
    BH_WD_SHAPE_FLAG_CENTER_Y  = 0x10
} BhWdCollideShape;

/* Union for converting between 32-bit guest addresses and host pointers without plain casts. */
typedef union BhWdAddrConv {
    uintptr_t addr;
    void *ptr;
    void (*wave_cb_fn)(s32, s16);
} BhWdAddrConv;

/* Real signed $v0 query signature for WeaponsAnd_001 (-1 when outside buildings). */
typedef s32 (*BhWdBuildingQueryFn)(s16 pos_x, s16 pos_z, s16 *out_height);

/* Real s16-argument signature for TerrainCollision_107. */
typedef s32 (*BhWdTerrainRayFn)(
    s16 start_x,
    s16 start_y,
    s16 start_z,
    s32 *end_x,
    s32 *end_y,
    s32 *end_z,
    u8 *out_surface
);

/* 0x32-byte muzzle offset profile returned by AlienHarvesters_101. */
typedef struct BhWdMuzzleProfile {
    u8 data_00[0x20];   /* 0x00..0x1F: Leading vehicle/actor archetype metrics */
    Vec3s primary;      /* 0x20..0x25: Primary weapon muzzle offset */
    u8 data_26[0x06];   /* 0x26..0x2B: Intermediate profile bytes */
    Vec3s secondary;    /* 0x2C..0x31: Secondary weapon muzzle offset */
} BhWdMuzzleProfile;

typedef BhWdMuzzleProfile *(*BhWdMuzzleLookupFn)(s16 *entity_ptr);

/* Typed 64-bit multiplication bridge for __osPfsUpdateCrc (__ll_mul) declared unprototyped in bh_sdk.h. */
typedef u64 (*BhWdLlMulFn)(s32 a_hi, s32 a_lo, s32 b_hi, s32 b_lo);

/* 16-byte billboard quad vertex slice within BhWdPropSlot (0x10 bytes). */
typedef struct BhWdPropVtx {
    s16 x;              /* 0x00: Vertex world X coordinate */
    s16 y;              /* 0x02: Vertex world Y coordinate */
    s16 z;              /* 0x04: Vertex world Z coordinate */
    u8 data_06[0x0A];   /* 0x06..0x0F: Texture UV and color fields */
} BhWdPropVtx;

/* 0x50-byte prop pool slot stored in the 150-entry table at gArenaWork_0851. */
typedef struct BhWdPropSlot {
    s8 kind_00;         /* 0x00: Prop kind (>= 0x0E identifies billboard cutouts) */
    u8 data_01[0x07];   /* 0x01..0x07: Cell/sector coordinates */
    s32 tex_id_08;      /* 0x08: Segment address of billboard cutout bitmap */
    u32 slot_0C;        /* 0x0C: Unused header word */
    BhWdPropVtx vtx[4]; /* 0x10..0x4F: Billboard quad corner vertices */
} BhWdPropSlot;

/* 0x0C-byte era billboard texture repeat entry anchored at gGameData_0026. */
typedef struct BhWdBillboardScale {
    s16 repeat_count;   /* 0x00: Horizontal texture repeat multiplier */
    u8 data_02[0x0A];   /* 0x02..0x0B: Remaining entry bytes */
} BhWdBillboardScale;

/* 0x14-byte raycast/projectile hit record anchored at gArenaWork_0726. */
typedef struct BhWdHitResult {
    s16 pos_x;          /* 0x00: Hit world X coordinate */
    s16 pos_y;          /* 0x02: Hit world Y coordinate */
    s16 pos_z;          /* 0x04: Hit world Z coordinate */
    s16 slot_06;        /* 0x06: Reserved halfword */
    s32 hit_type;       /* 0x08: BhWdHitKind result code (gArenaWork_0727) */
    u32 hit_target;     /* 0x0C: 32-bit target pointer or box index (gArenaWork_0728) */
    u8 surface_type;    /* 0x10: Surface material byte from TerrainCollision_107 */
    u8 data_11[0x03];   /* 0x11..0x13: Alignment bytes */
} BhWdHitResult;

/* 0x30-byte wave collision box hit-callback view anchored at gArenaWork_0740. */
typedef struct BhWdWaveBoxHitSlot {
    u32 hit_cb_addr;    /* 0x00: 32-bit callback address (WaveAnd_003 for solid walls) */
    u8 data_04[0x2C];   /* 0x04..0x2F: Stride bytes to next box entry */
} BhWdWaveBoxHitSlot;

/* 0x18-byte building footprint slot anchored at gBhState_0015. */
typedef struct BhWdBuildingEntry {
    s16 pos_x;          /* 0x00: Building world X coordinate */
    s16 pos_y;          /* 0x02: Building base Y coordinate */
    s16 pos_z;          /* 0x04: Building world Z coordinate */
    u8 data_06[0x12];   /* 0x06..0x17: Remaining building entry bytes */
} BhWdBuildingEntry;

/* 0x5C-byte dynamic vehicle slot in gBhState_0011. */
typedef struct BhWdVehicleSlot {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 data_06[0x14];   /* 0x06..0x19: Orientation and speed fields */
    u8 type_id;         /* 0x1A: Index into 0x70-byte gArenaWork_0017 archetype table */
    u8 data_1B[0x41];   /* 0x1B..0x5B: Remaining vehicle slot bytes */
} BhWdVehicleSlot;

/* 0x70-byte vehicle archetype entry in gArenaWork_0017. */
typedef struct BhWdVehicleType {
    u8 data_00[0x08];   /* 0x00..0x07: Leading archetype fields */
    s32 radius_sq_08;   /* 0x08: Squared collision radius */
    u8 data_0C[0x0A];   /* 0x0C..0x15: Intermediate archetype fields */
    u8 shape_flags_16;  /* 0x16: Low nibble encodes BhWdCollideShape */
    u8 data_17[0x1B];   /* 0x17..0x31: Intermediate archetype fields */
    u16 armor_32;       /* 0x32: Knockback resistance divisor (gArenaWork_0829) */
    u8 data_34[0x04];   /* 0x34..0x37: Intermediate archetype fields */
    s16 height_38;      /* 0x38: Vertical collision height */
    u8 data_3A[0x36];   /* 0x3A..0x6F: Trailing archetype bytes */
} BhWdVehicleType;

/* 0x50-byte actor slot scanned backward from gBhState_0443. */
typedef struct BhWdActorSlot {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 data_06[0x14];   /* 0x06..0x19: Orientation and status fields */
    u8 type_id;         /* 0x1A: Index into 0x68-byte gArenaWork_0010 archetype table */
    u8 data_1B[0x35];   /* 0x1B..0x4F: Remaining actor slot bytes */
} BhWdActorSlot;

/* 0x68-byte actor/enemy archetype entry in gArenaWork_0010. */
typedef struct BhWdActorType {
    u8 data_00[0x08];   /* 0x00..0x07: Leading archetype fields */
    s32 radius_sq_08;   /* 0x08: Squared collision radius */
    u8 data_0C[0x0A];   /* 0x0C..0x15: Intermediate archetype fields */
    u8 shape_flags_16;  /* 0x16: Low nibble = BhWdCollideShape, bit 0x10 = centered Y */
    u8 data_17[0x21];   /* 0x17..0x37: Intermediate archetype fields */
    s16 height_38;      /* 0x38: Vertical collision half/full height */
    u8 data_3A[0x20];   /* 0x3A..0x59: Intermediate archetype fields */
    s8 weakpoint_idx_5A;/* 0x5A: Index into gGameData_0365 weakpoints, or -1 if none */
    u8 data_5B[0x0D];   /* 0x5B..0x67: Trailing archetype bytes */
} BhWdActorType;

/* 0x0C-byte actor weakpoint sphere descriptor in gGameData_0365. */
typedef struct BhWdWeakpointDef {
    s16 off_x;          /* 0x00: Local weakpoint X offset */
    s16 off_y;          /* 0x02: Local weakpoint Y offset */
    s16 off_z;          /* 0x04: Local weakpoint Z offset */
    s16 radius;         /* 0x06: Weakpoint sphere radius */
    u8 data_08[0x04];   /* 0x08..0x0B: Trailing descriptor bytes */
} BhWdWeakpointDef;

/* 0x18-byte weapon/projectile definition entry in gGameData_0348. */
typedef struct BhWdWeaponDef {
    u16 range_00;       /* 0x00: Effective weapon range */
    s16 damage_02;      /* 0x02: Base blast/impact damage (gGameData_0349) */
    s16 fx_param_04;    /* 0x04: Explosion FX parameter */
    u16 slot_06;        /* 0x06: Reserved halfword */
    s32 flags_08;       /* 0x08: Projectile behavior flags */
    u8 data_0C[0x0C];   /* 0x0C..0x17: Remaining weapon definition bytes */
} BhWdWeaponDef;

/* Shared entity/vehicle header view used by knockback, turret transform, and ray dispatch. */
typedef struct BhWdEntityView {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    s16 yaw;            /* 0x06: Heading yaw angle */
    s16 rot_x;          /* 0x08: Pitch angle */
    s16 rot_z;          /* 0x0A: Roll angle */
    s16 mode_tag_0C;    /* 0x0C: Mode tag (-2 for vehicle slots) */
    u8 data_0E[0x0C];   /* 0x0E..0x19: Intermediate entity fields */
    u8 type_id;         /* 0x1A: Archetype index */
    u8 slot_1B;         /* 0x1B: Reserved byte */
    u8 data_1C[0x04];   /* 0x1C..0x1F: Intermediate entity fields */
    u16 flags_20;       /* 0x20: Entity status flags */
    s16 slot_22;        /* 0x22: Intermediate halfword */
    s16 knock_vel_z;    /* 0x24: Knockback velocity Z component */
    s16 knock_vel_x;    /* 0x26: Knockback velocity X component */
    u8 data_28[0x1A];   /* 0x28..0x41: Intermediate entity fields */
    s16 turret_yaw;     /* 0x42: Articulated turret yaw offset */
    s16 turret_pitch;   /* 0x44: Articulated turret pitch offset */
} BhWdEntityView;

/* Byte-aligned entity view for WeaponsAnd_070's signed-byte check at offset 0x0D. */
typedef struct BhWdTransformEntity {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    s16 yaw;            /* 0x06: Heading yaw angle */
    s16 rot_x;          /* 0x08: Pitch angle */
    s16 rot_z;          /* 0x0A: Roll angle */
    u8 slot_0C;         /* 0x0C: High byte of mode_tag_0C */
    s8 mode_tag_0D;     /* 0x0D: Signed byte tag (-2 suppresses turret offsets) */
    u8 data_0E[0x34];   /* 0x0E..0x41: Intermediate entity fields */
    s16 turret_yaw;     /* 0x42: Articulated turret yaw offset */
    s16 turret_pitch;   /* 0x44: Articulated turret pitch offset */
} BhWdTransformEntity;

/* 0x30-byte active ballistic projectile record in gArenaWork_0721. */
typedef struct BhWdProjectile {
    Vec3f pos;          /* 0x00..0x0B: Current projectile world position */
    f32 step_scale;     /* 0x0C: Velocity ramp scale (0..1.0) */
    Vec3f vel;          /* 0x10..0x1B: Projectile linear velocity */
    u32 slot_1C;        /* 0x1C: Reserved projectile word */
    s32 weapon_id;      /* 0x20: Index into gGameData_0348 weapon table */
    u32 owner_addr;     /* 0x24: 32-bit address of shooter entity to ignore */
    u8 data_28[0x08];   /* 0x28..0x2F: Trailing projectile bytes */
} BhWdProjectile;

#endif /* PLAYER_WEAPONS_AND_PROJECTILES_DISPATCH_H */
