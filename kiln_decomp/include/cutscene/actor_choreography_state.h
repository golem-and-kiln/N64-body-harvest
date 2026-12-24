#ifndef CUTSCENE_ACTOR_CHOREOGRAPHY_STATE_H
#define CUTSCENE_ACTOR_CHOREOGRAPHY_STATE_H

#include "common.h"

/* Interior grid cell size and tile/object sentinel values. */
#define BH_CS_TILE_SIZE              96
#define BH_CS_TILE_BLOCKED           0xFFU
#define BH_CS_OBJ_DOOR_BLOCKER       0x1EU
#define BH_CS_SEARCH_TABLE_END       0xFFU

/* Camera-space frustum culling thresholds in Cs_Task_093. */
#define BH_CS_FRUSTUM_NEAR_OFFSET    0x28
#define BH_CS_FRUSTUM_MAX_DEPTH      0x3C1

/* Math, fixed-point angle, and analog stick scaling constants. */
#define BH_CS_PI                     3.141592654
#define BH_CS_FIXED16_SCALE          32768.0
#define BH_CS_ANGLE_90_DEG           0x4000
#define BH_CS_ANGLE_180_DEG          0x8000
#define BH_CS_ANGLE_HALF_CIRCLE_F    180.0f
#define BH_CS_ANGLE_HALF_CIRCLE_D    180.0
#define BH_CS_FIXED16_SCALE_F        32768.0f
#define BH_CS_STICK_DIVISOR          5.0
#define BH_CS_STICK_MAX_SPEED        8.0f
#define BH_CS_STICK_NORM_DIVISOR     13.0
#define BH_CS_TURN_THRESHOLD         0x4000
#define BH_CS_TURN_MAX_STEP          0x05DC
#define BH_CS_TURN_DIVISOR           10
#define BH_CS_WALL_PROBE_RADIUS      15.0f

/* Cutscene state flags in gCsData_0116. */
#define BH_CS_STATE_ACTIVE           0x00000001
#define BH_CS_STATE_INIT_SKIP_ERA    0x00000200
#define BH_CS_STATE_PLAYER_DEAD      0x00004000
#define BH_CS_STATE_INTERACT_REQ     0x00040000

/* Cutscene choreography control flags in gCsData_0189. */
#define BH_CS_CTRL_SEARCH_TURN       0x00000080
#define BH_CS_CTRL_LOCKED            0x00000200

/* Animation descriptor bitmasks in BhCsAnimDesc.flags. */
#define BH_CS_ANIM_FLAG_FREEZE_MOVE  0x00000010U
#define BH_CS_ANIM_FLAG_NO_TURN      0x00000040U
#define BH_CS_ANIM_FLAG_ZERO_SPEED   0x00000100U
#define BH_CS_ANIM_FLAG_ROOT_MOTION  0x00000800U

/* Controller button mask and collision/part counts. */
#define BH_CS_BTN_INTERACT           0x0020
#define BH_CS_PART_COUNT             0x10
#define BH_CS_PLAYER_INIT_POS_X      200.0f
#define BH_CS_PLAYER_INIT_POS_Y      0.0f
#define BH_CS_PLAYER_INIT_POS_Z      116.0f
#define BH_CS_RENDER_FLASH_FRAMES    0x96
#define BH_CS_COLLISION_SLIDE_A      1U
#define BH_CS_COLLISION_SLIDE_B      2U

/* Cutscene actor animation IDs referenced by state/movement tasks. */
typedef enum BhCsAnimId {
    BH_CS_ANIM_FREE_MOVE_8  = 0x08,
    BH_CS_ANIM_TURN_LEFT    = 0x0A,
    BH_CS_ANIM_TURN_RIGHT   = 0x0B,
    BH_CS_ANIM_IDLE         = 0x11,
    BH_CS_ANIM_SEARCH_MED   = 0x1A,
    BH_CS_ANIM_FREE_MOVE_2D = 0x2D,
    BH_CS_ANIM_FREE_MOVE_2E = 0x2E
} BhCsAnimId;

/* Union bridging 32-bit guest addresses and host pointers without plain pointer casts. */
typedef union BhCsAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCsAddrConv;

/* Typed signature for Render_Routine_064, whose binary returns the allocated clip handle in $v0. */
typedef u32 (*BhCsAllocAnimClipFn)(void);

/* 3D floating-point vector used for position and velocity scratch buffers. */
typedef struct BhCsVec3f {
    f32 x; /* 0x00: X coordinate/velocity */
    f32 y; /* 0x04: Y coordinate/velocity */
    f32 z; /* 0x08: Z coordinate/velocity */
} BhCsVec3f;

/* Controller pad input state (buttons + analog stick). */
typedef struct BhCsPadInput {
    u16 buttons; /* 0x00: Held button bitmask */
    s8 stick_x;  /* 0x02: Analog stick X axis */
    s8 stick_y;  /* 0x03: Analog stick Y axis */
} BhCsPadInput;

