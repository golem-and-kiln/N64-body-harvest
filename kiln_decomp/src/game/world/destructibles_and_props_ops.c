/* Flat particle pool updates, RSP/RDP sprite rendering, vehicle exhaust puffs, and explosion spawners. */
#include "game_api.h"
#include "world/destructibles_and_props_ops.h"

STATIC_ASSERT(sizeof(BhDestrGfxCmd) == 8, "BhDestrGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhDestrRgb) == 3, "BhDestrRgb must be 3 bytes");
STATIC_ASSERT(sizeof(BhDestrHalfPalette) == 6, "BhDestrHalfPalette must be 6 bytes");
STATIC_ASSERT(sizeof(BhDestrParticle) == 0x14, "BhDestrParticle must be 0x14 bytes");
STATIC_ASSERT(sizeof(BhDestrFxSpec) == 8, "BhDestrFxSpec must be 8 bytes");
STATIC_ASSERT(sizeof(BhDestrExhaustSpec) == 4, "BhDestrExhaustSpec must be 4 bytes");
STATIC_ASSERT(sizeof(BhDestrExhaustEraTable) == 0x5C, "BhDestrExhaustEraTable must be 0x5C bytes");
STATIC_ASSERT(offsetof(BhDestrPlayerView, vehicle_type) == 0x1A, "BhDestrPlayerView.vehicle_type must be at 0x1A");

/* Converts a 32-bit guest virtual address integer into a generic pointer without pointer casts. */
static void *BhDestr_AddrToPtr(u32 addr) {
    BhDestrAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic pointer into a 32-bit guest virtual address integer without pointer casts. */
static u32 BhDestr_PtrToAddr(void *ptr) {
    BhDestrAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Appends one 64-bit RSP/RDP command to the global display list cursor gBhState_0023. */
static void BhDestr_EmitGfxCmd(u32 w0, u32 w1) {
    void *cmd_raw = BhDestr_AddrToPtr(gBhState_0023);
    BhDestrGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhDestrGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Emits RDP texture load and tile state commands for a CI4 or IA8 flat particle sprite. */
static void BhDestr_EmitParticleTexState(const BhDestrFxSpec *spec, u32 tex_base_addr, u8 frame_idx) {
    s32 tex_w = (s32)spec->tex_width;
    s32 tex_h = (s32)spec->tex_height;
    s32 lrs;
    s32 dxt_base;
    s32 dxt_div;
    u32 dxt;
    u32 timg_offset;
    u32 tile_line;
    u32 tile_size_w1 =
        (u32)((((tex_h - 1) * 4) & BH_DESTR_TEX_COORD_MASK) |
              ((((tex_w - 1) * 4) & BH_DESTR_TEX_COORD_MASK) << 12));

    BhDestr_EmitGfxCmd(BH_DESTR_G_RDPPIPESYNC_HI, 0U);

    if (spec->tex_format == BH_DESTR_TEX_CI4) {
        BhDestr_EmitGfxCmd(BH_DESTR_G_SETCOMBINE_CI4_HI, BH_DESTR_G_SETCOMBINE_CI4_LO);
        BhDestr_EmitGfxCmd(BH_DESTR_G_SETOTHERMODE_H_0, 0U);
        BhDestr_EmitGfxCmd(BH_DESTR_G_SETOTHERMODE_H_1, 0U);

        timg_offset = (u32)(((tex_h * (s32)frame_idx * tex_w) / 2));
        BhDestr_EmitGfxCmd(BH_DESTR_G_SETTIMG_CI4_HI, (tex_base_addr + timg_offset) & BH_DESTR_K0_PHYS_MASK);
        BhDestr_EmitGfxCmd(BH_DESTR_G_SETTILE_LOAD_CI4, BH_DESTR_G_SETTILE_LOAD_LO);
        BhDestr_EmitGfxCmd(BH_DESTR_G_RDPLOADSYNC_HI, 0U);

        lrs = ((tex_h * tex_w + 3) >> 2) - 1;
        if (lrs >= BH_DESTR_TEX_MAX_INDEX) {
            lrs = BH_DESTR_TEX_MAX_INDEX;
        }
        dxt_base = tex_w / 16;
        dxt_div = (dxt_base <= 0) ? 1 : dxt_base;
        dxt = (u32)((dxt_div + BH_DESTR_TEX_MAX_INDEX) / dxt_div) & BH_DESTR_TEX_COORD_MASK;
        BhDestr_EmitGfxCmd(
            BH_DESTR_G_LOADBLOCK_HI,
            dxt | (u32)BH_DESTR_G_LOADBLOCK_LO_BASE | (((u32)lrs & BH_DESTR_TEX_COORD_MASK) << 12)
        );

        BhDestr_EmitGfxCmd(BH_DESTR_G_RDPPIPESYNC_HI, 0U);
        tile_line = (u32)(((tex_w >> 1) + 7) >> 3) & BH_DESTR_TILE_LINE_MASK;
        BhDestr_EmitGfxCmd(BH_DESTR_G_SETTILE_DRAW_CI4 | (tile_line << 9), BH_DESTR_G_SETTILE_DRAW_LO);
        BhDestr_EmitGfxCmd(BH_DESTR_G_SETTILESIZE_HI, tile_size_w1);
    } else if (spec->tex_format == BH_DESTR_TEX_IA8) {
        BhDestr_EmitGfxCmd(BH_DESTR_G_SETCOMBINE_IA8_HI, BH_DESTR_G_SETCOMBINE_IA8_LO);

        timg_offset = (u32)(tex_h * (s32)frame_idx * tex_w);
        BhDestr_EmitGfxCmd(BH_DESTR_G_SETTIMG_IA8_HI, (tex_base_addr + timg_offset) & BH_DESTR_K0_PHYS_MASK);
        BhDestr_EmitGfxCmd(BH_DESTR_G_SETTILE_LOAD_IA8, BH_DESTR_G_SETTILE_LOAD_LO);
        BhDestr_EmitGfxCmd(BH_DESTR_G_RDPLOADSYNC_HI, 0U);

        lrs = ((tex_h * tex_w + 1) >> 1) - 1;
        if (lrs >= BH_DESTR_TEX_MAX_INDEX) {
            lrs = BH_DESTR_TEX_MAX_INDEX;
        }
        dxt_base = tex_w / 8;
        dxt_div = (dxt_base <= 0) ? 1 : dxt_base;
        dxt = (u32)((dxt_div + BH_DESTR_TEX_MAX_INDEX) / dxt_div) & BH_DESTR_TEX_COORD_MASK;
        BhDestr_EmitGfxCmd(
            BH_DESTR_G_LOADBLOCK_HI,
            dxt | (u32)BH_DESTR_G_LOADBLOCK_LO_BASE | (((u32)lrs & BH_DESTR_TEX_COORD_MASK) << 12)
        );

        BhDestr_EmitGfxCmd(BH_DESTR_G_RDPPIPESYNC_HI, 0U);
        tile_line = (u32)((tex_w + 7) >> 3) & BH_DESTR_TILE_LINE_MASK;
        BhDestr_EmitGfxCmd(BH_DESTR_G_SETTILE_DRAW_IA8 | (tile_line << 9), BH_DESTR_G_SETTILE_DRAW_LO);
        BhDestr_EmitGfxCmd(BH_DESTR_G_SETTILESIZE_HI, tile_size_w1);
    }

    gArenaWork_0359 = (u8)spec->tex_width;
    gArenaWork_0360 = (u8)spec->tex_height;
    BhDestr_EmitGfxCmd(BH_DESTR_G_RDPPIPESYNC_HI, 0U);
}

/* Advances every active flat particle slot's opacity, animation frame, scale, and height. */
void DestructiblesAnd_025(void) {
    void *particles_raw = &gArenaWork_0415;
    BhDestrParticle *particles = particles_raw;
    void *specs_raw = &gGameData_0212;
    const BhDestrFxSpec *specs = specs_raw;
    void *rainbow_raw = &gGameData_0214;
    const BhDestrRgb *rainbow_table = rainbow_raw;
    s16 active_count = 0;
    s32 i;

    for (i = 0; i < BH_DESTR_MAX_PARTICLES; i++) {
        BhDestrParticle *particle = &particles[i];

        if (particle->scale == 0) {
            continue;
        }

        active_count++;
        if (particle->delay_timer != 0U) {
            particle->delay_timer--;
            continue;
        }

        if ((s32)particle->alpha_decay < (s32)particle->alpha) {
            const BhDestrFxSpec *spec = &specs[particle->type_id];

            particle->alpha = (u8)(particle->alpha - particle->alpha_decay);
            particle->frame_idx++;
            if ((s32)particle->frame_idx >= (s32)spec->frame_count) {
                particle->frame_idx = 0U;
            }

            particle->scale = (s16)(particle->scale + particle->scale_vel);
            if (particle->scale <= 0) {
                DestructiblesAnd_023((u8)i);
            }

            particle->pos_y = (s16)(particle->pos_y + particle->vel_y);
            if (particle->type_id == BH_DESTR_FX_RAINBOW_SMOKE) {
                const BhDestrRgb *rgb = &rainbow_table[(s32)particle->frame_idx >> 1];

                particle->color_r = rgb->ch[0];
                particle->color_g = rgb->ch[1];
                particle->color_b = rgb->ch[2];
            }
        } else {
            DestructiblesAnd_023((u8)i);
        }
    }

    gArenaWork_0420 = (u8)active_count;
}

/* Renders all visible flat particles in the pool using camera frustum culling and RDP texture setup. */
void DestructiblesAnd_026(void) {
    void *particles_raw = &gArenaWork_0415;
    BhDestrParticle *particles = particles_raw;
    void *specs_raw = &gGameData_0212;
    const BhDestrFxSpec *specs = specs_raw;
    void *tex_addrs_raw = &gGameData_0215;
    const u32 *tex_addrs = tex_addrs_raw;
    void *quad_pos_raw = &gBhConstFlt_0103;
    Vec3f *quad_pos = quad_pos_raw;
    s16 cull_x = (s16)(s32)(gBhConstFlt_0062 * BH_DESTR_CAM_CULL_SCALE);
    s16 cull_z = (s16)(s32)(gBhConstFlt_0064 * BH_DESTR_CAM_CULL_SCALE);
    s16 cam_yaw = (s16)(BH_DESTR_CAM_YAW_BASE - gBhState_0416);
    s32 i;

    for (i = 0; i < BH_DESTR_MAX_PARTICLES; i++) {
        BhDestrParticle *particle = &particles[i];

        if ((particle->scale != 0) &&
            (PlayerControl_020(particle->pos_x, particle->pos_z, cull_x, cull_z, cam_yaw) != 0) &&
            (particle->delay_timer == 0U)) {
            u8 type_id = particle->type_id;
            const BhDestrFxSpec *spec = &specs[type_id];

            if ((type_id != BH_DESTR_SLOT_NONE) || (particle->frame_idx != BH_DESTR_FRAME_NONE)) {
                BhDestr_EmitParticleTexState(spec, tex_addrs[type_id], particle->frame_idx);
            }

            quad_pos->x = (f32)particle->pos_x;
            quad_pos->y = (f32)particle->pos_y;
            quad_pos->z = (f32)particle->pos_z;
            gArenaWork_0357 = BhDestr_PtrToAddr(&particle->color_r);
            gBhConstFlt_0106 = (f32)particle->scale;
            gArenaWork_0358 = particle->alpha;

            switch (spec->render_mode) {
            case BH_DESTR_RENDER_BILLBOARD:
                DestructiblesAnd_006();
                break;
            case BH_DESTR_RENDER_FLAT:
                DestructiblesAnd_005();
                break;
            default:
                osSyncPrintf("Call to draw generic flat effect with unknown render type.\n");
                break;
            }
        }
    }
}

/* Spawns a generic flat effect particle of type 1 at the given world position. */
void DestructiblesAnd_027(s16 pos_x, s16 pos_y, s16 pos_z, u8 scale) {
    DestructiblesAnd_015(pos_x, pos_y, pos_z, BH_DESTR_FX_TYPE_1, (u16)scale);
}

/* Spawns a tinted smoke particle with custom scale velocity, vertical speed, fade rate, and RGB color. */
void DestructiblesAnd_028(
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s16 scale,
    s8 scale_vel,
    s8 vel_y,
    u8 lifetime_div,
    u8 alpha,
    u8 color_r,
    u8 color_g,
    u8 color_b
) {
    u8 slot = DestructiblesAnd_015(pos_x, pos_y, pos_z, BH_DESTR_FX_SMOKE_TINTED, (u16)scale);

    if (slot != BH_DESTR_SLOT_NONE) {
        void *particles_raw = &gArenaWork_0415;
        BhDestrParticle *particles = particles_raw;
        BhDestrParticle *particle = &particles[slot];

        particle->alpha = alpha;
        particle->alpha_decay = (s8)((s32)alpha / (s32)lifetime_div);
        particle->color_r = color_r;
        particle->color_g = color_g;
        particle->color_b = color_b;
        particle->scale_vel = scale_vel;
        particle->vel_y = vel_y;
    }
}

/* Spawns a type-2 smoke puff with randomized lifetime and clamped initial opacity. */
void DestructiblesAnd_029(s16 pos_x, s16 pos_y, s16 pos_z, s16 alpha_offset) {
    u8 slot = DestructiblesAnd_015(
        pos_x,
        pos_y,
        pos_z,
        BH_DESTR_FX_TYPE_2,
        (u16)((Core_Routine_037() % BH_DESTR_SMOKE_LIFE_MOD) + BH_DESTR_SMOKE_LIFE_MIN)
    );

    if (slot != BH_DESTR_SLOT_NONE) {
        void *particles_raw = &gArenaWork_0415;
        BhDestrParticle *particles = particles_raw;
        s16 alpha_clamped = (s16)(alpha_offset + BH_DESTR_SMOKE_ALPHA_BIAS);

        if (alpha_clamped > BH_DESTR_SMOKE_ALPHA_MAX) {
            alpha_clamped = BH_DESTR_SMOKE_ALPHA_MAX;
        }
        particles[slot].alpha = (u8)alpha_clamped;
    }
}

/* Emits an exhaust smoke puff behind the active vehicle based on its era exhaust table. */
void DestructiblesAnd_030(u16 scale_boost, u8 shade, s16 lateral_offset) {
    void *player_raw = BhDestr_AddrToPtr(gBhState_0019);
    const BhDestrPlayerView *player = player_raw;
    void *exhaust_raw = &gGameData_0198;
    const BhDestrExhaustEraTable *era_tables = exhaust_raw;
    const BhDestrExhaustSpec *spec = &era_tables[gBhState_0004 - 1].vehicles[player->vehicle_type];
    s16 fwd_dist = (s16)((s32)spec->fwd_offset * 2);
    s16 up_dist = (s16)((s32)spec->up_offset * 2);
    u8 puff_scale = (u8)((s32)spec->base_scale + ((s32)scale_boost / 4));
    s16 sin_yaw = sins(player->yaw);
    s16 cos_yaw = coss(player->yaw);
    f64 fwd_f = (f64)fwd_dist;
    f64 lat_f = (f64)lateral_offset;
    s16 rand_x = (s16)(Core_Routine_037() % BH_DESTR_EXHAUST_JITTER_MOD);
    s16 spawn_x = (s16)(s32)(
        (f64)rand_x +
        ((f64)player->pos_x + (((f64)(f32)cos_yaw / BH_DESTR_TRIG_SCALE) * fwd_f) +
         (((f64)(f32)sin_yaw / BH_DESTR_TRIG_SCALE) * lat_f)) -
        BH_DESTR_EXHAUST_JITTER_BIAS
    );
    s16 spawn_y = (s16)(player->pos_y + up_dist);
    s16 cos_yaw2 = coss(player->yaw);
    s16 sin_yaw2 = sins(player->yaw);
    s16 rand_z = (s16)(Core_Routine_037() % BH_DESTR_EXHAUST_JITTER_MOD);
    s16 spawn_z = (s16)(s32)(
        (f64)rand_z +
        (((f64)player->pos_z + (((f64)(f32)sin_yaw2 / BH_DESTR_TRIG_SCALE) * fwd_f)) -
         (((f64)(f32)cos_yaw2 / BH_DESTR_TRIG_SCALE) * lat_f)) -
        BH_DESTR_EXHAUST_JITTER_BIAS
    );
    u8 slot = DestructiblesAnd_015(spawn_x, spawn_y, spawn_z, BH_DESTR_FX_SMOKE_TINTED, (u16)puff_scale);

    if (slot != BH_DESTR_SLOT_NONE) {
        void *particles_raw = &gArenaWork_0415;
        BhDestrParticle *particles = particles_raw;
        BhDestrParticle *particle = &particles[slot];

        particle->alpha = (u8)(BH_DESTR_EXHAUST_ALPHA_BASE - ((s32)shade / 2));
        particle->color_r = shade;
        particle->color_g = shade;
        particle->color_b = shade;
        particle->scale_vel = (s8)((s32)puff_scale / 12);
        particle->vel_y = (s8)((s32)puff_scale / 8);
    }
}

/* Spawns a delayed expanding shockwave ring particle and returns its pool slot index. */
s32 DestructiblesAnd_031(s16 pos_x, s16 pos_y, s16 pos_z, s8 scale_vel, s8 delay) {
    u8 slot = DestructiblesAnd_015(pos_x, pos_y, pos_z, BH_DESTR_FX_TYPE_6, BH_DESTR_SPARK_LIFETIME);

    DestructiblesAnd_020(slot, delay);
    DestructiblesAnd_021(slot, scale_vel, 0);
    return (s32)slot;
}

/* Spawns a type-5 flat particle with the given scale and initial opacity. */
void DestructiblesAnd_032(s16 pos_x, s16 pos_y, s16 pos_z, u8 scale, u8 alpha) {
    u8 slot = DestructiblesAnd_015(pos_x, pos_y, pos_z, BH_DESTR_FX_TYPE_5, (u16)scale);

    DestructiblesAnd_019(slot, alpha);
}

/* Spawns a burst of type-4 spark/flash particles with staggered initial animation frames. */
void DestructiblesAnd_033(s16 pos_x, s16 pos_y, s16 pos_z, s32 alpha, u8 count) {
    u8 frame_idx = 0U;
    s32 i;

    for (i = 0; i < (s32)count; i++) {
        u8 slot = DestructiblesAnd_015(pos_x, pos_y, pos_z, BH_DESTR_FX_TYPE_4, 2U);

        DestructiblesAnd_019(slot, (u8)alpha);
        DestructiblesAnd_022((s32)slot, (s32)frame_idx);
        frame_idx = (u8)((frame_idx + BH_DESTR_SPARK_PHASE_STEP) & 0xFFU);
    }
}

/* Spawns a full explosion with fireball, water splashes, camera shake, shockwave rings, debris, and smoke. */
s16 DestructiblesAnd_034(s16 pos_x, s16 pos_y, s16 pos_z, u16 radius, u8 debris_count, void *palette_ptr) {
    s32 radius_clamped = (s32)radius;
    s32 fx_radius = (s32)radius;
    s16 cull_x = (s16)(s32)(gBhConstFlt_0062 * BH_DESTR_CAM_CULL_SCALE);
    s16 cull_z = (s16)(s32)(gBhConstFlt_0064 * BH_DESTR_CAM_CULL_SCALE);
    s32 cam_yaw = (s32)(BH_DESTR_CAM_YAW_BASE - gBhState_0416);
    s16 fireball_id;

    Core_Routine_037();
    if (PlayerControl_021(pos_x, pos_z, (u16)(radius * 2U), cull_x, cull_z, cam_yaw) == 0) {
        return BH_DESTR_EXPLOSION_NONE;
    }

    if (radius_clamped < BH_DESTR_RADIUS_MIN) {
        fx_radius = BH_DESTR_RADIUS_MIN;
        radius_clamped = BH_DESTR_RADIUS_MIN;
    }
    if (radius_clamped > BH_DESTR_RADIUS_MAX) {
        fx_radius = BH_DESTR_RADIUS_MAX;
    }

    if ((pos_y < (gArenaWork_0009 - BH_DESTR_WATER_DEPTH_OFFSET)) &&
        ((gBhState_0004 != BH_DESTR_WATER_SKIP_ERA) ||
         (gBhState_0051 != BH_DESTR_WATER_SKIP_MODE) ||
         (gBhState_0068 != BH_DESTR_WATER_SKIP_SUBMODE))) {
        void *alt_pal_raw = &gGameData_0209;
        const BhDestrRgb *alt_pal = alt_pal_raw;
        void *std_pal_raw = &gGameData_0208;
        const BhDestrRgb *std_pal = std_pal_raw;
        const BhDestrRgb *src_pal = (gBhState_0004 == BH_DESTR_WATER_ALT_ERA) ? alt_pal : std_pal;
        BhDestrRgb water_pal[BH_DESTR_FIRE_PAL_COLORS];
        s16 row;
        s16 col;
        s32 splash_count;
        s16 splash_i;

        for (row = 0; row < BH_DESTR_FIRE_PAL_COLORS; row++) {
            for (col = 0; col < BH_DESTR_RGB_CHANNELS; col++) {
                water_pal[row].ch[col] = src_pal[row].ch[col];
            }
        }

        fireball_id = HudAnd_015(pos_x, pos_y, pos_z, (u16)fx_radius, water_pal);
        splash_count = radius_clamped / 10;
        for (splash_i = 0; splash_i < splash_count; splash_i++) {
            s32 rand_x = (Core_Routine_037() & 0xFFFF) % radius_clamped;
            s32 rand_z = Core_Routine_037() % radius_clamped;
            s32 half_radius = radius_clamped >> 1;

            HudAnd_125(
                (s16)((rand_x + pos_x) - half_radius),
                pos_y,
                (s16)((rand_z + pos_z) - half_radius)
            );
        }
    } else {
        fireball_id = HudAnd_015(pos_x, pos_y, pos_z, (u16)fx_radius, palette_ptr);
    }

    if (fireball_id != BH_DESTR_EXPLOSION_NONE) {
        void *debris_raw = &gGameData_0203;
        const u32 *debris_models = debris_raw;
        u8 ring_slot;
        s32 i;

        if (radius_clamped >= BH_DESTR_QUAKE_TIER_3) {
            WaveAnd_046(pos_x, pos_y, pos_z, 8.0f);
        } else if (radius_clamped >= BH_DESTR_QUAKE_TIER_2) {
            WaveAnd_046(pos_x, pos_y, pos_z, 3.0f);
        } else if (radius_clamped >= BH_DESTR_QUAKE_TIER_1) {
            WaveAnd_046(pos_x, pos_y, pos_z, 2.0f);
        }

        if (radius_clamped >= BH_DESTR_RING_MIN_RADIUS) {
            s32 ring_vel = radius_clamped / 10;

            DestructiblesAnd_031(pos_x, pos_y, pos_z, (s8)(ring_vel + 20), 6);
            WaveAnd_059(BH_DESTR_SFX_RING, pos_x, pos_y, pos_z);
        }

        DestructiblesAnd_019(
            DestructiblesAnd_015(pos_x, pos_y, pos_z, BH_DESTR_FX_TYPE_7, (u16)(radius_clamped * 8)),
            0xB4U
        );
        ring_slot = DestructiblesAnd_015(pos_x, pos_y, pos_z, BH_DESTR_FX_TYPE_7, (u16)(radius_clamped * 6));
        DestructiblesAnd_019(ring_slot, 0x6EU);
        DestructiblesAnd_022((s32)ring_slot, 1);

        if (gArenaWork_0350 == 0U) {
            s32 flash_scale = (radius_clamped / 6) & 0xFFFF;

            if (flash_scale > BH_DESTR_FLASH_MAX_SIZE) {
                flash_scale = BH_DESTR_FLASH_MAX_SIZE;
            }
            HudAnd_011(
                pos_x,
                pos_y,
                pos_z,
                0,
                0x7F,
                0,
                (u8)fx_radius,
                0xB4U,
                (u8)flash_scale,
                6U,
                0xFFU,
                0xFFU,
                0xFFU
            );
        }

        if (radius_clamped < BH_DESTR_QUAKE_TIER_2) {
            WaveAnd_059(BH_DESTR_SFX_EXPLODE_SMALL, pos_x, pos_y, pos_z);
        } else if (radius_clamped >= BH_DESTR_SFX_TIER_3_MIN) {
            WaveAnd_059(BH_DESTR_SFX_EXPLODE_LARGE, pos_x, pos_y, pos_z);
        } else {
            WaveAnd_059(BH_DESTR_SFX_EXPLODE_MED, pos_x, pos_y, pos_z);
        }

        for (i = 0; i < (s32)debris_count; i++) {
            void *debris_dl = BhDestr_AddrToPtr(debris_models[Core_Routine_037() % BH_DESTR_DEBRIS_MODEL_COUNT]);

            HudAnd_018(
                pos_x,
                pos_y,
                pos_z,
                (s16)radius_clamped,
                fireball_id,
                (u16)fx_radius,
                debris_dl,
                0U
            );
        }

        if (radius_clamped < BH_DESTR_QUAKE_TIER_2) {
            DestructiblesAnd_028(
                pos_x,
                pos_y,
                pos_z,
                (s16)radius_clamped,
                (s8)(radius_clamped / 16),
                1,
                0x1EU,
                0xFAU,
                0x32U,
                0x32U,
                0x32U
            );
        } else {
            DestructiblesAnd_028(
                pos_x,
                pos_y,
                pos_z,
                (s16)radius_clamped,
                (s8)(radius_clamped / 16),
                1,
                0x3CU,
                0xFAU,
                0x32U,
                0x32U,
                0x32U
            );
        }
    }

    return fireball_id;
}

/* Spawns an explosion using a randomly combined two-part fireball color palette. */
void DestructiblesAnd_035(s16 pos_x, s16 pos_y, s16 pos_z, u16 radius, u8 debris_count) {
    void *primary_raw = &gGameData_0229;
    const BhDestrHalfPalette *primary_table = primary_raw;
    void *secondary_raw = &gGameData_0230;
    const BhDestrHalfPalette *secondary_table = secondary_raw;
    s16 primary_idx = (s16)(Core_Routine_037() % BH_DESTR_PAL_TABLE_COUNT);
    s16 secondary_idx = (s16)(Core_Routine_037() % BH_DESTR_PAL_TABLE_COUNT);
    BhDestrRgb palette[BH_DESTR_FIRE_PAL_COLORS];
    s16 row;
    s16 col;

    for (row = 0; row < BH_DESTR_FIRE_PAL_COLORS; row++) {
        for (col = 0; col < BH_DESTR_RGB_CHANNELS; col++) {
            if (row < BH_DESTR_PAL_SPLIT_ROW) {
                palette[row].ch[col] = primary_table[primary_idx].colors[row].ch[col];
            } else {
                palette[row].ch[col] = secondary_table[secondary_idx].colors[row - BH_DESTR_PAL_SPLIT_ROW].ch[col];
            }
        }
    }

    DestructiblesAnd_034(pos_x, pos_y, pos_z, radius, debris_count, palette);
}

/* Spawns an explosion with the ground light-flash effect temporarily suppressed. */
void DestructiblesAnd_036(s16 pos_x, s16 pos_y, s16 pos_z, s32 radius, u8 debris_count, void *palette_ptr) {
    gArenaWork_0350 = 1U;
    DestructiblesAnd_034(pos_x, pos_y, pos_z, (u16)radius, debris_count, palette_ptr);
    gArenaWork_0350 = 0U;
}
