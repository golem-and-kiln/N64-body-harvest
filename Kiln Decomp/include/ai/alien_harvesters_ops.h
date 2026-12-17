#ifndef AI_ALIEN_HARVESTERS_OPS_H
#define AI_ALIEN_HARVESTERS_OPS_H

#include "common.h"

/* Shared angle, math, and physics constants for player/harvester control. */
#define BH_OPS_TRIG_SCALE               32768.0
#define BH_OPS_DEG_HALF_CIRCLE          180.0
#define BH_OPS_ANGLE_QUARTER_TURN       0x4000
#define BH_OPS_ANGLE_FULL_MASK          0xFFFF
#define BH_OPS_ANGLE_MOD_RANGE          65536
#define BH_OPS_ANGLE_WRAP_HALF          0x10000
#define BH_OPS_ANGLE_WRAP_QUARTER       0x14000
#define BH_OPS_ANGLE_WRAP_THREE_QTR     0x18000
#define BH_OPS_PHYS_ADDR_MASK           0x1FFFFFFFU
#define BH_OPS_SEG_OFFSET_MASK          0xFFFFFFU
#define BH_OPS_OFFSET_LOW16_MASK        0xFFFFU

/* Water depth and swimming thresholds. */
#define BH_OPS_WATER_MARGIN             0x24
#define BH_OPS_WATER_PROBE_DIST         16.0
#define BH_OPS_SWIM_EXIT_SPEED_SHIFT    5
#define BH_OPS_SWIM_MIN_SPEED_THRESH    10
#define BH_OPS_SWIM_BOOST_SPEED         20.0f
#define BH_OPS_SWIM_PADDLE_SPEED        5.0f
#define BH_OPS_SWIM_SPLASH_SFX_BASE     0xA0U

/* Stick deadzone, turn rate, and movement speed blending constants. */
#define BH_OPS_STICK_DEADZONE_NEG       (-4)
#define BH_OPS_STICK_DEADZONE_POS       5
#define BH_OPS_STICK_CLAMP_MAX          0x3D
#define BH_OPS_STICK_NORM_DIV           61.0f
#define BH_OPS_STICK_MAX_SPEED          70.0
#define BH_OPS_AIM_CAM_DIST             40.0f
#define BH_OPS_TURN_DELTA_DIV           40.0
#define BH_OPS_TURN_RATE_DEG            2.5
#define BH_OPS_TURN_MULT_MAX            2.0f
#define BH_OPS_MOVE_RUN_SPEED           15.0f
#define BH_OPS_MOVE_IDLE_MAX            10.0
#define BH_OPS_MOVE_WALK_MAX            30.0
#define BH_OPS_MOVE_WALK_STEP           0.01
#define BH_OPS_MOVE_RUN_RANGE           40.0
#define BH_OPS_MOVE_BLEND_STEP          0.1
#define BH_OPS_MOVE_SPRINT_MIN          0.8
#define BH_OPS_SPRINT_ANGLE_LIMIT       0x4000
#define BH_OPS_YAW_BLEND_DIVISOR        7.0

/* Controller button masks in BhOpsContPad.button. */
#define BH_OPS_BTN_C_LEFT               0x0001U
#define BH_OPS_BTN_C_RIGHT              0x0002U
#define BH_OPS_BTN_C_UP                 0x0004U
#define BH_OPS_BTN_R_TRIG               0x0010U
#define BH_OPS_BTN_L_TRIG               0x0020U
#define BH_OPS_BTN_Z_TRIG               0x2000U

/* Player control state flags in gArenaWork_0467. */
#define BH_OPS_CTRL_FLAG_GROUNDED       0x0001
#define BH_OPS_CTRL_FLAG_LANDING        0x0002
#define BH_OPS_CTRL_FLAG_SWIMMING       0x0004
#define BH_OPS_CTRL_FLAG_AIMING         0x0008
#define BH_OPS_CTRL_FLAG_DYING          0x0010
#define BH_OPS_CTRL_FLAG_OVERLAY_RENDER 0x0020
#define BH_OPS_CTRL_FLAG_NO_AIM_LOCK    0x0200
#define BH_OPS_CTRL_FLAG_LOW_HEALTH     0x0400
#define BH_OPS_CTRL_FLAG_BIT_12         0x1000
#define BH_OPS_CTRL_FLAG_CROUCH_ACTION  0x2000
#define BH_OPS_CTRL_FLAG_BIT_14         0x4000

