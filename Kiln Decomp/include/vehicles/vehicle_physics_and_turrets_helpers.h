#ifndef VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_HELPERS_H
#define VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_HELPERS_H

#include "common.h"

/* Turret/sub-part matrix helpers, aim vector solver, vehicle transform setup, and exhaust/flame particle renderer. */

/* Fixed-point angle, clamping, and trigonometry constants. */
#define BH_VH_ANGLE_90                 0x4000
#define BH_VH_HALFWORD_MASK            0xFFFF
#define BH_VH_TURRET_YAW_CLAMP         0x2710
#define BH_VH_TURRET_YAW_MAX_EXCL      0x2711
#define BH_VH_PITCH_OFFSET_NEG_FB4     (-0xFB4)
#define BH_VH_AIM_PROBE_DIST           1000.0f
#define BH_VH_TRIG_SCALE               32768.0
#define BH_VH_BOB_AMP                  512.0
#define BH_VH_BOB_ANGLE_SHIFT          11

/* Vehicle rendering era/type selectors and vertical alignment constants. */
#define BH_VH_ERA_JAVA                 2
#define BH_VH_ERA_AMERICA              3
#define BH_VH_VTYPE_BOAT               0x02U
#define BH_VH_VTYPE_HOVER              0x05U
#define BH_VH_VTYPE_SPECIAL_11         0x11U
#define BH_VH_VTYPE_TURRET_13          0x13U
#define BH_VH_VTYPE_FLAG_NO_BOB        0x0100U
#define BH_VH_WATER_CLAMP_LIMIT        0x19
#define BH_VH_WATER_CLAMP_MAX          0x18
#define BH_VH_JAVA_HOVER_Y_OFFSET      0x1F4

/* Exhaust/flame ring buffer and billboard geometry constants. */
#define BH_VH_RING_CAPACITY            0x20
#define BH_VH_FLAME_VERT_COUNT         5
#define BH_VH_FLAME_HALF_WIDTH         0x10
#define BH_VH_FLAME_HEIGHT             0x40
#define BH_VH_FLAME_COLOR_WHITE        0xFFU

/* F3DEX matrix and display list command words. */
#define BH_VH_MTX_SIZE_BYTES           0x40U
#define BH_VH_PHYS_ADDR_MASK           0x1FFFFFFFU
#define BH_VH_GFX_MTX_MODEL_NOPUSH     0x01000040U
#define BH_VH_GFX_MTX_MODEL_LOAD       0x01020040U
#define BH_VH_GFX_VTX_FLAME_5          0x0400144FU
#define BH_VH_GFX_TRI2_FLAME_HI        0xB1000204U
#define BH_VH_GFX_TRI2_FLAME_LO        0x00000608U
#define BH_VH_GFX_CLR_GEOM_MODE        0xB6000000U
#define BH_VH_GFX_GEOM_FOG_SHADE       0x00003000U
#define BH_VH_GFX_SET_GEOM_MODE        0xB7000000U
#define BH_VH_GFX_GEOM_ZBUFFER         0x00000001U
#define BH_VH_GFX_SET_OTHERMODE_L      0xB900031DU
#define BH_VH_GFX_RENDERMODE_INIT      0x00552078U
#define BH_VH_GFX_RENDERMODE_RESTORE   0xC8112078U
#define BH_VH_GFX_SET_OTHERMODE_H      0xBA001402U
#define BH_VH_GFX_OTHERMODE_H_INIT     0x00000000U
#define BH_VH_GFX_OTHERMODE_H_RESTORE  0x00100000U
#define BH_VH_GFX_TEXTURE_DISABLE      0xBB000000U
#define BH_VH_GFX_TEXTURE_SCALE_HALF   0x80008000U
#define BH_VH_GFX_POP_MTX              0xBD000000U
#define BH_VH_GFX_RDP_PIPESYNC         0xE7000000U
#define BH_VH_GFX_SET_COMBINE_HI       0xFCFFFFFFU
#define BH_VH_GFX_SET_COMBINE_LO       0xFFFE793CU

/* Union for converting between 32-bit guest virtual addresses and host pointers without plain casts. */
typedef union BhVhAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
} BhVhAddrConv;

