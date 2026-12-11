#include "port/savestate.h"
#include "port/settings.h"

#include "miniz.h"
#include "ultramodern/ultramodern.hpp"

#include <atomic>
#include <cstdio>
#include <cstring>
#include <vector>

struct BhActiveOverlay {
    uint32_t rom_addr;
    int32_t ram_addr;
    uint32_t size;
};

size_t bh_overlays_snapshot(BhActiveOverlay *out, size_t max_count);
void bh_overlays_restore(const BhActiveOverlay *entries, size_t count);

namespace {
constexpr uint32_t kSaveMagic = 0x53534842u; /* "BHSS" */
constexpr uint32_t kSaveVersion = 2;
constexpr uint32_t kRdramSize = 0x00800000u; /* 8 MB Expansion Pak RDRAM */
constexpr uint32_t kMaxSavedOverlays = 64;
constexpr uint32_t kLowMemPreserveEnd = 0x00000400u;

struct SaveHeader {
    uint32_t magic;
    uint32_t version;
    uint32_t rdram_size;
    uint32_t overlay_count;
    BhActiveOverlay overlays[kMaxSavedOverlays];
    mz_ulong compressed_size;
    mz_ulong uncompressed_size;
};

std::atomic<bool> g_save_requested{false};
std::atomic<bool> g_load_requested{false};
std::atomic<bool> g_has_saved_ok{false};
std::atomic<bool> g_has_loaded_ok{false};
char g_save_path[512] = "userdata/savestates/quick_save.bhss";
} // namespace

void BhSaveState_Init(const char *savestate_dir) {
    if (savestate_dir && savestate_dir[0]) {
        port_ensure_dir(savestate_dir);
        snprintf(g_save_path, sizeof(g_save_path), "%s/quick_save.bhss", savestate_dir);
    } else {
        port_ensure_dir("userdata/savestates");
    }
}

const char *BhSaveState_GetPath(void) {
    return g_save_path;
}

void BhSaveState_RequestSave(void) {
    g_save_requested.store(true);
}

void BhSaveState_RequestLoad(void) {
    g_load_requested.store(true);
}

bool BhSaveState_HasSaved(void) {
    return g_has_saved_ok.load();
}

bool BhSaveState_HasLoaded(void) {
    return g_has_loaded_ok.load();
}

bool BhSaveState_QuickSaveNow(uint8_t *rdram, char *err_buf, size_t err_cap) {
    if (!rdram) {
        if (err_buf && err_cap) snprintf(err_buf, err_cap, "No RDRAM buffer available.");
        return false;
    }

    std::vector<uint8_t> snapshot;
    if (!ultramodern::savestate_capture_rdram(rdram, snapshot) || snapshot.size() != kRdramSize) {
        if (err_buf && err_cap) snprintf(err_buf, err_cap, "Failed to capture quiescent RDRAM snapshot.");
        return false;
    }

    SaveHeader hdr{};
    hdr.magic = kSaveMagic;
    hdr.version = kSaveVersion;
    hdr.rdram_size = kRdramSize;
    hdr.overlay_count = static_cast<uint32_t>(bh_overlays_snapshot(hdr.overlays, kMaxSavedOverlays));
    hdr.uncompressed_size = kRdramSize;

    mz_ulong dst_bound = compressBound(kRdramSize);
    std::vector<uint8_t> comp(dst_bound);
    mz_ulong comp_len = dst_bound;
    int zrc = compress2(comp.data(), &comp_len, snapshot.data(), kRdramSize, MZ_BEST_SPEED);
    if (zrc != MZ_OK) {
        if (err_buf && err_cap) snprintf(err_buf, err_cap, "miniz compress2 failed (%d).", zrc);
        return false;
    }
    hdr.compressed_size = comp_len;

    FILE *f = fopen(g_save_path, "wb");
    if (!f) {
        if (err_buf && err_cap) snprintf(err_buf, err_cap, "Unable to open '%s' for writing.", g_save_path);
        return false;
    }
    bool ok = (fwrite(&hdr, 1, sizeof(hdr), f) == sizeof(hdr)) &&
              (fwrite(comp.data(), 1, comp_len, f) == comp_len);
    fclose(f);
    if (!ok) {
        if (err_buf && err_cap) snprintf(err_buf, err_cap, "Write failed for '%s'.", g_save_path);
        return false;
    }
    g_has_saved_ok.store(true);
    if (err_buf && err_cap) snprintf(err_buf, err_cap, "Saved %u overlays -> %s", hdr.overlay_count, g_save_path);
    return true;
}

