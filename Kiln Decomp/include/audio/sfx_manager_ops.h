#ifndef AUDIO_SFX_MANAGER_OPS_H
#define AUDIO_SFX_MANAGER_OPS_H

#include "common.h"

/*
 * Audio mode identifiers passed to Audio_Routine_073 and stored in gBhConst_0065.
 * Mode 5 corresponds to explicit music track selection via Audio_SetMusicTrack.
 */
typedef enum AudioModeId {
    AUDIO_MODE_NONE = -1,
    AUDIO_MODE_00 = 0,
    AUDIO_MODE_01 = 1,
    AUDIO_MODE_03 = 3,
    AUDIO_MODE_04 = 4,
    AUDIO_MODE_MUSIC = 5,
    AUDIO_MODE_08 = 8,
    AUDIO_MODE_09 = 9,
    AUDIO_MODE_10 = 10,
    AUDIO_MODE_11 = 11,
    AUDIO_MODE_12 = 12
} AudioModeId;

/* Bank selector value in gBhConst_0048 and offset for the alternate track bank. */
#define AUDIO_BANK_PRIMARY 1U
#define AUDIO_ALT_BANK_OFFSET 0x10

/* Primary track base IDs dispatched per audio mode (alternate bank adds 0x10). */
#define AUDIO_TRACK_MODE_11_BASE 0x3E
#define AUDIO_TRACK_MODE_12_BASE 0x3F
#define AUDIO_TRACK_MODE_01_BASE 0x40
#define AUDIO_TRACK_MODE_00_BASE 0x41
#define AUDIO_TRACK_MODE_08_BASE 0x42
#define AUDIO_TRACK_MODE_09_BASE 0x43
#define AUDIO_TRACK_MODE_10_BASE 0x44
#define AUDIO_TRACK_MODE_04_BASE 0x46

/* Cyclic track rotation table lengths and offsets for modes 3 and 4. */
#define AUDIO_ROTATION_026_COUNT 15
#define AUDIO_ROTATION_027_COUNT 16
#define AUDIO_ROTATION_027_TRACK_OFFSET 0x0F

/* Music sequence index offsets used by Audio_SetMusicTrack. */
#define AUDIO_MUSIC_DEFAULT_BASE 0x24
#define AUDIO_MUSIC_EXPLICIT_BASE 0x29

#endif /* AUDIO_SFX_MANAGER_OPS_H */
