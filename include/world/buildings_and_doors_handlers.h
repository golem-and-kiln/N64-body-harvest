#ifndef WORLD_BUILDINGS_AND_DOORS_HANDLERS_H
#define WORLD_BUILDINGS_AND_DOORS_HANDLERS_H

#include "common.h"

/* Actor status bitflags in BhBdHandlersActor.flags (offset 0x20). */
#define BH_BDH_FLAG_PART_STEP_BUSY      0x00001000U
#define BH_BDH_FLAG_ENGAGED             0x00002000U
#define BH_BDH_FLAG_ATTACK_ACTIVE       0x00008000U
#define BH_BDH_FLAG_STEP_OR_ATTACK      (BH_BDH_FLAG_PART_STEP_BUSY | BH_BDH_FLAG_ATTACK_ACTIVE)
#define BH_BDH_FLAG_STAGE_ACTIVE        0x00400000U
#define BH_BDH_FLAG_ALT_BRANCH          0x04000000U
#define BH_BDH_FLAG_PATROL_MODE         0x40000000U
#define BH_BDH_FLAG_ALERT_LOCKED        0x80000000U

#define BH_BDH_FLAG_ENGAGE_MASK         (BH_BDH_FLAG_ATTACK_ACTIVE | BH_BDH_FLAG_ENGAGED | BH_BDH_FLAG_PART_STEP_BUSY)
#define BH_BDH_FLAG_ACTIVE_MASK         0x00100000U

/* Actor secondary status bits in BhBdHandlersActor.status_flags (offset 0x47). */
#define BH_BDH_STATUS_COLLIDED          0x01U
#define BH_BDH_STATUS_CAM_UPDATE        0x08U

/* Terrain, combat, and timing thresholds. */
#define BH_BDH_INDEX_MASK_U8            0xFFU
#define BH_BDH_ERA_GREECE               1
#define BH_BDH_TRIG_SCALE_F64           32768.0
#define BH_BDH_SIN_COS_AMP_F64          50.0
#define BH_BDH_PATROL_RANGE_PARAM_A     0x14
#define BH_BDH_PATROL_RANGE_PARAM_B     0x180
#define BH_BDH_TERRAIN_MASK_800         0x800U
#define BH_BDH_TERRAIN_MASK_1000        0x1000U
#define BH_BDH_ENGAGE_MIN_TIMER         0x0F
#define BH_BDH_ENGAGE_CHECK_TIMER       0x0E
#define BH_BDH_ENGAGE_MAX_DIST          0x8C
#define BH_BDH_TIMER_RESET_25           0x19
#define BH_BDH_PHASE_RESET_4            4U
#define BH_BDH_SFX_STAGE_TICK           0x1B
#define BH_BDH_PART_QUERY_MASK          0x4000
#define BH_BDH_AIM_RAND_BASE            0x80
#define BH_BDH_AIM_RAND_RANGE           0x18U
#define BH_BDH_BURST_SHOT_COUNT         3U
#define BH_BDH_BURST_COOLDOWN_BASE      0x6E
#define BH_BDH_BURST_COOLDOWN_ERA_MULT  0x0A
#define BH_BDH_BURST_STEP_DELAY         0x14
#define BH_BDH_PROBE_OFFSET_X           0x3C
#define BH_BDH_PROBE_OFFSET_Y           (-8)
#define BH_BDH_PROBE_OFFSET_Z           0x70
#define BH_BDH_FAR_ENGAGE_DIST          0x7D0
#define BH_BDH_BURST_LIMIT_GREECE       0x3C
#define BH_BDH_BURST_LIMIT_DEFAULT      0x1E
#define BH_BDH_BURST_PHASE_BIAS         0x28
#define BH_BDH_BURST_ATTACK_PARAM       0x28U
#define BH_BDH_ATTACK_COOLDOWN          6
#define BH_BDH_GRID_NODE_COUNT          2U
#define BH_BDH_GRID_STEP_MODE           2
#define BH_BDH_GRID_DONE                2

/* Debug variable menu table thresholds, formatting, and controller bits. */
#define BH_BDH_DVAR_VEH_END             0x20
#define BH_BDH_DVAR_GLOBAL_A_END        0x35
#define BH_BDH_DVAR_SUB_TABLE_END       0x40
#define BH_BDH_DVAR_ACTOR_TYPE_END      0x51
#define BH_BDH_DVAR_GLOBAL_B_END        0x60
#define BH_BDH_DVAR_SURFACE_END         0x64
#define BH_BDH_DVAR_FMT_COL             3
#define BH_BDH_DVAR_FMT_WIDTH           0x1C
#define BH_BDH_DVAR_MILLI_SCALE_F64     1000.0
#define BH_BDH_DVAR_ANGLE_DEG_HALF_F64  180.0
#define BH_BDH_DVAR_ANGLE_MAX_F64       32767.0
#define BH_BDH_MENU_ID_A                0x0B
#define BH_BDH_MENU_ID_B                0x0C
#define BH_BDH_BTN_STEP_DEC             0x0200U
#define BH_BDH_BTN_STEP_INC             0x0100U
#define BH_BDH_STICK_X_SHIFT_ADD        2