bool BhSaveState_QuickLoadNow(uint8_t *rdram, uint32_t current_sp, char *err_buf, size_t err_cap) {
    if (!rdram) {
        if (err_buf && err_cap) snprintf(err_buf, err_cap, "No RDRAM buffer available.");
        return false;
    }

    FILE *f = fopen(g_save_path, "rb");
    if (!f) {
        if (err_buf && err_cap) snprintf(err_buf, err_cap, "Savestate '%s' not found.", g_save_path);
        return false;
    }

    SaveHeader hdr{};
    if (fread(&hdr, 1, sizeof(hdr), f) != sizeof(hdr) ||
        hdr.magic != kSaveMagic || hdr.version != kSaveVersion ||
        hdr.rdram_size != kRdramSize || hdr.uncompressed_size != kRdramSize ||
        hdr.compressed_size == 0 || hdr.compressed_size > kRdramSize * 2u ||
        hdr.overlay_count > kMaxSavedOverlays) {
        fclose(f);
        if (err_buf && err_cap) snprintf(err_buf, err_cap, "Invalid savestate header in '%s'.", g_save_path);
        return false;
    }

    std::vector<uint8_t> comp(hdr.compressed_size);
    if (fread(comp.data(), 1, hdr.compressed_size, f) != hdr.compressed_size) {
        fclose(f);
        if (err_buf && err_cap) snprintf(err_buf, err_cap, "Truncated savestate '%s'.", g_save_path);
        return false;
    }
    fclose(f);

    std::vector<uint8_t> raw(kRdramSize);
    mz_ulong dst_len = kRdramSize;
    int zrc = uncompress(raw.data(), &dst_len, comp.data(), hdr.compressed_size);
    if (zrc != MZ_OK || dst_len != kRdramSize) {
        if (err_buf && err_cap) snprintf(err_buf, err_cap, "miniz uncompress failed (%d).", zrc);
        return false;
    }

    const ultramodern::SavestatePreservedRange lowmem_range{ 0x80000000u, kLowMemPreserveEnd };
    if (!ultramodern::savestate_restore_rdram(rdram, raw.data(), kRdramSize, current_sp, &lowmem_range, 1)) {
        if (err_buf && err_cap) snprintf(err_buf, err_cap, "Failed to restore RDRAM savestate safely.");
        return false;
    }
    bh_overlays_restore(hdr.overlays, hdr.overlay_count);

    g_has_loaded_ok.store(true);
    if (err_buf && err_cap) snprintf(err_buf, err_cap, "Loaded %u overlays from %s", hdr.overlay_count, g_save_path);
    return true;
}

void BhSaveState_PollPending(uint8_t *rdram, uint32_t current_sp) {
    if (g_save_requested.exchange(false)) {
        char msg[256] = {0};
        bool ok = BhSaveState_QuickSaveNow(rdram, msg, sizeof(msg));
        fprintf(stderr, "[SaveState] QuickSave %s: %s\n", ok ? "OK" : "FAIL", msg);
    }
    if (g_load_requested.exchange(false)) {
        char msg[256] = {0};
        bool ok = BhSaveState_QuickLoadNow(rdram, current_sp, msg, sizeof(msg));
        fprintf(stderr, "[SaveState] QuickLoad %s: %s\n", ok ? "OK" : "FAIL", msg);
    }
}
