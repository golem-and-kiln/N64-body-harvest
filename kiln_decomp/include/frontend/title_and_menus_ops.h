#ifndef FRONTEND_TITLE_AND_MENUS_OPS_H
#define FRONTEND_TITLE_AND_MENUS_OPS_H

#include "common.h"
#include "types/bh_structs.h"

/* Inventory menu window IDs, timing, input, and SFX constants (Fe_Task_074). */
#define BH_FE_INV_PAUSE_MODE            0x10
#define BH_FE_INV_WEAPON_UNLOCK_BITS    12
#define BH_FE_INV_WEAPON_SLOT_MULTI_A   11
#define BH_FE_INV_WEAPON_SLOT_MULTI_B   12
#define BH_FE_INV_WEAPON_SLOT_COUNT     14
#define BH_FE_INV_GADGET_SLOT_COUNT     8
#define BH_FE_INV_SCREEN_H_MAX          0xEF
#define BH_FE_INV_ANIM_START_TICK       0x41U
#define BH_FE_INV_ANIM_OFFSET_TICKS     0x3DU
#define BH_FE_INV_INPUT_READY_TICK      0x4DU
#define BH_FE_INV_TICK_CAP              0x3E8U
#define BH_FE_INV_INPUT_DELAY_FRAMES    0x10
#define BH_FE_INV_EXIT_DELAY_FRAMES     0x10
#define BH_FE_INV_EXIT_IDLE             (-1)
#define BH_FE_INV_BTN_ACCEPT_MASK       0x9000
#define BH_FE_INV_SFX_CONFIRM           0xC8
#define BH_FE_INV_WIN_SPAN_MAX          6U
#define BH_FE_INV_FOCUS_ACTIVE          1U
#define BH_FE_INV_FOCUS_FADE            2U

#define BH_FE_INV_WIN_FRAME_BASE        0x46
#define BH_FE_INV_WIN_PANEL             0x47
#define BH_FE_INV_WIN_LEFT_TAB          0x48
#define BH_FE_INV_WIN_RIGHT_TAB         0x49
#define BH_FE_INV_WIN_CONFIRM           0x4A
#define BH_FE_INV_WIN_LEFT_SUB          0x4B
#define BH_FE_INV_WIN_RIGHT_SUB         0x4C
#define BH_FE_INV_WIN_LEFT_DETAIL       0x4D
#define BH_FE_INV_WIN_RIGHT_DETAIL      0x4E
#define BH_FE_INV_ANIM_WIN_COUNT        5

/* Movie/cutscene pool limits, camera defaults, and math constants. */
#define BH_FE_SCENE_ACTOR_COUNT         0x22U
#define BH_FE_SCENE_LIGHT_COUNT         0x0FU
#define BH_FE_ANIM_BUFFER_COUNT         10
#define BH_FE_ANIM_FRAME_BYTES          0x0EU
#define BH_FE_FADE_SPEED_DEFAULT        7U
#define BH_FE_CAM_DEFAULT_ASPECT        1.3333334f
#define BH_FE_CAM_DEFAULT_FAR_PLANE     4000.0f
#define BH_FE_CAM_DEFAULT_MTX_SCALE     1.0f
#define BH_FE_CAM_FOV_ADJUST            10
#define BH_FE_CAM_MIN_SCALE             0.01f
#define BH_FE_TRIG_HALF_SCALE           32768.0
#define BH_FE_MTX_SIZE_BYTES            0x40
#define BH_FE_LOOKAT_OFFSET_HALF_BYTES  0x10U
#define BH_FE_PHYS_ADDR_MASK            0x1FFFFFFFU
#define BH_FE_INDEX_NONE                0xFFU
#define BH_FE_DL_OVERRIDE_FIXED         0x15U
#define BH_FE_SEG_PATCH_ALT_ID          6U

