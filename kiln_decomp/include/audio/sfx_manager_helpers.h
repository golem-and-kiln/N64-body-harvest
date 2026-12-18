#ifndef AUDIO_SFX_MANAGER_HELPERS_H
#define AUDIO_SFX_MANAGER_HELPERS_H

#include "common.h"

/* Audio subsystem constants, heap/buffer sizes, and track mode identifiers. */
#define BH_AUDIO_HEAP_SIZE          0x46500U
#define BH_AUDIO_SAMPLE_RATE        0x7D00U
#define BH_AUDIO_THREAD_PRI         0x0A
#define BH_AUDIO_SYNTH_VVOICES      0x50
#define BH_AUDIO_SYNTH_PVOICES      0x18
#define BH_AUDIO_SYNTH_UPDATES      0x200
#define BH_AUDIO_FX_CUSTOM          6

#define BH_AUDIO_SEQ_PLAYER_COUNT   2
#define BH_AUDIO_SEQP_VOICES        0x40
#define BH_AUDIO_SEQP_EVENTS        0x80
#define BH_AUDIO_SEQP_CHANNELS      0x10
#define BH_AUDIO_SEQP_DEBUG_FLAGS   7
#define BH_AUDIO_SEQP_STRUCT_SIZE   0x7C
#define BH_AUDIO_SEQ_STATE_SIZE     0xF8

#define BH_AUDIO_SNDP_MAX_SOUNDS    0x10
#define BH_AUDIO_SNDP_MAX_EVENTS    0x80
#define BH_AUDIO_SNDP_STRUCT_SIZE   0x54

#define BH_AUDIO_SFX_POOL_COUNT     16
#define BH_AUDIO_SFX_ENTRY_SIZE     0x38
#define BH_AUDIO_SEQ_FILE_HDR_SIZE  4
#define BH_AUDIO_SEQ_HDR_DMA_SIZE   8

#define BH_AUDIO_DEFAULT_STATE_0165 6
#define BH_AUDIO_DEFAULT_STATE_0166 8
#define BH_AUDIO_FX_PARAM_WORDS     0x42

#define BH_AUDIO_VOICE_PENDING      (-1)
#define BH_AUDIO_VOICE_DELETE       (-2)
#define BH_AUDIO_RESET_ALL_SLOTS    (-1)

/* Sequence track dispatch modes and track ID offsets. */
typedef enum BhAudioTrackDispatchMode {
    BH_AUDIO_TRACK_MODE_2     = 2,
    BH_AUDIO_TRACK_MODE_MUSIC = 5
} BhAudioTrackDispatchMode;

#define BH_AUDIO_BANK_PRIMARY           1U
#define BH_AUDIO_TRACK_22_ZERO_ID       0x3C
#define BH_AUDIO_TRACK_22_ALT_ID        0x3D
#define BH_AUDIO_TRACK_22_CASE_THREE    3
#define BH_AUDIO_TRACK_22_FALLBACK_BASE 0x46
#define BH_AUDIO_TRACK_23_BASE          0x3B

/* Pointer/integer conversion union for global handles without plain pointer casts. */
typedef union BhSfxOpaqueHandle {
    uintptr_t addr;
    void *ptr;
} BhSfxOpaqueHandle;

/* Active sound-effect queue node (0x38 bytes on N64). */
typedef struct BhSfxHelperNode {
    u16 sound_id;                   /* 0x00: Sound effect ID */
    s16 priority;                   /* 0x02: Playback priority */
    s16 slot_index;                 /* 0x04: Pool slot index (0..15) */
    s16 voice_id;                   /* 0x06: Allocated hardware voice slot, or -1/-2 */
    s32 state;                      /* 0x08: Playback state */
    s16 pending_ticks;              /* 0x0C: Pending retry tick counter */
    s8 life_counter;                /* 0x0E: Remaining active frame count, or -1 */
    s8 mode_flags;                  /* 0x0F: Channel mode byte */
    s16 handle_id;                  /* 0x10: Monotonic sound instance handle */
    s16 slot_12;                    /* 0x12: Auxiliary halfword slot */
    s32 data_14[3];                 /* 0x14: Auxiliary channel parameters */
    s16 volume;                     /* 0x20: Channel volume */
    s8 pan;                         /* 0x22: Channel stereo pan */
    s8 slot_23;                     /* 0x23: Alignment byte */
    f32 pitch;                      /* 0x24: Playback pitch multiplier */
    s32 timestamp;                  /* 0x28: Audio tick timestamp */
    void *owner;                    /* 0x2C: Owning actor or object pointer */
    struct BhSfxHelperNode *prev;   /* 0x30: Previous node in active doubly-linked list */
    struct BhSfxHelperNode *next;   /* 0x34: Next node in active doubly-linked list */
} BhSfxHelperNode;

/* Sequence bank file directory entry (8 bytes). */
typedef struct BhAudioSeqFileEntry {
    s32 *rom_offset;                /* 0x00: Sequence ROM offset/address */
    s32 length;                     /* 0x04: Sequence data length in bytes */
} BhAudioSeqFileEntry;

