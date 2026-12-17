#ifndef AI_WAVE_AND_BOSS_AI_UPDATE_H
#define AI_WAVE_AND_BOSS_AI_UPDATE_H

#include "common.h"
#include "types/bh_structs.h"

/* Camera yaw occlusion/snap constants for WaveAnd_049 and WaveAnd_050. */
#define BH_WAVE_YAW_HALF_TURN           0x8000U
#define BH_WAVE_YAW_QUARTER_TURN        0x4000
#define BH_WAVE_YAW_QUADRANT_MASK       0x3FFF
#define BH_WAVE_LOS_TRACE_ARG6          0
#define BH_WAVE_LOS_TRACE_ARG7          4
#define BH_WAVE_LOS_RESULT_BLOCKED      3
#define BH_WAVE_CAM_SNAP_TIMER_INIT     0x64
#define BH_WAVE_CAM_SNAP_FLAG_ACTIVE    1

/* Signpost grid, bounds, hitbox, and rendering constants for WaveAnd_051..WaveAnd_053. */
#define BH_WAVE_SIGNPOST_COUNT          0x20
#define BH_WAVE_SIGN_TILE_SIZE          256
#define BH_WAVE_SIGN_TILE_CENTER        0x80
#define BH_WAVE_SIGN_WORLD_SHIFT        2
#define BH_WAVE_SIGN_MODEL_SCALE        0x20
#define BH_WAVE_SIGN_CULL_RADIUS        0x13U
#define BH_WAVE_SIGN_ID_BASE            0x2000
#define BH_WAVE_SIGN_ID_MASK            0xFFFFU
#define BH_WAVE_SIGN_DIR_SHIFT          1U
#define BH_WAVE_SIGN_DIR_MASK           0x03U
#define BH_WAVE_SIGN_ROT_QUADRANT       0x4000U
#define BH_WAVE_SIGN_FRONT_OFFSET       0x18
#define BH_WAVE_SIGN_HITBOX_HALF_WIDE   0x13
#define BH_WAVE_SIGN_HITBOX_HALF_NARROW 0x10
#define BH_WAVE_SIGN_HITBOX_HALF_Y      0x35
#define BH_WAVE_SIGN_HITBOX_SOLID       5U
#define BH_WAVE_SIGN_HITBOX_TRIGGER     4U
#define BH_WAVE_SIGN_INTERACT_BTN       0x8000
#define BH_WAVE_SIGN_FACE_HALF_WIDTH    0x13
#define BH_WAVE_SIGN_YAW_NORTH_MIN      (-0x6000)
#define BH_WAVE_SIGN_YAW_NORTH_MAX      (-0x1FFF)
#define BH_WAVE_SIGN_YAW_EAST_MIN       (-0x5FFF)
#define BH_WAVE_SIGN_YAW_EAST_MAX       0x6000
#define BH_WAVE_SIGN_YAW_SOUTH_MIN      0x2000
#define BH_WAVE_SIGN_YAW_SOUTH_MAX      0x6001
#define BH_WAVE_MTX_SIZE_BYTES          0x40
#define BH_WAVE_PHYS_ADDR_MASK          0x1FFFFFFFU

