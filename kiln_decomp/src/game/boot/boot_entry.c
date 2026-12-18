/* Boot entrypoint, audio manager DMA/RSP scheduling, rumble worker thread, and overlay/era dispatchers. */
#include "game_api.h"
#include "boot/boot_entry.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

static void boot_audio_thread_entry(void *arg) {
    (void)arg;
    Boot_MainLoopTick(0);
}

s32 BhOverlay_InvokeActiveEntry(s32 state) {
    switch (state) {
    case BH_OVL_STATE_CUTSCENE:
        return Cs_OverlayEntry(state);
    case BH_OVL_STATE_GAME_INIT:
    case BH_OVL_STATE_GAME_RUN:
        return GameLoop_001(state);
    default:
        return Fe_OverlayEntry(state);
    }
}

void BhEra_DispatchOp(s32 op_id, s32 arg) {
    switch (gBhState_0004) {
    case BH_ERA_GREECE:
        Greece_DispatchScriptOp((s16)op_id, arg);
        break;
    case BH_ERA_JAVA:
        Java_DispatchScriptOp((s16)op_id, arg);
        break;
    case BH_ERA_AMERICA:
        America_DispatchScriptOp(op_id, arg);
        break;
    case BH_ERA_SIBERIA:
        Siberia_DispatchScriptOp(op_id, arg);
        break;
    case BH_ERA_COMET:
        Comet_DispatchScriptOp((s16)op_id, arg);
        break;
    default:
        break;
    }
}

void entrypoint(void) {
    void *bss_raw = &gBhConst_0170;
    u32 *bss_words = bss_raw;
    u32 idx;

    for (idx = 0; idx < BH_BOOT_BSS_WORD_COUNT; idx++) {
        bss_words[idx] = 0;
    }

    Boot_IdleThreadEntry(0);
}

void Boot_InitMainWork(s32 *config_raw_ptr, s32 thread_pri) {
    void *config_raw = config_raw_ptr;
    BhAudioSynthConfig *config = config_raw;
    void *dma_list_raw = &gBhState_0070;
    BhAudioDmaBuffer *dma_buffers = dma_list_raw;
    void *cmd_list_raw = &gBhConst_0170;
    void **cmd_lists = cmd_list_raw;
    void *frame_info_raw = &gBhConst_0171;
    BhAudioFrameInfo **frame_infos = frame_info_raw;
    s32 output_rate;
    f32 samples_per_frame;
    s32 sample_count;
    s32 idx;

    gBhState_0069 = 0;
    config->dma_proc = Boot_Routine_002;
    output_rate = osAiSetFrequency(BH_AUDIO_SAMPLE_RATE);
    config->output_rate = output_rate;

    if (gBhConst_0048 == 0) {
        samples_per_frame = ((f32)output_rate * 1.0f) / BH_AUDIO_NTSC_RATE;
    } else {
        samples_per_frame = ((f32)config->output_rate * 1.0f) / BH_AUDIO_PAL_RATE;
    }

    sample_count = (s32)samples_per_frame;
    gBhState_0074 = sample_count;
    if ((f32)sample_count < samples_per_frame) {
        sample_count += 1;
        gBhState_0074 = sample_count;
    }
    if ((sample_count & 0xF) != 0) {
        sample_count = (sample_count & ~0xF) + 0x10;
        gBhState_0074 = sample_count;
    }

    gBhState_0073 = sample_count - 0x10;
    gBhState_0075 = sample_count + BH_AUDIO_FRAME_PAD_SAMPLES;

    alClose(&gBhConst_0178, config);

    dma_buffers[0].next = NULL;
    dma_buffers[0].prev = NULL;
    for (idx = 0; idx < (BH_AUDIO_DMA_BUF_COUNT - 1); idx++) {
        alLink(&dma_buffers[idx + 1], &dma_buffers[idx]);
        dma_buffers[idx].ptr = alHeapDBAlloc(NULL, 0, config->heap, 1, BH_AUDIO_DMA_BUF_SIZE);
    }
    dma_buffers[BH_AUDIO_DMA_BUF_COUNT - 1].ptr = alHeapDBAlloc(NULL, 0, config->heap, 1, BH_AUDIO_DMA_BUF_SIZE);

    for (idx = 0; idx < BH_AUDIO_CMD_LIST_COUNT; idx++) {
        cmd_lists[idx] = alHeapDBAlloc(NULL, 0, config->heap, 1, BH_AUDIO_CMD_LIST_SIZE);
    }

    for (idx = 0; idx < BH_AUDIO_INFO_COUNT; idx++) {
        BhAudioFrameInfo *info = alHeapDBAlloc(NULL, 0, config->heap, 1, BH_AUDIO_FRAME_INFO_SIZE);

        frame_infos[idx] = info;
        info->done_msg.msg_type = BH_SC_AUD_DONE_MSG_TYPE;
        info->done_msg.info = info;
        info->sample_buf = alHeapDBAlloc(NULL, 0, config->heap, 1, gBhState_0075 * 4);
    }

    osCreateMesgQueue(&gBhConst_0176, &gBhConst_0177, BH_AUDIO_MESG_QUEUE_LEN);
    osCreateMesgQueue(&gBhConst_0174, &gBhConst_0175, BH_AUDIO_MESG_QUEUE_LEN);
    osCreateThread(&gBhConst_0173, BH_AUDIO_THREAD_ID, boot_audio_thread_entry, NULL, &gBhState_0069, thread_pri);
    osStartThread(&gBhConst_0173);
}

