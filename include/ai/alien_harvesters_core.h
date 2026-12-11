#ifndef AI_ALIEN_HARVESTERS_CORE_H
#define AI_ALIEN_HARVESTERS_CORE_H

#include "common.h"

/* Fixed-point binary angle constants (0x10000 = 360 deg, 0x8000 = 180 deg). */
#define BH_HARV_ANGLE_FULL_TURN_I        0x10000
#define BH_HARV_ANGLE_HALF_TURN          0x8000
#define BH_HARV_ANGLE_HALF_TURN_PLUS_1   0x8001
#define BH_HARV_ANGLE_LARGE_WRAP_THRESH  0xA001
#define BH_HARV_ANGLE_90_DEG             0x4000
#define BH_HARV_ANGLE_90_DEG_PLUS_1      0x4001
#define BH_HARV_ANGLE_45_DEG             0x2000
#define BH_HARV_ANGLE_135_DEG            0x6000
#define BH_HARV_ANGLE_MASK               0xFFFFU

#define BH_HARV_ANGLE_HALF_SCALE_F       32768.0f
#define BH_HARV_ANGLE_HALF_SCALE_D       32768.0
#define BH_HARV_HALF_CIRCLE_DEG          180.0
#define BH_HARV_PI                       3.141592654

/* Steering decisions returned by AlienHarvesters_001. */
enum BhHarvSteerDir {
    BH_HARV_STEER_NONE  = 0,
    BH_HARV_STEER_LEFT  = 1,
    BH_HARV_STEER_RIGHT = 2
};

#define BH_HARV_STEER_MIN_LEFT           (-4)
#define BH_HARV_STEER_MAX_RIGHT          5

/* Turn step speeds and divisors used in AlienHarvesters_002 and AlienHarvesters_004. */
#define BH_HARV_TURN_STEP_FAST           0x5DC
#define BH_HARV_TURN_DIVISOR_STAND       7
#define BH_HARV_TURN_DIVISOR_WADE        10

/* Player swimming/status and entity flag bitmasks. */
#define BH_HARV_STATUS_SWIMMING          0x4U
#define BH_HARV_ENTITY_FLAG_004          0x4U
#define BH_HARV_ENTITY_FLAG_800          0x800U

/* Animation definition flag bits in BhHarvAnimDef.flags. */
#define BH_HARV_ANIM_FLAG_LOOP           0x1U
#define BH_HARV_ANIM_FLAG_CHAIN          0x2U
#define BH_HARV_ANIM_FLAG_BLENDED        0x4U
#define BH_HARV_ANIM_FLAG_LOCKED         0x8U
#define BH_HARV_ANIM_FLAG_RESET_Y        0x10U
#define BH_HARV_ANIM_FLAG_MIRROR         0x20U
#define BH_HARV_ANIM_FLAG_TURN_RETURN    0x100U
#define BH_HARV_ANIM_FLAG_ROOT_MOTION    0x800U

/* Skeletal animation IDs referenced across player/harvester movement and turning. */
enum BhHarvAnimId {
    BH_HARV_ANIM_NONE            = -1,
    BH_HARV_ANIM_IDLE            = 0x00,
    BH_HARV_ANIM_LOCOMOTION_MIN  = 0x03,
    BH_HARV_ANIM_TURN_STAND_R    = 0x0E,
    BH_HARV_ANIM_TURN_STAND_L    = 0x0F,
    BH_HARV_ANIM_ALIGN_YAW       = 0x10,
    BH_HARV_ANIM_STEP_16         = 0x16,
    BH_HARV_ANIM_STEP_17         = 0x17,
    BH_HARV_ANIM_TURN_180        = 0x18,
    BH_HARV_ANIM_TURN_90_R       = 0x1B,
    BH_HARV_ANIM_TURN_90_L       = 0x1C,
    BH_HARV_ANIM_TURN_135_L      = 0x1D,
    BH_HARV_ANIM_TURN_45_L       = 0x1E,
    BH_HARV_ANIM_TURN_135_R      = 0x1F,
    BH_HARV_ANIM_TURN_45_R       = 0x20,
    BH_HARV_ANIM_STOP_MAX        = 0x24,
    BH_HARV_ANIM_ACTION_28       = 0x28,
    BH_HARV_ANIM_SPECIAL_3B      = 0x3B,
    BH_HARV_ANIM_ACTION_5B       = 0x5B,
    BH_HARV_ANIM_ACTION_5C       = 0x5C,
    BH_HARV_ANIM_WADE_IDLE       = 0x61,
    BH_HARV_ANIM_WADE_TURN_L     = 0x62,
    BH_HARV_ANIM_WADE_TURN_R     = 0x63,
    BH_HARV_ANIM_SWIM_IDLE       = 0x64
};

