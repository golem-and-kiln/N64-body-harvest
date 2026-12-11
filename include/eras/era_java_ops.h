#ifndef ERAS_ERA_JAVA_OPS_H
#define ERAS_ERA_JAVA_OPS_H

#include "common.h"

/* Sequence phases for the Java era barge/bridge destruction cutscene (Java_Task_032). */
typedef enum BhJavaBridgeSeqPhase {
    BH_JAVA_BRIDGE_PHASE_ACCEL     = 0,
    BH_JAVA_BRIDGE_PHASE_CRUISE    = 1,
    BH_JAVA_BRIDGE_PHASE_ALIGN     = 2,
    BH_JAVA_BRIDGE_PHASE_APPROACH  = 3,
    BH_JAVA_BRIDGE_PHASE_IMPACT    = 4,
    BH_JAVA_BRIDGE_PHASE_COLLAPSE  = 5,
    BH_JAVA_BRIDGE_PHASE_DONE      = 6
} BhJavaBridgeSeqPhase;

/* Sequence phases for the Java era flash, beam burst, and sky palette fade (Java_Task_035). */
typedef enum BhJavaFadeSeqPhase {
    BH_JAVA_FADE_PHASE_FLASH   = 0,
    BH_JAVA_FADE_PHASE_BEAMS   = 1,
    BH_JAVA_FADE_PHASE_PALETTE = 2,
    BH_JAVA_FADE_PHASE_DONE    = 3
} BhJavaFadeSeqPhase;

/* Grid probe scaling and sentinel constants for Java_Task_025. */
#define BH_JAVA_GRID_OFFSET_SHIFT      256
#define BH_JAVA_GRID_SCALE_X           1.7
#define BH_JAVA_GRID_SCALE_Z           1.5
#define BH_JAVA_GRID_OP_MARK           0x22U
#define BH_JAVA_ENTITY_NONE            0xFFU

/* Building indices and world coordinates for Java era bridge/barge sequences. */
#define BH_JAVA_BLDG_ANCHOR            0x22
#define BH_JAVA_BLDG_BRIDGE            0x31
#define BH_JAVA_BLDG_BARGE             0x32
#define BH_JAVA_BARGE_MIN_X            (-0x5207)
#define BH_JAVA_BARGE_ALIGN_X          (-0x4B00)
#define BH_JAVA_BARGE_INIT_SPEED       0x28
#define BH_JAVA_BARGE_MAX_SPEED        0x1E
#define BH_JAVA_BARGE_WAKE_X_OFFSET    0x3E8
#define BH_JAVA_BARGE_WAKE_X_STEP      0x32
#define BH_JAVA_BRIDGE_Y_LOW           0x64
#define BH_JAVA_BRIDGE_Y_HIGH          0x96
#define BH_JAVA_BRIDGE_HIT_X_OFFSET    0x64
#define BH_JAVA_SMOKE_RADIUS           0x19
#define BH_JAVA_DEBRIS_RADIUS          0x12C
#define BH_JAVA_DEBRIS_COUNT_BRIDGE    8U
#define BH_JAVA_DEBRIS_COUNT_BARGE     0x10U
#define BH_JAVA_WEAPON_BLAST_X         (-0x59A1)
#define BH_JAVA_WEAPON_BLAST_Y         0x2FF
#define BH_JAVA_WEAPON_BLAST_Z         (-0x22CC)
#define BH_JAVA_WEAPON_BLAST_RADIUS    0x2710
#define BH_JAVA_WEAPON_BLAST_POWER     0x3E8

/* Cutscene IDs, audio IDs, and phase frame thresholds. */
#define BH_JAVA_CUTSCENE_MODE_0F       0x0F
#define BH_JAVA_CUTSCENE_MODE_0D       0x0D
#define BH_JAVA_MUSIC_TRACK_BOSS       7
#define BH_JAVA_SFX_BARGE_ENGINE       0xB3
#define BH_JAVA_AUDIO_DIST_DIVISOR     5
#define BH_JAVA_TICK_MOD_5             5
#define BH_JAVA_TICK_MOD_5U            5U
#define BH_JAVA_BRIDGE_PHASE0_FRAMES   0x29
#define BH_JAVA_BRIDGE_PHASE1_FRAMES   0x97
#define BH_JAVA_BRIDGE_PHASE2_FRAMES   2
#define BH_JAVA_BRIDGE_PHASE3_HIT_TICK 0x62
#define BH_JAVA_BRIDGE_PHASE3_FRAMES   0x83
#define BH_JAVA_BRIDGE_PHASE4_FRAMES   0x29
#define BH_JAVA_BRIDGE_PHASE5_FRAMES   0x29
#define BH_JAVA_BRIDGE_PHASE5_SINK     0x1E