/* Scene actor bitflags stored in BhFeSceneActorSlot.flags. */
#define BH_FE_ACTOR_FLAG_PRIM_ALPHA     0x01U
#define BH_FE_ACTOR_FLAG_LIT_OVERRIDE   0x02U
#define BH_FE_ACTOR_FLAG_LOOKAT_REFLECT 0x04U
#define BH_FE_ACTOR_FLAG_NO_ZBUFFER     0x08U
#define BH_FE_ACTOR_FLAG_PARTICLE_FX    0x10U
#define BH_FE_ACTOR_FLAG_EXTRA_FX       0x20U

/* Movie sequence selector IDs passed to Fe_Task_076. */
typedef enum BhFeMovieSeqId {
    BH_FE_MOVIE_SEQ_0 = 0,
    BH_FE_MOVIE_SEQ_1 = 1,
    BH_FE_MOVIE_SEQ_2 = 2
} BhFeMovieSeqId;

/* Movie background modes stored in gFeData_0051. */
#define BH_FE_MOVIE_BG_TITLE_BANNER     2U
#define BH_FE_MOVIE_BG_EMBLEM_LOGO      3U

/* Movie screen fade modes stored in gFeData_0201. */
#define BH_FE_FADE_MODE_NONE            0U
#define BH_FE_FADE_MODE_IN              1U
#define BH_FE_FADE_MODE_OUT             2U

/* Movie event opcodes stored in BhFeMovieEvent.op (Fe_Task_077). */
typedef enum BhFeMovieEventOp {
    BH_FE_EV_LOAD_ANIM_CLIP       = 0,
    BH_FE_EV_START_CAM_TRACK      = 1,
    BH_FE_EV_SET_FADE_MODE        = 3,
    BH_FE_EV_SET_BG_MODE          = 4,
    BH_FE_EV_ENABLE_ACTOR         = 5,
    BH_FE_EV_DISABLE_ACTOR        = 6,
    BH_FE_EV_RESET_SCENE          = 7,
    BH_FE_EV_END_MOVIE            = 8,
    BH_FE_EV_SET_CAM_SNAPSHOT     = 9,
    BH_FE_EV_SET_AMBIENT_COLOR    = 10,
    BH_FE_EV_ENABLE_LIGHT         = 11,
    BH_FE_EV_DISABLE_LIGHT        = 12,
    BH_FE_EV_START_LIGHT_ANIM     = 13,
    BH_FE_EV_NEXT_SCENE           = 14,
    BH_FE_EV_SETUP_ACTOR_TRANSFORM = 16,
    BH_FE_EV_DISABLE_ALL_LIGHTS   = 17,
    BH_FE_EV_SET_FADE_COLOR_BOTH  = 18,
    BH_FE_EV_SET_FADE_ALPHA_STEP  = 19,
    BH_FE_EV_SET_ACTOR_DL_OVR     = 20,
    BH_FE_EV_SET_ACTOR_DL_OVR_21  = 21,
    BH_FE_EV_SET_NEAR_PLANE       = 22,
    BH_FE_EV_SET_ACTOR_VIS_OVR    = 23,
    BH_FE_EV_SET_ASPECT_RATIO     = 24,
    BH_FE_EV_DISPATCH_FX_SCRIPT   = 25,
    BH_FE_EV_SET_FADE_COLOR_TGT   = 26,
    BH_FE_EV_SET_FADE_RGB_STEP    = 27,
    BH_FE_EV_SET_CAM_MIN_SCALE    = 28,
    BH_FE_EV_SET_POST_FLAG        = 29,
    BH_FE_EV_SET_SEGMENT_PATCH    = 30,
    BH_FE_EV_ENABLE_EXTRA_FX      = 31,
    BH_FE_EV_DISABLE_EXTRA_FX     = 32,
    BH_FE_EV_SET_CAM_Y_OFFSET     = 33,
    BH_FE_EV_SET_OVERLAY_FX_MODE  = 34
} BhFeMovieEventOp;