/* Slice of the active player/vehicle record pointed to by gBhState_0019. */
typedef struct ActorChoreographyStateBhCsPlayerView {
    s16 pos_x;        /* 0x00: World X coordinate */
    s16 pos_y;        /* 0x02: World Y coordinate */
    s16 pos_z;        /* 0x04: World Z coordinate */
    u8 data_06[0x16]; /* 0x06..0x1B: Intermediate player/vehicle fields */
    s16 health;       /* 0x1C: Current player/vehicle hit points */
} ActorChoreographyStateBhCsPlayerView;

/* Interior room header pointed to by gCsData_0130. */
typedef struct BhCsRoomHeader {
    u8 data_00[0x40];     /* 0x00..0x3F: Room header and object types */
    u8 obj_grid_x[0x10];  /* 0x40..0x4F: Grid column index per room object */
    u8 obj_grid_z[0x10];  /* 0x50..0x5F: Grid row index per room object */
} BhCsRoomHeader;

/* 0x30-byte interior room object entry in gCsData_0169. */
typedef struct BhCsSceneObject {
    u8 type;          /* 0x00: Object type ID (0x1E = door blocker) */
    u8 data_01[0x23]; /* 0x01..0x23: Transform and runtime state */
    f32 open_progress;/* 0x24: Door/object open progress (0.0f when closed) */
    u8 data_28[0x08]; /* 0x28..0x2F: Trailing state fields */
} BhCsSceneObject;

/* 0x34-byte animation descriptor entry in gCsData_0026. */
typedef struct BhCsAnimDesc {
    u32 flags;        /* 0x00: Animation control bitmask */
    u8 data_04[0x30]; /* 0x04..0x33: Remaining descriptor fields */
} BhCsAnimDesc;

/* 0x58-byte cutscene actor state struct stored at gCsData_0193. */
typedef struct ActorChoreographyStateBhCsActorState {
    u8 data_00[0x06]; /* 0x00..0x05: Leading actor state bytes */
    s16 move_yaw;     /* 0x06: Base movement orientation angle */
    u8 data_08[0x06]; /* 0x08..0x0D: Intermediate state bytes */
    s16 yaw;          /* 0x0E: Current facing yaw angle */
    s16 data_10;      /* 0x10: Reserved halfword */
    s16 pitch_12;     /* 0x12: Secondary pitch/tilt angle */
    u8 data_14[0x0E]; /* 0x14..0x21: Intermediate actor fields */
    s16 idle_timer_22;/* 0x22: Cleared while movement input is active */
    u8 data_24[0x28]; /* 0x24..0x4B: Intermediate actor fields */
    f32 pos_x;        /* 0x4C: World X coordinate */
    f32 pos_y;        /* 0x50: World Y coordinate */
    f32 pos_z;        /* 0x54: World Z coordinate */
} ActorChoreographyStateBhCsActorState;

/* 0x40-byte skeletal part state within BhCsPlayerAnimState. */
typedef struct BhCsAnimPartState {
    s16 rot_x;        /* 0x00: Current X rotation */
    s16 rot_y;        /* 0x02: Current Y rotation */
    s16 rot_z;        /* 0x04: Current Z rotation */
    s16 slot_06;      /* 0x06: Alignment halfword */
    f32 pos_x;        /* 0x08: Current X translation */
    f32 pos_y;        /* 0x0C: Current Y translation */
    f32 pos_z;        /* 0x10: Current Z translation */
    u8 data_14[0x2C]; /* 0x14..0x3F: Keyframe interpolation state */
} BhCsAnimPartState;

/* 0x41C-byte cutscene player skeletal animation controller at gCsData_0196. */
typedef struct BhCsPlayerAnimState {
    BhCsAnimPartState parts[BH_CS_PART_COUNT]; /* 0x000..0x3FF: Skeletal bone states */
    u32 data_400;                              /* 0x400: Header state word */
    u32 primary_clip_addr;                     /* 0x404: Active animation clip handle */
    s32 secondary_clip_addr;                   /* 0x408: Secondary animation clip handle */
    s32 cur_anim;                              /* 0x40C: Current animation ID */
    f32 anim_speed;                            /* 0x410: Animation playback speed */
    f32 prev_root_x;                           /* 0x414: Previous root bone X offset */
    f32 prev_root_z;                           /* 0x418: Previous root bone Z offset */
} BhCsPlayerAnimState;

/* Wall-probe collision result struct at gCsData_0186. */
typedef struct BhCsWallProbeResult {
    f32 resolved_x;   /* 0x00: Resolved X coordinate */
    f32 resolved_y;   /* 0x04: Resolved Y coordinate */
    f32 resolved_z;   /* 0x08: Resolved Z coordinate */
    s16 data_0C;      /* 0x0C: Reserved halfword */
    u8 hit_type;      /* 0x0E: Collision surface/side code */
    u8 data_0F;       /* 0x0F: Alignment byte */
    f32 push_dist;    /* 0x10: Wall push distance */
} BhCsWallProbeResult;

/* 2-byte search animation lookup entry consumed by Cs_Task_104. */
typedef struct BhCsSearchAnimEntry {
    u8 object_id;     /* 0x00: Interior object ID (0xFF terminates list) */
    u8 anim_id;       /* 0x01: Matching search animation ID */
} BhCsSearchAnimEntry;

#endif /* CUTSCENE_ACTOR_CHOREOGRAPHY_STATE_H */
