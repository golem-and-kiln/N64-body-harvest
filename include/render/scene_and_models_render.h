#ifndef RENDER_SCENE_AND_MODELS_RENDER_H
#define RENDER_SCENE_AND_MODELS_RENDER_H

#include "common.h"

/* Actor slot masks, index sentinels, and fixed-point trig constants. */
#define BH_SCENE_RND_ACTOR_MASK         0xFFU
#define BH_SCENE_RND_ACTOR_INVALID      0xFFU
#define BH_SCENE_RND_TRIG_SCALE         32768.0
#define BH_SCENE_RND_QUARTER_TURN       0x4000
#define BH_SCENE_RND_HALF_TURN          0x8000
#define BH_SCENE_RND_FULL_TURN          0x10000
#define BH_SCENE_RND_U16_MASK           0xFFFFU

/* Actor status bitflags used by boss damage checks and teleportation. */
#define BH_SCENE_RND_FLAG_WARP_LOCKED   0x00010000U
#define BH_SCENE_RND_FLAG_WALKER_SYNC   0x00080000U
#define BH_SCENE_RND_FLAG_WARP_PENDING  0x00400000U
#define BH_SCENE_RND_FLAG_TELEPORTED    0x20000000U
#define BH_SCENE_RND_WALKER_ID_MASK     0x07U

/* Damage-threshold polling and obstacle teleport parameters (SceneAnd_086..089). */
#define BH_SCENE_RND_DAMAGE_POLL_PERIOD 100U
#define BH_SCENE_RND_CELL_CENTER_OFFSET 0x80
#define BH_SCENE_RND_TELEPORT_Y_OFFSET  (-0x8000)
#define BH_SCENE_RND_EVENT_KIND_WARP    2U
#define BH_SCENE_RND_WARP_DELAY_PRE     8
#define BH_SCENE_RND_WARP_DELAY_POST    9U
#define BH_SCENE_RND_WARP_SPREAD_MOD    1000
#define BH_SCENE_RND_WARP_SPREAD_BIAS   1000
#define BH_SCENE_RND_PROBE_STEP_DIST    256.0
#define BH_SCENE_RND_CLIFF_HEIGHT_DELTA 5
#define BH_SCENE_RND_RING_COLOR_R       0xA0U
#define BH_SCENE_RND_RING_COLOR_G       0xFFU
#define BH_SCENE_RND_RING_COLOR_B       0x00U
#define BH_SCENE_RND_RING_KIND_DEPART   3U
#define BH_SCENE_RND_RING_KIND_ARRIVE   2U