/* RSP / RDP display list command words used in frontend movie and menu rendering. */
#define BH_FE_GFX_MOVEMEM_LOOKATX       0x03820010U
#define BH_FE_GFX_MOVEMEM_LOOKATY       0x03840010U
#define BH_FE_GFX_MTX_PROJ_LOAD         0x01010040U
#define BH_FE_GFX_MTX_MV_MUL            0x01020040U
#define BH_FE_GFX_MTX_MV_LOAD           0x01030040U
#define BH_FE_GFX_DL                    0x06000000U
#define BH_FE_GFX_CLEAR_GEOM            0xB6000000U
#define BH_FE_GFX_SET_GEOM              0xB7000000U
#define BH_FE_GFX_SETOTHERMODE_L_PIPE   0xB9000002U
#define BH_FE_GFX_SETOTHERMODE_L_MODE   0xB900031DU
#define BH_FE_GFX_SETOTHERMODE_H_6      0xBA000602U
#define BH_FE_GFX_SETOTHERMODE_H_E      0xBA000E02U
#define BH_FE_GFX_SETOTHERMODE_H_13     0xBA001301U
#define BH_FE_GFX_SETOTHERMODE_H_14     0xBA001402U
#define BH_FE_GFX_SP_TEXTURE            0xBB000000U
#define BH_FE_GFX_SP_PERSPNORM          0xBC00000EU
#define BH_FE_GFX_RDPPIPESYNC           0xE7000000U
#define BH_FE_GFX_SETPRIMCOLOR          0xFA000000U
#define BH_FE_GFX_SETCOMBINE_MODEL_HI   0xFC121624U
#define BH_FE_GFX_SETCOMBINE_SCENE_HI   0xFC121824U
#define BH_FE_GFX_SETCOMBINE_ALT_HI     0xFC323864U
#define BH_FE_GFX_SETCOMBINE_WHITE_HI   0xFCFFFFFFU
#define BH_FE_GFX_SETCOMBINE_MODEL_LO   0xFF2FFFFFU
#define BH_FE_GFX_SETCOMBINE_SCENE_LO   0xFF33FFFFU
#define BH_FE_GFX_SETCOMBINE_ALT_LO     0xFF73FFFFU
#define BH_FE_GFX_SETCOMBINE_LIT_LO     0xFFFE793CU
#define BH_FE_GFX_SETCOMBINE_BG_LO      0xFFFCF279U
#define BH_FE_GFX_RMODE_EMBLEM          0x00443048U
#define BH_FE_GFX_RMODE_ALPHA           0x005049D8U
#define BH_FE_GFX_RMODE_OPAQUE          0x00552078U
#define BH_FE_GFX_PIPELINE_1CYC         0x00000001U
#define BH_FE_GFX_H_MASK_TEX_PERSP      0x00080000U
#define BH_FE_GFX_TEX_SCALE_HALF        0x80008000U
#define BH_FE_GFX_GEOM_ALL              0xFFFFFFFFU
#define BH_FE_GFX_GEOM_SCENE_INIT       0x00022205U
#define BH_FE_GFX_GEOM_LIGHTING         0x00020000U
#define BH_FE_GFX_GEOM_ZBUFFER          0x00002000U
#define BH_FE_GFX_PRIM_RGB_WHITE        0xFFFFFF00U

/* Cast-free union for converting guest 32-bit addresses and pointers. */
typedef union BhFeTitleOpsValConv {
    void *ptr;
    uintptr_t addr;
    u32 u32_val;
} BhFeTitleOpsValConv;

/* Typed bridge for ABI-adapted libultra and shared game helpers. */
typedef union BhFeTitleOpsFnBridge {
    void (*raw_void_fn)(void);
    s32 (*bitmask_test_fn)(s32 group_idx, s32 bit_idx);
    void (*sdk_rotate_fn)(void *m, f32 a, f32 x, f32 y, f32 z);
    void (*persp_fn)(void *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 near_z, f32 far_z, f32 scale);
    void (*sdk_persp_fn)(void *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 near_z, f32 far_z, f32 scale);
    void (*lookat_fn)(void *m, f32 x_eye, f32 y_eye, f32 z_eye, f32 x_at, f32 y_at, f32 z_at, f32 x_up, f32 y_up, f32 z_up);
    void (*sdk_rotate_rpy_fn)(void *m, f32 r, f32 p, f32 h);
    void (*lookat_reflect_fn)(void *m, void *l, f32 x_eye, f32 y_eye, f32 z_eye, f32 x_at, f32 y_at, f32 z_at, f32 x_up, f32 y_up, f32 z_up);
} BhFeTitleOpsFnBridge;

