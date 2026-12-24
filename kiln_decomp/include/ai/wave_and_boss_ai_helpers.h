#ifndef AI_WAVE_AND_BOSS_AI_HELPERS_H
#define AI_WAVE_AND_BOSS_AI_HELPERS_H

#include "common.h"
#include "types/bh_structs.h"

/* End-of-stage banner, score tally, and gameplay camera helper constants. */
#define BH_WAVE_ERA_PROGRESS_COUNT      6
#define BH_WAVE_SCORE_BUF_SIZE          32
#define BH_WAVE_STAGE_BUF_SIZE          24
#define BH_WAVE_PROCESSOR_BONUS_SCORE   10000
#define BH_WAVE_PERFECT_BONUS_SCORE     5000
#define BH_WAVE_SCORE_TICK_STEP         100
#define BH_WAVE_BONUS_WAIT_FRAMES       0x1E
#define BH_WAVE_BONUS_FADE_STEPS        0x15
#define BH_WAVE_BONUS_MAX_STAGE         4
#define BH_WAVE_BONUS_DONE_STAGE        3

#define BH_WAVE_APERTURE_INIT           0x400
#define BH_WAVE_APERTURE_MAX            0xFFFF
#define BH_WAVE_APERTURE_OPEN_SPEED     0x1000
#define BH_WAVE_APERTURE_CLOSE_SPEED    (-0x1000)
#define BH_WAVE_APERTURE_SCALE_MAX      65535.0f
#define BH_WAVE_APERTURE_ANGLE_MAX      180.0f
#define BH_WAVE_HUD_SCISSOR_HALF_W      0x82
#define BH_WAVE_HUD_SCISSOR_HALF_H      0x64

#define BH_WAVE_SKIP_BUTTON_MASK        0xD000
#define BH_WAVE_TARGET_BUTTON_MASK      0x2000
#define BH_WAVE_BIT_FINAL_STAGE         0x14U
#define BH_WAVE_END_COND_BOSS           2
#define BH_WAVE_GAME_MODE_ARENA_BANNER  0x0A
#define BH_WAVE_GAME_MODE_PAUSE_2       2
#define BH_WAVE_GAME_MODE_CUTSCENE_9    9

#define BH_WAVE_TEXT_SPEED_SLOW         0x14U
#define BH_WAVE_TEXT_SPEED_FAST         8U
#define BH_WAVE_TEXT_SPEED_SCORE_SLOW   0x34U
#define BH_WAVE_TEXT_SPEED_SCORE_FAST   0x20U
#define BH_WAVE_TEXT_SPEED_STAGE_SCORE  0x28U
#define BH_WAVE_SCORE_Y_START           0x82
#define BH_WAVE_SCORE_Y_MIN             0x6F
#define BH_WAVE_SCORE_Y_FINAL           0x6E
#define BH_WAVE_SCORE_Y_STEP            2

#define BH_WAVE_UFO_FIRST_TICK          0x3D
#define BH_WAVE_UFO_SFX_TICK            0x46
#define BH_WAVE_CHAR_WAVE_START_TICK    0x5A
#define BH_WAVE_CHAR_SFX_MIN_TICK       0x60
#define BH_WAVE_CHAR_SFX_MAX_TICK       0xBE
#define BH_WAVE_CHAR_DROP_INTERVAL      0x0A
#define BH_WAVE_CHAR_DROP_SPEED         6
#define BH_WAVE_UFO_X_OFFSET            0x168
#define BH_WAVE_CHAR_X_OFFSET           0x21C
#define BH_WAVE_FIXED16_SCALE           32768.0
#define BH_WAVE_TEXEL_UNIT              32.0f
#define BH_WAVE_RDPHALF_SCALE           1024.0f
#define BH_WAVE_MTX_SIZE_BYTES          0x40
#define BH_WAVE_MTX_PERSP_OFFSET        0x180U
#define BH_WAVE_MTX_LOOKAT_OFFSET       0x200U
#define BH_WAVE_K0_PHYS_MASK            0x1FFFFFFFU

