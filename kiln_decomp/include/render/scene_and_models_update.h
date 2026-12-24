#ifndef RENDER_SCENE_AND_MODELS_UPDATE_H
#define RENDER_SCENE_AND_MODELS_UPDATE_H

#include "common.h"

/* Actor table bounds, sentinel values, and table scan counts. */
#define BH_SCENE_ACTOR_NONE            0xFFU
#define BH_SCENE_PART_NONE             (-1)
#define BH_SCENE_PART_INVALID_U8       0xFF
#define BH_SCENE_SPAWNER_TYPE_ID       0x19U
#define BH_SCENE_SLOT12_SCAN_COUNT     0x0F
#define BH_SCENE_CHILD_SPAWN_CAP_LO    0x0C
#define BH_SCENE_CHILD_SPAWN_CAP_HI    6
#define BH_SCENE_ANIM_YAW_CAP          5

/* Actor status bitmasks in BhSceneActor.flags_20. */
#define BH_SCENE_FLAG_BANK_DECAY       0x00000010U
#define BH_SCENE_FLAG_SHOOT_MASK       0x00000600U
#define BH_SCENE_FLAG_ATTACK_ACTIVE    0x00001000U
#define BH_SCENE_FLAG_ENGAGE_ACTIVE    0x00002000U
#define BH_SCENE_FLAG_ATTACK_CLOSING   0x00004000U
#define BH_SCENE_FLAG_ATTACK_MASK      0x00005000U
#define BH_SCENE_FLAG_ALERT            0x00008000U
#define BH_SCENE_FLAG_DEAD             0x00100000U
#define BH_SCENE_FLAG_CLEAR_ON_GRID_6  0x00402000U
#define BH_SCENE_FLAG_CLEAR_800000     0x00800000U
#define BH_SCENE_FLAG_SPAWNED_CHILD    0x01000000U
#define BH_SCENE_FLAG_HOVER_PLAYER     0x08000000U
#define BH_SCENE_FLAG_CAN_ATTACK       0x80000000U

/* Archetype, state, and player/vehicle bitmasks. */
#define BH_SCENE_TYPE_FLAG_GROUND_SNAP 0x00000001U
#define BH_SCENE_STATE_PATROL_LOCK     0x01U
#define BH_SCENE_PLAYER_FLAG_AIRBORNE  0x0002U
#define BH_SCENE_PLAYER_GROUND_OFFSET  0x19
#define BH_SCENE_PLAYER_HOVER_OFFSET   0x12C
#define BH_SCENE_FRAME_PHASE_MASK      0x03

/* Fixed-point angles, distances, speeds, and math scales. */
#define BH_SCENE_FIXED16_SCALE         32768.0
#define BH_SCENE_QUARTER_TURN          0x4000
#define BH_SCENE_CONE_QUARTER          0x3FFFU
#define BH_SCENE_CONE_ENGAGE           0x27D0U
#define BH_SCENE_CONE_FLEE_MIN         0x6001
#define BH_SCENE_ORBIT_OFFSET_ANGLE    0x6000
#define BH_SCENE_ORBIT_RADIUS_D        600.0
#define BH_SCENE_ORBIT_PARAM_A         0x258
#define BH_SCENE_ORBIT_PARAM_B         0x28A
#define BH_SCENE_CAM_ANGLE_2000        0x2000
#define BH_SCENE_CAM_ANGLE_4000        0x4000
#define BH_SCENE_BUILDING_RANGE_2000   0x07D0U
#define BH_SCENE_SPIN_DELTA            0x2EE0

/* Spawner hatch animation, projectile, and burst constants. */
#define BH_SCENE_HATCH_OPEN_MAX        0x2000
#define BH_SCENE_HATCH_OPEN_SHIFT      7
#define BH_SCENE_HATCH_CLOSE_STEP      (-0x200)
#define BH_SCENE_HATCH_CLOSE_TICKS     0x11
#define BH_SCENE_HATCH_OPEN_TICKS      0x10
#define BH_SCENE_HATCH_MID_TICKS       0x18
#define BH_SCENE_BURST_INT_DEFAULT     0x0A
#define BH_SCENE_BURST_INT_SLOW        0x0F
#define BH_SCENE_HEALTH_DIVISOR        10
#define BH_SCENE_SPAWN_COOLDOWN_BASE   0x14
#define BH_SCENE_SPAWN_COOLDOWN_MOD    50
#define BH_SCENE_SPAWN_OFFSET_D        100.0
#define BH_SCENE_SPAWN_TARGET_DIST_D   400.0
#define BH_SCENE_SPAWN_YAW_MOD         4000
#define BH_SCENE_SPAWN_YAW_BIAS        0x07D0
#define BH_SCENE_SPAWN_INIT_SPEED      0x0460
#define BH_SCENE_SPAWN_INIT_TIMER      0x1E
#define BH_SCENE_TYPE_SPECIAL_A        0x0A
#define BH_SCENE_TYPE_SPECIAL_D        0x0D
#define BH_SCENE_SPECIAL_A_TIMER       0x64