/* 64-bit RSP/RDP display list command pair. */
typedef struct TitleAndMenusBhFeOpsGfxCmd {
    u32 word0;                  /* 0x00: High command word */
    u32 word1;                  /* 0x04: Low command / data word */
} TitleAndMenusBhFeOpsGfxCmd;

/* LookAt buffer pair (32 bytes) populated by guLookAtReflect. */
typedef struct BhFeOpsLookAtPair {
    u32 words[8];               /* 0x00..0x1F: Two 16-byte Light structs for LookAtY and LookAtX */
} BhFeOpsLookAtPair;

/* Per-era weapon/item preview entry (8 bytes). */
typedef struct BhFeOpsEraItemEntry {
    s32 item_ref;               /* 0x00: Non-zero display list address when item exists for era */
    f32 scale_04;               /* 0x04: Preview scale factor */
} BhFeOpsEraItemEntry;

/* Row of 13 era item entries (0x68 bytes per era). */
typedef struct BhFeOpsEraItemRow {
    BhFeOpsEraItemEntry entries[13];
} BhFeOpsEraItemRow;

/* Frontend UI window slot / template descriptor (0x2A bytes). */
typedef struct BhFeOpsWindow {
    s16 start_x;                /* 0x00: Initial X coordinate */
    s16 end_x;                  /* 0x02: Target X coordinate */
    s16 start_y;                /* 0x04: Initial Y coordinate */
    s16 end_y;                  /* 0x06: Target Y coordinate */
    s16 label_id;               /* 0x08: Window label / content mode ID */
    s16 start_w;                /* 0x0A: Initial width */
    s16 end_w;                  /* 0x0C: Target width */
    s16 start_h;                /* 0x0E: Initial height */
    s16 end_h;                  /* 0x10: Target height */
    u16 anim_progress;          /* 0x12: Interpolation progress (0..0xFFFF) */
    s16 anim_speed;             /* 0x14: Interpolation speed per tick */
    u8 state;                   /* 0x16: Allocation/lifecycle state (0 = free) */
    u8 slot_17;                 /* 0x17: Alignment slot before text_offset_x_alt2 */
    s16 text_offset_x_alt2;     /* 0x18: Text X offset for language mode 2 */
    s16 text_offset_x_alt1;     /* 0x1A: Text X offset for language mode 1 */
    u8 focus_state;             /* 0x1C: Selection/focus state (0..3) */
    u8 slot_1D;                 /* 0x1D: Alignment slot before text_offset_x */
    s16 text_offset_x;          /* 0x1E: Active text X offset */
    s16 text_offset_y;          /* 0x20: Text Y offset */
    u8 nav_left;                /* 0x22: Neighbor window ID on left input */
    u8 nav_right;               /* 0x23: Neighbor window ID on right input */
    u8 nav_up;                  /* 0x24: Neighbor window ID on up input */
    u8 nav_down;                /* 0x25: Neighbor window ID on down input */
    u8 window_id;               /* 0x26: Template/window identifier */
    u8 slot_27;                 /* 0x27: Alignment slot before highlight_timer */
    s16 highlight_timer;        /* 0x28: Highlight pulse countdown */
} BhFeOpsWindow;

/* 3-byte RGB color entry used for ambient lighting and screen fades. */
typedef struct BhFeOpsRgbColor {
    u8 r;                       /* 0x00: Red channel */
    u8 g;                       /* 0x01: Green channel */
    u8 b;                       /* 0x02: Blue channel */
} BhFeOpsRgbColor;

/* 0x1C-byte directional light slot in gFeData_0211. */
typedef struct BhFeOpsLightSlot {
    u32 data_00[6];             /* 0x00..0x17: Light animation state, orientation, and RGB */
    s32 enabled;                /* 0x18: Active flag (1 = enabled) */
} BhFeOpsLightSlot;

