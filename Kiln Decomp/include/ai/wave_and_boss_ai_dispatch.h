#ifndef AI_WAVE_AND_BOSS_AI_DISPATCH_H
#define AI_WAVE_AND_BOSS_AI_DISPATCH_H

#include "common.h"

/* Actor table, sound table, and inventory bounds. */
#define BH_WAVE_ACTOR_SLOT_SIZE          0x50
#define BH_WAVE_SOUND_TABLE_COUNT        14
#define BH_WAVE_SOUND_NONE               (-1)
#define BH_WAVE_SOUND_INDEX_MASK         0xFF
#define BH_WAVE_INV_SLOT_COUNT           7
#define BH_WAVE_WEAPON_DEFAULT           1
#define BH_WAVE_AMMO_UNLIMITED           (-0x8000)
#define BH_WAVE_AMMO_DELTA_MASK          0xFFFF
#define BH_WAVE_VEH_SLOT_SIZE            0x70

/* Random/cycle divisors and pitch calculation constants for WaveAnd_062. */
#define BH_WAVE_RAND_MASK_U16            0xFFFF
#define BH_WAVE_CYCLE_MOD_2              2
#define BH_WAVE_CYCLE_MOD_3              3
#define BH_WAVE_RAND_MOD_4               4
#define BH_WAVE_RAND_MOD_100             100
#define BH_WAVE_RAND_MOD_150             150
#define BH_WAVE_RAND_MOD_300             300
#define BH_WAVE_ABS_CLAMP_MAX            0x12C
#define BH_WAVE_PITCH_DEFAULT            (-1.0f)
#define BH_WAVE_DIV_1200_F               1200.0f
#define BH_WAVE_DIV_1280_F               1280.0f
#define BH_WAVE_DIV_1900_F               1900.0f
#define BH_WAVE_DIV_952_D                952.0
#define BH_WAVE_DIV_1000_D               1000.0
#define BH_WAVE_DIV_300_D                300.0
#define BH_WAVE_DIST_SQ_SCALE            7.5e-05

