#ifndef AUDIO_VOICE_CHANNELS_HELPERS_H
#define AUDIO_VOICE_CHANNELS_HELPERS_H

#include "common.h"

#define BH_VOICE_CHANNEL_COUNT 2
#define BH_SEQ_SLOT_COUNT 16
#define BH_SEQ_VOLUME_MAX 0x7FFF
#define BH_SEQ_TICK_WRAP_MAX 0x7FFFFFFF
#define BH_FADE_STEP_DIVISOR 20.0f
#define BH_DEFAULT_FADE_FRAMES 60.0f
#define BH_DEFAULT_FADE_VOLUME 20.0f
#define BH_MODE_4_HOLD_FRAMES 0xFA

#define BH_TRACK_BAND_MIN 0x3B
#define BH_TRACK_BAND_ALT_A_START 0x3C
#define BH_TRACK_BAND_ALT_A_END 0x3E
#define BH_TRACK_BAND_ALT_B_START 0x46
#define BH_TRACK_BAND_ALT_B_END 0x4E

typedef enum BhAudioMode {
    BH_AUDIO_MODE_0 = 0,
    BH_AUDIO_MODE_1 = 1,
    BH_AUDIO_MODE_2 = 2,
    BH_AUDIO_MODE_3 = 3,
    BH_AUDIO_MODE_4 = 4,
    BH_AUDIO_MODE_5 = 5,
    BH_AUDIO_MODE_6 = 6,
    BH_AUDIO_MODE_7 = 7,
    BH_AUDIO_MODE_8 = 8,
    BH_AUDIO_MODE_9 = 9,
    BH_AUDIO_MODE_10 = 10,
    BH_AUDIO_MODE_11 = 11,
    BH_AUDIO_MODE_12 = 12,
    BH_AUDIO_MODE_13 = 13,
    BH_AUDIO_MODE_14 = 14,
    BH_AUDIO_MODE_15 = 15,
    BH_AUDIO_MODE_16 = 16
} BhAudioMode;

typedef struct BhSeqPlayerState {
    s32 slot_00[7]; /* Unidentified ALCSPlayer header fields */
    s32 cur_ticks;  /* Monotonic sequence player tick counter at +0x1C */
    s32 slot_20[3]; /* Unidentified fields between +0x20 and +0x2B */
    s32 play_state; /* Active playback state returned by BhAudio_GetChannelMetric at +0x2C */
} BhSeqPlayerState;

typedef struct BhActiveSoundNode {
    s16 sound_id;
    s16 priority;
    s16 pool_index;
    s16 voice_id;
    s32 active_state;
    s16 slot_0C;
    s8 slot_0E;
    s8 slot_0F;
    s16 handle_id;
    s16 slot_12[7];
    s16 volume;
    s8 pan;
    s8 slot_23;
    f32 pitch;
    s32 slot_28;
    s32 slot_2C;
    struct BhActiveSoundNode *prev;
    struct BhActiveSoundNode *next;
} BhActiveSoundNode;

typedef struct BhSoundRequest {
    s16 sound_id;
    s16 priority;
    s16 flags;
    s16 voice_id;
    s32 slot_08;
    s16 slot_0C;
    s8 slot_0E;
    s8 slot_0F;
    s16 slot_10[12];
    s32 slot_28[4];
} BhSoundRequest;

typedef struct BhSeqChannelFadeState {
    s8 active[BH_VOICE_CHANNEL_COUNT];
    s8 slot_02[2];
    f32 timer[BH_VOICE_CHANNEL_COUNT];
    f32 duration[BH_VOICE_CHANNEL_COUNT];
    f32 end_level[BH_VOICE_CHANNEL_COUNT];
    f32 delta_level[BH_VOICE_CHANNEL_COUNT];
} BhSeqChannelFadeState;

typedef struct BhGlobalAudioFadeState {
    s8 active;
    s8 slot_01[3];
    f32 timer;
    f32 duration;
    f32 end_level;
    f32 delta_level;
    f32 sfx_master_scale;
    f32 seq_master_scale;
} BhGlobalAudioFadeState;

typedef union BhOpaqueWord {
    uintptr_t raw_int;
    void *ptr;
} BhOpaqueWord;

typedef s32 (*BhChannelMetricFn)(s8 channel);
typedef void (*BhSeqSetVolFn)(void *seq_player, s16 volume);
typedef void (*BhSndStopFn)(void *snd_player);
typedef void (*BhSeqSetChlVolFn)(void *seq_player, u8 midi_channel, u8 volume);

#endif /* AUDIO_VOICE_CHANNELS_HELPERS_H */