#define BH_HARV_SKELETAL_PART_COUNT      0x10
#define BH_HARV_WAYPOINT_NONE            0x7FFF

/* Slope speed-damping thresholds (degrees) and scale factors in AlienHarvesters_007. */
#define BH_HARV_SLOPE_DEG_10             (-10.0f)
#define BH_HARV_SLOPE_DEG_15             (-15.0f)
#define BH_HARV_SLOPE_DEG_20             (-20.0f)
#define BH_HARV_SLOPE_DEG_25             (-25.0f)
#define BH_HARV_SLOPE_SCALE_90           0.9f
#define BH_HARV_SLOPE_SCALE_80           0.8f
#define BH_HARV_SLOPE_SCALE_70           0.7f
#define BH_HARV_SLOPE_SCALE_60           0.6f

/* Union bridging 32-bit addresses/bit-patterns and host pointers/floats without plain pointer casts. */
typedef union BhHarvAddrConv {
    uintptr_t addr;
    void *ptr;
} BhHarvAddrConv;

typedef union BhHarvFloatBitsConv {
    u32 bits;
    f32 fval;
} BhHarvFloatBitsConv;

/* Function pointer types for callees whose bh_prototypes.h declarations omit return values or args. */
typedef void *(*BhHarvTypeMotionFn)(s16 *entity);
typedef s16 (*BhHarvGroundSlopeFn)(s16 pos_x, s16 pos_z, s16 yaw);

/* 0x5C-byte dynamic actor/vehicle entity slice used by movement and turning helpers. */
typedef struct BhHarvEntity {
    s16 pos_x;              /* 0x00: Integer world X coordinate */
    s16 slot_02;            /* 0x02: Reserved/auxiliary halfword */
    s16 pos_z;              /* 0x04: Integer world Z coordinate */
    u8 slot_06[0x08];       /* 0x06: Intermediate entity fields */
    s16 yaw;                /* 0x0E: Heading angle (16-bit binary angle) */
    s16 slot_10;            /* 0x10: Intermediate halfword */
    s16 pos_y;              /* 0x12: Integer world Y coordinate */
    u8 slot_14[0x0C];       /* 0x14: Intermediate entity fields */
    u16 flags_20;           /* 0x20: Entity status bitmask */
    u8 slot_22[0x2A];       /* 0x22: Intermediate entity fields */
    f32 pos_x_f;            /* 0x4C: Floating-point world X coordinate */
    f32 pos_y_f;            /* 0x50: Floating-point world Y coordinate */
    f32 pos_z_f;            /* 0x54: Floating-point world Z coordinate */
    f32 ground_y_f;         /* 0x58: Floating-point surface/elevation coordinate */
} BhHarvEntity;

/* 0x20-byte vehicle/harvester motion tuning table entry at gGameData_0241. */
typedef struct BhHarvMotionParams {
    u8 slot_00[0x18];       /* 0x00: Leading archetype fields */
    s16 slot_18;            /* 0x18: Base pitch/lean parameter copied to slot_20 */
    s16 slot_1A;            /* 0x1A: Forward/speed scale parameter */
    s16 slot_1C;            /* 0x1C: Lateral/tilt scale parameter */
    s16 tilt_angle;         /* 0x1E: Maximum tilt angle for input interpolation */
} BhHarvMotionParams;

/* Output motion state block returned by AlienHarvesters_101 (0x68 or 0x70 bytes). */
typedef struct BhHarvTypeMotionView {
    u8 slot_00[0x20];       /* 0x00: Leading archetype state */
    s16 slot_20;            /* 0x20: Pitch/lean output */
    s16 slot_22;            /* 0x22: Sine-weighted lateral/speed output */
    s16 slot_24;            /* 0x24: Cosine-weighted tilt output */
} BhHarvTypeMotionView;

