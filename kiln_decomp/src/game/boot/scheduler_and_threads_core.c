/* Scheduler initialization, thread lifecycle, frame arena double-buffering, and VI/DMA setup. */
#include "game_api.h"
#include "boot/scheduler_and_threads_core.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

static void *Boot_WrapHandle(u32 val) {
    BhBootHandle handle = {0};

    handle.addr = (uintptr_t)val;
    return handle.ptr;
}

static u32 Boot_ExtractAddress(void *ptr) {
    BhBootHandle handle = {0};

    handle.ptr = ptr;
    return (u32)handle.addr;
}

static u64 Boot_PackPointerU64(void *ptr) {
    BhBootHandle handle = {0};

    handle.ptr = ptr;
    return (u64)handle.addr;
}

static void Boot_LevelLoaderThreadEntry(void *arg) {
    (void)arg;
    Loader_LoadLevelAssets(0);
}

static void Boot_InitStackGuard(void *guard_mem) {
    BhStackGuard *guard = guard_mem;

    guard->zero_word = 0;
    guard->canary = BH_STACK_CANARY;
}

static void Boot_CheckStackGuard(void *guard_mem, const char *label) {
    BhStackGuard *guard = guard_mem;

    if ((guard->zero_word != 0) || (guard->canary != BH_STACK_CANARY)) {
        osSyncPrintf(label);
    }
}

static s32 Boot_ComputeFrameInterval(void) {
    s32 interval;

    if ((gBhState_0039 == BH_MODE_00) || (gBhState_0039 == BH_MODE_02) ||
        (gBhState_0039 == BH_MODE_05) || (gBhState_0039 == BH_MODE_04)) {
        if (gBhState_0068 == BH_SUBSTATE_06) {
            interval = 2;
        } else {
            interval = 3;
        }
    } else {
        interval = 1;
    }

    if ((gBhState_0068 == BH_SUBSTATE_00) || (gBhState_0068 == BH_SUBSTATE_0E) ||
        (gBhState_0068 == BH_SUBSTATE_07) || (gBhState_0068 == BH_SUBSTATE_04) ||
        (gBhState_0068 == BH_SUBSTATE_10)) {
        interval = 1;
    }

    if (gBhState_0209 != 0) {
        interval = 2;
    }

    return interval;
}

void Boot_Routine_005(void) {
    void *thread_raw = &gBhState_0289;
    BhOsThreadHead *thread = thread_raw;

    thread->next = NULL;
    thread->queue = NULL;
    osCreateThread(&gBhState_0289, BH_LEVEL_LOADER_THREAD_ID, Boot_LevelLoaderThreadEntry,
                   NULL, &gBhState_0285, BH_LEVEL_LOADER_THREAD_PRI);
    osStartThread(&gBhState_0289);
}

void Boot_Routine_006(void) {
    __osTimerInterrupt(&gBhState_0289);
    __osSetTimerIntr(&gBhState_0289);
}

void Boot_Routine_007(void) {
    void *event_msg = Boot_WrapHandle(gBhState_0302);

    osCreateMesgQueue(&gBhState_0291, &gBhState_0315, BH_MQ_CAP_MAIN_SCHED);
    osCreateMesgQueue(&gBhState_0292, &gBhState_0299, BH_MQ_CAP_PI_QUEUE);
    osCreateMesgQueue(&gBhState_0293, &gBhState_0300, BH_MQ_CAP_EVENT);
    osCreateMesgQueue(&gBhState_0294, &gBhState_0297, BH_MQ_CAP_EVENT);
    osSetEventMesg(BH_OS_EVENT_SP, &gBhState_0294, event_msg);
    osCreateMesgQueue(&gBhState_0295, &gBhState_0298, BH_MQ_CAP_EVENT);
    osViSwapBuffer(&gBhState_0295);
    osCreateMesgQueue(&gBhState_0319, &gBhState_0318, BH_MQ_CAP_EVENT);
    osCreateMesgQueue(&gBhState_0317, &gBhState_0316, BH_MQ_CAP_EVENT);
    osCreateMesgQueue(&gBhState_0321, &gBhState_0320, BH_MQ_CAP_EVENT);
    osCreateMesgQueue(&gBhState_0322, &gBhState_0323, BH_MQ_CAP_SCHED_CLIENT);
    osCreateMesgQueue(&gBhState_0296, &gBhState_0301, BH_MQ_CAP_EVENT);
    osCreateMesgQueue(&gBhState_0304, &gBhState_0303, BH_MQ_CAP_SCHED_CLIENT);
}

