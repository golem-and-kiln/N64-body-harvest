#ifndef WORLD_DESTRUCTIBLES_AND_PROPS_DISPATCH_H
#define WORLD_DESTRUCTIBLES_AND_PROPS_DISPATCH_H

#include "common.h"

/* Weather particle pool and coordinate scaling constants (DestructiblesAnd_061 - DestructiblesAnd_066). */
#define BH_WEATHER_INTENSITY_DIV         6
#define BH_WEATHER_MAX_PARTICLES         200
#define BH_WEATHER_SPAWN_INTERVAL        5U
#define BH_WEATHER_SUBPIXEL_SCALE        16
#define BH_WEATHER_SUBPIXEL_SHIFT        4
#define BH_WEATHER_WIND_ANGLE_DIV        2048
#define BH_WEATHER_WIND_FOLD_MAX         0x0F
#define BH_WEATHER_WIND_OCTANT_POS       8
#define BH_WEATHER_WIND_OCTANT_NEG       (-7)
#define BH_WEATHER_WIND_ZERO_LIMIT       0x10
#define BH_WEATHER_COLOR_STEP            3U
#define BH_WEATHER_FLUTTER_SHIFT         11U
#define BH_WEATHER_FLUTTER_COUNT_DIV     5
#define BH_WEATHER_FLUTTER_BASE          0x10
#define BH_WEATHER_SPEED_JAVA_SPAWN_MOD  125
#define BH_WEATHER_SPEED_JAVA_WRAP_MOD   100
#define BH_WEATHER_SPEED_JAVA_BASE       0x4B
#define BH_WEATHER_SPEED_SIBERIA_MOD     75
#define BH_WEATHER_SPEED_SIBERIA_BASE    0x19
#define BH_WEATHER_RAIN_ALPHA            0x23U
#define BH_WEATHER_SNOW_ALPHA            0xDCU
#define BH_WEATHER_RAIN_TEX_STRIDE       0x80
#define BH_WEATHER_RAIN_RECT_SIZE        0x10
#define BH_WEATHER_RAIN_FLIP_S           0x200U
#define BH_WEATHER_SNOW_THRESH_XS        0x28
#define BH_WEATHER_SNOW_THRESH_SM        0x41
#define BH_WEATHER_SNOW_THRESH_MD        0x50
#define BH_WEATHER_SNOW_THRESH_LG        0x5F

/* Rainbow prim/env color cycling and screen flash constants (DestructiblesAnd_067 - DestructiblesAnd_069). */
#define BH_FLASH_CYCLE_TICK_MUL          25U
#define BH_FLASH_CYCLE_PERIOD            300
#define BH_FLASH_PHASE_AB_END            100
#define BH_FLASH_PHASE_BC_END            200
#define BH_FLASH_CHANNEL_MID             0x96U
#define BH_FLASH_CLEAR_MASK              0xFFFFFF00U
#define BH_FLASH_VIEWPORT_COORD_MASK     0x3FFU

/* Beam and laser rendering constants (DestructiblesAnd_070 - DestructiblesAnd_072). */
#define BH_DESTRUCT_BYTE_MASK            0xFFU
#define BH_DESTRUCT_BYTE_MAX             0xFFU
#define BH_DESTRUCT_HALFWORD_MASK        0xFFFFU
#define BH_DESTRUCT_K0_PHYS_MASK         0x1FFFFFFFU
#define BH_DESTRUCT_FIXED16_SCALE        32768.0
#define BH_BEAM_QUARTER_TURN             0x4000
#define BH_BEAM_VTX_COUNT                6
#define BH_BEAM_VTX_BYTE_STRIDE          0x60
#define BH_BEAM_TC_MIN                   (-0x20)
#define BH_BEAM_TC_S_MAX                 0x7E0
#define BH_BEAM_TC_T_OUTER               0x1E0
#define BH_BEAM_MTX_STRIDE               0x40
#define BH_BEAM_RAY_DIST                 1
#define BH_BEAM_RAY_STEPS                5
#define BH_BEAM_TERRAIN_TILE_SHIFT       8
#define BH_BEAM_TERRAIN_MASK             0x1000U
#define BH_BEAM_TICK_MASK_7              7U
#define BH_BEAM_TICK_MASK_1              1U
#define BH_BEAM_SMOKE_RADIUS             0xC8U
#define BH_BEAM_WAVE_SCALE               2.0f
#define BH_BEAM_FLOAT_MAX_CHANNEL        255.0f
#define BH_BEAM_SLOT_COUNT               64