/* Data type identifiers stored in BhBdDebugVarEntry.field_type (offset 0x18). */
typedef enum BhBdDebugVarType {
    BH_BDH_DVAR_U8        = 0,
    BH_BDH_DVAR_S8        = 1,
    BH_BDH_DVAR_S16       = 2,
    BH_BDH_DVAR_S32       = 3,
    BH_BDH_DVAR_F32_MILLI = 4,
    BH_BDH_DVAR_ANGLE_S16 = 5,
    BH_BDH_DVAR_PAIR_S8   = 6,
    BH_BDH_DVAR_PAIR_S16  = 7
} BhBdDebugVarType;

/* Callback signatures for shared callees whose ABI differs from bh_prototypes.h. */
typedef s32 (*BhBdHandlersAttackQueryFn)(u8 actor_idx, s32 mode, u32 period);
typedef void (*BhBdHandlersFormatTextFn)(const char *fmt, ...);

/* Union for converting a 32-bit guest address into a pointer without casts. */
typedef union BhBdHandlersAddrConv {
    uintptr_t addr;
    void *ptr;
} BhBdHandlersAddrConv;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct BhBdHandlersActor {
    s16 pos_x;              /* 0x00: World X coordinate */
    s16 pos_y;              /* 0x02: World Y coordinate */
    s16 pos_z;              /* 0x04: World Z coordinate */
    s16 yaw;                /* 0x06: Facing yaw angle */
    u8 data_08[4];          /* 0x08..0x0B: Intermediate orientation bytes */
    s16 root_part_idx;      /* 0x0C: Root part index in gArenaWork_0002 */
    s16 base_yaw;           /* 0x0E: Base heading passed to WorldGrid_060 */
    s16 slot_10;            /* 0x10: Auxiliary actor halfword */
    s16 speed_12;           /* 0x12: Signed movement speed */
    u8 data_14[6];          /* 0x14..0x19: Intermediate actor bytes */
    u8 type_id;             /* 0x1A: Actor archetype index in gArenaWork_0010 */
    u8 slot_1B;             /* 0x1B: Auxiliary actor byte */
    s16 slot_1C;            /* 0x1C: Auxiliary actor halfword */
    s16 cooldown_1E;        /* 0x1E: Action cooldown frame counter */
    u32 flags;              /* 0x20: Actor state bitmask */
    u8 burst_count_24;      /* 0x24: Consecutive attack burst counter */
    u8 partner_idx;         /* 0x25: Linked partner actor index in gBhState_0007 */
    u8 phase_26;            /* 0x26: Phase / burst tracking counter */
    u8 data_27[5];          /* 0x27..0x2B: Intermediate actor bytes */
    s16 state_timer;        /* 0x2C: State countdown timer */
    u8 data_2E[8];          /* 0x2E..0x35: Intermediate actor bytes */
    u8 state_36;            /* 0x36: Sub-state byte cleared on attack trigger */
    u8 slot_37;             /* 0x37: Auxiliary actor byte */
    u8 data_38[5];          /* 0x38..0x3C: Intermediate actor bytes */
    s8 era_slot_3D;         /* 0x3D: Era table slot index (-1 when pending init) */
    u8 data_3E[9];          /* 0x3E..0x46: Intermediate actor bytes */
    u8 status_flags;        /* 0x47: Collision and camera status bits */
    s16 state_48;           /* 0x48: Pending vertical position override */
    u8 data_4A[6];          /* 0x4A..0x4F: Trailing actor bytes */
} BhBdHandlersActor;

/* 0x10-byte articulated part node entry in gArenaWork_0002. */
typedef struct BhBdHandlersPartNode {
    s16 pos_x;              /* 0x00: Local X offset */
    s16 pos_y;              /* 0x02: Local Y offset */
    s16 pos_z;              /* 0x04: Local Z offset */
    u16 yaw_06;             /* 0x06: Joint yaw rotation */
    u16 rot_08;             /* 0x08: Secondary rotation */
    u16 rot_0A;             /* 0x0A: Tertiary rotation */
    s8 child_idx;           /* 0x0C: Child part index */
    s8 sibling_idx;         /* 0x0D: Sibling part index */
    s16 state_0E;           /* 0x0E: Part state flag */
} BhBdHandlersPartNode;

