#ifndef RENDER_HUD_AND_LIGHTING_UPDATE_H
#define RENDER_HUD_AND_LIGHTING_UPDATE_H

#include "common.h"

/* Effect pool capacities, slot types, and list sentinels. */
#define BH_HUD_UPD_DYN_SLOT_CAP         0x1EU
#define BH_HUD_UPD_FX_TYPE_JET_STREAM   5U
#define BH_HUD_UPD_FX_TYPE_WATER_JET    9U
#define BH_HUD_UPD_FX_SLOT_FREE         0xFAU
#define BH_HUD_UPD_FX_SLOT_NONE         0xFBU
#define BH_HUD_UPD_FX_FLAG_ACTIVE       0x01U
#define BH_HUD_UPD_POOL_DYNAMIC         0
#define BH_HUD_UPD_POOL_PERMANENT       1
#define BH_HUD_UPD_PERM_BEACON_SLOT     9U
#define BH_HUD_UPD_UNIT_INVALID         (-3)
#define BH_HUD_UPD_UNIT_LIST_TAIL       (-5)
#define BH_HUD_UPD_UNIT_LIST_EMPTY      (-6)
#define BH_HUD_UPD_BYTE_MASK            0xFF
#define BH_HUD_UPD_K0_PHYS_MASK         0x1FFFFFFFU

/* Jet stream particle lifecycle and physics constants (HudAnd_049 - HudAnd_053). */
#define BH_HUD_UPD_JET_MIN_UNITS_STOP   2U
#define BH_HUD_UPD_JET_MIN_UNITS_LOOP   3
#define BH_HUD_UPD_JET_ALPHA_KILL       0x0D
#define BH_HUD_UPD_JET_FADE_MOD_AIR     4
#define BH_HUD_UPD_JET_FADE_BASE_AIR    4
#define BH_HUD_UPD_JET_GROW_MOD_AIR     3
#define BH_HUD_UPD_JET_GROW_BASE_AIR    3
#define BH_HUD_UPD_JET_FADE_MOD_GND     6
#define BH_HUD_UPD_JET_FADE_BASE_GND    6
#define BH_HUD_UPD_JET_GROW_MOD_GND     6
#define BH_HUD_UPD_JET_GROW_BASE_GND    6
#define BH_HUD_UPD_JET_COLOR_DECAY      4
#define BH_HUD_UPD_JET_BOUNCE_MOD       20
#define BH_HUD_UPD_JET_BOUNCE_BIAS      10
#define BH_HUD_UPD_JET_TILE_DIM         0x20U
#define BH_HUD_UPD_VTX_PER_QUAD         4

/* Beacon / plasma orb effect constants (HudAnd_054 - HudAnd_058). */
#define BH_HUD_UPD_BEACON_LIGHT_TYPE    8U
#define BH_HUD_UPD_BEACON_LIGHT_RADIUS  0x19U
#define BH_HUD_UPD_BEACON_LIGHT_Y_UP    0x12
#define BH_HUD_UPD_BEACON_LIGHT_Y_DOWN  0x1E
#define BH_HUD_UPD_BEACON_MODE_TIMED    0U
#define BH_HUD_UPD_BEACON_MODE_LARGE    1U
#define BH_HUD_UPD_BEACON_BLAST_KIND    0x2711
#define BH_HUD_UPD_BEACON_BLAST_FORCE   0x300
#define BH_HUD_UPD_BEACON_SHOCK_RADIUS  0xB4
#define BH_HUD_UPD_BEACON_SHOCK_FLAGS   6U
#define BH_HUD_UPD_BEACON_HUM_SFX       0xFE
#define BH_HUD_UPD_BEACON_SCALE_SMALL   0x46
#define BH_HUD_UPD_BEACON_SCALE_LARGE   0x96
#define BH_HUD_UPD_BEACON_ROT_Z_FLIP    (-0x8000)
#define BH_HUD_UPD_BEACON_MTX_STRIDE    0x40
#define BH_HUD_UPD_BEACON_VTX_STEP      0x1E

/* Water jet error sentinel returned when slot validation fails (HudAnd_060). */
#define BH_HUD_UPD_WATER_JET_ERR        (-0x0D)

/* F3DEX / RDP display list opcodes and state words. */
#define BH_HUD_UPD_DL_MTX               0x01040040U
#define BH_HUD_UPD_DL_DL                0x06000000U
#define BH_HUD_UPD_DL_SET_GEOMMODE      0xB7000000U
#define BH_HUD_UPD_DL_GEOM_BEACON       0x00020001U
#define BH_HUD_UPD_DL_SETOTHERMODE_L    0xB900031DU
#define BH_HUD_UPD_DL_OTHER_L_BEACON    0x00552078U
#define BH_HUD_UPD_DL_SETOTHERMODE_H_0E 0xBA000E02U
#define BH_HUD_UPD_DL_SETOTHERMODE_H_14 0xBA001402U
#define BH_HUD_UPD_DL_POPMTX            0xBD000000U
#define BH_HUD_UPD_DL_LOADSYNC          0xE6000000U
#define BH_HUD_UPD_DL_PIPESYNC          0xE7000000U
#define BH_HUD_UPD_DL_SETTILESIZE       0xF2000000U
#define BH_HUD_UPD_DL_SETTILESIZE_32X32 0x0007C07CU
#define BH_HUD_UPD_DL_LOADBLOCK         0xF3000000U
#define BH_HUD_UPD_DL_LOADBLOCK_32X32   0x070FF400U
#define BH_HUD_UPD_DL_SETTILE_LOAD      0xF5900000U
#define BH_HUD_UPD_DL_SETTILE_LOAD_W1   0x07080200U
#define BH_HUD_UPD_DL_SETTILE_DRAW      0xF5800400U
#define BH_HUD_UPD_DL_SETTILE_DRAW_W1   0x00080200U
#define BH_HUD_UPD_DL_COMBINE_JET_W0    0xFCFF99FFU
#define BH_HUD_UPD_DL_COMBINE_JET_W1    0xFF327F3FU
#define BH_HUD_UPD_DL_SETTIMG_IA8       0xFD900000U

