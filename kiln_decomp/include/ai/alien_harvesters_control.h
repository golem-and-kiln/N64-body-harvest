#ifndef AI_ALIEN_HARVESTERS_CONTROL_H
#define AI_ALIEN_HARVESTERS_CONTROL_H

#include "common.h"
#include "types/bh_structs.h"

/* Vehicle slot table and active-vehicle limits. */
#define BH_HARV_CTRL_VEHICLE_SLOTS        128
#define BH_HARV_CTRL_OBSTACLE_MAX_IDX     0x95
#define BH_HARV_CTRL_OBSTACLE_MIN_KIND    0x0E

/* Vehicle slot status flags at BhHarvCtrlVehicleSlot.flags_20. */
#define BH_HARV_CTRL_FLAG_MOUNTED         0x0001U
#define BH_HARV_CTRL_FLAG_ON_GROUND       0x0002U
#define BH_HARV_CTRL_FLAG_ALT_SURFACE     0x0008U
#define BH_HARV_CTRL_FLAG_COLLISION_CLEAR 0x0040U
#define BH_HARV_CTRL_FLAG_GROUND_SNAP     0x0800U
#define BH_HARV_CTRL_FLAG_PLAYER_EXIT     0x8040U
#define BH_HARV_CTRL_FLAG_ACTIVE          0x8000U
#define BH_HARV_CTRL_FLAG_SPAWN_ACTIVE    0x8001U
#define BH_HARV_CTRL_FLAG_DETACH_MASK     0x0003U

/* Global arena/player control bitmasks in gArenaWork_0031 and gArenaWork_0467. */
#define BH_HARV_CTRL_ARENA_FLAG_2         0x0002
#define BH_HARV_CTRL_ARENA_FLAG_REBUILD   0x2000
#define BH_HARV_CTRL_ARENA_FLAG_TOP_BIT   0x80000000U
#define BH_HARV_CTRL_PLAYER_FLAG_SWIMMING 0x0004

/* Era identifiers tested via gBhState_0004 in AlienHarvesters_133 and AlienHarvesters_137. */
typedef enum BhHarvCtrlEraId {
    BH_HARV_CTRL_ERA_1 = 1,
    BH_HARV_CTRL_ERA_2 = 2,
    BH_HARV_CTRL_ERA_4 = 4
} BhHarvCtrlEraId;

/* Special vehicle type IDs checked during mounting and deactivation. */
#define BH_HARV_CTRL_TYPE_ON_FOOT         0U
#define BH_HARV_CTRL_TYPE_ERA2_SPECIAL    1U
#define BH_HARV_CTRL_TYPE_0C              0x0CU
#define BH_HARV_CTRL_TYPE_0E              0x0EU
#define BH_HARV_CTRL_TYPE_11              0x11U
#define BH_HARV_CTRL_MODE_CLEAR_4         4U
#define BH_HARV_CTRL_MODE_CLEAR_8         8U

/* Angle, trig, scale, and placement constants. */
#define BH_HARV_CTRL_TRIG_SCALE           32768.0
#define BH_HARV_CTRL_SQRT2                1.414213562
#define BH_HARV_CTRL_ANGLE_90             0x4000
#define BH_HARV_CTRL_ANGLE_STEP_EVEN      0x8000U
#define BH_HARV_CTRL_ANGLE_STEP_ODD       0xA000U
#define BH_HARV_CTRL_TILE_HALF            0x80
#define BH_HARV_CTRL_TILE_SHIFT           8
#define BH_HARV_CTRL_FUEL_PCT_SCALE       0.01
#define BH_HARV_CTRL_HEALTH_PLAYER        0x2710
#define BH_HARV_CTRL_EXIT_PAD             0x24
#define BH_HARV_CTRL_WATER_MARGIN         0x24
#define BH_HARV_CTRL_WATER_STEP_Y         (-36.0f)
#define BH_HARV_CTRL_WATER_RESTORE_Y      36.0f
#define BH_HARV_CTRL_DEEP_WATER_MARGIN    0x64
#define BH_HARV_CTRL_STEP_HEIGHT_MARGIN   0x32
#define BH_HARV_CTRL_RETRY_LIFT_Y         0x14
#define BH_HARV_CTRL_PROBES_DEFAULT       8
#define BH_HARV_CTRL_PROBES_WITH_CENTER   9
#define BH_HARV_CTRL_CENTER_PROBE_IDX     8

