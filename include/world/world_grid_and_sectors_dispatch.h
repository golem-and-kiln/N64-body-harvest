#ifndef WORLD_WORLD_GRID_AND_SECTORS_DISPATCH_H
#define WORLD_WORLD_GRID_AND_SECTORS_DISPATCH_H

#include "common.h"

/* Index masks, fixed-point angle constants, and grid cell boundary offsets. */
#define BH_GRID_DISP_BYTE_MASK                 0xFFU
#define BH_GRID_DISP_HALFWORD_MASK             0xFFFFU
#define BH_GRID_DISP_BLDG_CENTER_OFFSET        0x80
#define BH_GRID_DISP_CELL_BASE_MASK            0xFF00
#define BH_GRID_DISP_CELL_NEXT_STEP            0x100
#define BH_GRID_DISP_YAW_HALF_TURN             0x8000
#define BH_GRID_DISP_YAW_QUARTER_TURN          0x4000
#define BH_GRID_DISP_YAW_QUAD_LIMIT            0x4001
#define BH_GRID_DISP_YAW_STEP_NUDGE            0x800
#define BH_GRID_DISP_CELL_YAW_SHIFT            14
#define BH_GRID_DISP_TRIG_SCALE                32768.0

/* Collision thresholds, damage/impulse values, and special target slot tags. */
#define BH_GRID_DISP_SPEED_SQ_MIN              16.0f
#define BH_GRID_DISP_KNOCKBACK_IMPULSE         10.0f
#define BH_GRID_DISP_HIT_DAMAGE                0x50
#define BH_GRID_DISP_HIT_Y_OFFSET              0x32
#define BH_GRID_DISP_SPARK_MOD                 120
#define BH_GRID_DISP_SPARK_BIAS                0x3C
#define BH_GRID_DISP_PLAYER_SLOT_TAG           0x100
#define BH_GRID_DISP_SFX_HUMAN_ENTER           0xC5
#define BH_GRID_DISP_ERA_SPACE_STATION         4
#define BH_GRID_DISP_SUBMODE_2                 2
#define BH_GRID_DISP_WAVE_EVENT_2              2
#define BH_GRID_DISP_SCENE_FX_1B               0x1BU

/* Actor, subtype, and vehicle archetype identifiers. */
#define BH_GRID_DISP_ACTOR_TYPE_HUMAN          1U
#define BH_GRID_DISP_ACTOR_TYPE_2              2U
#define BH_GRID_DISP_SUBTYPE_1                 1U
#define BH_GRID_DISP_SUBTYPE_13                0x13U
#define BH_GRID_DISP_SUBTYPE_18                0x18U
#define BH_GRID_DISP_SUBTYPE_1B                0x1BU
#define BH_GRID_DISP_SUBTYPE_1D                0x1DU
#define BH_GRID_DISP_VEH_TYPE_HARVESTER        6U

/* Actor, vehicle archetype, and arena status bitmasks. */
#define BH_GRID_DISP_VEH_FLAG_COLLIDE          0x00000020U
#define BH_GRID_DISP_ACTOR_FLAG_FOLLOW_20      0x00000020U
#define BH_GRID_DISP_ACTOR_FLAG_REVERSE_40     0x00000040U
#define BH_GRID_DISP_ACTOR_FLAG_VEH_LINK_80    0x00000080U
#define BH_GRID_DISP_ACTOR_FLAG_BLDG_100       0x00000100U
#define BH_GRID_DISP_ACTOR_FLAG_NAV_MASK       0x000001A0U
#define BH_GRID_DISP_ACTOR_FLAG_PERP_800       0x00000800U
#define BH_GRID_DISP_ACTOR_FLAG_LOCKED_1000    0x00001000U
#define BH_GRID_DISP_ACTOR_FLAG_HOLD_4000      0x00004000U
#define BH_GRID_DISP_ACTOR_FLAG_SIDE_10000     0x00010000U
#define BH_GRID_DISP_ACTOR_FLAG_FORMATION      0x00020000U
#define BH_GRID_DISP_ACTOR_FLAG_GRAB_100000    0x00100000U
#define BH_GRID_DISP_ACTOR_FLAG_NO_FOLLOW      0x01000000U
#define BH_GRID_DISP_ACTOR_FLAG_TARGET_PLAYER  0x08000000U
#define BH_GRID_DISP_ACTOR_FOLLOW_CLEAR_MASK   0xFFFDFFDFU

