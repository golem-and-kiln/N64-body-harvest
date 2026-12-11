#include "librecomp/overlays.hpp"
#include "librecomp/addresses.hpp"
#include "recomp.h"
#include "librecomp_funcs.h"
#undef osEPiStartDma_recomp
#undef osPiStartDma_recomp
#undef osContStartReadData_recomp
extern "C" void osPiStartDma_recomp(uint8_t *rdram, recomp_context *ctx);
extern "C" void osEPiStartDma_recomp(uint8_t *rdram, recomp_context *ctx);
extern "C" void osContStartReadData_recomp(uint8_t *rdram, recomp_context *ctx);
extern "C" void unload_overlay_by_id(uint32_t id);

#include "../recomp/generated/recomp_overlays.inl"

#include <cstdio>
#include <cstring>
#include <mutex>
#include <vector>

struct BhActiveOverlay {
    uint32_t rom_addr;
    int32_t ram_addr;
    uint32_t size;
};

namespace {
std::mutex g_ovl_mutex;
std::vector<BhActiveOverlay> g_active_overlays;

static const char *overlay_name_for_rom(uint32_t rom_addr) {
    switch (rom_addr) {
    case 0x040720u: return "ovl_frontend";
    case 0x07F220u: return "ovl_game";
    case 0x158330u: return "ovl_cutscene";
    case 0x18D7E0u: return "era_greece";
    case 0x1ED9E0u: return "era_java";
    case 0x254410u: return "era_america";
    case 0x2B7100u: return "era_siberia";
    case 0x318E20u: return "era_comet";
    default: return "ovl";
    }
}

static void track_active_overlay(uint32_t rom_addr, int32_t ram_addr, uint32_t size) {
    const uint32_t ram_start = static_cast<uint32_t>(ram_addr);
    const uint32_t ram_end = ram_start + size;
    for (auto it = g_active_overlays.begin(); it != g_active_overlays.end();) {
        const uint32_t it_start = static_cast<uint32_t>(it->ram_addr);
        const uint32_t it_end = it_start + it->size;
        if ((ram_start < it_end && ram_end > it_start) || (it->rom_addr == rom_addr)) {
            it = g_active_overlays.erase(it);
        } else {
            ++it;
        }
    }
    g_active_overlays.push_back(BhActiveOverlay{rom_addr, ram_addr, size});
}

static void unload_section_by_rom(uint32_t rom_addr) {
    for (size_t id = 0; id < ARRLEN(overlay_sections_by_index); id++) {
        const int sec_idx = overlay_sections_by_index[id];
        if (sec_idx >= 0 && static_cast<size_t>(sec_idx) < num_sections &&
            section_table[sec_idx].rom_addr == rom_addr) {
            unload_overlay_by_id(static_cast<uint32_t>(id));
            return;
        }
    }
}

static void unload_overlapping_overlays_locked(int32_t ram_addr, uint32_t size) {
    const uint32_t ram_start = static_cast<uint32_t>(ram_addr);
    const uint32_t ram_end = ram_start + size;
    for (auto it = g_active_overlays.begin(); it != g_active_overlays.end();) {
        const uint32_t it_start = static_cast<uint32_t>(it->ram_addr);
        const uint32_t it_end = it_start + it->size;
        if (ram_start < it_end && ram_end > it_start) {
            unload_section_by_rom(it->rom_addr);
            it = g_active_overlays.erase(it);
        } else {
            ++it;
        }
    }
}

static void maybe_load_section_for_dma(uint32_t rom_addr, int32_t dram_addr, uint32_t dma_size) {
    if (rom_addr <= 0x00001000u || dma_size == 0u) {
        return;
    }
    /* Body Harvest loads overlays directly from ROM offsets [0x040720..0x350000] into KSEG0 0x80070270 or 0x802D4CD0 */
    const uint32_t ram_u32 = static_cast<uint32_t>(dram_addr);
    const uint32_t norm_ram = (ram_u32 & 0x1FFFFFFFu) | 0x80000000u;
    for (size_t i = 1; i < num_sections; i++) {
        const SectionTableEntry &sec = section_table[i];
        if (sec.rom_addr >= rom_addr && sec.rom_addr < rom_addr + dma_size) {
            const int32_t target_ram = static_cast<int32_t>(norm_ram + (sec.rom_addr - rom_addr));
            std::lock_guard<std::mutex> lock(g_ovl_mutex);
            unload_overlapping_overlays_locked(target_ram, sec.size);
            load_overlays(sec.rom_addr, target_ram, sec.size);
            track_active_overlay(sec.rom_addr, target_ram, sec.size);
            fprintf(stderr, "[Ovl] DMA loaded '%s' rom=0x%06X -> vram=0x%08X (sz=0x%X)\n",
                    overlay_name_for_rom(sec.rom_addr),
                    sec.rom_addr, static_cast<uint32_t>(target_ram), sec.size);
        }
    }
}
} // namespace