/* Union for invoking libgu functions whose shared bh_sdk.h declarations swap guAlign and guMtxCatL signatures. */
typedef union BhVhSdkFnBridge {
    void (*sdk_align_fn)(void *, f32, f32, f32, f32);
    void (*sdk_mtx_cat_l_fn)(void *, void *, void *);
    void (*mtx_cat_l_fn)(void *, void *, void *);
    void (*mtx_xfm_l_fn)(void *, f32, f32, f32, f32 *, f32 *, f32 *);
} BhVhSdkFnBridge;

/* 0x10-byte model part descriptor entry in gGameData_0269. */
typedef struct BhVhModelPart {
    u32 dl_addr;            /* 0x00: Segmented display list address */
    u32 render_fn_addr;     /* 0x04: Guest virtual address of part render callback */
    s16 pos_x;              /* 0x08: Local part X translation */
    s16 pos_y;              /* 0x0A: Local part Y translation */
    s16 pos_z;              /* 0x0C: Local part Z translation */
    s16 flags;              /* 0x0E: Part rendering flags */
} BhVhModelPart;

/* 0x38-byte player status slice pointed to by gBhState_0214. */
typedef struct BhVhPlayerStats {
    u8 data_00[0x36];       /* 0x00..0x35: Leading player status fields */
    s16 aim_yaw;            /* 0x36: Active turret/aiming yaw angle */
} BhVhPlayerStats;

/* 0x5C-byte active vehicle/player entity record (gBhState_0019 / gArenaWork_0532). */
typedef struct BhVhEntity {
    s16 pos_x;              /* 0x00: World X coordinate (integer) */
    s16 pos_y;              /* 0x02: World Y coordinate (integer) */
    s16 pos_z;              /* 0x04: World Z coordinate (integer) */
    s16 yaw;                /* 0x06: Facing yaw angle */
    s16 roll;               /* 0x08: Roll angle */
    s16 pitch;              /* 0x0A: Pitch angle */
    u8 data_0C[0x0E];       /* 0x0C..0x19: Intermediate entity state */
    u8 type_id;             /* 0x1A: Vehicle archetype index into gArenaWork_0017 */
    u8 data_1B[0x31];       /* 0x1B..0x4B: Intermediate entity state */
    f32 world_x;            /* 0x4C: World X coordinate (float) */
    f32 world_y;            /* 0x50: World Y coordinate (float) */
    f32 world_z;            /* 0x54: World Z coordinate (float) */
    f32 speed;              /* 0x58: Forward speed magnitude */
} BhVhEntity;

/* 0x70-byte vehicle archetype entry in gArenaWork_0017. */
typedef struct BhVhVehicleType {
    u8 data_00[0x4C];       /* 0x00..0x4B: Leading vehicle archetype fields */
    u32 flags_4C;           /* 0x4C: Vehicle behavior and rendering flags */
    u8 data_50[0x05];       /* 0x50..0x54: Intermediate archetype fields */
    u8 y_offset_idx;        /* 0x55: Index into 0x0A-byte gGameData_0270 vertical offset table */
    u8 data_56[0x1A];       /* 0x56..0x6F: Trailing archetype fields */
} BhVhVehicleType;

/* 0x0A-byte vehicle vertical alignment table entry in gGameData_0270. */
typedef struct BhVhRenderTableEntry {
    s16 y_offset;           /* 0x00: Vertical model alignment offset */
    u8 data_02[0x08];       /* 0x02..0x09: Remaining table entry fields */
} BhVhRenderTableEntry;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhVhGfxCmd {
    u32 word0;              /* 0x00: Upper display list command word */
    u32 word1;              /* 0x04: Lower display list command word or physical address */
} BhVhGfxCmd;

/* 16-byte F3DEX vertex record emitted into gBhState_0040. */
typedef struct BhVhVtx {
    s16 x;                  /* 0x00: X coordinate */
    s16 y;                  /* 0x02: Y coordinate */
    s16 z;                  /* 0x04: Z coordinate */
    u16 flag;               /* 0x06: Vertex flag */
    s16 s;                  /* 0x08: Texture S coordinate */
    s16 t;                  /* 0x0A: Texture T coordinate */
    u8 r;                   /* 0x0C: Red channel */
    u8 g;                   /* 0x0D: Green channel */
    u8 b;                   /* 0x0E: Blue channel */
    u8 a;                   /* 0x0F: Alpha channel */
} BhVhVtx;

#endif /* VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_HELPERS_H */
