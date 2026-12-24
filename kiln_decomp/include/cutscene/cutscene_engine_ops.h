#ifndef CUTSCENE_CUTSCENE_ENGINE_OPS_H
#define CUTSCENE_CUTSCENE_ENGINE_OPS_H

#include "common.h"

/* Era identifiers stored in gBhState_0004. */
typedef enum BhCsEraId {
    BH_CS_ERA_GREECE  = 1,
    BH_CS_ERA_AMERICA = 3,
    BH_CS_ERA_SIBERIA = 4
} BhCsEraId;

/* Cutscene room stage IDs in gBhState_0395 checked by Cs_Task_024. */
typedef enum BhCsTriggerStage {
    BH_CS_STAGE_GREECE_6    = 0x06,
    BH_CS_STAGE_AMERICA_28  = 0x28,
    BH_CS_STAGE_GREECE_33   = 0x33,
    BH_CS_STAGE_SIBERIA_3C  = 0x3C,
    BH_CS_STAGE_SIBERIA_45  = 0x45,
    BH_CS_STAGE_GREECE_51   = 0x51,
    BH_CS_STAGE_TARGET_FB   = 0xFB,
    BH_CS_STAGE_TARGET_FC   = 0xFC,
    BH_CS_STAGE_TARGET_FD   = 0xFD
} BhCsTriggerStage;

/* Animated door behavior modes stored in BhCsDoorState.anim_type. */
typedef enum BhCsDoorAnimType {
    BH_CS_DOOR_ANIM_NONE    = 0xFF,
    BH_CS_DOOR_ANIM_ROTATE  = 0x400,
    BH_CS_DOOR_ANIM_SLIDE_X = 0x1000,
    BH_CS_DOOR_ANIM_SLIDE_Y = 0x2000
} BhCsDoorAnimType;

/* Trigger action IDs stored in gCsData_0149 for Cs_Task_024. */
#define BH_CS_ACT_3                     3U
#define BH_CS_ACT_6                     6U
#define BH_CS_ACT_7                     7U
#define BH_CS_ACT_A                     0x0AU
#define BH_CS_ACT_B                     0x0BU

/* World bitmask indices tested in Cs_Task_024. */
#define BH_CS_WFLAG_GREECE_9            0x09
#define BH_CS_WFLAG_SIBERIA_D           0x0D
#define BH_CS_WFLAG_GREECE_F            0x0F
#define BH_CS_WFLAG_GREECE_11           0x11
#define BH_CS_WFLAG_AMERICA_2B          0x2B

/* Cutscene engine bitflags stored in gCsData_0116. */
#define BH_CS_FLAG_BIT_3                0x00000008
#define BH_CS_FLAG_BIT_4                0x00000010
#define BH_CS_FLAG_TRIGGER_FIRED        0x00000100

/* Saved scene object counts and tile grid constants. */
#define BH_CS_SAVED_OBJ_COUNT           16
#define BH_CS_OBJ_FLOAT_COUNT           6
#define BH_CS_OBJ_SLOT_UNSET            (-1)
#define BH_CS_TILE_EMPTY                0xFFU
#define BH_CS_TILE_SIZE                 0x60
#define BH_CS_TILE_HALF                 0x30
#define BH_CS_TILE_HEIGHT               0x30
#define BH_CS_TILE_FRUSTUM_RADIUS       0x48U
#define BH_CS_TILE_FRUSTUM_SECTOR       0x238E
#define BH_CS_TILE_PAL_MASK             0xE0U
#define BH_CS_TILE_PAL_SHIFT            5
#define BH_CS_TILE_TYPE_MASK            0x1CU
#define BH_CS_TILE_TYPE_SHIFT           2
#define BH_CS_TILE_TYPE_DOOR            4
#define BH_CS_TILE_ROT_MASK             0x03U
#define BH_CS_TILE_ROT_SHIFT            14
#define BH_CS_FIXED16_SHIFT             16
#define BH_CS_DOOR_PART_COUNT           1
#define BH_CS_DOOR_ROOT_SCALE           0x40
#define BH_CS_DOOR_LEAF_SCALE           0x100
#define BH_CS_DOOR_MTX_FLAG             1
#define BH_CS_ANGLE_HALF_CIRCLE_F       180.0f
#define BH_CS_ANGLE_HALF_CIRCLE_D       180.0
#define BH_CS_FIXED16_SCALE_F           32768.0f

/* Sky backdrop and debug quad vertex/viewport constants. */
#define BH_CS_SKY_BAND_COUNT            5
#define BH_CS_SKY_TARGET_X              100.0f
#define BH_CS_SKY_TARGET_Y              75.0f
#define BH_CS_SKY_TARGET_Z              700.0f
#define BH_CS_SKY_BASE_Y_OFFSET         0x32
#define BH_CS_SKY_PITCH_DIVISOR         36
#define BH_CS_SKY_SCREEN_W              320.0f
#define BH_CS_SKY_SCREEN_H              240.0f
#define BH_CS_SKY_ORTHO_NEAR            (-100.0f)
#define BH_CS_SKY_ORTHO_FAR             100.0f
#define BH_CS_SKY_ORTHO_SCALE           1.0f
#define BH_CS_SKY_VTX_Z                 (-5)
#define BH_CS_SKY_RIGHT_X               0x140
#define BH_CS_SKY_VTX_COUNT             10
#define BH_CS_SKY_CAM_MODE_ORBIT        4U
#define BH_CS_QUAD_VTX_COUNT            4
#define BH_CS_ALPHA_OPAQUE              0xFFU
#define BH_CS_MTX_BYTES                 0x40
#define BH_CS_RDRAM_KSEG0_BASE          0x80000000U
#define BH_CS_K0_PHYS_MASK              0x1FFFFFFFU

