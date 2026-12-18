#ifndef AI_ALIEN_HARVESTERS_DISPATCH_H
#define AI_ALIEN_HARVESTERS_DISPATCH_H

#include "common.h"

/* Maximum active articulated alien walkers and legs per walker. */
#define BH_WALKER_MAX_COUNT            8
#define BH_WALKER_MAX_LEGS             8

/* Walker slot allocation sentinel stored in gArenaWork_0514. */
#define BH_WALKER_SLOT_OCCUPIED        (-1)

/* Actor and species bitmasks/sentinels used during walker orphan and step checks. */
#define BH_WALKER_ACTOR_HAS_WALKER     0x80000U
#define BH_WALKER_ACTOR_SLOT_MASK      0x7U
#define BH_WALKER_ACTOR_DESTRUCT_MASK  0x600U
#define BH_WALKER_SUBZONE_NONE         0xFFU
#define BH_WALKER_ORPHAN_TICK_MASK     0xFU
#define BH_WALKER_TURN_STOP_THRESHOLD  0xC
#define BH_WALKER_SIZE_SFX_THRESHOLD   0x10
#define BH_WALKER_EXPLOSION_SFX_ID     6
#define BH_WALKER_RANDOM_JITTER_MOD    10

/* Detach/fall animation timer limits and drag constants. */
#define BH_WALKER_FALL_DRAG_SHIFT      3
#define BH_WALKER_FALL_GRAVITY_STEP    2
#define BH_WALKER_FALL_FAST_END_FRAMES 0x28U
#define BH_WALKER_FALL_SLOW_END_FRAMES 0x78U

/* Fixed-point 16-bit angle and trigonometric constants. */
#define BH_WALKER_QUARTER_TURN         0x4000
#define BH_WALKER_U16_MASK             0xFFFFU
#define BH_WALKER_FIXED16_SCALE        32768.0
#define BH_WALKER_HALF_CIRCLE_DEG      180.0
#define BH_WALKER_PI_APPROX            3.14
#define BH_WALKER_PI                   3.141592654
#define BH_WALKER_IK_COS_CLAMP         0.99f
#define BH_WALKER_ARC_HALF             0.5

/* Palette darkening offsets and row indices into gGameData_0263. */
#define BH_WALKER_PAL_ROW_UPPER_LEG    4
#define BH_WALKER_PAL_ROW_LOWER_LEG    9
#define BH_WALKER_UPPER_SHADE_SUB      0xB4
#define BH_WALKER_LOWER_SHADE_SUB      0x82

/* N64 F3DEX display-list command words and texture/vertex attributes. */
#define BH_WALKER_K0_PHYS_MASK         0x1FFFFFFFU
#define BH_WALKER_VTX_ALPHA_OPAQUE     0xFFU
#define BH_WALKER_VTX_UPPER_COUNT      14
#define BH_WALKER_VTX_LOWER_COUNT      19

#define BH_WALKER_GFX_PIPE_SYNC        0xE7000000U
#define BH_WALKER_GFX_TILE_SYNC        0xE6000000U
#define BH_WALKER_GFX_LOAD_BLOCK       0xF3000000U
#define BH_WALKER_GFX_SET_TILE         0xF5100000U
#define BH_WALKER_GFX_SET_TILE_MID     0xF5101000U
#define BH_WALKER_GFX_SET_TILE_LOW     0xF5100800U
#define BH_WALKER_GFX_SET_TILE_SIZE    0xF2000000U
#define BH_WALKER_GFX_SET_TIMG         0xFD100000U
#define BH_WALKER_GFX_SET_COMBINE_HI   0xFC1219FFU
#define BH_WALKER_GFX_SET_COMBINE_LO   0xFFFFFE38U
#define BH_WALKER_GFX_SET_GEOM_MODE    0xB7000000U
#define BH_WALKER_GFX_CLEAR_GEOM_MODE  0xB6000000U
#define BH_WALKER_GFX_GEOM_SHADE       0x00010000U
#define BH_WALKER_GFX_GEOM_CULL_BACK   0x00020000U
#define BH_WALKER_GFX_TEXTURE_ON       0xBB000001U
#define BH_WALKER_GFX_TEXTURE_SCALE    0x80008000U
#define BH_WALKER_GFX_VTX_UPPER_HDR    0x040038DFU
#define BH_WALKER_GFX_VTX_LOWER_HDR    0x04004D2FU
#define BH_WALKER_GFX_TRI1_OP          0xBF000000U

