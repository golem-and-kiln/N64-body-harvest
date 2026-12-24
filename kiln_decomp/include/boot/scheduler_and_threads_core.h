#ifndef BOOT_SCHEDULER_AND_THREADS_CORE_H
#define BOOT_SCHEDULER_AND_THREADS_CORE_H

#include "common.h"

/* Thread IDs and priorities for the level-loader and scheduler subsystems. */
#define BH_LEVEL_LOADER_THREAD_ID   8
#define BH_LEVEL_LOADER_THREAD_PRI  3
#define BH_SCHED_CLIENT_PRI         12

/* VI mode identifiers passed to scheduler setup based on osTvType. */
#define BH_TV_TYPE_PAL              0
#define BH_TV_TYPE_MPAL             2
#define BH_VI_MODE_PAL_LAN1         0x10U
#define BH_VI_MODE_MPAL_LAN1        0x1EU
#define BH_VI_MODE_NTSC_LAN1        0x02U

/* VI special feature flags and default resolution constants. */
#define BH_VI_GAMMA_OFF             0x02
#define BH_VI_DITHER_FILTER_ON      0x40
#define BH_SCREEN_DEFAULT_WIDTH     320
#define BH_SCREEN_DEFAULT_HEIGHT    240
#define BH_VI_BLANK_BURST_VAL       0x400U
#define BH_VI_ACTIVE_BURST_VAL      0x36DU
#define BH_VI_NMI_WIDTH_REG         0x5F0239U

/* Message queue capacities, blocking flags, and task constants. */
#define BH_MESG_NOBLOCK             0
#define BH_MESG_BLOCK               1
#define BH_MQ_CAP_MAIN_SCHED        0x32
#define BH_MQ_CAP_PI_QUEUE          0x10
#define BH_MQ_CAP_SCHED_CLIENT      8
#define BH_MQ_CAP_EVENT             1
#define BH_OS_EVENT_SP              4

/* Scheduler task flags, microcode sizes, and frame arena layout constants. */
#define BH_SC_TASK_FLAGS            0x63U
#define BH_GFXTASK_TYPE             1
#define BH_GFXTASK_FLAGS            6
#define BH_UCODE_DATA_SIZE          0x800U
#define BH_UCODE_TEXT_SIZE          0x1000U
#define BH_DRAM_STACK_SIZE          0x400U
#define BH_YIELD_DATA_SIZE          0xC00U
#define BH_FRAME_ARENA_STRIDE       0x22B00U
#define BH_GFX_END_DL_HI            0xB8000000U

/* Stack-guard canary, RCP hang threshold, and initial black-screen frames. */
#define BH_STACK_CANARY             0xCEC
#define BH_RCP_HANG_THRESHOLD       11
#define BH_BLACK_SCREEN_FRAMES      4
#define BH_VI_SCALE_PENDING_TICKS   2
#define BH_MAX_PENDING_TASKS        2
#define BH_LEVEL_DATA_SIZE          0x28928U

/* Scheduler message IDs dispatched in Boot_Routine_014. */
enum BhSchedMesgType {
    BH_SC_MSG_RETRACE = 1,
    BH_SC_MSG_DONE    = 2,
    BH_SC_MSG_PRE_NMI = 4
};

/* Game state and screen mode values inspected by the scheduler loop. */
enum BhSchedGameMode {
    BH_MODE_00 = 0,
    BH_MODE_02 = 2,
    BH_MODE_04 = 4,
    BH_MODE_05 = 5
};

enum BhSchedSubState {
    BH_SUBSTATE_00 = 0,
    BH_SUBSTATE_04 = 4,
    BH_SUBSTATE_06 = 6,
    BH_SUBSTATE_07 = 7,
    BH_SUBSTATE_0E = 0x0E,
    BH_SUBSTATE_10 = 0x10
};

/* Union for converting 32-bit guest addresses/handles to and from opaque pointers. */
typedef union BhBootHandle {
    u32 u32_val;
    s32 s32_val;
    uintptr_t addr;
    void *ptr;
} BhBootHandle;

/* Minimal OSThread header fields cleared before creating the loader thread. */
typedef struct BhOsThreadHead {
    struct BhOsThreadHead *next;
    s32 priority;
    struct BhOsThreadHead **queue;
} BhOsThreadHead;

/* 16-byte RSP viewport structure (vscale[4], vtrans[4]). */
typedef struct BhViewport {
    s16 scale_x;
    s16 scale_y;
    s16 scale_z;
    s16 scale_w;
    s16 trans_x;
    s16 trans_y;
    s16 trans_z;
    s16 trans_w;
} BhViewport;

/* VI height and scale state block anchored at gBhState_0309. */
typedef struct BhViScaleBlock {
    s32 height;
    f32 x_scale;
    f32 y_scale;
    f32 default_x_scale;
    f32 default_y_scale;
} BhViScaleBlock;

/* VI configuration block anchored at gBhConst_0142. */
typedef struct BhViConfigTable {
    u32 entries[0x52C / 4];
    u32 burst_reg;
    u32 width_reg;
} BhViConfigTable;

/* Double-buffered frame pointer pair anchored at gBhState_0269. */
typedef struct BhFrameBufferPair {
    void *buffers[2];
} BhFrameBufferPair;

/* Per-frame graphics arena layout (0x22B00 bytes per frame buffer). */
typedef struct BhFrameArena {
    u8 header_000[0x180];
    u8 work_180[0x80];
    u8 work_200[0x80];
    u8 dl_buffer[0xE0F8];
    u32 dl_end_hi;
    u32 dl_end_lo;
    u8 work_e380[0x1180];
    u8 work_f500[0xED80];
    u8 work_1e280[0x4880];
} BhFrameArena;

/* 0x90-byte scheduler graphics task structure (gBhState_0324[2]). */
typedef struct SchedulerAndThreadsBhScTask {
    struct SchedulerAndThreadsBhScTask *next;
    u32 state;
    u32 flags;
    void *framebuffer;
    u32 task_type;
    u32 task_flags;
    u32 ucode_boot;
    u32 ucode_boot_size;
    void *ucode;
    u32 ucode_size;
    void *ucode_data;
    u32 ucode_data_size;
    void *dram_stack;
    u32 dram_stack_size;
    void *output_buff;
    void *output_buff_size;
    u32 data_ptr;
    u32 data_size;
    void *yield_data_ptr;
    u32 yield_data_size;
    void *msg_queue;
    void *msg;
    u32 reserved_58[4];
    s16 msg_type;
    u8 msg_payload[0x1E];
    void *target_fb;
    u32 reserved_8c;
} SchedulerAndThreadsBhScTask;

/* PI I/O message control block (0x18 bytes). */
typedef struct BhIoMesg {
    u32 words[6];
} BhIoMesg;

/* Scheduler client registration node (0x20 bytes). */
typedef struct SchedulerAndThreadsBhScClient {
    u32 words[8];
} SchedulerAndThreadsBhScClient;

/* Generic scheduler event message header read from osRecvMesg. */
typedef struct BhSchedMesg {
    s16 type;
} BhSchedMesg;

/* Stack overflow guard pair (zero bottom word + 0xCEC canary word). */
typedef struct BhStackGuard {
    s32 zero_word;
    s32 canary;
} BhStackGuard;

#endif /* BOOT_SCHEDULER_AND_THREADS_CORE_H */