void Boot_MainLoopTick(s32 unused_arg) {
    void *frame_info_raw = &gBhConst_0171;
    BhAudioFrameInfo **frame_infos = frame_info_raw;
    BhScClient sc_client;
    void *msg_raw = NULL;
    void *prev_info = NULL;
    s32 quit = FALSE;

    (void)unused_arg;
    osSetIntMask(&gBhState_0311, &sc_client, &gBhConst_0174);

    while (!quit) {
        BhScMessage *sc_msg;

        osRecvMesg(&gBhConst_0174, &msg_raw, BH_OS_MESG_BLOCK);
        sc_msg = msg_raw;

        switch (sc_msg->msg_type) {
        case BH_SC_MSG_RSP:
            break;
        case BH_SC_MSG_RETRACE:
            if (Boot_ViWaitAndSwap(frame_infos[gBhState_0072 % BH_AUDIO_INFO_COUNT], prev_info) != 0) {
                BhAudioDoneMsg *done_msg;

                osRecvMesg(&gBhConst_0176, &msg_raw, BH_OS_MESG_BLOCK);
                done_msg = msg_raw;
                Boot_Routine_001(done_msg->info);
                prev_info = done_msg->info;
            }
            if (gBhConst_0022 == 0) {
                gBhState_0076 = 0.0f;
            } else {
                f32 total_reqs = (f32)gBhConst_0022;
                f32 miss_reqs = (f32)gBhConst_0023;

                gBhState_0076 = (f32)(((f64)(total_reqs - miss_reqs) * 100.0) / (f64)total_reqs);
            }
            gBhConst_0022 = 0;
            gBhConst_0023 = 0;
            break;
        case BH_SC_MSG_QUIT:
            quit = TRUE;
            break;
        default:
            break;
        }
    }

    alHeapInit(&gBhConst_0178);
}