/* Actor flags in BhOpsPlayerActor.flags_20 and BhOpsActorSlot.state_22. */
#define BH_OPS_ACTOR_FLAG_ON_GROUND     0x0002U
#define BH_OPS_ACTOR_FLAG_IN_AIR        0x0800U
#define BH_OPS_ACTOR_FLAG_FALLING       0x1000U
#define BH_OPS_ACTOR_FLAG_ALT_FIRE      0x4000U
#define BH_OPS_ACTOR_FLAG_PRIMARY_FIRE  0x8000U
#define BH_OPS_ACTOR_STATE_FALLING      0x1000

/* Global bitflags in gBhState_0025, gArenaWork_0031, and gBhState_0092. */
#define BH_OPS_CFG_FAST_TURN            0x8000U
#define BH_OPS_WORLD_FLAG_WATER_OVERRIDE 0x1000
#define BH_OPS_WORLD_FLAG_NO_SPRINT     0x800000
#define BH_OPS_UNLOCK_FLAG_BLOCKED      0x2000U
#define BH_OPS_TRIGGER_FLAG_ABORT_DOOR  4U

/* Animation descriptor bitflags in gGameData_0251. */
#define BH_OPS_ANIM_FLAG_RENDER_ALT     0x0004U
#define BH_OPS_ANIM_FLAG_NO_AIM         0x0008U
#define BH_OPS_ANIM_FLAG_IDLE_BLEND     0x0010U
#define BH_OPS_ANIM_FLAG_ALLOW_TURN     0x0040U
#define BH_OPS_ANIM_FLAG_WEAPON_FIRE    0x0080U
#define BH_OPS_ANIM_FLAG_ZERO_SPEED     0x0100U
#define BH_OPS_ANIM_FLAG_SPECIAL_STATE  0x0400U
#define BH_OPS_ANIM_FLAG_LOCK_MOVE      0x0800U
#define BH_OPS_ANIM_FLAG_WATER_TICK     0x4000U

/* Common animation IDs and sub-animation constants. */
#define BH_OPS_ANIM_WATER_IDLE          0x00
#define BH_OPS_ANIM_SWIM_MOVE           0x02
#define BH_OPS_ANIM_STOP_SWIM           0x04
#define BH_OPS_ANIM_DIVE_ENTER          0x05
#define BH_OPS_ANIM_FALL_FWD            0x08
#define BH_OPS_ANIM_FALL_BACK           0x09
#define BH_OPS_ANIM_LAND_FWD            0x0C
#define BH_OPS_ANIM_LAND_BACK           0x0D
#define BH_OPS_ANIM_SPRINT_CHARGE       0x10
#define BH_OPS_ANIM_NPC_SHOT_BASE       0x14
#define BH_OPS_ANIM_STRAFE_RIGHT        0x16
#define BH_OPS_ANIM_STRAFE_LEFT         0x17
#define BH_OPS_ANIM_STRAFE_UP           0x18
#define BH_OPS_ANIM_DODGE_DEFAULT       0x1A
#define BH_OPS_ANIM_SWIM_IDLE           0x22
#define BH_OPS_ANIM_IDLE                0x23
#define BH_OPS_ANIM_LOW_HEALTH_IDLE     0x24
#define BH_OPS_ANIM_IDLE_FIDGET         0x2A
#define BH_OPS_ANIM_CROUCH_USE          0x30
#define BH_OPS_ANIM_WEAPON_SWITCH       0x38
#define BH_OPS_ANIM_HARD_LAND           0x3B
#define BH_OPS_ANIM_NPC_SPECIAL_58      0x58
#define BH_OPS_ANIM_CLIMB_UP            0x5B
#define BH_OPS_ANIM_CLIMB_WATER         0x5C
#define BH_OPS_ANIM_NPC_SPECIAL_5F      0x5F
#define BH_OPS_ANIM_PATH_END            0xFF

/* Transition modes for gArenaWork_0458.mode in AlienHarvesters_027. */
typedef enum BhOpsTransitionMode {
    BH_OPS_TRANS_VEHICLE_EXIT  = 0,
    BH_OPS_TRANS_EXIT_POINT    = 1,
    BH_OPS_TRANS_BUILDING_DOOR = 2,
    BH_OPS_TRANS_INTERIOR      = 3,
    BH_OPS_TRANS_PATH_4        = 4,
    BH_OPS_TRANS_PATH_5        = 5
} BhOpsTransitionMode;

/* Era IDs checked in AlienHarvesters_036 via gBhState_0004. */
typedef enum BhOpsCutsceneEra {
    BH_OPS_ERA_GREECE = 1,
    BH_OPS_ERA_JAVA   = 2
} BhOpsCutsceneEra;

