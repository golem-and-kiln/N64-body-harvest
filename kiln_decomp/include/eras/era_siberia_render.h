#ifndef ERAS_ERA_SIBERIA_RENDER_H
#define ERAS_ERA_SIBERIA_RENDER_H

#include "common.h"

/* Table entry strides in bytes. */
#define BH_SIBERIA_ACTOR_STRIDE             0x50U
#define BH_SIBERIA_PART_STRIDE              0x10U
#define BH_SIBERIA_TYPE_STRIDE              0x68U

/* Actor state bitmasks in BhSiberiaActor.flags. */
#define BH_SIBERIA_FLAG_DIVE_4000           0x00004000U
#define BH_SIBERIA_FLAG_DEAD                0x00100000U
#define BH_SIBERIA_FLAG_SPAWN_40000000      0x40000000U

/* Invalid entity index and actor type constants. */
#define BH_SIBERIA_ACTOR_INDEX_MASK         0xFFU
#define BH_SIBERIA_ACTOR_NONE               0xFFU
#define BH_SIBERIA_ACTOR_TYPE_PERSON        0x1BU
#define BH_SIBERIA_SPAWN_KIND_DEBRIS        0x26U
#define BH_SIBERIA_GRID_MODE_DEATH          2U

/* Turret aim, beam attack, and particle burst parameters (Siberia_Task_084). */
#define BH_SIBERIA_AIM_PITCH_MAX            0x1770
#define BH_SIBERIA_AIM_PITCH_MIN            (-0x0FA0)
#define BH_SIBERIA_TURRET_RANGE             0x0FA0
#define BH_SIBERIA_BEAM_Y_OFFSET            0x14
#define BH_SIBERIA_BEAM_Z_OFFSET            (-0x64)
#define BH_SIBERIA_BEAM_ROT_STEP            0x03E8
#define BH_SIBERIA_BEAM_STYLE_GROUND        1
#define BH_SIBERIA_BEAM_STYLE_SCATTER       3
#define BH_SIBERIA_BEAM_SCATTER_MOD         2000
#define BH_SIBERIA_BEAM_SCATTER_BIAS        0x03E8
#define BH_SIBERIA_BEAM_SCATTER_Y           0x0BB8
#define BH_SIBERIA_BEAM_SCATTER_CHANCE_MOD  10
#define BH_SIBERIA_BEAM_SFX_ID              0x0261
#define BH_SIBERIA_SHOT_SFX_ID              0x025C
#define BH_SIBERIA_SHOT_WAVE_SPEED          3.0f
#define BH_SIBERIA_ANGLE_MASK               0xFFFFU
#define BH_SIBERIA_ANGLE_90_DEG             0x4000U
#define BH_SIBERIA_FIXED16_SCALE            32768.0
#define BH_SIBERIA_PARTICLE_VEL_SCALE       127.0f
#define BH_SIBERIA_PARTICLE_VEL_Y           0x28
#define BH_SIBERIA_PARTICLE_RADIUS          0x64U
#define BH_SIBERIA_PARTICLE_COUNT           0x4BU
#define BH_SIBERIA_PARTICLE_LIFE            0x0AU
#define BH_SIBERIA_PARTICLE_KIND            6U
#define BH_SIBERIA_PARTICLE_COLOR_WHITE     0xFFU
#define BH_SIBERIA_RECOIL_ROT_STEP          0xC8
#define BH_SIBERIA_RECOIL_ROT_Y             (-0x0FA0)
#define BH_SIBERIA_BURST_COOLDOWN           0x0A
#define BH_SIBERIA_BURST_SHOTS              4U
#define BH_SIBERIA_BEAM_DURATION            0x28
#define BH_SIBERIA_CYCLE_DELAY              0x1E

/* Dual-pod scene anchor offsets for Siberia_Task_085..088. */
#define BH_SIBERIA_LEFT_POD_OFF_X           (-0x0121)
#define BH_SIBERIA_LEFT_POD_OFF_Y           (-0x1A)
#define BH_SIBERIA_LEFT_POD_OFF_Z           0x0144
#define BH_SIBERIA_RIGHT_POD_OFF_X          0x011A
#define BH_SIBERIA_RIGHT_POD_OFF_Y          (-0x1D)
#define BH_SIBERIA_RIGHT_POD_OFF_Z          0x014E