/* Gameplay timers, SFX, rumble, explosion, and HUD constants. */
#define BH_HARV_CTRL_SHIELD_OBJ_KIND      2
#define BH_HARV_CTRL_TIMER_250            0xFA
#define BH_HARV_CTRL_INIT_STATE_NEG       (-0x7FFF)
#define BH_HARV_CTRL_SFX_ENTER_37         0x37
#define BH_HARV_CTRL_RUMBLE_ENTER         0x10
#define BH_HARV_CTRL_EXIT_PARAM_12C       0x12C
#define BH_HARV_CTRL_COMMS_AUDIO_10       0x10
#define BH_HARV_CTRL_DESTRUCT_PARAM_3     3
#define BH_HARV_CTRL_LAVA_COOLDOWN_90     0x5A
#define BH_HARV_CTRL_LAVA_TIMER_1500      0x5DC
#define BH_HARV_CTRL_EXPLODE_RADIUS       0x1D4C0
#define BH_HARV_CTRL_EXPLODE_DAMAGE       0xDAC
#define BH_HARV_CTRL_HUD_MARKER_5         5
#define BH_HARV_CTRL_BITMASK_CLEAR_1C     0x1C
#define BH_HARV_CTRL_GAMEOVER_CODE_50     0x50
#define BH_HARV_CTRL_STATE_FAIL_5         5
#define BH_HARV_CTRL_MOUNT_COOLDOWN_18    0x18
#define BH_HARV_CTRL_MOUNT_INVALID_SLOT   (-1)
#define BH_HARV_CTRL_DETACH_SENTINEL      (-2)
#define BH_HARV_CTRL_HUD_ROT_X_7FFF       0x7FFF
#define BH_HARV_CTRL_HUD_SPIN_SCALE       0x2232U

/* Union for converting between 32-bit guest virtual addresses and host pointers without casts. */
typedef union BhHarvCtrlAddrConv {
    uintptr_t addr;
    void *ptr;
    s16 *s16_ptr;
    s32 *s32_ptr;
} BhHarvCtrlAddrConv;

/* Real signed $v0 query signature for WeaponsAnd_001 (-1 when outside buildings/zones). */
typedef s32 (*BhHarvCtrlGroundQueryFn)(s16 pos_x, s16 pos_z, s16 *out_y);

/* 0x5C-byte dynamic vehicle/harvester/player slot in gBhState_0011. */
typedef struct BhHarvCtrlVehicleSlot {
    s16 pos_x;              /* 0x00: World X coordinate */
    s16 pos_y;              /* 0x02: World Y coordinate */
    s16 pos_z;              /* 0x04: World Z coordinate */
    s16 yaw;                /* 0x06: Current heading angle */
    u8 data_08[4];          /* 0x08..0x0B: Intermediate slot bytes */
    s16 slot_0C;            /* 0x0C: Detach/hook state (-2 when queued for reset) */
    s16 yaw_0E;             /* 0x0E: Target/stored heading angle */
    s16 pitch_10;           /* 0x10: Pitch/lean angle */
    s16 slot_12;            /* 0x12: Forward/vertical motion parameter */
    u8 data_14[6];          /* 0x14..0x19: Intermediate slot bytes */
    u8 type_id;             /* 0x1A: Index into 0x70-byte gArenaWork_0017 archetype table */
    u8 slot_1B;             /* 0x1B: Reserved slot byte */
    s16 health_1C;          /* 0x1C: Current hull/health points */
    u8 data_1E[2];          /* 0x1E..0x1F: Intermediate slot bytes */
    u16 flags_20;           /* 0x20: Active, grounded, shield, and mount status flags */
    u8 data_22[0x0C];       /* 0x22..0x2D: Intermediate slot bytes */
    s16 slot_2E;            /* 0x2E: Mount reset counter (set to 250 on mount) */
    f32 vel_x;              /* 0x30: Linear X velocity */
    f32 vel_y;              /* 0x34: Linear Y velocity */
    f32 vel_z;              /* 0x38: Linear Z velocity */
    s16 timer_3C;           /* 0x3C: Remaining fuel or lifetime timer */
    u8 data_3E[0x1A];       /* 0x3E..0x57: Intermediate slot bytes */
    f32 ground_y_f;         /* 0x58: Floating-point surface/elevation accumulator */
} BhHarvCtrlVehicleSlot;

/* 0x70-byte vehicle/harvester archetype entry in gArenaWork_0017. */
typedef struct BhHarvCtrlVehicleType {
    u8 data_00[0x1A];       /* 0x00..0x19: Leading archetype fields */
    s16 comms_msg_1A;       /* 0x1A: First-mount comms message ID (gArenaWork_0827) */
    s32 mode_1C;            /* 0x1C: Control/mount mode flag */
    u8 data_20[0x14];       /* 0x20..0x33: Intermediate archetype fields */
    s16 dim_34;             /* 0x34: Bounding width/length along X */
    s16 dim_36;             /* 0x36: Bounding width/length along Z */
    s16 slot_38;            /* 0x38: Archetype auxiliary halfword */
    u16 health_3A;          /* 0x3A: Default starting hull/health (gArenaWork_0101) */
    s16 init_state_3C;      /* 0x3C: Initial mount state threshold */
    u8 data_3E[0x1B];       /* 0x3E..0x58: Intermediate archetype fields */
    u8 mode_59;             /* 0x59: Camera/mount reset mode selector */
    u8 data_5A[0x07];       /* 0x5A..0x60: Intermediate archetype fields */
    u8 fuel_init_61;        /* 0x61: Initial fuel/timer scale byte (gArenaWork_0839) */
    u8 data_62[0x06];       /* 0x62..0x67: Intermediate archetype fields */
    s16 enter_sfx_68;       /* 0x68: Sound effect ID played on vehicle enter */
    s16 exit_sfx_6A;        /* 0x6A: Sound effect ID played on vehicle exit */
    u8 data_6C[0x04];       /* 0x6C..0x6F: Trailing archetype bytes */
} BhHarvCtrlVehicleType;