/* Dodge angle lookup, weapon unlock check, and cutscene DMA constants. */
#define BH_OPS_DODGE_TABLE_COUNT        9
#define BH_OPS_DODGE_INIT_DIFF          0xFA00
#define BH_OPS_DODGE_SPEED_THRESH       0x46
#define BH_OPS_WEAPON_SLOT_LIMIT        0x0A
#define BH_OPS_WEAPON_SELECT_PHASE      6
#define BH_OPS_WEAPON_UNLOCK_END_TAG    (-0x48)
#define BH_OPS_WEAPON_UNLOCK_TARGET_SUM (-0x88E)
#define BH_OPS_WEAPON_UNLOCK_TARGET_CNT 0x38
#define BH_OPS_WEAPON_UNLOCK_ABORT_CNT  0x39
#define BH_OPS_AIRBORNE_FALL_THRESH     4
#define BH_OPS_HARD_LAND_MIN_FRAMES     0x0B
#define BH_OPS_IDLE_FIDGET_TICKS        0x63
#define BH_OPS_IDLE_FIDGET_DONE         0x64
#define BH_OPS_LOW_HEALTH_RATIO         0.25
#define BH_OPS_SWIM_SINK_STEP           5
#define BH_OPS_DEATH_DYING_SUBSTATE     3
#define BH_OPS_DOOR_FAIL_GAME_STATE     6
#define BH_OPS_FLASH_TIMER_MAX          5
#define BH_OPS_FLASH_TIMER_CAP          6
#define BH_OPS_VEHICLE_INTERP_FRAMES    6.0
#define BH_OPS_EXIT_INTERP_FRAMES       24.0
#define BH_OPS_EXIT_WATER_STEP_MIN      19.0
#define BH_OPS_NPC_MIN_SPEED            2
#define BH_OPS_NPC_MAX_SPEED            0x0E
#define BH_OPS_NPC_SHOT_COOLDOWN        0x1E
#define BH_OPS_NPC_SPEED_DIV            12.0
#define BH_OPS_NPC_SPAWN_TYPE           0x12U
#define BH_OPS_NPC_SPAWN_Z_OFFSET       0x50
#define BH_OPS_CUTSCENE_TRACK_COUNT     5
#define BH_OPS_CUTSCENE_ENTRY_SIZE      0x78U
#define BH_OPS_CUTSCENE_CLEAR_STATE     0x25
#define BH_OPS_RENDER_BONE_FLAG         0x10

/* N64 RSP display list command words and scale constants. */
#define BH_OPS_G_DL_WORD0               0x06000000U
#define BH_OPS_G_MTX_MODELVIEW_LOAD     0x01020040U
#define BH_OPS_G_MTX_MODELVIEW_MUL      0x01000040U
#define BH_OPS_G_SETGEOMETRYMODE_W0     0xBB000001U
#define BH_OPS_G_SETGEOMETRYMODE_W1     0x80008000U
#define BH_OPS_G_CLEARGEOMETRYMODE_W0   0xBA000E02U
#define BH_OPS_G_CLEARGEOMETRYMODE_W1   0x00008000U
#define BH_OPS_G_MOVEMEM_MATRIX_W0      0xBC001C06U
#define BH_OPS_G_MOVEMEM_SEG_W0         0xBC001806U
#define BH_OPS_MTX_BYTE_SIZE            0x40
#define BH_OPS_SCALE_UNIT               0x100
#define BH_OPS_SCALE_NUMERATOR          0x1000
#define BH_OPS_FIXED16_SCALE            65536.0f
#define BH_OPS_ANIM_SCALE_SHIFT         256.0f
#define BH_OPS_PARTICLE_RGB_GRAY        0xC8U

/* Rumble, particle, and sound effect constants. */
#define BH_OPS_RUMBLE_STRENGTH_EXIT     0x32U
#define BH_OPS_RUMBLE_HOLD_EXIT         0x0F
#define BH_OPS_RUMBLE_DECAY_EXIT        5
#define BH_OPS_RUMBLE_STRENGTH_LAND     0x46U
#define BH_OPS_RUMBLE_HOLD_LAND         0x0A
#define BH_OPS_RUMBLE_DECAY_LAND        0x0A
#define BH_OPS_SFX_DOOR_OPEN            0x33
#define BH_OPS_SFX_EXIT_LEAP            0xF6
#define BH_OPS_SFX_WEAPON_FLASH         0x16A
#define BH_OPS_SFX_VEHICLE_HIT          0xAA

