#include "port/overlay.h"
#include "port/bug_media.h"

#include "cJSON.h"
#include "miniz.h"

#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <direct.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif
size_t BhAudio_CopyRecentPcm(int16_t *out_interleaved,
                              size_t max_frames,
                              uint32_t *out_sample_rate,
                              uint32_t *out_channels);
#ifdef __cplusplus
}
#endif

static char g_reports_dir[512] = "userdata/reports";
static char g_settings_path[512] = "userdata/settings.json";
static bool g_active = false;
static char g_rep_id[64] = {0};
static char g_stage_dir[640] = {0};
static bool g_has_shot = false;
static bool g_has_aud = false;
static uint64_t g_shot_bytes = 0;
static uint64_t g_aud_bytes = 0;
static uint64_t g_base_bytes = 0;
static char g_timestamp_utc[40] = {0};
static char g_rom_id[32] = "NBHE";
static char g_rom_title[64] = "Body Harvest";
static char g_gfx_api[32] = "vulkan";
static uint64_t g_dl_count = 0;
static uint64_t g_frame_count = 0;
static uint64_t g_audio_calls = 0;

static void make_dir_recursive(const char *path) {
    port_ensure_dir(path);
}

static uint64_t file_size_bytes(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fclose(f);
    return (sz > 0) ? (uint64_t)sz : 0;
}

static void delete_file_utf8(const char *path) {
    if (!path || !path[0]) return;
#ifdef _WIN32
    wchar_t wp[1024];
    if (MultiByteToWideChar(CP_UTF8, 0, path, -1, wp, 1024) > 0) {
        DeleteFileW(wp);
        return;
    }
#endif
    remove(path);
}

static void cleanup_stage_dir(void) {
    if (!g_stage_dir[0]) return;
    static const char *const files[] = {
        "screenshot.jpg", "audio_last20s.wav", "system.txt", "state.json", "settings.json", "note.txt"
    };
    char fp[768];
    for (size_t i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
        snprintf(fp, sizeof(fp), "%s/%s", g_stage_dir, files[i]);
        delete_file_utf8(fp);
    }
#ifdef _WIN32
    wchar_t wd[1024];
    if (MultiByteToWideChar(CP_UTF8, 0, g_stage_dir, -1, wd, 1024) > 0) {
        RemoveDirectoryW(wd);
    }
#else
    rmdir(g_stage_dir);
#endif
    g_stage_dir[0] = '\0';
}

void BhBugReport_Init(const char *reports_dir, const char *settings_path) {
    if (reports_dir && reports_dir[0]) {
        snprintf(g_reports_dir, sizeof(g_reports_dir), "%s", reports_dir);
    }
    if (settings_path && settings_path[0]) {
        snprintf(g_settings_path, sizeof(g_settings_path), "%s", settings_path);
    }
    make_dir_recursive(g_reports_dir);
}

