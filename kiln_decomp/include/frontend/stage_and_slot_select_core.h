#ifndef FRONTEND_STAGE_AND_SLOT_SELECT_CORE_H
#define FRONTEND_STAGE_AND_SLOT_SELECT_CORE_H

#include "common.h"

/* Animation pool limits, fixed-point scales, and N64 memory/display-list constants. */
#define BH_FE_ANIM_BUFFER_COUNT         10
#define BH_FE_ANIM_TRACK_COUNT          17
#define BH_FE_ANIM_HEADER_BYTES         0x48U
#define BH_FE_MAX_PART_KEYFRAMES        101
#define BH_FE_PART_ANGLE_SCALE          8
#define BH_FE_ANGLE_DEG_HALF            180.0
#define BH_FE_ANGLE_UNIT_HALF           4096.0
#define BH_FE_ANGLE_UNIT_HALF_F         4096.0f
#define BH_FE_FIXED_ONE                 0x10000
#define BH_FE_FIXED_ONE_F               65536.0f
#define BH_FE_HIDDEN_POS_FIXED          0x13880000
#define BH_FE_MTX_SIZE_BYTES            0x40
#define BH_FE_MTX_PACKED_PAIRS          8
#define BH_FE_LIGHT_INDEX_NONE          0xFFU
#define BH_FE_STAGE_LIGHT_SLOTS         3
#define BH_FE_KSEG0_BASE                0x80000000U
#define BH_FE_AXIS_LENGTH               300
#define BH_FE_AXIS_COLOR_MAX            0xFFU
#define BH_FE_AXIS_VTX_COUNT            6
#define BH_FE_AXIS_VTX_BUFFER_BYTES     0x60U

/* F3DEX/RDP display list words emitted by the 3D axis gizmo helper (Fe_Task_105). */
#define BH_FE_GFX_RDPPIPESYNC           0xE7000000U
#define BH_FE_GFX_CLEAR_GEOM_MODE       0xB6000000U
#define BH_FE_GFX_CLEAR_GEOM_ALL        0xFFFFFFFFU
#define BH_FE_GFX_SET_GEOM_MODE         0xB7000000U
#define BH_FE_GFX_GEOM_SHADE            0x00000004U
#define BH_FE_GFX_SETOTHERMODE_L        0xB900031DU
#define BH_FE_GFX_RENDERMODE_AXIS       0x00507858U
#define BH_FE_GFX_SETCOMBINE_SHADE_HI   0xFCFFFFFFU
#define BH_FE_GFX_SETCOMBINE_SHADE_LO   0xFFFE793CU
#define BH_FE_GFX_SP_VTX_6              0x0400289FU
#define BH_FE_GFX_SP_LINE3D             0xB5000000U
#define BH_FE_GFX_LINE_X_AXIS           0x0000020AU
#define BH_FE_GFX_LINE_Y_AXIS           0x0004060AU
#define BH_FE_GFX_LINE_Z_AXIS           0x00080A0AU

/* Cast-free union for converting guest 32-bit addresses to host pointers. */
typedef union BhFeStageAddrConv {
    uintptr_t addr;
    void *ptr;
} BhFeStageAddrConv;

/* Cast-free union for passing a 3-axis rotation array as signed or unsigned 16-bit elements. */
typedef union BhFeRotVec3s {
    s16 s[3];
    u16 u[3];
} BhFeRotVec3s;

/* 64-bit RSP/RDP display list command pair. */
typedef struct BhFeStageGfxCmd {
    u32 word0;                  /* 0x00: High command word */
    u32 word1;                  /* 0x04: Low command / data word */
} BhFeStageGfxCmd;

/* N64 F3DEX 16-byte vertex record. */
typedef struct BhFeStageVtx {
    s16 x;                      /* 0x00: X coordinate */
    s16 y;                      /* 0x02: Y coordinate */
    s16 z;                      /* 0x04: Z coordinate */
    u16 flag;                   /* 0x06: Vertex flag */
    s16 s;                      /* 0x08: Texture S coordinate */
    s16 t;                      /* 0x0A: Texture T coordinate */
    u8 r;                       /* 0x0C: Vertex red / normal X */
    u8 g;                       /* 0x0D: Vertex green / normal Y */
    u8 b;                       /* 0x0E: Vertex blue / normal Z */
    u8 a;                       /* 0x0F: Vertex alpha */
} BhFeStageVtx;

/* 3-byte RGB palette entry used by ambient lighting presets. */
typedef struct StageAndSlotBhFeRgbColor {
    u8 r;                       /* 0x00: Red channel */
    u8 g;                       /* 0x01: Green channel */
    u8 b;                       /* 0x02: Blue channel */
} StageAndSlotBhFeRgbColor;

/* 5-byte stage lighting preset indexing ambient palette and up to 3 directional lights. */
typedef struct BhFeLightPreset {
    u8 ambient_idx;                         /* 0x00: Ambient palette index (0xFF = unchanged) */
    u8 light_indices[BH_FE_STAGE_LIGHT_SLOTS]; /* 0x01..0x03: Directional light indices (0xFF = none) */
    u8 reserved_04;                         /* 0x04: Trailing table byte */
} BhFeLightPreset;

/* 0x1C-byte directional light slot in gFeData_0211. */
typedef struct BhFeLightSlot {
    u32 data_00[6];             /* 0x00..0x17: Light vector, color, and position parameters */
    s32 enabled;                /* 0x18: Active flag (1 = enabled by preset) */
} BhFeLightSlot;

