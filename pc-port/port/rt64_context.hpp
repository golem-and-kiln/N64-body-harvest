#ifndef BH_PORT_RT64_CONTEXT_HPP
#define BH_PORT_RT64_CONTEXT_HPP

#include "port/settings.h"
#include <ultramodern/renderer_context.hpp>

#include <cstdint>
#include <vector>

void BhRenderer_SetVideoSettings(const BhVideoSettings *vs);
void BhRenderer_SetDataDir(const char *dir);
const char *BhRenderer_GetChosenApiName(void);
uint64_t BhRenderer_GetDlCount(void);
uint64_t BhRenderer_GetFrameCount(void);
uint32_t BhRenderer_GetScreenUpdates(void);
uint32_t BhRenderer_GetScreenFb(void);
bool BhRenderer_CaptureScreenshot(std::vector<uint8_t> &out_rgba, int &out_w, int &out_h, int &out_pitch);
ultramodern::renderer::callbacks_t bh_get_renderer_callbacks(void);

#endif /* BH_PORT_RT64_CONTEXT_HPP */