/* Union for converting between integer addresses and typed pointers without casts. */
typedef union BhHarvesterOpsPtrConv {
    uintptr_t addr;
    void *ptr;
    s16 *s16_ptr;
    u16 *u16_ptr;
    s32 *s32_ptr;
    u32 *u32_ptr;
    const void *const_ptr;
    s32 (*cutscene_fn)(void);
} BhHarvesterOpsPtrConv;

/* 3-axis floating-point vector (0x0C bytes). */
typedef struct BhOpsVec3f {
    f32 x;
    f32 y;
    f32 z;
} BhOpsVec3f;

/* 3-axis signed 16-bit vector (0x06 bytes). */
typedef struct BhOpsVec3s {
    s16 x;
    s16 y;
    s16 z;
} BhOpsVec3s;

/* 2-axis signed 16-bit X/Z position pair for particle emitters (0x04 bytes). */
typedef struct BhOpsPos2s {
    s16 x;
    s16 z;
} BhOpsPos2s;

/* N64 controller input snapshot (0x04 bytes). */
typedef struct BhOpsContPad {
    u16 button;
    s8 stick_x;
    s8 stick_y;
} BhOpsContPad;

/* Player actor structure passed to AlienHarvesters_025..029 (0x5C bytes). */
typedef struct BhOpsPlayerActor {
    s16 pos_x;           /* 0x00 */
    s16 pos_y;           /* 0x02 */
    s16 pos_z;           /* 0x04 */
    s16 prev_yaw;        /* 0x06 */
    u8 data_08[0x06];    /* 0x08 */
    s16 yaw;             /* 0x0E */
    s16 slot_10;         /* 0x10 */
    s16 speed_fixed;     /* 0x12 */
    u8 data_14[0x06];    /* 0x14 */
    u8 type_id;          /* 0x1A */
    u8 slot_1B;          /* 0x1B */
    s16 health;          /* 0x1C */
    s16 slot_1E;         /* 0x1E */
    u16 flags_20;        /* 0x20 */
    s16 state_22;        /* 0x22 */
    u8 action_24;        /* 0x24 */
    u8 data_25[0x0B];    /* 0x25 */
    f32 vel_x;           /* 0x30 */
    f32 vel_y;           /* 0x34 */
    f32 vel_z;           /* 0x38 */
    u8 data_3C[0x10];    /* 0x3C */
    f32 world_x;         /* 0x4C */
    f32 world_y;         /* 0x50 */
    f32 world_z;         /* 0x54 */
    f32 world_speed;     /* 0x58 */
} BhOpsPlayerActor;

/* Generic NPC/harvester actor slot entry in gBhState_0007 (0x50 bytes). */
typedef struct BhOpsActorSlot {
    s16 pos_x;           /* 0x00 */
    s16 pos_y;           /* 0x02 */
    s16 pos_z;           /* 0x04 */
    s16 prev_yaw;        /* 0x06 */
    u8 data_08[0x0A];    /* 0x08 */
    s16 speed_fixed;     /* 0x12 */
    u8 data_14[0x06];    /* 0x14 */
    u8 type_id;          /* 0x1A */
    u8 data_1B[0x05];    /* 0x1B */
    u16 flags_20;        /* 0x20 */
    s16 state_22;        /* 0x22 */
    u8 action_24;        /* 0x24 */
    u8 data_25[0x2B];    /* 0x25 */
} BhOpsActorSlot;

/* Skeleton/model state header referenced by BhOpsAnimWork.model_404. */
typedef struct BhOpsAnimModel {
    u8 data_000[0xE50];  /* 0x000 */
    s32 anim_active;     /* 0xE50 */
} BhOpsAnimModel;

/* Character animation workspace at gArenaWork_0463 / gArenaWork_0474 (0x42C bytes). */
typedef struct BhOpsAnimWork {
    s16 rot_x;                 /* 0x000 */
    s16 rot_y;                 /* 0x002 */
    s16 rot_z;                 /* 0x004 */
    u8 data_006[0x06];         /* 0x006 */
    f32 scale_y;               /* 0x00C */
    u8 data_010[0x3F4];        /* 0x010 */
    BhOpsAnimModel *model_404; /* 0x404 */
    void *aux_408;             /* 0x408 */
    s32 anim_id;               /* 0x40C */
    f32 anim_rate;             /* 0x410 */
    u8 data_414[0x0C];         /* 0x414 */
    s32 *path_ptr_420;         /* 0x420 */
    u8 path_step_424;          /* 0x424 */
    u8 data_425[0x03];         /* 0x425 */
    u32 flags_428;             /* 0x428 */
} BhOpsAnimWork;