#define BH_WAVE_CAM_DEFAULT_FOV         0x2D
#define BH_WAVE_CAM_PITCH_DEFAULT       0x71C
#define BH_WAVE_CAM_PITCH_FAR           0x1555
#define BH_WAVE_CAM_DIST_CLOSE          0x96
#define BH_WAVE_CAM_DIST_NORMAL         0x12C
#define BH_WAVE_CAM_DIST_FAR            0x4E2
#define BH_WAVE_CAM_STATE_INIT          0x64
#define BH_WAVE_CAM_WATER_CLIP_ARG      0x38U
#define BH_WAVE_CAM_PERSP_ASPECT        (4.0f / 3.0f)
#define BH_WAVE_CAM_PERSP_NEAR          15.0f
#define BH_WAVE_CAM_PERSP_FAR           1280.0f

#define BH_WAVE_SFX_SCORE_TICK          0xCD
#define BH_WAVE_SFX_CHAR_BASE           0xAC
#define BH_WAVE_SFX_UFO_APPEAR          0x185

/* RSP/RDP display list command words used by stage banner and camera matrix submission. */
#define BH_WAVE_GFX_SP_MTX_MV_PUSH      0x01000040U
#define BH_WAVE_GFX_SP_MTX_PROJ_PUSH    0x01010040U
#define BH_WAVE_GFX_SP_MTX_MUL_PUSH     0x01020040U
#define BH_WAVE_GFX_SP_MTX_PERSP_PUSH   0x01030040U
#define BH_WAVE_GFX_SP_VTX_UFO_A        0x03860010U
#define BH_WAVE_GFX_SP_VTX_UFO_B        0x03880010U
#define BH_WAVE_GFX_SP_DL               0x06000000U
#define BH_WAVE_GFX_DP_RDPHALF_2        0xB3000000U
#define BH_WAVE_GFX_DP_RDPHALF_1        0xB4000000U
#define BH_WAVE_GFX_DP_CLEAR_GEOM_MODE  0xB6000000U
#define BH_WAVE_GFX_DP_SET_GEOM_MODE    0xB7000000U
#define BH_WAVE_GFX_DP_SET_OTHERMODE_L  0xB900031DU
#define BH_WAVE_GFX_DP_SET_OTHERMODE_H  0xBA000E02U
#define BH_WAVE_GFX_DP_SET_COMB_KEY     0xBA001301U
#define BH_WAVE_GFX_DP_SET_PIPELINE     0xBA001402U
#define BH_WAVE_GFX_SP_TEXTURE_ON       0xBB000001U
#define BH_WAVE_GFX_SP_PERSP_NORM       0xBC00000EU
#define BH_WAVE_GFX_SP_MOVEWORD_LIGHT   0xBC000002U
#define BH_WAVE_GFX_MOVEWORD_LIGHT_VAL  0x80000040U
#define BH_WAVE_GFX_SP_LIGHT_0_A        0xBC00000AU
#define BH_WAVE_GFX_SP_LIGHT_0_B        0xBC00040AU
#define BH_WAVE_GFX_SP_LIGHT_1_A        0xBC00200AU
#define BH_WAVE_GFX_SP_LIGHT_1_B        0xBC00240AU
#define BH_WAVE_GFX_DP_TEXRECT_HI       0xE4000000U
#define BH_WAVE_GFX_DP_LOAD_SYNC        0xE6000000U
#define BH_WAVE_GFX_DP_PIPE_SYNC        0xE7000000U
#define BH_WAVE_GFX_DP_TILE_SYNC        0xE8000000U
#define BH_WAVE_GFX_DP_SET_SCISSOR      0xED000000U
#define BH_WAVE_GFX_DP_SET_SCISSOR_CLIP 0xED08C000U
#define BH_WAVE_GFX_DP_SET_TILE_SIZE    0xF2000000U
#define BH_WAVE_GFX_DP_LOAD_BLOCK       0xF3000000U
#define BH_WAVE_GFX_DP_SET_TILE_I8_HI   0xF5080040U
#define BH_WAVE_GFX_DP_SET_TILE_I8_LO   0xF5080000U
#define BH_WAVE_GFX_DP_SET_TILE_DRAW_HI 0xF5100840U
#define BH_WAVE_GFX_DP_SET_TILE_DRAW_LO 0xF5100800U
#define BH_WAVE_GFX_DP_SET_PRIM_COLOR   0xFA000000U
#define BH_WAVE_GFX_DP_SET_COMBINE_TEXT 0xFC119623U
#define BH_WAVE_GFX_DP_COMBINE_TEXT_LO  0xFF2FFFFFU
#define BH_WAVE_GFX_DP_SET_TIMG_BEAM    0xFD08000FU
#define BH_WAVE_GFX_DP_SET_TIMG_GLYPH   0xFD70000FU

