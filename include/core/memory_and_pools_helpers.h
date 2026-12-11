#ifndef CORE_MEMORY_AND_POOLS_HELPERS_H
#define CORE_MEMORY_AND_POOLS_HELPERS_H

#include "common.h"

#define BH_MAX_CONTROLLERS           4
#define BH_STICK_FLICK_DECAY_FRAMES  8

#define BH_DEMO_CTRL_STOP_REQ        1U
#define BH_DEMO_CTRL_START_REQ       2U
#define BH_DEMO_FLAG_RECORD_OR_MODE  0x0004U
#define BH_DEMO_FLAG_PLAYBACK        0x0008U
#define BH_DEMO_CMD_END              0x7FFFFFFF
#define BH_DEMO_CMD_HOLD             0x0C00

#define BH_CONT_BUTTON_R_TRIG        0x0010U
#define BH_CONT_BUTTON_START         0x1000U
#define BH_CONT_BUTTON_A             0x8000U
#define BH_DEMO_ABORT_BUTTONS        (BH_CONT_BUTTON_A | BH_CONT_BUTTON_START)

#define BH_TRIG_LUT_SCALE            1024.0f
#define BH_ANGLE_45_DEG              0x2000
#define BH_ANGLE_90_DEG              0x4000
#define BH_ANGLE_180_DEG             0x8000

#define BH_RNG_LCG_MULT              0x41C64E6DU
#define BH_RNG_LCG_INC               0x3039U

/* 6-byte controller pad entry matching N64 OSContPad memory layout. */
typedef struct BhControllerPad {
    u16 button;
    s8 stick_x;
    s8 stick_y;
    u8 err_no;
    u8 status_byte;
} BhControllerPad;

typedef const s32 *BhDemoCmdStream;

#endif /* CORE_MEMORY_AND_POOLS_HELPERS_H */
