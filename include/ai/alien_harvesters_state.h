#ifndef AI_ALIEN_HARVESTERS_STATE_H
#define AI_ALIEN_HARVESTERS_STATE_H

#include "common.h"

/* Era identifiers tested during harvester cutscene and game-over transitions. */
typedef enum BhAiEraId {
    BH_AI_ERA_1 = 1,
    BH_AI_ERA_2 = 2,
    BH_AI_ERA_3 = 3,
    BH_AI_ERA_4 = 4,
    BH_AI_ERA_5 = 5
} BhAiEraId;

/* Target coordinate sources for cutscene camera keyframes (offset 0x11). */
typedef enum BhAiCameraTargetMode {
    BH_AI_CAM_TARGET_STATIC   = 0,
    BH_AI_CAM_TARGET_PLAYER   = 1,
    BH_AI_CAM_TARGET_BUILDING = 2,
    BH_AI_CAM_TARGET_VEHICLE  = 3
} BhAiCameraTargetMode;

/* Motion interpolation modes for cutscene camera keyframes (offset 0x10). */
typedef enum BhAiCameraMotionMode {
    BH_AI_CAM_MODE_RELATIVE = 0,
    BH_AI_CAM_MODE_ORBIT    = 1,
    BH_AI_CAM_MODE_FIXED    = 2,
    BH_AI_CAM_MODE_FIXED_EX = 3,
    BH_AI_CAM_MODE_LERP     = 4
} BhAiCameraMotionMode;

/* Sequence phases for the harvester beam-in / abduction intro (AlienHarvesters_045). */
typedef enum BhAiIntroCutscenePhase {
    BH_AI_INTRO_PHASE_SETUP        = 0,
    BH_AI_INTRO_PHASE_SPAWN_BEAMS  = 1,
    BH_AI_INTRO_PHASE_RAISE_TARGET = 2,
    BH_AI_INTRO_PHASE_DESCEND_BEAM = 3,
    BH_AI_INTRO_PHASE_CHARGE_GLOW  = 4,
    BH_AI_INTRO_PHASE_EXPLODE      = 5,
    BH_AI_INTRO_PHASE_TELEPORT_OUT = 6,
    BH_AI_INTRO_PHASE_RING_BURST   = 7,
    BH_AI_INTRO_PHASE_CLEANUP_RING = 8,
    BH_AI_INTRO_PHASE_FINISH       = 9
} BhAiIntroCutscenePhase;

/* Sequence phases for the harvester beam-down arrival outro (AlienHarvesters_046). */
typedef enum BhAiOutroCutscenePhase {
    BH_AI_OUTRO_PHASE_INIT         = 0,
    BH_AI_OUTRO_PHASE_BEAM_DESCENT = 1,
    BH_AI_OUTRO_PHASE_BEAM_FADEOUT = 2,
    BH_AI_OUTRO_PHASE_SET_STATE    = 3,
    BH_AI_OUTRO_PHASE_PLAYER_LAND  = 4,
    BH_AI_OUTRO_PHASE_FINISH       = 5
} BhAiOutroCutscenePhase;

/* General cutscene, radar/tile, orbit, and walker pool constants. */
#define BH_AI_SLOT_INVALID_U8          0xFFU
#define BH_AI_CUTSCENE_DONE            (-1)
#define BH_AI_CUTSCENE_SCRIPT_STATE    0x25
#define BH_AI_CUTSCENE_CAM_MODE        3
#define BH_AI_TILE_OFFSET              0x77
#define BH_AI_TILE_MASK                0xFF
#define BH_AI_ORBIT_RAMP_FRAMES        8
#define BH_AI_ORBIT_MAX_STEP           4.0f
#define BH_AI_TWO_PI                   6.283185307
#define BH_AI_DEG_PER_REV              360.0