#define BH_GRID_DISP_TYPE_FLAG_PITCH_CLAMP     0x00000040U
#define BH_GRID_DISP_PITCH_MAX                 0x80
#define BH_GRID_DISP_PITCH_MIN                 (-0x7F)

#define BH_GRID_DISP_ARENA_FLAG_CONTACT        0x00000400U
#define BH_GRID_DISP_ARENA_FLAG_GRAB_2M        0x02000000U
#define BH_GRID_DISP_ARENA_FLAG_NON_HUMAN      0x40000000U
#define BH_GRID_DISP_ARENA_CLEAR_NON_HUMAN     0xBFFFFFFFU
#define BH_GRID_DISP_ARENA_FLAG_HIT_2          2

/* Union for converting 32-bit guest virtual addresses into host pointers without casts. */
typedef union BhGridDispatchAddrConv {
    uintptr_t addr;
    void *ptr;
} BhGridDispatchAddrConv;

/* 0x50-byte dynamic actor slot entry anchored at gBhState_0007. */
typedef struct BhGridDispatchActorSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 heading_yaw;            /* 0x06: Facing heading angle */
    u8 data_08[6];              /* 0x08..0x0D: Intermediate orientation bytes */
    s16 move_yaw;               /* 0x0E: Movement heading angle */
    s16 pitch_10;               /* 0x10: Vertical pitch/climb offset */
    s16 speed_12;               /* 0x12: Signed forward speed */
    s16 target_x_14;            /* 0x14: Target world X coordinate */
    s16 target_y_16;            /* 0x16: Target world Y coordinate */
    s16 target_z_18;            /* 0x18: Target world Z coordinate */
    u8 type_id;                 /* 0x1A: Actor archetype index, or 0 if free */
    u8 zone_1B;                 /* 0x1B: Active zone identifier */
    u8 data_1C[4];              /* 0x1C..0x1F: Health and linked reset bytes */
    u32 flags_20;               /* 0x20: Actor status bitmask */
    u8 subtype_24;              /* 0x24: Actor subtype / behavior mode */
    u8 linked_idx_25;           /* 0x25: Linked partner/leader actor slot index */
    u8 contact_flag_26;         /* 0x26: Contact/interaction flag */
    u8 formation_slot_27;       /* 0x27: Formation slot index or child occupancy bitmask */
    u8 data_28[4];              /* 0x28..0x2B: Auxiliary navigation bytes */
    s16 timer_2C;               /* 0x2C: Behavior / hold counter */
    u8 data_2E[0x0A];           /* 0x2E..0x37: Intermediate actor bytes */
    s16 target_slot_38;         /* 0x38: Targeted actor, vehicle, or building slot index */
    u8 data_3A[3];              /* 0x3A..0x3C: Age and auxiliary bytes */
    s8 zone_3D;                 /* 0x3D: Inherited era zone index */
    u8 data_3E[0x12];           /* 0x3E..0x4F: Trailing wave and state bytes */
} BhGridDispatchActorSlot;

/* 0x68-byte actor archetype record anchored at gArenaWork_0010. */
typedef struct BhGridDispatchActorType {
    u8 data_00[0x3E];           /* 0x00..0x3D: Leading archetype fields */
    s16 pitch_step_3E;          /* 0x3E: Vertical pitch adjustment step */
    s16 speed_40;               /* 0x40: Cruise speed */
    s16 turn_step_42;           /* 0x42: Yaw turn step tolerance */
    u8 data_44[0x10];           /* 0x44..0x53: Intermediate archetype fields */
    u32 flags_54;               /* 0x54: Archetype capability bitmask */
    u8 data_58[0x10];           /* 0x58..0x67: Trailing archetype fields */
} BhGridDispatchActorType;

