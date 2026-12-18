#ifndef AI_ALIEN_HARVESTERS_LOGIC_H
#define AI_ALIEN_HARVESTERS_LOGIC_H

#include "common.h"

/* Entity mode tag stored at offset 0x0C to select the vehicle archetype table. */
#define BH_HARV_LOGIC_VEHICLE_TAG          (-2)
#define BH_HARV_LOGIC_INVALID_SLOT         (-1)

/* Default timer/parameter value and flag masks applied on vehicle reset. */
#define BH_HARV_LOGIC_INIT_PARAM_2E        0xFA
#define BH_HARV_LOGIC_FLAG46_PRESERVE_MASK 0xC0U
#define BH_HARV_LOGIC_FIXED16_SCALE_D      32768.0
#define BH_HARV_LOGIC_LOW_SPEED_THRESH_D   1.0
#define BH_HARV_LOGIC_FAST_SPEED_THRESH_D  20.0
#define BH_HARV_LOGIC_LOW16_MASK           0xFFFF

/* Cooldown intervals (in game ticks) and effect ID for high-speed movement feedback. */
#define BH_HARV_LOGIC_SFX_COOLDOWN_TICKS   13U
#define BH_HARV_LOGIC_FX_COOLDOWN_TICKS    7U
#define BH_HARV_LOGIC_FAST_MOVE_EFFECT_ID  0xD6

/* 0x5C-byte dynamic vehicle/actor slot entry in gBhState_0011. */
typedef struct BhHarvLogicEntity {
    s16 pos_x;              /* 0x00: Integer world X coordinate */
    s16 pos_y;              /* 0x02: Integer world Y coordinate */
    s16 pos_z;              /* 0x04: Integer world Z coordinate */
    s16 heading_yaw;        /* 0x06: Facing heading angle used as low-speed fallback */
    s16 rot_x_08;           /* 0x08: X rotation angle cleared on reset */
    s16 rot_z_0A;           /* 0x0A: Z rotation angle cleared on reset */
    s16 mode_tag_0C;        /* 0x0C: -2 selects gArenaWork_0017 vehicle archetype table */
    s16 move_yaw;           /* 0x0E: Movement heading binary angle */
    s16 move_pitch;         /* 0x10: Movement pitch binary angle */
    s16 speed_fixed;        /* 0x12: Truncated integer forward speed */
    s16 slot_14;            /* 0x14: Unidentified halfword cleared on reset */
    s16 slot_16;            /* 0x16: Unidentified halfword cleared on reset */
    s16 slot_18;            /* 0x18: Unidentified halfword cleared on reset */
    u8 type_id;             /* 0x1A: Archetype index into gArenaWork_0017 or gArenaWork_0010 */
    u8 slot_1B;             /* 0x1B: Alignment / reserved byte */
    u16 health;             /* 0x1C: Initialized from vehicle archetype slot_3A */
    s16 slot_1E;            /* 0x1E: Unidentified halfword cleared on reset */
    u16 flags_20;           /* 0x20: Status flags initialized from low 16 bits of flags_4C */
    s16 slot_22;            /* 0x22: Unidentified halfword cleared on reset */
    s16 slot_24;            /* 0x24: Unidentified halfword cleared on reset */
    s16 slot_26;            /* 0x26: Unidentified halfword cleared on reset */
    s16 slot_28;            /* 0x28: Unidentified halfword cleared on reset */
    s16 slot_2A;            /* 0x2A: Unidentified halfword cleared on reset */
    s16 slot_2C;            /* 0x2C: Unidentified halfword */
    s16 slot_2E;            /* 0x2E: Initialized to 0xFA (250) on vehicle reset */
    f32 vel_x;              /* 0x30: Linear world X velocity component */
    f32 vel_y;              /* 0x34: Linear world Y velocity component */
    f32 vel_z;              /* 0x38: Linear world Z velocity component */
    s16 slot_3C;            /* 0x3C: Initialized to (archetype->slot_61 << 8) on reset */
    s16 slot_3E;            /* 0x3E: Unidentified halfword */
    s16 slot_40;            /* 0x40: Unidentified halfword cleared on reset */
    s16 slot_42;            /* 0x42: Unidentified halfword cleared on reset */
    u8 data_44[2];          /* 0x44..0x45: Unidentified entity bytes */
    u8 flags_46;            /* 0x46: Status byte with low 6 bits cleared on reset */
    u8 data_47[5];          /* 0x47..0x4B: Unidentified entity bytes before world_x */
    f32 world_x;            /* 0x4C: Floating-point world X coordinate */
    f32 world_y;            /* 0x50: Floating-point world Y coordinate */
    f32 world_z;            /* 0x54: Floating-point world Z coordinate */
    f32 forward_speed;      /* 0x58: Floating-point forward speed magnitude */
} BhHarvLogicEntity;

/* 0x70-byte vehicle archetype entry in gArenaWork_0017. */
typedef struct BhHarvLogicVehicleType {
    u8 data_00[0x0C];       /* 0x00..0x0B: Leading archetype bytes */
    s16 slot_0C;            /* 0x0C: Base parameter added to speed_fixed (gArenaWork_0018) */
    u8 data_0E[0x2C];       /* 0x0E..0x39: Intermediate archetype bytes */
    u16 slot_3A;            /* 0x3A: Default entity health/stat copied to slot 0x1C */
    u8 data_3C[0x10];       /* 0x3C..0x4B: Intermediate archetype bytes */
    u32 flags_4C;           /* 0x4C: Archetype flags word (low 16 bits copied to flags_20) */
    u8 data_50[0x11];       /* 0x50..0x60: Intermediate archetype bytes */
    u8 slot_61;             /* 0x61: Byte shifted << 8 into entity->slot_3C on reset */
    u8 data_62[0x0E];       /* 0x62..0x6F: Trailing archetype bytes */
} BhHarvLogicVehicleType;

/* 0x68-byte actor/enemy archetype entry in gArenaWork_0010. */
typedef struct BhHarvLogicActorType {
    u8 data_00[0x68];       /* 0x00..0x67: Actor archetype record */
} BhHarvLogicActorType;

#endif /* AI_ALIEN_HARVESTERS_LOGIC_H */