/* Language IDs stored in gBhConst_0029. */
typedef enum BhWaveLangId {
    BH_WAVE_LANG_ENGLISH = 0,
    BH_WAVE_LANG_FRENCH  = 1,
    BH_WAVE_LANG_GERMAN  = 2
} BhWaveLangId;

/* Stage-clear and boss-defeat overlay banner phases stored in gArenaWork_0744. */
typedef enum BhWaveBannerPhase {
    BH_WAVE_BANNER_PHASE_DONE      = 0,
    BH_WAVE_BANNER_PHASE_PROCESSOR = 1,
    BH_WAVE_BANNER_PHASE_BONUS     = 2,
    BH_WAVE_BANNER_PHASE_STAGE     = 4,
    BH_WAVE_BANNER_PHASE_BOSS      = 5,
    BH_WAVE_BANNER_PHASE_COMPLETE  = 6
} BhWaveBannerPhase;

/* Gameplay camera zoom preset stored in BhWaveCameraState.zoom_mode. */
typedef enum BhWaveCamZoomMode {
    BH_WAVE_CAM_ZOOM_CLOSE  = 0,
    BH_WAVE_CAM_ZOOM_NORMAL = 1,
    BH_WAVE_CAM_ZOOM_FAR    = 2
} BhWaveCamZoomMode;

/* 64-bit RSP/RDP display list command pair. */
typedef struct WaveAndBossBhWaveGfxCmd {
    u32 w0;                     /* 0x00: Upper display list word */
    u32 w1;                     /* 0x04: Lower display list word */
} WaveAndBossBhWaveGfxCmd;

/* 24-bit RGB color triple used by banner text rendering. */
typedef struct BhWaveRgb {
    u8 r;                       /* 0x00: Red channel */
    u8 g;                       /* 0x01: Green channel */
    u8 b;                       /* 0x02: Blue channel */
} BhWaveRgb;

/* Per-era completion entry at gBhState_0207 (8 bytes per era). */
typedef struct BhWaveEraProgress {
    s32 score;                  /* 0x00: Era score snapshot */
    u16 time_seconds;           /* 0x04: Elapsed time in seconds */
    u16 humans_saved;           /* 0x06: Saved humans count */
} BhWaveEraProgress;

/* Minimal player score record referenced by gBhState_0214. */
typedef struct BhWavePlayerScoreView {
    u32 header_words[12];       /* 0x00..0x2F: Preceding player runtime fields */
    s32 score;                  /* 0x30: Current player score */
} BhWavePlayerScoreView;

/* Bonus tally animation timer pair anchored at gArenaWork_0754. */
typedef struct BhWaveBonusTimer {
    u8 step_frames;             /* 0x00: Frames waited at current tally step */
    u8 fade_step;               /* 0x01: Alpha ramp counter for newly revealed line */
    u16 align_02;               /* 0x02: Trailing alignment halfword */
} BhWaveBonusTimer;

/* Active player/vehicle view referenced by gBhState_0019. */
typedef struct BhWavePlayerView {
    s16 pos_x;                  /* 0x00: World X position */
    s16 pos_y;                  /* 0x02: World Y position */
    s16 pos_z;                  /* 0x04: World Z position */
    s16 vehicle_yaw;            /* 0x06: Vehicle heading angle */
    u8 data_08[6];              /* 0x08..0x0D: Preceding player state bytes */
    s16 yaw;                    /* 0x0E: Player heading angle */
    u8 data_10[10];             /* 0x10..0x19: Intermediate player fields */
    u8 vehicle_id;              /* 0x1A: Active vehicle table index (0 on foot) */
} BhWavePlayerView;