bool BhBugReport_Begin(const uint8_t *rgba,
                        int shot_w,
                        int shot_h,
                        int shot_pitch,
                        const BhPortSettings *settings,
                        const BhOverlayStats *stats) {
    if (g_active) {
        BhBugReport_Cancel();
    }
    make_dir_recursive(g_reports_dir);

    time_t now = time(NULL);
    struct tm tm_utc;
    struct tm tm_loc;
#ifdef _WIN32
    gmtime_s(&tm_utc, &now);
    localtime_s(&tm_loc, &now);
#else
    gmtime_r(&now, &tm_utc);
    localtime_r(&now, &tm_loc);
#endif
    strftime(g_timestamp_utc, sizeof(g_timestamp_utc), "%Y-%m-%dT%H:%M:%SZ", &tm_utc);
    snprintf(g_rep_id, sizeof(g_rep_id), "%04d%02d%02d_%02d%02d%02d",
             tm_loc.tm_year + 1900, tm_loc.tm_mon + 1, tm_loc.tm_mday,
             tm_loc.tm_hour, tm_loc.tm_min, tm_loc.tm_sec);
    snprintf(g_stage_dir, sizeof(g_stage_dir), "%s/.stage_%s", g_reports_dir, g_rep_id);
    make_dir_recursive(g_stage_dir);

    g_has_shot = false;
    g_has_aud = false;
    g_shot_bytes = 0;
    g_aud_bytes = 0;
    g_base_bytes = 0;

    if (stats) {
        if (stats->rom_id && stats->rom_id[0]) snprintf(g_rom_id, sizeof(g_rom_id), "%s", stats->rom_id);
        if (stats->rom_title && stats->rom_title[0]) snprintf(g_rom_title, sizeof(g_rom_title), "%s", stats->rom_title);
        if (stats->graphics_api && stats->graphics_api[0]) snprintf(g_gfx_api, sizeof(g_gfx_api), "%s", stats->graphics_api);
        g_dl_count = stats->dl_count;
        g_frame_count = stats->frame_count;
        g_audio_calls = stats->audio_calls;
    }

    char path_buf[768];

    if (rgba && shot_w > 0 && shot_h > 0 && shot_pitch > 0) {
        (void)shot_pitch;
        snprintf(path_buf, sizeof(path_buf), "%s/screenshot.jpg", g_stage_dir);
        if (port_bug_write_jpeg(path_buf,
                                (const uint32_t *)rgba,
                                (uint32_t)shot_w,
                                (uint32_t)shot_h,
                                1280u,
                                720u,
                                82,
                                200u * 1024u)) {
            g_shot_bytes = file_size_bytes(path_buf);
            g_has_shot = (g_shot_bytes > 0);
        }
    }

    const size_t max_pcm_frames = 48000u * 20u;
    int16_t *pcm = (int16_t *)malloc(max_pcm_frames * 2u * sizeof(int16_t));
    if (pcm) {
        uint32_t srate = 32000;
        uint32_t ch = 2;
        size_t got = BhAudio_CopyRecentPcm(pcm, max_pcm_frames, &srate, &ch);
        if (got > 0 && ch == 2) {
            snprintf(path_buf, sizeof(path_buf), "%s/audio_last20s.wav", g_stage_dir);
            if (port_bug_write_ima_adpcm_wav_rate(path_buf, pcm, (uint32_t)got, srate, 20u)) {
                g_aud_bytes = file_size_bytes(path_buf);
                g_has_aud = (g_aud_bytes > 0);
            }
        }
        free(pcm);
    }

    /* system.txt */
    snprintf(path_buf, sizeof(path_buf), "%s/system.txt", g_stage_dir);
    FILE *fsys = fopen(path_buf, "wb");
    if (fsys) {
        fprintf(fsys, "Body Harvest (U) [!] PC Port — Bug Report %s\n", g_rep_id);
        fprintf(fsys, "Timestamp UTC: %s\n", g_timestamp_utc);
        fprintf(fsys, "Platform: %s | CPUs: %d | RAM: %d MB\n",
                SDL_GetPlatform(), SDL_GetCPUCount(), SDL_GetSystemRAM());
        fprintf(fsys, "Cart: %s (%s)\n", g_rom_id, g_rom_title);
        fprintf(fsys, "Graphics API: %s | Frames: %llu | Display Lists: %llu | Audio Buffers: %llu\n",
                g_gfx_api, (unsigned long long)g_frame_count,
                (unsigned long long)g_dl_count, (unsigned long long)g_audio_calls);
        fclose(fsys);
        g_base_bytes += file_size_bytes(path_buf);
    }

    /* state.json */
    snprintf(path_buf, sizeof(path_buf), "%s/state.json", g_stage_dir);
    cJSON *st = cJSON_CreateObject();
    if (st) {
        cJSON_AddStringToObject(st, "report_id", g_rep_id);
        cJSON_AddStringToObject(st, "timestamp_utc", g_timestamp_utc);
        cJSON_AddStringToObject(st, "game", g_rom_title);
        cJSON_AddStringToObject(st, "rom_id", g_rom_id);
        cJSON_AddStringToObject(st, "graphics_api", g_gfx_api);
        cJSON_AddNumberToObject(st, "frames", (double)g_frame_count);
        cJSON_AddNumberToObject(st, "display_lists", (double)g_dl_count);
        cJSON_AddNumberToObject(st, "audio_calls", (double)g_audio_calls);
        if (settings) {
            cJSON_AddStringToObject(st, "profile", settings->controls.profile_name);
            cJSON_AddBoolToObject(st, "widescreen", settings->video.widescreen);
            cJSON_AddNumberToObject(st, "internal_scale", settings->video.internal_scale);
        }
        char *txt = cJSON_Print(st);
        cJSON_Delete(st);
        if (txt) {
            FILE *fst = fopen(path_buf, "wb");
            if (fst) {
                fwrite(txt, 1, strlen(txt), fst);
                fclose(fst);
                g_base_bytes += file_size_bytes(path_buf);
            }
            cJSON_free(txt);
        }
    }

    /* settings.json snapshot */
    if (settings) {
        snprintf(path_buf, sizeof(path_buf), "%s/settings.json", g_stage_dir);
        if (port_settings_save(path_buf, settings)) {
            g_base_bytes += file_size_bytes(path_buf);
        }
    } else if (g_settings_path[0]) {
        g_base_bytes += file_size_bytes(g_settings_path);
    }

    g_active = true;
    return true;
}