/* N64 RSP/RDP display list words emitted for signpost rendering in WaveAnd_052. */
#define BH_WAVE_GFX_SP_MTX_MUL_PUSH     0x01020040U
#define BH_WAVE_GFX_SP_DL               0x06000000U
#define BH_WAVE_GFX_DP_CLEAR_GEOM_MODE  0xB6000000U
#define BH_WAVE_GFX_DP_SET_GEOM_MODE    0xB7000000U
#define BH_WAVE_GFX_DP_SET_OTHERMODE_L  0xB900031DU
#define BH_WAVE_GFX_DP_SET_OTHERMODE_H  0xBA000E02U
#define BH_WAVE_GFX_DP_MODE_H_ZMODE     0xBA001402U
#define BH_WAVE_GFX_DP_MODE_H_KEY       0xBA001301U
#define BH_WAVE_GFX_DP_MODE_H_CYC       0xBA000C02U
#define BH_WAVE_GFX_DP_MODE_H_ALPHA     0xBA001001U
#define BH_WAVE_GFX_DP_MODE_H_BLEND     0xBA000602U
#define BH_WAVE_GFX_SP_LIGHT_0_A        0xBC00000AU
#define BH_WAVE_GFX_SP_LIGHT_0_B        0xBC00040AU
#define BH_WAVE_GFX_SP_LIGHT_1_A        0xBC00200AU
#define BH_WAVE_GFX_SP_LIGHT_1_B        0xBC00240AU
#define BH_WAVE_GFX_DP_PIPE_SYNC        0xE7000000U
#define BH_WAVE_GFX_GEOM_SIGNPOST_FLAGS 0x00010205U
#define BH_WAVE_GFX_OTHERMODE_H_Z_VAL   0x00100000U
#define BH_WAVE_GFX_OTHERMODE_H_KEY_VAL 0x00080000U
#define BH_WAVE_GFX_OTHERMODE_H_CYC_VAL 0x00002000U
#define BH_WAVE_GFX_OTHERMODE_H_BLD_VAL 0x00000080U
#define BH_WAVE_GFX_OTHERMODE_L_VAL     0xC8112078U
#define BH_WAVE_GFX_LIGHT_WHITE_ALPHA   0x808080FFU
#define BH_WAVE_GFX_WORDS_ALL_ONES      0xFFFFFFFFU

/* 3D audio distance/pan constants for WaveAnd_056..WaveAnd_060. */
#define BH_WAVE_AUDIO_DEFAULT_PITCH     (-1.0f)
#define BH_WAVE_AUDIO_INDEX_MASK        0xFFU
#define BH_WAVE_AMBIENT_SFX_COUNT       8

/* Signpost cardinal facing directions decoded from bits 1..2 of entry flags. */
typedef enum BhWaveSignDirection {
    BH_WAVE_SIGN_DIR_NORTH = 0,
    BH_WAVE_SIGN_DIR_EAST  = 1,
    BH_WAVE_SIGN_DIR_SOUTH = 2,
    BH_WAVE_SIGN_DIR_WEST  = 3
} BhWaveSignDirection;

/* Union for converting between 32-bit guest addresses and host pointers without casts. */
typedef union BhWaveUpdateAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
} BhWaveUpdateAddrConv;

/* Function-pointer adapter for shared routines whose ABI in bh_prototypes.h is simplified. */
typedef union BhWaveUpdateFnBridge {
    void (*orbit_6arg_fn)(f32 *, f32 *, f32 *, s16, u16, s16);
    void (*orbit_cam_fn)(f32 *out_pos, f32 *origin, f32 *scratch, s16 yaw, u16 pitch, s16 roll, s16 dist);
    void (*weapons_void_fn)(void);
    s32 (*register_hitbox_fn)(
        u8 kind,
        u16 hitbox_id,
        s16 pos_x,
        s16 pos_y,
        s16 pos_z,
        s32 vel_x,
        s32 vel_y,
        s32 vel_z,
        s16 half_x,
        s16 half_y,
        s16 half_z,
        void (*on_hit)(s16, s16),
        void (*on_tick)(s32, s16)
    );
} BhWaveUpdateFnBridge;

/* 64-bit RSP/RDP display list command pair emitted at gBhState_0023. */
typedef struct BhWaveUpdateGfxCmd {
    u32 w0;                     /* 0x00: Upper command word */
    u32 w1;                     /* 0x04: Lower command word */
} BhWaveUpdateGfxCmd;

/* Active player/vehicle entity slice pointed to by gBhState_0019. */
typedef struct BhWaveUpdatePlayerView {
    s16 pos_x;                  /* 0x00: World X position */
    s16 pos_y;                  /* 0x02: World Y position */
    s16 pos_z;                  /* 0x04: World Z position */
    s16 vehicle_yaw;            /* 0x06: Vehicle heading angle */
    u8 data_08[6];              /* 0x08..0x0D: Preceding player state bytes */
    s16 yaw;                    /* 0x0E: Player heading angle */
    u8 data_10[10];             /* 0x10..0x19: Intermediate player fields */
    u8 vehicle_id;              /* 0x1A: Active vehicle index (0 on foot) */
    u8 slot_1B;                 /* 0x1B: Trailing alignment byte */
} BhWaveUpdatePlayerView;

