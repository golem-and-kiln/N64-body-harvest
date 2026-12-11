#ifndef BOOT_BOOT_ENTRY_H
#define BOOT_BOOT_ENTRY_H

#include "common.h"

/* Resident BSS clear size and audio/thread configuration constants. */
#define BH_BOOT_BSS_SIZE            0x30750U
#define BH_BOOT_BSS_WORD_COUNT      (BH_BOOT_BSS_SIZE / 4U)

#define BH_AUDIO_SAMPLE_RATE        0x7D00U
#define BH_AUDIO_NTSC_RATE          60.0f
#define BH_AUDIO_PAL_RATE           50.0f
#define BH_AUDIO_DMA_BUF_COUNT      0x32
#define BH_AUDIO_DMA_BUF_SIZE       0x400
#define BH_AUDIO_CMD_LIST_COUNT     2
#define BH_AUDIO_CMD_LIST_SIZE      0x8000
#define BH_AUDIO_INFO_COUNT         3
#define BH_AUDIO_FRAME_INFO_SIZE    0x90
#define BH_AUDIO_FRAME_PAD_SAMPLES  0xB0
#define BH_AUDIO_SAMPLE_ALIGN_MASK  0xFFF0
#define BH_AUDIO_MESG_QUEUE_LEN     8
#define BH_AUDIO_THREAD_ID          5
#define BH_SC_NEEDS_RSP             2
#define BH_TASK_AUDIO               2
#define BH_AUDIO_UCODE_DATA_SIZE    0x800
#define BH_SC_AUD_DONE_MSG_TYPE     2
#define BH_OS_MESG_NOBLOCK          0
#define BH_OS_MESG_BLOCK            1
#define BH_PFS_CHANNEL_SIZE         0x68

/* Overlay dispatch states for BhOverlay_InvokeActiveEntry. */
typedef enum BhOverlayState {
    BH_OVL_STATE_CUTSCENE  = 0,
    BH_OVL_STATE_GAME_INIT = 7,
    BH_OVL_STATE_GAME_RUN  = 8
} BhOverlayState;

/* Era identifiers in gBhState_0004 for BhEra_DispatchOp. */
typedef enum BhEraId {
    BH_ERA_GREECE  = 1,
    BH_ERA_JAVA    = 2,
    BH_ERA_AMERICA = 3,
    BH_ERA_SIBERIA = 4,
    BH_ERA_COMET   = 5
} BhEraId;

/* Scheduler message types received by the audio thread. */
typedef enum BhSchedulerMesgType {
    BH_SC_MSG_RETRACE = 1,
    BH_SC_MSG_RSP     = 4,
    BH_SC_MSG_QUIT    = 10
} BhSchedulerMesgType;

/* Rumble pak worker thread commands. */
typedef enum BhRumbleCmd {
    BH_RUMBLE_CMD_STOP  = 0,
    BH_RUMBLE_CMD_START = 1,
    BH_RUMBLE_CMD_PROBE = 2
} BhRumbleCmd;

/* Integer/pointer bridge union for opaque OS handle values. */
typedef union BhOpaqueHandle {
    uintptr_t addr;
    void *ptr;
} BhOpaqueHandle;

/* Audio synthesizer configuration passed into Boot_InitMainWork (ALSynConfig). */
typedef struct BhAudioSynthConfig {
    s32 max_v_voices;
    s32 max_p_voices;
    s32 max_updates;
    s32 max_fx_busses;
    void (*dma_proc)(void);
    void *heap;
    s32 output_rate;
    s32 fx_type;
    void *params;
} BhAudioSynthConfig;

/* Cached ROM-to-RDRAM audio DMA buffer node (0x14 bytes on N64). */
typedef struct BhAudioDmaBuffer {
    struct BhAudioDmaBuffer *next;
    struct BhAudioDmaBuffer *prev;
    u32 start_addr;
    u32 last_frame;
    void *ptr;
} BhAudioDmaBuffer;

/* Head state for active and free audio DMA buffer lists. */
typedef struct BhAudioDmaState {
    u8 initialized;
    u8 reserved_01[3];
    BhAudioDmaBuffer *active_list;
    BhAudioDmaBuffer *free_list;
} BhAudioDmaState;

/* Scheduler client registration node (OSScClient). */
typedef struct BhScClient {
    struct BhScClient *next;
    void *msg_queue;
    u32 reserved_08;
} BhScClient;

/* Scheduler task descriptor embedded in BhAudioFrameInfo (OSScTask). */
typedef struct BhScTask {
    struct BhScTask *next;
    s32 state;
    s32 flags;
    void *framebuffer;
    u32 list_type;
    u32 list_flags;
    void *ucode_boot;
    u32 ucode_boot_size;
    void *ucode;
    u32 ucode_size;
    void *ucode_data;
    u32 ucode_data_size;
    void *dram_stack;
    u32 dram_stack_size;
    void *output_buff;
    void *output_buff_size;
    void *data_ptr;
    u32 data_size;
    void *yield_data_ptr;
    u32 yield_data_size;
    void *msg_queue;
    void *msg;
    s32 reserved_58[4];
} BhScTask;

struct BhAudioFrameInfo;

/* Completion message sent back to the audio thread when an RSP task finishes. */
typedef struct BhAudioDoneMsg {
    s16 msg_type;
    s16 reserved_02;
    struct BhAudioFrameInfo *info;
} BhAudioDoneMsg;

/* Triple-buffered audio frame descriptor (0x90 bytes on N64). */
typedef struct BhAudioFrameInfo {
    void *sample_buf;
    s16 sample_count;
    u16 reserved_06;
    BhScTask task;
    BhAudioDoneMsg done_msg;
    s32 reserved_78[6];
} BhAudioFrameInfo;

/* Generic scheduler notification message header. */
typedef struct BhScMessage {
    s16 msg_type;
    s16 reserved_02;
} BhScMessage;

/* PI DMA I/O request block (0x18 bytes on N64). */
typedef struct BhOsIoMesg {
    s32 words[6];
} BhOsIoMesg;

/* Rumble thread control message. */
typedef struct BhRumbleMesg {
    s16 cmd;
    u16 reserved_02;
    s32 port;
} BhRumbleMesg;

/* Per-controller OSPfs/rumble workspace (0x68 bytes on N64). */
typedef struct BhPfsChannel {
    u8 data[BH_PFS_CHANNEL_SIZE];
} BhPfsChannel;

#endif /* BOOT_BOOT_ENTRY_H */
