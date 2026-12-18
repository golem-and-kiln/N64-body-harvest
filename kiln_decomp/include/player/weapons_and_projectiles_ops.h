#ifndef PLAYER_WEAPONS_AND_PROJECTILES_OPS_H
#define PLAYER_WEAPONS_AND_PROJECTILES_OPS_H

#include "common.h"
#include "types/bh_structs.h"

/* Building hitbox registration constants (WeaponsAnd_025, 026, 028..031). */
#define BH_WOP_HITBOX_KIND_4          4U
#define BH_WOP_HITBOX_KIND_SOLID      5U
#define BH_WOP_BUILDING_HITBOX_STRIDE 0x10
#define BH_WOP_HITBOX_PART_5          5
#define BH_WOP_HALFWORD_MASK          0xFFFF
#define BH_WOP_ROT_MASK               0x03U
#define BH_WOP_BUILDING_COUNT         0x100

/* Save-slot player name check ("ASJI") and arena unlock bitmask (WeaponsAnd_027). */
#define BH_WOP_PLAYER_NAME_BUF_LEN    8
#define BH_WOP_ASJI_TAG_0             0x41U
#define BH_WOP_ASJI_TAG_1             0x53U
#define BH_WOP_ASJI_TAG_2             0x4AU
#define BH_WOP_ASJI_TAG_3             0x49U
#define BH_WOP_ARENA_FLAG_ASJI        0x08000000

/* Hitbox placement and extents for WeaponsAnd_028. */
#define BH_WOP_HITBOX_Y_OFFSET_028    0x15
#define BH_WOP_HITBOX_Z_OFFSET_028    (-0xC0)
#define BH_WOP_HITBOX_EXTENT_028      0x64

/* Zone search, beam geometry, and animated grid mesh constants (WeaponsAnd_033..035). */
#define BH_WOP_STATE_FLAG_BIT3        8
#define BH_WOP_TILE_SHIFT             8
#define BH_WOP_ZONE_NONE              (-1)
#define BH_WOP_PHYS_ADDR_MASK         0x1FFFFFFFU
#define BH_WOP_MTX_SIZE_BYTES         0x40
#define BH_WOP_VTX_ALPHA_OPAQUE       0xFFU
#define BH_WOP_BEAM_VTX_COUNT         5
#define BH_WOP_BEAM_VTX_BYTES         0x50
#define BH_WOP_BEAM_X_FWD             0x19
#define BH_WOP_BEAM_X_BACK            (-0x1E)
#define BH_WOP_BEAM_Y_TOP             0x39C
#define BH_WOP_BEAM_Y_MID             0x2D9
#define BH_WOP_BEAM_Z_OFF             0xDF
#define BH_WOP_BEAM_VEH_X_OFF         0x0F
#define BH_WOP_BEAM_VEH_Y_OFF         0x190
#define BH_WOP_BRIDGE_OFFSET_X        (-0xE0)
#define BH_WOP_BRIDGE_OFFSET_Z        0x19
#define BH_WOP_ROT_Y_SHIFT            8
#define BH_WOP_GRID_MAX_INDEX         4
#define BH_WOP_GRID_COORD_START       0x50
#define BH_WOP_GRID_COORD_STEP        0x14
#define BH_WOP_GRID_X_BIAS            2
#define BH_WOP_GRID_TEX_MAX           0x800
#define BH_WOP_GRID_TEX_STEP          0x200
#define BH_WOP_GRID_PHASE_SHIFT       12
#define BH_WOP_GRID_FREQ_Y            0x8E0U
#define BH_WOP_GRID_FREQ_Z            0x1130U
#define BH_WOP_TRIG_SCALE             32768.0
#define BH_WOP_GRID_AMP_Y             2.0
#define BH_WOP_GRID_AMP_Z             6.0
#define BH_WOP_GRID_VTX_BYTES         0x190U

/* F3DEX / Fast3D display list command constants (WeaponsAnd_033..035). */
#define BH_WOP_GFX_MTX_MODEL_NOPUSH   0x01000040U
#define BH_WOP_GFX_MTX_MODEL_LOAD     0x01020040U
#define BH_WOP_GFX_VTX_5_BEAM         0x0400144FU
#define BH_WOP_GFX_VTX_25_GRID        0x0400658FU
#define BH_WOP_GFX_DL_CALL            0x06000000U
#define BH_WOP_GFX_LINE3D             0xB5000000U
#define BH_WOP_GFX_SET_GEOM_MODE      0xB7000000U
#define BH_WOP_GFX_SET_RENDER_MODE    0xB900031DU
#define BH_WOP_GFX_SET_OTHER_MODE_H   0xBA001402U
#define BH_WOP_GFX_END_DL             0xE7000000U
#define BH_WOP_GFX_SET_COMBINE_HI     0xFCFFFFFFU
#define BH_WOP_GFX_SET_COMBINE_LO     0xFFFE7838U
#define BH_WOP_GFX_RENDER_MODE_LO     0xC8112058U
#define BH_WOP_GFX_OTHER_MODE_H_LO    0x00100000U
#define BH_WOP_GFX_GEOM_SHADE         0x00010000U
#define BH_WOP_GFX_GEOM_LIGHTING      0x00020000U
#define BH_WOP_GFX_LINE_0_1           0x00000200U
#define BH_WOP_GFX_LINE_2_3           0x00040600U
#define BH_WOP_GFX_LINE_3_4           0x00060800U

