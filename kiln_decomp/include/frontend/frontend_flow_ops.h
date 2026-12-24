#ifndef FRONTEND_FRONTEND_FLOW_OPS_H
#define FRONTEND_FRONTEND_FLOW_OPS_H

#include "common.h"

/* Frontend pool dimensions, era counts, and fixed-point scaling constants. */
#define BH_FE_WINDOW_COUNT              42
#define BH_FE_WINDOW_LAST_IDX           (BH_FE_WINDOW_COUNT - 1)
#define BH_FE_WEAPON_UNLOCK_BITS        12
#define BH_FE_WEAPON_SLOT_COUNT         13
#define BH_FE_ARTIFACT_COUNT            12
#define BH_FE_GRID_COLS                 3
#define BH_FE_GRID_STEP_X               0x5A
#define BH_FE_GRID_STEP_Y               (-0x50)
#define BH_FE_GRID_BASE_Y               0x50
#define BH_FE_SELECT_FLASH_CAP          0xAA
#define BH_FE_SELECT_ALPHA_INIT         0x64U
#define BH_FE_SELECT_ALPHA_STEP         10U
#define BH_FE_SELECT_PULSE_STEP         0x0320
#define BH_FE_SELECT_PULSE_BASE_ANGLE   0x4000
#define BH_FE_SELECT_PULSE_AMP          35.0
#define BH_FE_TRIG_HALF_SCALE           32768.0
#define BH_FE_ANIM_HALF_PROGRESS        0x2001
#define BH_FE_ANIM_FULL_PROGRESS        0xFFFFU
#define BH_FE_ANIM_COMPLETE_LIMIT       0x10000
#define BH_FE_WINDOW_ID_ALWAYS_TEXT     0x32U
#define BH_FE_HIGHLIGHT_NONE            (-1)
#define BH_FE_HIGHLIGHT_DECAY           5
#define BH_FE_TEXT_SCALE_DEFAULT        0x400
#define BH_FE_TEXT_SCALE_FIXED_MUL      256.0f
#define BH_FE_ERA_PLAYABLE_COUNT        4
#define BH_FE_ERA_TABLE_ENTRIES         6
#define BH_FE_MAX_DISPLAY_HOURS         100U
#define BH_FE_MAX_PERCENT               100
#define BH_FE_TITLE_READY_TIMER         0x15
#define BH_FE_SCREEN_W                  320
#define BH_FE_SCREEN_H                  240
#define BH_FE_BG_TILE_STEP              0x20
#define BH_FE_BG_ROW_STRIDE_WORDS       10
#define BH_FE_BG_TILE_BYTES             0x0800U
#define BH_FE_MTX_SIZE_BYTES            0x40
#define BH_FE_LOOKAT_STRIDE_BYTES       0x20U
#define BH_FE_PHYS_ADDR_MASK            0x1FFFFFFFU
#define BH_FE_KSEG0_HIGH_BIT            0x80000000U

/* Weapon slot indices with dedicated 3D preview tasks or shared names. */
#define BH_FE_WEAPON_SLOT_NONE          0
#define BH_FE_WEAPON_SLOT_MULTI_A       11
#define BH_FE_WEAPON_SLOT_MULTI_B       12

/* Language selector indices stored in gBhConst_0029. */
typedef enum BhFeLangId {
    BH_FE_LANG_ENGLISH = 0,
    BH_FE_LANG_FRENCH  = 1,
    BH_FE_LANG_GERMAN  = 2
} BhFeLangId;

/* Window focus / highlight states stored in BhFeWindow.focus_state. */
typedef enum BhFeFocusState {
    BH_FE_FOCUS_NORMAL = 0,
    BH_FE_FOCUS_ACTIVE = 1,
    BH_FE_FOCUS_FADE   = 2,
    BH_FE_FOCUS_LOCKED = 3
} BhFeFocusState;

/* Window lifecycle states stored in BhFeWindow.state. */
#define BH_FE_WIN_STATE_FREE            0U
#define BH_FE_WIN_STATE_CLOSE_ON_FULL   4U