/* Union for converting between 32-bit guest addresses and host pointers without casts. */
typedef union BhHudUpdAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
} BhHudUpdAddrConv;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhHudUpdGfxCmd {
    u32 word0; /* 0x00: Upper display list command word */
    u32 word1; /* 0x04: Lower display list command word / physical address */
} BhHudUpdGfxCmd;

/* 0x0C-byte dynamic or permanent effect slot header in gArenaWork_0364 / gArenaWork_0370. */
typedef struct BhHudUpdEffectSlot {
    u8 effect_type;      /* 0x00: Effect archetype ID (0xFA = free) */
    u8 flags;            /* 0x01: Active state flags */
    u8 data_02[2];       /* 0x02..0x03: Unused header bytes */
    u8 unit_count;       /* 0x04: Number of units linked in this slot */
    u8 data_05;          /* 0x05: Alignment/header byte */
    s16 head_idx;        /* 0x06: Head unit index (-6 when empty) */
    s16 tail_idx;        /* 0x08: Tail unit index (-6 when empty) */
    s16 anchor_unit_idx; /* 0x0A: Anchor/emitter unit index */
} BhHudUpdEffectSlot;

/* 0x14-byte jet stream emitter head payload at offset 0x08 of BhHudUpdUnit. */
typedef struct BhHudUpdJetHeadPayload {
    s16 pos_x;      /* 0x00: Emitter world X position */
    s16 pos_y;      /* 0x02: Emitter world Y position */
    s16 pos_z;      /* 0x04: Emitter world Z position */
    s8 vel_x;       /* 0x06: Base particle X velocity */
    s8 vel_y;       /* 0x07: Base particle Y velocity */
    s8 vel_z;       /* 0x08: Base particle Z velocity */
    u8 active;      /* 0x09: Non-zero while emitting new particles */
    u8 data_0A[10]; /* 0x0A..0x13: Remaining payload bytes */
} BhHudUpdJetHeadPayload;

/* 0x14-byte jet stream particle payload at offset 0x08 of BhHudUpdUnit. */
typedef struct BhHudUpdJetParticlePayload {
    s16 pos_x;     /* 0x00: Particle world X position */
    s16 pos_y;     /* 0x02: Particle world Y position */
    s16 pos_z;     /* 0x04: Particle world Z position */
    u8 color_r;    /* 0x06: Particle red channel */
    u8 color_g;    /* 0x07: Particle green channel */
    u8 color_b;    /* 0x08: Particle blue channel */
    u8 alpha;      /* 0x09: Particle alpha / fade counter */
    s8 vel_x;      /* 0x0A: Particle X velocity */
    s8 vel_y;      /* 0x0B: Particle Y velocity */
    s8 vel_z;      /* 0x0C: Particle Z velocity */
    u8 bounced;    /* 0x0D: Non-zero after first terrain contact */
    u8 data_0E[6]; /* 0x0E..0x13: Remaining payload bytes */
} BhHudUpdJetParticlePayload;

/* 0x14-byte beacon / orb effect payload at offset 0x08 of BhHudUpdUnit. */
typedef struct BhHudUpdBeaconPayload {
    s16 pos_x;      /* 0x00: Beacon world X position */
    s16 pos_y;      /* 0x02: Beacon world Y position */
    s16 pos_z;      /* 0x04: Beacon world Z position */
    s16 timer;      /* 0x06: Detonation countdown ticks */
    u8 light_id;    /* 0x08: Attached dynamic light slot index */
    u8 mode;        /* 0x09: 0 = timed blast orb, 1 = persistent large orb */
    u8 data_0A[10]; /* 0x0A..0x13: Remaining payload bytes */
} BhHudUpdBeaconPayload;

/* 0x14-byte water jet particle payload at offset 0x08 of BhHudUpdUnit. */
typedef struct BhHudUpdWaterJetPayload {
    s16 pos_x;     /* 0x00: Particle world X position */
    s16 pos_y;     /* 0x02: Particle world Y position */
    s16 pos_z;     /* 0x04: Particle world Z position */
    s16 vel_x;     /* 0x06: Particle X velocity */
    s16 vel_y;     /* 0x08: Particle Y velocity */
    s16 vel_z;     /* 0x0A: Particle Z velocity */
    u8 data_0C[8]; /* 0x0C..0x13: Remaining payload bytes */
} BhHudUpdWaterJetPayload;

/* 0x14-byte overlay union for effect unit payloads at offset 0x08. */
typedef union BhHudUpdUnitPayload {
    BhHudUpdJetHeadPayload jet_head;
    BhHudUpdJetParticlePayload jet_part;
    BhHudUpdBeaconPayload beacon;
    BhHudUpdWaterJetPayload water_jet;
} BhHudUpdUnitPayload;

/* 0x1C-byte shared effect unit record in gArenaWork_0024. */
typedef struct BhHudUpdUnit {
    u8 flags;                 /* 0x00: Allocation/active flags */
    u8 effect_id;             /* 0x01: Owning effect slot index */
    s16 scale;                /* 0x02: Particle scale */
    s16 next_idx;             /* 0x04: Next unit index in linked list */
    s16 prev_idx;             /* 0x06: Previous unit index in linked list */
    BhHudUpdUnitPayload data; /* 0x08..0x1B: Effect-specific payload */
} BhHudUpdUnit;

#endif /* RENDER_HUD_AND_LIGHTING_UPDATE_H */
