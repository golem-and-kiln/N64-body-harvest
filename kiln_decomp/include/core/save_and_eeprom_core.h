#ifndef CORE_SAVE_AND_EEPROM_CORE_H
#define CORE_SAVE_AND_EEPROM_CORE_H

#include "common.h"

/* Rumble worker thread, message queue, and SI event configuration. */
#define BH_RUMBLE_THREAD_ID         10
#define BH_RUMBLE_THREAD_PRI        15
#define BH_RUMBLE_MESG_QUEUE_LEN    1
#define BH_SI_MESG_QUEUE_LEN        1
#define BH_OS_EVENT_SI              5
#define BH_OS_MESG_NOBLOCK          0
#define BH_OS_MESG_BLOCK            1

/* Rumble PWM duty-cycle and re-probe timing constants. */
#define BH_RUMBLE_LOCKED            1
#define BH_RUMBLE_PAK_ACTIVE        1
#define BH_RUMBLE_ACTIVE_STATE_1    1
#define BH_RUMBLE_ACTIVE_STATE_3    3
#define BH_RUMBLE_ACTIVE_STATE_B    0x0B
#define BH_RUMBLE_DUTY_THRESHOLD    0x100
#define BH_RUMBLE_STRENGTH_SHIFT    4
#define BH_RUMBLE_ACCUM_DIVISOR     512
#define BH_RUMBLE_DECAY_TICK_START  0x2711
#define BH_RUMBLE_DECAY_NUMERATOR   10000.0f
#define BH_RUMBLE_IDLE_RESET_TICKS  0x321
#define BH_RUMBLE_REPROBE_TICKS     0x9C4

/* Controller status and hardware init constants. */
#define BH_MAX_CONTROLLERS          4
#define BH_CONT_PORT0_BIT           0x01U
#define BH_CONT_TYPE_JOYPORT        0x0004U
#define BH_CONT_CARD_ON             0x01U
#define BH_CONT_ERR_NO_RESPONSE     8U
#define BH_CONT_RESET_MODE          2
#define BH_DEMO_ABORT_INIT_MASK     0x9000U

/* EEPROM / GameNote packet header constants. */
#define BH_SAVE_PACKET_VERSION      0x1CU
#define BH_SAVE_BUFFER_SIZE         0x1BD
#define BH_SAVE_PACKET_DATA_SIZE    0x1B9

/* Commands dispatched to the rumble worker thread over gBhState_0086. */
typedef enum BhRumbleCommand {
    BH_RUMBLE_CMD_STOP  = 0,
    BH_RUMBLE_CMD_START = 1,
    BH_RUMBLE_CMD_PROBE = 2
} BhRumbleCommand;

/* Integer/pointer bridge for opaque N64 OS handles. */
typedef union BhSaveCoreHandle {
    u32 u32_val;
    uintptr_t addr;
    void *ptr;
} BhSaveCoreHandle;

/* Typed bridges for SDK routines whose bh_sdk.h signatures differ from binary call sites. */
typedef s32 (*BhContInitFn)(void *mq, u8 *bitpattern, void *status);
typedef s32 (*BhContResetFn)(s32 mode);

/* Rumble worker thread command message stored at gBhState_0089. */
typedef struct SaveAndEepromBhRumbleMesg {
    s16 cmd;
    u16 reserved_02;
    s32 port;
} SaveAndEepromBhRumbleMesg;

/* 4-byte N64 OSContStatus entry populated during controller/pak probing. */
typedef struct BhContStatus {
    u16 type;
    u8 status;
    u8 err_no;
} BhContStatus;

/* 4-byte EEPROM / save packet header inside gBhState_0077. */
typedef struct BhSavePacketHeader {
    u8 version;
    u8 header_flags;
    u8 checksum_lo;
    u8 checksum_hi;
} BhSavePacketHeader;

#endif /* CORE_SAVE_AND_EEPROM_CORE_H */
