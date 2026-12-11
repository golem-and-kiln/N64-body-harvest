#ifndef AI_WAVE_AND_BOSS_AI_CORE_H
#define AI_WAVE_AND_BOSS_AI_CORE_H

#include "common.h"

/* Arena collision box pool bounds and types. */
#define BH_WAVE_COLLISION_BOX_COUNT      24
#define BH_WAVE_BOX_TYPE_INACTIVE        0U
#define BH_WAVE_BOX_TYPE_FLOOR_CLAMP     2U
#define BH_WAVE_BOX_TYPE_MAX_ACTIVE      4U

/* Arena bitflags cleared at the start of vehicle-vs-box collision resolution. */
#define BH_WAVE_ARENA_FLAG_24            0x01000000
#define BH_WAVE_ARENA_FLAG_23            0x00800000

/* Era and vehicle type exclusions for box collision. */
#define BH_WAVE_ERA_2                    2
#define BH_WAVE_VEHICLE_TYPE_5           5U

/* Vehicle-vs-box broad-phase margin, corner nudge, and fixed-point scale. */
#define BH_WAVE_BROAD_PHASE_MARGIN       100
#define BH_WAVE_AABB_SENTINEL_MIN        (-0x8000)
#define BH_WAVE_AABB_SENTINEL_MAX        0x7FFF
#define BH_WAVE_FOOTPRINT_CORNER_COUNT   3
#define BH_WAVE_CORNER_CHECK_COUNT       4
#define BH_WAVE_CORNER_PUSH_STEP         10
#define BH_WAVE_FIXED_16_SCALE           65536.0

/* Collision face indices produced by footprint overlap testing. */
typedef enum BhWaveCollisionFace {
    BH_WAVE_FACE_NONE  = 0,
    BH_WAVE_FACE_NEG_Z = 1,
    BH_WAVE_FACE_POS_Z = 2,
    BH_WAVE_FACE_POS_X = 3,
    BH_WAVE_FACE_NEG_X = 4
} BhWaveCollisionFace;

/* Vehicle collision response modes after resolving box penetration. */
typedef enum BhWaveCollisionResponse {
    BH_WAVE_RESP_NONE          = 0,
    BH_WAVE_RESP_STEP_UP       = 1,
    BH_WAVE_RESP_PUSH_OUT      = 2,
    BH_WAVE_RESP_CALLBACK_ONLY = 3
} BhWaveCollisionResponse;

/* Decimal formatting and bitmap glyph lookup constants. */
#define BH_WAVE_DECIMAL_BASE             10
#define BH_WAVE_DECIMAL_BASE_F           10.0f
#define BH_WAVE_GLYPH_SPACE              0x20U
#define BH_WAVE_GLYPH_AMPERSAND          0x26U
#define BH_WAVE_GLYPH_COLON              0x3AU
#define BH_WAVE_GLYPH_SPECIAL_E8         0xE8U
#define BH_WAVE_GLYPH_SPECIAL_E9         0xE9U
#define BH_WAVE_GLYPH_UPPER_A            0x41U
#define BH_WAVE_GLYPH_UPPER_Z_END        0x5BU
#define BH_WAVE_GLYPH_LOWER_A            0x61U
#define BH_WAVE_GLYPH_DIGIT_ZERO         0x30U
#define BH_WAVE_GLYPH_ALPHA_COUNT        26
#define BH_WAVE_GLYPH_DIGIT_COUNT        10
#define BH_WAVE_GLYPH_NARROW_LOWER_I     0x69U
#define BH_WAVE_GLYPH_NARROW_UPPER_I     0x49U
#define BH_WAVE_GLYPH_NARROW_ONE         0x31U

/* Rainbow/pulse color cycling and stretchy word banner constants. */
#define BH_WAVE_RAINBOW_PERIOD           300
#define BH_WAVE_RAINBOW_SEG_1            100
#define BH_WAVE_RAINBOW_SEG_2            200
#define BH_WAVE_RAINBOW_MIN_CHANNEL      150
#define BH_WAVE_RAINBOW_PEAK_OFFSET      250
#define BH_WAVE_RAINBOW_SEG2_LOW         50
#define BH_WAVE_RAINBOW_SEG2_HIGH        350
#define BH_WAVE_RAINBOW_SEG3_HIGH        450
#define BH_WAVE_RAINBOW_FALLOFF_BASE     50
#define BH_WAVE_COLOR_CHANNEL_MAX        255
#define BH_WAVE_COLOR_STEP_5             5
#define BH_WAVE_PULSE_ANGLE_SCALE        1000U
#define BH_WAVE_TRIG_SCALE               32768.0
#define BH_WAVE_RGB_CHANNELS             3