/* Intro/outro cutscene timing, audio, beam, and explosion constants. */
#define BH_AI_GAMEOVER_WARN_TICK       0x32
#define BH_AI_GAMEOVER_RESET_DELAY     0x64
#define BH_AI_GAMEOVER_DROP_Y_OFFSET   0x3E8
#define BH_AI_GAMEOVER_SFX_ID          0x17B
#define BH_AI_MUSIC_TRACK_INTRO        0x11
#define BH_AI_ABORT_BUTTON_MASK        0x9000U
#define BH_AI_HARVESTER_PARAM_72       0x72
#define BH_AI_VEHICLE_KIND_13          0x13U
#define BH_AI_VEHICLE_FLAG_CLEAR_15    0x7FFFU
#define BH_AI_PLAYER_YAW_FINAL         (-0x41E3)
#define BH_AI_PLAYER_PITCH_DEFAULT     (-0x8000)
#define BH_AI_PLAYER_PITCH_ERA3        0x4000
#define BH_AI_BURST_Y_OFFSET           0x1E
#define BH_AI_FLASH_ALPHA_MAX          0xFF
#define BH_AI_FLASH_FADE_STEP          0x33
#define BH_AI_RING_COUNT               6
#define BH_AI_RING_ANGLE_STEP          0x2AAA
#define BH_AI_RING_RADIUS_STEP         0x28
#define BH_AI_TRIG_SCALE               32768.0
#define BH_AI_BEAM_PARAM_Z             (-0x23)
#define BH_AI_BEAM_ALT_INIT_ERA1       0x28FU
#define BH_AI_BEAM_ALT_INIT_DEFAULT    0x1F4U
#define BH_AI_BEAM_SPEED_ERA1          15.9f
#define BH_AI_BEAM_SPEED_DEFAULT       13.7f
#define BH_AI_BEAM_FALL_DECEL          0.2
#define BH_AI_BEAM_ALT_LIMIT           0x8001U
#define BH_AI_FADE_IN_STEP             0.04511
#define BH_AI_FADE_OUT_STEP            0.022
#define BH_AI_LAND_HEIGHT_OFFSET       44.0f

/* Walker query pool bounds and sentinel values (AlienHarvesters_048). */
#define BH_AI_WALKER_WARN_THRESHOLD    9
#define BH_AI_WALKER_MAX_COUNT         8
#define BH_AI_WALKER_ALLOCATED         (-1)
#define BH_AI_WALKER_STATUS_INVALID    0xFFU

/* Function-pointer adapters for callbacks and functions with simplified prototypes. */
typedef void (*BhAiVoidFn)(void);
typedef s32 (*BhAiCutsceneDoneFn)(void);
typedef s8 (*BhAiRegisterHookFn)(BhAiVoidFn hook_fn);
typedef s32 (*BhAiUnregisterHookFn)(BhAiVoidFn hook_fn);
typedef void (*BhAiHarvester141Fn)(void *player_stats, s32 mode);

/* Union for converting between 32-bit guest virtual addresses, pointers, and callbacks without casts. */
typedef union BhAiAddrConv {
    uintptr_t addr;
    void *ptr;
    BhAiCutsceneDoneFn done_fn;
} BhAiAddrConv;

/* 0x18-byte cutscene camera keyframe descriptor stored in gArenaWork_0491 / gArenaWork_0488. */
typedef struct BhAiCameraKeyframe {
    s16 cam_x;          /* 0x00: Camera X position or relative offset */
    s16 cam_y;          /* 0x02: Camera Y position or relative offset */
    s16 cam_z;          /* 0x04: Camera Z position or relative offset */
    s16 target_x;       /* 0x06: Static look-at X coordinate */
    s16 target_y;       /* 0x08: Static look-at Y coordinate */
    s16 target_z;       /* 0x0A: Static look-at Z coordinate */
    s16 duration;       /* 0x0C: Keyframe duration in frames */
    s16 target_index;   /* 0x0E: Building or vehicle slot index */
    u8 cam_mode;        /* 0x10: BhAiCameraMotionMode selector */
    u8 target_mode;     /* 0x11: BhAiCameraTargetMode selector */
    u8 data_12[6];      /* 0x12..0x17: Remaining keyframe bytes */
} BhAiCameraKeyframe;

/* 0x40-byte active camera rig output state at gArenaWork_0485. */
typedef struct BhAiCameraRigState {
    f32 eye_x;          /* 0x00: World-scaled eye X */
    f32 eye_y;          /* 0x04: World-scaled eye Y */
    f32 eye_z;          /* 0x08: World-scaled eye Z */
    f32 look_x;         /* 0x0C: Camera look-at X */
    f32 look_y;         /* 0x10: Camera look-at Y */
    f32 look_z;         /* 0x14: Camera look-at Z */
    s16 tile_look_x;    /* 0x18: Integer look-at X */
    s16 tile_look_z;    /* 0x1A: Integer look-at Z */
    u8 data_1C[0x20];   /* 0x1C..0x3B: Intermediate camera rig fields */
    s16 scaled_look_x;  /* 0x3C: 4x scaled look-at X */
    s16 scaled_look_z;  /* 0x3E: 4x scaled look-at Z */
} BhAiCameraRigState;

/* Player run-stats slice pointed to by gBhState_0214. */
typedef struct BhAiPlayerStatsView {
    u8 data_00[0x3C];   /* 0x00..0x3B: Run stats and preceding state */
    s16 pos_x;          /* 0x3C: Player world X coordinate */
    s16 pos_z;          /* 0x3E: Player world Z coordinate */
} BhAiPlayerStatsView;