/* Leading world position view pointed to by gBhState_0214. */
typedef struct BhWaveUpdatePlayerPos {
    f32 pos_x;                  /* 0x00: Player world X coordinate */
    f32 pos_y;                  /* 0x04: Player world Y coordinate */
    f32 pos_z;                  /* 0x08: Player world Z coordinate */
} BhWaveUpdatePlayerPos;

/* Active cutscene camera rig state anchored at gArenaWork_0485. */
typedef struct BhWaveUpdateCamRigState {
    f32 eye_x;                  /* 0x00: Rig eye X */
    f32 eye_y;                  /* 0x04: Rig eye Y */
    f32 eye_z;                  /* 0x08: Rig eye Z */
    u8 data_0C[0x0C];           /* 0x0C..0x17: Intermediate rig fields */
    s16 tile_look_x;            /* 0x18: Look-at world X */
    s16 tile_look_z;            /* 0x1A: Look-at world Z */
} BhWaveUpdateCamRigState;

/* Full 0x70-byte gameplay camera state block anchored at gArenaWork_0756. */
typedef struct BhWaveUpdateCamState {
    Vec3f eye;                  /* 0x00: Camera eye position */
    Vec3f look_at;              /* 0x0C: Camera look-at target */
    Vec3f up;                   /* 0x18: Camera up vector */
    Vec3f target_pos;           /* 0x24: Smoothed follow target position */
    Vec3f anchor_pos;           /* 0x30: Player/vehicle anchor position */
    Vec3f velocity;             /* 0x3C: Camera velocity */
    s16 yaw;                    /* 0x48: Current yaw angle */
    s16 pitch;                  /* 0x4A: Current pitch angle */
    s16 roll;                   /* 0x4C: Current roll angle */
    s16 dist;                   /* 0x4E: Current orbit distance */
    s16 target_yaw;             /* 0x50: Desired yaw angle */
    s16 target_pitch;           /* 0x52: Desired pitch angle */
    s16 target_roll;            /* 0x54: Desired roll angle */
    s16 target_dist;            /* 0x56: Desired orbit distance */
    u8 data_58[6];              /* 0x58..0x5D: Intermediate camera fields */
    s16 follow_yaw;             /* 0x5E: Tracked player yaw */
    s16 vehicle_yaw;            /* 0x60: Tracked vehicle yaw */
    s16 align_62;               /* 0x62: Alignment halfword */
    s16 timer_64;               /* 0x64: Snap/blend timer */
    s16 timer_66;               /* 0x66: Secondary snap/blend timer */
    s32 flags_68;               /* 0x68: Camera state flags */
    u8 zoom_mode;               /* 0x6C: Active zoom preset */
    u8 data_6D[3];              /* 0x6D..0x6F: Trailing camera state bytes */
} BhWaveUpdateCamState;

/* 3-byte signpost map entry stored in gArenaWork_0102 (SignPostData). */
typedef struct BhWaveSignPostEntry {
    s8 tile_x;                  /* 0x00: Tile X coordinate */
    s8 tile_z;                  /* 0x01: Tile Z coordinate */
    u8 flags;                   /* 0x02: Facing direction in bits 1..2 */
} BhWaveSignPostEntry;

/* 0x30-byte stride view of collision box IDs anchored at gArenaWork_0739. */
typedef struct BhWaveUpdateHitboxIdSlot {
    s16 box_id;                 /* 0x00: Registered hitbox identifier */
    u8 data_02[0x2E];           /* 0x02..0x2F: Remaining box bytes to next slot */
} BhWaveUpdateHitboxIdSlot;

/* 16-byte sound effect lookup table anchored at gGameData_0332. */
typedef struct BhWaveAmbientSfxTable {
    s16 ids[BH_WAVE_AMBIENT_SFX_COUNT]; /* 0x00..0x0F: Sound IDs indexed by byte arg */
} BhWaveAmbientSfxTable;

#endif /* AI_WAVE_AND_BOSS_AI_UPDATE_H */
