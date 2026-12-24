#ifndef CUTSCENE_CUTSCENE_ENGINE_CORE_H
#define CUTSCENE_CUTSCENE_ENGINE_CORE_H

#include "common.h"

/* Era identifiers stored in gBhState_0004. */
typedef enum BhCsEngineEra {
    BH_CS_ERA_AMERICA = 3,
    BH_CS_ERA_SIBERIA = 4
} BhCsEngineEra;

/* Trigger / object facing quadrants (0..3). */
typedef enum BhCsFacingQuadrant {
    BH_CS_QUADRANT_0 = 0,
    BH_CS_QUADRANT_1 = 1,
    BH_CS_QUADRANT_2 = 2,
    BH_CS_QUADRANT_3 = 3
} BhCsFacingQuadrant;

/* Special object type IDs handled during room initialization in Cs_Task_008. */
typedef enum BhCsSpecialObjectType {
    BH_CS_OBJ_TYPE_WAYPOINT   = 29,
    BH_CS_OBJ_TYPE_LARGE_PROP = 30,
    BH_CS_OBJ_TYPE_CHARACTER  = 31
} BhCsSpecialObjectType;

/* Animation axis modes masked from BhCsObjectTypeInfo.flags_40 (bits 9..14). */
typedef enum BhCsAnimAxisMode {
    BH_CS_ANIM_ROT_X = 0x0200U,
    BH_CS_ANIM_ROT_Y = 0x0400U,
    BH_CS_ANIM_ROT_Z = 0x0800U,
    BH_CS_ANIM_POS_X = 0x1000U,
    BH_CS_ANIM_POS_Y = 0x2000U,
    BH_CS_ANIM_POS_Z = 0x4000U
} BhCsAnimAxisMode;

/* Indoor room lighting modes stored in gCsData_0147. */
#define BH_CS_LIGHT_NORMAL             1
#define BH_CS_LIGHT_FLICKER_ON         2
#define BH_CS_LIGHT_FLICKER_OFF        4
#define BH_CS_LIGHT_FLICKER_MASK       6
#define BH_CS_LIGHT_RED_FLASH          8

/* Room lighting intensity and red-flash oscillation bounds. */
#define BH_CS_LIGHT_MIN_LEVEL          0x28
#define BH_CS_LIGHT_RED_MAX_LEVEL      0xDC
#define BH_CS_LIGHT_RED_CEILING        0xDD
#define BH_CS_LIGHT_RED_STEP           0x0F
#define BH_CS_LIGHT_RED_SFX_ID         0x17D
#define BH_CS_LIGHT_MAX_BASE           0xB4
#define BH_CS_LIGHT_OBJ_WEIGHT         0x2D
#define BH_CS_LIGHT_MAX_INTENSITY      0xFF
#define BH_CS_LIGHT_PULSE_LIMIT        0x14

/* Exit-door proximity check and angle conversion constants for Cs_Task_001. */
#define BH_CS_DOOR_MODE_AUTO_EXIT      4U
#define BH_CS_BTN_ACTION_MASK          0x8000
#define BH_CS_FLAG_EXIT_DOOR           0x800
#define BH_CS_DOOR_POS_BIAS            96.0f
#define BH_CS_DOOR_MIN_Z               0.0f
#define BH_CS_DOOR_MAX_Z               30.0f
#define BH_CS_DEG_HALF_CIRCLE          180.0
#define BH_CS_FIXED16_HALF_CIRCLE      32768.0

/* Room setup constants and bitflags for Cs_Task_008 and Cs_Task_009. */
#define BH_CS_ROOM_GRID_SIZE           0x64
#define BH_CS_ROOM_MAX_OBJECTS         16
#define BH_CS_OBJ_BANK_CAPACITY        32
#define BH_CS_CHARS_PER_ERA            15

#define BH_CS_SPEC_TYPE_MASK           0x1FU
#define BH_CS_SPEC_ROT_MASK            0x60U
#define BH_CS_SPEC_ROT_SHIFT           5
#define BH_CS_SPEC_ACTIVE_BIT          0x80U

#define BH_CS_BITMASK_IDX_MASK         0x3FU
#define BH_CS_BITMASK_VALID_LIMIT      0x38
#define BH_CS_BITMASK_FLAG_BIT         0x40U