/* N64 F3DEX display list command words and operands. */
#define BH_CS_GFX_DP_PIPESYNC           0xE7000000U
#define BH_CS_GFX_DP_SETOTHERMODE_H     0xBA001402U
#define BH_CS_GFX_DP_SETOTHERMODE_H_TEX 0xBA000E02U
#define BH_CS_GFX_DP_SETOTHERMODE_L     0xB900031DU
#define BH_CS_GFX_DP_SETCOMBINE_HI      0xFCFFFFFFU
#define BH_CS_GFX_DP_SETPRIMCOLOR       0xFA000000U
#define BH_CS_GFX_SP_CLEAR_GEOM         0xB6000000U
#define BH_CS_GFX_SP_SET_GEOM           0xB7000000U
#define BH_CS_GFX_SP_TEXTURE            0xBB000000U
#define BH_CS_GFX_SP_TEXTURE_SCALE      0x80008000U
#define BH_CS_GFX_SP_VTX_QUAD           0x0400103FU
#define BH_CS_GFX_SP_VTX_SKY            0x0400289FU
#define BH_CS_GFX_SP_1TRI               0xBF000000U
#define BH_CS_GFX_SP_2TRIS_0123         0xB1000204U
#define BH_CS_GFX_SP_2TRIS_2345         0xB1040608U
#define BH_CS_GFX_SP_2TRIS_4567         0xB1080A0CU
#define BH_CS_GFX_SP_2TRIS_6789         0xB10C0E10U
#define BH_CS_GFX_SP_MTX_PROJ_LOAD      0x01030040U
#define BH_CS_GFX_SP_MTX_MV_LOAD        0x01020040U
#define BH_CS_GFX_SP_SEGMENT_6          0xBC001806U

#define BH_CS_QUAD_GEOM_CLEAR_BITS      0x00033000U
#define BH_CS_QUAD_COMBINE_PRIM_LO      0xFFFDF6FBU
#define BH_CS_QUAD_TRI_0_1_3            0x00000206U
#define BH_CS_QUAD_TRI_0_3_2            0x00000604U
#define BH_CS_QUAD_GEOM_SET_ZBUF        0x00020000U

#define BH_CS_SKY_OM_L_NO_AA            0x0F0A4000U
#define BH_CS_SKY_OM_L_AA_ZB_OPA        0x00552078U
#define BH_CS_SKY_COMBINE_SHADE_LO      0xFFFE793CU
#define BH_CS_SKY_GEOM_CLEAR_ALL        0xFFFFFFFFU
#define BH_CS_SKY_GEOM_SHADE_SMOOTH     0x00000204U
#define BH_CS_SKY_GEOM_RESTORE          0x00022001U
#define BH_CS_SKY_2TRI_012_123          0x00020406U
#define BH_CS_SKY_2TRI_234_345          0x0006080AU
#define BH_CS_SKY_2TRI_456_567          0x000A0C0EU
#define BH_CS_SKY_2TRI_678_789          0x000E1012U
#define BH_CS_DOOR_TEXLUT_RGBA16        0x00008000U

/* Union bridging 32-bit guest virtual addresses and pointers without casts. */
typedef union BhCsAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCsAddrConv;

/* Function-pointer bridge for BhWorld_TestBitmaskPair (declared void(void) in bh_prototypes.h). */
typedef union BhCsBitmaskBridge {
    void (*sdk_decl_fn)(void);
    s32 (*test_fn)(s32 group_idx, s32 bit_idx);
} BhCsBitmaskBridge;

/* Function-pointer bridge for 0x8001DB44 (named guLookAt in bh_sdk.h, actually guOrtho in libgu). */
typedef union BhCsGuOrthoBridge {
    void (*sdk_lookat_fn)(void *m, f32 x_eye, f32 y_eye, f32 z_eye,
                          f32 x_at, f32 y_at, f32 z_at,
                          f32 x_up, f32 y_up, f32 z_up);
    void (*ortho_fn)(void *m, f32 left, f32 right, f32 bottom, f32 top,
                     f32 near_z, f32 far_z, f32 scale);
} BhCsGuOrthoBridge;

/* 8-byte F3DEX display list command word pair. */
typedef struct CutsceneEngineOpsBhCsGfxCmd {
    u32 w0; /* 0x00: Opcode and high operand word */
    u32 w1; /* 0x04: Low operand or segment/RDRAM address */
} CutsceneEngineOpsBhCsGfxCmd;