/* 0x18-byte ambient light animation controller at gFeData_0236. */
typedef struct BhFeOpsAmbientCtrl {
    u32 kf_addr;                /* 0x00: Current keyframe pointer */
    s32 kf_timer;               /* 0x04: Ticks remaining in current keyframe */
    s32 kf_index;               /* 0x08: Current keyframe index */
    u32 track_addr;             /* 0x0C: Keyframe track descriptor pointer */
    s16 param_10;               /* 0x10: Auxiliary angle/parameter 0 */
    s16 param_12;               /* 0x12: Auxiliary angle/parameter 1 */
    BhFeOpsRgbColor color;      /* 0x14..0x16: Interpolated ambient RGB */
    u8 slot_17;                 /* 0x17: Trailing alignment byte */
} BhFeOpsAmbientCtrl;

/* 0x0C-byte light animation descriptor referenced by gFeData_0213. */
typedef struct BhFeOpsLightAnimDesc {
    u32 keyframes_addr;         /* 0x00: Keyframe table pointer */
    s32 keyframe_count;         /* 0x04: Number of keyframes */
    u8 light_idx;               /* 0x08: Target light slot index (0xFF = ambient) */
    u8 slot_09[3];              /* 0x09..0x0B: Alignment bytes */
} BhFeOpsLightAnimDesc;

/* 0x40-byte articulated model part animation state in gFeData_0230. */
typedef struct BhFeOpsAnimPart {
    u32 data_00[16];            /* 0x00..0x3F: Per-part transform and keyframe interpolation state */
} BhFeOpsAnimPart;

/* 0x2C-byte frontend movie scene actor slot in gFeData_0205. */
typedef struct BhFeSceneActorSlot {
    u32 dl_addr;                /* 0x00: Display list address */
    u32 init_offsets_addr;      /* 0x04: Initial part offset array address */
    u32 anim_buf_addr;          /* 0x08: Allocated BhFeAnimBuffer address */
    s16 pos_x;                  /* 0x0C: Actor world X position */
    s16 pos_y;                  /* 0x0E: Actor world Y position */
    s16 pos_z;                  /* 0x10: Actor world Z position */
    s16 rot_x;                  /* 0x12: Actor X rotation */
    s16 rot_y;                  /* 0x14: Actor Y rotation */
    s16 rot_z;                  /* 0x16: Actor Z rotation */
    u8 part_base_idx;           /* 0x18: First index in BhFeOpsAnimPart pool */
    u8 part_count;              /* 0x19: Number of articulated parts */
    u16 slot_1A;                /* 0x1A: Alignment slot before enabled */
    s32 enabled;                /* 0x1C: Non-zero when actor is active/visible */
    u32 flags;                  /* 0x20: Render and effect flags (BH_FE_ACTOR_FLAG_*) */
    u32 prim_alpha;             /* 0x24: Primitive alpha byte when PRIM_ALPHA flag is set */
    u8 dl_override_idx;         /* 0x28: Index into gFeData_0214 override table (0xFF = none) */
    u8 render_mode;             /* 0x29: Matrix/shading mode copied to gFeData_0058 */
    u8 vis_override_idx;        /* 0x2A: Index into gFeData_0215 visibility table (0xFF = none) */
    u8 slot_2B;                 /* 0x2B: Trailing alignment byte */
} BhFeSceneActorSlot;

/* 0x18-byte camera track keyframe pointed to by BhFeCamTrackHeader. */
typedef struct BhFeCamKeyframe {
    f32 aspect;                 /* 0x00: Target aspect ratio */
    s16 at_x;                   /* 0x04: Target look-at X */
    s16 at_y;                   /* 0x06: Target look-at Y */
    s16 at_z;                   /* 0x08: Target look-at Z */
    s16 pitch;                  /* 0x0A: Target camera pitch angle */
    s16 yaw;                    /* 0x0C: Target camera yaw angle */
    s16 roll;                   /* 0x0E: Target camera roll angle */
    s16 dist;                   /* 0x10: Target orbit distance */
    s16 slot_12;                /* 0x12: Alignment slot before duration */
    s32 duration;               /* 0x14: Keyframe duration in ticks */
} BhFeCamKeyframe;

