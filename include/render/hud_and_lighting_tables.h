#ifndef RENDER_HUD_AND_LIGHTING_TABLES_H
#define RENDER_HUD_AND_LIGHTING_TABLES_H

#include "common.h"

/* Effect pool slots, list sentinels, and bitmasks. */
#define BH_HUD_TBL_FX_TYPE_NUKE       7U
#define BH_HUD_TBL_FX_SLOT_NONE       0xFBU
#define BH_HUD_TBL_PERM_PHOTON_SLOT   0x11U
#define BH_HUD_TBL_PERM_MARKER_SLOT   0x12U
#define BH_HUD_TBL_UNIT_INVALID       (-3)
#define BH_HUD_TBL_UNIT_LIST_TAIL     (-5)
#define BH_HUD_TBL_UNIT_LIST_EMPTY    (-6)
#define BH_HUD_TBL_UNIT_ACTIVE        0x01U
#define BH_HUD_TBL_BYTE_MASK          0xFFU
#define BH_HUD_TBL_K0_PHYS_MASK       0x1FFFFFFFU

/* Nuke explosion layer animation, audio, lighting, and screen flash constants. */
#define BH_HUD_TBL_NUKE_LAYER_COUNT   5
#define BH_HUD_TBL_NUKE_MAX_AGE       0x37U
#define BH_HUD_TBL_NUKE_INNER_LAYER_A 3U
#define BH_HUD_TBL_NUKE_INNER_LAYER_B 4U
#define BH_HUD_TBL_NUKE_FADE_IN_END   0x0E
#define BH_HUD_TBL_NUKE_FADE_OUT_END  0x15
#define BH_HUD_TBL_NUKE_INNER_A_BASE  0x2F4
#define BH_HUD_TBL_NUKE_INNER_A_STEP  0x24
#define BH_HUD_TBL_NUKE_OUTER_FADE    0x28
#define BH_HUD_TBL_NUKE_OUTER_A_BASE  0x3A7
#define BH_HUD_TBL_NUKE_OUTER_A_STEP  0x11
#define BH_HUD_TBL_NUKE_FLASH_AGE_MAX 0x51
#define BH_HUD_TBL_NUKE_LIGHT_AGE_A   4U
#define BH_HUD_TBL_NUKE_LIGHT_AGE_B   9U
#define BH_HUD_TBL_NUKE_LIGHT_RAD_A   0x200
#define BH_HUD_TBL_NUKE_LIGHT_RAD_B   0x100
#define BH_HUD_TBL_NUKE_LIGHT_INT_B   0x1300
#define BH_HUD_TBL_NUKE_LIGHT_SHIFT   9
#define BH_HUD_TBL_SFX_NUKE_SPAWN     0xE8
#define BH_HUD_TBL_SFX_NUKE_RUMBLE    0xEB
#define BH_HUD_TBL_CAM_YAW_OFFSET     0x4000
#define BH_HUD_TBL_WORLD_SCALE        4.0f
#define BH_HUD_TBL_MTX_STRIDE         0x40

/* Mini photon and marker effect constants. */
#define BH_HUD_TBL_PHOTON_SIZE        0x14
#define BH_HUD_TBL_PHOTON_FRAMES      4
#define BH_HUD_TBL_PHOTON_WAVE_KIND   9
#define BH_HUD_TBL_PHOTON_TEX_SHIFT   7
#define BH_HUD_TBL_PHOTON_VTX_COUNT   5
#define BH_HUD_TBL_PHOTON_VTX_STRIDE  0x50
#define BH_HUD_TBL_PHOTON_TC_MID      0x200
#define BH_HUD_TBL_PHOTON_TC_MAX      0x400
#define BH_HUD_TBL_PHOTON_RGB_R       0xFFU
#define BH_HUD_TBL_PHOTON_RGB_G       0x9EU
#define BH_HUD_TBL_PHOTON_RGB_B       0x16U
#define BH_HUD_TBL_MARKER_OFFSET_XZ   5
#define BH_HUD_TBL_MARKER_OFFSET_Y    1