s32 Boot_ViWaitAndSwap(void *info_ptr, void *prev_info_ptr) {
    BhAudioFrameInfo *info = info_ptr;
    BhAudioFrameInfo *prev_info = prev_info_ptr;
    void *cmd_list_raw = &gBhConst_0170;
    void **cmd_lists = cmd_list_raw;
    void *ucode_boot_start_raw = &gBhConst_0014;
    u8 *ucode_boot_start = ucode_boot_start_raw;
    void *ucode_boot_end_raw = &gBhConst_0015;
    u8 *ucode_boot_end = ucode_boot_end_raw;
    BhOpaqueHandle cmd_start_handle;
    BhOpaqueHandle cmd_queue_handle;
    u32 phys_sample_buf;
    s32 cmd_len = 0;
    s32 cmd_end;
    s16 sample_count;

    Boot_Routine_003();
    phys_sample_buf = osVirtualToPhysical(info->sample_buf);

    if (prev_info != NULL) {
        osAiSetNextBuffer(prev_info->sample_buf, (u32)prev_info->sample_count * 4U);
    }

    sample_count = (s16)(((gBhState_0074 - (s32)(osAiGetLength() >> 2)) + BH_AUDIO_FRAME_PAD_SAMPLES) & BH_AUDIO_SAMPLE_ALIGN_MASK);
    if (sample_count < gBhState_0073) {
        sample_count = (s16)gBhState_0073;
    }
    info->sample_count = sample_count;

    cmd_end = alFxNew(cmd_lists[gBhConst_0020], &cmd_len, phys_sample_buf, info->sample_count);
    if (cmd_len == 0) {
        return 0;
    }

    cmd_start_handle.ptr = cmd_lists[gBhConst_0020];

    info->task.next = NULL;
    info->task.msg_queue = &gBhConst_0176;
    info->task.msg = &info->done_msg;
    info->task.flags = BH_SC_NEEDS_RSP;
    info->task.data_ptr = cmd_lists[gBhConst_0020];
    info->task.data_size = (u32)(((cmd_end - (s32)cmd_start_handle.addr) >> 3) * 8);
    info->task.list_type = BH_TASK_AUDIO;
    info->task.ucode_boot = &gBhConst_0014;
    info->task.ucode_boot_size = (u32)(ucode_boot_end - ucode_boot_start);
    info->task.list_flags = 0;
    info->task.ucode = &gBhConst_0016;
    info->task.ucode_data = &gBhConst_0169;
    info->task.ucode_data_size = BH_AUDIO_UCODE_DATA_SIZE;
    info->task.yield_data_ptr = NULL;
    info->task.yield_data_size = 0;

    cmd_queue_handle.addr = (uintptr_t)(u32)osGetThreadPri(&gBhState_0311);
    osSendMesg(cmd_queue_handle.ptr, &info->task, BH_OS_MESG_BLOCK);
    gBhConst_0020 ^= 1U;
    return 1;
}

void Boot_Routine_001(void *audio_info) {
    (void)audio_info;
    if (((osAiGetLength() >> 2) == 0U) && (gBhConst_0024 == 0U)) {
        gBhConst_0024 = 0;
    }
}

s32 Boot_DispatchActiveOverlay(u32 rom_addr, s32 len, s32 state) {
    void *dma_state_raw = &gBhState_0069;
    BhAudioDmaState *dma_state = dma_state_raw;
    void *io_mesgs_raw = &gBhState_0314;
    BhOsIoMesg *io_mesgs = io_mesgs_raw;
    BhAudioDmaBuffer *last_buf = NULL;
    BhAudioDmaBuffer *cur_buf;
    BhAudioDmaBuffer *free_buf;
    u32 align_odd;
    u32 aligned_addr;
    void *buf_ptr;

    (void)state;
    gBhConst_0022 += 1;

    cur_buf = dma_state->active_list;
    while (cur_buf != NULL) {
        u32 buf_start = cur_buf->start_addr;

        if (rom_addr < buf_start) {
            break;
        }
        last_buf = cur_buf;
        if ((buf_start + (u32)BH_AUDIO_DMA_BUF_SIZE) >= (rom_addr + (u32)len)) {
            void *hit_raw = cur_buf->ptr;
            u8 *hit_bytes = hit_raw;

            cur_buf->last_frame = gBhState_0072;
            return (s32)osVirtualToPhysical(hit_bytes + (rom_addr - buf_start));
        }
        cur_buf = cur_buf->next;
    }

    free_buf = dma_state->free_list;
    if (free_buf == NULL) {
        return (s32)osVirtualToPhysical(dma_state->active_list);
    }

    dma_state->free_list = free_buf->next;
    alUnlink(free_buf);

    if (last_buf != NULL) {
        alLink(free_buf, last_buf);
    } else {
        BhAudioDmaBuffer *old_head = dma_state->active_list;

        dma_state->active_list = free_buf;
        if (old_head != NULL) {
            free_buf->next = old_head;
            free_buf->prev = NULL;
            old_head->prev = free_buf;
        } else {
            free_buf->next = NULL;
            free_buf->prev = NULL;
        }
    }

    align_odd = rom_addr & 1U;
    aligned_addr = rom_addr - align_odd;
    free_buf->start_addr = aligned_addr;
    free_buf->last_frame = gBhState_0072;
    buf_ptr = free_buf->ptr;

    osPiStartDma(&io_mesgs[gBhConst_0019], 0, 0, aligned_addr, buf_ptr, BH_AUDIO_DMA_BUF_SIZE, &gBhState_0291);
    gBhConst_0019 += 1;
    gBhConst_0023 += 1;

    return (s32)(osVirtualToPhysical(buf_ptr) + align_odd);
}