/* Window label / content mode IDs stored in BhFeWindow.label_id. */
typedef enum BhFeWindowLabelId {
    BH_FE_LABEL_MENU_ITEM_0         = 0x00,
    BH_FE_LABEL_MENU_ITEM_1         = 0x01,
    BH_FE_LABEL_MENU_ITEM_2         = 0x02,
    BH_FE_LABEL_MENU_ITEM_3         = 0x03,
    BH_FE_LABEL_MENU_ITEM_4         = 0x04,
    BH_FE_LABEL_MENU_ITEM_5         = 0x05,
    BH_FE_LABEL_SAVE_SLOT_0         = 0x06,
    BH_FE_LABEL_SAVE_SLOT_1         = 0x07,
    BH_FE_LABEL_SAVE_SLOT_2         = 0x08,
    BH_FE_LABEL_LOC_0C              = 0x09,
    BH_FE_LABEL_LOC_0E              = 0x0A,
    BH_FE_LABEL_LOC_10              = 0x0B,
    BH_FE_LABEL_LOC_12              = 0x0C,
    BH_FE_LABEL_LOC_14              = 0x0D,
    BH_FE_LABEL_LOC_10_ALT          = 0x0E,
    BH_FE_LABEL_LOC_16              = 0x0F,
    BH_FE_LABEL_LOC_18              = 0x10,
    BH_FE_LABEL_CTRL_OPTION         = 0x11,
    BH_FE_LABEL_AUDIO_OPTION        = 0x12,
    BH_FE_LABEL_TOGGLE_OPTION       = 0x13,
    BH_FE_LABEL_MODE_OPTION         = 0x14,
    BH_FE_LABEL_LOC_16_ALT          = 0x15,
    BH_FE_LABEL_LOC_34              = 0x16,
    BH_FE_LABEL_LOC_36              = 0x17,
    BH_FE_LABEL_LOC_38              = 0x18,
    BH_FE_LABEL_LOC_3A              = 0x19,
    BH_FE_LABEL_LOC_3A_ALT          = 0x1A,
    BH_FE_LABEL_LOC_3C              = 0x1B,
    BH_FE_LABEL_LOC_3E              = 0x1C,
    BH_FE_LABEL_CHAR_A              = 0x1D,
    BH_FE_LABEL_CHAR_Z              = 0x36,
    BH_FE_LABEL_GLYPH_BAR           = 0x37,
    BH_FE_LABEL_GLYPH_BRACE         = 0x38,
    BH_FE_LABEL_PLAYER_NAME         = 0x39,
    BH_FE_LABEL_LOC_40              = 0x3A,
    BH_FE_LABEL_LOC_42              = 0x3B,
    BH_FE_LABEL_LOC_44              = 0x3C,
    BH_FE_LABEL_LOC_46              = 0x3D,
    BH_FE_LABEL_LOC_48              = 0x3E,
    BH_FE_LABEL_LOC_4A              = 0x3F,
    BH_FE_LABEL_GADGET_GRID         = 0x40,
    BH_FE_LABEL_WEAPON_GRID         = 0x41,
    BH_FE_LABEL_LOC_50              = 0x42,
    BH_FE_LABEL_MISSION_STATS       = 0x43,
    BH_FE_LABEL_GADGET_GRID_ALT     = 0x44,
    BH_FE_LABEL_WEAPON_GRID_ALT     = 0x45,
    BH_FE_LABEL_LOC_56              = 0x46,
    BH_FE_LABEL_LOC_58              = 0x47,
    BH_FE_LABEL_LOC_5A              = 0x48,
    BH_FE_LABEL_LOC_5C              = 0x49,
    BH_FE_LABEL_GADGET_PREVIEW      = 0x4A,
    BH_FE_LABEL_WEAPON_PREVIEW      = 0x4B,
    BH_FE_LABEL_GADGET_NAME         = 0x4C,
    BH_FE_LABEL_WEAPON_NAME         = 0x4D,
    BH_FE_LABEL_LOC_BA              = 0x4E,
    BH_FE_LABEL_BOSS_LEVIATHAN      = 0x4F,
    BH_FE_LABEL_BOSS_CERBERUS       = 0x50,
    BH_FE_LABEL_BOSS_MOLOCH         = 0x51,
    BH_FE_LABEL_BOSS_BEELZEBUB      = 0x52,
    BH_FE_LABEL_BOSS_TOMEGATHERION  = 0x53,
    BH_FE_LABEL_LANG_DEUTSCH        = 0x55,
    BH_FE_LABEL_LANG_ENGLISH        = 0x56,
    BH_FE_LABEL_LANG_DYNAMIC        = 0x57,
    BH_FE_LABEL_LOC_C0              = 0x58,
    BH_FE_LABEL_LOC_BC              = 0x59,
    BH_FE_LABEL_LOC_BE              = 0x5A
} BhFeWindowLabelId;

