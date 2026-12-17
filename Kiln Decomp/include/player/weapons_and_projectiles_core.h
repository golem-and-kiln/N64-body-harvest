#ifndef PLAYER_WEAPONS_AND_PROJECTILES_CORE_H
#define PLAYER_WEAPONS_AND_PROJECTILES_CORE_H

#include "common.h"

/* Building grid/bounds snapping constants (WeaponsAnd_001 / WeaponsAnd_002). */
#define BH_WA_TILE_COORD_SHIFT         8
#define BH_WA_ZONE_NONE                (-1)
#define BH_WA_BUILDING_TYPE_GRID_ALIGN 0x1FU
#define BH_WA_GRID_SNAP_MASK           ((s16)0xFF00)
#define BH_WA_BUILDING_FLAG_ROTATED    0x00000001U

/* Hitbox callback flags and table identifiers (WeaponsAnd_003 / WeaponsAnd_005 / WeaponsAnd_008 / WeaponsAnd_009). */
#define BH_WA_HITBOX_KIND_1            1U
#define BH_WA_HITBOX_KIND_6            6U
#define BH_WA_HITBOX_KIND_D            0x0DU
#define BH_WA_ARENA_FLAG_HIT_TRIGGER   0x01000000
#define BH_WA_GAME_STATE_PLAYING       1
#define BH_WA_GAME_STATE_PAUSED        2
#define BH_WA_BITMASK_INDEX_12         0x12
#define BH_WA_BITMASK_INDEX_13         0x13
#define BH_WA_BITMASK_INDEX_14         0x14
#define BH_WA_WEAPON_ENTRY_HIT_INDEX   0x4F
#define BH_WA_BUILDING_HITBOX_STRIDE   0x10

/* Crate trigger coordinates, hitbox dimensions, and explosion FX constants (WeaponsAnd_008 / WeaponsAnd_009). */
#define BH_WA_CRATE_PROBE_TILE_X       (-0x21)
#define BH_WA_CRATE_PROBE_TILE_Z       0x38
#define BH_WA_CRATE_HITBOX_Y_OFFSET    0x32
#define BH_WA_CRATE_HALF_X             0x1A
#define BH_WA_CRATE_HALF_Y             0x18
#define BH_WA_CRATE_HALF_Z             0x1A
#define BH_WA_EXPLOSION_PARAM_4E       0x4EU
#define BH_WA_EXPLOSION_MASK_FFFF      0xFFFFU
#define BH_WA_EXPLOSION_COLOR_R        0xF0U
#define BH_WA_EXPLOSION_COLOR_G        0xD9U
#define BH_WA_EXPLOSION_COLOR_B        0x39U
#define BH_WA_CRATE_SFX_TRIGGER        0x0177
#define BH_WA_CRATE_SFX_PITCH          0.83333f

/* Rotating fan blade and hub geometry constants (WeaponsAnd_007). */
#define BH_WA_FAN_SPEED_DECAY          0x40
#define BH_WA_FAN_BLADE_PHASE_OFFSET   0x078D
#define BH_WA_FAN_MIN_Y_OFFSET         (-0x5E)
#define BH_WA_FAN_BLADE_COUNT          4
#define BH_WA_FAN_BLADE_STEP_ANGLE     0x4000U
#define BH_WA_TRIG_SCALE               32768.0
#define BH_WA_FAN_BLADE_RADIUS         290.0
#define BH_WA_FAN_BLADE_X_OFFSET       0x62
#define BH_WA_FAN_BLADE_Y_OFFSET       0x26
#define BH_WA_FAN_BLADE_Z_OFFSET       0xB5
#define BH_WA_FAN_BLADE_HALF_X         0x14
#define BH_WA_FAN_BLADE_HALF_Y         0x28
#define BH_WA_FAN_BLADE_HALF_Z         0x28
#define BH_WA_FAN_HUB_SLOT_OFFSET      5
#define BH_WA_FAN_HUB_X_OFFSET         0x8E
#define BH_WA_FAN_HUB_Z_OFFSET         0x21
#define BH_WA_FAN_HUB_HALF_X           0x13
#define BH_WA_FAN_HUB_HALF_Y           0x14
#define BH_WA_FAN_HUB_HALF_Z           0x14