/* Smoke, spark, and projectile effect parameters. */
#define BH_SCENE_SMOKE_OFFSET_F        180.0f
#define BH_SCENE_SMOKE_DIR_SCALE_F     127.0f
#define BH_SCENE_SMOKE_Y_STEP_1        0x0A
#define BH_SCENE_SMOKE_Y_STEP_2        0x1E
#define BH_SCENE_SMOKE_Y_STEP_3        0x32
#define BH_SCENE_SMOKE_PARAM_A         0x1E
#define BH_SCENE_SMOKE_PARAM_B         0x28
#define BH_SCENE_SMOKE_PARAM_C         0x32
#define BH_SCENE_SMOKE_LIFE_1          0x3C
#define BH_SCENE_SMOKE_LIFE_2          0x46
#define BH_SCENE_SMOKE_MOD_A           5
#define BH_SCENE_SMOKE_BASE_A          4
#define BH_SCENE_SMOKE_MOD_B           90
#define BH_SCENE_SMOKE_BASE_B          0x28
#define BH_SCENE_SMOKE_COLOR_R         0xF0
#define BH_SCENE_SMOKE_COLOR_G         0xC8
#define BH_SCENE_SMOKE_COLOR_B         0x14
#define BH_SCENE_SMOKE_COLOR_A         0xFF

#define BH_SCENE_SHOT_DIST_ERA1        0x0140
#define BH_SCENE_SHOT_DIST_ERA4        0x00C8
#define BH_SCENE_SHOT_DIST_DEFAULT     0x00FA
#define BH_SCENE_SHOT_Y_OFFSET         0x50
#define BH_SCENE_SHOT_COOLDOWN         0x0AU
#define BH_SCENE_SHOT_FX_SIZE          0x14
#define BH_SCENE_SHOT_FX_LIFE          0xC8
#define BH_SCENE_SHOT_DEBRIS_BIAS      0x1C2
#define BH_SCENE_SHOT_DEBRIS_SHIFT     9
#define BH_SCENE_SHOT_DEBRIS_KIND      0x0C
#define BH_SCENE_SHOT_DEBRIS_COUNT     6
#define BH_SCENE_SHOT_DEBRIS_RAD       0x28U
#define BH_SCENE_GREECE_SLOT1C_ALT     0x33
#define BH_SCENE_GREECE_SLOT1C_DEFAULT 0x2F

/* Flight banking, vertical tilt, and wave operation constants. */
#define BH_SCENE_PITCH_BLEND_NUM       0x70
#define BH_SCENE_ROLL_STEP             0x01F4
#define BH_SCENE_ROLL_LIMIT            0x1388
#define BH_SCENE_TILT_SCALE_F          8000.0f
#define BH_SCENE_TILT_DECAY            0xC8
#define BH_SCENE_TILT_MIN              0x0FA0
#define BH_SCENE_TILT_MAX              0x1F40
#define BH_SCENE_ALTITUDE_STEP         7
#define BH_SCENE_TERRAIN_SHIFT         8
#define BH_SCENE_ENGAGE_COOLDOWN_MULT  0x12C
#define BH_SCENE_ENGAGE_DELAY_TICKS    0x28
#define BH_SCENE_GRID_EVAL_DONE        4
#define BH_SCENE_GRID_EVAL_CLEAR       6
#define BH_SCENE_GRID_ANIM_STEP        3
#define BH_SCENE_WAVE_OP_ENGAGE        0x17
#define BH_SCENE_WAVE_OP_SPAWN         0x19
#define BH_SCENE_WAVE_OP_FLIGHT        0x1C
#define BH_SCENE_HUD_FX_PARAM          0x8CU
#define BH_SCENE_HUD_FX_TIMER          0x0FU
#define BH_SCENE_HUD_FX_SCALE          0x28U
#define BH_SCENE_PROBE_X               0x3D
#define BH_SCENE_PROBE_Y               9
#define BH_SCENE_PROBE_Z               0x72
#define BH_SCENE_BOSS_VARIANT_ALT      2
#define BH_SCENE_BEACON_TIMER_DIV      1000U
#define BH_SCENE_BEACON_RES_CLEAR      1
#define BH_SCENE_BEACON_RES_ALT        2