#define BH_CS_INST_FLAG_ACTIVE         0x01U
#define BH_CS_INST_FLAG_HIDDEN         0x02U

#define BH_CS_OBJ_FLAG_COUNTABLE       0x00000008U
#define BH_CS_OBJ_FLAG_PULSE_LIGHT     0x00000040U
#define BH_CS_OBJ_FLAG_ALT_COUNTER     0x00000080U
#define BH_CS_OBJ_FLAG_WORLD_AXIS      0x00000100U
#define BH_CS_OBJ_FLAG_ANIM_MASK       0x00007F00U
#define BH_CS_OBJ_FLAG_AXIS_MASK       0x00007E00U
#define BH_CS_OBJ_FLAG_HIDE_IF_ON      0x00020000U
#define BH_CS_OBJ_FLAG_HIDE_IF_OFF     0x00040000U
#define BH_CS_OBJ_FLAG_FORCE_HIDDEN    0x00080000U
#define BH_CS_OBJ_FLAG_AUTO_MASK       0x000E0000U
#define BH_CS_OBJ_FLAG_INVERT_STEP     0x01000000U
#define BH_CS_OBJ_FLAG_POST_INIT_B     0x20000000U
#define BH_CS_OBJ_FLAG_POST_INIT_A     0x40000000U
#define BH_CS_OBJ_FLAG_LARGE_GRID      0x80000000U

#define BH_CS_TILE_WORLD_SIZE          0x60
#define BH_CS_TILE_WORLD_HALF          0x90
#define BH_CS_SUBTILE_SCALE            8

#define BH_CS_BLD_MODE_SHIFT           2
#define BH_CS_BLD_MODE_MASK            0x0FU

/* World bitmask indices tested in Cs_Task_011. */
#define BH_CS_SIBERIA_STAGE_1E         0x1E
#define BH_CS_WFLAG_SIBERIA_ALERT      1
#define BH_CS_WFLAG_SIBERIA_LOW_HP     2
#define BH_CS_WFLAG_AMERICA_ALARM      0x36
#define BH_CS_WFLAG_SIBERIA_WARMTH     0x37

/* Typed function-pointer adapter for BhWorld_TestBitmaskPair (incomplete prototype in bh_prototypes.h). */
typedef s32 (*BhCsBitmaskTestFn)(s32 group_idx, s32 bit_idx);

/* Union for converting between 32-bit guest addresses and host pointers without pointer casts. */
typedef union BhCsAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCsAddrConv;

/* 0x38-byte indoor room door/camera configuration entry in gCsData_0016 (pointed to by gCsData_0124). */
typedef struct BhCsRoomDoorInfo {
    u8 mode;                /* 0x00: Door interaction/exit mode */
    u8 data_01[3];          /* 0x01..0x03: Alignment bytes */
    s32 spawn_x;            /* 0x04: Base room spawn X coordinate */
    s32 spawn_z;            /* 0x08: Room spawn Z coordinate */
    u8 data_0C[4];          /* 0x0C..0x0F: Reserved door metadata */
    f32 scale_x;            /* 0x10: X coordinate divisor */
    f32 scale_z;            /* 0x14: Z coordinate divisor */
    u8 data_18[0x10];       /* 0x18..0x27: Intermediate room parameters */
    s16 door_x;             /* 0x28: Exit door X center offset */
    s16 door_width;         /* 0x2A: Exit door trigger width */
    u8 data_2C[0x0C];       /* 0x2C..0x37: Trailing door fields */
} BhCsRoomDoorInfo;

/* 0x20-byte room auxiliary table record for gCsData_0012 / gCsData_0015. */
typedef struct BhCsRoomAuxRecord {
    u8 data_00[0x20];       /* 0x00..0x1F: Room-indexed auxiliary data */
} BhCsRoomAuxRecord;

