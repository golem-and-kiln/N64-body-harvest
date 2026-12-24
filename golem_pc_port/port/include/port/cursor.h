#ifndef BH_PORT_CURSOR_H
#define BH_PORT_CURSOR_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

void BhCursor_Init(int desktop_h);
void BhCursor_NoteActivity(void);
void BhCursor_HideImmediate(void);
void BhCursor_Reapply(void);
void BhCursor_Update(void *sdl_window, bool want_relative, bool wake_cursor_on_release);
void BhCursor_Shutdown(void);

#ifdef __cplusplus
}
#endif

#endif /* BH_PORT_CURSOR_H */