/* Era identifiers stored in gBhState_0004. */
typedef enum BhSceneEraId {
    BH_SCENE_ERA_AMERICA = 1,
    BH_SCENE_ERA_JAVA    = 2,
    BH_SCENE_ERA_SIBERIA = 3,
    BH_SCENE_ERA_GREECE  = 4
} BhSceneEraId;

/* Typed function-pointer bridge for WorldGrid_056 whose binary ABI takes a single u8 index. */
typedef void (*BhSceneWorldGridUpdateFn)(u8 actor_idx);

/* Union converting 32-bit guest virtual addresses to host pointers without plain casts. */
typedef union BhSceneAddrConv {
    uintptr_t addr;
    void *ptr;
} BhSceneAddrConv;

/* 0x50-byte actor slot entry anchored at gBhState_0007. */
typedef struct SceneAndModelsBhSceneActor {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 heading_yaw;            /* 0x06: Facing heading angle */
    s16 roll_08;                /* 0x08: Banking roll angle */
    s16 tilt_0A;                /* 0x0A: Pitch/tilt angle */
    s16 part_root;              /* 0x0C: Root part index in gArenaWork_0002 (low byte also used) */
    s16 move_yaw;               /* 0x0E: Movement yaw angle */
    s16 pitch_10;               /* 0x10: Vertical climb/dive pitch */
    s16 speed_fixed;            /* 0x12: Forward speed */
    s16 target_x;               /* 0x14: Navigation target X coordinate */
    s16 target_y;               /* 0x16: Navigation target Y coordinate */
    s16 target_z;               /* 0x18: Navigation target Z coordinate */
    u8 type_id;                 /* 0x1A: Archetype index into gArenaWork_0010 */
    u8 variant_1B;              /* 0x1B: Boss/variant selector */
    s16 health;                 /* 0x1C: Current hit points */
    s16 cooldown_1E;            /* 0x1E: Engagement state cooldown */
    u32 flags_20;               /* 0x20: Actor status bitflags */
    u8 spawn_count_24;          /* 0x24: Number of spawned child actors */
    u8 spawner_idx_25;          /* 0x25: Spawning actor index */
    u8 timer_26;                /* 0x26: Attack/parent countdown timer */
    u8 data_27[3];              /* 0x27..0x29: Intermediate actor bytes */
    s16 desired_yaw_2A;         /* 0x2A: Desired steering yaw */
    s16 timer_2C;               /* 0x2C: Sequence tick / previous speed */
    u8 data_2E[8];              /* 0x2E..0x35: Intermediate actor state */
    u8 anim_step_36;            /* 0x36: Articulated grid animation step */
    u8 slot_37;                 /* 0x37: Reserved alignment byte */
    u8 data_38[2];              /* 0x38..0x39: Intermediate halfword */
    s16 timer_3A;               /* 0x3A: Engagement timer */
    s8 spawn_type_3C;           /* 0x3C: Child actor archetype / spawner quota */
    s8 spawn_burst_3D;          /* 0x3D: Remaining burst spawn count */
    u8 data_3E[8];              /* 0x3E..0x45: Intermediate actor state */
    u8 attack_cd_46;            /* 0x46: Projectile shot cooldown */
    u8 state_47;                /* 0x47: Behavior state bitflags */
    u8 data_48[3];              /* 0x48..0x4A: Intermediate actor bytes */
    u8 keyframe_step_4B;        /* 0x4B: Current keyframe index */
    u8 data_4C[4];              /* 0x4C..0x4F: Trailing actor bytes */
} SceneAndModelsBhSceneActor;