/* Destructible multi-part hit callback constants (WeaponsAnd_036). */
#define BH_WOP_WEAPON_INDEX_TARGET    0x0A
#define BH_WOP_BOX_BUILDING_SHIFT     4
#define BH_WOP_BOX_PART_MASK          0x0F
#define BH_WOP_HIT_FX_ARG_3           0x64U
#define BH_WOP_HIT_FX_ARG_4           6
#define BH_WOP_MAX_ACTIVE_Z           0x5301
#define BH_WOP_PART_GROUP_LOW         0x03U
#define BH_WOP_PART_GROUP_HIGH        0x0CU
#define BH_WOP_BITMASK_INDEX_14       0x0E

/* Union for converting between 32-bit guest virtual addresses and host pointers without casts. */
typedef union BhWopAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
} BhWopAddrConv;

/* Full 13-argument signature for WeaponsAnd_084 (simplified to void(void) in bh_prototypes.h). */
typedef s32 (*BhWopRegisterHitboxFn)(
    u8 kind,
    u16 hitbox_id,
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s32 vel_x,
    s32 vel_y,
    s32 vel_z,
    s16 half_x,
    s16 half_z,
    s16 half_y,
    void (*on_hit)(s16, s16),
    void (*on_tick)(s32, s16)
);

/* Union for invoking WeaponsAnd_084 with its full 13-argument ABI. */
typedef union BhWopFnBridge {
    void (*void_fn)(void);
    BhWopRegisterHitboxFn register_hitbox_fn;
} BhWopFnBridge;

/* 8-byte F3DEX display list command word pair. */
typedef struct BhWopGfxCmd {
    u32 word0;
    u32 word1;
} BhWopGfxCmd;

/* 16-byte N64 F3DEX vertex record stored in gBhState_0040. */
typedef struct BhWopVtx {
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
} BhWopVtx;

/* 0x18-byte building/prop entry anchored at gBhState_0015. */
typedef struct BhWopBuildingEntry {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 type_id;         /* 0x06: Index into gArenaWork_0105 building type table */
    u8 data_07;         /* 0x07: Auxiliary building byte */
    u32 flags;          /* 0x08: Placement/orientation flags */
    u8 data_0C;         /* 0x0C: Auxiliary building byte */
    u8 part_mask;       /* 0x0D: Per-building part/state bitmask */
    u8 data_0E[0x0A];   /* 0x0E..0x17: Remaining building entry bytes */
} BhWopBuildingEntry;

/* 0x20-byte building type entry anchored at gArenaWork_0105. */
typedef struct BhWopBuildingTypeEntry {
    u32 seg_addr;       /* 0x00: RSP segment / display list address */
    u8 data_04[0x1C];   /* 0x04..0x1F: Remaining building type metadata */
} BhWopBuildingTypeEntry;

/* 0x5C-byte actor/vehicle view returned by VehiclePhysics_061. */
typedef struct BhWopVehicleView {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 data_06[0x4E];   /* 0x06..0x53: Intermediate vehicle fields */
    f32 val_54;         /* 0x54: Float state/angle value tracked across frames */
    u8 data_58[0x04];   /* 0x58..0x5B: Trailing vehicle bytes */
} BhWopVehicleView;

/* 0x30-byte hitbox slot entry anchored at gArenaWork_0738. */
typedef struct BhWopHitboxSlot {
    s32 fixed_x;        /* 0x00: 16.16 fixed-point world X center */
    s32 fixed_y;        /* 0x04: 16.16 fixed-point world Y center */
    s32 fixed_z;        /* 0x08: 16.16 fixed-point world Z center */
    u8 data_0C[0x12];   /* 0x0C..0x1D: Velocity and half-extent fields */
    s16 box_id;         /* 0x1E: Encoded building index and part bitmask */
    u8 data_20[0x10];   /* 0x20..0x2F: Callbacks, timestamp, and type fields */
} BhWopHitboxSlot;

/* 0x18-byte weapon/projectile table entry anchored at gGameData_0348. */
typedef struct BhWopWeaponEntry {
    u8 data_00[0x18];   /* 0x00..0x17: Weapon entry bytes */
} BhWopWeaponEntry;

#endif /* PLAYER_WEAPONS_AND_PROJECTILES_OPS_H */