static void add_file_to_zip(mz_zip_archive *zip, const char *arc_name, const char *disk_path) {
    FILE *f = fopen(disk_path, "rb");
    if (!f) return;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    rewind(f);
    if (sz >= 0) {
        void *buf = malloc((size_t)(sz > 0 ? sz : 1));
        if (buf) {
            size_t n = (sz > 0) ? fread(buf, 1, (size_t)sz, f) : 0;
            mz_zip_writer_add_mem(zip, arc_name, buf, n, MZ_BEST_COMPRESSION);
            free(buf);
        }
    }
    fclose(f);
}

bool BhBugReport_Save(const char *note,
                       bool include_shot,
                       bool include_audio,
                       char *out_zip_path,
                       size_t out_zip_cap) {
    if (!g_active) return false;

    char note_path[768];
    snprintf(note_path, sizeof(note_path), "%s/note.txt", g_stage_dir);
    FILE *fn = fopen(note_path, "wb");
    if (fn) {
        const char *txt = (note && note[0]) ? note : "(No description provided)";
        fprintf(fn, "%s\n", txt);
        fclose(fn);
    }

    char zip_path[768];
    snprintf(zip_path, sizeof(zip_path), "%s/golem_br-bh-%s.zip", g_reports_dir, g_rep_id);

    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    if (!mz_zip_writer_init_file(&zip, zip_path, 0)) {
        cleanup_stage_dir();
        g_active = false;
        return false;
    }

    char fp[768];
    add_file_to_zip(&zip, "note.txt", note_path);
    snprintf(fp, sizeof(fp), "%s/system.txt", g_stage_dir);      add_file_to_zip(&zip, "system.txt", fp);
    snprintf(fp, sizeof(fp), "%s/state.json", g_stage_dir);      add_file_to_zip(&zip, "state.json", fp);
    snprintf(fp, sizeof(fp), "%s/settings.json", g_stage_dir);   add_file_to_zip(&zip, "settings.json", fp);
    if (include_shot && g_has_shot) {
        snprintf(fp, sizeof(fp), "%s/screenshot.jpg", g_stage_dir);
        add_file_to_zip(&zip, "screenshot.jpg", fp);
    }
    if (include_audio && g_has_aud) {
        snprintf(fp, sizeof(fp), "%s/audio_last20s.wav", g_stage_dir);
        add_file_to_zip(&zip, "audio_last20s.wav", fp);
    }

    mz_bool ok = mz_zip_writer_finalize_archive(&zip);
    mz_zip_writer_end(&zip);

    cleanup_stage_dir();
    g_active = false;

    if (ok && out_zip_path && out_zip_cap > 0) {
        snprintf(out_zip_path, out_zip_cap, "%s", zip_path);
    }
    return ok != 0;
}

void BhBugReport_Cancel(void) {
    cleanup_stage_dir();
    g_active = false;
}

bool BhBugReport_IsActive(void) { return g_active; }
const char *BhBugReport_ActiveId(void) { return g_rep_id; }
bool BhBugReport_HasShot(void) { return g_has_shot; }
bool BhBugReport_HasAudio(void) { return g_has_aud; }
uint64_t BhBugReport_ShotBytes(void) { return g_shot_bytes; }
uint64_t BhBugReport_AudioBytes(void) { return g_aud_bytes; }
uint64_t BhBugReport_BaseBytes(void) { return g_base_bytes; }