/* 0x68-byte actor archetype record anchored at gArenaWork_0010. */
typedef struct BhSceneActorType {
    u8 data_00[0x1C];           /* 0x00..0x1B: Leading archetype parameters */
    s32 slot_1C;                /* 0x1C: Dynamic projectile/effect parameter */
    s16 attach_x_20;            /* 0x20: Local attachment X offset */
    s16 attach_y_22;            /* 0x22: Local attachment Y offset */
    s16 attach_z_24;            /* 0x24: Local attachment Z offset */
    u8 data_26[0x14];           /* 0x26..0x39: Intermediate archetype parameters */
    u16 max_health_3A;          /* 0x3A: Maximum archetype health */
    u8 data_3C[2];              /* 0x3C..0x3D: Intermediate halfword */
    s16 speed_step_3E;          /* 0x3E: Acceleration step */
    s16 move_speed_40;          /* 0x40: Cruise movement speed */
    s16 turn_thresh_42;         /* 0x42: Yaw delta threshold for banking */
    u8 data_44[0x10];           /* 0x44..0x53: Intermediate archetype parameters */
    u32 flags_54;               /* 0x54: Archetype capability flags */
    u8 data_58[0x10];           /* 0x58..0x67: Trailing archetype parameters */
} BhSceneActorType;

/* 0x10-byte articulated part node anchored at gArenaWork_0002. */
typedef struct BhScenePartNode {
    s16 pos_x;                  /* 0x00: Local X offset */
    s16 pos_y;                  /* 0x02: Local Y offset */
    s16 pos_z;                  /* 0x04: Local Z offset */
    u16 rot_z_06;               /* 0x06: Joint Z rotation angle */
    u8 data_08[4];              /* 0x08..0x0B: Joint orientation fields */
    s8 child_idx;               /* 0x0C: First child part index, or -1 */
    s8 sibling_idx;             /* 0x0D: Next sibling part index, or -1 */
    s16 anim_active_0E;         /* 0x0E: Nonzero while keyframe animation is active */
} BhScenePartNode;

/* 0x10-byte auxiliary part state entry anchored at gArenaWork_0227. */
typedef struct BhScenePartAux {
    u16 saved_yaw_00;           /* 0x00: Saved part yaw angle */
    u8 data_02[0x0E];           /* 0x02..0x0F: Remaining auxiliary fields */
} BhScenePartAux;

/* 0x10-byte animation yaw table entry anchored at gGameData_0147. */
typedef struct BhSceneAnimYawEntry {
    u16 yaw_00;                 /* 0x00: Recorded part yaw angle */
    u8 data_02[0x0E];           /* 0x02..0x0F: Remaining animation entry bytes */
} BhSceneAnimYawEntry;

/* 0x10-byte keyframe payload block passed to SceneAnd_049. */
typedef struct BhSceneKeyframe {
    u8 data_00[0x10];           /* 0x00..0x0F: Opaque keyframe record */
} BhSceneKeyframe;

/* 0x12-byte scene slot entry scanned backwards from gArenaWork_0290. */
typedef struct BhSceneSlot12 {
    u8 data_00[0x0C];           /* 0x00..0x0B: Leading slot fields */
    s16 state_0C;               /* 0x0C: Slot occupancy state (-1 when free) */
    u8 data_0E[4];              /* 0x0E..0x11: Trailing slot bytes */
} BhSceneSlot12;

/* Active player/vehicle entity slice pointed to by gBhState_0019. */
typedef struct SceneAndModelsBhScenePlayerEntity {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 heading_yaw;            /* 0x06: Facing heading angle */
    u8 data_08[0x18];           /* 0x08..0x1F: Intermediate entity fields */
    u16 flags_20;               /* 0x20: Entity status flags */
} SceneAndModelsBhScenePlayerEntity;

/* 24-bit RGB color entry in the era palette table at gGameData_0009. */
typedef struct BhSceneRgbColor {
    u8 r;                       /* 0x00: Red channel */
    u8 g;                       /* 0x01: Green channel */
    u8 b;                       /* 0x02: Blue channel */
} BhSceneRgbColor;

/* 8-byte per-era completion entry anchored at gBhState_0207. */
typedef struct BhSceneEraProgress {
    s32 score;                  /* 0x00: Era score snapshot */
    u16 time_seconds;           /* 0x04: Elapsed time in seconds */
    u16 humans_saved;           /* 0x06: Saved humans count */
} BhSceneEraProgress;

/* Player score slice pointed to by gBhState_0214. */
typedef struct BhScenePlayerScore {
    u8 data_00[0x30];           /* 0x00..0x2F: Preceding player state fields */
    s32 score;                  /* 0x30: Current player score */
} BhScenePlayerScore;

#endif /* RENDER_SCENE_AND_MODELS_UPDATE_H */
