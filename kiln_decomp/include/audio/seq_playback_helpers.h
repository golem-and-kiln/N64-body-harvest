#ifndef AUDIO_SEQ_PLAYBACK_HELPERS_H
#define AUDIO_SEQ_PLAYBACK_HELPERS_H

#include "common.h"

/* Sound-effect table sizes and sentinel IDs. */
#define BH_SFX_TABLE_COUNT         402
#define BH_SFX_ID_NONE             (-1)
#define BH_SFX_ID_ENGINE_ALT       0x0027
#define BH_SFX_ID_SUPPRESS_ERA3    0x005E
#define BH_SFX_ID_ALT_TRIGGER      0x0096
#define BH_SFX_ID_RANGE_BOOST_B3   0x00B3
#define BH_SFX_ID_PITCH_BOOST_E8   0x00E8
#define BH_SFX_ID_ENGINE_SUB_170   0x0170
#define BH_SFX_ID_RANGE_BOOST_17F  0x017F
#define BH_SFX_ID_SPECIAL_3E7      0x03E7

/* Vehicle audio lookup table dimensions (21 vehicle entries per era). */
#define BH_VEH_AUDIO_PER_ERA       21
#define BH_VEH_FLAG_SPEED_PITCH    0x00400000U
#define BH_VEH_ALT_DIST_SCALE      100
#define BH_VEH_ALT_MAX_PARAM       20

/* Audio state, era, and volume/pan ramp constants. */
#define BH_AUDIO_SFX_STATE_ACTIVE  1
#define BH_AUDIO_VOICE_PENDING     (-1)
#define BH_AUDIO_LIFE_DEFAULT      0x0F
#define BH_AUDIO_LIFE_ONESHOT      (-1)
#define BH_AUDIO_PAN_CENTER_MAX    0x4000
#define BH_AUDIO_PAN_MAX_VALID     0x7F
#define BH_AUDIO_PAN_STEP          10
#define BH_AUDIO_VOL_MAX           0x7FFF
#define BH_AUDIO_VOL_STEP          0x0100
#define BH_AUDIO_VOL_OVERRIDE_HIGH 0x7FFF
#define BH_AUDIO_VOL_OVERRIDE_MED  0x5FFF
#define BH_AUDIO_VOL_OVERRIDE_LOW  0x3FFF
#define BH_AUDIO_PRI_OVERRIDE_E8   0x7D
#define BH_AUDIO_TEMPO_BASE        0x81A57
#define BH_AUDIO_TEMPO_STEP        0x4E20

/* Engine pitch calculation modes stored in BhVehicleAudioWork.engine_pitch_mode. */
typedef enum BhEnginePitchMode {
    BH_ENGINE_PITCH_DIRECT = 0,
    BH_ENGINE_PITCH_DIV_24382 = 1,
    BH_ENGINE_PITCH_LERP_9753 = 3,
    BH_ENGINE_PITCH_DIV_25 = 5,
    BH_ENGINE_PITCH_LERP_4500 = 7
} BhEnginePitchMode;

/* Union for converting integer-stored global addresses to pointers without pointer casts. */
typedef union BhAddrPtr {
    uintptr_t addr;
    void *ptr;
} BhAddrPtr;

/* Union for passing 32-bit float bits to register-arg SDK audio routines. */
typedef union BhFloatBits {
    f32 f;
    u32 bits;
} BhFloatBits;

/* Actor/vehicle entity fields used by engine and spatial SFX helpers. */
typedef struct BhAudioActor {
    s16 pos_x;              /* 0x00: World X position (fixed 1/4 units) */
    s16 pos_y;              /* 0x02: World Y position (fixed 1/4 units) */
    s16 pos_z;              /* 0x04: World Z position (fixed 1/4 units) */
    u8 data_06[12];         /* 0x06: Actor header fields */
    s16 state_param;        /* 0x12: Mode/sequence timing parameter */
    u8 data_14[6];          /* 0x14: Actor flags and indices */
    u8 vehicle_index;       /* 0x1A: Vehicle/craft type index */
    u8 data_1B[21];         /* 0x1B: Physics and render state */
    f32 vel_x;              /* 0x30: Velocity X component */
    f32 vel_y;              /* 0x34: Velocity Y component */
    f32 vel_z;              /* 0x38: Velocity Z component */
    s16 engine_active;      /* 0x3C: Nonzero when engine audio is active */
    s16 data_3E;            /* 0x3E: Trailing halfword slot */
} BhAudioActor;

/* Per-vehicle runtime audio control block (0x70 bytes per entry). */
typedef struct BhVehicleAudioWork {
    u8 data_00[0x4C];       /* 0x00: Vehicle dynamics state */
    u32 flags;              /* 0x4C: Vehicle status bitmask */
    u8 data_50[8];          /* 0x50: Auxiliary vehicle parameters */
    u8 engine_pitch_mode;   /* 0x58: Engine pitch scaling mode */
    u8 data_59[0x17];       /* 0x59: Remaining vehicle work state */
} BhVehicleAudioWork;

