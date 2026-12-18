#ifndef AUDIO_SEQ_PLAYBACK_CORE_H
#define AUDIO_SEQ_PLAYBACK_CORE_H

#include "common.h"

/* Sound playback states and special voice slot markers. */
enum BhSoundState {
    BH_SND_STATE_IDLE    = 0,
    BH_SND_STATE_PLAYING = 1,
    BH_SND_STATE_STARTED = 9
};

enum BhVoiceSlot {
    BH_VOICE_DELETE  = -2,
    BH_VOICE_PENDING = -1
};

/* Special sound effect IDs handled in sequence playback core. */
enum BhSpecialSfxId {
    BH_SFX_LOW_HEALTH_BEEP = 0x35,
    BH_SFX_FOOTSTEP_WATER  = 0x96,
    BH_SFX_FOOTSTEP_GROUND = 0x97,
    BH_SFX_ENGINE_PITCH    = 0xC4,
    BH_SFX_RANDOM_PITCH_D3 = 0xD3,
    BH_SFX_REVERB_EB       = 0xEB
};

#define BH_MAX_MUSIC_CHANNELS 2
#define BH_MAX_SEQ_CHANNELS   4
#define BH_MAX_SFX_PENDING_TICKS 0x10
#define BH_SFX_DEFAULT_PAN    0x40
#define BH_SFX_REVERB_MIX     0x50

typedef union BhOpaqueHandle {
    uintptr_t addr;
    void *ptr;
} BhOpaqueHandle;

/* Linked-list node for queued/active SFX voices (0x38 bytes on N64). */
typedef struct BhSoundNode {
    u16 sound_id;
    s16 priority;
    s16 slot_index;
    s16 voice_id;
    s32 state;
    s16 wait_frames;
    s8 countdown;
    s8 active_flag;
    s16 handle;
    s16 reserved_12;
    s32 reserved_14[3];
    s16 volume;
    u8 pan;
    u8 reserved_23;
    f32 pitch;
    s32 timestamp;
    void *owner;
    struct BhSoundNode *prev;
    struct BhSoundNode *next;
} BhSoundNode;

typedef struct BhSoundNodeHeadWords {
    s32 w[4];
} BhSoundNodeHeadWords;

typedef struct BhSoundBankEntry {
    s32 reserved_00[4];
    void *sound_data;
} BhSoundBankEntry;

typedef struct BhSoundBankTable {
    s32 reserved_00[3];
    BhSoundBankEntry *entries[1];
} BhSoundBankTable;

typedef struct BhMusicPlayer {
    s32 reserved_00[7];
    s32 timestamp;
    s32 reserved_20[3];
    s32 active_seq;
} BhMusicPlayer;

typedef struct BhPlayerSpatialState {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    s16 reserved_06[10];
    u8 vehicle_type;
} BhPlayerSpatialState;

typedef struct BhListenerPositionBlock {
    s16 header_00[2];
    f32 x;
    f32 y;
    f32 z;
} BhListenerPositionBlock;

typedef struct BhHalfwordSlot {
    s16 value;
} BhHalfwordSlot;

typedef struct BhWordSlot {
    s32 value;
} BhWordSlot;

typedef struct BhMusicFadeBlock {
    s8 active[4];
    f32 timer[2];
    f32 duration[2];
    f32 base[2];
    f32 step[2];
} BhMusicFadeBlock;

typedef struct BhSfxDuckingBlock {
    s8 active;
    s8 reserved_01[3];
    f32 scale_04;
    f32 denom_08;
    f32 base_0c;
    f32 gain_10;
    f32 master_scale;
} BhSfxDuckingBlock;

typedef struct BhSurfacePitchBlock {
    u8 priority_tail[0xAC];
    f32 surface_pitch[29];
} BhSurfacePitchBlock;

typedef struct BhSfxConfigTables {
    f32 max_dist[402];
    f32 default_pitch[272];
} BhSfxConfigTables;

typedef struct BhEraSoundTable {
    s16 rows[16][16];
} BhEraSoundTable;

typedef struct BhVehicleHornEntry {
    s16 sound_id;
    s16 reserved_02[11];
} BhVehicleHornEntry;

typedef struct BhVehicleHornTable {
    BhVehicleHornEntry eras[8][21];
} BhVehicleHornTable;

#endif /* AUDIO_SEQ_PLAYBACK_CORE_H */