/* Active player/vehicle dynamic entity record pointed to by gBhState_0019. */
typedef struct BhAiPlayerEntity {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    s16 yaw;            /* 0x06: Facing yaw angle */
    u8 data_08[6];      /* 0x08..0x0D: Intermediate fields */
    s16 pitch_0E;       /* 0x0E: Orientation pitch angle */
    u8 data_10[0x0A];   /* 0x10..0x19: Intermediate fields */
    u8 vehicle_type;    /* 0x1A: Index into gArenaWork_0832 vehicle type table */
    u8 slot_1B;         /* 0x1B: Reserved entity byte */
} BhAiPlayerEntity;

/* 0x70-byte vehicle archetype height table entry at gArenaWork_0832. */
typedef struct BhAiVehicleTypeHeight {
    s16 height_offset;  /* 0x00: Camera target vertical offset */
    u8 data_02[0x6E];   /* 0x02..0x6F: Remaining archetype data */
} BhAiVehicleTypeHeight;

/* 0x18-byte building slot entry at gBhState_0015 (and pointed to by gArenaWork_0030). */
typedef struct BhAiBuildingSlot {
    s16 pos_x;          /* 0x00: Building world X */
    s16 pos_y;          /* 0x02: Building world Y */
    s16 pos_z;          /* 0x04: Building world Z */
    u8 type_id;         /* 0x06: Index into gArenaWork_0845 building type table */
    u8 data_07[0x11];   /* 0x07..0x17: Remaining building fields */
} BhAiBuildingSlot;

/* 0x20-byte building archetype height table entry at gArenaWork_0845. */
typedef struct BhAiBuildingTypeHeight {
    s16 height_offset;  /* 0x00: Camera target vertical offset */
    u8 data_02[0x1E];   /* 0x02..0x1F: Remaining building type data */
} BhAiBuildingTypeHeight;

/* 0x5C-byte vehicle slot entry at gBhState_0011. */
typedef struct BhAiVehicleSlot {
    s16 pos_x;          /* 0x00: Vehicle world X */
    s16 pos_y;          /* 0x02: Vehicle world Y */
    s16 pos_z;          /* 0x04: Vehicle world Z */
    u8 data_06[0x14];   /* 0x06..0x19: Intermediate vehicle fields */
    u8 kind_1A;         /* 0x1A: Vehicle archetype kind */
    u8 slot_1B;         /* 0x1B: Reserved vehicle byte */
    u8 data_1C[4];      /* 0x1C..0x1F: Intermediate vehicle fields */
    u16 flags_20;       /* 0x20: Vehicle status bitflags */
    u8 data_22[0x3A];   /* 0x22..0x5B: Remaining vehicle fields */
} BhAiVehicleSlot;

/* 0x50-byte actor slot entry at gBhState_0007. */
typedef struct BhAiActorSlot {
    s16 pos_x;          /* 0x00: Actor world X */
    s16 pos_y;          /* 0x02: Actor world Y */
    s16 pos_z;          /* 0x04: Actor world Z */
    u8 data_06[0x4A];   /* 0x06..0x4F: Remaining actor fields */
} BhAiActorSlot;

/* Camera/world orientation state pointed to by gGameData_0007. */
typedef struct BhAiCameraState {
    u8 data_00[0x0A];   /* 0x00..0x09: Leading camera fields */
    s16 slot_0A;        /* 0x0A: Reset on teleport */
} BhAiCameraState;

/* 12-byte debris color ramp table copied from gGameData_0261. */
typedef struct BhAiDebrisPalette {
    u32 words[3];       /* 0x00..0x0B: Packed palette words */
} BhAiDebrisPalette;

/* Two-byte beam effect handle pair at gArenaWork_0028 (followed by gArenaWork_0029). */
typedef struct BhAiEffectSlotPair {
    u8 slot_00;         /* 0x00: First beam effect handle */
    u8 slot_01;         /* 0x01: Second beam effect handle */
} BhAiEffectSlotPair;

/* 0x170-byte walker runtime slot entry at gArenaWork_0516. */
typedef struct BhAiWalkerSlot {
    u8 data_00[0x10];   /* 0x00..0x0F: Leading walker fields */
    s32 pos_x;          /* 0x10: Walker fixed-point X position */
    s32 pos_z;          /* 0x14: Walker fixed-point Z position */
    u8 data_18[0x0A];   /* 0x18..0x21: Intermediate walker fields */
    u8 status_22;       /* 0x22: Walker active/status byte */
    u8 data_23[0x14D];  /* 0x23..0x16F: Remaining walker state */
} BhAiWalkerSlot;

/* Triad of X/Z ground offsets for the three harvester energy beams. */
typedef struct BhAiBeamTriad {
    s16 x0;
    s16 z0;
    s16 x1;
    s16 z1;
    s16 x2;
    s16 z2;
} BhAiBeamTriad;

#endif /* AI_ALIEN_HARVESTERS_STATE_H */