/* Sky fade, flash, and beam burst constants for Java_Task_035. */
#define BH_JAVA_FLASH_ALPHA_BASE       0x1F4
#define BH_JAVA_FLASH_ALPHA_STEP       0x0A
#define BH_JAVA_FLASH_FRAMES           0x1F
#define BH_JAVA_BEAM_FRAMES            0xA1
#define BH_JAVA_BEAM_CUTOFF_FRAMES     0x3C
#define BH_JAVA_BEAM_MOD_PHASE1        7
#define BH_JAVA_BEAM_MOD_PHASE2        12
#define BH_JAVA_BEAM_SRC_X             0x3980
#define BH_JAVA_BEAM_SRC_Y             0x0B3B
#define BH_JAVA_BEAM_SRC_Z             0x1400
#define BH_JAVA_BEAM_DST_X_BASE        0x3778
#define BH_JAVA_BEAM_DST_Y             0x1194
#define BH_JAVA_BEAM_DST_Z_BASE        0x13EC
#define BH_JAVA_BEAM_PARAM_A           0x0A
#define BH_JAVA_RAND_SHIFT             5
#define BH_JAVA_PALETTE_SIZE           0x100
#define BH_JAVA_FADE_DURATION          0x64
#define BH_JAVA_FADE_FRAMES            0x65
#define BH_JAVA_FADE_TARGET_R          0x0C
#define BH_JAVA_FADE_TARGET_G          0x0C
#define BH_JAVA_FADE_TARGET_B          0x0A
#define BH_JAVA_RGBA5551_R_MASK        0xF800U
#define BH_JAVA_RGBA5551_G_MASK        0x07C0U
#define BH_JAVA_RGBA5551_B_MASK        0x003EU
#define BH_JAVA_RGBA5551_R_SHIFT       11
#define BH_JAVA_RGBA5551_G_SHIFT       6
#define BH_JAVA_RGBA5551_B_SHIFT       1
#define BH_JAVA_RGBA5551_COMP_MASK     0xFF
#define BH_JAVA_RGBA5551_FULL_MASK     0xFFFFU
#define BH_JAVA_CLEAR_BIT_DONE         0x21

/* Function-pointer adapters for callees whose bh_prototypes.h stubs differ from call sites. */
typedef void (*BhJavaVoidFn)(void);
typedef s32 (*BhJavaCutsceneFn)(void);
typedef void (*BhJavaStartCutsceneFn)(BhJavaCutsceneFn callback, s16 mode, s32 flag);
typedef s8 (*BhJavaRegisterHookFn)(BhJavaVoidFn hook_fn);
typedef s32 (*BhJavaUnregisterHookFn)(BhJavaVoidFn hook_fn);
typedef void (*BhJavaSpawnBlastFn)(s16 pos_x, s16 pos_y, s16 pos_z, s32 radius, s32 power);

/* Signed 2D grid probe offset pair stored in the gJavaData_0005..gJavaData_0006 table. */
typedef struct BhJavaGridOffset {
    s8 x;               /* 0x00: Signed X grid delta (scaled by 256 * 1.7) */
    s8 z;               /* 0x01: Signed Z grid delta (scaled by 256 * 1.5) */
} BhJavaGridOffset;

/* 0x18-byte building/prop table entry at gBhState_0015. */
typedef struct BhJavaBuilding {
    s16 pos_x;          /* 0x00: World X position */
    s16 pos_y;          /* 0x02: World Y position */
    s16 pos_z;          /* 0x04: World Z position */
    u8 data_06[0x12];   /* 0x06..0x17: Remaining building state fields */
} BhJavaBuilding;

#endif /* ERAS_ERA_JAVA_OPS_H */