/* 0x48-byte cutscene object type descriptor entry pointed to by gCsData_0121. */
typedef struct CutsceneEngineCoreBhCsObjectTypeInfo {
    u32 model_id_00;        /* 0x00: Model/asset ID (0 skips instance placement) */
    u8 data_04[4];          /* 0x04..0x07: Leading object type metadata */
    s16 walk_to_x_off;      /* 0x08: Walk-to X offset relative to instance */
    s16 walk_to_z_off;      /* 0x0A: Walk-to Z offset relative to instance */
    u8 data_0C[0x0A];       /* 0x0C..0x15: Intermediate object attributes */
    u16 init_state_16;      /* 0x16: Initial state copied when stage object bit is set */
    u16 width;              /* 0x18: Object footprint X width */
    u16 depth;              /* 0x1A: Object footprint Z depth */
    s8 base_y_1C;           /* 0x1C: Signed base Y elevation */
    u8 slot_1D;             /* 0x1D: Reserved byte */
    s16 init_timer_1E;      /* 0x1E: Initial animation frame offset when active */
    f32 anim_step_20;       /* 0x20: Per-frame animation delta */
    u8 data_24[2];          /* 0x24..0x25: Reserved bytes */
    s16 init_rot_x_26;      /* 0x26: Base X rotation */
    s16 init_rot_y_28;      /* 0x28: Base Y rotation */
    s16 init_rot_z_2A;      /* 0x2A: Base Z rotation */
    s16 init_pos_x_2C;      /* 0x2C: Base X offset */
    s16 init_pos_y_2E;      /* 0x2E: Base Y offset */
    s16 init_pos_z_30;      /* 0x30: Base Z offset */
    u8 data_32[0x0E];       /* 0x32..0x3F: Collision and sub-box parameters */
    u32 flags_40;           /* 0x40: Primary object behavior and animation flags */
    u32 flags_44;           /* 0x44: Secondary object flags */
} CutsceneEngineCoreBhCsObjectTypeInfo;

/* 0x900-byte per-room bank of 32 object type descriptors in gCsData_0011. */
typedef struct BhCsObjectBank {
    CutsceneEngineCoreBhCsObjectTypeInfo entries[BH_CS_OBJ_BANK_CAPACITY];
} BhCsObjectBank;

/* 0x30-byte placed room object instance entry in gCsData_0169. */
typedef struct CutsceneEngineCoreBhCsObjectInstance {
    u8 type_id;             /* 0x00: Object type index into gCsData_0121 */
    u8 slot_01;             /* 0x01: Reserved byte */
    s16 pos_x;              /* 0x02: Room X position */
    s16 pos_y;              /* 0x04: Room Y position */
    s16 pos_z;              /* 0x06: Room Z position */
    u8 rot_quadrant;        /* 0x08: Facing quadrant (BhCsFacingQuadrant) */
    u8 data_09[3];          /* 0x09..0x0B: Reserved bytes */
    u16 slot_0C;            /* 0x0C: Stage-restored state value */
    s16 slot_0E;            /* 0x0E: Initialized to -1 */
    s16 timer_10;           /* 0x10: Animation frame counter/offset */
    u8 slot_12[2];          /* 0x12..0x13: Alignment bytes */
    f32 rot_x;              /* 0x14: Runtime X rotation */
    f32 rot_y;              /* 0x18: Runtime Y rotation */
    f32 rot_z;              /* 0x1C: Runtime Z rotation */
    f32 offset_x;           /* 0x20: Runtime X offset */
    f32 offset_y;           /* 0x24: Runtime Y offset */
    f32 offset_z;           /* 0x28: Runtime Z offset */
    u8 flags_2C;            /* 0x2C: Item slot and trigger flags */
    u8 bitmask_idx_2D;      /* 0x2D: World bitmask reference (low 6 bits) */
    u8 flags_2E;            /* 0x2E: Active/hidden status bitmask */
    u8 slot_2F;             /* 0x2F: Trailing alignment byte */
} CutsceneEngineCoreBhCsObjectInstance;

/* Indoor player/actor spatial block anchored at gCsData_0193. */
typedef struct CutsceneEngineCoreBhCsActorState {
    u8 data_00[0x4C];       /* 0x00..0x4B: Leading actor fields */
    f32 pos_x;              /* 0x4C: World X coordinate */
    f32 pos_y;              /* 0x50: World Y coordinate */
    f32 pos_z;              /* 0x54: World Z coordinate */
} CutsceneEngineCoreBhCsActorState;

