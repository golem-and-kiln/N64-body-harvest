#ifndef ERAS_ERA_JAVA_RENDER_H
#define ERAS_ERA_JAVA_RENDER_H

#include "common.h"

/* Actor index mask and state flags in BhJavaRenderActor.flags. */
#define BH_JAVA_RENDER_ACTOR_MASK        0xFFU
#define BH_JAVA_RENDER_FLAG_BIT_1000     0x00001000U
#define BH_JAVA_RENDER_FLAG_BIT_2000     0x00002000U
#define BH_JAVA_RENDER_FLAG_BIT_6000     0x00006000U
#define BH_JAVA_RENDER_FLAG_BIT_8000     0x00008000U
#define BH_JAVA_RENDER_FLAG_INIT_SPAWN   0x08004500U

/* Fixed-point math, angle thresholds, and render task constants. */
#define BH_JAVA_RENDER_FIXED16_SCALE     32768.0
#define BH_JAVA_RENDER_WING_AMPLITUDE    3000.0
#define BH_JAVA_RENDER_U16_MAX_F64       65535.0
#define BH_JAVA_RENDER_WING_RATE         0x7D0U
#define BH_JAVA_RENDER_ANGLE_OCTANT      0x2000
#define BH_JAVA_RENDER_SIGHT_CONE        0x0800U
#define BH_JAVA_RENDER_PART_Z_LIMIT      0x1000
#define BH_JAVA_RENDER_CHILD_Z_LIMIT     0x2000
#define BH_JAVA_RENDER_PITCH_MIN         (-0x2000)
#define BH_JAVA_RENDER_PITCH_MAX         0x0800
#define BH_JAVA_RENDER_SPIN_RATE_BASE    0x07D0
#define BH_JAVA_RENDER_SPIN_RATE_FAST    0x2710
#define BH_JAVA_RENDER_SPIN_RAMP_STEP    0x0190
#define BH_JAVA_RENDER_POD_HOLD_TIMER    0x00A0
#define BH_JAVA_RENDER_POD_FOLD_YAW      0x2328
#define BH_JAVA_RENDER_POD_FOLD_PITCH    (-0x2000)
#define BH_JAVA_RENDER_POD_FOLD_ROLL     (-0x1000)
#define BH_JAVA_RENDER_POD_RENDER_X      0x00AE
#define BH_JAVA_RENDER_POD_RENDER_Y      0x007E
#define BH_JAVA_RENDER_POD_RENDER_Z      0x0183
#define BH_JAVA_RENDER_WING_RENDER_Y     (-1)
#define BH_JAVA_RENDER_WING_RENDER_Z     0x00C6
#define BH_JAVA_RENDER_SPIN_RENDER_Y     (-0x45)
#define BH_JAVA_RENDER_SPIN_RENDER_Z     0x02B3

/* Union for converting between host pointers and 32-bit guest addresses without pointer casts. */
typedef union BhJavaRenderAddrConv {
    uintptr_t addr;
    void *ptr;
} BhJavaRenderAddrConv;

/* Active player/vehicle work view pointed to by gBhState_0019. */
typedef struct BhJavaRenderPlayer {
    s16 pos_x;                      /* 0x00: World X coordinate */
    s16 pos_y;                      /* 0x02: World Y coordinate */
    s16 pos_z;                      /* 0x04: World Z coordinate */
} BhJavaRenderPlayer;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct BhJavaRenderActor {
    s16 pos_x;                      /* 0x00: World X coordinate */
    s16 pos_y;                      /* 0x02: World Y coordinate */
    s16 pos_z;                      /* 0x04: World Z coordinate */
    s16 yaw;                        /* 0x06: Facing yaw angle */
    s16 rot_x;                      /* 0x08: Local X/pitch angle */
    s16 rot_y;                      /* 0x0A: Local Y/roll angle */
    s16 root_part_idx;              /* 0x0C: Root index into gArenaWork_0002 */
    u8 slot_0e[0x0C];               /* 0x0E..0x19: Intermediate actor fields */
    u8 type_id;                     /* 0x1A: Archetype index in gArenaWork_0010 */
    u8 slot_1b;                     /* 0x1B: Reserved actor byte */
    s16 health;                     /* 0x1C: Current hit points */
    s16 timer;                      /* 0x1E: Frame countdown timer */
    u32 flags;                      /* 0x20: Actor state bitmask */
    u8 fx_slot;                     /* 0x24: Active FX / lock state byte */
    u8 parent_idx;                  /* 0x25: Linked parent actor index */
    u8 step_index;                  /* 0x26: Sub-part / child spawn counter */
    u8 slot_27[5];                  /* 0x27..0x2B: Intermediate actor bytes */
    s16 phase_timer;                /* 0x2C: Phase / spin speed timer */
    u8 slot_2e[8];                  /* 0x2E..0x35: Intermediate actor bytes */
    u8 anim_phase;                  /* 0x36: Firing / animation countdown byte */
    u8 slot_37[3];                  /* 0x37..0x39: Intermediate actor bytes */
    s16 charge_rate;                /* 0x3A: Spin / charge parameter (gBhState_0053) */
    u8 slot_3c[0x14];               /* 0x3C..0x4F: Trailing actor bytes */
} BhJavaRenderActor;

/* 0x10-byte articulated part node in gArenaWork_0002. */
typedef struct BhJavaRenderPart {
    s16 pos_x;                      /* 0x00: Local X offset */
    s16 pos_y;                      /* 0x02: Local Y offset */
    s16 pos_z;                      /* 0x04: Local Z offset */
    u16 rot_z;                      /* 0x06: Joint Z rotation (gArenaWork_0003) */
    u16 rot_x;                      /* 0x08: Joint X rotation */
    u16 rot_y;                      /* 0x0A: Joint Y rotation */
    s8 child_idx;                   /* 0x0C: Child part index (gArenaWork_0005) */
    s8 sibling_idx;                 /* 0x0D: Sibling part index */
    s16 anim_active;                /* 0x0E: Active animation flag/timer */
} BhJavaRenderPart;

/* 0x68-byte actor archetype descriptor in gArenaWork_0010. */
typedef struct BhJavaRenderActorType {
    u32 owner_addr;                 /* 0x00: 32-bit guest model/owner pointer */
    u8 slot_04[0x1C];               /* 0x04..0x1F: Intermediate archetype fields */
    Vec3s target_offset;            /* 0x20..0x25: Primary muzzle/target offset */
    u8 slot_26[6];                  /* 0x26..0x2B: Intermediate archetype fields */
    Vec3s probe_offset;             /* 0x2C..0x31: Secondary muzzle/probe offset */
    u8 slot_32[8];                  /* 0x32..0x39: Intermediate archetype fields */
    u16 max_health;                 /* 0x3A: Maximum actor hit points */
    u8 slot_3c[6];                  /* 0x3C..0x41: Intermediate archetype fields */
    s16 turn_step;                  /* 0x42: Joint angle step rate (gArenaWork_0014) */
    u8 slot_44[0x24];               /* 0x44..0x67: Trailing archetype fields */
} BhJavaRenderActorType;

#endif /* ERAS_ERA_JAVA_RENDER_H */