/* 0x70-byte vehicle camera specification table entry anchored at gArenaWork_0832. */
typedef struct BhWaveVehicleSpec {
    s16 cam_height_offset;      /* 0x00: Vertical camera target height offset */
    u8 data_02[0x22];           /* 0x02..0x23: Preceding vehicle parameters */
    u8 cam_dist_near;           /* 0x24: Normal zoom distance (in 16-unit steps) */
    u8 cam_dist_far;            /* 0x25: Far zoom distance (in 16-unit steps) */
    u8 data_26[0x4A];           /* 0x26..0x6F: Remaining vehicle spec data */
} BhWaveVehicleSpec;

/* Full 0x70-byte gameplay camera state block anchored at gArenaWork_0756. */
typedef struct BhWaveCameraState {
    Vec3f eye;                  /* 0x00: Camera eye position */
    Vec3f look_at;              /* 0x0C: Camera look-at target */
    Vec3f up;                   /* 0x18: Camera up vector */
    Vec3f target_pos;           /* 0x24: Smoothed follow target position */
    Vec3f anchor_pos;           /* 0x30: Player/vehicle anchor position */
    Vec3f velocity;             /* 0x3C: Camera target velocity */
    s16 yaw;                    /* 0x48: Current yaw angle */
    s16 pitch;                  /* 0x4A: Current pitch angle */
    s16 roll;                   /* 0x4C: Current roll angle */
    s16 dist;                   /* 0x4E: Current orbit distance */
    s16 target_yaw;             /* 0x50: Desired yaw angle */
    s16 target_pitch;           /* 0x52: Desired pitch angle */
    s16 target_roll;            /* 0x54: Desired roll angle */
    s16 target_dist;            /* 0x56: Desired orbit distance */
    u8 data_58[6];              /* 0x58..0x5D: Intermediate camera angles */
    s16 follow_yaw;             /* 0x5E: Tracked player yaw */
    s16 vehicle_yaw;            /* 0x60: Tracked vehicle yaw */
    s16 align_62;               /* 0x62: Alignment halfword */
    s16 state_64;               /* 0x64: Initialized camera parameter (0x64) */
    u16 align_66;               /* 0x66: Alignment halfword */
    s32 flags_68;               /* 0x68: Camera state flags */
    u8 zoom_mode;               /* 0x6C: BhWaveCamZoomMode selector */
    u8 data_6D[3];              /* 0x6D..0x6F: Trailing camera state bytes */
} BhWaveCameraState;

/* Pointer-to-address conversion union avoiding plain pointer casts. */
typedef union BhWaveAddrConv {
    uintptr_t addr;
    void *ptr;
} BhWaveAddrConv;

/* Function-pointer adapter for shared declarations whose ABI differs in bh_prototypes.h. */
typedef union BhWaveFnBridge {
    void (*void_fn)(void);
    void (*orbit_6arg_fn)(f32 *, f32 *, f32 *, s16, u16, s16);
    s32 (*bitmask_test_fn)(s32 high_word, s32 bit_index);
    void (*format_text_fn)(const char *fmt, ...);
    void (*tint_rgb_fn)(void *src_rgb, BhWaveRgb *dst_rgb, s32 amount);
    s32 (*draw_banner_text_fn)(u8 *text, s32 char_w, s32 char_h, s32 pos_y, void *rgb_ptr, s32 active, s32 reset_timer, u8 speed);
    void (*orbit_cam_fn)(f32 *eye, f32 *look_at, f32 *up, s16 yaw, u16 pitch, s16 roll, s16 dist);
    void (*cam_player_fn)(f32 *cam, void *player);
} BhWaveFnBridge;

#endif /* AI_WAVE_AND_BOSS_AI_HELPERS_H */
