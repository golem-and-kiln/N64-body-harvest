#ifndef AUDIO_SFX_MANAGER_CORE_H
#define AUDIO_SFX_MANAGER_CORE_H

#include "common.h"

/* Segment IDs dispatched by Audio_Routine_001 for audio address translation. */
typedef enum BhAudioSegId {
    BH_AUDIO_SEG_CODE_MAIN = 0x01,
    BH_AUDIO_SEG_SFX_DATA  = 0x05,
    BH_AUDIO_SEG_BANK_ALT  = 0x0F
} BhAudioSegId;

/* Pool and voice slot sentinel values used by the SFX manager. */
#define BH_SFX_MAX_CHANNELS       16
#define BH_SFX_RESET_ALL          (-1)
#define BH_SFX_SLOT_USED          (-1)
#define BH_SFX_VOICE_PENDING      (-1)
#define BH_SFX_VOICE_DELETE       (-2)

/* Sound ID scan ranges and timing windows. */
#define BH_SFX_SCAN_009_MIN       0x0082U
#define BH_SFX_SCAN_009_MAX       0x0086U
#define BH_SFX_SCAN_010_MIN       0x000AU
#define BH_SFX_SCAN_010_MAX       0x0033U
#define BH_SFX_SCAN_012_MIN       0x00FAU
#define BH_SFX_SCAN_012_MAX       0x0109U
#define BH_SFX_RECENT_WINDOW      0x00030D40

/* Active sound-effect queue node (0x38 bytes on N64). */
typedef struct BhSfxEntry {
    u16 sound_id;               /* 0x00: Sound effect ID */
    s16 priority;               /* 0x02: Playback priority (higher sorts toward head) */
    s16 slot_index;             /* 0x04: Pool slot index (0..15) */
    s16 voice_id;               /* 0x06: Allocated hardware voice slot, or -1/-2 */
    s16 state;                  /* 0x08: Playback state */
    s16 field_0A;               /* 0x0A: Unidentified halfword slot */
    s16 pending_ticks;          /* 0x0C: Pending retry tick counter */
    s8 life_counter;            /* 0x0E: Remaining active frame count, or -1 */
    s8 mode_0F;                 /* 0x0F: Unidentified byte flag */
    s16 handle_id;              /* 0x10: Monotonic sound instance handle */
    s16 field_12;               /* 0x12: Unidentified halfword slot */
    s32 field_14;               /* 0x14: Unidentified word slot */
    s32 field_18;               /* 0x18: Unidentified word slot */
    s32 field_1C;               /* 0x1C: Unidentified word slot */
    s16 volume;                 /* 0x20: Channel volume */
    s8 pan;                     /* 0x22: Channel stereo pan */
    s8 field_23;                /* 0x23: Unidentified byte slot */
    f32 pitch;                  /* 0x24: Playback pitch multiplier */
    s32 timestamp;              /* 0x28: Audio tick timestamp when queued */
    void *owner;                /* 0x2C: Owning actor or object pointer */
    struct BhSfxEntry *prev;    /* 0x30: Previous node in active doubly-linked list */
    struct BhSfxEntry *next;    /* 0x34: Next node in active doubly-linked list */
} BhSfxEntry;

#endif /* AUDIO_SFX_MANAGER_CORE_H */