#define BH_WALKER_TILE_FMT_RGBA16_INIT 0x07080200U
#define BH_WALKER_TILE_FMT_RGBA16_ALT  0x07010040U
#define BH_WALKER_LOAD_32X32_PARAMS    0x073FF100U
#define BH_WALKER_LOAD_16X16_PARAMS    0x070FF200U
#define BH_WALKER_TILE_32X32_DESC      0x00080200U
#define BH_WALKER_TILE_16X16_ALT_DESC  0x00010040U
#define BH_WALKER_TILE_SIZE_32X32      0x0007C07CU
#define BH_WALKER_TILE_SIZE_16X16      0x0003C03CU

#define BH_WALKER_TC_S_UPPER_CAP       0x400
#define BH_WALKER_TC_S_LOWER_END       0x280
#define BH_WALKER_TC_S_LOWER_SEG       0x240
#define BH_WALKER_TC_S_JOINT           0x180
#define BH_WALKER_TC_T_UPPER_BAND      0x80
#define BH_WALKER_TC_T_LOWER_BAND      0x258
#define BH_WALKER_TC_T_LOWER_TIP       0x480
#define BH_WALKER_TC_T_CAP             0x400

/* Triangle index triples packed as 0x00AABBCC (vertex index * 2 per byte). */
#define BH_WALKER_TRI_UPPER_01         0x0006100AU
#define BH_WALKER_TRI_UPPER_02         0x00081006U
#define BH_WALKER_TRI_UPPER_03         0x0010120AU
#define BH_WALKER_TRI_UPPER_04         0x00081210U
#define BH_WALKER_TRI_UPPER_05         0x00000208U
#define BH_WALKER_TRI_UPPER_06         0x00000806U
#define BH_WALKER_TRI_UPPER_07         0x00000A04U
#define BH_WALKER_TRI_UPPER_08         0x0000060AU
#define BH_WALKER_TRI_UPPER_09         0x0016140CU
#define BH_WALKER_TRI_UPPER_10         0x00160C18U
#define BH_WALKER_TRI_UPPER_11         0x0016140EU
#define BH_WALKER_TRI_UPPER_12         0x0016141AU

#define BH_WALKER_TRI_LOWER_01         0x00000208U
#define BH_WALKER_TRI_LOWER_02         0x00000806U
#define BH_WALKER_TRI_LOWER_03         0x0000060AU
#define BH_WALKER_TRI_LOWER_04         0x00000A04U
#define BH_WALKER_TRI_LOWER_05         0x00240C10U
#define BH_WALKER_TRI_LOWER_06         0x0024100EU
#define BH_WALKER_TRI_LOWER_07         0x00240E0CU
#define BH_WALKER_TRI_LOWER_08         0x000C0E10U
#define BH_WALKER_TRI_LOWER_09         0x00161C18U
#define BH_WALKER_TRI_LOWER_10         0x00161812U
#define BH_WALKER_TRI_LOWER_11         0x0012181AU
#define BH_WALKER_TRI_LOWER_12         0x00121A14U
#define BH_WALKER_TRI_LOWER_13         0x001C1E18U
#define BH_WALKER_TRI_LOWER_14         0x001A181EU
#define BH_WALKER_TRI_LOWER_15         0x001C221EU
#define BH_WALKER_TRI_LOWER_16         0x001A1E20U

/* Walker locomotion and destruction state codes stored in BhWalker.state_flags. */
typedef enum BhWalkerState {
    BH_WALKER_STATE_IDLE         = 0,
    BH_WALKER_STATE_FALL_FAST    = 2,
    BH_WALKER_STATE_DETACH_LEGS  = 4,
    BH_WALKER_STATE_FALL_SLOW    = 8,
    BH_WALKER_STATE_DISINTEGRATE = 0x10,
    BH_WALKER_STATE_LOCK_YAW     = 0x80
} BhWalkerState;

/* Per-leg state codes stored in BhWalkerLeg.leg_state. */
typedef enum BhWalkerLegState {
    BH_LEG_STATE_ACTIVE   = 0,
    BH_LEG_STATE_DETACHED = 2
} BhWalkerLegState;

/* Footstep sound modes stored in BhWalkerSpec.footstep_sfx_mode. */
typedef enum BhWalkerFootstepSfxMode {
    BH_WALKER_SFX_NONE  = 0,
    BH_WALKER_SFX_LARGE = 1,
    BH_WALKER_SFX_ALL   = 2
} BhWalkerFootstepSfxMode;

/* Pointer-to-address conversion union for display list and vertex buffers. */
typedef union BhWalkerAddrConv {
    uintptr_t addr;
    void *ptr;
} BhWalkerAddrConv;