void bh_overlays_register(void) {
    recomp::overlays::overlay_section_table_data_t sections{};
    sections.code_sections = section_table;
    sections.num_code_sections = num_sections;
    sections.total_num_sections = num_sections;

    recomp::overlays::overlays_by_index_t ovls{};
    ovls.table = overlay_sections_by_index;
    ovls.len = ARRLEN(overlay_sections_by_index);

    recomp::overlays::register_overlays(sections, ovls);
}

void bh_overlays_ensure_main_loaded(void) {
    /* librecomp init() pre-loads every section in the first 1 MB of ROM [0x1000..0x101000),
       which spuriously registers ovl_frontend (0x040720 -> 0x8003FB20) and ovl_game
       (0x07F220 -> 0x8007E620). Unload all non-.main overlays before game boot so only
       section 0 (.main) is resident until real PI DMA loads an overlay. */
    std::lock_guard<std::mutex> lock(g_ovl_mutex);
    for (size_t id = 0; id < ARRLEN(overlay_sections_by_index); id++) {
        unload_overlay_by_id(static_cast<uint32_t>(id));
    }
    g_active_overlays.clear();
}

size_t bh_overlays_snapshot(BhActiveOverlay *out, size_t max_count) {
    std::lock_guard<std::mutex> lock(g_ovl_mutex);
    const size_t n = (g_active_overlays.size() < max_count) ? g_active_overlays.size() : max_count;
    if (out && n > 0) {
        memcpy(out, g_active_overlays.data(), n * sizeof(BhActiveOverlay));
    }
    return n;
}

void bh_overlays_restore(const BhActiveOverlay *entries, size_t count) {
    std::lock_guard<std::mutex> lock(g_ovl_mutex);
    for (size_t id = 0; id < ARRLEN(overlay_sections_by_index); id++) {
        unload_overlay_by_id(static_cast<uint32_t>(id));
    }
    g_active_overlays.clear();

    if (!entries) return;
    for (size_t i = 0; i < count; i++) {
        load_overlays(entries[i].rom_addr, entries[i].ram_addr, entries[i].size);
        g_active_overlays.push_back(entries[i]);
    }
}

extern "C" uint32_t bh_overlays_find_ram_by_rom(uint32_t rom_addr) {
    std::lock_guard<std::mutex> lock(g_ovl_mutex);
    for (const auto &ovl : g_active_overlays) {
        if (ovl.rom_addr == rom_addr) {
            return static_cast<uint32_t>(ovl.ram_addr);
        }
    }
    return 0u;
}

extern "C" void bh_osPiStartDma_bridge(uint8_t *rdram, recomp_context *ctx) {
    /* Legacy osPiStartDma: r4=mb, r5=pri, r6=dir, r7=devAddr, stack+0x10=dramAddr, +0x14=size */
    if (rdram && ctx) {
        const int32_t dir = static_cast<int32_t>(ctx->r6);
        const uint32_t rom_addr = static_cast<uint32_t>(ctx->r7) & 0x0FFFFFFFu;
        const int32_t dram_addr = MEM_W(0x10, ctx->r29);
        const uint32_t dma_size = static_cast<uint32_t>(MEM_W(0x14, ctx->r29));
        if (dir == 0 /* OS_READ */) {
            maybe_load_section_for_dma(rom_addr, dram_addr, dma_size);
        }
    }
    osPiStartDma_recomp(rdram, ctx);
}

extern "C" void bh_osEPiStartDma_bridge(uint8_t *rdram, recomp_context *ctx) {
    if (rdram && ctx) {
        const int32_t dir = static_cast<int32_t>(ctx->r6);
        const uint32_t mb_vram = static_cast<uint32_t>(ctx->r5);
        if (dir == 0 && mb_vram != 0u) {
            const gpr mb = static_cast<gpr>(static_cast<int32_t>(mb_vram));
            const int32_t dram_addr = MEM_W(0x8, mb);
            const uint32_t rom_addr = static_cast<uint32_t>(MEM_W(0xC, mb)) & 0x0FFFFFFFu;
            const uint32_t dma_size = static_cast<uint32_t>(MEM_W(0x10, mb));
            maybe_load_section_for_dma(rom_addr, dram_addr, dma_size);
        }
    }
    osEPiStartDma_recomp(rdram, ctx);
}

extern "C" void bh_hook_overlay_load(uint8_t *rdram, recomp_context *ctx) {
    (void)rdram;
    (void)ctx;
    /* Overlay registration is handled directly inside bh_osPiStartDma_bridge when DMA completes */
}