#define BH_WAVE_STRETCH_ARRAY_LEN        48
#define BH_WAVE_STRETCH_SLICE_COUNT      7
#define BH_WAVE_STRETCH_MAX_PCT          100
#define BH_WAVE_STRETCH_STEP_PCT         10
#define BH_WAVE_STRETCH_SFX_PCT          90
#define BH_WAVE_STRETCH_SFX_SLICE        6
#define BH_WAVE_STRETCH_SFX_ID           0xCD
#define BH_WAVE_STRETCH_CHAR_ADV_PAD     2
#define BH_WAVE_TEX_REF_DIM_F            32.0f
#define BH_WAVE_TEX_STEP_FIXED_SCALE     1024.0f

#define BH_WAVE_TEXT_FLAG_SHRINK_OUT     0x04U
#define BH_WAVE_TEXT_FLAG_SOLID_SLICE    0x08U
#define BH_WAVE_TEXT_FLAG_WAVE_PER_CHAR  0x10U
#define BH_WAVE_TEXT_FLAG_PULSE_COLOR    0x20U

/* N64 RDP/RSP display list command constants. */
#define BH_WAVE_PHYS_ADDR_MASK           0x1FFFFFFFU
#define BH_WAVE_RDP_CMD_SETTIMG_IA16     0xFD700000U
#define BH_WAVE_RDP_CMD_SETTILE_LOAD     0xF5700000U
#define BH_WAVE_RDP_SETTILE_LOAD_W1      0x07000000U
#define BH_WAVE_RDP_CMD_LOADSYNC         0xE6000000U
#define BH_WAVE_RDP_CMD_LOADBLOCK        0xF3000000U
#define BH_WAVE_RDP_LOADBLOCK_16X16      0x070FF400U
#define BH_WAVE_RDP_CMD_PIPESYNC         0xE7000000U
#define BH_WAVE_RDP_CMD_SETTILE_DRAW     0xF5600400U
#define BH_WAVE_RDP_CMD_SETTILESIZE      0xF2000000U
#define BH_WAVE_RDP_SETTILESIZE_16X16    0x0007C07CU
#define BH_WAVE_RDP_CMD_SETPRIMCOLOR     0xFA000000U
#define BH_WAVE_RDP_CMD_TEXRECT          0xE4000000U
#define BH_WAVE_RDP_CMD_RDPHALF_1        0xB4000000U
#define BH_WAVE_RDP_CMD_RDPHALF_2        0xB3000000U
#define BH_WAVE_RDP_CMD_FILLRECT         0xF6000000U
#define BH_WAVE_RDP_CMD_SETOTHERMODE_H   0xBA000000U
#define BH_WAVE_RDP_MODE_H_CYCLE_FILL    0xBA001402U
#define BH_WAVE_RDP_MODE_H_TEXTFILT      0xBA000E02U
#define BH_WAVE_RDP_CMD_CLEARGEOM        0xB6000000U
#define BH_WAVE_RDP_CLEARGEOM_MASK       0x00010001U
#define BH_WAVE_RDP_CMD_SETOTHERMODE_L   0xB900031DU
#define BH_WAVE_RDP_MODE_L_ALPHA_BLEND   0x00504240U
#define BH_WAVE_RDP_CMD_SETCOMBINE_PRIM  0xFCFFFFFFU
#define BH_WAVE_RDP_COMBINE_PRIM_W1      0xFFFDF6FBU
#define BH_WAVE_RDP_COORD_MASK           0xFFFU
#define BH_WAVE_RDP_SCREEN_DIM_MASK      0x3FFU

/* Typed callback signatures for collision box interaction hooks. */
typedef void (*BhWaveBoxCollideFn)(s16 *vehicle_ptr, s16 box_idx);
typedef void (*BhWaveBoxHitFn)(s16 *target_ptr, s16 box_idx);

