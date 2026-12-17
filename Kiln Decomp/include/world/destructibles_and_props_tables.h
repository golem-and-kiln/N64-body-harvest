#ifndef WORLD_DESTRUCTIBLES_AND_PROPS_TABLES_H
#define WORLD_DESTRUCTIBLES_AND_PROPS_TABLES_H

#include "common.h"

/* Entity shadow geometry, culling, and texture constants. */
#define BH_DPT_TRIG_SCALE                 32768.0
#define BH_DPT_PLAYER_SHADOW_SCALE        0.55
#define BH_DPT_PLAYER_MODE_TAG            (-2)
#define BH_DPT_ENTITY_FLAG_HIDDEN_SHADOW  0x0800U
#define BH_DPT_ENTITY_FLAG_ACTIVE_LISTED  0x8000U
#define BH_DPT_ACTOR_TYPE_SKIP_SHADOW     2
#define BH_DPT_VTYPE_FLAG_CLAMP_WATER     0x20000000U
#define BH_DPT_VTYPE_ON_FOOT              0
#define BH_DPT_VTYPE_SPECIAL_SHADOW       0x13
#define BH_DPT_ARENA_INDOOR_FLAG          1
#define BH_DPT_TERRAIN_SHIFT              8
#define BH_DPT_TERRAIN_CLEAR_OFFSET       5
#define BH_DPT_SHADOW_CULL_RADIUS         0xA0U
#define BH_DPT_SHADOW_CULL_YAW_BASE       0x4000
#define BH_DPT_SHADOW_TEX_STRIDE_SHIFT    10
#define BH_DPT_K0_PHYS_MASK               0x1FFFFFFFU
#define BH_DPT_SHADOW_FAN_VERT_COUNT      5
#define BH_DPT_SHADOW_TC_MAX              0x7DA
#define BH_DPT_SHADOW_TC_CENTER           0x3ED
#define BH_DPT_SHADOW_ALPHA_OPAQUE        0xFFU

/* RSP/RDP display list opcodes for ground shadow rendering. */
#define BH_DPT_GFX_VTX_5                  0x0400144FU
#define BH_DPT_GFX_TRI2_FAN_0_W0          0xB1020008U
#define BH_DPT_GFX_TRI2_FAN_0_W1          0x00060208U
#define BH_DPT_GFX_TRI2_FAN_1_W0          0xB1040608U
#define BH_DPT_GFX_TRI2_FAN_1_W1          0x00000408U
#define BH_DPT_GFX_RDPPIPESYNC            0xE7000000U
#define BH_DPT_GFX_RDPTILESYNC            0xE8000000U
#define BH_DPT_GFX_RDPLOADSYNC            0xE6000000U
#define BH_DPT_GFX_TEXTURE_ON_W0          0xBB000001U
#define BH_DPT_GFX_TEXTURE_ON_W1          0x80008000U
#define BH_DPT_GFX_SETOTHERMODE_L         0xB900031DU
#define BH_DPT_GFX_RM_SHADOW              0xC8112078U
#define BH_DPT_GFX_SETGEOMETRYMODE        0xB7000000U
#define BH_DPT_GFX_GEOM_SHADOW            0x00020001U
#define BH_DPT_GFX_SETCOMBINE_TEX_W0      0xFC1279FFU
#define BH_DPT_GFX_SETCOMBINE_TEX_W1      0xFFFF9238U
#define BH_DPT_GFX_SETCOMBINE_FLAT_W0     0xFCFFFFFFU
#define BH_DPT_GFX_SETCOMBINE_FLAT_W1     0xFFFDF638U
#define BH_DPT_GFX_SETTIMG_IA             0xFD700000U
#define BH_DPT_GFX_SETTILE_LOAD_W0        0xF5700000U
#define BH_DPT_GFX_SETTILE_LOAD_W1        0x07000000U
#define BH_DPT_GFX_LOADBLOCK              0xF3000000U
#define BH_DPT_GFX_LOADBLOCK_SHADOW       0x071FF200U
#define BH_DPT_GFX_SETTILE_DRAW_W0        0xF5680800U
#define BH_DPT_GFX_SETTILESIZE            0xF2000000U
#define BH_DPT_GFX_SETTILESIZE_32X32      0x0007C07CU

