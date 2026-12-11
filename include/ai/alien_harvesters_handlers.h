#ifndef AI_ALIEN_HARVESTERS_HANDLERS_H
#define AI_ALIEN_HARVESTERS_HANDLERS_H

#include "common.h"
#include "types/bh_structs.h"

/* Walker pool capacity, state sentinel values, and geometry scaling constants. */
#define BH_HARVESTER_WALKER_COUNT          8
#define BH_HARVESTER_WALKER_ACTIVE         (-1)
#define BH_HARVESTER_LEG_MAX_COUNT         8
#define BH_HARVESTER_LEG_FALL_COUNT        6
#define BH_HARVESTER_ZONE_NONE             (-1)
#define BH_HARVESTER_PHYS_ADDR_MASK        0x1FFFFFFFU
#define BH_HARVESTER_MTX_SIZE_BYTES        0x40U
#define BH_HARVESTER_VTX_STRIDE_BYTES      0x10U

#define BH_HARVESTER_TRIG_SCALE            32768.0
#define BH_HARVESTER_ANGLE_90              0x4000
#define BH_HARVESTER_ANGLE_180             0x8000
#define BH_HARVESTER_ANGLE_MASK            0xFFFFU
#define BH_HARVESTER_ANGLE_WRAP_HALF       0x8000
#define BH_HARVESTER_ANGLE_WRAP_FULL       0x10000

#define BH_HARVESTER_DIR_SCALE             127.0f
#define BH_HARVESTER_SHADE_BIAS            0xB4
#define BH_HARVESTER_COLOR_ALPHA_OPAQUE    0xFFU
#define BH_HARVESTER_SHADOW_ALPHA          0x80U
#define BH_HARVESTER_LEG_STATE_ACTIVE      0U
#define BH_HARVESTER_LEG_STATE_FALLING     1U
#define BH_HARVESTER_LEG_STATE_DEAD        2U
#define BH_HARVESTER_FALL_CEILING_OFFSET   0x64
#define BH_HARVESTER_SPLASH_SCALE          0x46U
#define BH_HARVESTER_RADIAL_BASE           0x0A
#define BH_HARVESTER_STEP_DIVISOR          20
#define BH_HARVESTER_FALL_YAW_ODD          0x02BC
#define BH_HARVESTER_FALL_YAW_EVEN         (-0x0190)
#define BH_HARVESTER_FALL_ROLL_STEP        0x012C
#define BH_HARVESTER_CAMERA_RANGE_BASE     0x4000
#define BH_HARVESTER_PROXIMITY_DIST_SQ     0x09C4U
#define BH_HARVESTER_PROXIMITY_Y_BOOST     0x14
#define BH_HARVESTER_HEIGHT_SHIFT          8
#define BH_HARVESTER_JITTER_MOD            16
#define BH_HARVESTER_JITTER_BIAS           8

/* Harvester leg rendering geometry styles stored in BhHarvesterTypeInfo.render_style. */
typedef enum BhHarvesterLegRenderStyle {
    BH_HARVESTER_STYLE_SEGMENTED_SPIKE = 0,
    BH_HARVESTER_STYLE_TAPERED_CLAW    = 1,
    BH_HARVESTER_STYLE_JOINTED_BLADE   = 2
} BhHarvesterLegRenderStyle;

/* Harvester walker behavior states and flags stored in BhHarvesterWalker.state. */
typedef enum BhHarvesterWalkerState {
    BH_HARVESTER_STATE_WALKING    = 0x00,
    BH_HARVESTER_STATE_COLLAPSING = 0x02,
    BH_HARVESTER_STATE_SHATTERING = 0x04,
    BH_HARVESTER_STATE_SINKING    = 0x08,
    BH_HARVESTER_STATE_STATIONARY = 0x10,
    BH_HARVESTER_STATE_FLAG_ALT_YAW = 0x80
} BhHarvesterWalkerState;

