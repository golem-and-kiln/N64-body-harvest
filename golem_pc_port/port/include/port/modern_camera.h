#ifndef BH_PORT_MODERN_CAMERA_H
#define BH_PORT_MODERN_CAMERA_H

#include "port/controls.h"
#include "recomp.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void BhModernCamera_SetConfig(const BhControlConfig *cfg);
void BhModernCamera_SetRuntimeState(bool overlay_open, bool relative_mouse_active);
void BhModernCamera_ResetState(void);

void bh_hook_modern_exterior_camera(uint8_t *rdram, recomp_context *ctx);
void bh_hook_modern_onfoot_input(uint8_t *rdram, recomp_context *ctx);
void bh_hook_modern_aim_input(uint8_t *rdram, recomp_context *ctx);
void bh_hook_modern_interior_camera(uint8_t *rdram, recomp_context *ctx);

#ifdef __cplusplus
}
#endif

#endif /* BH_PORT_MODERN_CAMERA_H */
