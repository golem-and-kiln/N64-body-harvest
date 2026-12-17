#ifndef RENDER_HUD_AND_LIGHTING_CONTROL_H
#define RENDER_HUD_AND_LIGHTING_CONTROL_H

#include "common.h"

/* Effect pool IDs, permanent slot indices, and list sentinels. */
#define BH_CTRL_POOL_PERMANENT            1
#define BH_CTRL_PERM_SLOT_MODEL           0x14U
#define BH_CTRL_PERM_SLOT_GROUP           0x15U
#define BH_CTRL_UNIT_INVALID              (-3)
#define BH_CTRL_UNIT_LIST_TAIL            (-5)
#define BH_CTRL_UNIT_LIST_EMPTY           (-6)

/* Bitmasks, world scale, and trig normalization constants. */
#define BH_CTRL_BYTE_MASK                 0xFFU
#define BH_CTRL_HALFWORD_MASK             0xFFFFU
#define BH_CTRL_K0_PHYS_MASK              0x1FFFFFFFU
#define BH_CTRL_WORLD_SCALE               4.0f
#define BH_CTRL_CAM_YAW_OFFSET            0x4000
#define BH_CTRL_TRIG_SCALE                32768.0

/* Display-list model effect rendering constants (HudAnd_133). */
#define BH_CTRL_MODEL_VIS_RADIUS          0x100U
#define BH_CTRL_MTX_STRIDE                0x40
#define BH_CTRL_GFX_MTX_PUSH              0x01040040U
#define BH_CTRL_GFX_DL                    0x06000000U
#define BH_CTRL_GFX_SET_GEOMMODE          0xB7000000U
#define BH_CTRL_GFX_GEOMMODE_W1           0x00022000U
#define BH_CTRL_GFX_SETOTHERMODE_L        0xB900031DU
#define BH_CTRL_GFX_SETOTHERMODE_L_W1     0x005049D8U
#define BH_CTRL_GFX_POPMTX                0xBD000000U
#define BH_CTRL_GFX_SETCOMBINE_W0         0xFCFFFFFFU
#define BH_CTRL_GFX_SETCOMBINE_W1         0xFFFE793CU

/* Group data slot indices (HudAnd_143 - HudAnd_144). */
#define BH_CTRL_SLOT_VEHICLE_IDX          0
#define BH_CTRL_SLOT_MODEL_HANDLE         0
#define BH_CTRL_SLOT_GLOW_HANDLE          1

/* Rising flame/smoke burst effect constants (HudAnd_140 - HudAnd_143). */
#define BH_CTRL_BURST_DURATION            0x10
#define BH_CTRL_SFX_BURST                 0x183
#define BH_CTRL_BURST_ARC_SHIFT           10
#define BH_CTRL_BURST_ARC_HEIGHT          300.0
#define BH_CTRL_BURST_PUFF_LIFE_BASE      0x18
#define BH_CTRL_BURST_PUFF_SCALE          0x46
#define BH_CTRL_BURST_PUFF_G_MOD          128
#define BH_CTRL_BURST_PUFF_G_BASE         0x40
#define BH_CTRL_VEH_BURST_Y_OFFSET        0x3C
#define BH_CTRL_VEH_BURST_INTERVAL        3
#define BH_CTRL_VEH_BURST_PUFF_SCALE      0x32
#define BH_CTRL_VEH_BURST_R_MASK          0x7F
#define BH_CTRL_VEH_BURST_R_BASE          0x80

/* Expanding ring/glow controller constants (HudAnd_144). */
#define BH_CTRL_RING_SPIN_SHIFT           11
#define BH_CTRL_RING_GLOW_Y_OFFSET        0x1E
#define BH_CTRL_RING_GLOW_PULSE_SHIFT     12
#define BH_CTRL_RING_GLOW_AMP             40.0
#define BH_CTRL_RING_GLOW_BASE            100.0
#define BH_CTRL_RING_GLOW_DETACH_TICK     8
#define BH_CTRL_RING_BURST_TICK           1
#define BH_CTRL_RING_BLAST_RADIUS         0x1F4
#define BH_CTRL_RING_BLAST_KIND           8U
#define BH_CTRL_RING_DAMAGE_RANGE         0x9C40
#define BH_CTRL_RING_DAMAGE_AMOUNT        0x3E8

/* Per-tick group update callback signature stored in BhCtrlGroupHeadPayload. */
typedef void (*BhCtrlGroupUpdateFn)(s16 head_idx, s16 tail_idx);

