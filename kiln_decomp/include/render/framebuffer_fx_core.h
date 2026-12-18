#ifndef RENDER_FRAMEBUFFER_FX_CORE_H
#define RENDER_FRAMEBUFFER_FX_CORE_H

#include "common.h"

/* Dialogue/UI threshold and animation clip pool capacities. */
#define BH_FX_ANIM_CLIP_COUNT           6
#define BH_FX_MAX_PARTS                 16
#define BH_FX_MAX_KEYFRAMES             256
#define BH_FX_ANIM_HEADER_SIZE          0x48U
#define BH_FX_ROM_OFFSET_MASK           0x00FFFFFFU

/* Dialogue panel scroll threshold constants used by Render_Routine_060. */
#define BH_FX_BOX_STEP_PX               4
#define BH_FX_BOX_OFFSET_PX             8
#define BH_FX_BOX_READY_THRESHOLD_PX    0x10

/* Fixed-point, rotation, and angle-conversion constants. */
#define BH_FX_FIXED16_IDENTITY          0x10000
#define BH_FX_FIXED16_SCALE             65536.0f
#define BH_FX_ROT_SCALE_FACTOR          8U
#define BH_FX_TRIG_SHIFT                15
#define BH_FX_SCALE_SHIFT               8
#define BH_FX_ANGLE_HALF_CIRCLE_DEG     180.0
#define BH_FX_ANGLE_HALF_CIRCLE_UNITS   4096.0
#define BH_FX_ANGLE_HALF_CIRCLE_UNITS_F 4096.0f

/* Union bridging 32-bit addresses and pointers without plain pointer casts. */
typedef union BhFxAddrConv {
    uintptr_t addr;
    void *ptr;
} BhFxAddrConv;

/* DMA helper signature matching the binary calling convention of BhGraphics_SubmitCommand. */
typedef void (*BhFxSubmitDmaFn)(void *ram_dst, u32 rom_src, u32 size);

/* Per-part track descriptor stored in the 0x48-byte animation clip header (4 bytes). */
typedef struct BhFxAnimTrack {
    u16 start_index;        /* 0x00: First keyframe index in BhFxAnimClip.keyframes */
    u16 frame_count;        /* 0x02: Number of keyframes in this part track */
} BhFxAnimTrack;

/* Single skeletal part keyframe entry (14 / 0x0E bytes). */
typedef struct BhFxAnimKeyframe {
    s16 pos_x;              /* 0x00: Target X translation */
    s16 pos_y;              /* 0x02: Target Y translation */
    s16 pos_z;              /* 0x04: Target Z translation */
    s16 rot_x;              /* 0x06: Target X rotation (13-bit angle units) */
    s16 rot_y;              /* 0x08: Target Y rotation (13-bit angle units) */
    s16 rot_z;              /* 0x0A: Target Z rotation (13-bit angle units) */
    u16 duration;           /* 0x0C: Keyframe duration in time units */
} BhFxAnimKeyframe;

/* Skeletal animation clip slot buffer in the 6-slot pool (0xE58 bytes). */
typedef struct BhFxAnimClip {
    u32 slot_00[2];                                     /* 0x0000: Prefix words before DMA header */
    s32 total_keyframes;                                /* 0x0008: Total keyframes to DMA after header */
    BhFxAnimTrack tracks[BH_FX_MAX_PARTS];              /* 0x000C: Per-part keyframe ranges */
    u32 header_tail_4c;                                 /* 0x004C: Trailing word of 0x48-byte DMA header */
    BhFxAnimKeyframe keyframes[BH_FX_MAX_KEYFRAMES];    /* 0x0050: Streamed keyframe array */
    s32 asset_id;                                       /* 0x0E50: Active ROM asset ID (0 when finished) */
    u32 tail_e54;                                       /* 0x0E54: Trailing alignment word */
} BhFxAnimClip;

/* Per-part runtime animation interpolation state (0x40 bytes). */
typedef struct BhFxAnimPart {
    s16 rot_x;              /* 0x00: Current X rotation */
    s16 rot_y;              /* 0x02: Current Y rotation */
    s16 rot_z;              /* 0x04: Current Z rotation */
    s16 slot_06;            /* 0x06: Halfword alignment slot */
    f32 pos_x;              /* 0x08: Current X translation */
    f32 pos_y;              /* 0x0C: Current Y translation */
    f32 pos_z;              /* 0x10: Current Z translation */
    s32 frame_count;        /* 0x14: Active keyframe count (0 when idle) */
    s32 frame_index;        /* 0x18: Current keyframe index within track */
    f32 elapsed_time;       /* 0x1C: Time elapsed in current keyframe */
    f32 keyframe_end_time;  /* 0x20: End time for current keyframe */
    BhFxAnimKeyframe target;/* 0x24: Active target keyframe (0x0E bytes) */
    s16 prev_rot_x;         /* 0x32: Cached previous X rotation for blending */
    s16 prev_rot_y;         /* 0x34: Cached previous Y rotation for blending */
    s16 prev_rot_z;         /* 0x36: Cached previous Z rotation for blending */
    s16 prev_pos_x;         /* 0x38: Cached previous X translation for blending */
    s16 prev_pos_y;         /* 0x3A: Cached previous Y translation for blending */
    s16 prev_pos_z;         /* 0x3C: Cached previous Z translation for blending */
    s16 slot_3e;            /* 0x3E: Trailing halfword alignment slot */
} BhFxAnimPart;

/* Input bone rest-offset table entry consumed by Render_Routine_066 (0x10 bytes). */
typedef struct BhFxBoneInitEntry {
    s16 pos_x;              /* 0x00: Initial X translation */
    s16 pos_y;              /* 0x02: Initial Y translation */
    s16 pos_z;              /* 0x04: Initial Z translation */
    s16 slot_06[5];         /* 0x06: Remaining entry fields in 16-byte record */
} BhFxBoneInitEntry;

/* Intermediate 4x4 s15.16 fixed-point matrix scratchpad (0x40 bytes). */
typedef struct BhFxFixedMtx {
    s32 m[4][4];            /* 0x00: Row-major 4x4 fixed-point elements */
} BhFxFixedMtx;

/* N64 RSP Mtx layout storing packed integer and fractional halves (0x40 bytes). */
typedef struct BhFxRspMtx {
    s32 int_part[4][2];     /* 0x00: Upper 16-bit integer parts per row */
    s32 frac_part[4][2];    /* 0x20: Lower 16-bit fractional parts per row */
} BhFxRspMtx;

#endif /* RENDER_FRAMEBUFFER_FX_CORE_H */