/* Transition state block at gArenaWork_0458 (0x18 bytes). */
typedef struct BhOpsTransitionState {
    u16 mode;            /* 0x00 */
    s16 sub_state;       /* 0x02 */
    s16 pair_index;      /* 0x04 */
    s16 target_x[2];     /* 0x06 */
    s16 target_y[2];     /* 0x0A */
    s16 target_z[2];     /* 0x0E */
    s16 target_yaw[2];   /* 0x12 */
    s16 target_anim;     /* 0x16 */
} BhOpsTransitionState;

/* Animation metadata table entry at gGameData_0251 (0x34 bytes). */
typedef struct BhOpsAnimInfo {
    u32 flags;           /* 0x00 */
    u8 data_04[0x30];    /* 0x04 */
} BhOpsAnimInfo;

/* Weapon metadata table entry anchored at gGameData_0241 (0x20 bytes). */
typedef struct BhOpsWeaponEntry {
    s32 aim_anim;        /* 0x00 */
    s32 fire_anim;       /* 0x04 */
    s32 alt_fire_anim;   /* 0x08 */
    u8 data_0C[0x08];    /* 0x0C */
    s32 model_seg;       /* 0x14 */
    u8 data_18[0x08];    /* 0x18 */
} BhOpsWeaponEntry;

/* Vehicle slot entry in gBhState_0011 (0x5C bytes). */
typedef struct BhOpsVehicleSlot {
    s16 pos_x;           /* 0x00 */
    s16 pos_y;           /* 0x02 */
    s16 pos_z;           /* 0x04 */
    u8 data_06[0x14];    /* 0x06 */
    u8 type_id;          /* 0x1A */
    u8 slot_1B;          /* 0x1B */
    s16 health;          /* 0x1C */
    u8 data_1E[0x3E];    /* 0x1E */
} BhOpsVehicleSlot;

/* Entity archetype stats entry anchored at gArenaWork_0828 (0x70 bytes). */
typedef struct BhOpsEntityTypeStats {
    s32 weapon_param;    /* 0x00 (gArenaWork_0828) */
    u8 data_04[0x18];    /* 0x04 */
    s16 height_scale;    /* 0x1C (gArenaWork_0832) */
    u16 max_health;      /* 0x1E (gArenaWork_0101) */
    u8 data_20[0x50];    /* 0x20 */
} BhOpsEntityTypeStats;

/* Trigger slot entry in gBhState_0016 (0x18 bytes). */
typedef struct BhOpsTriggerSlot {
    u32 flags;           /* 0x00 */
    u8 data_04[0x14];    /* 0x04 */
} BhOpsTriggerSlot;

/* Model display-list table entry in gArenaWork_0010 (0x68 bytes). */
typedef struct BhOpsModelSlot {
    u32 dl_addr;         /* 0x00 */
    u8 data_04[0x64];    /* 0x04 */
} BhOpsModelSlot;

/* Weapon unlock table entry returned by Audio_Routine_001 (0x08 bytes). */
typedef struct BhOpsWeaponUnlockEntry {
    s8 tag;              /* 0x00 */
    u8 data_01[0x07];    /* 0x01 */
} BhOpsWeaponUnlockEntry;

/* Cutscene track block copied from gArenaWork_0483 (0x18 bytes). */
typedef struct BhOpsCutsceneTrack {
    s32 words[6];        /* 0x00 */
} BhOpsCutsceneTrack;

/* 64-bit RSP display list command pair (0x08 bytes). */
typedef struct BhOpsGfxCmd {
    u32 w0;              /* 0x00 */
    u32 w1;              /* 0x04 */
} BhOpsGfxCmd;

/* Function-pointer adapters matching actual N64 binary ABIs where bh_prototypes.h differs. */
typedef void (*BhOpsAnimUpdateFn)(void *anim_work, s32 anim_id, s32 sub_id, f32 speed);
typedef void (*BhOpsAnimAdvanceFn)(void *anim_work, f32 speed);
typedef void (*BhOpsWeaponFireFn)(s16 *actor, s32 slot, void *muzzle_pos, void *target_pos);
typedef void *(*BhOpsSegToVirtFn)(u32 seg_addr);
typedef void (*BhOpsSubmitDmaFn)(void *ram_dst, u32 rom_src, u32 size);
typedef s32 (*BhOpsCutsceneTickFn)(void);

#endif /* AI_ALIEN_HARVESTERS_OPS_H */