/* 64-bit RSP/RDP display list command pair emitted at gBhState_0023. */
typedef struct BhWaveGfxCmd {
    u32 word0;
    u32 word1;
} BhWaveGfxCmd;

/* Union for converting between 32-bit guest addresses, pointers, and callbacks without casts. */
typedef union BhWaveAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
    BhWaveBoxCollideFn collide_fn;
    BhWaveBoxHitFn hit_fn;
} BhWaveAddrConv;

/* 0x30-byte arena collision box entry ending at gArenaWork_0743 (slot 24). */
typedef struct BhWaveCollisionBox {
    s32 pos_x_fixed;     /* 0x00: 16.16 fixed-point world X center */
    s32 pos_y_fixed;     /* 0x04: 16.16 fixed-point world Y center */
    s32 pos_z_fixed;     /* 0x08: 16.16 fixed-point world Z center */
    s32 vel_x_fixed;     /* 0x0C: 16.16 fixed-point platform X velocity */
    s32 slot_10;         /* 0x10: Reserved platform Y velocity field */
    s32 vel_z_fixed;     /* 0x14: 16.16 fixed-point platform Z velocity */
    s16 half_x;          /* 0x18: X half-extent */
    s16 half_z;          /* 0x1A: Z half-extent */
    s16 half_y;          /* 0x1C: Y half-extent */
    s16 slot_1E;         /* 0x1E: Reserved box parameter */
    u32 collide_cb_addr; /* 0x20: 32-bit address of vehicle-collision callback */
    u32 hit_cb_addr;     /* 0x24: 32-bit address of point-hit callback */
    u32 slot_28;         /* 0x28: Reserved box state word */
    u8 box_type;         /* 0x2C: Box collision mode (0 inactive, 1..3 active, 2 floor-clamp) */
    u8 data_2D[3];       /* 0x2D..0x2F: Alignment bytes */
} BhWaveCollisionBox;

/* 0x30-byte stride view anchored at gArenaWork_0740 (+0x24 offset inside slot 0). */
typedef struct BhWaveBoxHitSlot {
    u32 hit_cb_addr;     /* 0x00: 32-bit address of point-hit callback */
    u8 data_04[0x2C];    /* 0x04..0x2F: Remaining fields to next box entry */
} BhWaveBoxHitSlot;

/* 0x5C-byte dynamic vehicle slot entry in gBhState_0011. */
typedef struct BhWaveVehicleSlot {
    s16 pos_x;           /* 0x00: World X position */
    s16 pos_y;           /* 0x02: World Y position */
    s16 pos_z;           /* 0x04: World Z position */
    u8 data_06[0x14];    /* 0x06..0x19: Transform and rotation fields */
    u8 type_id;          /* 0x1A: Index into 0x70-byte gArenaWork_0017 archetype table */
    u8 data_1B[0x19];    /* 0x1B..0x33: Status, health, and velocity prefix */
    f32 vel_y;           /* 0x34: Vertical velocity */
    u8 data_38[0x14];    /* 0x38..0x4B: Intermediate physics fields */
    f32 pos_x_f;         /* 0x4C: Floating-point world X position */
    f32 slot_50;         /* 0x50: Floating-point world Y position */
    f32 pos_z_f;         /* 0x54: Floating-point world Z position */
    u32 slot_58;         /* 0x58: Trailing vehicle slot word */
} BhWaveVehicleSlot;

/* 0x70-byte vehicle archetype entry in gArenaWork_0017. */
typedef struct BhWaveVehicleTypeInfo {
    u8 data_00[0x0C];    /* 0x00..0x0B: Leading archetype fields */
    s16 radius_xz;       /* 0x0C: Horizontal bounding radius */
    u8 data_0E[0x2A];    /* 0x0E..0x37: Intermediate archetype fields */
    s16 height;          /* 0x38: Vertical height (gArenaWork_0832 alias) */
    u8 data_3A[0x36];    /* 0x3A..0x6F: Remaining archetype fields */
} BhWaveVehicleTypeInfo;

/* Corner probe descriptor for box-corner collision checks. */
typedef struct BhWaveCornerProbe {
    s16 sign_x;
    s16 sign_z;
    s16 push_x;
    s16 push_z;
} BhWaveCornerProbe;

#endif /* AI_WAVE_AND_BOSS_AI_CORE_H */