/* F3DEX / RDP display list opcodes and state words used by harvester leg and shadow rendering. */
#define BH_HARVESTER_GFX_MTX_MODEL_PUSH    0x01040040U
#define BH_HARVESTER_GFX_MTX_MODEL_NOPUSH  0x01000040U
#define BH_HARVESTER_GFX_MOVEMEM_LOOKATY   0x03840010U
#define BH_HARVESTER_GFX_MOVEMEM_LOOKATX   0x03820010U
#define BH_HARVESTER_GFX_VTX_LEG_10        0x0400289FU
#define BH_HARVESTER_GFX_VTX_SHADOW_5      0x0400144FU
#define BH_HARVESTER_GFX_CLEAR_GEOM        0xB6000000U
#define BH_HARVESTER_GFX_SET_GEOM          0xB7000000U
#define BH_HARVESTER_GFX_SETOTHERMODE_L    0xB900031DU
#define BH_HARVESTER_GFX_SETOTHERMODE_H_13 0xBA001301U
#define BH_HARVESTER_GFX_SETOTHERMODE_H_14 0xBA001402U
#define BH_HARVESTER_GFX_SETOTHERMODE_H_06 0xBA000602U
#define BH_HARVESTER_GFX_SETOTHERMODE_H_10 0xBA001001U
#define BH_HARVESTER_GFX_SETOTHERMODE_H_0C 0xBA000C02U
#define BH_HARVESTER_GFX_TEXTURE           0xBB000001U
#define BH_HARVESTER_GFX_TEXTURE_OFF       0xBB000000U
#define BH_HARVESTER_GFX_SETPRIMCOLOR_0    0xBC00000AU
#define BH_HARVESTER_GFX_SETPRIMCOLOR_4    0xBC00040AU
#define BH_HARVESTER_GFX_SETPRIMCOLOR_20   0xBC00200AU
#define BH_HARVESTER_GFX_SETPRIMCOLOR_24   0xBC00240AU
#define BH_HARVESTER_GFX_POPMTX            0xBD000000U
#define BH_HARVESTER_GFX_TRI1              0xBF000000U
#define BH_HARVESTER_GFX_RDPLOADSYNC       0xE6000000U
#define BH_HARVESTER_GFX_RDPPIPESYNC       0xE7000000U
#define BH_HARVESTER_GFX_RDPTILESYNC       0xE8000000U
#define BH_HARVESTER_GFX_SETTILESIZE       0xF2000000U
#define BH_HARVESTER_GFX_LOADBLOCK         0xF3000000U
#define BH_HARVESTER_GFX_SETTILE_LOAD      0xF5100000U
#define BH_HARVESTER_GFX_SETTILE_DRAW_32   0xF5100800U
#define BH_HARVESTER_GFX_SETTILE_DRAW_64   0xF5101000U
#define BH_HARVESTER_GFX_SETCOMBINE_LEG_HI 0xFC1219FFU
#define BH_HARVESTER_GFX_SETCOMBINE_LEG_LO 0xFFFFFE38U
#define BH_HARVESTER_GFX_SETCOMBINE_SHD_HI 0xFCFFFFFFU
#define BH_HARVESTER_GFX_SETCOMBINE_SHD_LO 0xFFFDF638U
#define BH_HARVESTER_GFX_SETCOMBINE_BDY_HI 0xFC1279FFU
#define BH_HARVESTER_GFX_SETCOMBINE_BDY_LO 0xFFFF9238U
#define BH_HARVESTER_GFX_SETTIMG_TEX16     0xFD100000U

#define BH_HARVESTER_GFX_GEOM_SHADE        0x00010000U
#define BH_HARVESTER_GFX_GEOM_SHADING_SM   0x00020000U
#define BH_HARVESTER_GFX_GEOM_ALL_LOWER    0x0000FFFFU
#define BH_HARVESTER_GFX_GEOM_LIGHTING     0x00020000U
#define BH_HARVESTER_GFX_GEOM_CULL_BACK    0x00002000U
#define BH_HARVESTER_GFX_GEOM_Z_LIGHT_TEX  0x00030205U
#define BH_HARVESTER_GFX_GEOM_FOG_SHADE    0x00022000U
#define BH_HARVESTER_GFX_GEOM_TEXGEN       0x00040000U
#define BH_HARVESTER_GFX_GEOM_LOD_TEXGEN   0x00003000U
#define BH_HARVESTER_GFX_RMODE_TRN_Z       0xC8112078U
#define BH_HARVESTER_GFX_OMH_TLUT_NONE     0x00080000U
#define BH_HARVESTER_GFX_OMH_CYCLE_2       0x00100000U
#define BH_HARVESTER_GFX_OMH_TEX_PERSP     0x00000040U
#define BH_HARVESTER_GFX_OMH_TF_BILERP     0x00002000U
#define BH_HARVESTER_GFX_TEX_SCALE_HALF    0x80008000U
#define BH_HARVESTER_GFX_TEX_SCALE_SHADOW  0x07C00000U
#define BH_HARVESTER_GFX_PRIM_WHITE        0xFFFFFFFFU
#define BH_HARVESTER_GFX_PRIM_SHADOW_GRAY  0x808080FFU

