/* Rumble pak PWM/thread control, SI/controller/EEPROM initialization, and save-packet checksum verification. */
#include "game_api.h"
#include "core/save_and_eeprom_core.h"

STATIC_ASSERT(sizeof(SaveAndEepromBhRumbleMesg) == 8, "BhRumbleMesg size mismatch");
STATIC_ASSERT(sizeof(BhContStatus) == 4, "BhContStatus size mismatch");
STATIC_ASSERT(sizeof(BhSavePacketHeader) == 4, "BhSavePacketHeader size mismatch");

static void *BhSave_HandleFromU32(u32 value) {
    BhSaveCoreHandle handle = { 0 };

    handle.addr = (uintptr_t)value;
    return handle.ptr;
}

static void BhRumble_SendCommand(s16 cmd, s32 port) {
    void *mesg_raw = &gBhState_0089;
    SaveAndEepromBhRumbleMesg *mesg = mesg_raw;

    mesg->port = port;
    mesg->cmd = cmd;
    osSendMesg(&gBhState_0086, &gBhState_0089, BH_OS_MESG_BLOCK);
}

static void BhRumble_ThreadEntry(void *arg) {
    (void)arg;
    Input_ReadControllers();
}

static u16 BhPacket_SumPayload(const u8 *payload, s32 nbytes) {
    u16 sum = 0;
    s32 i;

    for (i = 0; i < nbytes; i++) {
        sum = (u16)(sum + payload[i]);
    }
    return sum;
}

static void BhPacket_ComputeChecksum(s32 offset, s32 nbytes) {
    void *buf_raw = &gBhState_0077;
    u8 *buf_bytes = buf_raw;
    void *pkt_raw = &buf_bytes[offset];
    BhSavePacketHeader *pkt = pkt_raw;
    const u8 *payload = &buf_bytes[offset + (s32)sizeof(BhSavePacketHeader)];
    u16 sum = BhPacket_SumPayload(payload, nbytes);

    pkt->version = BH_SAVE_PACKET_VERSION;
    pkt->checksum_lo = (u8)(sum & 0xFFU);
    pkt->checksum_hi = (u8)((sum >> 8) & 0xFFU);
}

void Core_Routine_001(s32 port) {
    BhRumble_SendCommand(BH_RUMBLE_CMD_START, port);
}

void Core_Routine_002(s32 port) {
    BhRumble_SendCommand(BH_RUMBLE_CMD_STOP, port);
}

void Core_Routine_003(s32 port) {
    gBhState_0124 = 0;
    BhRumble_SendCommand(BH_RUMBLE_CMD_PROBE, port);
}

void Core_Routine_004(void) {
    void *pfs_raw = &gBhState_0116;
    u8 *pfs_bytes = pfs_raw;

    osContInit(&gBhState_0083, pfs_bytes, NULL);
    osContStartQuery(pfs_raw);
}

void Core_Routine_005(s32 strength, s32 hold_frames, s32 decay_step) {
    if (gBhState_0170 != BH_RUMBLE_LOCKED) {
        gBhState_0119 = (strength & 0xFF) << BH_RUMBLE_STRENGTH_SHIFT;
        gBhState_0120 = decay_step & 0xFF;
        gBhState_0121 = hold_frames & 0xFF;
    }
}

void Core_Routine_006(void) {
    s32 game_state = gBhState_0068;

    if (game_state != gBhState_0125) {
        Core_Routine_003(0);
        game_state = gBhState_0068;
        gBhState_0125 = game_state;
    }

    if ((game_state != BH_RUMBLE_ACTIVE_STATE_1) &&
        (game_state != BH_RUMBLE_ACTIVE_STATE_3) &&
        (game_state != BH_RUMBLE_ACTIVE_STATE_B)) {
        Core_Routine_002(0);
        return;
    }

    if (gBhState_0117 == BH_RUMBLE_PAK_ACTIVE) {
        s32 duty = gBhState_0118;

        gBhConst_0028 = (u32)duty;
        if (gBhState_0122 >= BH_RUMBLE_DECAY_TICK_START) {
            f32 scale = BH_RUMBLE_DECAY_NUMERATOR / (f32)gBhState_0122;
            s32 scaled_duty = (s32)((f32)duty * (scale * scale * scale));

            gBhConst_0028 = (u32)(scaled_duty / 2);
        }

        if ((s32)gBhConst_0028 >= BH_RUMBLE_DUTY_THRESHOLD) {
            Core_Routine_001(0);
        } else {
            Core_Routine_002(0);
        }

        if (gBhState_0118 >= BH_RUMBLE_DUTY_THRESHOLD) {
            gBhState_0118 -= BH_RUMBLE_DUTY_THRESHOLD;
        } else {
            s32 step = gBhState_0119 >> BH_RUMBLE_STRENGTH_SHIFT;

            gBhState_0118 += (step * step * step) / BH_RUMBLE_ACCUM_DIVISOR;
        }

        if (gBhState_0121 > 0) {
            gBhState_0121 -= 1;
        } else if (gBhState_0120 < gBhState_0119) {
            gBhState_0119 -= gBhState_0120;
        } else {
            gBhState_0120 = 0;
            gBhState_0119 = 0;
        }

        gBhState_0122 += 1;
        if (gBhState_0118 >= BH_RUMBLE_DUTY_THRESHOLD) {
            gBhState_0123 = 0;
        } else {
            gBhState_0123 += 1;
            if (gBhState_0123 >= BH_RUMBLE_IDLE_RESET_TICKS) {
                gBhState_0122 = 0;
            }
        }
    } else {
        gBhState_0124 += 1;
        if (gBhState_0124 == BH_RUMBLE_REPROBE_TICKS) {
            Boot_Routine_004();
            gBhState_0124 = 0;
        }
    }
}