/* Sliding door animation, proximity, audio, and hitbox constants (WeaponsAnd_010 / WeaponsAnd_011). */
#define BH_WA_DOOR_KEEP_OPEN_TICKS     0x78
#define BH_WA_DOOR_MAX_OPEN            0x78
#define BH_WA_DOOR_MOVE_STEP           4
#define BH_WA_DOOR_HALF_GAP            0x92
#define BH_WA_DOOR_RENDER_Y            0x5E
#define BH_WA_DOOR_SCALE_UNIT          0x0100
#define BH_WA_DOOR_PROXIMITY_LIMIT     0x0258U
#define BH_WA_DOOR_VEL_OPEN            0x00040000
#define BH_WA_DOOR_SFX_KEY             0x0064U
#define BH_WA_DOOR_SFX_MOVE            0x0138
#define BH_WA_DOOR_SFX_STOP            0x00E9
#define BH_WA_DOOR_SFX_PITCH           0.333f
#define BH_WA_DOOR_HITBOX_Y_OFFSET     0xF1
#define BH_WA_DOOR_LEAF_OFFSET         0x49
#define BH_WA_DOOR_HALF_THICK          0x10
#define BH_WA_DOOR_HALF_WIDTH          0x49
#define BH_WA_DOOR_HALF_HEIGHT         0x93

/* Drawbridge rotation and bitmask constants (WeaponsAnd_012). */
#define BH_WA_BRIDGE_BITMASK_BASE      0x18
#define BH_WA_DRAWBRIDGE_MAX_OPEN      0x20
#define BH_WA_DRAWBRIDGE_ANGLE_STEP    (-0x154)

/* F3DEX display list command constants. */
#define BH_WA_PHYS_ADDR_MASK           0x1FFFFFFFU
#define BH_WA_MTX_SIZE_BYTES           0x40
#define BH_WA_GFX_MTX_MODEL_NOPUSH     0x01000040U
#define BH_WA_GFX_MTX_MODEL_LOAD       0x01020040U
#define BH_WA_GFX_MTX_MODEL_PUSH       0x01040040U
#define BH_WA_GFX_DL_CALL              0x06000000U
#define BH_WA_GFX_SET_GEOM_MODE        0xB7000000U
#define BH_WA_GFX_CLR_GEOM_MODE        0xB6000000U
#define BH_WA_GFX_POP_MTX              0xBD000000U
#define BH_WA_GEOM_ZBUFFER             0x00001000U
#define BH_WA_GEOM_CULL_BACK           0x00002000U
#define BH_WA_GEOM_LIGHTING            0x00020000U

/* Fan animation states stored in gArenaWork_0694. */
typedef enum BhWaFanState {
    BH_WA_FAN_STATE_SPINNING = 1,
    BH_WA_FAN_STATE_DECEL    = 2,
    BH_WA_FAN_STATE_FALLING  = 3,
    BH_WA_FAN_STATE_STOPPED  = 4
} BhWaFanState;

/* Destructible crate states stored in BhWaBuildingEntry.state. */
typedef enum BhWaCrateState {
    BH_WA_CRATE_STATE_INTACT    = 0,
    BH_WA_CRATE_STATE_TRIGGERED = 1,
    BH_WA_CRATE_STATE_DESTROYED = 2
} BhWaCrateState;

/* Union for converting between 32-bit guest addresses and host pointers without plain casts. */
typedef union BhWaAddrConv {
    uintptr_t addr;
    void *ptr;
} BhWaAddrConv;