#define BH_HARVESTER_TEX_TILE_LOAD_LEG     0x07080200U
#define BH_HARVESTER_TEX_LOAD_16X16        0x070FF200U
#define BH_HARVESTER_TEX_TILE_DRAW_16X16   0x00080200U
#define BH_HARVESTER_TEX_SIZE_16X16        0x0003C03CU
#define BH_HARVESTER_TEX_SIZE_32X32        0x007C07C0U
#define BH_HARVESTER_TEX_TILE_LOAD_32X32   0x07000050U
#define BH_HARVESTER_TEX_LOAD_32X32        0x0701F100U
#define BH_HARVESTER_TEX_TILE_DRAW_32X32   0x00000050U
#define BH_HARVESTER_TEX_SIZE_32_ST        0x0007C000U

#define BH_HARVESTER_VTX_S_UNIT            0x0400
#define BH_HARVESTER_VTX_T_HALF            0x0200
#define BH_HARVESTER_SHAD_VTX_S_0          0x0080
#define BH_HARVESTER_SHAD_VTX_S_1          0x0100
#define BH_HARVESTER_SHAD_VTX_S_2          0x0200
#define BH_HARVESTER_SHAD_VTX_T_1          0x0180
#define BH_HARVESTER_LEG_VERT_COUNT        10U
#define BH_HARVESTER_SHAD_VERT_COUNT       5U

/* Packed G_TRI1 vertex-pair indices for segmented leg and shadow meshes. */
#define BH_HARVESTER_TRI_LEG_UPPER_0       0x00000206U
#define BH_HARVESTER_TRI_LEG_UPPER_1       0x00000604U
#define BH_HARVESTER_TRI_LEG_UPPER_2       0x00000402U
#define BH_HARVESTER_TRI_LEG_UPPER_3       0x00020406U
#define BH_HARVESTER_TRI_LEG_LOWER_0       0x000C120EU
#define BH_HARVESTER_TRI_LEG_LOWER_1       0x000C0E08U
#define BH_HARVESTER_TRI_LEG_LOWER_2       0x00080E10U
#define BH_HARVESTER_TRI_LEG_LOWER_3       0x0008100AU
#define BH_HARVESTER_TRI_SHADOW_0          0x00000206U
#define BH_HARVESTER_TRI_SHADOW_1          0x00020806U
#define BH_HARVESTER_TRI_SHADOW_2          0x00040608U

/* Union for converting 32-bit guest virtual/segment addresses to host pointers without casts. */
typedef union BhHarvesterAddrConv {
    uintptr_t addr;
    void *ptr;
} BhHarvesterAddrConv;

/* Real signed $v0 query signature for WeaponsAnd_001 (-1 when outside buildings/zones). */
typedef s32 (*BhHarvesterGroundQueryFn)(s16 pos_x, s16 pos_z, s16 *out_y);

/* Real 5-argument signature for WeaponsAnd_002 (building bounds snap & height query). */
typedef s16 (*BhHarvesterSnapBuildingPosFn)(
    s16 pos_x,
    s16 pos_z,
    s16 *out_height,
    s16 *out_snap_x,
    s16 *out_snap_z
);

/* Bridge between bh_sdk.h's guRotateRPY symbol and binary guLookAtReflect at 0x80022810. */
typedef void (*BhHarvesterRotateRpySdkFn)(void *m, f32 r, f32 p, f32 h);
typedef void (*BhHarvesterLookAtReflectFn)(
    void *m,
    void *lookat,
    f32 x_eye,
    f32 y_eye,
    f32 z_eye,
    f32 x_at,
    f32 y_at,
    f32 z_at,
    f32 x_up,
    f32 y_up,
    f32 z_up
);

typedef union BhHarvesterLookAtReflectBridge {
    BhHarvesterRotateRpySdkFn sdk_rotate_rpy_fn;
    BhHarvesterLookAtReflectFn lookat_reflect_fn;
} BhHarvesterLookAtReflectBridge;