/* Player/partner weapon, animation, and look-blend constants. */
#define BH_DPT_DEFAULT_WEAPON_SLOT        4
#define BH_DPT_AIM_YAW_OFFSET             0xC000
#define BH_DPT_ANIM_COUNT                 0x6E
#define BH_DPT_ANIM_FLAG_ADVANCE          0x0001U
#define BH_DPT_ANIM_ON_FOOT_ACTION        0x2F
#define BH_DPT_ANIM_IDLE                  0x23
#define BH_DPT_ANIM_INIT_TAG              0x27
#define BH_DPT_ANIM_INIT_RESET            7
#define BH_DPT_SKELETAL_PART_COUNT        0x10
#define BH_DPT_DEFAULT_ROOT_Y             145.0f
#define BH_DPT_DEFAULT_ANIM_DT            1.0f
#define BH_DPT_DEFAULT_CTRL_FLAGS         1
#define BH_DPT_DEFAULT_DEATH_MODE         2
#define BH_DPT_DEFAULT_TIMER_471          0x40
#define BH_DPT_WORLD_COORD_DIV            4
#define BH_DPT_AIM_ORIGIN_Y_OFFSET        0x0E
#define BH_DPT_DEG_HALF_TURN              180.0
#define BH_DPT_AIM_MAX_PITCH_DEG          40.0
#define BH_DPT_AIM_CENTER_BLEND           0.5

/* Height-sampling callback and alloc clip function pointer types. */
typedef s16 (*BhDptHeightSampleFn)(s16 pos_x, s16 pos_z);
typedef s16 (*BhDptHeightFallbackFn)(s16 pos_x, f32 pos_z);
typedef u32 (*BhDptAllocAnimClipFn)(void);

/* Union for zero-cast conversions between guest 32-bit addresses, pointers, and function pointers. */
typedef union BhDptAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
    void (*void_fn)(void);
    BhDptAllocAnimClipFn alloc_clip_fn;
    BhDptHeightFallbackFn height_f32_fn;
    BhDptHeightSampleFn height_s16_fn;
} BhDptAddrConv;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhDptGfxCmd {
    u32 w0; /* 0x00: Upper display list command word */
    u32 w1; /* 0x04: Lower display list command word */
} BhDptGfxCmd;

/* 16-byte F3DEX vertex record emitted into gBhState_0040. */
typedef struct BhDptVtx {
    s16 x;    /* 0x00: World X coordinate */
    s16 y;    /* 0x02: World Y coordinate */
    s16 z;    /* 0x04: World Z coordinate */
    u16 flag; /* 0x06: Vertex flag */
    s16 s;    /* 0x08: S texture coordinate */
    s16 t;    /* 0x0A: T texture coordinate */
    u8 r;     /* 0x0C: Red channel */
    u8 g;     /* 0x0D: Green channel */
    u8 b;     /* 0x0E: Blue channel */
    u8 a;     /* 0x0F: Alpha channel */
} BhDptVtx;

/* Signed 16-bit 3D coordinate vector (0x06 bytes). */
typedef struct BhDptPos3s {
    s16 x; /* 0x00: X coordinate */
    s16 y; /* 0x02: Y coordinate */
    s16 z; /* 0x04: Z coordinate */
} BhDptPos3s;

/* Floating-point 3D coordinate vector (0x0C bytes). */
typedef struct BhDptVec3f {
    f32 x; /* 0x00: X coordinate */
    f32 y; /* 0x04: Y coordinate */
    f32 z; /* 0x08: Z coordinate */
} BhDptVec3f;

/* Shadow fan corner descriptor pairing signed axis signs and texture coordinates. */
typedef struct BhDptShadowCornerSpec {
    s8 sign_z_axis; /* 0x00: Sign applied to Z-axis offset */
    s8 sign_x_axis; /* 0x01: Sign applied to X-axis offset */
    s16 tc_s;       /* 0x02: S texture coordinate */
    s16 tc_t;       /* 0x04: T texture coordinate */
} BhDptShadowCornerSpec;

/* 0x5C-byte vehicle/player entity slot in gBhState_0011 and pointed to by gBhState_0019. */
typedef struct BhDptShadowEntity {
    s16 pos_x;        /* 0x00: World X position */
    s16 pos_y;        /* 0x02: World Y position */
    s16 pos_z;        /* 0x04: World Z position */
    u16 yaw;          /* 0x06: Heading angle (16-bit N64 binary angle) */
    u8 data_08[4];    /* 0x08..0x0B: Intermediate entity bytes */
    s16 mode_tag;     /* 0x0C: -2 indicates a vehicle slot in gArenaWork_0017 */
    u8 data_0E[0x0C]; /* 0x0E..0x19: Intermediate entity bytes */
    u8 type_id;       /* 0x1A: Actor or vehicle archetype index */
    u8 data_1B[5];    /* 0x1B..0x1F: Intermediate entity bytes */
    u16 flags;        /* 0x20: Active/visibility flags */
    u8 data_22[0x3A]; /* 0x22..0x5B: Remaining entity state */
} BhDptShadowEntity;

