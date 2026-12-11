#ifndef FRONTEND_TITLE_AND_MENUS_STATE_H
#define FRONTEND_TITLE_AND_MENUS_STATE_H

#include "common.h"

/* Lighting math, display-list, and animation pool constants for title/menu rendering. */
#define BH_FE_MENU_MAX_DIR_LIGHTS           7
#define BH_FE_MENU_TWO_PI_D                 6.283185307
#define BH_FE_MENU_DEG_FULL_D               360.0
#define BH_FE_MENU_LIGHT_DIR_SCALE          100.0f
#define BH_FE_MENU_FIXED_ONE_F              65536.0f
#define BH_FE_MENU_PART_ROT_SCALE           8
#define BH_FE_MENU_MTX_SIZE_BYTES           0x40
#define BH_FE_MENU_PHYS_ADDR_MASK           0x1FFFFFFFU
#define BH_FE_MENU_SEG_OFFSET_MASK          0x00FFFFFFU
#define BH_FE_MENU_FADE_ALPHA_MAX           0xFFU
#define BH_FE_MENU_MODEL_FLAG_MORPH_BANNER  0x10U

/* Fade transition direction modes stored in gFeData_0201 / passed to Fe_Task_091. */
typedef enum BhFeMenuFadeMode {
    BH_FE_MENU_FADE_IDLE = 0,
    BH_FE_MENU_FADE_IN   = 1,
    BH_FE_MENU_FADE_OUT  = 2
} BhFeMenuFadeMode;

/* RSP/RDP display-list command words emitted by lighting, fade, and model rendering. */
#define BH_FE_MENU_GFX_SP_MTX_MODEL_LOAD    0x01000040U
#define BH_FE_MENU_GFX_SP_MTX_MODEL_PUSH    0x01040040U
#define BH_FE_MENU_GFX_SP_MOVEMEM_LIGHT_CMD 0x03000010U
#define BH_FE_MENU_GFX_SP_LIGHT_SLOT_BASE   0x86U
#define BH_FE_MENU_GFX_SP_DL                0x06000000U
#define BH_FE_MENU_GFX_SETOTHERMODE_L_MODE  0xB900031DU
#define BH_FE_MENU_GFX_OML_FADE_BLEND       0x005041C8U
#define BH_FE_MENU_GFX_MOVEWORD_NUMLIGHT    0xBC000002U
#define BH_FE_MENU_GFX_NUMLIGHT_ADDR_BASE   0x80000020U
#define BH_FE_MENU_GFX_MOVEWORD_SEGMENT_7   0xBC001C06U
#define BH_FE_MENU_GFX_MOVEWORD_SEGMENT_CMD 0xBC000006U
#define BH_FE_MENU_GFX_POPMTX               0xBD000000U
#define BH_FE_MENU_GFX_RDPPIPESYNC          0xE7000000U
#define BH_FE_MENU_GFX_FILLRECT_FULLSCREEN  0xF65003C0U
#define BH_FE_MENU_GFX_SETPRIMCOLOR         0xFA000000U
#define BH_FE_MENU_GFX_SETCOMBINE_FADE_HI   0xFCFFFFFFU
#define BH_FE_MENU_GFX_SETCOMBINE_FADE_LO   0xFFFDF6FBU

/* Cast-free union for converting between pointers and 32-bit guest/display-list words. */
typedef union BhFeMenuAddrConv {
    void *ptr;
    uintptr_t addr;
    u32 u32_val;
} BhFeMenuAddrConv;

/* Cast-free union for passing a 3-axis 16-bit rotation vector as signed or unsigned. */
typedef union BhFeMenuRotVec3s {
    s16 s[3];
    u16 u[3];
} BhFeMenuRotVec3s;

/* 64-bit RSP/RDP display-list command pair. */
typedef struct BhFeMenuGfxCmd {
    u32 word0;                  /* 0x00: High command word */
    u32 word1;                  /* 0x04: Low command / payload word */
} BhFeMenuGfxCmd;

/* 3-byte RGB color tuple used for ambient and screen fade colors. */
typedef struct BhFeMenuRgb {
    u8 r;                       /* 0x00: Red channel */
    u8 g;                       /* 0x01: Green channel */
    u8 b;                       /* 0x02: Blue channel */
} BhFeMenuRgb;

/* N64 F3DEX 8-byte ambient light block. */
typedef struct BhFeAmbientLight {
    u8 col[3];                  /* 0x00: Primary ambient RGB */
    s8 slot_03;                 /* 0x03: Alignment slot */
    u8 colc[3];                 /* 0x04: Copy ambient RGB */
    s8 slot_07;                 /* 0x07: Alignment slot */
} BhFeAmbientLight;