/* Input descriptor passed to Fe_Task_096 (0x0E bytes). */
typedef struct BhFeLightSetupInput {
    s16 param_00;               /* 0x00: Target field 0x0C */
    s16 param_02;               /* 0x02: Target field 0x0E */
    s16 param_04;               /* 0x04: Target field 0x10 */
    s16 param_06;               /* 0x06: Target field 0x12 */
    s16 param_08;               /* 0x08: Target field 0x14 */
    s16 param_0A;               /* 0x0A: Target field 0x16 */
    u8 slot_idx;                /* 0x0C: Target slot index in gFeData_0205 */
    u8 reserved_0D;             /* 0x0D: Alignment byte */
} BhFeLightSetupInput;

/* 0x2C-byte slot in gFeData_0205 updated by Fe_Task_096. */
typedef struct BhFeLightTargetSlot {
    u32 data_00[3];             /* 0x00..0x0B: Leading slot fields */
    s16 param_0C;               /* 0x0C: Copied from input param_00 */
    s16 param_0E;               /* 0x0E: Copied from input param_02 */
    s16 param_10;               /* 0x10: Copied from input param_04 */
    s16 param_12;               /* 0x12: Copied from input param_06 */
    s16 param_14;               /* 0x14: Copied from input param_08 */
    s16 param_16;               /* 0x16: Copied from input param_0A */
    u32 data_18[5];             /* 0x18..0x2B: Trailing slot fields */
} BhFeLightTargetSlot;

/* Packed 14-byte (0x0E) animation keyframe record. */
typedef struct BhFeAnimKeyframe {
    s16 pos_x;                  /* 0x00: Target X position */
    s16 pos_y;                  /* 0x02: Target Y position */
    s16 pos_z;                  /* 0x04: Target Z position */
    s16 rot_x;                  /* 0x06: Target X rotation */
    s16 rot_y;                  /* 0x08: Target Y rotation */
    s16 rot_z;                  /* 0x0A: Target Z rotation */
    u16 duration;               /* 0x0C: Segment duration in ticks */
} BhFeAnimKeyframe;

/* Per-part keyframe range descriptor inside BhFeAnimBuffer (4 bytes). */
typedef struct BhFeAnimTrack {
    u16 start_keyframe;         /* 0x00: Starting index into keyframes array */
    u16 keyframe_count;         /* 0x02: Number of keyframes for this part */
} BhFeAnimTrack;

/* 0x58-byte animation buffer slot in gFeData_0238. */
typedef struct BhFeAnimBuffer {
    u32 reserved_00[2];                         /* 0x00..0x07: Leading header words */
    u32 total_keyframes;                        /* 0x08: Total keyframes in loaded clip */
    BhFeAnimTrack tracks[BH_FE_ANIM_TRACK_COUNT]; /* 0x0C..0x4F: Per-part keyframe ranges */
    u32 keyframes_addr;                         /* 0x50: Guest address of copied keyframe pool */
    u32 source_addr;                            /* 0x54: Guest address of source clip header */
} BhFeAnimBuffer;

/* 0x40-byte articulated model part animation state. */
typedef struct BhFeAnimPart {
    s16 rot_x;                  /* 0x00: Current X rotation */
    s16 rot_y;                  /* 0x02: Current Y rotation */
    s16 rot_z;                  /* 0x04: Current Z rotation */
    s16 reserved_06;            /* 0x06: Alignment slot */
    f32 pos_x;                  /* 0x08: Current X position */
    f32 pos_y;                  /* 0x0C: Current Y position */
    f32 pos_z;                  /* 0x10: Current Z position */
    s32 keyframe_count;         /* 0x14: Active keyframe count (0 = idle) */
    s32 keyframe_index;         /* 0x18: Current keyframe index */
    f32 elapsed_time;           /* 0x1C: Elapsed ticks in current keyframe */
    f32 duration;               /* 0x20: Total ticks for current keyframe */
    s16 target_pos_x;           /* 0x24: Target X position */
    s16 target_pos_y;           /* 0x26: Target Y position */
    s16 target_pos_z;           /* 0x28: Target Z position */
    s16 target_rot_x;           /* 0x2A: Target X rotation */
    s16 target_rot_y;           /* 0x2C: Target Y rotation */
    s16 target_rot_z;           /* 0x2E: Target Z rotation */
    u16 target_duration;        /* 0x30: Raw duration of active keyframe */
    u16 reserved_32[7];         /* 0x32..0x3F: Trailing padding to 0x40 stride */
} BhFeAnimPart;

/* 0x10-byte initial part offset entry passed to Fe_Task_104. */
typedef struct BhFePartInitOffset {
    s16 pos_x;                  /* 0x00: Initial X offset */
    s16 pos_y;                  /* 0x02: Initial Y offset */
    s16 pos_z;                  /* 0x04: Initial Z offset */
    s16 reserved_06[5];         /* 0x06..0x0F: Remaining descriptor words */
} BhFePartInitOffset;

/* 0x40-byte 16.16 fixed-point scratch 4x4 matrix at gFeData_0241. */
typedef struct BhFeFixedMatrix4x4 {
    s32 m[4][4];                /* 0x00..0x3F: 4x4 fixed-point matrix elements */
} BhFeFixedMatrix4x4;

#endif /* FRONTEND_STAGE_AND_SLOT_SELECT_CORE_H */