/* 0x68-byte actor archetype slice anchored at gArenaWork_0014 (+0x42 in gArenaWork_0010). */
typedef struct BhGridDispatchActorTypeTurnSlice {
    s16 turn_step_00;           /* 0x00 (+0x42): Yaw turn step tolerance */
    u8 data_02[0x66];           /* 0x02..0x67: Remaining archetype bytes */
} BhGridDispatchActorTypeTurnSlice;

/* 0x5C-byte dynamic vehicle/player slot anchored at gBhState_0011 and pointed to by gBhState_0019. */
typedef struct BhGridDispatchVehicleSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 data_06[8];              /* 0x06..0x0D: Orientation bytes */
    s16 move_yaw;               /* 0x0E: Movement heading angle */
    s16 pitch_10;               /* 0x10: Movement pitch angle */
    s16 speed_fixed;            /* 0x12: Signed forward speed */
    u8 data_14[6];              /* 0x14..0x19: Intermediate vehicle bytes */
    u8 type_id;                 /* 0x1A: Vehicle archetype index (0 = player on foot) */
    u8 data_1B[0x15];           /* 0x1B..0x2F: Intermediate vehicle fields */
    f32 vel_x_30;               /* 0x30: World X velocity component */
    f32 vel_y_34;               /* 0x34: World Y velocity component */
    f32 vel_z_38;               /* 0x38: World Z velocity component */
    u8 data_3C[0x20];           /* 0x3C..0x5B: Trailing vehicle state bytes */
} BhGridDispatchVehicleSlot;

/* 0x70-byte vehicle archetype capability slice anchored at gArenaWork_0835. */
typedef struct BhGridDispatchVehicleTypeSlice {
    u32 flags_00;               /* 0x00 (+0x30): Vehicle collision/capability flags */
    u8 data_04[0x6C];           /* 0x04..0x6F: Remaining archetype bytes */
} BhGridDispatchVehicleTypeSlice;

/* 0x18-byte building instance entry anchored at gBhState_0015. */
typedef struct BhGridDispatchBuildingSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 data_06[0x0B];           /* 0x06..0x10: Type, flags, and health bytes */
    s8 zone_11;                 /* 0x11: Containing era zone index */
    u8 data_12[6];              /* 0x12..0x17: Trailing building bytes */
} BhGridDispatchBuildingSlot;

/* Shared 0x10-byte leading pose header shared by actor and vehicle slots. */
typedef struct BhGridDispatchTargetPoseView {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 data_06[8];              /* 0x06..0x0D: Orientation bytes */
    s16 move_yaw;               /* 0x0E: Movement heading angle */
} BhGridDispatchTargetPoseView;

/* 6-byte packed world coordinate record anchored at gArenaWork_0584. */
typedef struct BhGridDispatchVec3s {
    s16 x;                      /* 0x00: World X coordinate */
    s16 y;                      /* 0x02: World Y coordinate */
    s16 z;                      /* 0x04: World Z coordinate */
} BhGridDispatchVec3s;

/* 0x10-byte articulated part target pose record stored in gArenaWork_0226. */
typedef struct BhGridDispatchPartPose {
    s16 pos_x;                  /* 0x00: Target position X */
    s16 pos_y;                  /* 0x02: Target position Y */
    s16 pos_z;                  /* 0x04: Target position Z */
    s16 angle_x;                /* 0x06: Target angle X */
    s16 angle_y;                /* 0x08: Target angle Y */
    s16 angle_z;                /* 0x0A: Target angle Z */
    s16 step_0C;                /* 0x0C: Interpolation step parameter */
    s16 step_0E;                /* 0x0E: Animation state / duration parameter */
} BhGridDispatchPartPose;

/* 0x10-byte articulated part state slice anchored at gArenaWork_0045 (gArenaWork_0002 + 0x0E). */
typedef struct BhGridDispatchPartStateSlice {
    s16 state_0E;               /* 0x00 (+0x0E): Active part animation state */
    u8 data_02[0x0E];           /* 0x02..0x0F: Stride padding to next part node */
} BhGridDispatchPartStateSlice;

#endif /* WORLD_WORLD_GRID_AND_SECTORS_DISPATCH_H */