/* Option sub-field values extracted from gBhConst_0001. */
typedef enum BhFeOptionFieldVal {
    BH_FE_OPT_VAL_0 = 0,
    BH_FE_OPT_VAL_1 = 1,
    BH_FE_OPT_VAL_2 = 2,
    BH_FE_OPT_VAL_3 = 3
} BhFeOptionFieldVal;

/* Gadget slot IDs stored in the gBhState_0172 array. */
typedef enum BhFeGadgetId {
    BH_FE_GADGET_NONE        = 0,
    BH_FE_GADGET_1           = 1,
    BH_FE_GADGET_2           = 2,
    BH_FE_GADGET_3           = 3,
    BH_FE_GADGET_4           = 4,
    BH_FE_GADGET_5           = 5,
    BH_FE_GADGET_6           = 6,
    BH_FE_GADGET_7           = 7,
    BH_FE_GADGET_8           = 8,
    BH_FE_GADGET_9           = 9,
    BH_FE_GADGET_ERA_KEY     = 10,
    BH_FE_GADGET_11          = 11,
    BH_FE_GADGET_12          = 12
} BhFeGadgetId;

/* String offset table word indices (byte offset / 2) in BhFeLocStringOffsets. */
#define BH_FE_LOC_IDX_CTRL_BASE         (0x1AU / 2)
#define BH_FE_LOC_IDX_AUDIO_BASE        (0x22U / 2)
#define BH_FE_LOC_IDX_TOGGLE_ON         (0x2AU / 2)
#define BH_FE_LOC_IDX_TOGGLE_OFF        (0x2CU / 2)
#define BH_FE_LOC_IDX_GADGET_2          (0x62U / 2)
#define BH_FE_LOC_IDX_GADGET_10_BASE    (0x72U / 2)
#define BH_FE_LOC_IDX_WEAPON_MULTI_A    (0x84U / 2)
#define BH_FE_LOC_IDX_WEAPON_MULTI_B    (0x86U / 2)
#define BH_FE_LOC_IDX_WEAPON_NONE       (0xAAU / 2)
#define BH_FE_LOC_TABLE_WORD_COUNT      (0xC2U / 2)

