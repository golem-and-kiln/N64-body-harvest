#ifndef CUTSCENE_CUTSCENE_ENGINE_STATE_H
#define CUTSCENE_CUTSCENE_ENGINE_STATE_H

#include "common.h"

/* Era identifiers stored in gBhState_0004. */
typedef enum BhCsStateEraId {
    BH_CS_STATE_ERA_SIBERIA = 4
} BhCsStateEraId;

/* Room stage identifiers stored in gBhState_0395. */
typedef enum BhCsStateStageId {
    BH_CS_STATE_STAGE_SIBERIA_20 = 0x20
} BhCsStateStageId;

/* Facing quadrants (0..3) stored in BhCsStateObjectInstance.rot_quadrant. */
typedef enum BhCsStateQuadrant {
    BH_CS_STATE_QUADRANT_NORTH = 0,
    BH_CS_STATE_QUADRANT_EAST  = 1,
    BH_CS_STATE_QUADRANT_SOUTH = 2,
    BH_CS_STATE_QUADRANT_WEST  = 3
} BhCsStateQuadrant;

/* Special cutscene object type IDs checked in Cs_Task_041 and Cs_Task_043. */
typedef enum BhCsStateObjectType {
    BH_CS_STATE_OBJ_FORCEFIELD = 0x18,
    BH_CS_STATE_OBJ_LARGE_PROP = 0x1E,
    BH_CS_STATE_OBJ_CHARACTER  = 0x1F
} BhCsStateObjectType;

/* Debug overlay modes stored in gCsData_0133. */
typedef enum BhCsStateDebugMode {
    BH_CS_STATE_DBG_PRESSURE_PLATE = 1,
    BH_CS_STATE_DBG_BOUNDS_A       = 2,
    BH_CS_STATE_DBG_BOUNDS_B       = 3,
    BH_CS_STATE_DBG_DOOR_SPAWN     = 5,
    BH_CS_STATE_DBG_WALK_TO        = 6
} BhCsStateDebugMode;

/* Object type descriptor flags (BhCsStateObjectTypeInfo.flags_40 and flags_44). */
#define BH_CS_STATE_OBJ_F40_WALK_TO       0x00000004U
#define BH_CS_STATE_OBJ_F40_ARTICULATED   0x00000100U
#define BH_CS_STATE_OBJ_F40_EXT_BOX       0x00400000U
#define BH_CS_STATE_OBJ_F40_ALT_IF_ON     0x04000000U
#define BH_CS_STATE_OBJ_F40_ALT_IF_OFF    0x08000000U
#define BH_CS_STATE_OBJ_F40_MODEL_ALT     0x10000000U
#define BH_CS_STATE_OBJ_F44_TRANSPARENT   0x00000001U

/* Object instance bitmasks and packed pickup descriptor masks. */
#define BH_CS_STATE_INST_FLAG_ACTIVE      0x01U
#define BH_CS_STATE_ITEM_KIND_MASK        0x03U
#define BH_CS_STATE_ITEM_KIND_POWERUP     0x02U
#define BH_CS_STATE_ITEM_INDEX_MASK       0xFCU
#define BH_CS_STATE_ITEM_INDEX_SHIFT      2

/* Cutscene engine bitflags stored in gCsData_0116. */
#define BH_CS_STATE_FLAG_SHOW_PICKUP      0x00000010

/* World bitmask indices tested in Cs_Task_041. */
#define BH_CS_STATE_WFLAG_GROUP_0         0
#define BH_CS_STATE_WFLAG_FORCEFIELD_OFF  2

/* World coordinate, frustum culling, angle, and matrix layout constants. */
#define BH_CS_STATE_TILE_OFFSET           0x60
#define BH_CS_STATE_MTX_BYTES             0x40
#define BH_CS_STATE_MTX_S32_STRIDE        0x10
#define BH_CS_STATE_PART_VEC_STRIDE       3
#define BH_CS_STATE_PART_COUNT_MASK       0xFF
#define BH_CS_STATE_PART_SHIFT            6
#define BH_CS_STATE_PART_ALIGN_ADD        5
#define BH_CS_STATE_PART_ALIGN_MASK       (-6)
#define BH_CS_STATE_SEG7_BASE             0x07000000U
#define BH_CS_STATE_K0_PHYS_MASK          0x1FFFFFFFU