/* Union for converting between 32-bit guest addresses, host pointers, and callbacks without casts. */
typedef union BhCtrlAddrConv {
    u32 u32_val;
    uintptr_t addr;
    void *ptr;
    BhCtrlGroupUpdateFn update_fn;
} BhCtrlAddrConv;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhCtrlGfxCmd {
    u32 word0; /* 0x00: Upper display list command word */
    u32 word1; /* 0x04: Lower display list command word / address */
} BhCtrlGfxCmd;

/* 6-byte signed 16-bit vector for model effect positions and rotations. */
typedef struct BhCtrlVec3s {
    s16 x; /* 0x00: X component */
    s16 y; /* 0x02: Y component */
    s16 z; /* 0x04: Z component */
} BhCtrlVec3s;

/* 0x14-byte model effect head payload at offset 0x08 of BhCtrlUnit (permanent slot 0x14). */
typedef struct BhCtrlModelHeadPayload {
    u32 dl_addr;   /* 0x08: Guest virtual address of model display list */
    s32 timer;     /* 0x0C: Remaining lifetime ticks */
    u8 data_10[12]; /* 0x10..0x1B: Trailing unit bytes */
} BhCtrlModelHeadPayload;

/* 0x14-byte model effect tail payload at offset 0x08 of BhCtrlUnit (permanent slot 0x14). */
typedef struct BhCtrlModelTailPayload {
    BhCtrlVec3s pos; /* 0x08: World X/Y/Z position */
    BhCtrlVec3s rot; /* 0x0E: Model X/Y/Z Euler angles */
    u8 data_14[8];   /* 0x14..0x1B: Trailing unit bytes */
} BhCtrlModelTailPayload;

/* 0x14-byte group controller head payload at offset 0x08 of BhCtrlUnit (permanent slot 0x15). */
typedef struct BhCtrlGroupHeadPayload {
    u32 callback_addr; /* 0x08: Guest address of per-tick group update callback */
    s16 timer;         /* 0x0C: Remaining lifetime ticks */
    s16 pos_x;         /* 0x0E: Controller world X coordinate */
    s16 pos_y;         /* 0x10: Controller world Y coordinate */
    s16 pos_z;         /* 0x12: Controller world Z coordinate */
    u8 data_14[8];     /* 0x14..0x1B: Trailing unit bytes */
} BhCtrlGroupHeadPayload;

/* 0x14-byte group controller tail payload at offset 0x08 of BhCtrlUnit (permanent slot 0x15). */
typedef struct BhCtrlGroupTailPayload {
    s16 params[6]; /* 0x08..0x13: Six s16 parameter/handle slots set via HudAnd_135 */
    u8 aux_flag;   /* 0x14: Auxiliary style/mode byte set via HudAnd_136 */
    u8 data_15[7]; /* 0x15..0x1B: Trailing unit bytes */
} BhCtrlGroupTailPayload;

/* 0x14-byte overlay union for effect unit payloads at offset 0x08 of BhCtrlUnit. */
typedef union BhCtrlUnitPayload {
    BhCtrlModelHeadPayload model_head;
    BhCtrlModelTailPayload model_tail;
    BhCtrlGroupHeadPayload group_head;
    BhCtrlGroupTailPayload group_tail;
} BhCtrlUnitPayload;

/* 0x1C-byte shared effect unit slot in gArenaWork_0024. */
typedef struct BhCtrlUnit {
    u8 flags;               /* 0x00: Allocation and state flags */
    u8 effect_id;           /* 0x01: Owning effect slot index */
    s16 scale;              /* 0x02: Unit scale */
    s16 next_idx;           /* 0x04: Next unit index in linked list */
    s16 prev_idx;           /* 0x06: Previous unit index in linked list */
    BhCtrlUnitPayload data; /* 0x08..0x1B: Variant-specific payload */
} BhCtrlUnit;

/* 0x5C-byte dynamic vehicle slot in gBhState_0011. */
typedef struct BhCtrlVehicleSlot {
    s16 pos_x;      /* 0x00: World X coordinate */
    s16 pos_y;      /* 0x02: World Y coordinate */
    s16 pos_z;      /* 0x04: World Z coordinate */
    u8 data_06[86]; /* 0x06..0x5B: Remaining vehicle slot fields */
} BhCtrlVehicleSlot;

#endif /* RENDER_HUD_AND_LIGHTING_CONTROL_H */