/* Sequence bank header and entry table (ALSeqFile layout). */
typedef struct BhAudioSeqFile {
    s16 revision;                   /* 0x00: File format revision */
    s16 seq_count;                  /* 0x02: Number of sequences in directory */
    BhAudioSeqFileEntry entries[1]; /* 0x04: Sequence directory entries */
} BhAudioSeqFile;

/* Instrument bank file header initialized by alSeqFileNew. */
typedef struct BhAudioBankFile {
    s16 revision;                   /* 0x00: Bank format revision */
    s16 bank_count;                 /* 0x02: Number of banks */
    u32 bank_table;                 /* 0x04: Primary bank handle stored to gBhState_0349 */
    s32 bank_data;                  /* 0x08: Secondary bank handle stored to gBhState_0350 */
} BhAudioBankFile;

/* Custom audio reverb/FX configuration block (0x108 bytes). */
typedef struct BhAudioFxParams {
    s32 words[BH_AUDIO_FX_PARAM_WORDS]; /* 0x000: FX tap and delay parameter table */
} BhAudioFxParams;

/* Synthesizer initialization configuration passed to Boot_InitMainWork. */
typedef struct BhAudioSynthInitConfig {
    s32 max_v_voices;               /* 0x00: Maximum virtual voices */
    s32 max_p_voices;               /* 0x04: Maximum physical voices */
    s32 max_updates;                /* 0x08: Maximum synthesizer updates */
    s32 max_fx_busses;              /* 0x0C: Maximum FX busses */
    void *dma_proc;                 /* 0x10: DMA callback slot */
    void *heap;                     /* 0x14: Audio heap pointer */
    s32 output_rate;                /* 0x18: Hardware AI sample rate */
    s8 fx_type;                     /* 0x1C: Selected FX preset ID */
    u8 slot_1D[3];                  /* 0x1D: Alignment bytes */
    void *params;                   /* 0x20: Custom FX parameter table pointer */
} BhAudioSynthInitConfig;

/* Sequence player initialization configuration (0x1C bytes). */
typedef struct BhAudioSeqpConfig {
    s32 max_voices;                 /* 0x00: Maximum virtual voices */
    s32 max_events;                 /* 0x04: Maximum event queue entries */
    u8 max_channels;                /* 0x08: Maximum MIDI channels */
    u8 debug_flags;                 /* 0x09: Debug/flag mask */
    u8 slot_0A[2];                  /* 0x0A: Alignment bytes */
    void *heap;                     /* 0x0C: Audio heap pointer */
    void *init_osc;                 /* 0x10: Oscillator init callback */
    void *update_osc;               /* 0x14: Oscillator update callback */
    void *stop_osc;                 /* 0x18: Oscillator stop callback */
} BhAudioSeqpConfig;

/* Sound player initialization configuration (0x0C bytes). */
typedef struct BhAudioSndpConfig {
    s32 max_sounds;                 /* 0x00: Maximum concurrent sounds */
    s32 max_events;                 /* 0x04: Maximum sound events */
    void *heap;                     /* 0x08: Audio heap pointer */
} BhAudioSndpConfig;

/* Sequence player runtime state (partial layout through active_seq at 0x2C). */
typedef struct BhAudioSeqPlayer {
    u8 data_00[0x2C];               /* 0x00: Internal player state */
    s32 active_seq;                 /* 0x2C: Active sequence handle, or 0 when idle */
} BhAudioSeqPlayer;

/* Per-channel sequence fade state starting at gBhConst_0088. */
typedef struct BhAudioChanFade {
    s8 active[4];                   /* 0x00: Nonzero when channel fade is active */
    f32 timer[2];                   /* 0x04: Fade elapsed/remaining timer */
    f32 duration[2];                /* 0x0C: Total fade duration */
    f32 end_level[2];               /* 0x14: Target volume scale */
    f32 delta_level[2];             /* 0x1C: Delta volume scale */
} BhAudioChanFade;

/* Global audio ducking and master volume scale block starting at gBhConst_0089. */
typedef struct BhAudioGlobalScale {
    s8 active;                      /* 0x00: Global fade active flag */
    s8 slot_01[3];                  /* 0x01: Alignment bytes */
    f32 timer;                      /* 0x04: Global fade timer */
    f32 duration;                   /* 0x08: Global fade duration */
    f32 end_level;                  /* 0x0C: Target global scale */
    f32 delta_level;                /* 0x10: Delta global scale */
    f32 sfx_master_scale;           /* 0x14: SFX / mode-5 music master scale */
    f32 seq_master_scale;           /* 0x18: Standard sequence master scale */
} BhAudioGlobalScale;

/* Typed function-pointer adapters for unprototyped libaudio SDK helpers. */
typedef void (*BhAlSeqpNewFn)(void *seqp, BhAudioSeqpConfig *cfg);
typedef void (*BhAlSndpNewFn)(void *sndp, BhAudioSndpConfig *cfg);
typedef void (*BhAlSeqpSetBankFn)(void *seqp, void *bank);
typedef void (*BhAlSeqNewBufFn)(void *seq, void *buf);
typedef void (*BhAlSeqpSetSeqFn)(void *seqp, void *seq);
typedef void (*BhAlSeqpSetVolFn)(void *seqp, s16 vol);
typedef void (*BhAlSeqpPlayFn)(void *seqp);

#endif /* AUDIO_SFX_MANAGER_HELPERS_H */