/* 0x68-byte actor archetype entry in gArenaWork_0010. */
typedef struct BhBdHandlersActorType {
    u8 data_00[0x0C];       /* 0x00..0x0B: Leading archetype fields */
    s16 radius_0C;          /* 0x0C: Interaction/collision radius (gArenaWork_0011) */
    u8 data_0E[0x12];       /* 0x0E..0x1F: Intermediate archetype fields */
    s16 offset_x_20;        /* 0x20: Computed muzzle/aim X offset */
    s16 offset_y_22;        /* 0x22: Computed muzzle/aim Y offset */
    s16 offset_z_24;        /* 0x24: Computed muzzle/aim Z offset */
    u8 data_26[0x1A];       /* 0x26..0x3F: Intermediate archetype fields */
    s16 cruise_speed_40;    /* 0x40: Default forward speed (gArenaWork_0057) */
    u8 data_42[0x0E];       /* 0x42..0x4F: Intermediate archetype fields */
    s8 sub_table_idx_50;    /* 0x50: Index into 0x16-byte gArenaWork_0797 (gArenaWork_0816) */
    u8 data_51[0x17];       /* 0x51..0x67: Trailing archetype fields */
} BhBdHandlersActorType;

/* 0x70-byte vehicle archetype entry in gArenaWork_0017. */
typedef struct BhBdHandlersVehicleSpec {
    u8 data_00[0x0C];       /* 0x00..0x0B: Leading vehicle specification fields */
    s16 radius_0C;          /* 0x0C: Vehicle collision radius (gArenaWork_0018) */
    u8 data_0E[0x47];       /* 0x0E..0x54: Intermediate vehicle specification fields */
    u8 mode_table_idx_55;   /* 0x55: Index into 0x0A-byte gGameData_0270 (gArenaWork_0836) */
    u8 data_56[0x1A];       /* 0x56..0x6F: Trailing vehicle specification fields */
} BhBdHandlersVehicleSpec;

/* Active player/vehicle entity prefix referenced by gBhState_0019 / gBhState_0486. */
typedef struct BhBdHandlersPlayerView {
    s16 pos_x;              /* 0x00: World X coordinate */
    s16 pos_y;              /* 0x02: World Y coordinate */
    s16 pos_z;              /* 0x04: World Z coordinate */
    u8 data_06[0x14];       /* 0x06..0x19: Intermediate entity state */
    u8 vehicle_type;        /* 0x1A: Active vehicle type index */
    u8 data_1B;             /* 0x1B: Trailing alignment byte */
} BhBdHandlersPlayerView;

/* 0x1C-byte debug variable descriptor entry in gGameData_0089. */
typedef struct BhBdDebugVarEntry {
    u32 name_addr;          /* 0x00: 32-bit virtual pointer to display label string */
    u32 base_addr;          /* 0x04: Direct variable address or struct base address */
    u32 field_addr;         /* 0x08: Target field address within struct slot 0 */
    s32 min_val;            /* 0x0C: Minimum clamped integer value */
    s32 max_val;            /* 0x10: Maximum clamped integer value */
    s16 step_shift;         /* 0x14: Right-shift divisor applied to stick input */
    u8 data_16[2];          /* 0x16..0x17: Alignment bytes */
    u32 field_type;         /* 0x18: Field format type (BhBdDebugVarType) */
} BhBdDebugVarEntry;

/* 8-byte menu label table entry in gBhConst_0210. */
typedef struct BhBdDebugLabelEntry {
    u32 label_addr;         /* 0x00: 32-bit virtual pointer to option label string */
    u32 reserved_04;        /* 0x04: Trailing word */
} BhBdDebugLabelEntry;

/* 6-byte controller pad state entry in gBhState_0025. */
typedef struct BhBdHandlersContPad {
    u16 button;             /* 0x00: Held/pressed button bitmask */
    s8 stick_x;             /* 0x02: Signed horizontal analog stick axis */
    s8 stick_y;             /* 0x03: Signed vertical analog stick axis */
    u8 errno_val;           /* 0x04: Controller read status */
    u8 reserved_05;         /* 0x05: Trailing alignment byte */
} BhBdHandlersContPad;

/* Packed 2-byte signed pair layout for BH_BDH_DVAR_PAIR_S8 debug variables. */
typedef struct BhBdDebugPairS8 {
    s8 first;               /* 0x00: First signed byte value */
    s8 second;              /* 0x01: Second signed byte value */
} BhBdDebugPairS8;

/* Strided 16-bit pair layout for BH_BDH_DVAR_PAIR_S16 debug variables. */
typedef struct BhBdDebugPairS16 {
    s16 first;              /* 0x00: First signed halfword value */
    u8 data_02[2];          /* 0x02..0x03: Intermediate bytes */
    s16 second;             /* 0x04: Second signed halfword value */
} BhBdDebugPairS16;

#endif /* WORLD_BUILDINGS_AND_DOORS_HANDLERS_H */
