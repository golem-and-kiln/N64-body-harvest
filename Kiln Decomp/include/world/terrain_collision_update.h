#ifndef WORLD_TERRAIN_COLLISION_UPDATE_H
#define WORLD_TERRAIN_COLLISION_UPDATE_H

#include "common.h"

/* Wave spawning, preview marker, and trigger helper constants. */
#define BH_WAVE_MAX_MEMBERS             12
#define BH_WAVE_INVALID_ACTOR           0xFFU
#define BH_WAVE_RETURN_FAIL             0
#define BH_WAVE_TYPE_TRIGGER_1F         0x1FU
#define BH_WAVE_ACTOR_TYPE_19           0x19U
#define BH_WAVE_ACTOR_STATE_4           4U
#define BH_WAVE_YAW_SHIFT               8

/* Wave preview placement and color constants (TerrainCollision_050). */
#define BH_WAVE_ERA_SKIP_3              3
#define BH_WAVE_SKIP_TYPE_8             8U
#define BH_WAVE_SKIP_TYPE_9             9U
#define BH_WAVE_TERRAIN_HEIGHT_DIV      256
#define BH_WAVE_ARCH_FLAG_WATER_CLAMP   0x81U
#define BH_WAVE_PREVIEW_RADIUS_SCALE    1.5
#define BH_WAVE_PREVIEW_ALPHA           0xA0U
#define BH_WAVE_PREVIEW_RED             0xFFU
#define BH_WAVE_PREVIEW_GREEN           0U
#define BH_WAVE_PREVIEW_BLUE            0U

/* Trigger regeneration timing and camera reset constants. */
#define BH_WAVE_REGEN_TICKS_PER_UNIT    0xC8
#define BH_WAVE_TICKS_PER_SECOND        20
#define BH_WAVE_CAMERA_RESET_ARG        (-1)

/* Trigger dispatch kinds written by wave/event trigger setup routines. */
typedef enum BhWaveTriggerKind {
    BH_WAVE_TRIGGER_PROXIMITY   = 1,
    BH_WAVE_TRIGGER_TIMER       = 2,
    BH_WAVE_TRIGGER_ACTOR_DEAD  = 3
} BhWaveTriggerKind;

/* Union converting between guest addresses, pointers, and ABI-matched function pointers. */
typedef union BhWaveAddrConv {
    uintptr_t addr;
    void *ptr;
    void (*arg_fn)(s32);
    void (*trigger_fn)(void *);
    void (*grid_update_fn)(u8);
    void (*raw_grid_fn)(s32, s16 *);
} BhWaveAddrConv;

/* 0x08-byte member descriptor inside each BhWaveTemplate entry in gBhConst_0211. */
typedef struct BhWaveSpawnMember {
    s16 offset_x;       /* 0x00: World X offset from wave anchor */
    s16 offset_z;       /* 0x02: World Z offset from wave anchor */
    s16 yaw_offset;     /* 0x04: Yaw offset added to (wave->yaw_base_0F << 8) */
    u8 actor_type;      /* 0x06: Actor archetype ID (0 terminates member list) */
    u8 reserved_07;     /* 0x07: Trailing alignment byte */
} BhWaveSpawnMember;

/* 0x60-byte wave spawn template entry in gBhConst_0211. */
typedef struct BhWaveTemplate {
    BhWaveSpawnMember members[BH_WAVE_MAX_MEMBERS]; /* 0x00..0x5F: Up to 12 wave members */
} BhWaveTemplate;