/* 8-byte F3DEX / RDP display list command pair. */
typedef struct BhHarvesterGfxCmd {
    u32 w0;
    u32 w1;
} BhHarvesterGfxCmd;

/* 16-byte N64 vertex record emitted into gBhState_0040. */
typedef struct BhHarvesterVtx {
    s16 x;
    s16 y;
    s16 z;
    u16 flag;
    s16 s;
    s16 t;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} BhHarvesterVtx;

/* 9-byte era color palette entry in gGameData_0263 for AlienHarvesters_073 leg segments. */
typedef struct BhHarvesterLegColors {
    u8 foot_r;
    u8 foot_g;
    u8 foot_b;
    u8 upper_r;
    u8 upper_g;
    u8 upper_b;
    u8 tip_r;
    u8 tip_g;
    u8 tip_b;
} BhHarvesterLegColors;

/* 0x24-byte articulated leg slot inside BhHarvesterWalker. */
typedef struct BhHarvesterLeg {
    s16 step_start_x;
    s16 foot_y;
    s16 step_start_z;
    s16 step_end_x;
    s16 step_end_z;
    s16 foot_x;
    s16 foot_z;
    s16 knee_x;
    s16 knee_y;
    s16 knee_z;
    s16 hip_start_x;
    s16 hip_y;
    s16 hip_start_z;
    s16 hip_end_x;
    s16 hip_end_z;
    s16 hip_x;
    s16 hip_z;
    u8 leg_type;
    u8 state;
} BhHarvesterLeg;

/* 0x20-byte N64 LookAt reflection pair (two 16-byte Light_t blocks). */
typedef struct BhHarvesterLookAt {
    u8 light_y[0x10];
    u8 light_x[0x10];
} BhHarvesterLookAt;

/* 0x170-byte alien harvester walker instance in gArenaWork_0516. */
typedef struct BhHarvesterWalker {
    s32 prev_x;
    s32 prev_z;
    s32 next_x;
    s32 next_z;
    s32 pos_x;
    s32 pos_z;
    s16 yaw;
    s16 target_yaw;
    s16 yaw_vel;
    s16 step_timer;
    s16 step_flags;
    u8 state;
    u8 type_id;
    BhHarvesterLeg legs[BH_HARVESTER_LEG_MAX_COUNT];
    u8 actor_idx;
    u8 slot_145[3];
    BhHarvesterLookAt lookat;
    u8 anim_timer;
    u8 slot_169;
    s16 y_offset;
    s16 y_vel;
    u8 slot_16e[2];
} BhHarvesterWalker;

/* 0x16-byte alien harvester archetype descriptor in gArenaWork_0797. */
typedef struct BhHarvesterTypeInfo {
    s16 upper_leg_len;
    s16 lower_leg_len;
    s16 foot_radius;
    u16 leg_reach_radius;
    s16 leg_thickness;
    s16 body_height;
    u8 leg_count;
    u8 slot_0d;
    s16 base_leg_angle;
    s16 leg_angle_step;
    u8 step_half_period;
    u8 step_arc_height;
    u8 render_style;
    u8 slot_15;
} BhHarvesterTypeInfo;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct BhHarvesterActorSlot {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 slot_06[6];
    s16 root_part_idx;
    u8 slot_0e[0x42];
} BhHarvesterActorSlot;

/* 0x10-byte articulated part node entry in gArenaWork_0002. */
typedef struct BhHarvesterPartNode {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 slot_06[4];
    u16 rot_y;
    u8 slot_0c[4];
} BhHarvesterPartNode;

/* 0x18-byte building/platform height slot entry starting at gBhState_0034. */
typedef struct BhHarvesterZoneEntry {
    s16 top_y;
    u8 slot_02[0x16];
} BhHarvesterZoneEntry;

/* World position prefix of the player state pointed to by gBhState_0214. */
typedef struct BhHarvesterPlayerPos {
    f32 x;
    f32 y;
    f32 z;
} BhHarvesterPlayerPos;

/* 3-axis integer coordinate triple passed to leg geometry renderers. */
typedef struct BhHarvesterPoint3i {
    s32 x;
    s32 y;
    s32 z;
} BhHarvesterPoint3i;

#endif /* AI_ALIEN_HARVESTERS_HANDLERS_H */