void Boot_Routine_008(void) {
    void *arena_end_raw = &gArenaWork_0084;
    u8 *arena_end_bytes = arena_end_raw;
    u8 *frame_bytes = arena_end_bytes - (gBhConst_0050 * BH_FRAME_ARENA_STRIDE);
    void *frame_raw = frame_bytes;
    BhFrameArena *arena = frame_raw;
    void *vp_table_raw = &gBhConst_0049;
    BhViewport *vp_table = vp_table_raw;
    BhViewport *vp = &vp_table[gBhConst_0050];
    u32 base_addr = Boot_ExtractAddress(arena);

    gBhState_0263 = (s32)base_addr;
    gBhState_0265 = (s32)base_addr;
    gBhState_0267 = (s32)Boot_ExtractAddress(arena->work_180);
    gBhState_0268 = (s32)Boot_ExtractAddress(arena->work_200);
    gBhState_0023 = Boot_ExtractAddress(arena->dl_buffer);
    gBhState_0266 = (s32)Boot_ExtractAddress(arena->work_e380);
    gBhState_0040 = Boot_ExtractAddress(arena->work_f500);
    gBhState_0024 = (s32)Boot_ExtractAddress(arena->work_1e280);

    gBhState_0264 = Boot_ExtractAddress(vp);
    vp->scale_x = (s16)(gBhState_0308 * 2);
    vp->scale_y = (s16)(gBhState_0309 * 2);
    vp->trans_x = (s16)(gBhState_0308 * 2);
    vp->trans_y = (s16)(gBhState_0309 * 2);
}

void Boot_Routine_009(u8 *task_bytes) {
    void *task_raw = task_bytes;
    SchedulerAndThreadsBhScTask *task = task_raw;
    void *arena_raw = Boot_WrapHandle((u32)gBhState_0263);
    BhFrameArena *arena = arena_raw;
    void *boot_ucode_raw = &gBhConst_0014;
    void *main_ucode_raw = &gBhConst_0015;
    u8 *boot_ucode_bytes = boot_ucode_raw;
    u8 *main_ucode_bytes = main_ucode_raw;
    s32 dl_span = (s32)(gBhState_0023 - Boot_ExtractAddress(arena->dl_buffer));
    s32 aligned_dl_size = (dl_span >> 3) * 8;
    void *intr_queue;

    osWritebackDCacheAll();

    task->data_ptr = Boot_ExtractAddress(arena->dl_buffer);
    task->task_type = BH_GFXTASK_TYPE;
    task->task_flags = BH_GFXTASK_FLAGS;
    task->ucode_data = &gBhConst_0168;
    task->ucode_data_size = BH_UCODE_DATA_SIZE;
    task->data_size = (u32)aligned_dl_size;
    task->ucode_boot_size = (u32)(main_ucode_bytes - boot_ucode_bytes);
    task->ucode = &gBhConst_0015;
    task->ucode_size = BH_UCODE_TEXT_SIZE;
    task->ucode_boot = gBhConst_0014;
    task->dram_stack = &gArenaWork_0078;
    task->dram_stack_size = BH_DRAM_STACK_SIZE;
    task->output_buff = &gArenaWork_0080;
    task->output_buff_size = &gArenaWork_0081;
    task->yield_data_ptr = &gArenaWork_0079;
    task->yield_data_size = BH_YIELD_DATA_SIZE;
    task->next = NULL;
    task->flags = BH_SC_TASK_FLAGS;
    task->msg_queue = &gBhState_0322;
    task->msg = &task->msg_type;
    task->framebuffer = task->target_fb;

    intr_queue = Boot_WrapHandle((u32)osGetThreadPri(&gBhState_0311));
    osSendMesg(intr_queue, task, BH_MESG_BLOCK);
}

void Boot_Routine_010(s32 *rom_addr, s32 *dram_addr, s32 nbytes) {
    BhIoMesg io_mesg = {0};

    osWritebackDCacheAll();
    osPiStartDma(&io_mesg, 0, 0, Boot_ExtractAddress(rom_addr), dram_addr, (u32)nbytes, &gBhState_0296);
    osRecvMesg(&gBhState_0296, &gBhState_0302, BH_MESG_BLOCK);
}

void Boot_Routine_011(void) {
    Render_Routine_053();
    __osViSwapContext(BH_VI_GAMMA_OFF);
    __osViSwapContext(BH_VI_DITHER_FILTER_ON);
}

void Boot_Routine_012(s32 screen_width) {
    void *vi_raw = &gBhState_0309;
    BhViScaleBlock *vi_scale = vi_raw;

    gBhState_0308 = screen_width;
    vi_scale->x_scale = (f32)screen_width / (f32)BH_SCREEN_DEFAULT_WIDTH;
    gBhState_0310 = BH_VI_SCALE_PENDING_TICKS;
}

void Boot_Routine_013(s32 screen_height) {
    void *vi_raw = &gBhState_0309;
    BhViScaleBlock *vi_scale = vi_raw;

    vi_scale->height = screen_height;
    vi_scale->y_scale = (f32)screen_height / (f32)BH_SCREEN_DEFAULT_HEIGHT;
    gBhState_0310 = BH_VI_SCALE_PENDING_TICKS;
}