void Core_Routine_007(s32 demo_stream_ptr) {
    gBhState_0082 = demo_stream_ptr;
}

void Core_Routine_008(s32 save_enabled) {
    gBhState_0126 = save_enabled;
}

s32 Core_Routine_009(void) {
    return gBhState_0126;
}

void Save_InitEepromManager(void) {
    void *cont_init_raw = osPfsInitPak;
    BhContInitFn cont_init_fn = cont_init_raw;
    void *cont_reset_raw = osContReset;
    BhContResetFn cont_reset_fn = cont_reset_raw;
    BhContStatus cont_status[BH_MAX_CONTROLLERS];
    u8 cont_pattern = 0;

    gBhState_0056 = 1;
    gBhState_0126 = 1;
    gBhState_0098 = BH_DEMO_ABORT_INIT_MASK;

    osCreateMesgQueue(&gBhState_0086, &gBhState_0087, BH_RUMBLE_MESG_QUEUE_LEN);
    osCreateThread(&gBhState_0088, BH_RUMBLE_THREAD_ID, BhRumble_ThreadEntry, NULL,
                   &gBhState_0089, BH_RUMBLE_THREAD_PRI);
    osStartThread(&gBhState_0088);

    osCreateMesgQueue(&gBhState_0083, &gBhState_0085, BH_SI_MESG_QUEUE_LEN);
    osSetEventMesg(BH_OS_EVENT_SI, &gBhState_0083, BhSave_HandleFromU32(gBhState_0084));
    cont_init_fn(&gBhState_0083, &cont_pattern, cont_status);

    gBhState_0090 = 1;
    if (cont_status[0].err_no == BH_CONT_ERR_NO_RESPONSE) {
        gBhState_0090 = 0;
    }

    gBhState_0115 = (u8)osEepromProbe(&gBhState_0083);
    gBhState_0127 = 0;
    cont_reset_fn(BH_CONT_RESET_MODE);
    Core_Routine_024();
    osSendMesg(&gBhState_0321, NULL, BH_OS_MESG_NOBLOCK);

    gBhState_0107 = 0;
    gBhState_0108 = 1;
    gBhState_0109 = 0;
    gBhState_0110 = 0;
    gBhState_0124 = 0;
    gBhState_0117 = 0;

    if (((cont_pattern & BH_CONT_PORT0_BIT) != 0U) &&
        ((cont_status[0].type & BH_CONT_TYPE_JOYPORT) != 0U) &&
        ((cont_status[0].status & BH_CONT_CARD_ON) != 0U)) {
        Boot_Routine_004();
    }
}

/* Matches void(void) signature in bh_prototypes.h; binary callers pass (offset, nbytes) to BhPacket_ComputeChecksum. */
void BhPacket_FinalizeChecksum(void) {
    BhPacket_ComputeChecksum(0, BH_SAVE_PACKET_DATA_SIZE);
}

s32 Core_Routine_010(s32 offset, s32 nbytes) {
    void *buf_raw = &gBhState_0077;
    u8 *buf_bytes = buf_raw;
    void *pkt_raw = &buf_bytes[offset];
    const BhSavePacketHeader *pkt = pkt_raw;
    const u8 *payload = &buf_bytes[offset + (s32)sizeof(BhSavePacketHeader)];
    u16 expected_sum;
    u16 actual_sum;

    if (pkt->version != BH_SAVE_PACKET_VERSION) {
        osSyncPrintf("Version %d failed\n", pkt->version);
        return 0;
    }

    expected_sum = (u16)(((u16)pkt->checksum_hi << 8) | (u16)pkt->checksum_lo);
    actual_sum = BhPacket_SumPayload(payload, nbytes);
    if (actual_sum != expected_sum) {
        osSyncPrintf("Checksum failed\n");
        return 0;
    }

    return 1;
}
