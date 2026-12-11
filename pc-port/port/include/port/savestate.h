#ifndef BH_PORT_SAVESTATE_H
#define BH_PORT_SAVESTATE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void BhSaveState_Init(const char *savestate_dir);
void BhSaveState_RequestSave(void);
void BhSaveState_RequestLoad(void);
void BhSaveState_PollPending(uint8_t *rdram, uint32_t current_sp);
bool BhSaveState_QuickSaveNow(uint8_t *rdram, char *err_buf, size_t err_cap);
bool BhSaveState_QuickLoadNow(uint8_t *rdram, uint32_t current_sp, char *err_buf, size_t err_cap);
bool BhSaveState_HasSaved(void);
bool BhSaveState_HasLoaded(void);
const char *BhSaveState_GetPath(void);

#ifdef __cplusplus
}
#endif

#endif /* BH_PORT_SAVESTATE_H */