void Boot_Routine_014(s32 unused_param) {
    void *tasks_raw = &gBhState_0324;
    SchedulerAndThreadsBhScTask *tasks = tasks_raw;
    void *fb_raw = &gBhState_0269;
    BhFrameBufferPair *frame_bufs = fb_raw;
    void *vi_raw = &gBhState_0309;
    BhViScaleBlock *vi_scale = vi_raw;
    void *vi_cfg_raw = &gBhConst_0142;
    BhViConfigTable *vi_cfg = vi_cfg_raw;
    SchedulerAndThreadsBhScClient sched_client = {0};
    void *mesg_ptr = NULL;
    u32 rdp_start_ticks[2] = {0, 0};
    u32 rsp_start_tick = 0;
    s32 rdp_buf_idx = 0;
    s32 task_idx = 0;
    s32 pending_tasks = 0;
    s32 hang_counter = 0;
    s16 retrace_accum = 0;
    u32 vi_mode;
    s32 running = TRUE;

    (void)unused_param;

    if (gOsBootInfo_0001 == BH_TV_TYPE_PAL) {
        vi_mode = BH_VI_MODE_PAL_LAN1;
    } else if (gOsBootInfo_0001 == BH_TV_TYPE_MPAL) {
        vi_mode = BH_VI_MODE_MPAL_LAN1;
    } else {
        vi_mode = BH_VI_MODE_NTSC_LAN1;
    }
    osSetTimer(&gBhState_0311, Boot_PackPointerU64(&gBhState_0314), BH_SCHED_CLIENT_PRI,
               Boot_WrapHandle(vi_mode), Boot_WrapHandle(1));

    tasks[0].msg_type = BH_SC_MSG_DONE;
    tasks[1].msg_type = BH_SC_MSG_DONE;
    tasks[0].target_fb = &gArenaWork_0115;
    tasks[1].target_fb = &gArenaWork_0116;
    frame_bufs->buffers[0] = &gArenaWork_0115;
    frame_bufs->buffers[1] = &gArenaWork_0116;
    gBhConst_0050 = 0;

    osSetIntMask(&gBhState_0311, &sched_client, &gBhState_0322);
    Audio_Routine_019();
    osSendMesg(&gBhState_0319, Boot_WrapHandle(gBhState_0302), BH_MESG_BLOCK);

    Boot_InitStackGuard(&gBhState_0312);
    Boot_InitStackGuard(&gBhState_0271);
    Boot_InitStackGuard(&gBhState_0273);
    Boot_InitStackGuard(&gBhState_0275);
    Boot_InitStackGuard(&gBhState_0277);
    Boot_InitStackGuard(&gBhState_0279);
    Boot_InitStackGuard(&gBhState_0281);
    Boot_InitStackGuard(&gBhState_0283);

    gBhState_0307 = 0;
    gBhState_0306 = 0;
    gBhState_0310 = 0;
    vi_scale->default_x_scale = 1.0f;
    vi_scale->default_y_scale = 1.0f;
    Boot_Routine_012(BH_SCREEN_DEFAULT_WIDTH);
    Boot_Routine_013(BH_SCREEN_DEFAULT_HEIGHT);
    gBhConst_0145 = BH_VI_BLANK_BURST_VAL;
    osViBlack(TRUE);
    gBhState_0307 = BH_BLACK_SCREEN_FRAMES;

    while (running) {
        Boot_CheckStackGuard(&gBhState_0312, "Schedule Stack Overflow\n");
        Boot_CheckStackGuard(&gBhState_0271, "Boot Stack Overflow\n");
        Boot_CheckStackGuard(&gBhState_0273, "Idle Stack Overflow\n");
        Boot_CheckStackGuard(&gBhState_0275, "IO Stack Overflow\n");
        Boot_CheckStackGuard(&gBhState_0277, "Main Stack Overflow\n");
        Boot_CheckStackGuard(&gBhState_0279, "Rmon Stack Overflow\n");
        Boot_CheckStackGuard(&gBhState_0281, "Controller Stack Overflow\n");
        Boot_CheckStackGuard(&gBhState_0283, "Load Level Stack Overflow\n");

        osRecvMesg(&gBhState_0322, &mesg_ptr, BH_MESG_BLOCK);
        {
            BhSchedMesg *msg = mesg_ptr;

            switch (msg->type) {
            case BH_SC_MSG_RETRACE: {
                s32 frame_interval;

                gBhConst_0030 += 1;
                retrace_accum += 1;
                if (pending_tasks >= BH_MAX_PENDING_TASKS) {
                    hang_counter += 1;
                }
                if (hang_counter >= BH_RCP_HANG_THRESHOLD) {
                    hang_counter = 0;
                    osSyncPrintf("RCP hang detected\n");
                }

                Audio_Routine_043();
                Render_Routine_022();
                frame_interval = Boot_ComputeFrameInterval();

                if ((pending_tasks < BH_MAX_PENDING_TASKS) && (retrace_accum >= frame_interval)) {
                    void *arena_raw;
                    BhFrameArena *arena;
                    void *task_slot_raw;
                    u8 *task_slot_bytes;

                    retrace_accum = 0;
                    Boot_Routine_008();
                    Core_Routine_028(NULL);
                    rsp_start_tick = osGetCount();

                    if (gBhState_0307 != 0) {
                        gBhState_0306 = 1;
                        gBhState_0307 -= 1;
                    }
                    if (gBhState_0306 != 0) {
                        if (gBhState_0307 == 0) {
                            osSyncPrintf("black screen off\n");
                            osViBlack(FALSE);
                            gBhConst_0145 = BH_VI_ACTIVE_BURST_VAL;
                            osViSetEvent(vi_scale->y_scale);
                            gBhState_0306 = 0;
                        } else {
                            osSyncPrintf("black screen on\n");
                            gBhConst_0145 = BH_VI_BLANK_BURST_VAL;
                            osViSetEvent(1.0f);
                            osViBlack(TRUE);
                        }
                    }

                    osSendMesg(&gBhState_0319, Boot_WrapHandle(gBhState_0302), BH_MESG_BLOCK);
                    if (gBhState_0310 == BH_VI_SCALE_PENDING_TICKS) {
                        gBhState_0310 -= 1;
                    }
                    osRecvMesg(&gBhState_0317, &gBhState_0302, BH_MESG_BLOCK);
                    gBhState_0215 = (s32)(osGetCount() - rsp_start_tick);

                    arena_raw = Boot_WrapHandle((u32)gBhState_0263);
                    arena = arena_raw;
                    arena->dl_end_hi = BH_GFX_END_DL_HI;
                    arena->dl_end_lo = 0;

                    task_slot_raw = &tasks[task_idx];
                    task_slot_bytes = task_slot_raw;
                    Boot_Routine_009(task_slot_bytes);

                    rdp_start_ticks[task_idx] = osGetCount();
                    gBhConst_0050 = 1U - gBhConst_0050;
                    task_idx ^= 1;
                    pending_tasks += 1;
                }
                break;
            }
            case BH_SC_MSG_DONE: {
                u32 done_tick = osGetCount();

                hang_counter = 0;
                pending_tasks -= 1;
                gBhState_0216 = (s32)(done_tick - rdp_start_ticks[rdp_buf_idx]);
                rdp_buf_idx ^= 1;
                if ((gBhState_0310 == 1) && (gBhState_0306 == 0)) {
                    osViSetYScale(vi_scale->x_scale);
                    osViSetEvent(vi_scale->y_scale);
                    gBhState_0310 -= 1;
                }
                break;
            }
            case BH_SC_MSG_PRE_NMI:
                running = FALSE;
                break;
            default:
                break;
            }
        }
    }

    gBhState_0305 = 1;
    Audio_Routine_070();
    Core_Routine_004();
    vi_cfg->burst_reg = BH_VI_BLANK_BURST_VAL;
    vi_cfg->width_reg = BH_VI_NMI_WIDTH_REG;
    osViSetYScale(1.0f);
    osViSetEvent(1.0f);
    osViBlack(TRUE);
    __osSetTimerIntr(&gBhState_0290);
    __osSetTimerIntr(&gBhState_0288);
    __osSetTimerIntr(&gBhState_0287);

    while (1) {
    }
}

void Boot_Routine_015(s32 unused_param) {
    (void)unused_param;

    osRecvMesg(&gBhState_0319, &gBhState_0302, BH_MESG_BLOCK);
    __osViSwapContext(BH_VI_DITHER_FILTER_ON);
    Boot_Routine_011();
    gBhState_0039 = 3;
    BhDisplay_ClearDefaultTask();
    BhDisplay_ClearDefaultTask();
    osRecvMesg(&gBhState_0321, &gBhState_0302, BH_MESG_BLOCK);
    Core_Routine_013();
    osSyncPrintf("level data %x\n", BH_LEVEL_DATA_SIZE);
    Loader_LoadFrontendOverlay();
    BhOverlay_InvokeActiveEntry(1);
}

void Boot_Routine_016(void) {
    gBhConst_0047 = 1;
    osCreateMesgQueue(&gBhState_0262, &gBhState_0261, BH_MQ_CAP_EVENT);
    osSendMesg(&gBhState_0262, NULL, BH_MESG_NOBLOCK);
}

#ifdef __clang__
#pragma clang diagnostic pop
#endif
