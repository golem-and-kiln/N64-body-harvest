#ifndef GAME_API_H
#define GAME_API_H

#include "common.h"
#include "types/bh_structs.h"
#include "types/bh_sdk.h"
#include "types/bh_globals.h"
#include "types/bh_prototypes.h"

/* Overlay dispatch entrypoints */
s32 BhOverlay_InvokeActiveEntry(s32 state);
void BhEra_DispatchOp(s32 op_id, s32 arg);

void Audio_NoOpStub(void);

#endif /* GAME_API_H */
