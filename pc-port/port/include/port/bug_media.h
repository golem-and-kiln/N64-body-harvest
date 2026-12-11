#ifndef BH_PORT_BUG_MEDIA_H
#define BH_PORT_BUG_MEDIA_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int port_bug_write_jpeg(const char *path,
                        const uint32_t *rgba,
                        uint32_t width,
                        uint32_t height,
                        uint32_t max_w,
                        uint32_t max_h,
                        int quality,
                        size_t max_bytes);

int port_bug_write_ima_adpcm_wav_rate(const char *path,
                                      const int16_t *stereo_pcm,
                                      uint32_t frames,
                                      uint32_t src_rate,
                                      uint32_t max_seconds);

#ifdef __cplusplus
}
#endif

#endif /* BH_PORT_BUG_MEDIA_H */