/* 8-byte camera animation track header referenced by gFeData_0209. */
typedef struct BhFeCamTrackHeader {
    u32 keyframes_addr;         /* 0x00: Address of BhFeCamKeyframe array */
    s32 keyframe_count;         /* 0x04: Number of keyframes in track */
} BhFeCamTrackHeader;

/* 0x20-byte fixed camera snapshot entry in gFeData_0210. */
typedef struct BhFeCamSnapshot {
    Vec3f eye;                  /* 0x00: Camera eye position */
    Vec3f at;                   /* 0x0C: Camera look-at target */
    s16 roll;                   /* 0x18: Camera roll angle */
    s16 fov_y;                  /* 0x1A: Base FOV angle (adjusted by -10 on load) */
    s16 dist;                   /* 0x1C: Orbit distance */
    s16 slot_1E;                /* 0x1E: Trailing alignment slot */
} BhFeCamSnapshot;

/* 0x40-byte active movie camera/view controller pointed to by gFeData_0204. */
typedef struct BhFeOpsCameraView {
    u32 kf_addr;                /* 0x00: Active BhFeCamKeyframe address */
    s32 kf_timer;               /* 0x04: Ticks remaining in current keyframe */
    s32 kf_index;               /* 0x08: Current keyframe index */
    u32 track_addr;             /* 0x0C: Active BhFeCamTrackHeader address */
    Vec3f eye;                  /* 0x10: Camera eye position */
    Vec3f at;                   /* 0x1C: Camera look-at target */
    Vec3f up;                   /* 0x28: Camera up vector */
    s16 roll;                   /* 0x34: Camera roll angle */
    s16 pitch;                  /* 0x36: Camera pitch angle */
    s16 yaw;                    /* 0x38: Camera yaw angle */
    s16 fov_y;                  /* 0x3A: Vertical FOV in degrees */
    s16 dist;                   /* 0x3C: Orbit distance */
    s16 slot_3E;                /* 0x3E: Trailing alignment slot */
} BhFeOpsCameraView;

/* 8-byte movie event table entry in gFeData_0219. */
typedef struct BhFeMovieEvent {
    u32 frame;                  /* 0x00: Trigger frame counter matched against gFeData_0050 */
    u8 op;                      /* 0x04: Event opcode (BhFeMovieEventOp) */
    u8 param;                   /* 0x05: Opcode argument byte */
    u16 slot_06;                /* 0x06: Trailing alignment slot */
} BhFeMovieEvent;

/* 8-byte movie clip assignment entry in gFeData_0206. */
typedef struct BhFeMovieClipEntry {
    u32 anim_data_addr;         /* 0x00: Address of animation clip header (first u32 = keyframe count) */
    u8 slot_idx;                /* 0x04: Target actor slot index in gFeData_0205 */
    u8 render_mode;             /* 0x05: Render/shading mode stored into actor->render_mode */
    u16 slot_06;                /* 0x06: Trailing alignment slot */
} BhFeMovieClipEntry;

/* 8-byte actor override entry in gFeData_0214 / gFeData_0215. */
typedef struct BhFeSlotOverrideEntry {
    u32 addr;                   /* 0x00: Display list or visibility table address */
    u8 slot_idx;                /* 0x04: Target actor slot index in gFeData_0205 */
    u8 slot_05[3];              /* 0x05..0x07: Trailing alignment bytes */
} BhFeSlotOverrideEntry;

/* 8-byte RSP segment patch entry in gFeData_0217. */
typedef struct BhFeSegmentPatchEntry {
    s32 offset_word;            /* 0x00: Segment offset word */
    u8 seg_idx;                 /* 0x04: Segment slot selector */
    u8 slot_05[3];              /* 0x05..0x07: Trailing alignment bytes */
} BhFeSegmentPatchEntry;

#endif /* FRONTEND_TITLE_AND_MENUS_OPS_H */
