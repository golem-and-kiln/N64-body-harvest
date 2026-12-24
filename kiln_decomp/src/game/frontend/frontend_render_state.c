/* Frontend 2D/3D particle pool management, frame/lifetime updates, and RDP texture display list emission. */
#include "game_api.h"
#include "frontend/frontend_render_state.h"

STATIC_ASSERT(sizeof(BhFeParticle) == 0x14, "BhFeParticle must be 0x14 bytes");
STATIC_ASSERT(sizeof(BhFeParticleDesc) == 0x08, "BhFeParticleDesc must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhFeParticleColor) == 0x04, "BhFeParticleColor must be 0x04 bytes");
STATIC_ASSERT(sizeof(BhFeRenderVec3f) == 0x0C, "BhFeRenderVec3f must be 0x0C bytes");

static const BhFeTexFormatSpec sFeTexFormatSpecs[] = {
    {
        BH_FE_RDP_COMBINE_I4_W0,
        BH_FE_RDP_COMBINE_I4_W1,
        BH_FE_RDP_SETTIMG_I4_W0,
        BH_FE_RDP_LOADTILE_I4_W0,
        BH_FE_RDP_DRAWTILE_I4_W0,
    },
    {
        BH_FE_RDP_COMBINE_IA8_W0,
        BH_FE_RDP_COMBINE_IA8_W1,
        BH_FE_RDP_SETTIMG_IA8_W0,
        BH_FE_RDP_LOADTILE_IA8_W0,
        BH_FE_RDP_DRAWTILE_IA8_W0,
    },
    {
        BH_FE_RDP_COMBINE_RGBA16_W0,
        BH_FE_RDP_COMBINE_RGBA16_W1,
        BH_FE_RDP_SETTIMG_RGBA16_W0,
        BH_FE_RDP_LOADTILE_RGBA16_W0,
        BH_FE_RDP_DRAWTILE_RGBA16_W0,
    },
};

/* Converts a 32-bit display list cursor address into a host pointer without casts. */
static void *Fe_AddrToPtr(u32 addr) {
    BhFeRenderAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit address word without casts. */
static u32 Fe_PtrToAddr(void *ptr) {
    BhFeRenderAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Appends one 64-bit RDP command pair to the active display list cursor. */
static void Fe_EmitGfxCmd(u32 w0, u32 w1) {
    void *cmd_raw = Fe_AddrToPtr(gBhState_0023);
    FrontendRenderStateBhFeRenderGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(FrontendRenderStateBhFeRenderGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Returns the base pointer to the 50-slot frontend particle pool. */
static BhFeParticle *Fe_GetParticlePool(void) {
    void *pool_raw = &gFeData_0290;

    return pool_raw;
}

/* Returns the base pointer to the frontend particle descriptor table. */
static const BhFeParticleDesc *Fe_GetParticleDescs(void) {
    void *descs_raw = &gFeData_0109;

    return descs_raw;
}

/* Returns the base pointer to the frontend particle default color table. */
static const BhFeParticleColor *Fe_GetParticleColors(void) {
    void *colors_raw = &gFeData_0110;

    return colors_raw;
}

/* Returns the base pointer to the particle texture address table. */
static const u32 *Fe_GetParticleTexAddrs(void) {
    void *addrs_raw = &gFeData_0111;

    return addrs_raw;
}

/* Emits RDP combiner, texture load, and tile descriptor commands for a particle sprite. */
static void Fe_EmitParticleTextureBlock(const BhFeParticleDesc *desc, u8 effect_type, u8 frame_idx) {
    const u32 *tex_addrs = Fe_GetParticleTexAddrs();
    const BhFeTexFormatSpec *spec = &sFeTexFormatSpecs[desc->tex_format];
    s32 tex_w = (s32)desc->tex_width;
    s32 tex_h = (s32)desc->tex_height;
    s32 texels = tex_h * tex_w;
    s32 frame_offset = 0;
    s32 lrs;
    s32 line_bytes;
    s32 row_words;
    s32 dxt;
    s32 line_words;
    u32 tile_size_w1;

    if (desc->tex_format == (s8)BH_FE_TEX_FMT_I4) {
        frame_offset = (tex_h * (s32)frame_idx * tex_w) / 2;
        lrs = ((texels + 3) >> 2) - 1;
        line_bytes = tex_w >> 1;
        row_words = tex_w / 16;
    } else if (desc->tex_format == (s8)BH_FE_TEX_FMT_IA8) {
        frame_offset = tex_h * (s32)frame_idx * tex_w;
        lrs = ((texels + 1) >> 1) - 1;
        line_bytes = tex_w;
        row_words = tex_w / 8;
    } else {
        lrs = texels - 1;
        line_bytes = tex_w * 2;
        row_words = line_bytes / 8;
    }

    if (lrs >= BH_FE_RDP_LOADBLOCK_LRS_MAX) {
        lrs = BH_FE_RDP_LOADBLOCK_LRS_MAX;
    }
    if (row_words <= 0) {
        row_words = 1;
    }
    dxt = (row_words + BH_FE_RDP_LOADBLOCK_LRS_MAX) / row_words;
    line_words = ((line_bytes + 7) >> 3) & BH_FE_RDP_9BIT_MASK;
    tile_size_w1 = (u32)((((tex_h - 1) * 4) & BH_FE_RDP_12BIT_MASK) |
                         ((((tex_w - 1) * 4) & BH_FE_RDP_12BIT_MASK) << 12));

    Fe_EmitGfxCmd(spec->combine_w0, spec->combine_w1);
    Fe_EmitGfxCmd(spec->timg_w0, (u32)(tex_addrs[effect_type] + (u32)frame_offset) & BH_FE_K0_PHYS_MASK);
    Fe_EmitGfxCmd(spec->load_tile_w0, BH_FE_RDP_LOADTILE_W1);
    Fe_EmitGfxCmd(BH_FE_RDP_LOADSYNC_W0, 0U);
    Fe_EmitGfxCmd(BH_FE_RDP_LOADBLOCK_W0,
                  (u32)((dxt & BH_FE_RDP_12BIT_MASK) |
                        BH_FE_RDP_LOADBLOCK_TILE7 |
                        ((lrs & BH_FE_RDP_12BIT_MASK) << 12)));
    Fe_EmitGfxCmd(BH_FE_RDP_PIPESYNC_W0, 0U);
    Fe_EmitGfxCmd((u32)(line_words << 9) | spec->draw_tile_w0, BH_FE_RDP_DRAWTILE_W1);
    Fe_EmitGfxCmd(BH_FE_RDP_SETTILESIZE_W0, tile_size_w1);
}

/* Allocates and initializes a particle slot in the frontend pool; returns slot index or 0xFF if full. */
u8 Fe_Task_192(s16 x, s16 y, s16 z, u8 effect_type, u16 size) {
    BhFeParticle *pool;
    BhFeParticle *slot;
    const BhFeParticleDesc *desc;
    const BhFeParticleColor *color;
    u8 allocated_idx;
    u8 scan_idx;

    if ((s32)gFeData_0295 >= BH_FE_PARTICLE_POOL_SIZE) {
        return (u8)BH_FE_PARTICLE_NONE;
    }

    pool = Fe_GetParticlePool();
    allocated_idx = gFeData_0296;
    slot = &pool[allocated_idx];
    desc = &Fe_GetParticleDescs()[effect_type];
    color = &Fe_GetParticleColors()[effect_type];

    slot->x = x;
    slot->y = y;
    slot->z = z;
    slot->effect_type = effect_type;
    slot->size = (s16)size;
    slot->delay = 0U;
    slot->size_delta = desc->init_size_delta;
    slot->vel_y = desc->init_vel_y;
    slot->alpha_step = desc->init_alpha_step;
    slot->frame_idx = (u8)(Core_Routine_037() % (s32)desc->frame_count);
    slot->alpha = color->alpha;
    slot->color_r = color->r;
    slot->color_g = color->g;
    slot->color_b = color->b;

    for (scan_idx = allocated_idx; (s32)scan_idx < BH_FE_PARTICLE_POOL_SIZE; scan_idx++) {
        if (pool[scan_idx].size == 0) {
            gFeData_0296 = scan_idx;
            break;
        }
    }

    gFeData_0295 += 1U;
    return allocated_idx;
}

/* Sets the RGB color channels of an allocated particle slot. */
void Fe_Task_193(s32 slot_idx, u8 r, u8 g, u8 b) {
    u32 idx = (u32)slot_idx & 0xFFU;

    if (idx != BH_FE_PARTICLE_NONE) {
        BhFeParticle *slot = &Fe_GetParticlePool()[idx];

        slot->color_r = r;
        slot->color_g = g;
        slot->color_b = b;
    }
}

/* Sets the alpha value of an allocated particle slot. */
void Fe_Task_194(s32 slot_idx, s32 alpha) {
    u32 idx = (u32)slot_idx & 0xFFU;

    if (idx != BH_FE_PARTICLE_NONE) {
        Fe_GetParticlePool()[idx].alpha = (u8)((u32)alpha & 0xFFU);
    }
}

/* Sets the per-tick alpha decrement of an allocated particle slot. */
void Fe_Task_195(s32 slot_idx, s8 alpha_step) {
    u32 idx = (u32)slot_idx & 0xFFU;

    if (idx != BH_FE_PARTICLE_NONE) {
        Fe_GetParticlePool()[idx].alpha_step = alpha_step;
    }
}

/* Sets the per-tick size delta and Y velocity of an allocated particle slot. */
void Fe_Task_196(u8 slot_idx, s8 size_delta, s8 vel_y) {
    if ((u32)slot_idx != BH_FE_PARTICLE_NONE) {
        BhFeParticle *slot = &Fe_GetParticlePool()[slot_idx];

        slot->size_delta = size_delta;
        slot->vel_y = vel_y;
    }
}

/* Sets the startup delay ticks of an allocated particle slot. */
void Fe_Task_197(u8 slot_idx, s32 delay) {
    if ((u32)slot_idx != BH_FE_PARTICLE_NONE) {
        Fe_GetParticlePool()[slot_idx].delay = (u8)((u32)delay & 0xFFU);
    }
}

/* Frees a particle slot and updates the free cursor and active particle count. */
void Fe_Task_198(s32 slot_idx) {
    u32 idx = (u32)slot_idx & 0xFFU;

    if (idx != BH_FE_PARTICLE_NONE) {
        Fe_GetParticlePool()[idx].size = 0;
        if ((s32)idx < (s32)gFeData_0296) {
            gFeData_0296 = (u8)idx;
        }
        gFeData_0295 -= 1U;
    }
}

/* Advances animation frames, alpha fade, size, and Y position for all active particles. */
void Fe_Task_199(void) {
    BhFeParticle *pool = Fe_GetParticlePool();
    const BhFeParticleDesc *descs = Fe_GetParticleDescs();
    u8 remaining = gFeData_0295;
    s32 idx = 0;

    while ((s32)remaining > 0) {
        BhFeParticle *slot = &pool[idx];

        if (slot->size != 0) {
            if (slot->delay == 0U) {
                u8 effect_type = slot->effect_type;
                s32 keep_alive = 0;

                if ((effect_type == BH_FE_FX_TYPE_0D) && ((s32)slot->frame_idx < BH_FE_FX_0D_MAX_FRAME)) {
                    keep_alive = 1;
                } else if ((effect_type == BH_FE_FX_TYPE_0A) &&
                           ((s32)slot->alpha < ((s32)slot->alpha_step * BH_FE_FX_0A_ALPHA_SCALE))) {
                    keep_alive = 1;
                } else if ((effect_type != BH_FE_FX_TYPE_0A) &&
                           (effect_type != BH_FE_FX_TYPE_0D) &&
                           ((s32)slot->alpha > (s32)slot->alpha_step)) {
                    keep_alive = 1;
                }

                if (keep_alive != 0) {
                    slot->alpha = (u8)(slot->alpha - (u8)slot->alpha_step);
                    slot->frame_idx += 1U;
                    if ((s32)slot->frame_idx >= (s32)descs[effect_type].frame_count) {
                        slot->frame_idx = 0U;
                    }
                    slot->size = (s16)(slot->size + slot->size_delta);
                    slot->y = (s16)(slot->y + slot->vel_y);
                } else {
                    if (effect_type == BH_FE_FX_TYPE_0A) {
                        Fe_Task_192(slot->x, slot->y, slot->z, BH_FE_FX_TYPE_0B, (u16)slot->size);
                    }
                    Fe_Task_198(idx);
                }
            } else {
                slot->delay -= 1U;
            }
            remaining -= 1U;
        }
        idx = (idx + 1) & 0xFF;
    }
}

/* Emits RDP texture setup commands and dispatches draw callbacks for all active particles. */
void Fe_Task_200(void) {
    BhFeParticle *pool = Fe_GetParticlePool();
    const BhFeParticleDesc *descs = Fe_GetParticleDescs();
    void *pos_raw = &gFeData_0267;
    BhFeRenderVec3f *pos = pos_raw;
    u8 remaining = gFeData_0295;
    s32 idx = 0;

    while ((s32)remaining > 0) {
        BhFeParticle *slot = &pool[idx];

        if (slot->size != 0) {
            if (slot->delay == 0U) {
                u8 effect_type = slot->effect_type;
                const BhFeParticleDesc *desc = &descs[effect_type];

                if ((effect_type != BH_FE_FX_NONE) || (slot->frame_idx != 0xFFU)) {
                    Fe_EmitGfxCmd(BH_FE_RDP_PIPESYNC_W0, 0U);
                    if ((desc->tex_format == (s8)BH_FE_TEX_FMT_I4) ||
                        (desc->tex_format == (s8)BH_FE_TEX_FMT_IA8) ||
                        (desc->tex_format == (s8)BH_FE_TEX_FMT_RGBA16)) {
                        Fe_EmitParticleTextureBlock(desc, effect_type, slot->frame_idx);
                    }
                    gFeData_0270 = (u8)desc->tex_width;
                    gFeData_0271 = (u8)desc->tex_height;
                    Fe_EmitGfxCmd(BH_FE_RDP_PIPESYNC_W0, 0U);
                }

                pos->x = (f32)slot->x;
                pos->y = (f32)slot->y;
                pos->z = (f32)slot->z;
                gFeData_0268 = Fe_PtrToAddr(&slot->color_r);

                if ((effect_type == BH_FE_FX_TYPE_0A) || (effect_type == BH_FE_FX_TYPE_0B)) {
                    gFeFlt_0038 = (f32)((s32)slot->alpha * (s32)slot->size);
                } else {
                    gFeFlt_0038 = (f32)slot->size;
                }
                gFeData_0269 = slot->alpha;

                switch ((BhFeParticleRenderMode)desc->render_mode) {
                case BH_FE_RENDER_MODE_0:
                    Fe_Task_188();
                    break;
                case BH_FE_RENDER_MODE_2:
                    Fe_Task_187();
                    break;
                case BH_FE_RENDER_MODE_3:
                    Fe_Task_189();
                    break;
                default:
                    break;
                }
            }
            remaining -= 1U;
        }
        idx = (idx + 1) & 0xFF;
    }
}

/* Spawns a type-2 particle with explicit initial alpha, duration, color, and motion. */
void Fe_Task_201(
    s16 x,
    s16 y,
    s16 z,
    s16 size,
    s8 size_delta,
    s8 vel_y,
    u8 duration,
    u8 alpha,
    u8 r,
    u8 g,
    u8 b
) {
    u8 slot_idx = Fe_Task_192(x, y, z, BH_FE_FX_TYPE_02, (u16)size);

    if ((u32)slot_idx != BH_FE_PARTICLE_NONE) {
        BhFeParticle *slot = &Fe_GetParticlePool()[slot_idx];

        slot->alpha = alpha;
        slot->alpha_step = (s8)((s32)alpha / (s32)duration);
        slot->color_r = r;
        slot->color_g = g;
        slot->color_b = b;
        slot->size_delta = size_delta;
        slot->vel_y = vel_y;
    }
}

/* Spawns a type-5 particle with a custom size delta and alpha decrement. */
void Fe_Task_202(s16 x, s16 y, s16 z, s8 size_delta, s8 alpha_step) {
    u8 slot_idx = Fe_Task_192(x, y, z, BH_FE_FX_TYPE_05, BH_FE_FX_05_INIT_SIZE);

    Fe_Task_195((s32)slot_idx, alpha_step);
    Fe_Task_196(slot_idx, size_delta, 0);
}

/* Spawns a multi-layer frontend burst effect after clamping power to [30, 1000]. */
s16 Fe_Task_203(s16 x, s16 y, s16 z, u16 power, u8 count, void *param_ptr, u8 mode) {
    s16 spawn_result;
    u8 ring_b_slot;
    u8 duration;
    s32 i;

    (void)Core_Routine_037();

    if ((s32)power < BH_FE_FX_POWER_MIN) {
        power = BH_FE_FX_POWER_MIN;
    }
    if ((s32)power >= BH_FE_FX_POWER_LIMIT) {
        power = BH_FE_FX_POWER_MAX;
    }

    spawn_result = Fe_Task_153(x, y, z, power, param_ptr, mode);
    if (spawn_result != BH_FE_FX_SPAWN_FAILED) {
        if ((s32)power >= BH_FE_FX_SHOCKWAVE_MIN) {
            Fe_Task_202(
                x,
                y,
                z,
                (s8)(((s32)power / BH_FE_FX_SHOCKWAVE_DIV) + BH_FE_FX_SHOCKWAVE_BIAS),
                (s8)BH_FE_FX_TYPE_06
            );
        }

        Fe_Task_194(
            (s32)Fe_Task_192(x, y, z, BH_FE_FX_TYPE_06, (u16)(power * BH_FE_FX_RING_A_SIZE_MULT)),
            BH_FE_FX_RING_A_ALPHA
        );

        ring_b_slot = Fe_Task_192(x, y, z, BH_FE_FX_TYPE_06, (u16)(power * BH_FE_FX_RING_B_SIZE_MULT));
        Fe_Task_194((s32)ring_b_slot, BH_FE_FX_RING_B_ALPHA);
        Fe_Task_197(ring_b_slot, BH_FE_FX_RING_B_DELAY);

        for (i = 0; i < (s32)count; i++) {
            /* Preserved empty iteration count from compiled-out burst sub-emitter. */
        }

        duration = ((s32)power < BH_FE_FX_DURATION_SPLIT)
                       ? BH_FE_FX_DURATION_SHORT
                       : BH_FE_FX_DURATION_LONG;
        Fe_Task_201(
            x,
            y,
            z,
            (s16)power,
            (s8)((s32)power / BH_FE_FX_FLASH_SIZE_DIV),
            1,
            duration,
            BH_FE_FX_FLASH_ALPHA,
            BH_FE_FX_FLASH_RGB,
            BH_FE_FX_FLASH_RGB,
            BH_FE_FX_FLASH_RGB
        );
    }

    return spawn_result;
}