/* Per-era, per-vehicle static engine audio entry (0x18 bytes). */
typedef struct BhVehicleSfxEntry {
    s16 engine_sfx_id;      /* 0x00: Primary engine SFX ID, or -1 */
    s16 aux_sfx_id;         /* 0x02: Auxiliary SFX ID, or -1 */
    s16 alt_sfx_id;         /* 0x04: Secondary SFX ID, or -1 */
    s16 reserved_06;        /* 0x06: Alignment slot */
    f32 min_pitch;          /* 0x08: Minimum clamped engine pitch */
    f32 max_pitch;          /* 0x0C: Maximum clamped engine pitch */
    f32 pitch_offset;       /* 0x10: Base pitch offset */
    f32 pitch_scale;        /* 0x14: Throttle-to-pitch scale factor */
} BhVehicleSfxEntry;

/* Listener world coordinates stored immediately after gBhState_0416. */
typedef struct BhListenerState {
    s16 mode;               /* 0x00: Listener mode flag */
    s16 reserved_02;        /* 0x02: Alignment slot */
    f32 pos_x;              /* 0x04: Listener X coordinate */
    f32 pos_y;              /* 0x08: Listener Y coordinate */
    f32 pos_z;              /* 0x0C: Listener Z coordinate */
} BhListenerState;

/* Global SFX ducking and master volume scaling block starting at gBhConst_0089. */
typedef struct BhAudioDuckState {
    s8 duck_active;         /* 0x00: Nonzero (1) when ducking formula is active */
    u8 reserved_01[3];      /* 0x01: Alignment padding */
    f32 scale_base;         /* 0x04: Ducking numerator base factor */
    f32 scale_denom;        /* 0x08: Ducking divisor */
    f32 scale_min;          /* 0x0C: Ducking minimum linear term */
    f32 scale_delta;        /* 0x10: Ducking delta numerator term */
    f32 master_vol;         /* 0x14: Global SFX volume multiplier */
} BhAudioDuckState;

/* Contiguous SFX max-distance and default-pitch tables starting at gBhConst_0094. */
typedef struct BhSfxTables {
    f32 max_distance[BH_SFX_TABLE_COUNT];   /* 0x000: Maximum audible distance per SFX ID */
    f32 default_pitch[BH_SFX_TABLE_COUNT];  /* 0x648: Default playback pitch per SFX ID */
} BhSfxTables;

/* Sequence tempo timer target reachable through gBhState_0349. */
typedef struct BhAudioBankTimer {
    s32 slot_00;            /* 0x00: Timer header word */
    s32 tempo_value;        /* 0x04: Adjusted tempo/delay value */
} BhAudioBankTimer;

/* Sequence reference entry inside the active bank context. */
typedef struct BhAudioSeqRef {
    u8 data_00[0x10];               /* 0x00: Sequence header fields */
    BhAudioBankTimer **timer_ref;   /* 0x10: Pointer to active tempo timer pointer */
} BhAudioSeqRef;

/* Top-level audio bank context pointed to by gBhState_0349. */
typedef struct BhAudioBankCtx {
    u8 data_00[0x264];      /* 0x000: Bank state and tables */
    BhAudioSeqRef *seq_ref; /* 0x264: Active sequence reference */
} BhAudioBankCtx;

/* Audio manager context pointed to by gBhState_0338. */
typedef struct BhAudioManagerCtx {
    u8 data_00[0x1C];       /* 0x00: Manager state fields */
    s32 current_ticks;      /* 0x1C: Current audio tick counter */
} BhAudioManagerCtx;

/* Active sound-effect voice queue slot (0x38 bytes). */
typedef struct BhSeqVoiceSlot {
    u16 sound_id;                   /* 0x00: Sound effect ID */
    s16 priority;                   /* 0x02: Queue priority */
    s16 slot_index;                 /* 0x04: Pool slot index */
    s16 voice_id;                   /* 0x06: Sequence/voice slot index, or -1 */
    s32 state;                      /* 0x08: Playback state */
    s16 pending_ticks;              /* 0x0C: Pending retry counter */
    s8 life_counter;                /* 0x0E: Remaining active frames, or -1 */
    s8 trigger_count;               /* 0x0F: Re-trigger counter */
    s16 handle_id;                  /* 0x10: Sound instance handle */
    s16 pad_12;                     /* 0x12: Unused auxiliary halfword */
    s32 pad_14;                     /* 0x14: Unused auxiliary word */
    s16 pan_angle;                  /* 0x18: Raw stereo angle */
    s16 pad_1a;                     /* 0x1A: Unused auxiliary halfword */
    f32 distance;                   /* 0x1C: Distance to listener */
    s16 volume;                     /* 0x20: Channel volume */
    u8 pan;                         /* 0x22: Channel stereo pan (0..127) */
    u8 pad_23;                      /* 0x23: Alignment byte */
    f32 pitch;                      /* 0x24: Playback pitch multiplier */
    s32 timestamp;                  /* 0x28: Creation audio tick */
    void *owner;                    /* 0x2C: Owning actor or vehicle work pointer */
    struct BhSeqVoiceSlot *prev;    /* 0x30: Previous queue node */
    struct BhSeqVoiceSlot *next;    /* 0x34: Next queue node */
} BhSeqVoiceSlot;

#endif /* AUDIO_SEQ_PLAYBACK_HELPERS_H */
