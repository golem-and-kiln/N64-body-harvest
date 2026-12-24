#ifndef AUDIO_VOICE_CHANNELS_OPS_H
#define AUDIO_VOICE_CHANNELS_OPS_H

#include "common.h"

/* Global SFX/sequence fade state, channel fade ramps, and SFX volume presets. */

#define BH_VOICE_CHANNEL_COUNT      2
#define BH_SFX_VOLUME_PRESET_COUNT  4
#define BH_FADE_LEVEL_DIVISOR       20.0f
#define BH_AUDIO_FADE_INACTIVE      0
#define BH_AUDIO_FADE_ACTIVE        1
#define BH_AUDIO_CHANNEL_ACTIVE     1

typedef struct VoiceChannelsOpsBhSeqChannelFadeState {
    s8 active[BH_VOICE_CHANNEL_COUNT];
    u8 slot_02[2];
    f32 timer[BH_VOICE_CHANNEL_COUNT];
    f32 duration[BH_VOICE_CHANNEL_COUNT];
    f32 end_level[BH_VOICE_CHANNEL_COUNT];
    f32 delta_level[BH_VOICE_CHANNEL_COUNT];
} VoiceChannelsOpsBhSeqChannelFadeState;

typedef struct VoiceChannelsOpsBhGlobalAudioFadeState {
    s8 active;
    u8 slot_01[3];
    f32 timer;
    f32 duration;
    f32 end_level;
    f32 delta_level;
    f32 sfx_master_scale;
    f32 seq_master_scale;
} VoiceChannelsOpsBhGlobalAudioFadeState;

typedef struct BhSfxVolumePresets {
    f32 levels[BH_SFX_VOLUME_PRESET_COUNT];
} BhSfxVolumePresets;

typedef struct VoiceChannelsOpsBhAudioVoiceNode {
    s16 sound_id;
    s16 priority;
    s16 slot_index;
    s16 voice_id;
    s32 active_state;
    u8 data_0C[0x14];
    s16 volume;
    s8 pan;
    u8 slot_23;
    f32 pitch;
    s32 timestamp;
    void *owner;
    struct VoiceChannelsOpsBhAudioVoiceNode *prev;
    struct VoiceChannelsOpsBhAudioVoiceNode *next;
} VoiceChannelsOpsBhAudioVoiceNode;

typedef union BhOpaqueWord {
    uintptr_t raw_int;
    void *ptr;
} BhOpaqueWord;

typedef void (*BhSeqSetVolFn)(void *seq_player, s16 volume);

#endif /* AUDIO_VOICE_CHANNELS_OPS_H */