void Boot_Routine_002(void) {
    void *dma_state_raw = &gBhState_0069;
    BhAudioDmaState *dma_state = dma_state_raw;
    void *free_head_raw = &gBhState_0070;
    BhAudioDmaBuffer *free_head = free_head_raw;

    if (dma_state->initialized == 0) {
        dma_state->active_list = NULL;
        dma_state->free_list = free_head;
        dma_state->initialized = 1;
    }
}

void Boot_Routine_003(void) {
    void *dma_state_raw = &gBhState_0069;
    BhAudioDmaState *dma_state = dma_state_raw;
    void *mesg_raw = NULL;
    BhAudioDmaBuffer *cur_buf;
    u32 idx;

    for (idx = 0; idx < gBhConst_0019; idx++) {
        osRecvMesg(&gBhState_0291, &mesg_raw, BH_OS_MESG_NOBLOCK);
    }

    cur_buf = dma_state->active_list;
    while (cur_buf != NULL) {
        BhAudioDmaBuffer *next_buf = cur_buf->next;

        if ((cur_buf->last_frame + 1U) < gBhState_0072) {
            if (cur_buf == dma_state->active_list) {
                dma_state->active_list = next_buf;
            }
            alUnlink(cur_buf);
            if (dma_state->free_list != NULL) {
                alLink(cur_buf, dma_state->free_list);
            } else {
                dma_state->free_list = cur_buf;
                cur_buf->next = NULL;
                cur_buf->prev = NULL;
            }
        }
        cur_buf = next_buf;
    }

    if (gBhConst_0021 < gBhConst_0019) {
        gBhConst_0021 = gBhConst_0019;
    }
    gBhConst_0019 = 0;
    gBhState_0072 += 1U;
}

void Boot_Routine_004(void) {
    void *pfs_raw = &gBhState_0116;
    u8 *pfs_bytes = pfs_raw;

    if (osContInit(&gBhState_0083, pfs_bytes, NULL) == 0) {
        osSyncPrintf("Rumble pak(tm)  detected!\n");
        gBhState_0117 = 1;
        Core_Routine_002(0);
        gBhConst_0028 = 0;
        gBhState_0118 = 0;
        gBhState_0119 = 0;
        gBhState_0121 = 0;
        gBhState_0122 = 0;
        gBhState_0123 = 0;
        gBhState_0125 = gBhState_0068;
    }
}

void Input_ReadControllers(void) {
    void *pfs_array_raw = &gBhState_0116;
    BhPfsChannel *pfs_channels = pfs_array_raw;
    void *msg_raw = NULL;

    for (;;) {
        BhRumbleMesg *rumble_msg;
        BhPfsChannel *channel_pfs;

        osRecvMesg(&gBhState_0086, &msg_raw, BH_OS_MESG_BLOCK);
        if (gBhState_0117 != 1) {
            continue;
        }

        Boot_Routine_017();
        rumble_msg = msg_raw;
        channel_pfs = &pfs_channels[rumble_msg->port];

        switch (rumble_msg->cmd) {
        case BH_RUMBLE_CMD_START:
            if (osContStartReadData(channel_pfs) != 0) {
                gBhState_0117 = 0;
            }
            break;
        case BH_RUMBLE_CMD_STOP:
            if (osContStartQuery(channel_pfs) != 0) {
                gBhState_0117 = 0;
            }
            break;
        case BH_RUMBLE_CMD_PROBE:
            if (osContInit(&gBhState_0083, channel_pfs->data, NULL) == 0) {
                gBhState_0117 = 1;
            }
            osContStartQuery(channel_pfs);
            break;
        default:
            break;
        }

        Boot_Routine_018();
    }
}

#ifdef __clang__
#pragma clang diagnostic pop
#endif
