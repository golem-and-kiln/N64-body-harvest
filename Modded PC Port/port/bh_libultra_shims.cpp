#include "recomp.h"
#include "librecomp_funcs.h"
#undef osPfsInitPak_recomp
#undef osStopThread_recomp
#include "librecomp/game.hpp"
#include "port/savestate.h"

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>

static std::atomic<bool> g_bh_si_read_pending{false};

extern "C" {

void BhInputBridge_PollNow(void);
void osPfsInitPak_recomp(uint8_t *rdram, recomp_context *ctx);
void osStopThread_recomp(uint8_t *rdram, recomp_context *ctx);

void bh_osPfsInitPak_bridge(uint8_t *rdram, recomp_context *ctx) {
    osPfsInitPak_recomp(rdram, ctx);
}

void bh_osStopThread_bridge(uint8_t *rdram, recomp_context *ctx) {
    osStopThread_recomp(rdram, ctx);
}

/*
 * Async VI-paced SI controller read bridge:
 * Body Harvest's controller thread (func_80002EF8, pri=5) loops forever calling
 * osContStartReadData -> osRecvMesg. Because stock ultramodern posts the SI
 * completion message synchronously before osContStartReadData returns, pri=5
 * never blocks in osRecvMesg and starves the main thread (func_8000FE50, pri=4).
 * Deferring send_si_message() to the next VI retrace restores real N64 blocking.
 */
void bh_osContStartReadData_bridge(uint8_t *rdram, recomp_context *ctx) {
    BhSaveState_PollPending(rdram, ctx ? static_cast<uint32_t>(ctx->r29) : 0u);
    BhInputBridge_PollNow();
    g_bh_si_read_pending.store(true, std::memory_order_release);
    if (ctx) {
        ctx->r2 = 0;
    }
}

bool bh_consume_si_read_pending(void) {
    return g_bh_si_read_pending.exchange(false, std::memory_order_acq_rel);
}

void bh_hook_poll_savestate(uint8_t *rdram, recomp_context *ctx) {
    BhSaveState_PollPending(rdram, ctx ? static_cast<uint32_t>(ctx->r29) : 0u);
}

void bh_osSyncPrintf_noop(uint8_t *rdram, recomp_context *ctx) {
    (void)rdram;
    (void)ctx;
}

void bh_osMapTLBRdb_ignore(uint8_t *rdram, recomp_context *ctx) {
    (void)rdram;
    (void)ctx;
}

/* Recompiled C runtime / libm hooks flagged in N64Recomp::renamed_funcs */
void bzero_recomp(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const uint32_t dst = static_cast<uint32_t>(ctx->r4);
    const uint32_t len = static_cast<uint32_t>(ctx->r5);
    const gpr base = static_cast<gpr>(static_cast<int32_t>(dst));
    for (uint32_t i = 0; i < len; i++) {
        MEM_B(i, base) = 0;
    }
}

void sqrtf_recomp(uint8_t *rdram, recomp_context *ctx) {
    (void)rdram;
    if (!ctx) return;
    ctx->f0.fl = std::sqrtf(ctx->f12.fl);
}

void sinf_recomp(uint8_t *rdram, recomp_context *ctx) {
    (void)rdram;
    if (!ctx) return;
    ctx->f0.fl = std::sinf(ctx->f12.fl);
}

void cosf_recomp(uint8_t *rdram, recomp_context *ctx) {
    (void)rdram;
    if (!ctx) return;
    ctx->f0.fl = std::cosf(ctx->f12.fl);
}

/* Internal libultra helpers that may be referenced by un-ignored libaudio/pi code */
void __osEPiRawStartDma_recomp(uint8_t *rdram, recomp_context *ctx) {
    if (rdram && ctx) {
        const gpr dram = ctx->r5;
        const uint32_t dev_addr = static_cast<uint32_t>(ctx->r6) & 0x0FFFFFFFu;
        const uint32_t size = static_cast<uint32_t>(ctx->r7);
        if (static_cast<int32_t>(ctx->r4) == 0 /* OS_READ */) {
            recomp::do_rom_read(rdram, dram, dev_addr, size);
        }
    }
    if (ctx) ctx->r2 = 0;
}

void __osEnqueueThread_recomp(uint8_t *rdram, recomp_context *ctx) {
    (void)rdram;
    (void)ctx;
}

void __osExceptionReturn(uint8_t *rdram, recomp_context *ctx) {
    (void)rdram;
    (void)ctx;
}

void __osPopThread_recomp(uint8_t *rdram, recomp_context *ctx) {
    (void)rdram;
    if (ctx) ctx->r2 = 0;
}

void bcopy_recomp(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const uint32_t src = static_cast<uint32_t>(ctx->r4);
    const uint32_t dst = static_cast<uint32_t>(ctx->r5);
    const uint32_t len = static_cast<uint32_t>(ctx->r6);
    if (len == 0 || src == dst) return;
    const gpr src_base = static_cast<gpr>(static_cast<int32_t>(src));
    const gpr dst_base = static_cast<gpr>(static_cast<int32_t>(dst));
    if (dst > src && dst < src + len) {
        for (uint32_t i = len; i > 0; i--) {
            MEM_B(i - 1, dst_base) = MEM_B(i - 1, src_base);
        }
    } else {
        for (uint32_t i = 0; i < len; i++) {
            MEM_B(i, dst_base) = MEM_B(i, src_base);
        }
    }
}

void osPiReadIo_recomp(uint8_t *rdram, recomp_context *ctx) {
    if (rdram && ctx && ctx->r5 != 0) {
        const uint32_t phys = static_cast<uint32_t>(ctx->r4) & 0x1FFFFFFFu;
        if (phys >= 0x10000000u && phys < 0x18000000u) {
            recomp::do_rom_read(rdram, ctx->r5, phys - 0x10000000u, 4);
        } else {
            MEM_W(0, static_cast<gpr>(static_cast<int32_t>(ctx->r5))) = 0;
        }
    }
    if (ctx) ctx->r2 = 0;
}

void osPiWriteIo_recomp(uint8_t *rdram, recomp_context *ctx) {
    (void)rdram;
    if (ctx) ctx->r2 = 0;
}

void osGetIntMask_recomp(uint8_t *rdram, recomp_context *ctx) {
    (void)rdram;
    if (ctx) ctx->r2 = 0x00003FFFu;
}

void __osSpDeviceBusy_recomp(uint8_t *rdram, recomp_context *ctx) { (void)rdram; if (ctx) ctx->r2 = 0; }
void __osSpSetStatus_recomp(uint8_t *rdram, recomp_context *ctx)  { (void)rdram; (void)ctx; }
void __osSiDeviceBusy_recomp(uint8_t *rdram, recomp_context *ctx) { (void)rdram; if (ctx) ctx->r2 = 0; }
void __osSiRawStartDma_recomp(uint8_t *rdram, recomp_context *ctx){ (void)rdram; if (ctx) ctx->r2 = 0; }
void __osContRamRead_recomp(uint8_t *rdram, recomp_context *ctx)  { (void)rdram; if (ctx) ctx->r2 = 0; }
void __osContRamWrite_recomp(uint8_t *rdram, recomp_context *ctx) { (void)rdram; if (ctx) ctx->r2 = 0; }
void __osPfsRWInode_recomp(uint8_t *rdram, recomp_context *ctx)   { (void)rdram; if (ctx) ctx->r2 = 0; }
void __osPfsSelectBank_recomp(uint8_t *rdram, recomp_context *ctx){ (void)rdram; if (ctx) ctx->r2 = 0; }

} // extern "C"