/* 16-byte N64 vertex record written into the dynamic vertex buffer at gBhState_0040. */
typedef struct CutsceneEngineOpsBhCsVtx {
    s16 x;    /* 0x00: X coordinate */
    s16 y;    /* 0x02: Y coordinate */
    s16 z;    /* 0x04: Z coordinate */
    u16 flag; /* 0x06: Vertex flags */
    s16 s;    /* 0x08: S texture coordinate */
    s16 t;    /* 0x0A: T texture coordinate */
    u8 r;     /* 0x0C: Red channel */
    u8 g;     /* 0x0D: Green channel */
    u8 b;     /* 0x0E: Blue channel */
    u8 a;     /* 0x0F: Alpha channel */
} CutsceneEngineOpsBhCsVtx;

/* 0x30-byte interior room object instance record in gCsData_0169. */
typedef struct CutsceneEngineOpsBhCsSceneObject {
    u8 type_id;           /* 0x00: Object archetype index */
    u8 slot_01;           /* 0x01: Reserved byte */
    s16 pos_x;            /* 0x02: Room X coordinate */
    s16 pos_y;            /* 0x04: Room Y coordinate */
    s16 pos_z;            /* 0x06: Room Z coordinate */
    u8 facing;            /* 0x08: Facing direction index */
    u8 data_09[5];        /* 0x09..0x0D: Intermediate object fields */
    s16 state_0E;         /* 0x0E: Runtime interaction slot (-1 when unset) */
    s16 state_10;         /* 0x10: Saved/restored object phase halfword */
    u8 data_12[2];        /* 0x12..0x13: Alignment bytes */
    f32 state_floats[6];  /* 0x14..0x2B: Animation progress and transform floats */
    u8 flags_2C;          /* 0x2C: Item slot and trigger flags */
    u8 bitmask_idx_2D;    /* 0x2D: World bitmask index */
    u8 flags_2E;          /* 0x2E: Search/activation flags */
    u8 slot_2F;           /* 0x2F: Trailing alignment byte */
} CutsceneEngineOpsBhCsSceneObject;

/* 0x1C-byte saved snapshot of one scene object stored in BhCsSavedRoomState. */
typedef struct BhCsSavedObjectState {
    f32 state_floats[6];  /* 0x00..0x17: Saved animation/transform floats */
    u8 state_10;          /* 0x18: Saved low byte of BhCsSceneObject.state_10 */
    u8 flags_2E;          /* 0x19: Saved BhCsSceneObject.flags_2E */
    u8 slot_1A[2];        /* 0x1A..0x1B: Alignment bytes */
} BhCsSavedObjectState;

/* 0x1D0-byte saved interior room state snapshot anchored at gBhState_0152. */
typedef struct BhCsSavedRoomState {
    s32 has_saved_state;                        /* 0x000: Nonzero when snapshot is populated */
    BhCsSavedObjectState objects[BH_CS_SAVED_OBJ_COUNT]; /* 0x004..0x1C3: Saved object slots */
    s32 player_yaw;                             /* 0x1C4: Saved player yaw angle */
    f32 player_pos_x;                           /* 0x1C8: Saved player room X coordinate */
    f32 player_pos_z;                           /* 0x1CC: Saved player room Z coordinate */
} BhCsSavedRoomState;

/* 0x58-byte cutscene actor/player state block anchored at gCsData_0193. */
typedef struct CutsceneEngineOpsBhCsActorState {
    u8 data_00[0x0E];     /* 0x00..0x0D: Leading actor state fields */
    s16 yaw;              /* 0x0E: Facing yaw angle */
    u8 data_10[0x3C];     /* 0x10..0x4B: Intermediate actor fields */
    f32 pos_x;            /* 0x4C: World X coordinate */
    f32 pos_y;            /* 0x50: World Y coordinate */
    f32 pos_z;            /* 0x54: World Z coordinate */
} CutsceneEngineOpsBhCsActorState;

/* Animated door descriptor pointed to by gCsData_0124. */
typedef struct CutsceneEngineOpsBhCsDoorState {
    u8 data_00[0x0C];     /* 0x00..0x0B: Walk-to and mode header */
    s32 anim_type;        /* 0x0C: Door animation mode (BhCsDoorAnimType) */
    u8 data_10[0x08];     /* 0x10..0x17: Timing parameters */
    s32 offset_x;         /* 0x18: Child leaf X offset */
    s32 offset_z;         /* 0x1C: Child leaf Z offset */
    u8 data_20[0x0C];     /* 0x20..0x2B: Step and trigger metadata */
    u32 frame_dl;         /* 0x2C: Optional door frame display list address */
} CutsceneEngineOpsBhCsDoorState;

/* Sky gradient band row stop for Cs_Task_031. */
typedef struct BhCsSkyBandStop {
    s16 y_offset;         /* Vertical offset relative to horizon base Y */
    u8 r;                 /* Red channel */
    u8 g;                 /* Green channel */
    u8 b;                 /* Blue channel */
    u8 a;                 /* Alpha channel */
} BhCsSkyBandStop;

#endif /* CUTSCENE_CUTSCENE_ENGINE_OPS_H */