#define BH_CS_STATE_ROT_QUAD_SHIFT        14
#define BH_CS_STATE_FIXED16_SHIFT         16
#define BH_CS_STATE_FIXED16_F             65536.0f
#define BH_CS_STATE_ANGLE_HALF_DEG_D      180.0
#define BH_CS_STATE_ANGLE_HALF_FIXED_F    32768.0f
#define BH_CS_STATE_CULL_RADIUS_SCALE     1.5
#define BH_CS_STATE_FRUSTUM_SECTOR        0x238E
#define BH_CS_STATE_ROOT_SCALE            0x40
#define BH_CS_STATE_LEAF_SCALE            0x100
#define BH_CS_STATE_FORCEFIELD_HALF_SPAN  0x14
#define BH_CS_STATE_FORCEFIELD_Y_OFFSET   165.0f
#define BH_CS_STATE_FORCEFIELD_P3         0xC8
#define BH_CS_STATE_FORCEFIELD_P5         0xC8U
#define BH_CS_STATE_FORCEFIELD_P8         0x78U
#define BH_CS_STATE_FORCEFIELD_P10        0x32U
#define BH_CS_STATE_FORCEFIELD_P11        0x64U
#define BH_CS_STATE_PICKUP_SPRITE_SCALE   0x28

/* Camera yaw octant boundaries in degrees for front-to-back room sorting. */
#define BH_CS_STATE_YAW_45                45.0f
#define BH_CS_STATE_YAW_90                90.0f
#define BH_CS_STATE_YAW_135               135.0f
#define BH_CS_STATE_YAW_180               180.0f
#define BH_CS_STATE_YAW_225               225.0f
#define BH_CS_STATE_YAW_270               270.0f
#define BH_CS_STATE_YAW_315               315.0f

/* Debug bounding-quad dimensions and elevation levels passed to Cs_Task_029. */
#define BH_CS_STATE_DBG_WALK_SIZE         5
#define BH_CS_STATE_DBG_WALK_Y            2
#define BH_CS_STATE_DBG_BOUNDS_Y          7
#define BH_CS_STATE_DBG_EXT_Y             0x0A
#define BH_CS_STATE_DBG_PLATE_Y           5
#define BH_CS_STATE_DBG_PLATE_THICKNESS   0x0F
#define BH_CS_STATE_DBG_COLOR_BRIGHT      0xFAU

/* N64 F3DEX display list command words and operands. */
#define BH_CS_STATE_GFX_MOVEMEM_L0        0x03860010U
#define BH_CS_STATE_GFX_MOVEMEM_L1        0x03880010U
#define BH_CS_STATE_GFX_MOVEMEM_L2        0x038A0010U
#define BH_CS_STATE_GFX_SP_MTX_PUSH_LOAD  0x01060040U
#define BH_CS_STATE_GFX_SP_DL             0x06000000U
#define BH_CS_STATE_GFX_SP_DL_SEG7        0x06010000U
#define BH_CS_STATE_GFX_SET_OTHR_H_LUT    0xBA000E02U
#define BH_CS_STATE_GFX_LUT_RGBA16        0x00008000U
#define BH_CS_STATE_GFX_MOVEWORD_SEG_0    0xBC000002U
#define BH_CS_STATE_GFX_SEG0_BASE_VAL     0x80000060U
#define BH_CS_STATE_GFX_MOVEWORD_SEG_6    0xBC001806U
#define BH_CS_STATE_GFX_MOVEWORD_SEG_7    0xBC001C06U
#define BH_CS_STATE_GFX_SP_POPMTX         0xBD000000U
#define BH_CS_STATE_GFX_COMBINE_TEX_HI    0xFC323864U
#define BH_CS_STATE_GFX_COMBINE_TEX_LO    0xFF73FFFFU
#define BH_CS_STATE_GFX_COMBINE_SHADE_HI  0xFCFFFFFFU
#define BH_CS_STATE_GFX_COMBINE_SHADE_LO  0xFFFE793CU

/* Era trigger table capacity (11 u32 entries = 0x2C bytes per era). */
#define BH_CS_STATE_ERA_TRIGGER_COUNT     11

/* Union for converting between 32-bit virtual addresses and host pointers without casts. */
typedef union BhCsStateAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCsStateAddrConv;

/* Typed function-pointer bridge for BhWorld_TestBitmaskPair (declared void(void) in bh_prototypes.h). */
typedef union BhCsStateBitmaskBridge {
    void (*sdk_decl_fn)(void);
    s32 (*test_fn)(s32 group_idx, s32 bit_idx);
} BhCsStateBitmaskBridge;

/* 8-byte RSP/RDP display list command pair written to gBhState_0023. */
typedef struct BhCsStateGfxCmd {
    u32 w0; /* 0x00: Opcode and high operand */
    u32 w1; /* 0x04: Low operand or address */
} BhCsStateGfxCmd;

/* 0x38-byte indoor room door configuration entry pointed to by gCsData_0124. */
typedef struct BhCsStateRoomDoorInfo {
    u8 data_00[0x04]; /* 0x00..0x03: Door mode and alignment bytes */
    s32 spawn_x;      /* 0x04: Base room spawn X coordinate */
    s32 spawn_z;      /* 0x08: Room spawn Z coordinate */
    u8 data_0C[0x2C]; /* 0x0C..0x37: Remaining door configuration fields */
} BhCsStateRoomDoorInfo;