/* Actor sound event IDs dispatched by WaveAnd_062. */
typedef enum BhWaveActorSfxEvent {
    BH_WAVE_EVT_001 = 0x001,
    BH_WAVE_EVT_002 = 0x002,
    BH_WAVE_EVT_003 = 0x003,
    BH_WAVE_EVT_006 = 0x006,
    BH_WAVE_EVT_007 = 0x007,
    BH_WAVE_EVT_008 = 0x008,
    BH_WAVE_EVT_009 = 0x009,
    BH_WAVE_EVT_00A = 0x00A,
    BH_WAVE_EVT_00B = 0x00B,
    BH_WAVE_EVT_00C = 0x00C,
    BH_WAVE_EVT_00D = 0x00D,
    BH_WAVE_EVT_00E = 0x00E,
    BH_WAVE_EVT_00F = 0x00F,
    BH_WAVE_EVT_010 = 0x010,
    BH_WAVE_EVT_011 = 0x011,
    BH_WAVE_EVT_015 = 0x015,
    BH_WAVE_EVT_019 = 0x019,
    BH_WAVE_EVT_01A = 0x01A,
    BH_WAVE_EVT_01B = 0x01B,
    BH_WAVE_EVT_01C = 0x01C,
    BH_WAVE_EVT_01D = 0x01D,
    BH_WAVE_EVT_01E = 0x01E,
    BH_WAVE_EVT_01F = 0x01F,
    BH_WAVE_EVT_020 = 0x020,
    BH_WAVE_EVT_021 = 0x021,
    BH_WAVE_EVT_022 = 0x022,
    BH_WAVE_EVT_025 = 0x025,
    BH_WAVE_EVT_064 = 0x064,
    BH_WAVE_EVT_065 = 0x065,
    BH_WAVE_EVT_066 = 0x066,
    BH_WAVE_EVT_067 = 0x067,
    BH_WAVE_EVT_069 = 0x069,
    BH_WAVE_EVT_06A = 0x06A,
    BH_WAVE_EVT_0CB = 0x0CB,
    BH_WAVE_EVT_0CC = 0x0CC,
    BH_WAVE_EVT_0CD = 0x0CD,
    BH_WAVE_EVT_0CF = 0x0CF,
    BH_WAVE_EVT_0D0 = 0x0D0,
    BH_WAVE_EVT_0D2 = 0x0D2,
    BH_WAVE_EVT_0D5 = 0x0D5,
    BH_WAVE_EVT_0D6 = 0x0D6,
    BH_WAVE_EVT_12D = 0x12D,
    BH_WAVE_EVT_12E = 0x12E,
    BH_WAVE_EVT_12F = 0x12F,
    BH_WAVE_EVT_130 = 0x130,
    BH_WAVE_EVT_131 = 0x131,
    BH_WAVE_EVT_134 = 0x134,
    BH_WAVE_EVT_135 = 0x135,
    BH_WAVE_EVT_136 = 0x136,
    BH_WAVE_EVT_138 = 0x138,
    BH_WAVE_EVT_139 = 0x139,
    BH_WAVE_EVT_13A = 0x13A,
    BH_WAVE_EVT_13B = 0x13B,
    BH_WAVE_EVT_13C = 0x13C,
    BH_WAVE_EVT_13D = 0x13D,
    BH_WAVE_EVT_191 = 0x191,
    BH_WAVE_EVT_192 = 0x192,
    BH_WAVE_EVT_193 = 0x193,
    BH_WAVE_EVT_194 = 0x194,
    BH_WAVE_EVT_196 = 0x196,
    BH_WAVE_EVT_197 = 0x197,
    BH_WAVE_EVT_19B = 0x19B,
    BH_WAVE_EVT_19C = 0x19C,
    BH_WAVE_EVT_1F4 = 0x1F4,
    BH_WAVE_EVT_1FB = 0x1FB,
    BH_WAVE_EVT_258 = 0x258,
    BH_WAVE_EVT_259 = 0x259,
    BH_WAVE_EVT_25A = 0x25A,
    BH_WAVE_EVT_261 = 0x261,
    BH_WAVE_EVT_262 = 0x262,
    BH_WAVE_EVT_263 = 0x263,
    BH_WAVE_EVT_264 = 0x264,
    BH_WAVE_EVT_266 = 0x266,
    BH_WAVE_EVT_267 = 0x267,
    BH_WAVE_EVT_268 = 0x268,
    BH_WAVE_EVT_269 = 0x269,
    BH_WAVE_EVT_26A = 0x26A,
    BH_WAVE_EVT_26B = 0x26B,
    BH_WAVE_EVT_26C = 0x26C,
    BH_WAVE_EVT_273 = 0x273,
    BH_WAVE_EVT_274 = 0x274,
    BH_WAVE_EVT_275 = 0x275
} BhWaveActorSfxEvent;

/* Sound bank IDs emitted by WaveAnd_062. */
typedef enum BhWaveSfxId {
    BH_WAVE_SFX_010 = 0x010,
    BH_WAVE_SFX_01D = 0x01D,
    BH_WAVE_SFX_026 = 0x026,
    BH_WAVE_SFX_032 = 0x032,
    BH_WAVE_SFX_036 = 0x036,
    BH_WAVE_SFX_06A = 0x06A,
    BH_WAVE_SFX_07C = 0x07C,
    BH_WAVE_SFX_07D = 0x07D,
    BH_WAVE_SFX_07E = 0x07E,
    BH_WAVE_SFX_07F = 0x07F,
    BH_WAVE_SFX_08D = 0x08D,
    BH_WAVE_SFX_08E = 0x08E,
    BH_WAVE_SFX_0AB = 0x0AB,
    BH_WAVE_SFX_0AC = 0x0AC,
    BH_WAVE_SFX_0AE = 0x0AE,
    BH_WAVE_SFX_0AF = 0x0AF,
    BH_WAVE_SFX_0B0 = 0x0B0,
    BH_WAVE_SFX_0B1 = 0x0B1,
    BH_WAVE_SFX_0B2 = 0x0B2,
    BH_WAVE_SFX_0B3 = 0x0B3,
    BH_WAVE_SFX_0B4 = 0x0B4,
    BH_WAVE_SFX_0B5 = 0x0B5,
    BH_WAVE_SFX_0B6 = 0x0B6,
    BH_WAVE_SFX_0B7 = 0x0B7,
    BH_WAVE_SFX_0B8 = 0x0B8,
    BH_WAVE_SFX_0B9 = 0x0B9,
    BH_WAVE_SFX_0CC = 0x0CC,
    BH_WAVE_SFX_0DB = 0x0DB,
    BH_WAVE_SFX_0E6 = 0x0E6,
    BH_WAVE_SFX_0E8 = 0x0E8,
    BH_WAVE_SFX_0EE = 0x0EE,
    BH_WAVE_SFX_0F2 = 0x0F2,
    BH_WAVE_SFX_0F3 = 0x0F3,
    BH_WAVE_SFX_104 = 0x104,
    BH_WAVE_SFX_108 = 0x108,
    BH_WAVE_SFX_14B = 0x14B,
    BH_WAVE_SFX_151 = 0x151,
    BH_WAVE_SFX_152 = 0x152,
    BH_WAVE_SFX_17F = 0x17F,
    BH_WAVE_SFX_180 = 0x180,
    BH_WAVE_SFX_184 = 0x184,
    BH_WAVE_SFX_185 = 0x185,
    BH_WAVE_SFX_186 = 0x186,
    BH_WAVE_SFX_187 = 0x187
} BhWaveSfxId;