/* Union for adapting hitbox on_hit callback signatures without function pointer casts. */
typedef union BhWaHitCallbackConv {
    void (*actor_hit_fn)(void *, s16);
    void (*hitbox_hit_fn)(s16, s16);
} BhWaHitCallbackConv;

/* Union for invoking functions whose bh_prototypes.h declarations omit parameters or return types. */
typedef union BhWaFnBridge {
    void (*void_fn)(void);
    s32 (*bitmask_test_fn)(s32 high_word, u32 bit_index);
    s32 (*register_hitbox_fn)(
        u8 kind,
        u16 hitbox_id,
        s16 pos_x,
        s16 pos_y,
        s16 pos_z,
        s32 vel_x,
        s32 vel_y,
        s32 vel_z,
        s16 half_x,
        s16 half_y,
        s16 half_z,
        void (*on_hit)(s16, s16),
        void (*on_tick)(s32, s16)
    );
} BhWaFnBridge;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhWaGfxCmd {
    u32 word0;
    u32 word1;
} BhWaGfxCmd;

/* 3D s16 vector matching gBhState_0020 / gBhState_0021 / gBhState_0022. */
typedef struct BhWaVec3s {
    s16 x;
    s16 y;
    s16 z;
} BhWaVec3s;

/* 0x18-byte building/prop entry anchored at gBhState_0015. */
typedef struct BhWaBuildingEntry {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 type_id;         /* 0x06: Index into gArenaWork_0105 building type table */
    u8 data_07;         /* 0x07: Auxiliary building byte */
    u32 flags;          /* 0x08: Placement/orientation flags (bit 0 = rotated 90 deg) */
    u8 data_0c;         /* 0x0C: Auxiliary building byte */
    u8 state;           /* 0x0D: Per-object state or open progress */
    u8 data_0e[0x0A];   /* 0x0E..0x17: Remaining building entry bytes */
} BhWaBuildingEntry;

/* 0x20-byte building type definition anchored at gArenaWork_0105. */
typedef struct BhWaBuildingTypeEntry {
    u8 data_00[0x10];   /* 0x00..0x0F: Leading building type metadata */
    s16 half_extent_x;  /* 0x10: Half-width along local X axis */
    s16 half_extent_z;  /* 0x12: Half-depth along local Z axis */
    u8 data_14[0x0C];   /* 0x14..0x1F: Trailing building type metadata */
} BhWaBuildingTypeEntry;

/* 0x30-byte hitbox slot view anchored at gArenaWork_0739 (box ID field). */
typedef struct BhWaHitboxIdSlot {
    s16 box_id;         /* 0x00: Encoded building/slot hitbox identifier */
    u8 data_02[0x2E];   /* 0x02..0x2F: Remaining bytes to next slot */
} BhWaHitboxIdSlot;

/* 0x30-byte hitbox slot view anchored at gArenaWork_0742 (kind field). */
typedef struct BhWaHitboxKindSlot {
    u8 kind_00;         /* 0x00: Colliding object/hitbox kind code */
    u8 data_01[0x2F];   /* 0x01..0x2F: Remaining bytes to next slot */
} BhWaHitboxKindSlot;

/* 0x18-byte weapon/projectile table entry anchored at gGameData_0348. */
typedef struct BhWaWeaponEntry {
    u16 range_00;       /* 0x00: Weapon entry parameter */
    u8 data_02[0x16];   /* 0x02..0x17: Remaining weapon entry bytes */
} BhWaWeaponEntry;

/* Colliding actor view passed to WeaponsAnd_005. */
typedef struct BhWaActorHitView {
    u8 data_00[0x1A];   /* 0x00..0x19: Leading actor fields */
    u8 hit_flag;        /* 0x1A: Non-zero when actor triggers fan deceleration */
} BhWaActorHitView;

/* Leading world position fields of the active player/vehicle record at gBhState_0019. */
typedef struct BhWaPlayerPosView {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
} BhWaPlayerPosView;

#endif /* PLAYER_WEAPONS_AND_PROJECTILES_CORE_H */