/* N64 F3DEX 16-byte directional light block. */
typedef struct BhFeDirLight {
    u8 col[3];                  /* 0x00: Primary directional RGB */
    s8 slot_03;                 /* 0x03: Alignment slot */
    u8 colc[3];                 /* 0x04: Copy directional RGB */
    s8 slot_07;                 /* 0x07: Alignment slot */
    s8 dir[3];                  /* 0x08: Signed normalized light direction vector */
    s8 slot_0B;                 /* 0x0B: Alignment slot */
    u32 slot_0C;                /* 0x0C: Trailing alignment word */
} BhFeDirLight;

/* N64 F3DEX 0x78-byte lighting state buffer at gFeData_0227 (ambient + 7 directional lights). */
typedef struct BhFeLightsBuffer {
    BhFeAmbientLight ambient;                       /* 0x00: Ambient light entry */
    BhFeDirLight lights[BH_FE_MENU_MAX_DIR_LIGHTS]; /* 0x08: Directional light entries */
} BhFeLightsBuffer;

/* 0x0C-byte lighting interpolation keyframe record. */
typedef struct BhFeLightKeyframe {
    s16 rot_x;                  /* 0x00: Target pitch angle in degrees */
    s16 rot_y;                  /* 0x02: Target yaw angle in degrees */
    u8 r;                       /* 0x04: Target red channel */
    u8 g;                       /* 0x05: Target green channel */
    u8 b;                       /* 0x06: Target blue channel */
    u8 slot_07;                 /* 0x07: Alignment slot */
    s32 duration;               /* 0x08: Segment duration in ticks */
} BhFeLightKeyframe;

/* Lighting animation track header pointing to keyframe array. */
typedef struct BhFeLightTrack {
    u32 keyframes_addr;         /* 0x00: Guest address of keyframe sequence (0 = empty) */
    s32 keyframe_count;         /* 0x04: Total number of keyframes in sequence */
    u8 light_index;             /* 0x08: Target directional light index (0xFF = ambient) */
    u8 slot_09[3];              /* 0x09..0x0B: Trailing alignment bytes */
} BhFeLightTrack;

/* 0x1C-byte animated light slot stored in gFeData_0211 and gFeData_0236. */
typedef struct BhFeMenuLight {
    u32 keyframe_addr;          /* 0x00: Guest address of active target keyframe */
    s32 ticks_remaining;        /* 0x04: Ticks remaining in active keyframe */
    s32 keyframe_index;         /* 0x08: Current keyframe index */
    u32 track_addr;             /* 0x0C: Guest address of active keyframe track (0 = idle) */
    s16 rot_x;                  /* 0x10: Current pitch angle in degrees */
    s16 rot_y;                  /* 0x12: Current yaw angle in degrees */
    u8 r;                       /* 0x14: Current red channel */
    u8 g;                       /* 0x15: Current green channel */
    u8 b;                       /* 0x16: Current blue channel */
    u8 slot_17;                 /* 0x17: Alignment slot */
    s32 enabled;                /* 0x18: Active flag (nonzero = enabled in scene) */
} BhFeMenuLight;

/* 0x40-byte articulated model part animation state in gFeData_0230. */
typedef struct BhFeMenuAnimPart {
    s16 rot_x;                  /* 0x00: Current X rotation */
    s16 rot_y;                  /* 0x02: Current Y rotation */
    s16 rot_z;                  /* 0x04: Current Z rotation */
    s16 slot_06;                /* 0x06: Alignment slot */
    f32 pos_x;                  /* 0x08: Current X position */
    f32 pos_y;                  /* 0x0C: Current Y position */
    f32 pos_z;                  /* 0x10: Current Z position */
    u32 data_14[11];            /* 0x14..0x3F: Keyframe playback state */
} BhFeMenuAnimPart;

/* 0x2C-byte frontend 3D model instance descriptor in gFeData_0205. */
typedef struct BhFeMenuModel {
    u32 display_list_addr;      /* 0x00: Segment/guest address of model display list */
    u32 parts_init_addr;        /* 0x04: Guest address of initial part offsets */
    u32 anim_buf_addr;          /* 0x08: Guest address of active animation buffer */
    s16 pos_x;                  /* 0x0C: World X position */
    s16 pos_y;                  /* 0x0E: World Y position */
    s16 pos_z;                  /* 0x10: World Z position */
    s16 rot_x;                  /* 0x12: World X rotation */
    s16 rot_y;                  /* 0x14: World Y rotation */
    s16 rot_z;                  /* 0x16: World Z rotation */
    u8 anim_part_base_idx;      /* 0x18: Base index in gFeData_0230 part pool */
    u8 anim_part_count;         /* 0x19: Number of articulated parts */
    u16 slot_1A;                /* 0x1A: Alignment slot */
    s32 active;                 /* 0x1C: Nonzero when model is active */
    u32 flags;                  /* 0x20: Render behavior flags (bit 4 = morph banner) */
    u32 data_24[2];             /* 0x24..0x2B: Color and trailing descriptor fields */
} BhFeMenuModel;

#endif /* FRONTEND_TITLE_AND_MENUS_STATE_H */