/* 0x44-byte player control record anchored at gBhState_0213. */
typedef struct BhHarvCtrlPlayerControl {
    u8 data_00[0x1C];       /* 0x00..0x1B: Leading player control bytes */
    s16 timer_1C;           /* 0x1C: Countdown timer */
    u8 data_1E[0x16];       /* 0x1E..0x33: Intermediate control bytes */
    s16 vehicle_idx;        /* 0x34: Mounted vehicle slot index */
    s16 state_36;           /* 0x36: Mount state flag (-0x7FFF or 0) */
    u32 vehicle_ptr;        /* 0x38: 32-bit guest pointer to mounted BhHarvCtrlVehicleSlot */
    u8 data_3C[0x08];       /* 0x3C..0x43: Trailing control bytes */
} BhHarvCtrlPlayerControl;

/* Byte-aligned view of gBhState_0214 reading the low byte of vehicle_idx at offset 0x35. */
typedef struct BhHarvCtrlPlayerStats {
    u8 data_00[0x1C];       /* 0x00..0x1B: Leading stats bytes */
    s16 timer_1C;           /* 0x1C: Countdown timer */
    u8 data_1E[0x17];       /* 0x1E..0x34: Intermediate stats bytes */
    u8 vehicle_slot_35;     /* 0x35: Low byte of mounted vehicle index for shield lookup */
    s16 state_36;           /* 0x36: Mount state flag */
    u32 vehicle_ptr;        /* 0x38: 32-bit guest pointer to mounted BhHarvCtrlVehicleSlot */
    u8 data_3C[0x08];       /* 0x3C..0x43: Trailing stats bytes */
} BhHarvCtrlPlayerStats;

/* 0x12-byte level vehicle spawn descriptor in gArenaWork_0106. */
typedef struct BhHarvCtrlStartInfo {
    s16 tile_x;             /* 0x00: Spawn grid tile X */
    s16 tile_z;             /* 0x02: Spawn grid tile Z */
    s16 slot_04;            /* 0x04: Intermediate spawn halfword */
    s16 fuel_type_06;       /* 0x06: Archetype index for initial fuel lookup */
    s16 yaw_offset;         /* 0x08: Spawn heading offset subtracted from 0x4000 */
    s16 fuel_pct_0A;        /* 0x0A: Starting fuel percentage (0..100) */
    u8 data_0C[0x06];       /* 0x0C..0x11: Trailing spawn fields */
} BhHarvCtrlStartInfo;

/* 0x50-byte world collision/obstacle segment entry in gArenaWork_0851. */
typedef struct BhHarvCtrlObstacle {
    s8 kind_00;             /* 0x00: Obstacle category (>= 0x0E blocks exit line-of-sight) */
    u8 data_01[0x0F];       /* 0x01..0x0F: Intermediate obstacle bytes */
    s16 x0_10;              /* 0x10: Segment endpoint A X */
    s16 slot_12;            /* 0x12: Intermediate halfword */
    s16 z0_14;              /* 0x14: Segment endpoint A Z */
    u8 data_16[0x1A];       /* 0x16..0x2F: Intermediate obstacle bytes */
    s16 x1_30;              /* 0x30: Segment endpoint B X */
    s16 slot_32;            /* 0x32: Intermediate halfword */
    s16 z1_34;              /* 0x34: Segment endpoint B Z */
    u8 data_36[0x1A];       /* 0x36..0x4F: Trailing obstacle bytes */
} BhHarvCtrlObstacle;

/* 0x10-byte HUD/vehicle icon descriptor entry in gGameData_0269. */
typedef struct BhHarvCtrlHudModelEntry {
    u8 data_00[0x08];       /* 0x00..0x07: Leading entry bytes */
    Vec3s pos;              /* 0x08..0x0D: Render position/offset passed to Render_Routine_003 */
    u8 data_0E[0x02];       /* 0x0E..0x0F: Trailing alignment bytes */
} BhHarvCtrlHudModelEntry;

/* Halfword state block anchored at gGameData_0020. */
typedef struct BhHarvCtrlGameData20 {
    s16 slot_00;            /* 0x00: Leading halfword */
    s16 slot_02;            /* 0x02: Reset parameter A */
    s16 slot_04;            /* 0x04: Reset parameter B */
} BhHarvCtrlGameData20;

#endif /* AI_ALIEN_HARVESTERS_CONTROL_H */
