#ifndef BH_PORT_OVERLAY_H
#define BH_PORT_OVERLAY_H

#include "port/settings.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SDL_Window SDL_Window;
typedef union SDL_Event SDL_Event;

typedef struct {
    BhN64Pad pad0;
    const char *rom_id;
    const char *rom_title;
    const char *graphics_api;
    uint64_t dl_count;
    uint64_t frame_count;
    uint32_t sample_rate;
    uint64_t audio_calls;
    bool fast_forward;
} BhOverlayStats;

bool BhOverlay_Init(void);
void BhOverlay_SetMainWindow(void *sdl_window);
void BhOverlay_Shutdown(void);
void BhOverlay_SetOpen(bool open);
bool BhOverlay_IsOpen(void);
void BhOverlay_OpenBugReportModal(void);
void BhOverlay_SetBugReportThumbRgba(const uint8_t *rgba, int w, int h, int pitch);
bool BhOverlay_IsBugReportOpen(void);
bool BhOverlay_IsOverlayWindowId(unsigned window_id);
bool BhOverlay_ProcessSdlEvent(const SDL_Event *ev);
unsigned BhOverlay_Render(BhPortSettings *settings,
                           const BhOverlayStats *stats,
                           const char *settings_path,
                           const char *reports_dir,
                           char *status_msg,
                           size_t status_cap);

/* F12 Bug-Report staging + ZIP packager (implemented in port/overlay/bug_report.c) */
void BhBugReport_Init(const char *reports_dir, const char *settings_path);
bool BhBugReport_Begin(const uint8_t *rgba,
                        int shot_w,
                        int shot_h,
                        int shot_pitch,
                        const BhPortSettings *settings,
                        const BhOverlayStats *stats);
bool BhBugReport_Save(const char *note,
                       bool include_shot,
                       bool include_audio,
                       char *out_zip_path,
                       size_t out_zip_cap);
void BhBugReport_Cancel(void);
bool BhBugReport_IsActive(void);
const char *BhBugReport_ActiveId(void);
bool BhBugReport_HasShot(void);
bool BhBugReport_HasAudio(void);
uint64_t BhBugReport_ShotBytes(void);
uint64_t BhBugReport_AudioBytes(void);
uint64_t BhBugReport_BaseBytes(void);

#ifdef __cplusplus
}
#endif

#endif /* BH_PORT_OVERLAY_H */
