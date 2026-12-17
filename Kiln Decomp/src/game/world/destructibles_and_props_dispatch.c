/* Weather precipitation (rain/snow) particle simulation and rendering, screen flash overlay, and 3D beam/laser dispatch. */
#include "game_api.h"
#include "world/destructibles_and_props_dispatch.h"

STATIC_ASSERT(sizeof(BhWeatherParticle) == 0x06, "BhWeatherParticle must be 6 bytes");
STATIC_ASSERT(sizeof(BhWeatherColor) == 0x03, "BhWeatherColor must be 3 bytes");
STATIC_ASSERT(sizeof(BhDestructGfxCmd) == 0x08, "BhDestructGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhDestructVtx) == 0x10, "BhDestructVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhBeamCamBasis) == 0x18, "BhBeamCamBasis must be 24 bytes");
STATIC_ASSERT(sizeof(BhBeamSlot) == 0x18, "BhBeamSlot must be 24 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *BhDestruct_AddrToPtr(u32 addr) {
    BhDestructAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without casts. */
static u32 BhDestruct_PtrToAddr(const void *ptr) {
    BhDestructAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base pointer to the 6-byte weather particle pool at gArenaWork_0361. */
static BhWeatherParticle *BhDestruct_GetWeatherParticles(void) {
    void *raw = &gArenaWork_0361;

    return raw;
}

/* Appends one 64-bit RSP/RDP display list command pair into gBhState_0023. */
static void BhDestruct_EmitGfx(u32 word0, u32 word1) {
    void *cmd_raw = BhDestruct_AddrToPtr(gBhState_0023);
    BhDestructGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhDestructGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Emits one 16-byte F3DEX beam vertex into the supplied vertex slot. */
static void BhDestruct_SetVtx(BhDestructVtx *vtx, s16 x, s16 y, s16 z, s16 s, s16 t, u8 r, u8 g, u8 b, u8 a) {
    vtx->x = x;
    vtx->y = y;
    vtx->z = z;
    vtx->flag = 0;
    vtx->s = s;
    vtx->t = t;
    vtx->r = r;
    vtx->g = g;
    vtx->b = b;
    vtx->a = a;
}

/* Steps one weather tint RGB channel toward its target by BH_WEATHER_COLOR_STEP. */
static void BhDestruct_StepColorChannel(u8 *cur, u8 target) {
    if ((target < *cur) && (*cur >= BH_WEATHER_COLOR_STEP)) {
        *cur = (u8)(*cur - BH_WEATHER_COLOR_STEP);
    } else if ((*cur < target) && (*cur < (BH_DESTRUCT_BYTE_MAX - BH_WEATHER_COLOR_STEP + 1U))) {
        *cur = (u8)(*cur + BH_WEATHER_COLOR_STEP);
    }
}

/* Assigns a new random vertical speed to a wrapped weather particle based on active era. */
static void BhDestruct_RandomizeWrappedSpeed(BhWeatherParticle *particle) {
    if (gBhState_0004 == BH_DESTRUCT_ERA_JAVA) {
        particle->speed = (u16)((Core_Routine_037() % BH_WEATHER_SPEED_JAVA_WRAP_MOD) + BH_WEATHER_SPEED_JAVA_BASE);
    } else if (gBhState_0004 == BH_DESTRUCT_ERA_SIBERIA) {
        particle->speed = (u16)((Core_Routine_037() % BH_WEATHER_SPEED_SIBERIA_MOD) + BH_WEATHER_SPEED_SIBERIA_BASE);
    }
}

/* Loads a 16x16 IA8 weather particle texture (rain streak or snowflake) into TMEM. */
static void BhDestruct_LoadWeatherTex16(u32 tex_phys) {
    BhDestruct_EmitGfx(BH_DISP_GFX_SETTIMG_IA8, tex_phys);
    BhDestruct_EmitGfx(BH_DISP_GFX_SETTILE_LOAD_IA8, BH_DISP_GFX_SETTILE_LOAD_IA8_W1);
    BhDestruct_EmitGfx(BH_DISP_GFX_LOADSYNC, 0U);
    BhDestruct_EmitGfx(BH_DISP_GFX_LOADBLOCK, BH_DISP_GFX_LOADBLOCK_16X16);
    BhDestruct_EmitGfx(BH_DISP_GFX_PIPESYNC, 0U);
    BhDestruct_EmitGfx(BH_DISP_GFX_SETTILE_DRAW_IA8, BH_DISP_GFX_SETTILE_DRAW_IA8_W1);
    BhDestruct_EmitGfx(BH_DISP_GFX_SETTILESIZE, BH_DISP_GFX_SETTILESIZE_16X16);
    BhDestruct_EmitGfx(BH_DISP_GFX_PIPESYNC, 0U);
}

/* Emits one textured weather particle rectangle using the current IA8 tile. */
static void BhDestruct_EmitWeatherRect(
    const BhWeatherParticle *particle,
    s32 rect_size,
    u32 s_shift_word,
    u32 dsdx_dtdy_word,
    u32 prim_rgba) {
    s32 px_x = (s32)particle->x >> BH_WEATHER_SUBPIXEL_SHIFT;
    s32 px_y = (s32)particle->y >> BH_WEATHER_SUBPIXEL_SHIFT;
    u32 xl = (u32)(((px_x + rect_size) * 4) & 0xFFF);
    u32 yl = (u32)(((px_y + rect_size) * 4) & 0xFFF);
    u32 xh = (u32)((px_x * 4) & 0xFFF);
    u32 yh = (u32)((px_y * 4) & 0xFFF);

    BhDestruct_EmitGfx(BH_DISP_GFX_SETPRIMCOLOR, prim_rgba);
    BhDestruct_EmitGfx(BH_DISP_GFX_PIPESYNC, 0U);
    BhDestruct_EmitGfx(BH_DISP_GFX_TEXRECT | (xl << 12) | yl, (xh << 12) | yh);
    BhDestruct_EmitGfx(BH_DISP_GFX_TEXRECT_RDPHALF1, s_shift_word);
    BhDestruct_EmitGfx(BH_DISP_GFX_TEXRECT_RDPHALF2, dsdx_dtdy_word);
    BhDestruct_EmitGfx(BH_DISP_GFX_PIPESYNC, 0U);
}

/* Converts a float channel to u8, matching N64 cvt.w.s negative overflow behavior. */
static u8 BhDestruct_FloatToByte(f32 val) {
    if (val < 0.0f) {
        return BH_DESTRUCT_BYTE_MAX;
    }
    return (u8)(u32)val;
}

/* Sets target active weather particle count from intensity, clamped to 200. */
void DestructiblesAnd_061(s32 intensity) {
    s32 count = intensity / BH_WEATHER_INTENSITY_DIV;

    gArenaWork_0398 = count;
    if (count >= (BH_WEATHER_MAX_PARTICLES + 1)) {
        gArenaWork_0398 = BH_WEATHER_MAX_PARTICLES;
    }
}

/* Initializes or respawns one weather particle slot at the top of the screen. */
void DestructiblesAnd_062(u8 particle_idx) {
    BhWeatherParticle *particles = BhDestruct_GetWeatherParticles();
    BhWeatherParticle *particle = &particles[particle_idx];

    particle->x = (s16)((Core_Routine_037() % gBhState_0308) * BH_WEATHER_SUBPIXEL_SCALE);
    particle->y = 0;
    if (gBhState_0004 == BH_DESTRUCT_ERA_JAVA) {
        particle->speed = (u16)((Core_Routine_037() % BH_WEATHER_SPEED_JAVA_SPAWN_MOD) + BH_WEATHER_SPEED_JAVA_BASE);
    } else if (gBhState_0004 == BH_DESTRUCT_ERA_SIBERIA) {
        particle->speed = (u16)((Core_Routine_037() % BH_WEATHER_SPEED_SIBERIA_MOD) + BH_WEATHER_SPEED_SIBERIA_BASE);
    }
}

/* Advances active rain/snow particles, wind drift, and smooth tint interpolation. */
void DestructiblesAnd_063(void) {
    BhWeatherParticle *particles = BhDestruct_GetWeatherParticles();
    void *cam_dir_raw = &gArenaWork_0352;
    const Vec3f *cam_dir = cam_dir_raw;
    void *target_color_raw = &gArenaWork_0363;
    const BhWeatherColor *target_color = target_color_raw;
    void *cur_color_raw = &gArenaWork_0369;
    BhWeatherColor *cur_color = cur_color_raw;
    s16 shrunk = 0;
    s32 idx = 0;

    if (gGameData_0236 == BH_WEATHER_SPAWN_INTERVAL) {
        if (gArenaWork_0072 < gArenaWork_0398) {
            DestructiblesAnd_062((u8)((u32)gArenaWork_0072 & BH_DESTRUCT_BYTE_MASK));
            gArenaWork_0072 += 1;
        }
        gGameData_0236 = 0U;
    } else {
        gGameData_0236 += 1U;
    }

    gArenaWork_0362 = (s8)(Core_Routine_035(cam_dir->z, cam_dir->x) / BH_WEATHER_WIND_ANGLE_DIV);
    if ((gArenaWork_0362 >= BH_WEATHER_WIND_OCTANT_POS) && (gArenaWork_0362 < BH_WEATHER_WIND_ZERO_LIMIT)) {
        gArenaWork_0362 = (s8)(BH_WEATHER_WIND_FOLD_MAX - gArenaWork_0362);
    } else if ((gArenaWork_0362 < BH_WEATHER_WIND_OCTANT_NEG) && (gArenaWork_0362 >= -BH_WEATHER_WIND_FOLD_MAX)) {
        gArenaWork_0362 = (s8)(-BH_WEATHER_WIND_FOLD_MAX - gArenaWork_0362);
    } else if ((gArenaWork_0362 == BH_WEATHER_WIND_ZERO_LIMIT) || (gArenaWork_0362 == -BH_WEATHER_WIND_ZERO_LIMIT)) {
        gArenaWork_0362 = 0;
    }

    BhDestruct_StepColorChannel(&cur_color->r, target_color->r);
    BhDestruct_StepColorChannel(&cur_color->g, target_color->g);
    BhDestruct_StepColorChannel(&cur_color->b, target_color->b);

    if (gArenaWork_0072 > 0) {
        s16 max_x = (s16)(gBhState_0308 * BH_WEATHER_SUBPIXEL_SCALE);
        s16 max_y = (s16)(gBhState_0309 * BH_WEATHER_SUBPIXEL_SCALE);

        do {
            BhWeatherParticle *particle = &particles[idx];
            u16 speed = particle->speed;
            s16 dx;

            if (gBhState_0004 == BH_DESTRUCT_ERA_SIBERIA) {
                u16 flutter_angle = (u16)(((u32)idx + gBhState_0017) << BH_WEATHER_FLUTTER_SHIFT);
                f64 flutter = ((f64)(f32)sins(flutter_angle) / BH_DESTRUCT_FIXED16_SCALE) *
                              (f64)((gArenaWork_0072 / BH_WEATHER_FLUTTER_COUNT_DIV) + BH_WEATHER_FLUTTER_BASE);
                f64 drift = (f64)((s32)(gArenaWork_0362 * (s32)speed * 2) >> 4);

                dx = (s16)(s32)(flutter + drift);
            } else {
                dx = (s16)((s32)((s32)speed * gArenaWork_0362 * 2) >> 4);
            }

            particle->y = (s16)(particle->y + (s16)speed);
            particle->x = (s16)(particle->x + dx);

            if (max_y < particle->y) {
                if ((gArenaWork_0398 < gArenaWork_0072) && (shrunk == 0)) {
                    gArenaWork_0072 -= 1;
                    shrunk = 1;
                    if (gArenaWork_0072 != idx) {
                        *particle = particles[gArenaWork_0072];
                        idx = (idx - 1) & (s32)BH_DESTRUCT_BYTE_MASK;
                    }
                } else {
                    DestructiblesAnd_062((u8)((u32)idx & BH_DESTRUCT_BYTE_MASK));
                }
            } else if (max_x < particle->x) {
                particle->x = 0;
                BhDestruct_RandomizeWrappedSpeed(particle);
            } else if (particle->x < 0) {
                particle->x = max_x;
                BhDestruct_RandomizeWrappedSpeed(particle);
            }

            idx = (idx + 1) & (s32)BH_DESTRUCT_BYTE_MASK;
        } while (idx < gArenaWork_0072);
    }
}

/* Emits shared RDP/RSP state commands for rendering screen-space rain and snow rectangles. */
void DestructiblesAnd_064(void) {
    BhDestruct_EmitGfx(BH_DISP_GFX_PIPESYNC, 0U);
    BhDestruct_EmitGfx(BH_DISP_GFX_CLR_GEOMMODE, 0xFFFFFFFFU);
    BhDestruct_EmitGfx(BH_DISP_GFX_SP_TEXTURE_ON, BH_DISP_GFX_SP_TEXTURE_SCALE);
    BhDestruct_EmitGfx(BH_DISP_GFX_SETOTHERMODE_H_0C, 0x00002000U);
    BhDestruct_EmitGfx(BH_DISP_GFX_SETOTHERMODE_H_06, 0U);
    BhDestruct_EmitGfx(BH_DISP_GFX_SETOTHERMODE_H_13, 0U);
    BhDestruct_EmitGfx(BH_DISP_GFX_SETOTHERMODE_L, 0x005041C8U);
    BhDestruct_EmitGfx(BH_DISP_GFX_SETOTHERMODE_H_0E, 0U);
    BhDestruct_EmitGfx(BH_DISP_GFX_SETCOMBINE_WEATHER_W0, BH_DISP_GFX_SETCOMBINE_WEATHER_W1);
}

/* Renders all active rain streak particles with wind-tilted texture selection. */
void DestructiblesAnd_065(void) {
    BhWeatherParticle *particles = BhDestruct_GetWeatherParticles();
    void *cur_color_raw = &gArenaWork_0369;
    const BhWeatherColor *cur_color = cur_color_raw;
    s32 tex_idx;
    u32 s_shift;
    u32 tex_phys;
    s32 idx;

    if (gArenaWork_0140 != 0) {
        return;
    }

    DestructiblesAnd_064();
    if (gArenaWork_0362 < 0) {
        tex_idx = -gArenaWork_0362;
        s_shift = BH_WEATHER_RAIN_FLIP_S;
    } else {
        tex_idx = gArenaWork_0362;
        s_shift = 0U;
    }

    tex_phys = BhDestruct_PtrToAddr(&gRspSegment_0069[tex_idx * BH_WEATHER_RAIN_TEX_STRIDE]) & BH_DESTRUCT_K0_PHYS_MASK;
    BhDestruct_LoadWeatherTex16(tex_phys);

    idx = 0;
    if (gArenaWork_0072 > 0) {
        do {
            u32 prim_rgba = ((u32)cur_color->r << 24) | ((u32)cur_color->g << 16) |
                            ((u32)cur_color->b << 8) | BH_WEATHER_RAIN_ALPHA;

            BhDestruct_EmitWeatherRect(
                &particles[idx],
                BH_WEATHER_RAIN_RECT_SIZE,
                s_shift << 16,
                0x04000400U,
                prim_rgba);
            idx = (idx + 1) & (s32)BH_DESTRUCT_BYTE_MASK;
        } while (idx < gArenaWork_0072);
    }
}

/* Renders all active snowflake particles scaled by fall speed. */
void DestructiblesAnd_066(void) {
    BhWeatherParticle *particles = BhDestruct_GetWeatherParticles();
    void *cur_color_raw = &gArenaWork_0369;
    const BhWeatherColor *cur_color = cur_color_raw;
    u32 tex_phys;
    s32 idx;

    if (gArenaWork_0140 != 0) {
        return;
    }

    DestructiblesAnd_064();
    tex_phys = BhDestruct_PtrToAddr(gRspSegment_0059) & BH_DESTRUCT_K0_PHYS_MASK;
    BhDestruct_LoadWeatherTex16(tex_phys);

    idx = 0;
    if (gArenaWork_0072 > 0) {
        do {
            const BhWeatherParticle *particle = &particles[idx];
            u32 prim_rgba = ((u32)cur_color->r << 24) | ((u32)cur_color->g << 16) |
                            ((u32)cur_color->b << 8) | BH_WEATHER_SNOW_ALPHA;
            u16 speed = particle->speed;
            s32 rect_size;
            s32 scale_num;
            s32 scale_shift;
            u32 dsdx;

            if ((s32)speed < BH_WEATHER_SNOW_THRESH_XS) {
                rect_size = 2;
                scale_num = 4;
                scale_shift = 0x0B;
            } else if ((s32)speed < BH_WEATHER_SNOW_THRESH_SM) {
                rect_size = 3;
                scale_num = 3;
                scale_shift = 0x0B;
            } else if ((s32)speed < BH_WEATHER_SNOW_THRESH_MD) {
                rect_size = 4;
                scale_num = 2;
                scale_shift = 0x0B;
            } else if ((s32)speed < BH_WEATHER_SNOW_THRESH_LG) {
                rect_size = 5;
                scale_num = 3;
                scale_shift = 0x0A;
            } else {
                rect_size = 8;
                scale_num = 1;
                scale_shift = 0x0B;
            }

            dsdx = (u32)(scale_num << scale_shift) & BH_DESTRUCT_HALFWORD_MASK;
            BhDestruct_EmitWeatherRect(particle, rect_size, 0U, (dsdx << 16) | dsdx, prim_rgba);
            idx += 1;
        } while (idx < gArenaWork_0072);
    }
}

/* Raises the pending full-screen white flash alpha if the requested value is brighter. */
void DestructiblesAnd_067(s32 alpha_raw) {
    u32 alpha = (u32)alpha_raw & BH_DESTRUCT_BYTE_MASK;

    if ((u32)(u8)gGameData_0005 < alpha) {
        gGameData_0005 = (s8)alpha;
    }
}

/* Draws the full-screen white flash overlay rectangle and clears the pending flash alpha. */
void DestructiblesAnd_068(void) {
    u32 rect_word0 = BH_DISP_GFX_FILLRECT |
                     (((u32)gBhState_0308 & BH_FLASH_VIEWPORT_COORD_MASK) << 14) |
                     (((u32)gBhState_0309 & BH_FLASH_VIEWPORT_COORD_MASK) << 2);

    BhDestruct_EmitGfx(BH_DISP_GFX_PIPESYNC, 0U);
    BhDestruct_EmitGfx(BH_DISP_GFX_CLR_GEOMMODE, 0x00010001U);
    BhDestruct_EmitGfx(BH_DISP_GFX_SETOTHERMODE_L, 0x005041C8U);
    BhDestruct_EmitGfx(BH_DISP_GFX_SETOTHERMODE_H_0E, 0U);
    BhDestruct_EmitGfx(BH_DISP_GFX_SETCOMBINE_SOLID_W0, BH_DISP_GFX_SETCOMBINE_SOLID_W1);
    BhDestruct_EmitGfx(BH_DISP_GFX_SETPRIMCOLOR, BH_FLASH_CLEAR_MASK | (u32)(u8)gGameData_0005);
    BhDestruct_EmitGfx(BH_DISP_GFX_PIPESYNC, 0U);
    BhDestruct_EmitGfx(rect_word0, 0U);
    gGameData_0005 = 0;
}

/* Emits cycling rainbow SetPrimColor and SetEnvColor commands for animated beams. */
void DestructiblesAnd_069(s32 phase_offset, s32 alpha_raw) {
    s32 tick_phase = (s32)(((gBhState_0017 * BH_FLASH_CYCLE_TICK_MUL) + (u32)phase_offset) & BH_DESTRUCT_HALFWORD_MASK);
    s32 cycle_step = tick_phase % BH_FLASH_CYCLE_PERIOD;
    u32 alpha = (u32)alpha_raw & BH_DESTRUCT_BYTE_MASK;

    if (cycle_step < BH_FLASH_PHASE_AB_END) {
        u32 c0 = (u32)(0xFA - tick_phase) & BH_DESTRUCT_BYTE_MASK;
        u32 c1 = (u32)(tick_phase + 0x96) & BH_DESTRUCT_BYTE_MASK;

        BhDestruct_EmitGfx(BH_DISP_GFX_SETPRIMCOLOR, (c0 << 24) | (c1 << 16) | (BH_FLASH_CHANNEL_MID << 8) | alpha);
        BhDestruct_EmitGfx(BH_DISP_GFX_SETENVCOLOR, (c1 << 24) | (BH_FLASH_CHANNEL_MID << 16) | (c0 << 8) | alpha);
    } else if (cycle_step < BH_FLASH_PHASE_BC_END) {
        u32 c0 = (u32)(0x15E - tick_phase) & BH_DESTRUCT_BYTE_MASK;
        u32 c1 = (u32)(tick_phase + 0x32) & BH_DESTRUCT_BYTE_MASK;

        BhDestruct_EmitGfx(BH_DISP_GFX_SETPRIMCOLOR, (BH_FLASH_CHANNEL_MID << 24) | (c0 << 16) | (c1 << 8) | alpha);
        BhDestruct_EmitGfx(BH_DISP_GFX_SETENVCOLOR, (c0 << 24) | (c1 << 16) | (BH_FLASH_CHANNEL_MID << 8) | alpha);
    } else {
        u32 c0 = (u32)(tick_phase - 0x32) & BH_DESTRUCT_BYTE_MASK;
        u32 c1 = (u32)(0x1C2 - tick_phase) & BH_DESTRUCT_BYTE_MASK;

        BhDestruct_EmitGfx(BH_DISP_GFX_SETPRIMCOLOR, (c0 << 24) | (BH_FLASH_CHANNEL_MID << 16) | (c1 << 8) | alpha);
        BhDestruct_EmitGfx(BH_DISP_GFX_SETENVCOLOR, (BH_FLASH_CHANNEL_MID << 24) | (c1 << 16) | (c0 << 8) | alpha);
    }
}

/* Builds a 6-vertex tapered ribbon quad and emits display list triangles for a 3D beam. */
void DestructiblesAnd_070(
    s16 start_x,
    s16 start_y,
    s16 start_z,
    s16 end_x,
    s16 end_y,
    s16 end_z,
    s32 alt_blend,
    s16 age,
    u8 beam_kind) {
    s16 yaw = Core_Routine_035((f32)(end_x - start_x), (f32)(end_z - start_z));
    s16 perp_yaw = (s16)(yaw + BH_BEAM_QUARTER_TURN);
    void *lifetime_raw = &gGameData_0201;
    const u8 *lifetime_table = lifetime_raw;
    u8 max_life = lifetime_table[beam_kind];
    f32 alpha_step = (f32)(0xFF / (s32)max_life);
    u8 core_r = 0U;
    u8 core_g = 0U;
    u8 core_b = 0U;
    u8 core_a = 0U;
    u8 outer_r = 0U;
    u8 outer_g = 0U;
    u8 outer_b = 0U;
    u8 outer_a = 0U;
    s16 beam_width = 0;
    s16 off_start_x;
    s16 off_start_z;
    s16 off_end_x;
    s16 off_end_z;
    void *vtx_raw;
    BhDestructVtx *vtx;
    u32 vtx_phys;

    switch (beam_kind) {
    case BH_BEAM_STYLE_0:
        if (age == (s16)max_life) {
            core_r = 0xFAU;
            core_g = 0x50U;
            core_b = 0x64U;
            core_a = 0xFFU;
            outer_r = 0xFFU;
            outer_g = 0xFFU;
            outer_b = 0U;
        } else {
            core_r = 0x96U;
            core_g = 0U;
            core_b = 0U;
            core_a = (u8)((s32)BhDestruct_FloatToByte((f32)age * alpha_step) >> 1);
            outer_r = 0x96U;
            outer_g = 0U;
            outer_b = 0U;
        }
        outer_a = 0U;
        beam_width = 0x0C;
        break;

    case BH_BEAM_STYLE_1:
        if (age == (s16)max_life) {
            core_r = 0xFFU;
            core_g = 0x96U;
            core_a = 0xFFU;
            outer_r = 0xFFU;
            outer_g = 0x96U;
            outer_a = 0x32U;
        } else {
            core_r = 0x96U;
            core_g = 0U;
            core_a = (u8)((s32)BhDestruct_FloatToByte((f32)age * alpha_step) >> 1);
            outer_r = 0x96U;
            outer_g = 0U;
            outer_a = 0U;
        }
        core_b = 0U;
        outer_b = 0U;
        beam_width = 0x0A;
        break;

    case BH_BEAM_STYLE_2:
        if (age >= ((s16)max_life - 1)) {
            WaveAnd_046(end_x, end_y, end_z, BH_BEAM_WAVE_SCALE);
            core_r = 0xFFU;
            core_g = 0xFFU;
            core_b = 0x78U;
            core_a = 0xFFU;
            outer_r = 0xFFU;
            outer_g = 0x64U;
            outer_b = 0x64U;
            outer_a = 0x32U;
        } else {
            core_r = 0xAAU;
            core_g = 0xAAU;
            core_b = 0x64U;
            core_a = (u8)((s32)BhDestruct_FloatToByte((f32)age * alpha_step) >> 1);
            outer_r = 0xFFU;
            outer_g = 0xFFU;
            outer_b = 0xFFU;
            outer_a = 0U;
        }
        beam_width = 0x1E;
        break;

    case BH_BEAM_STYLE_3:
        core_r = 0xFFU;
        core_g = 0xFFU;
        core_b = 0x78U;
        core_a = 0xFFU;
        outer_r = 0xFFU;
        outer_g = 0x64U;
        outer_b = 0x64U;
        outer_a = 0x32U;
        beam_width = 0x0F;
        break;

    case BH_BEAM_STYLE_4: {
        s32 half_life = (s32)max_life >> 1;
        s16 rem = (s16)(half_life - (s32)age);

        core_r = 0xFFU;
        outer_r = 0xFFU;
        outer_g = 0xFFU;
        if (half_life < (s32)age) {
            core_g = 0xFFU;
            core_a = 0x46U;
        } else {
            s32 fade_a = 0x46 - (((s32)rem * 0x46) / half_life);

            core_g = BhDestruct_FloatToByte(BH_BEAM_FLOAT_MAX_CHANNEL - ((f32)rem * alpha_step * 2.0f));
            core_a = (fade_a < 0) ? 0U : (u8)fade_a;
        }
        core_b = 0U;
        outer_b = 0U;
        outer_a = 0U;
        beam_width = 0x14;
        break;
    }

    case BH_BEAM_STYLE_5:
        core_r = 0xFFU;
        outer_r = 0xFFU;
        outer_g = 0x64U;
        if (age == (s16)max_life) {
            core_g = 0xFFU;
            core_b = 0x78U;
            core_a = 0xFFU;
            outer_a = 0x32U;
        } else {
            core_g = BhDestruct_FloatToByte(BH_BEAM_FLOAT_MAX_CHANNEL - ((f32)(s16)((s32)max_life - (s32)age) * alpha_step));
            core_b = 0U;
            core_a = (u8)((s32)BhDestruct_FloatToByte((f32)age * alpha_step) >> 1);
            outer_a = 0U;
        }
        outer_b = 0x64U;
        beam_width = 0x0A;
        break;

    case BH_BEAM_STYLE_6:
        if (age == (s16)max_life) {
            core_r = 0xDCU;
            core_g = 0x8CU;
            core_b = 0U;
            core_a = 0xFFU;
            outer_r = 0xDCU;
            outer_g = 0x8CU;
            outer_b = 0U;
            outer_a = 0xFFU;
        } else {
            f32 life_f = (f32)max_life;
            f32 rem_f = (f32)(s16)((s32)max_life - (s32)age);
            f32 r_val = ((35.0f / life_f) * rem_f * 3.0f) + 220.0f;
            f32 g_val = ((115.0f / life_f) * rem_f * 3.0f) + 140.0f;
            f32 b_val = rem_f * alpha_step * 3.0f;

            core_r = BhDestruct_FloatToByte((r_val > BH_BEAM_FLOAT_MAX_CHANNEL) ? BH_BEAM_FLOAT_MAX_CHANNEL : r_val);
            core_g = BhDestruct_FloatToByte((g_val > BH_BEAM_FLOAT_MAX_CHANNEL) ? BH_BEAM_FLOAT_MAX_CHANNEL : g_val);
            core_b = BhDestruct_FloatToByte((b_val > BH_BEAM_FLOAT_MAX_CHANNEL) ? BH_BEAM_FLOAT_MAX_CHANNEL : b_val);
            core_a = (u8)((s32)BhDestruct_FloatToByte((f32)age * alpha_step) >> 1);
            outer_r = core_r;
            outer_g = core_g;
            outer_b = core_b;
            outer_a = 0U;
        }
        beam_width = 0x0C;
        break;

    default:
        break;
    }

    if (beam_kind == BH_BEAM_STYLE_3) {
        void *basis_raw = &gArenaWork_0344;
        const BhBeamCamBasis *basis = basis_raw;
        f32 scale = (f32)(((s32)max_life - (s32)age) + (s32)beam_width);

        off_start_x = (s16)(s32)(scale * basis->axis_a.x);
        off_start_z = (s16)(s32)(scale * basis->axis_a.z);
        off_end_x = (s16)(s32)(scale * basis->axis_b.x);
        off_end_z = (s16)(s32)(scale * basis->axis_b.z);
    } else {
        u16 beam_angle = (u16)perp_yaw;
        f64 half_width = (f64)((s32)beam_width + (s32)max_life - (s32)age);

        off_start_x = (s16)(s32)(((f64)(f32)coss(beam_angle) / BH_DESTRUCT_FIXED16_SCALE) * half_width);
        off_start_z = (s16)(s32)(((f64)(f32)sins(beam_angle) / BH_DESTRUCT_FIXED16_SCALE) * half_width);
        off_end_x = (s16)(s32)(((f64)(f32)coss(beam_angle) / BH_DESTRUCT_FIXED16_SCALE) * half_width);
        off_end_z = (s16)(s32)(((f64)(f32)sins(beam_angle) / BH_DESTRUCT_FIXED16_SCALE) * half_width);
    }

    vtx_raw = BhDestruct_AddrToPtr(gBhState_0040);
    vtx = vtx_raw;
    gBhState_0040 += BH_BEAM_VTX_BYTE_STRIDE;

    BhDestruct_SetVtx(&vtx[0], start_x, start_y, start_z, BH_BEAM_TC_MIN, BH_BEAM_TC_MIN, core_r, core_g, core_b, core_a);
    BhDestruct_SetVtx(&vtx[1], end_x, end_y, end_z, BH_BEAM_TC_S_MAX, BH_BEAM_TC_MIN, core_r, core_g, core_b, core_a);
    BhDestruct_SetVtx(&vtx[2], (s16)(start_x + off_start_x), start_y, (s16)(start_z + off_start_z), BH_BEAM_TC_MIN, BH_BEAM_TC_T_OUTER, outer_r, outer_g, outer_b, outer_a);
    BhDestruct_SetVtx(&vtx[3], (s16)(start_x - off_start_x), start_y, (s16)(start_z - off_start_z), BH_BEAM_TC_MIN, BH_BEAM_TC_T_OUTER, outer_r, outer_g, outer_b, outer_a);
    BhDestruct_SetVtx(&vtx[4], (s16)(end_x + off_end_x), end_y, (s16)(end_z + off_end_z), BH_BEAM_TC_S_MAX, BH_BEAM_TC_T_OUTER, outer_r, outer_g, outer_b, outer_a);
    BhDestruct_SetVtx(&vtx[5], (s16)(end_x - off_end_x), end_y, (s16)(end_z - off_end_z), BH_BEAM_TC_S_MAX, BH_BEAM_TC_T_OUTER, outer_r, outer_g, outer_b, outer_a);

    vtx_phys = (gBhState_0040 - BH_BEAM_VTX_BYTE_STRIDE) & BH_DESTRUCT_K0_PHYS_MASK;

    BhDestruct_EmitGfx(BH_DISP_GFX_PIPESYNC, 0U);
    BhDestruct_EmitGfx(BH_DISP_GFX_SP_TEXTURE_OFF, BH_DISP_GFX_SP_TEXTURE_SCALE);
    BhDestruct_EmitGfx(BH_DISP_GFX_SETCOMBINE_BEAM_W0, BH_DISP_GFX_SETCOMBINE_BEAM_W1);
    BhDestruct_EmitGfx(BH_DISP_GFX_SETOTHERMODE_L, 0x005049D8U);
    BhDestruct_EmitGfx(BH_DISP_GFX_CLR_GEOMMODE, 0x00020000U);
    BhDestruct_EmitGfx(BH_DISP_GFX_SET_GEOMMODE, 0x00000200U);
    BhDestruct_EmitGfx(BH_DISP_GFX_PIPESYNC, 0U);
    BhDestruct_EmitGfx(BH_DISP_GFX_VTX_6, vtx_phys);
    BhDestruct_EmitGfx(BH_DISP_GFX_TRI2_A, BH_DISP_GFX_TRI2_A_W1);
    BhDestruct_EmitGfx(BH_DISP_GFX_TRI2_B, BH_DISP_GFX_TRI2_B_W1);

    if (alt_blend != 0) {
        BhDestruct_EmitGfx(BH_DISP_GFX_PIPESYNC, 0U);
        BhDestruct_EmitGfx(BH_DISP_GFX_SP_TEXTURE_OFF, BH_DISP_GFX_SP_TEXTURE_SCALE);
        BhDestruct_EmitGfx(BH_DISP_GFX_SETCOMBINE_BEAM_W0, BH_DISP_GFX_SETCOMBINE_BEAM_W1);
        BhDestruct_EmitGfx(BH_DISP_GFX_SETOTHERMODE_L, 0x00552078U);
    }
}

/* Full two-argument implementation of DestructiblesAnd_071 (bh_prototypes.h declares 1-arg u8). */
static void BhDestruct_RenderTargetedBeamImpl(void *target_ptr, u8 beam_age) {
    s16 *target_words = target_ptr;
    s32 origin_x = 0;
    s32 origin_y = 0;
    s32 origin_z = 0;
    s32 hit_x;
    s32 hit_y;
    s32 hit_z;
    /* Original binary reads three uninitialized stack color bytes before gRspSegment_0102. */
    u8 orb_r = 0U;
    u8 orb_g = 0U;
    u8 orb_b = 0U;
    s16 mtx_pos[3];
    void *mtx_raw;
    s32 *mtx_ptr;

    WeaponsAnd_071(target_words, 0, &origin_x, &origin_y, &origin_z);
    hit_x = origin_x;
    hit_y = 0;
    hit_z = origin_z;
    WeaponsAnd_062(
        (s16)origin_x,
        (s16)origin_y,
        (s16)origin_z,
        &hit_x,
        &hit_y,
        &hit_z,
        BH_BEAM_RAY_DIST,
        BH_BEAM_RAY_STEPS);

    if (TerrainCollision_117(
            (s8)(hit_x >> BH_BEAM_TERRAIN_TILE_SHIFT),
            (s8)(hit_z >> BH_BEAM_TERRAIN_TILE_SHIFT),
            BH_BEAM_TERRAIN_MASK) != 0) {
        if ((gBhState_0017 & BH_BEAM_TICK_MASK_7) == 0U) {
            DestructiblesAnd_053((s16)hit_x, (s16)hit_z, BH_BEAM_SMOKE_RADIUS);
            DestructiblesAnd_028(
                (s16)hit_x,
                (s16)hit_y,
                (s16)hit_z,
                0x32,
                0x0A,
                8,
                0x1EU,
                BH_BEAM_SMOKE_RADIUS,
                0xC8U,
                0xC8U,
                0xFFU);
        }
    } else {
        u32 tick = gBhState_0017;

        if ((tick & BH_BEAM_TICK_MASK_7) == 0U) {
            DestructiblesAnd_028(
                (s16)hit_x,
                (s16)hit_y,
                (s16)hit_z,
                0x32,
                0x0A,
                0,
                0x1EU,
                BH_BEAM_SMOKE_RADIUS,
                0x88U,
                0x67U,
                0x11U);
        }
        if ((tick & BH_BEAM_TICK_MASK_1) == 0U) {
            HudAnd_011(
                (s16)hit_x,
                (s16)hit_y,
                (s16)hit_z,
                0,
                0x7F,
                0,
                0x32U,
                0xFFU,
                0x28U,
                0x0AU,
                0x6AU,
                0x53U,
                0U);
        }
    }

    DestructiblesAnd_070(
        (s16)origin_x,
        (s16)origin_y,
        (s16)origin_z,
        (s16)hit_x,
        (s16)hit_y,
        (s16)hit_z,
        0,
        (s16)beam_age,
        BH_BEAM_STYLE_3);

    BhDestruct_EmitGfx(BH_DISP_GFX_SETCOMBINE_SOLID_W0, BH_DISP_GFX_SETCOMBINE_SOLID_W1);
    BhDestruct_EmitGfx(
        BH_DISP_GFX_SETPRIMCOLOR,
        ((u32)orb_r << 24) | ((u32)orb_g << 16) | ((u32)orb_b << 8) | BH_DESTRUCT_BYTE_MAX);

    mtx_pos[0] = (s16)origin_x;
    mtx_pos[1] = (s16)origin_y;
    mtx_pos[2] = (s16)origin_z;
    mtx_raw = BhDestruct_AddrToPtr((u32)gBhState_0024);
    mtx_ptr = mtx_raw;
    Render_Routine_003(mtx_pos, NULL, NULL, mtx_ptr);

    BhDestruct_EmitGfx(BH_DISP_GFX_MTX, (u32)gBhState_0024 & BH_DESTRUCT_K0_PHYS_MASK);
    gBhState_0024 += BH_BEAM_MTX_STRIDE;
    BhDestruct_EmitGfx(BH_DISP_GFX_DL, BhDestruct_PtrToAddr(gRspSegment_0102));
    BhDestruct_EmitGfx(BH_DISP_GFX_POPMTX, 0U);
}

/* Matches 1-arg signature in bh_prototypes.h; DestructiblesAnd_072 invokes BhDestruct_RenderTargetedBeamImpl. */
void DestructiblesAnd_071(u8 beam_age) {
    BhDestruct_RenderTargetedBeamImpl(NULL, beam_age);
}

/* Sets beam rendering pipeline state and dispatches all 64 active beam slots in gArenaWork_0340. */
void DestructiblesAnd_072(void) {
    void *slots_raw = &gArenaWork_0340;
    const BhBeamSlot *slots = slots_raw;
    s32 i;

    BhDestruct_EmitGfx(BH_DISP_GFX_PIPESYNC, 0U);
    BhDestruct_EmitGfx(BH_DISP_GFX_SP_TEXTURE_OFF, BH_DISP_GFX_SP_TEXTURE_SCALE);
    BhDestruct_EmitGfx(BH_DISP_GFX_SETOTHERMODE_L, 0x00552078U);
    BhDestruct_EmitGfx(BH_DISP_GFX_SET_GEOMMODE, 0x00000005U);
    BhDestruct_EmitGfx(BH_DISP_GFX_CLR_GEOMMODE, 0x00033000U);
    BhDestruct_EmitGfx(BH_DISP_GFX_SETCOMBINE_BEAM_W0, BH_DISP_GFX_SETCOMBINE_BEAM_W1);

    for (i = 0; i < BH_BEAM_SLOT_COUNT; i++) {
        const BhBeamSlot *slot = &slots[i];

        if (slot->kind == BH_BEAM_SLOT_SEGMENT) {
            DestructiblesAnd_070(
                slot->start_x,
                slot->start_y,
                slot->mid.seg.start_z,
                slot->mid.seg.end_x,
                slot->end_y,
                slot->end_z,
                slot->alt_blend,
                slot->age,
                slot->beam_kind);
        } else if (slot->kind == BH_BEAM_SLOT_TARGETED) {
            BhDestruct_RenderTargetedBeamImpl(
                BhDestruct_AddrToPtr(slot->mid.target_ptr),
                (u8)((u32)slot->age & BH_DESTRUCT_BYTE_MASK));
        }
    }

    BhDestruct_EmitGfx(BH_DISP_GFX_SP_TEXTURE_ON, BH_DISP_GFX_SP_TEXTURE_SCALE);
    BhDestruct_EmitGfx(BH_DISP_GFX_SET_GEOMMODE, 0x00020000U);
}