/* F3DEX / RDP display list command words. */
#define BH_DISP_GFX_MTX                  0x01040040U
#define BH_DISP_GFX_VTX_6                0x0400185FU
#define BH_DISP_GFX_DL                   0x06000000U
#define BH_DISP_GFX_TEXRECT              0xE4000000U
#define BH_DISP_GFX_TEXRECT_RDPHALF1     0xB4000000U
#define BH_DISP_GFX_TEXRECT_RDPHALF2     0xB3000000U
#define BH_DISP_GFX_TRI2_A               0xB1000804U
#define BH_DISP_GFX_TRI2_A_W1            0x00000208U
#define BH_DISP_GFX_TRI2_B               0xB1000602U
#define BH_DISP_GFX_TRI2_B_W1            0x00060A02U
#define BH_DISP_GFX_CLR_GEOMMODE         0xB6000000U
#define BH_DISP_GFX_SET_GEOMMODE         0xB7000000U
#define BH_DISP_GFX_SETOTHERMODE_L       0xB900031DU
#define BH_DISP_GFX_SETOTHERMODE_H_06    0xBA000602U
#define BH_DISP_GFX_SETOTHERMODE_H_0C    0xBA000C02U
#define BH_DISP_GFX_SETOTHERMODE_H_0E    0xBA000E02U
#define BH_DISP_GFX_SETOTHERMODE_H_13    0xBA001301U
#define BH_DISP_GFX_SP_TEXTURE_OFF       0xBB000000U
#define BH_DISP_GFX_SP_TEXTURE_ON        0xBB000001U
#define BH_DISP_GFX_SP_TEXTURE_SCALE     0x80008000U
#define BH_DISP_GFX_POPMTX               0xBD000000U
#define BH_DISP_GFX_LOADSYNC             0xE6000000U
#define BH_DISP_GFX_PIPESYNC             0xE7000000U
#define BH_DISP_GFX_SETTILESIZE          0xF2000000U
#define BH_DISP_GFX_SETTILESIZE_16X16    0x0003C03CU
#define BH_DISP_GFX_LOADBLOCK            0xF3000000U
#define BH_DISP_GFX_LOADBLOCK_16X16      0x0703F800U
#define BH_DISP_GFX_SETTILE_LOAD_IA8     0xF5900000U
#define BH_DISP_GFX_SETTILE_LOAD_IA8_W1  0x07014140U
#define BH_DISP_GFX_SETTILE_DRAW_IA8     0xF5800200U
#define BH_DISP_GFX_SETTILE_DRAW_IA8_W1  0x00014140U
#define BH_DISP_GFX_FILLRECT             0xF6000000U
#define BH_DISP_GFX_SETPRIMCOLOR         0xFA000000U
#define BH_DISP_GFX_SETENVCOLOR          0xFB000000U
#define BH_DISP_GFX_SETCOMBINE_WEATHER_W0 0xFCFFB3FFU
#define BH_DISP_GFX_SETCOMBINE_WEATHER_W1 0xFF65FEFFU
#define BH_DISP_GFX_SETCOMBINE_SOLID_W0  0xFCFFFFFFU
#define BH_DISP_GFX_SETCOMBINE_SOLID_W1  0xFFFDF6FBU
#define BH_DISP_GFX_SETCOMBINE_BEAM_W0   0xFCFFFFFFU
#define BH_DISP_GFX_SETCOMBINE_BEAM_W1   0xFFFE793CU
#define BH_DISP_GFX_SETTIMG_IA8          0xFD900000U

/* Era IDs used to select rain (Java) vs snow (Siberia) weather particle behavior. */
typedef enum BhDestructEraId {
    BH_DESTRUCT_ERA_JAVA    = 2,
    BH_DESTRUCT_ERA_SIBERIA = 4
} BhDestructEraId;

/* Beam visual styles indexed by beam_kind in DestructiblesAnd_070. */
typedef enum BhBeamStyle {
    BH_BEAM_STYLE_0 = 0, /* Crimson/green fade beam (width 12) */
    BH_BEAM_STYLE_1 = 1, /* Orange/crimson fade beam (width 10) */
    BH_BEAM_STYLE_2 = 2, /* Impact-wave beam calling WaveAnd_046 at peak (width 30) */
    BH_BEAM_STYLE_3 = 3, /* Camera-basis laser beam (width 15) */
    BH_BEAM_STYLE_4 = 4, /* Amber-to-red fading beam (width 20) */
    BH_BEAM_STYLE_5 = 5, /* Orange/gold beam (width 10) */
    BH_BEAM_STYLE_6 = 6  /* Warm gold/white beam (width 12) */
} BhBeamStyle;

