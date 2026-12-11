#ifndef AUDIO_VOICE_CHANNELS_CORE_H
#define AUDIO_VOICE_CHANNELS_CORE_H

#include "common.h"

/* Voice channel state, sound request, and audio table definitions. */

#define BH_AUDIO_VOICE_NONE          (-1)
#define BH_AUDIO_VOICE_STOPPED       (-2)
#define BH_AUDIO_SOUND_NONE          (-1)
#define BH_AUDIO_SOUND_REMAP_SRC     0xC6
#define BH_AUDIO_SOUND_REMAP_DST     0xCD
#define BH_AUDIO_ALIAS_TABLE_LIMIT   0x74
#define BH_AUDIO_PAN_CENTER          0x40
#define BH_AUDIO_VOLUME_BASE_OFFSET  0x2FFF
#define BH_AUDIO_VOLUME_MAX          0x7FFF
#define BH_AUDIO_VOLUME_SCALE_DIV    200.0f
#define BH_AUDIO_PLAYER_STATE_PLAYING 1
#define BH_AUDIO_CHANNEL_LOCKED      1

typedef struct BhAudioVoiceNode {
    s16 sound_id;
    s16 priority;
    s16 slot_04;                    /* Channel slot preserved by queue insertion */
    s16 voice_id;                   /* Assigned hardware voice (-1 unassigned, -2 stopped) */
    s32 active_flag;                /* 1 when voice playback is active */
    s16 state_0C;                   /* Channel state flags */
    s8 flag_0E;                     /* Initialized to -1 on enqueue */
    s8 data_0F;                     /* Reserved channel counter byte */
    s16 handle_id;                  /* Unique handle assigned on enqueue */
    u8 data_12[0x0E];               /* Channel playback parameters */
    s16 volume;                     /* Target channel volume */
    s8 pan;                         /* Target stereo pan (0x40 center) */
    u8 data_23;                     /* Alignment byte after pan */
    f32 pitch;                      /* Playback pitch ratio */
    u32 data_28;                    /* Channel playback metadata */
    s32 timer_2C;                   /* Owner tag or timer cleared on stop */
    struct BhAudioVoiceNode *prev;  /* Previous node in active voice list */
    struct BhAudioVoiceNode *next;  /* Next node in active voice list */
} BhAudioVoiceNode;

typedef union BhAudioVoicePacket {
    BhAudioVoiceNode node;
    s32 words[14];
} BhAudioVoicePacket;

typedef union BhAudioOpaqueValue {
    void *ptr;
    u32 u32_val;
    s32 s32_val;
} BhAudioOpaqueValue;

typedef struct BhAudioConfig {
    s8 sfx_muted;
    u8 data_01[0x13];               /* Audio configuration flags before volume scale */
    f32 sfx_volume_scale;           /* Multiplier applied to sound effect volume */
} BhAudioConfig;

typedef struct BhAudioSfxVolumeTable {
    s16 volumes[402];
} BhAudioSfxVolumeTable;

typedef struct BhAudioSfxPriorityTable {
    u8 priorities[232];
} BhAudioSfxPriorityTable;

typedef struct BhAudioSfxPitchBlock {
    u8 data_000[0x648];             /* Distance attenuation table before pitch table */
    f32 pitch_table[272];
} BhAudioSfxPitchBlock;

typedef struct BhAudioSfxAliasTable {
    s16 sound_ids[BH_AUDIO_ALIAS_TABLE_LIMIT];
} BhAudioSfxAliasTable;

typedef struct BhAudioVoiceTracker {
    s16 current_voice_id;
    s16 data_02;                    /* Adjacent halfword in tracker block */
} BhAudioVoiceTracker;

typedef struct BhAudioChannelLockTable {
    s32 locked[32];
} BhAudioChannelLockTable;

typedef s32 (*BhAlSdkStopFn)(void *sndp);
typedef s32 (*BhAlSdkPitchFn)(void *sndp, f64 pitch);
typedef s32 (*BhAlSdkPanFn)(void *sndp, s32 pan);

#endif /* AUDIO_VOICE_CHANNELS_CORE_H */