/* 0x18-byte scripted waypoint path buffer at gArenaWork_0458. */
typedef struct BhHarvWaypointPath {
    s16 mode;               /* 0x00: Pathing mode */
    s16 count;              /* 0x02: Total waypoint count */
    s16 step_index;         /* 0x04: Current waypoint index (gArenaWork_0459) */
    s16 wp_x[2];            /* 0x06: Waypoint X coordinates (0x7FFF = sentinel) */
    s16 wp_y[2];            /* 0x0A: Waypoint Y coordinates */
    s16 wp_z[2];            /* 0x0E: Waypoint Z coordinates */
    s16 wp_yaw[2];          /* 0x12: Waypoint target Yaws */
    s16 anim_id;            /* 0x16: Associated animation ID */
} BhHarvWaypointPath;

/* Active animation clip buffer header/tail slice (0xE58 bytes). */
typedef struct BhHarvAnimClip {
    u8 slot_00[0xE50];      /* 0x000: Track headers and keyframe payload */
    s32 asset_id;           /* 0xE50: Active ROM asset ID (0 when finished) */
    u32 slot_E54;           /* 0xE54: Trailing alignment word */
} BhHarvAnimClip;

/* 0x34-byte animation descriptor entry in gGameData_0250. */
typedef struct BhHarvAnimDef {
    s32 clip_id;            /* 0x00: Animation clip asset/offset ID */
    u32 flags;              /* 0x04: Playback, blending, and motion flags */
    s32 next_anim_id;       /* 0x08: Follow-up animation ID or blend-restart flag */
    s32 blend_entry_id;     /* 0x0C: Secondary BhHarvAnimDef index for blended clips */
    s32 align_yaw;          /* 0x10: Target yaw applied after BH_HARV_ANIM_ALIGN_YAW */
    s32 chain_enabled;      /* 0x14: Nonzero when clip chains automatically on end */
    u8 max_loops;           /* 0x18: Repeat count threshold before chaining */
    u8 slot_19[3];          /* 0x19: Alignment bytes */
    s32 chain_next_anim;    /* 0x1C: Chained animation ID after loop completion */
    u8 slot_20[0x14];       /* 0x20: Animation name and trailing bytes */
} BhHarvAnimDef;

/* Skeletal animation controller instance for player (gArenaWork_0463) and partner (gArenaWork_0474). */
typedef struct BhHarvSkeletalState {
    s16 step_flags_00;      /* 0x000: Root part X rotation / step state */
    s16 turn_lock_02;       /* 0x002: Root part Y rotation / turn lock */
    s16 state_04;           /* 0x004: Root part Z rotation / state */
    s16 slot_06;            /* 0x006: Root part alignment halfword */
    f32 root_motion_x;      /* 0x008: Root part X translation */
    f32 root_motion_y;      /* 0x00C: Root part Y translation */
    f32 root_motion_z;      /* 0x010: Root part Z translation */
    s32 frame_count;        /* 0x014: Root part keyframe count */
    s16 root_frame_hi_18;   /* 0x018: Upper 16 bits of root keyframe index */
    s16 root_frame_index;   /* 0x01A: Low 16 bits of root keyframe index */
    f32 root_elapsed_time;  /* 0x01C: Root part elapsed keyframe time */
    u8 slot_20[0x3E4];      /* 0x020: Remaining skeletal bone states */
    u32 clip_a_addr;        /* 0x404: Primary animation clip 32-bit address */
    u32 clip_b_addr;        /* 0x408: Secondary blend clip 32-bit address */
    s32 anim_id;            /* 0x40C: Active animation ID */
    f32 anim_dt;            /* 0x410: Animation time step */
    f32 prev_root_x;        /* 0x414: Previous frame root X translation */
    f32 prev_root_z;        /* 0x418: Previous frame root Z translation */
    u8 loop_count;          /* 0x41C: Completed loop counter for chained clips */
    u8 slot_41D[3];         /* 0x41D: Trailing alignment bytes */
} BhHarvSkeletalState;

#endif /* AI_ALIEN_HARVESTERS_CORE_H */