/* Active beam slot dispatch modes in gArenaWork_0340 (DestructiblesAnd_072). */
typedef enum BhBeamSlotKind {
    BH_BEAM_SLOT_SEGMENT  = 1, /* Explicit 3D start/end beam segment */
    BH_BEAM_SLOT_TARGETED = 2  /* Weapon-muzzle raycast terrain beam */
} BhBeamSlotKind;

/* Union for converting between 32-bit guest addresses and host pointers without casts. */
typedef union BhDestructAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
} BhDestructAddrConv;

/* 6-byte weather particle entry in gArenaWork_0361. */
typedef struct BhWeatherParticle {
    s16 x;     /* 0x00: Screen X coordinate in 1/16 px */
    s16 y;     /* 0x02: Screen Y coordinate in 1/16 px */
    u16 speed; /* 0x04: Vertical fall speed / flake size selector */
} BhWeatherParticle;

/* 3-byte RGB tint struct matching gArenaWork_0363 and gArenaWork_0369. */
typedef struct BhWeatherColor {
    u8 r; /* 0x00: Red channel */
    u8 g; /* 0x01: Green channel */
    u8 b; /* 0x02: Blue channel */
} BhWeatherColor;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhDestructGfxCmd {
    u32 word0; /* 0x00: Upper display list command word */
    u32 word1; /* 0x04: Lower display list command word */
} BhDestructGfxCmd;

/* 16-byte F3DEX textured/colored vertex emitted into gBhState_0040. */
typedef struct BhDestructVtx {
    s16 x;    /* 0x00: World X coordinate */
    s16 y;    /* 0x02: World Y coordinate */
    s16 z;    /* 0x04: World Z coordinate */
    s16 flag; /* 0x06: Vertex flag */
    s16 s;    /* 0x08: S texture coordinate (S10.5) */
    s16 t;    /* 0x0A: T texture coordinate (S10.5) */
    u8 r;     /* 0x0C: Vertex red channel */
    u8 g;     /* 0x0D: Vertex green channel */
    u8 b;     /* 0x0E: Vertex blue channel */
    u8 a;     /* 0x0F: Vertex alpha channel */
} BhDestructVtx;

/* 24-byte camera-aligned billboard basis vectors at gArenaWork_0344 / gArenaWork_0345. */
typedef struct BhBeamCamBasis {
    Vec3f axis_a; /* 0x00: Primary billboard axis */
    Vec3f axis_b; /* 0x0C: Secondary billboard axis */
} BhBeamCamBasis;

/* Segment coordinate pair occupying bytes 0x08..0x0B of BhBeamSlot when kind == BH_BEAM_SLOT_SEGMENT. */
typedef struct BhBeamEndpoints {
    s16 start_z; /* 0x00: Beam start Z coordinate */
    s16 end_x;   /* 0x02: Beam end X coordinate */
} BhBeamEndpoints;

/* Shared 4-byte middle field of BhBeamSlot (segment endpoints vs targeted actor pointer). */
typedef union BhBeamSlotMid {
    BhBeamEndpoints seg; /* 0x00..0x03: Start Z and end X for segment beams */
    u32 target_ptr;      /* 0x00..0x03: Guest actor pointer for targeted beams */
} BhBeamSlotMid;

/* 24-byte beam slot entry in gArenaWork_0340..gArenaWork_0341. */
typedef struct BhBeamSlot {
    s16 kind;          /* 0x00: Slot dispatch kind (BhBeamSlotKind) */
    s16 age;           /* 0x02: Elapsed beam ticks (low byte used for targeted beams) */
    s16 start_x;       /* 0x04: Beam start X coordinate */
    s16 start_y;       /* 0x06: Beam start Y coordinate */
    BhBeamSlotMid mid; /* 0x08: Segment Z/end_x or targeted actor pointer */
    s16 end_y;         /* 0x0C: Beam end Y coordinate */
    s16 end_z;         /* 0x0E: Beam end Z coordinate */
    s32 alt_blend;     /* 0x10: Non-zero enables alternate translucent blend mode */
    u8 beam_kind;      /* 0x14: Beam visual style index (BhBeamStyle) */
    u8 reserved_15[3]; /* 0x15..0x17: Alignment tail bytes */
} BhBeamSlot;

#endif /* WORLD_DESTRUCTIBLES_AND_PROPS_DISPATCH_H */