/* 0x48-byte cutscene object type descriptor entry pointed to by gCsData_0121. */
typedef struct BhCsStateObjectTypeInfo {
    u32 model_id_00;   /* 0x00: Primary display list or model address */
    u32 alt_model_04;  /* 0x04: Secondary/alternate display list address */
    s16 walk_to_x_off; /* 0x08: Walk-to target X offset */
    s16 walk_to_z_off; /* 0x0A: Walk-to target Z offset */
    u8 data_0C[0x0C];  /* 0x0C..0x17: Intermediate object metadata */
    u16 width;         /* 0x18: Footprint width */
    u16 depth;         /* 0x1A: Footprint depth */
    u8 data_1C[0x10];  /* 0x1C..0x2B: Animation and initial rotation attributes */
    s16 init_pos_x_2C; /* 0x2C: Secondary part X offset */
    s16 init_pos_y_2E; /* 0x2E: Secondary part Y offset */
    s16 init_pos_z_30; /* 0x30: Secondary part Z offset */
    s16 plate_offset;  /* 0x32: Pressure-plate lateral offset */
    s16 plate_width;   /* 0x34: Pressure-plate span width */
    s16 sub_x_offset;  /* 0x36: Secondary collision box X offset */
    s16 sub_z_offset;  /* 0x38: Secondary collision box Z offset */
    u8 sub_width;      /* 0x3A: Secondary collision box width */
    u8 sub_depth;      /* 0x3B: Secondary collision box depth */
    u8 data_3C[0x04];  /* 0x3C..0x3F: Reserved bytes */
    u32 flags_40;      /* 0x40: Primary object behavior and rendering flags */
    u32 flags_44;      /* 0x44: Secondary object pass/state flags */
} BhCsStateObjectTypeInfo;

/* 0x30-byte placed room object instance entry anchored at gCsData_0169. */
typedef struct BhCsStateObjectInstance {
    u8 type_id;       /* 0x00: Index into BhCsStateObjectTypeInfo table */
    u8 slot_01;       /* 0x01: Reserved byte */
    s16 pos_x;        /* 0x02: Room X position */
    s16 pos_y;        /* 0x04: Room Y position */
    s16 pos_z;        /* 0x06: Room Z position */
    u8 rot_quadrant;  /* 0x08: Facing quadrant (BhCsStateQuadrant) */
    u8 data_09[0x0B]; /* 0x09..0x13: Reserved runtime fields */
    f32 rot_x;        /* 0x14: Runtime X rotation in degrees */
    f32 rot_y;        /* 0x18: Runtime Y rotation in degrees */
    f32 rot_z;        /* 0x1C: Runtime Z rotation in degrees */
    f32 offset_x;     /* 0x20: Runtime X offset */
    f32 offset_y;     /* 0x24: Runtime Y offset */
    f32 offset_z;     /* 0x28: Runtime Z offset */
    u8 flags_2C;      /* 0x2C: Palette/item slot and trigger flags */
    u8 bitmask_2D;    /* 0x2D: World bitmask index */
    u8 flags_2E;      /* 0x2E: Active/toggle status bitmask */
    u8 slot_2F;       /* 0x2F: Alignment byte */
} BhCsStateObjectInstance;

/* 0x0C-byte powerup presentation record anchored at gCsData_0009. */
typedef struct BhCsStatePowerupInfo {
    u32 model_dl;        /* 0x00: Display list address for 3D powerup model */
    u8 data_04[0x04];    /* 0x04..0x07: Persistence and pickup flags */
    u32 render_as_model; /* 0x08: Nonzero to render 3D model, zero for 2D sprite */
} BhCsStatePowerupInfo;

/* 0x2C-byte per-era trigger model table row anchored at gCsData_0010. */
typedef struct BhCsStateEraTriggerRow {
    u32 entries[BH_CS_STATE_ERA_TRIGGER_COUNT]; /* 0x00..0x2B: Display list addresses */
} BhCsStateEraTriggerRow;

/* 0x0C-byte 3D float vector for pickup preview position at gCsData_0157. */
typedef struct BhCsStateVec3f {
    f32 x; /* 0x00: X coordinate */
    f32 y; /* 0x04: Y coordinate */
    f32 z; /* 0x08: Z coordinate */
} BhCsStateVec3f;

void Cs_Task_036(void);
void Cs_Task_037(void);
void Cs_Task_038(void);
void Cs_Task_039(void);
void Cs_Task_040(void);
void Cs_Task_041(s32 obj_idx);
void Cs_Task_042(void);
void Cs_Task_043(void);
void Cs_Task_044(s32 obj_idx);
void Cs_Task_045(s32 obj_idx);
void Cs_Task_046(s32 obj_idx);
void Cs_Task_047(s32 part_count, u16 *rot_parts, s32 *pos_parts, s16 *scale_parts, void *dl_addr);

#endif /* CUTSCENE_CUTSCENE_ENGINE_STATE_H */