/* 0x68-byte actor/model archetype entry (arg1 of DestructiblesAnd_109). */
typedef struct BhDptModelInfo {
    u32 model_dl_addr;   /* 0x00: Primary display list address */
    u32 shadow_tex_addr; /* 0x04: Optional shadow texture address */
    u8 data_08[0x2C];    /* 0x08..0x33: Intermediate model fields */
    s16 shadow_size_x;   /* 0x34: Full shadow X span */
    s16 shadow_size_z;   /* 0x36: Full shadow Z span */
    u8 data_38[0x30];    /* 0x38..0x67: Trailing model fields */
} BhDptModelInfo;

/* 0x70-byte vehicle archetype entry in gArenaWork_0017. */
typedef struct BhDptVehicleType {
    u8 data_00[0x4C]; /* 0x00..0x4B: Leading archetype fields */
    u32 flags;        /* 0x4C: Archetype behavior flags (gArenaWork_0835) */
    u8 data_50[0x1C]; /* 0x50..0x6B: Intermediate archetype fields */
    u8 shadow_half_x; /* 0x6C: Half-scaled shadow X extent */
    u8 shadow_half_z; /* 0x6D: Half-scaled shadow Z extent */
    u8 data_6E[2];    /* 0x6E..0x6F: Trailing alignment bytes */
} BhDptVehicleType;

/* Leading camera anchor fields pointed to by gBhState_0214 (0x0C bytes). */
typedef struct BhDptCameraAnchor {
    f32 eye_x; /* 0x00: Camera world X coordinate */
    f32 eye_y; /* 0x04: Camera world Y coordinate */
    f32 eye_z; /* 0x08: Camera world Z coordinate */
} BhDptCameraAnchor;

/* Active animation clip buffer header/tail slice (0xE58 bytes). */
typedef struct BhDptAnimClip {
    u8 track_payload[0xE50]; /* 0x000..0xE4F: Track headers and keyframe buffer */
    s32 asset_id;            /* 0xE50: Active ROM asset ID (0 when completed) */
    u32 reserved_E54;        /* 0xE54: Trailing alignment word */
} BhDptAnimClip;

/* 0x34-byte animation descriptor entry in gGameData_0250. */
typedef struct BhDptAnimDef {
    s32 clip_id;     /* 0x00: Animation clip asset/offset ID */
    u32 flags;       /* 0x04: Playback and tick-advance flags */
    s32 init_ticks;  /* 0x08: Initial tick advance when flags & 1 is set */
    u8 data_0C[0x14];/* 0x0C..0x1F: Chain and blend metadata */
    char name[0x14]; /* 0x20..0x33: Null-terminated animation name string */
} BhDptAnimDef;

/* Skeletal animation controller instance for player (gArenaWork_0463) and partner (gArenaWork_0474). */
typedef struct BhDptSkeletalState {
    u8 root_rot[8];          /* 0x000..0x007: Root bone rotation words */
    f32 root_motion_x;       /* 0x008: Root part X translation */
    f32 root_motion_y;       /* 0x00C: Root part Y translation */
    f32 root_motion_z;       /* 0x010: Root part Z translation */
    u8 bone_states[0x3F0];   /* 0x014..0x403: Remaining skeletal bone states */
    u32 clip_a_addr;         /* 0x404: Primary animation clip 32-bit address */
    u32 clip_b_addr;         /* 0x408: Secondary blend clip 32-bit address */
    s32 anim_id;             /* 0x40C: Active animation ID */
    f32 anim_dt;             /* 0x410: Animation time step */
    u8 trailing_414[0x0C];   /* 0x414..0x41F: Trailing root-motion cache */
} BhDptSkeletalState;

/* Transition state block at gArenaWork_0458 (0x18 bytes). */
typedef struct BhDptTransitionState {
    s16 mode;         /* 0x00: Active transition mode */
    s16 sub_state;    /* 0x02: Sub-state counter */
    s16 pair_index;   /* 0x04: Active waypoint pair index */
    s16 target_x[2];  /* 0x06..0x09: Target X coordinates */
    s16 target_y[2];  /* 0x0A..0x0D: Target Y coordinates */
    s16 target_z[2];  /* 0x0E..0x11: Target Z coordinates */
    s16 target_yaw[2];/* 0x12..0x15: Target yaw angles */
    s16 target_anim;  /* 0x16: Target animation ID */
} BhDptTransitionState;

#endif /* WORLD_DESTRUCTIBLES_AND_PROPS_TABLES_H */