/* Single 64-bit F3DEX display-list command. */
typedef struct BhWalkerGfxCmd {
    u32 w0;
    u32 w1;
} BhWalkerGfxCmd;

/* Single 16-byte N64 vertex entry emitted into gBhState_0040. */
typedef struct BhWalkerVtx {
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
} BhWalkerVtx;

/* RGB color triplet used inside era palette entries. */
typedef struct BhWalkerRgb {
    u8 r;
    u8 g;
    u8 b;
} BhWalkerRgb;

/* 9-byte era palette row in gGameData_0263 containing base, mid, and tip colors. */
typedef struct BhWalkerEraPalette {
    BhWalkerRgb base;
    BhWalkerRgb mid;
    BhWalkerRgb tip;
} BhWalkerEraPalette;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct BhWalkerActor {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 slot_06[6];
    s16 sector_idx;
    s16 yaw;
    u8 slot_10[10];
    u8 species_id;
    u8 subzone_id;
    u32 slot_1C;
    u32 flags;
    u8 slot_24[0x2C];
} BhWalkerActor;

/* 0x10-byte terrain sector entry starting at gArenaWork_0002. */
typedef struct BhWalkerSector {
    s16 slot_00;
    s16 base_y;
    u8 slot_04[0xC];
} BhWalkerSector;

/* Offset view of BhWalkerSector starting at gArenaWork_0225 (+0x02). */
typedef struct BhWalkerSectorTail {
    s16 base_y;
    u8 slot_02[0xE];
} BhWalkerSectorTail;

/* 0x68-byte species definition entry in gArenaWork_0011. */
typedef struct BhWalkerSpeciesInfo {
    u16 explosion_type;
    u8 slot_02[0x66];
} BhWalkerSpeciesInfo;

/* 0x16-byte walker species specification entry in gArenaWork_0797. */
typedef struct BhWalkerSpec {
    s16 upper_leg_len;
    s16 lower_leg_len;
    s16 hip_radius;
    s16 foot_radius;
    s16 limb_scale;
    s16 slot_0A;
    u8 leg_count;
    u8 slot_0D;
    s16 leg_start_angle;
    s16 leg_angle_step;
    u8 half_cycle_frames;
    u8 step_lift_height;
    u8 footstep_sfx_mode;
    u8 slot_15;
} BhWalkerSpec;

/* Offset view of BhWalkerSpec starting at gArenaWork_0799 (+0x08). */
typedef struct BhWalkerSpecScaleView {
    s16 limb_scale;
    u8 slot_02[0x14];
} BhWalkerSpecScaleView;

/* Offset view of BhWalkerSpec starting at gArenaWork_0801 (+0x12). */
typedef struct BhWalkerSpecCycleView {
    u8 half_cycle_frames;
    u8 slot_01[0x15];
} BhWalkerSpecCycleView;

/* Offset view of BhWalkerSpec starting at gArenaWork_0802 (+0x13). */
typedef struct BhWalkerSpecLiftView {
    u8 step_lift_height;
    u8 slot_01[0x15];
} BhWalkerSpecLiftView;

/* 0x24-byte articulated leg state inside BhWalker. */
typedef struct BhWalkerLeg {
    s16 foot_prev_x;
    s16 foot_cur_y;
    s16 foot_prev_z;
    s16 foot_next_x;
    s16 foot_next_z;
    s16 foot_cur_x;
    s16 foot_cur_z;
    s16 knee_x;
    s16 knee_y;
    s16 knee_z;
    s16 hip_prev_x;
    s16 hip_y;
    s16 hip_prev_z;
    s16 hip_next_x;
    s16 hip_next_z;
    s16 hip_cur_x;
    s16 hip_cur_z;
    u8 slot_22;
    u8 leg_state;
} BhWalkerLeg;

/* 0x170-byte articulated walker instance in gArenaWork_0516. */
typedef struct BhWalker {
    s32 prev_x;
    s32 prev_z;
    s32 target_x;
    s32 target_z;
    s32 cur_x;
    s32 cur_z;
    s16 yaw;
    s16 target_yaw;
    s16 turn_rate;
    s16 step_phase;
    s16 walk_speed;
    u8 state_flags;
    u8 kind;
    BhWalkerLeg legs[BH_WALKER_MAX_LEGS];
    u8 actor_idx;
    u8 slot_145[0x23];
    u8 detach_timer;
    u8 slot_169;
    s16 body_y;
    s16 fall_vel;
    s16 slot_16E;
} BhWalker;

#endif /* AI_ALIEN_HARVESTERS_DISPATCH_H */