/* Boss collapse / death sequence thresholds and FX parameters (SceneAnd_090). */
#define BH_SCENE_RND_CAMERA_FOCUS_KIND  2U
#define BH_SCENE_RND_CAMERA_FOCUS_DIST  0x12C
#define BH_SCENE_RND_DEATH_PHASE_END    0x51
#define BH_SCENE_RND_DEATH_PHASE_HIGH   0x83
#define BH_SCENE_RND_DEATH_PHASE_MID    0x5B
#define BH_SCENE_RND_DEATH_PHASE_RING   0x50
#define BH_SCENE_RND_DEATH_SWEEP_MIN    0x29
#define BH_SCENE_RND_DEATH_SWEEP_MAX    0x46
#define BH_SCENE_RND_DEATH_BURST_MAX    0x28
#define BH_SCENE_RND_DEATH_BURST_MOD    10
#define BH_SCENE_RND_ROLL_WOBBLE_FREQ   0x4E20U
#define BH_SCENE_RND_ROLL_AMP_HIGH      200.0
#define BH_SCENE_RND_ROLL_AMP_MID       400.0
#define BH_SCENE_RND_ROLL_AMP_LOW       800.0
#define BH_SCENE_RND_ROLL_MAX           0xBB8
#define BH_SCENE_RND_ROLL_STEP          0x32
#define BH_SCENE_RND_ARC_AMP_SLOPE      (-4)
#define BH_SCENE_RND_ARC_AMP_BIAS       0x2A8
#define BH_SCENE_RND_ARC_AMP_FIXED      0x140
#define BH_SCENE_RND_ARC_Y_OFFSET       0x64
#define BH_SCENE_RND_ARC_LEN_MOD        500
#define BH_SCENE_RND_ARC_LEN_BASE       0x1F4
#define BH_SCENE_RND_ARC_DUAL_SPIN      0x3200U
#define BH_SCENE_RND_ARC_QUAD_SPIN      0x1900U
#define BH_SCENE_RND_BBOX_MARGIN        0xC8
#define BH_SCENE_RND_PARTICLE_KIND      7U
#define BH_SCENE_RND_PARTICLE_DUR_MOD   300
#define BH_SCENE_RND_PARTICLE_DUR_BASE  0xC8U
#define BH_SCENE_RND_DEBRIS_DUR_MOD     50
#define BH_SCENE_RND_DEBRIS_DUR_BASE    0x1EU
#define BH_SCENE_RND_SFX_LIGHTNING      0xE8
#define BH_SCENE_RND_SFX_PITCH_MOD      100
#define BH_SCENE_RND_SFX_PITCH_DIV      500.0f
#define BH_SCENE_RND_SFX_PITCH_BASE     0.9
#define BH_SCENE_RND_SFX_PITCH_SWEEP    1.2f
#define BH_SCENE_RND_SHAKE_LIGHT        0x78
#define BH_SCENE_RND_SHAKE_HEAVY        0xFF
#define BH_SCENE_RND_RING_SCALE_MULT    1.5
#define BH_SCENE_RND_RING_YAW           0x50U
#define BH_SCENE_RND_RING_ALPHA         0xF0U
#define BH_SCENE_RND_RING_LIFE          0x78U
#define BH_SCENE_RND_SWEEP_ANGLE_STEP   0x1388
#define BH_SCENE_RND_SWEEP_PAIR_OFFSET  0x9C4U
#define BH_SCENE_RND_SWEEP_RADIUS_STEP  30.0
#define BH_SCENE_RND_SWEEP_DEBRIS_DUR   0x4CU
#define BH_SCENE_RND_BURST_POS_MOD      400
#define BH_SCENE_RND_BURST_POS_BIAS     0xC8
#define BH_SCENE_RND_BURST_ARC_MOD      2000
#define BH_SCENE_RND_BURST_ARC_BIAS     0x3E8
#define BH_SCENE_RND_BURST_ARC_TOP_Y    0xBB8
#define BH_SCENE_RND_EXPLOSION_KIND     8U
#define BH_SCENE_RND_EXPLOSION_FINAL    1

/* Lightning bolt counts emitted per frame during boss collapse (SceneAnd_090). */
typedef enum BhSceneRenderBoltCount {
    BH_SCENE_RND_BOLT_SINGLE = 1,
    BH_SCENE_RND_BOLT_DUAL   = 2,
    BH_SCENE_RND_BOLT_QUAD   = 4
} BhSceneRenderBoltCount;

/* Union for converting between 32-bit guest virtual addresses and host pointers without casts. */
typedef union BhSceneRenderAddrConv {
    uintptr_t addr;
    void *ptr;
} BhSceneRenderAddrConv;

/* Callback signatures for deferred terrain events in SceneAnd_087..089. */
typedef void (*BhSceneRenderEventCallback)(void *event_ptr);
typedef void (*BhSceneRenderByteEventCallback)(u8 *event_bytes);

typedef union BhSceneRenderCallbackBridge {
    BhSceneRenderEventCallback void_cb;
    BhSceneRenderByteEventCallback u8_cb;
} BhSceneRenderCallbackBridge;

/* Active player/vehicle world position header referenced by gBhState_0019. */
typedef struct BhSceneRenderEntityPos {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
} BhSceneRenderEntityPos;