/* Destruction, explosion, and collapse sequence constants (Siberia_Task_089..094). */
#define BH_SIBERIA_COLLAPSE_TIMER           0xAA
#define BH_SIBERIA_COLLAPSE_HEIGHT_BIAS     0x32
#define BH_SIBERIA_SFX_EXPLODE_11           0x11
#define BH_SIBERIA_DEBRIS_TIMER_START       0x64
#define BH_SIBERIA_DEBRIS_TIMER_LIMIT       0x10
#define BH_SIBERIA_DEBRIS_TIMER_END         0x10
#define BH_SIBERIA_PARENT_TIMER_RESET       0x28
#define BH_SIBERIA_BLAST_KIND_2             2U
#define BH_SIBERIA_BLAST_SCALE_MULT         1.5
#define BH_SIBERIA_CAM_SHAKE_DURATION       5

/* Typed adapter for CameraAnd_035, whose binary ABI returns s16 pitch in $v0. */
typedef s16 (*BhSiberiaCalcAimPitchFn)(s16 pos_x, s16 pos_y, s16 pos_z);

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct EraSiberiaRenderBhSiberiaActor {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u16 yaw;                    /* 0x06: Facing yaw angle */
    s16 rot_x;                  /* 0x08: Pitch/roll rotation angle */
    s16 rot_y;                  /* 0x0A: Secondary rotation / recoil tilt */
    s16 root_part_idx;          /* 0x0C: Root index into gArenaWork_0002 part table */
    s16 base_yaw;               /* 0x0E: Heading / spawned debris yaw */
    s16 slot_10;                /* 0x10: Unidentified halfword field */
    s16 speed;                  /* 0x12: Forward speed */
    u8 slot_14[6];              /* 0x14..0x19: Unidentified actor fields */
    u8 type_id;                 /* 0x1A: Index into gArenaWork_0010 archetype table */
    u8 slot_1b;                 /* 0x1B: Subtype byte */
    s16 health;                 /* 0x1C: Actor hit points */
    s16 timer_1e;               /* 0x1E: Attack / burst cooldown timer */
    u32 flags;                  /* 0x20: Actor state bitmask */
    u8 slot_24;                 /* 0x24: State byte */
    u8 parent_idx;              /* 0x25: Linked parent actor index in gBhState_0007 */
    u8 burst_count;             /* 0x26: Remaining shots in burst sequence */
    u8 slot_27[5];              /* 0x27..0x2B: Unidentified actor fields */
    s16 phase_timer;            /* 0x2C: Sequence / collapse countdown timer */
    u8 slot_2e[14];             /* 0x2E..0x3B: Unidentified actor fields */
    s8 beam_timer;              /* 0x3C: Active beam / sub-part countdown timer */
    u8 slot_3d[19];             /* 0x3D..0x4F: Trailing actor fields */
} EraSiberiaRenderBhSiberiaActor;

/* 0x10-byte articulated part entry in gArenaWork_0002. */
typedef struct EraSiberiaRenderBhSiberiaPartNode {
    s16 pos_x;                  /* 0x00: Local X offset */
    s16 pos_y;                  /* 0x02: Local Y offset */
    s16 pos_z;                  /* 0x04: Local Z offset */
    s16 rot_z;                  /* 0x06: Local Z rotation angle */
    s16 rot_x;                  /* 0x08: Local X rotation angle */
    s16 rot_y;                  /* 0x0A: Local Y rotation angle */
    s8 child_idx;               /* 0x0C: Child part index */
    s8 sibling_idx;             /* 0x0D: Sibling part index */
    u16 slot_0e;                /* 0x0E: Trailing part state halfword */
} EraSiberiaRenderBhSiberiaPartNode;

/* 0x68-byte actor archetype entry in gArenaWork_0010. */
typedef struct BhSiberiaActorTypeInfo {
    u8 slot_00[0x0C];           /* 0x00..0x0B: Leading archetype fields */
    s16 explosion_scale;        /* 0x0C: Explosion radius scale (gArenaWork_0011) */
    u8 slot_0e[0x12];           /* 0x0E..0x1F: Intermediate archetype fields */
    Vec3s muzzle_offset;        /* 0x20..0x25: Local weapon/muzzle offset */
    u8 slot_26[0x1C];           /* 0x26..0x41: Intermediate archetype fields */
    s16 turn_rate_42;           /* 0x42: Turret tracking turn rate (gArenaWork_0014) */
    u8 slot_44[0x24];           /* 0x44..0x67: Trailing archetype fields */
} BhSiberiaActorTypeInfo;

#endif /* ERAS_ERA_SIBERIA_RENDER_H */