/* Pointer-to-address conversion union avoiding plain pointer casts. */
typedef union BhWaveDispatchAddrConv {
    uintptr_t addr;
    void *ptr;
} BhWaveDispatchAddrConv;

/* 28-byte sound ID lookup table copied from gGameData_0333. */
typedef struct BhWaveSoundTable14 {
    s16 ids[BH_WAVE_SOUND_TABLE_COUNT]; /* 0x00..0x1B: Sound IDs indexed by impact type */
} BhWaveSoundTable14;

/* 0x50-byte actor slot view in gBhState_0007. */
typedef struct BhWaveDispatchActor {
    s16 pos_x;                          /* 0x00: World X position */
    s16 pos_y;                          /* 0x02: World Y position */
    s16 pos_z;                          /* 0x04: World Z position */
    u8 data_06[0x0C];                   /* 0x06..0x11: Intermediate actor state bytes */
    s16 speed_12;                       /* 0x12: Signed forward speed / pitch scale input */
    u8 data_14[0x34];                   /* 0x14..0x47: Remaining intermediate actor fields */
    s16 slot_48;                        /* 0x48: Signed parameter scaling pitch in event 0x12E */
    u8 data_4A[6];                      /* 0x4A..0x4F: Trailing actor bytes */
} BhWaveDispatchActor;

/* Prefix of active sound node returned by Audio_Routine_014. */
typedef struct BhWaveDispatchSfxNode {
    u8 data_00[0x12];                   /* 0x00..0x11: Sound node header fields */
    s16 prev_pos_x;                     /* 0x12: Previous tracked world X position */
    s16 prev_pos_y;                     /* 0x14: Previous tracked world Y position */
    s16 prev_pos_z;                     /* 0x16: Previous tracked world Z position */
} BhWaveDispatchSfxNode;

/* Active player/vehicle view referenced by gBhState_0019 (0x1C bytes prefix). */
typedef struct BhWaveDispatchPlayerView {
    u8 data_00[0x1A];                   /* 0x00..0x19: Transform and actor fields */
    u8 vehicle_id;                      /* 0x1A: Active vehicle index (0 when on foot) */
    u8 data_1B;                         /* 0x1B: Trailing alignment byte */
} BhWaveDispatchPlayerView;

/* 0x70-byte vehicle weapon slot anchored at gArenaWork_0828 (+0x1C inside gArenaWork_0017). */
typedef struct BhWaveDispatchVehicleWeaponSlot {
    u32 primary_weapon_id;              /* 0x00: Vehicle primary weapon descriptor */
    u8 data_04[0x6C];                   /* 0x04..0x6F: Remaining archetype fields to next slot */
} BhWaveDispatchVehicleWeaponSlot;

#endif /* AI_WAVE_AND_BOSS_AI_DISPATCH_H */