/* F3DEX / RDP display list opcodes and state words. */
#define BH_HUD_TBL_GFX_MTX            0x01040040U
#define BH_HUD_TBL_GFX_VTX_5          0x0400144FU
#define BH_HUD_TBL_GFX_DL             0x06000000U
#define BH_HUD_TBL_GFX_TRI2_A         0xB1000208U
#define BH_HUD_TBL_GFX_TRI2_A_W1      0x00080204U
#define BH_HUD_TBL_GFX_TRI2_B         0xB1080406U
#define BH_HUD_TBL_GFX_TRI2_B_W1      0x00000608U
#define BH_HUD_TBL_GFX_POPMTX         0xBD000000U
#define BH_HUD_TBL_GFX_LOADSYNC       0xE6000000U
#define BH_HUD_TBL_GFX_PIPESYNC       0xE7000000U
#define BH_HUD_TBL_GFX_SETTILESIZE    0xF2000000U
#define BH_HUD_TBL_GFX_TILESIZE_32    0x0007C07CU
#define BH_HUD_TBL_GFX_TILESIZE_16    0x0003C03CU
#define BH_HUD_TBL_GFX_LOADBLOCK      0xF3000000U
#define BH_HUD_TBL_GFX_LOADBLK_32     0x070FF400U
#define BH_HUD_TBL_GFX_LOADBLK_16     0x0703F800U
#define BH_HUD_TBL_GFX_SETTILE_LOAD   0xF5900000U
#define BH_HUD_TBL_GFX_SETTILE_LD_W1  0x07080200U
#define BH_HUD_TBL_GFX_SETTILE_DR_32  0xF5800400U
#define BH_HUD_TBL_GFX_SETTILE_DR_16  0xF5800200U
#define BH_HUD_TBL_GFX_SETTILE_DR_W1  0x00080200U
#define BH_HUD_TBL_GFX_SETPRIMCOLOR   0xFA000000U
#define BH_HUD_TBL_GFX_COMB_NUKE_W0   0xFCFFB3FFU
#define BH_HUD_TBL_GFX_COMB_NUKE_W1   0xFF65FEFFU
#define BH_HUD_TBL_GFX_COMB_PHT_W0    0xFCFF99FFU
#define BH_HUD_TBL_GFX_COMB_PHT_W1    0xFF327F3FU
#define BH_HUD_TBL_GFX_SETTIMG_IA8    0xFD900000U

/* Union for converting between 32-bit guest addresses and host pointers without casts. */
typedef union BhHudTblAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
} BhHudTblAddrConv;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhHudTblGfxCmd {
    u32 word0; /* 0x00: Upper display list command word */
    u32 word1; /* 0x04: Lower display list command word / segment address */
} BhHudTblGfxCmd;

/* 16-byte F3DEX textured/colored vertex emitted into gBhState_0040. */
typedef struct BhHudTblVtx {
    s16 x;    /* 0x00: World X coordinate */
    s16 y;    /* 0x02: World Y coordinate */
    s16 z;    /* 0x04: World Z coordinate */
    s16 flag; /* 0x06: Vertex flag */
    s16 s;    /* 0x08: Texture S coordinate */
    s16 t;    /* 0x0A: Texture T coordinate */
    u8 r;     /* 0x0C: Red channel */
    u8 g;     /* 0x0D: Green channel */
    u8 b;     /* 0x0E: Blue channel */
    u8 a;     /* 0x0F: Alpha channel */
} BhHudTblVtx;

/* 0x0C-byte effect slot header in gArenaWork_0364. */
typedef struct BhHudTblEffectSlot {
    u8 effect_type;    /* 0x00: Effect archetype ID */
    u8 flags;          /* 0x01: Active/state flags */
    u16 header_02;     /* 0x02..0x03: Header halfword */
    u8 unit_count;     /* 0x04: Active units linked in slot */
    u8 header_05;      /* 0x05: Header alignment byte */
    s16 head_unit;     /* 0x06: Head unit index (-5/-6 when empty) */
    s16 tail_unit;     /* 0x08: Tail unit index */
    s16 anchor_unit;   /* 0x0A: Anchor unit index */
} BhHudTblEffectSlot;

/* 0x14-byte keyframe entry in the nuke layer animation tables (gGameData_0224). */
typedef struct BhHudTblNukeKeyframe {
    s16 pos_x;     /* 0x00: X offset delta / initial X offset */
    s16 pos_y;     /* 0x02: Y offset delta / initial Y offset */
    s16 pos_z;     /* 0x04: Z offset delta / initial Z offset */
    s16 data_06;   /* 0x06: Unused halfword slot */
    u16 rot_x;     /* 0x08: X rotation delta */
    s16 data_0A;   /* 0x0A: Unused halfword slot */
    s16 scale_x;   /* 0x0C: X scale delta / initial X scale */
    s16 scale_y;   /* 0x0E: Y scale delta / initial Y scale */
    s16 scale_z;   /* 0x10: Z scale delta / initial Z scale */
    u8 duration;   /* 0x12: Tick duration of this keyframe */
    u8 data_13;    /* 0x13: Struct alignment byte */
} BhHudTblNukeKeyframe;

