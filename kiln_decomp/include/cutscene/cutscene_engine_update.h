#ifndef CUTSCENE_CUTSCENE_ENGINE_UPDATE_H
#define CUTSCENE_CUTSCENE_ENGINE_UPDATE_H

#include "common.h"

/* Fixed-point and matrix conversion constants for Cs_Task_048 / Cs_Task_049 / Cs_Task_050. */
#define BH_CS_MTX_FIXED_ONE             0x10000
#define BH_CS_MTX_TRIG_SHIFT            15
#define BH_CS_MTX_SCALE_SHIFT           8
#define BH_CS_MTX_DIM                   4
#define BH_CS_MTX_PACKED_HALF_WORDS     8
#define BH_CS_MTX_HI_MASK               0xFFFF0000U
#define BH_CS_MTX_LO_MASK               0x0000FFFFU
#define BH_CS_MTX_HALF_SHIFT            16
#define BH_CS_K0_PHYS_MASK              0x1FFFFFFFU

/* N64 F3DEX display list commands emitted by Cs_Task_050. */
#define BH_CS_GFX_SP_MTX_PUSH_LOAD      0x01040040U
#define BH_CS_GFX_SP_DL                 0x06000000U
#define BH_CS_GFX_SP_POPMTX             0xBD000000U

/* Cutscene engine state bitflags in gCsData_0116. */
#define BH_CS_FLAG_CAM_PAN_ACTIVE       0x10
#define BH_CS_FLAG_CAM_PAN_CLEAR_MASK   0x3C

/* Camera pan/orbit transition constants in Cs_Task_056. */
#define BH_CS_CAM_ORBIT_STEP            0x0E38
#define BH_CS_CAM_ORBIT_MASK            0xFFFF
#define BH_CS_CAM_ORBIT_FRAMES          0x1E

/* Room coordinate, object type, and audio constants in Cs_Task_052..Cs_Task_056. */
#define BH_CS_TILE_WORLD_SIZE           96.0f
#define BH_CS_ROOM_ORIGIN_BIAS          0x60
#define BH_CS_OBJ_TYPE_WAYPOINT         0x1DU
#define BH_CS_OBJ_TYPE_ELEVATOR         0x1EU
#define BH_CS_OBJ_TYPE_GREECE_SPECIAL   14U
#define BH_CS_ERA_GREECE                1
#define BH_CS_GREECE_SPECIAL_ROOM       3U
#define BH_CS_ELEVATOR_MIN_Y            0.0f
#define BH_CS_ELEVATOR_MAX_Y            60.0f
#define BH_CS_SFX_ELEVATOR_MOVE         0x138
#define BH_CS_SFX_NONE                  (-1)
#define BH_CS_SLOT_NONE                 (-1)

/* World bitmask and object instance bitflags. */
#define BH_CS_BITMASK_IDX_MASK          0x3FU
#define BH_CS_BITMASK_ENABLE_BIT        0x40U
#define BH_CS_INST_FLAG_ACTIVE          0x01U
#define BH_CS_INST_FLAG_TRIGGERED       0x02U

/* Object type descriptor flags in BhCsObjectTypeInfo.flags_40 and flags_44. */
#define BH_CS_OBJ_F40_WORLD_AXIS        0x00000100U
#define BH_CS_OBJ_F40_AXIS_MASK         0x00007E00U
#define BH_CS_OBJ_F40_RESET_ON_ACTIVE   0x00020000U
#define BH_CS_OBJ_F40_RESET_ON_INACTIVE 0x00040000U
#define BH_CS_OBJ_F40_TOGGLE_ACTIVE     0x00080000U
#define BH_CS_OBJ_F40_LOOP_SFX          0x00100000U
#define BH_CS_OBJ_F40_LIMITED_SFX       0x00200000U
#define BH_CS_OBJ_F40_KEEP_ACTIVE       0x00800000U
#define BH_CS_OBJ_F40_INVERT_ANIM       0x01000000U
#define BH_CS_OBJ_F40_USE_EFFECT_DISPATCH 0x20000000U
#define BH_CS_OBJ_F40_SKIP_EFFECT       0x40000000U
#define BH_CS_OBJ_F44_SKIP_BITMASK_SFX  0x00000008U