/* 0x50-byte actor runtime slot entry in gBhState_0007. */
typedef struct BhSceneRenderActorSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 heading_yaw;            /* 0x06: Facing heading angle */
    u8 data_08[2];              /* 0x08..0x09: Intermediate orientation bytes */
    s16 roll_0A;                /* 0x0A: Roll / death wobble angle */
    u8 data_0C[2];              /* 0x0C..0x0D: Intermediate orientation bytes */
    s16 move_yaw;               /* 0x0E: Movement yaw toward target */
    u8 data_10[2];              /* 0x10..0x11: Intermediate motion bytes */
    s16 speed_fixed;            /* 0x12: Signed forward speed */
    u8 data_14[6];              /* 0x14..0x19: Intermediate actor fields */
    u8 type_id;                 /* 0x1A: Actor archetype table index */
    u8 slot_1B;                 /* 0x1B: Alignment byte */
    s16 health_1C;              /* 0x1C: Current hit points */
    u8 data_1E[2];              /* 0x1E..0x1F: Auxiliary state bytes */
    u32 flags_20;               /* 0x20: Actor status flags */
    u8 state_24;                /* 0x24: Sequence substate byte */
    u8 parent_idx;              /* 0x25: Linked parent actor index */
    u8 data_26[6];              /* 0x26..0x2B: Intermediate actor fields */
    s16 phase_timer_2C;         /* 0x2C: Boss collapse / phase countdown timer */
    u8 data_2E[0x22];           /* 0x2E..0x4F: Trailing actor fields */
} BhSceneRenderActorSlot;

/* 0x50-byte parent controller view in gBhState_0007 storing linked indices and warp anchor. */
typedef struct BhSceneRenderParentSlot {
    u8 linked_actors[0x20];     /* 0x00..0x1F: Linked sub-actor slot indices (0xFF = empty) */
    u32 flags_20;               /* 0x20: Parent status bitmask */
    s16 anchor_x_24;            /* 0x24: Teleport region center X */
    s16 anchor_z_26;            /* 0x26: Teleport region center Z */
    u8 data_28[0x28];           /* 0x28..0x4F: Trailing parent slot fields */
} BhSceneRenderParentSlot;

/* 0x68-strided max-health slice anchored at gArenaWork_0012. */
typedef struct BhSceneRenderMaxHealthEntry {
    u16 max_health;             /* 0x00: Archetype maximum hit points */
    u8 data_02[0x66];           /* 0x02..0x67: Remaining archetype stride bytes */
} BhSceneRenderMaxHealthEntry;

/* 0x68-strided turn-rate slice anchored at gArenaWork_0014. */
typedef struct BhSceneRenderTurnRateEntry {
    s16 turn_rate;              /* 0x00: Archetype yaw turn step */
    u8 data_02[0x66];           /* 0x02..0x67: Remaining archetype stride bytes */
} BhSceneRenderTurnRateEntry;

/* Global arena/boss archetype workspace anchored at gArenaWork_0010. */
typedef struct BhSceneRenderArenaWork {
    u8 data_000[0xB04];         /* 0x000..0xB03: Leading actor archetype entries */
    u16 boss_blast_radius_B04;  /* 0xB04: Boss collapse shockwave / explosion radius */
    u8 data_B06[0x26];          /* 0xB06..0xB2B: Intermediate arena workspace fields */
    s16 boss_bbox_x_B2C;        /* 0xB2C: Boss death FX bounding span X */
    s16 boss_bbox_z_B2E;        /* 0xB2E: Boss death FX bounding span Z */
    s16 boss_bbox_y_B30;        /* 0xB30: Boss death FX bounding span Y */
} BhSceneRenderArenaWork;

/* 16-byte deferred terrain event record passed to TerrainCollision_044. */
typedef struct BhSceneRenderTerrainEvent {
    u8 kind;                    /* 0x00: Deferred event kind */
    s8 grid_x;                  /* 0x01: Target terrain cell X */
    s8 grid_z;                  /* 0x02: Target terrain cell Z */
    u8 slot_03;                 /* 0x03: Alignment byte */
    u32 trigger_tick;           /* 0x04: Scheduled frame tick */
    u8 actor_index;             /* 0x08: Target actor slot index */
    u8 slot_09[3];              /* 0x09..0x0B: Alignment bytes */
    BhSceneRenderEventCallback callback; /* 0x0C: Deferred event handler */
} BhSceneRenderTerrainEvent;

/* 4-byte per-era ring radius entry in gGameData_0155. */
typedef struct BhSceneRenderRingEntry {
    s16 radius;                 /* 0x00: Ring effect radius */
    s16 slot_02;                /* 0x02: Trailing alignment halfword */
} BhSceneRenderRingEntry;

#endif /* RENDER_SCENE_AND_MODELS_RENDER_H */
