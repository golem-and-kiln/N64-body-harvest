#ifndef RENDER_FRAMEBUFFER_FX_HELPERS_H
#define RENDER_FRAMEBUFFER_FX_HELPERS_H

#include "common.h"

/* Keyframe animation bank and channel constants (17 tracks, 256 keyframes max). */
#define BH_ANIM_TRACK_COUNT          17
#define BH_ANIM_MAX_KEYFRAMES        256
#define BH_ANIM_BANK_HDR_BYTES       0x48U
#define BH_ANIM_ROM_OFFSET_MASK      0x00FFFFFFU
#define BH_ANIM_DURATION_INVALID     0xFFFFU

/* Framebuffer tile extraction and word-copy constants (320x240 RGBA16, 10x7 grid of 32x32 tiles). */
#define BH_FB_WIDTH                  320
#define BH_FB_TILE_COLS              10
#define BH_FB_TILE_ROWS              7
#define BH_FB_TILE_WIDTH             32
#define BH_FB_TILE_HEIGHT            32
#define BH_FB_WORD_COUNT             0x9600U

/* Screen-transition swirl/wobble effect constants (matching engine_state.h scale). */
#define BH_RENDER_FX_SWIRL_DIVISOR   1296
#define BH_RENDER_FX_SWIRL_CAP       0x8000
#define BH_RENDER_FX_SWIRL_MAX       0x7FFF
#define BH_RENDER_FX_SCALE_MAX       32767.0
#define BH_RENDER_FX_TRIG_UNIT       32768.0
#define BH_RENDER_FX_WOBBLE_DIVISOR  10
#define BH_RENDER_FX_SPIN_SHIFT      5
#define BH_RENDER_FX_WOBBLE_MUL      16

/* Per-channel track descriptor inside an animation bank header (4 bytes). */
typedef struct BhAnimTrackHeader {
    u16 start_keyframe;             /* 0x00: Base keyframe index in the bank */
    u16 frame_count;                /* 0x02: Number of keyframes in this track */
} BhAnimTrackHeader;

/* Packed bone keyframe entry (14 bytes / 0x0E bytes). */
typedef struct BhAnimKeyframe {
    s16 pos_x;                      /* 0x00: Keyframe X translation */
    s16 pos_y;                      /* 0x02: Keyframe Y translation */
    s16 pos_z;                      /* 0x04: Keyframe Z translation */
    s16 rot_x;                      /* 0x06: Keyframe X rotation */
    s16 rot_y;                      /* 0x08: Keyframe Y rotation */
    s16 rot_z;                      /* 0x0A: Keyframe Z rotation */
    u16 duration;                   /* 0x0C: Duration ticks to next keyframe */
} BhAnimKeyframe;

/* Runtime animation interpolation state per bone channel (64 bytes / 0x40 bytes). */
typedef struct BhAnimChannel {
    s16 rot_x;                      /* 0x00: Current interpolated X rotation */
    s16 rot_y;                      /* 0x02: Current interpolated Y rotation */
    s16 rot_z;                      /* 0x04: Current interpolated Z rotation */
    s16 slot_06;                    /* 0x06: Alignment halfword before f32 position */
    f32 pos_x;                      /* 0x08: Current interpolated X translation */
    f32 pos_y;                      /* 0x0C: Current interpolated Y translation */
    f32 pos_z;                      /* 0x10: Current interpolated Z translation */
    s32 frame_count;                /* 0x14: Total keyframes remaining/configured */
    s32 frame_index;                /* 0x18: Current keyframe index within track */
    f32 elapsed_time;               /* 0x1C: Elapsed ticks in current keyframe */
    f32 duration;                   /* 0x20: Target duration ticks for current keyframe */
    BhAnimKeyframe target;          /* 0x24: Blended target keyframe for current step */
    s16 prev_rot_x;                 /* 0x32: Rotation X latched at keyframe start */
    s16 prev_rot_y;                 /* 0x34: Rotation Y latched at keyframe start */
    s16 prev_rot_z;                 /* 0x36: Rotation Z latched at keyframe start */
    s16 prev_pos_x;                 /* 0x38: Position X latched at keyframe start */
    s16 prev_pos_y;                 /* 0x3A: Position Y latched at keyframe start */
    s16 prev_pos_z;                 /* 0x3C: Position Z latched at keyframe start */
    s16 slot_3E;                    /* 0x3E: Trailing alignment halfword for 0x40 stride */
} BhAnimChannel;

/* Resident dual-buffer animation bank loaded via ROM DMA (0xE54 bytes). */
typedef struct BhAnimBank {
    u32 slot_00;                                        /* 0x00: Unreferenced header word 0 */
    u32 slot_04;                                        /* 0x04: Unreferenced header word 1 */
    u32 keyframe_count;                                 /* 0x08: Total keyframes in bank */
    BhAnimTrackHeader tracks[BH_ANIM_TRACK_COUNT];      /* 0x0C: Per-channel track descriptors */
    BhAnimKeyframe keyframes[BH_ANIM_MAX_KEYFRAMES];    /* 0x50: Keyframe table (0xE00 bytes) */
    s32 rom_offset;                                     /* 0xE50: Active ROM offset (0 when idle) */
} BhAnimBank;

/* Union for converting between 32-bit guest addresses and opaque pointers without casts. */
typedef union BhRenderHandle {
    u32 u32_val;
    s32 s32_val;
    uintptr_t addr;
    void *ptr;
} BhRenderHandle;

/* Typed bridge for calling BhGraphics_SubmitCommand with its real DMA arguments. */
typedef union BhRenderFnBridge {
    void (*void_fn)(void);
    void (*submit_dma_fn)(void *ram_dst, u32 rom_src, u32 size);
} BhRenderFnBridge;

#endif /* RENDER_FRAMEBUFFER_FX_HELPERS_H */