/* Room layout script header passed to Cs_Task_008 and stored in gCsData_0130. */
typedef struct BhCsRoomScript {
    u8 data_00[0x30];                           /* 0x00..0x2F: Room header metadata */
    u8 obj_spec[BH_CS_ROOM_MAX_OBJECTS];        /* 0x30..0x3F: Packed object type, rotation, active bit */
    u8 grid_x[BH_CS_ROOM_MAX_OBJECTS];          /* 0x40..0x4F: Object grid X coordinates */
    u8 grid_z[BH_CS_ROOM_MAX_OBJECTS];          /* 0x50..0x5F: Object grid Z coordinates */
    u8 item_flags[BH_CS_ROOM_MAX_OBJECTS];      /* 0x60..0x6F: Per-object flags_2C values */
    u8 bitmask_ref[BH_CS_ROOM_MAX_OBJECTS];     /* 0x70..0x7F: Per-object world bitmask refs */
    u8 grid[BH_CS_ROOM_GRID_SIZE];              /* 0x80..0xE3: 100-byte room floor/tile grid */
    u8 room_flag_e4;                            /* 0xE4: Copied to gCsData_0110 */
    u8 room_flag_e5;                            /* 0xE5: Copied to gCsData_0111 */
    u8 obj_count;                               /* 0xE6: Number of object slots in room */
    u8 room_table_idx;                          /* 0xE7: Room table index stored in gCsData_0168 */
    u8 exit_mode;                               /* 0xE8: Byte stored to gCsData_0066 */
} BhCsRoomScript;

/* 0x18-byte building flags slice anchored at gBhState_0016 (+0x08 from gBhState_0015). */
typedef struct BhCsBuildingFlagsSlot {
    u32 flags_08;           /* 0x00: Building state and room mode bitfield */
    u8 data_04[0x14];       /* 0x04..0x17: Remaining stride to next building slot */
} BhCsBuildingFlagsSlot;

/* Character width/depth byte pair in gCsData_0017. */
typedef struct BhCsCharSizePair {
    u8 width;               /* 0x00: Character footprint width */
    u8 depth;               /* 0x01: Character footprint depth */
} BhCsCharSizePair;

/* 0x1E-byte per-era table of 15 character size pairs in gCsData_0017. */
typedef struct BhCsEraCharSizeRow {
    BhCsCharSizePair chars[BH_CS_CHARS_PER_ERA];
} BhCsEraCharSizeRow;

/* Paired RGB color channels inside the indoor room light block at gCsData_0002. */
typedef struct BhCsLightColorPair {
    u8 col[3];              /* 0x00..0x02: Primary RGB color */
    u8 slot_03;             /* 0x03: Alignment byte */
    u8 col_copy[3];         /* 0x04..0x06: Mirrored RGB color */
    u8 slot_07;             /* 0x07: Alignment byte */
} BhCsLightColorPair;

/* 0x20-byte indoor room light state anchored at gCsData_0002. */
typedef struct BhCsRoomLightState {
    u8 data_00[8];                  /* 0x00..0x07: Leading light header bytes */
    BhCsLightColorPair ambient;     /* 0x08..0x0F: Ambient light color pair */
    u8 data_10[8];                  /* 0x10..0x17: Intermediate direction/header bytes */
    BhCsLightColorPair diffuse;     /* 0x18..0x1F: Diffuse light color pair */
} BhCsRoomLightState;

s32 Cs_OverlayEntry(s32 entry_arg);
void Cs_Task_001(f32 *unused_param);
s32 Cs_Task_002(void);
u8 Cs_Task_003(void);
void Cs_Task_004(s32 *out_x, s32 *out_z);
f32 Cs_Task_005(void);
f32 Cs_Task_006(void);
void Cs_Task_007(s32 *out_x, s32 *out_z, s32 obj_slot_idx);
void Cs_Task_008(void *room_data);
void Cs_Task_009(s16 frame_offset, s32 type_id, s32 inst_idx);
s32 *Cs_Task_010(void);
void Cs_Task_011(void);

#endif /* CUTSCENE_CUTSCENE_ENGINE_CORE_H */
