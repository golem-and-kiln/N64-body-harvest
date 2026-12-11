#ifndef VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_CONTROL_H
#define VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_CONTROL_H

#include "common.h"

/* Doorway spawn geometry, fixed-point trig scaling, and assertion metadata. */
#define BH_VEH_CTRL_TRIG_SCALE              32768.0
#define BH_VEH_CTRL_DOOR_EXIT_YAW_BASE      (-0x4000)
#define BH_VEH_CTRL_EXIT_DIST_OFFSET        0x32
#define BH_VEH_CTRL_DOOR_YAW_INVALID        (-1)
#define BH_VEH_CTRL_ASSERT_LINE_DOOR_YAW    0x469

/* Building interior lookup, lock bitmask, and door transition constants. */
#define BH_VEH_CTRL_INTERIOR_LAST_IDX       0x0E
#define BH_VEH_CTRL_MAX_BUILDINGS           0xFF
#define BH_VEH_CTRL_BUILDING_SENTINEL       0xFF
#define BH_VEH_CTRL_DOOR_STRIDE_SHIFT       4
#define BH_VEH_CTRL_DOOR_IDX_MASK           0x0F
#define BH_VEH_CTRL_ROOM_ABORT              0xF0
#define BH_VEH_CTRL_ROOM_UNMAPPED           0xFF
#define BH_VEH_CTRL_KEY_SHIFT_LEFT          20
#define BH_VEH_CTRL_KEY_SHIFT_RIGHT         26
#define BH_VEH_CTRL_FLAGS_MODE_SHIFT        12
#define BH_VEH_CTRL_FLAG_DISABLED_A         0x10U
#define BH_VEH_CTRL_FLAG_DISABLED_B         0x04U
#define BH_VEH_CTRL_LOCK_MSG_COOLDOWN       0xC8
#define BH_VEH_CTRL_ERA_GREECE              1
#define BH_VEH_CTRL_GREECE_SPECIAL_KEY      0x2EU
#define BH_VEH_CTRL_GREECE_ALT_BIT          0x0A
#define BH_VEH_CTRL_GAME_STATE_BUILDING     6
#define BH_VEH_CTRL_INTERACT_BTN_MASK       0x8000U

/* Building footprint size and X/Z visibility cull bounds. */
#define BH_VEH_CTRL_LARGE_EXTENT_MIN        0x321
#define BH_VEH_CTRL_LARGE_X_BACK_MARGIN     0x04B0
#define BH_VEH_CTRL_LARGE_POS_FORWARD_SPAN  0x15B0
#define BH_VEH_CTRL_STD_X_FORWARD_SPAN      0x1100
#define BH_VEH_CTRL_MIN_COORD_CLAMP         (-0x8000)
#define BH_VEH_CTRL_MAX_COORD_CLAMP         0x8000

/* Greece (era 1) zone coordinates, bitmask flags, and elevation thresholds. */
#define BH_VEH_CTRL_ZONE_RADIUS             0x14
#define BH_VEH_CTRL_ZONE_DEFAULT_LEVEL      0x0400
#define BH_VEH_CTRL_ZONE_A_TILE_X           0x4B
#define BH_VEH_CTRL_ZONE_A_TILE_Z           (-0x06)
#define BH_VEH_CTRL_ZONE_A_BIT              0x28
#define BH_VEH_CTRL_ZONE_A_LEVEL            (-0x2570)
#define BH_VEH_CTRL_ZONE_B_TILE_X           0x27
#define BH_VEH_CTRL_ZONE_B_TILE_Z           (-0x41)
#define BH_VEH_CTRL_ZONE_B_BIT              0x29
#define BH_VEH_CTRL_ZONE_B_LEVEL            (-0x2970)
#define BH_VEH_CTRL_ZONE_C_TILE_X           (-0x23)
#define BH_VEH_CTRL_ZONE_C_TILE_Z           (-0x2E)
#define BH_VEH_CTRL_ZONE_C_BIT              0x0B
#define BH_VEH_CTRL_ZONE_C_LEVEL            0x38A4