/* Effect spawn parameters used in Cs_Task_052 and Cs_Task_053. */
#define BH_CS_FX_DEBRIS_LIFE            0x28
#define BH_CS_FX_DEBRIS_SPREAD          0x14U
#define BH_CS_FX_DEBRIS_PARAM           0x14U
#define BH_CS_FX_FIRE_SIZE              0x50U
#define BH_CS_FX_FIRE_FULL_SCALE        0xFFFFU
#define BH_CS_FX_FIRE_R                 0xFFU
#define BH_CS_FX_FIRE_G                 0xAAU
#define BH_CS_FX_FIRE_B                 0x1EU
#define BH_CS_FX_BURST_RADIUS_SMALL     0x32
#define BH_CS_FX_BURST_RADIUS_LARGE     0x50
#define BH_CS_FX_GLOW_RADIUS            0x78
#define BH_CS_FX_GLOW_R1                0xF0U
#define BH_CS_FX_GLOW_G1                0xC8U
#define BH_CS_FX_GLOW_B1                0x64U
#define BH_CS_FX_GLOW_R2                0xFFU
#define BH_CS_FX_GLOW_G2                0xB4U
#define BH_CS_FX_GLOW_B2                0x46U
#define BH_CS_FX_GLOW_ALPHA             0x32U
#define BH_CS_FX_GLOW_FLAG              1U
#define BH_CS_FX_STREAM_SPEED           0x14
#define BH_CS_FX_STREAM_DOWN_VEL        (-0x0A)
#define BH_CS_FX_STREAM_MODE_SIDE       1U
#define BH_CS_FX_STREAM_MODE_DOWN       2U

/* Cardinal facing quadrants (0..3) stored in BhCsObjectInstance.facing. */
typedef enum BhCsFacingQuadrant {
    BH_CS_QUADRANT_0 = 0,
    BH_CS_QUADRANT_1 = 1,
    BH_CS_QUADRANT_2 = 2,
    BH_CS_QUADRANT_3 = 3
} BhCsFacingQuadrant;

/* Object animation axis modes masked from BhCsObjectTypeInfo.flags_40. */
typedef enum BhCsAnimAxisMode {
    BH_CS_ANIM_ROT_X = 0x0200U,
    BH_CS_ANIM_ROT_Y = 0x0400U,
    BH_CS_ANIM_ROT_Z = 0x0800U,
    BH_CS_ANIM_POS_X = 0x1000U,
    BH_CS_ANIM_POS_Y = 0x2000U,
    BH_CS_ANIM_POS_Z = 0x4000U
} BhCsAnimAxisMode;

/* Interactive object effect types stored in BhCsObjectTypeInfo.effect_type. */
typedef enum BhCsObjectEffectType {
    BH_CS_FX_FIRE        = 1,
    BH_CS_FX_BURST_SMALL = 2,
    BH_CS_FX_GLOW        = 3,
    BH_CS_FX_DEBRIS      = 4,
    BH_CS_FX_SPLASH      = 5,
    BH_CS_FX_BURST_LARGE = 6,
    BH_CS_FX_STREAM_SIDE = 7,
    BH_CS_FX_STREAM_DOWN = 8
} BhCsObjectEffectType;

/* Typed function-pointer bridge for BhWorld_TestBitmaskPair (declared void(void) in bh_prototypes.h). */
typedef s32 (*BhCsBitmaskTestFn)(s32 group_idx, s32 bit_idx);

/* Union for converting between 32-bit guest addresses and host pointers without plain casts. */
typedef union BhCsAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCsAddrConv;