/* RSP / RDP display list command words used across frontend rendering routines. */
#define BH_FE_GFX_MTX_MODEL_MUL         0x01000040U
#define BH_FE_GFX_MTX_MV_LOAD           0x01010040U
#define BH_FE_GFX_MTX_MV_MUL            0x01020040U
#define BH_FE_GFX_MTX_PROJ_LOAD         0x01030040U
#define BH_FE_GFX_MOVEMEM_LOOKATX       0x03820010U
#define BH_FE_GFX_MOVEMEM_LOOKATY       0x03840010U
#define BH_FE_GFX_MOVEMEM_LIGHT_0       0x03860010U
#define BH_FE_GFX_MOVEMEM_LIGHT_1       0x03880010U
#define BH_FE_GFX_DL                    0x06000000U
#define BH_FE_GFX_RDPHALF_2             0xB3000000U
#define BH_FE_GFX_RDPHALF_1             0xB4000000U
#define BH_FE_GFX_CLEAR_GEOM            0xB6000000U
#define BH_FE_GFX_SET_GEOM              0xB7000000U
#define BH_FE_GFX_ENDDL                 0xB8000000U
#define BH_FE_GFX_SETOTHERMODE_L_PIPE   0xB9000002U
#define BH_FE_GFX_SETOTHERMODE_L_MODE   0xB900031DU
#define BH_FE_GFX_SETOTHERMODE_H_04     0xBA000402U
#define BH_FE_GFX_SETOTHERMODE_H_06     0xBA000602U
#define BH_FE_GFX_SETOTHERMODE_H_0E     0xBA000E02U
#define BH_FE_GFX_SETOTHERMODE_H_13     0xBA001301U
#define BH_FE_GFX_SETOTHERMODE_H_14     0xBA001402U
#define BH_FE_GFX_SP_TEXTURE            0xBB000000U
#define BH_FE_GFX_SP_TEXTURE_ON         0xBB000001U
#define BH_FE_GFX_SP_MOVEWORD_NUML      0xBC000002U
#define BH_FE_GFX_NUMLIGHTS_1           0x80000040U
#define BH_FE_GFX_SP_PERSPNORM          0xBC00000EU
#define BH_FE_GFX_SP_CLIPRATIO_RNX      0xBC000404U
#define BH_FE_GFX_SP_CLIPRATIO_RNY      0xBC000C04U
#define BH_FE_GFX_SP_CLIPRATIO_RPX      0xBC001404U
#define BH_FE_GFX_SP_CLIPRATIO_RPY      0xBC001C04U
#define BH_FE_GFX_TEXRECT               0xE4000000U
#define BH_FE_GFX_RDPLOADSYNC           0xE6000000U
#define BH_FE_GFX_RDPPIPESYNC           0xE7000000U
#define BH_FE_GFX_RDPTILESYNC           0xE8000000U
#define BH_FE_GFX_RDFULLSYNC            0xE9000000U
#define BH_FE_GFX_SETTILESIZE           0xF2000000U
#define BH_FE_GFX_LOADBLOCK             0xF3000000U
#define BH_FE_GFX_SETTILE_RGBA16_LOAD   0xF5100000U
#define BH_FE_GFX_SETTILE_RGBA16_DRAW   0xF5101000U
#define BH_FE_GFX_FILLRECT_FULLSCREEN   0xF65003C0U
#define BH_FE_GFX_SETPRIMCOLOR          0xFA000000U
#define BH_FE_GFX_SETCOMBINE_MODEL_HI   0xFC323864U
#define BH_FE_GFX_SETCOMBINE_MODEL_LO   0xFF73FFFFU
#define BH_FE_GFX_SETCOMBINE_WHITE_HI   0xFCFFFFFFU
#define BH_FE_GFX_SETCOMBINE_LIT_LO     0xFFFE793CU
#define BH_FE_GFX_SETCOMBINE_DIM_LO     0xFFFDF6FBU
#define BH_FE_GFX_SETCOMBINE_BG_LO      0xFFFCF279U
#define BH_FE_GFX_SETTIMG_RGBA16_320    0xFD100000U
#define BH_FE_GFX_SETTIMG_FRAMEBUF      0xFF10013FU

/* Cast-free union for converting guest addresses, pointers, and packed 32-bit float/int args. */
typedef union BhFeValConv {
    void *ptr;
    s32 *s32_ptr;
    const u8 *cu8_ptr;
    u8 *u8_ptr;
    s16 *s16_ptr;
    uintptr_t addr;
    intptr_t sval;
    u32 u32_val;
    f32 f32_val;
} BhFeValConv;

/* Typed bridge for libultra matrix helpers and ABI-adapted game functions. */
typedef union BhFeFnBridge {
    void (*sdk_rotate_fn)(void *m, f32 a, f32 x, f32 y, f32 z);
    void (*persp_fn)(void *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 near_z, f32 far_z, f32 scale);
    void (*sdk_persp_fn)(void *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 near_z, f32 far_z, f32 scale);
    void (*lookat_fn)(void *m, f32 x_eye, f32 y_eye, f32 z_eye, f32 x_at, f32 y_at, f32 z_at, f32 x_up, f32 y_up, f32 z_up);
    void (*sdk_lookat_fn)(void *m, f32 x_eye, f32 y_eye, f32 z_eye, f32 x_at, f32 y_at, f32 z_at, f32 x_up, f32 y_up, f32 z_up);
    void (*ortho_fn)(void *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);
    void (*sdk_ortho_fn)(void *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);
    void (*rotate_fn)(void *m, f32 a, f32 x, f32 y, f32 z);
    void (*sdk_rotate_rpy_fn)(void *m, f32 r, f32 p, f32 h);
    void (*lookat_reflect_fn)(void *m, void *l, f32 x_eye, f32 y_eye, f32 z_eye, f32 x_at, f32 y_at, f32 z_at, f32 x_up, f32 y_up, f32 z_up);
    void (*raw_render_fn)(u8 *fmt, void *va0, s32 va1, void *va2);
    void (*fmt_text_fn)(const char *fmt, ...);
    void (*raw_bitmask_fn)(void);
    s32 (*bitmask_test_fn)(s32 group_idx, s32 bit_idx);
} BhFeFnBridge;