/* 0x14-byte level wave record in gArenaWork_0096 (gArenaWork_0807 aliases offset 0x0E). */
typedef struct BhWaveStateSlot {
    u8 data_00[0x0E];   /* 0x00..0x0D: Wave anchor position and filter fields */
    u8 regen_delay_0E;  /* 0x0E: Positional regeneration delay units (gArenaWork_0807) */
    s8 yaw_base_0F;     /* 0x0F: Signed base yaw high-byte added to member yaw_offset */
    u8 active_count_10; /* 0x10: Active wave member counter */
    u8 state_11;        /* 0x11: Wave active state byte cleared on spawn */
    u8 area_id_12;      /* 0x12: Containing area identifier */
    s8 group_tag_13;    /* 0x13: Auxiliary wave group tag copied to spawned actors */
} BhWaveStateSlot;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct BhWaveActorSlot {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    s16 rot_06;         /* 0x06: Primary yaw rotation */
    u8 data_08[6];      /* 0x08..0x0D: Intermediate orientation and link bytes */
    s16 rot_0E;         /* 0x0E: Secondary movement yaw rotation */
    u8 data_10[10];     /* 0x10..0x19: Intermediate actor runtime fields */
    u8 type_id;         /* 0x1A: Actor archetype identifier */
    u8 area_id_1B;      /* 0x1B: Area ID resolved from TerrainCollision_106 */
    u8 data_1C[9];      /* 0x1C..0x24: Health, flags, and phase bytes */
    u8 partner_idx;     /* 0x25: Linked parent or group-link actor slot index */
    u8 ai_state_26;     /* 0x26: Sub-state byte initialized to 4 for type 0x19 */
    u8 data_27[7];      /* 0x27..0x2D: Intermediate actor runtime fields */
    s16 home_x_2E;      /* 0x2E: Initial spawn world X coordinate */
    u8 data_30[2];      /* 0x30..0x31: Intermediate actor bytes */
    s16 home_z_32;      /* 0x32: Initial spawn world Z coordinate */
    u8 data_34[9];      /* 0x34..0x3C: Intermediate actor runtime fields */
    s8 group_tag_3D;    /* 0x3D: Wave group tag copied from BhWaveStateSlot.group_tag_13 */
    u8 wave_idx_3E;     /* 0x3E: Owning wave slot index */
    u8 data_3F[0x11];   /* 0x3F..0x4F: Trailing actor runtime bytes */
} BhWaveActorSlot;

/* 0x50-byte linked-slot view in gBhState_0007 storing child actor indices for a spawned wave. */
typedef struct BhWaveChildLinkSlot {
    u8 child_indices[0x50]; /* 0x00..0x4F: Child actor indices assigned during wave spawn */
} BhWaveChildLinkSlot;

/* 0x68-byte actor/enemy archetype entry in gArenaWork_0010. */
typedef struct BhWaveArchetypeEntry {
    u8 data_00[0x0C];       /* 0x00..0x0B: Leading archetype fields */
    s16 preview_radius_0C;  /* 0x0C: Radius scaled by 1.5 for wave preview marker */
    u8 data_0E[0x46];       /* 0x0E..0x53: Intermediate archetype fields */
    u32 flags_54;           /* 0x54: Archetype flags (bit 0 or 7 enables water-level clamp) */
    s16 y_offset_58;        /* 0x58: Vertical offset added to terrain height for marker */
    u8 data_5A[0x0E];       /* 0x5A..0x67: Trailing archetype fields */
} BhWaveArchetypeEntry;

/* 0x10-byte level trigger descriptor submitted to TerrainCollision_044. */
typedef struct BhWaveTriggerEntry {
    u8 kind;            /* 0x00: BhWaveTriggerKind selector */
    s8 tile_x;          /* 0x01: Coarse grid X coordinate */
    s8 tile_z;          /* 0x02: Coarse grid Z coordinate */
    u8 radius;          /* 0x03: Proximity half-extent in coarse tiles */
    u32 timer_tick;     /* 0x04: Activation tick compared against gArenaWork_0023 */
    u8 target_id;       /* 0x08: Target actor index or comms message ID */
    u8 wave_idx;        /* 0x09: Wave slot index into gArenaWork_0096 */
    u8 data_0A[2];      /* 0x0A..0x0B: Reserved trigger metadata bytes */
    u32 callback_addr;  /* 0x0C: 32-bit guest callback address */
} BhWaveTriggerEntry;

#endif /* WORLD_TERRAIN_COLLISION_UPDATE_H */