/* 8-byte F3DEX display list command word pair. */
typedef struct CutsceneEngineUpdateBhCsGfxCmd {
    u32 w0; /* 0x00: Opcode and upper operand word */
    u32 w1; /* 0x04: Lower operand or RDRAM/segment address */
} CutsceneEngineUpdateBhCsGfxCmd;

/* 0x48-byte cutscene object type descriptor entry pointed to by gCsData_0121. */
typedef struct CutsceneEngineUpdateBhCsObjectTypeInfo {
    u8 data_00[0x0C];       /* 0x00..0x0B: Model ID and walk-to metadata */
    s16 effect_type;        /* 0x0C: Effect dispatch type (BhCsObjectEffectType) */
    s16 effect_x_off;       /* 0x0E: Local X offset for particle/effect spawn */
    s16 effect_y_off;       /* 0x10: Local Y offset for particle/effect spawn */
    s16 effect_z_off;       /* 0x12: Local Z offset for particle/effect spawn */
    s16 sfx_id_14;          /* 0x14: Sound effect ID (-1 when unused) */
    u16 sfx_limit_16;       /* 0x16: Maximum repeat count for limited SFX */
    u16 width;              /* 0x18: Footprint X width */
    u16 depth;              /* 0x1A: Footprint Z depth */
    u8 data_1C[2];          /* 0x1C..0x1D: Elevation and reserved byte */
    u16 init_timer_1E;      /* 0x1E: Maximum animation step count when active */
    f32 anim_step_20;       /* 0x20: Per-frame animation delta */
    u8 data_24[0x1C];       /* 0x24..0x3F: Base transform and collision box fields */
    u32 flags_40;           /* 0x40: Primary object behavior and animation flags */
    u32 flags_44;           /* 0x44: Secondary object behavior flags */
} CutsceneEngineUpdateBhCsObjectTypeInfo;

/* 0x30-byte placed room object instance entry in gCsData_0169. */
typedef struct CutsceneEngineUpdateBhCsObjectInstance {
    u8 type_id;             /* 0x00: Object type index into gCsData_0121 */
    u8 slot_01;             /* 0x01: Reserved byte */
    s16 pos_x;              /* 0x02: Room X position */
    s16 pos_y;              /* 0x04: Room Y position */
    s16 pos_z;              /* 0x06: Room Z position */
    u8 facing;              /* 0x08: Facing quadrant (BhCsFacingQuadrant) */
    u8 slot_09;             /* 0x09: Reserved byte */
    s16 effect_slot;        /* 0x0A: Active effect unit/slot handle (-1 when unset) */
    u16 sfx_count_0C;       /* 0x0C: Play count for limited-repeat sound effects */
    s16 state_0E;           /* 0x0E: Secondary interaction handle (-1 when unset) */
    u16 timer_10;           /* 0x10: Animation frame progress counter */
    u8 slot_12[2];          /* 0x12..0x13: Alignment bytes */
    f32 rot_x;              /* 0x14: Runtime X rotation */
    f32 rot_y;              /* 0x18: Runtime Y rotation */
    f32 rot_z;              /* 0x1C: Runtime Z rotation */
    f32 offset_x;           /* 0x20: Runtime X offset */
    f32 offset_y;           /* 0x24: Runtime Y offset */
    f32 offset_z;           /* 0x28: Runtime Z offset */
    u8 flags_2C;            /* 0x2C: Trigger/item flags */
    u8 bitmask_idx_2D;      /* 0x2D: World bitmask reference (low 6 bits + enable bit 0x40) */
    u8 flags_2E;            /* 0x2E: Active/triggered state bitmask */
    u8 slot_2F;             /* 0x2F: Trailing alignment byte */
} CutsceneEngineUpdateBhCsObjectInstance;

#endif /* CUTSCENE_CUTSCENE_ENGINE_UPDATE_H */