/* 64-bit RSP/RDP display list command pair. */
typedef struct FrontendFlowOpsBhFeGfxCmd {
    u32 word0;
    u32 word1;
} FrontendFlowOpsBhFeGfxCmd;

/* Per-era weapon/item preview table entry (8 bytes). */
typedef struct FrontendFlowOpsBhFeEraItemEntry {
    s32 item_ref;   /* 0x00: Non-zero display list address when item exists for the era */
    f32 scale_04;   /* 0x04: Preview scale factor */
} FrontendFlowOpsBhFeEraItemEntry;

/* Row of 13 era item entries (0x68 bytes per era). */
typedef struct FrontendFlowOpsBhFeEraItemRow {
    FrontendFlowOpsBhFeEraItemEntry entries[BH_FE_WEAPON_SLOT_COUNT];
} FrontendFlowOpsBhFeEraItemRow;

/* Per-language era name pointer table (6 entries, 0x18 bytes). */
typedef struct BhFeEraNameTable {
    u32 names[BH_FE_ERA_TABLE_ENTRIES];
} BhFeEraNameTable;

/* Localized frontend string offset table (u16 offsets relative to language string block). */
typedef struct BhFeLocStringTable {
    u16 offsets[BH_FE_LOC_TABLE_WORD_COUNT];
} BhFeLocStringTable;

/* Frontend UI window slot / template descriptor (0x2A bytes). */
typedef struct FrontendFlowOpsBhFeWindow {
    s16 start_x;            /* 0x00: Initial X coordinate */
    s16 end_x;              /* 0x02: Target X coordinate */
    s16 start_y;            /* 0x04: Initial Y coordinate */
    s16 end_y;              /* 0x06: Target Y coordinate */
    s16 label_id;           /* 0x08: Window label / content mode ID */
    s16 start_w;            /* 0x0A: Initial width */
    s16 end_w;              /* 0x0C: Target width */
    s16 start_h;            /* 0x0E: Initial height */
    s16 end_h;              /* 0x10: Target height */
    u16 anim_progress;      /* 0x12: Interpolation progress (0..0xFFFF) */
    s16 anim_speed;         /* 0x14: Interpolation speed per tick */
    u8 state;               /* 0x16: Allocation/lifecycle state (0 = free) */
    u8 slot_17;             /* 0x17: Alignment slot before text_offset_x_alt2 */
    s16 text_offset_x_alt2; /* 0x18: Text X offset for language mode 2 */
    s16 text_offset_x_alt1; /* 0x1A: Text X offset for language mode 1 */
    u8 focus_state;         /* 0x1C: Selection/focus state (0..3) */
    u8 slot_1D;             /* 0x1D: Alignment slot before text_offset_x */
    s16 text_offset_x;      /* 0x1E: Active text X offset */
    s16 text_offset_y;      /* 0x20: Text Y offset */
    u8 nav_left;            /* 0x22: Neighbor window ID on left input */
    u8 nav_right;           /* 0x23: Neighbor window ID on right input */
    u8 nav_up;              /* 0x24: Neighbor window ID on up input */
    u8 nav_down;            /* 0x25: Neighbor window ID on down input */
    u8 window_id;           /* 0x26: Template/window identifier */
    u8 slot_27;             /* 0x27: Alignment slot before highlight_timer */
    s16 highlight_timer;    /* 0x28: Highlight pulse countdown (-1 = inactive) */
} FrontendFlowOpsBhFeWindow;

#endif /* FRONTEND_FRONTEND_FLOW_OPS_H */