/* Union for converting 32-bit guest virtual addresses to host pointers without pointer casts. */
typedef union BhVehCtrlAddrConv {
    uintptr_t addr;
    void *ptr;
} BhVehCtrlAddrConv;

/* Typed bridge for BhWorld_TestBitmaskPair (declared void(void) in bh_prototypes.h). */
typedef void (*BhVehCtrlBitmaskVoidFn)(void);
typedef s32 (*BhVehCtrlBitmaskTestFn)(s32 group_idx, s32 bit_idx);

typedef union BhVehCtrlBitmaskBridge {
    BhVehCtrlBitmaskVoidFn void_fn;
    BhVehCtrlBitmaskTestFn test_fn;
} BhVehCtrlBitmaskBridge;

/* Active player/vehicle entity slice pointed to by gBhState_0019. */
typedef struct BhVehCtrlPlayerView {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u16 yaw;            /* 0x06: Facing yaw angle */
    u8 data_08[0x06];   /* 0x08..0x0D: Roll, pitch, and auxiliary orientation fields */
    u16 move_yaw;       /* 0x0E: Movement/exit heading yaw angle */
    u8 data_10[0x0A];   /* 0x10..0x19: Intermediate actor state fields */
    u8 type_id;         /* 0x1A: Vehicle/player archetype index (0 = on foot) */
} BhVehCtrlPlayerView;

/* Door link descriptor returned by VehiclePhysics_120. */
typedef struct BhVehCtrlDoorLink {
    u8 data_00[0x08];   /* 0x00..0x07: Relative doorway position and yaw fields */
    u8 building_type;   /* 0x08: Building metadata table index */
} BhVehCtrlDoorLink;

/* 0x18-byte building metadata stride anchored at gGameData_0373 (+0x14 within gGameData_0372). */
typedef struct BhVehCtrlBuildingMeta {
    s16 exit_offset;    /* 0x00: Spawn distance offset from doorway */
    u8 data_02[0x16];   /* 0x02..0x17: Stride bytes to next metadata entry */
} BhVehCtrlBuildingMeta;

/* 0x08-byte interior mapping table entry ending at gGameData_0375. */
typedef struct BhVehCtrlInteriorEntry {
    s16 building_idx;   /* 0x00: Building index with a mapped interior */
    u8 data_02[0x06];   /* 0x02..0x07: Interior room and spawn configuration */
} BhVehCtrlInteriorEntry;

/* 0x30-byte hitbox registration slot anchored at gArenaWork_0739. */
typedef struct BhVehCtrlHitboxIdSlot {
    s16 box_id;         /* 0x00: Packed building/door index ((building << 4) | door) */
    u8 data_02[0x2E];   /* 0x02..0x2F: Remaining hitbox slot bytes */
} BhVehCtrlHitboxIdSlot;

/* 0x18-byte building instance entry anchored at gBhState_0015. */
typedef struct BhVehCtrlBuildingSlot {
    s16 pos_x;              /* 0x00: World X coordinate */
    s16 pos_y;              /* 0x02: World Y coordinate */
    s16 pos_z;              /* 0x04: World Z coordinate */
    u8 type_id;             /* 0x06: Index into gArenaWork_0105 building type table */
    u8 aux_07;              /* 0x07: Auxiliary building attribute byte */
    u32 flags_08;           /* 0x08: State flags and packed 6-bit key ID */
    u8 data_0C[0x06];       /* 0x0C..0x11: Intermediate building state fields */
    u8 door_rooms_12[0x06]; /* 0x12..0x17: Target room IDs indexed by door number */
} BhVehCtrlBuildingSlot;

/* 0x20-byte building type descriptor anchored at gArenaWork_0105. */
typedef struct BhVehCtrlBuildingType {
    u8 data_00[0x10];   /* 0x00..0x0F: Leading building type metadata */
    s16 half_extent_x;  /* 0x10: Half-width along local X axis */
    s16 half_extent_z;  /* 0x12: Half-depth along local Z axis */
    u8 data_14[0x0C];   /* 0x14..0x1F: Trailing building type metadata */
} BhVehCtrlBuildingType;

#endif /* VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_CONTROL_H */