/* 0x20-byte nuke explosion layer state in gArenaWork_0347 (5 layers). */
typedef struct BhHudTblNukeLayer {
    s16 pos_x;         /* 0x00: Current layer X offset */
    s16 pos_y;         /* 0x02: Current layer Y offset */
    s16 pos_z;         /* 0x04: Current layer Z offset */
    s16 data_06;       /* 0x06: Zeroed halfword slot */
    u16 rot_x;         /* 0x08: Current layer X rotation */
    s16 data_0A;       /* 0x0A: Zeroed halfword slot */
    s16 scale_x;       /* 0x0C: Current layer X scale */
    s16 scale_y;       /* 0x0E: Current layer Y scale */
    s16 scale_z;       /* 0x10: Current layer Z scale */
    u8 step_count;     /* 0x12: Total keyframe count from gGameData_0223 */
    u8 phase;          /* 0x13: Current keyframe index (0 = uninitialized) */
    u8 tick;           /* 0x14: Elapsed ticks in current keyframe */
    u8 data_15[3];     /* 0x15..0x17: Alignment bytes */
    u32 keyframe_addr; /* 0x18: Guest address of current BhHudTblNukeKeyframe */
    u32 dl_addr;       /* 0x1C: Segmented display list address from gGameData_0225 */
} BhHudTblNukeLayer;

/* 0x14-byte payload for nuke explosion units (HudAnd_110..HudAnd_114). */
typedef struct BhHudTblNukePayload {
    s16 pos_x;     /* 0x00: World X coordinate */
    s16 pos_y;     /* 0x02: World Y coordinate */
    s16 pos_z;     /* 0x04: World Z coordinate */
    u8 age;        /* 0x06: Elapsed explosion tick counter (0..0x37) */
    u8 data_07[13]; /* 0x07..0x13: Remaining payload bytes */
} BhHudTblNukePayload;

/* 0x14-byte payload for mini photon units (HudAnd_115..HudAnd_119). */
typedef struct BhHudTblPhotonPayload {
    s16 pos_x;     /* 0x00: World X coordinate */
    s16 pos_y;     /* 0x02: World Y coordinate */
    s16 pos_z;     /* 0x04: World Z coordinate */
    u8 frame;      /* 0x06: Current sprite frame index (0..3) */
    u8 data_07[13]; /* 0x07..0x13: Remaining payload bytes */
} BhHudTblPhotonPayload;

/* 0x14-byte payload for spawned target marker units (HudAnd_120). */
typedef struct BhHudTblMarkerPayload {
    s16 pos_x;        /* 0x00: World X coordinate */
    s16 pos_y;        /* 0x02: World Y coordinate */
    s16 pos_z;        /* 0x04: World Z coordinate */
    s16 target_x;     /* 0x06: Offset X coordinate (pos_x + 5) */
    s16 target_y;     /* 0x08: Offset Y coordinate (pos_y + 1) */
    s16 target_z;     /* 0x0A: Offset Z coordinate (pos_z + 5) */
    u8 surface_type;  /* 0x0C: Terrain surface classification from PlayerControl_081 */
    u8 data_0D[7];    /* 0x0D..0x13: Remaining payload bytes */
} BhHudTblMarkerPayload;

/* 0x14-byte overlay union covering unit payloads in gArenaWork_0024. */
typedef union BhHudTblUnitPayload {
    BhHudTblNukePayload nuke;
    BhHudTblPhotonPayload photon;
    BhHudTblMarkerPayload marker;
} BhHudTblUnitPayload;

/* 0x1C-byte shared particle/effect unit slot in gArenaWork_0024. */
typedef struct BhHudTblUnit {
    u8 flags;                   /* 0x00: Allocation and mode flags */
    u8 owner_effect;            /* 0x01: Owning effect index */
    s16 param_02;               /* 0x02: Scale / size parameter */
    s16 next_unit;              /* 0x04: Next unit index in chain (-5/-6 sentinel) */
    s16 prev_unit;              /* 0x06: Previous unit index in chain */
    BhHudTblUnitPayload payload; /* 0x08..0x1B: Variant-specific payload */
} BhHudTblUnit;

/* 24-byte camera-aligned billboard basis vectors at gArenaWork_0344. */
typedef struct BhHudTblBillboardBasis {
    f32 axis_a_x; /* 0x00: First billboard axis X */
    f32 axis_a_y; /* 0x04: First billboard axis Y */
    f32 axis_a_z; /* 0x08: First billboard axis Z */
    f32 axis_b_x; /* 0x0C: Second billboard axis X */
    f32 axis_b_y; /* 0x10: Second billboard axis Y */
    f32 axis_b_z; /* 0x14: Second billboard axis Z */
} BhHudTblBillboardBasis;

/* 12-byte 3D float vector matching gArenaWork_0353. */
typedef struct BhHudTblVec3f {
    f32 x; /* 0x00: X component */
    f32 y; /* 0x04: Y component */
    f32 z; /* 0x08: Z component */
} BhHudTblVec3f;

#endif /* RENDER_HUD_AND_LIGHTING_TABLES_H */
