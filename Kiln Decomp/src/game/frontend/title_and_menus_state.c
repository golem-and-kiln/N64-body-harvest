/* Frontend 3D menu lighting interpolation, fullscreen color fade, and articulated model display-list rendering. */
#include "game_api.h"
#include "frontend/title_and_menus_state.h"

STATIC_ASSERT(sizeof(BhFeMenuGfxCmd) == 8, "BhFeMenuGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhFeMenuRgb) == 3, "BhFeMenuRgb must be 3 bytes");
STATIC_ASSERT(sizeof(BhFeAmbientLight) == 8, "BhFeAmbientLight must be 8 bytes");
STATIC_ASSERT(sizeof(BhFeDirLight) == 0x10, "BhFeDirLight must be 0x10 bytes");
STATIC_ASSERT(offsetof(BhFeDirLight, dir) == 0x08, "BhFeDirLight.dir must be at 0x08");
STATIC_ASSERT(sizeof(BhFeLightsBuffer) == 0x78, "BhFeLightsBuffer must be 0x78 bytes");
STATIC_ASSERT(sizeof(BhFeLightKeyframe) == 0x0C, "BhFeLightKeyframe must be 0x0C bytes");
STATIC_ASSERT(offsetof(BhFeLightKeyframe, duration) == 0x08, "BhFeLightKeyframe.duration must be at 0x08");
STATIC_ASSERT(sizeof(BhFeLightTrack) == 0x0C, "BhFeLightTrack must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhFeMenuLight) == 0x1C, "BhFeMenuLight must be 0x1C bytes");
STATIC_ASSERT(offsetof(BhFeMenuLight, enabled) == 0x18, "BhFeMenuLight.enabled must be at 0x18");
STATIC_ASSERT(sizeof(BhFeMenuAnimPart) == 0x40, "BhFeMenuAnimPart must be 0x40 bytes");
STATIC_ASSERT(sizeof(BhFeMenuModel) == 0x2C, "BhFeMenuModel must be 0x2C bytes");
STATIC_ASSERT(offsetof(BhFeMenuModel, flags) == 0x20, "BhFeMenuModel.flags must be at 0x20");

/* Resolves a 32-bit guest/display-list address to a host pointer without casts. */
static void *Fe_ResolveGuestAddr(u32 addr) {
    BhFeMenuAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest address word without casts. */
static u32 Fe_ToGuestAddr(void *ptr) {
    BhFeMenuAddrConv conv = { 0 };

    conv.ptr = ptr;
    return conv.u32_val;
}

/* Appends one 64-bit RSP/RDP command pair to the active display list cursor. */
static void Fe_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = Fe_ResolveGuestAddr(gBhState_0023);
    BhFeMenuGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhFeMenuGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Steps a single 8-bit fade color channel toward its target value by step. */
static u8 Fe_StepFadeChannel(u8 current, u8 target, s32 step) {
    if (current == target) {
        return current;
    }
    if ((s32)target < (s32)current) {
        s32 next = (s16)current - step;

        return (next < (s32)target) ? target : (u8)next;
    } else {
        s32 next = (s16)current + step;

        return ((s32)target < next) ? target : (u8)next;
    }
}

/* Resets the pitch and yaw angles of a frontend light slot to zero. */
void Fe_Task_086(void *light_ptr) {
    BhFeMenuLight *light = light_ptr;

    light->rot_y = 0;
    light->rot_x = 0;
}

/* Computes the signed F3DEX directional light vector from a light slot's pitch and yaw. */
void Fe_Task_087(void *light_ptr, void *dir_light_ptr) {
    const BhFeMenuLight *light = light_ptr;
    BhFeDirLight *dir_light = dir_light_ptr;
    f32 yaw_rad = (f32)(((f64)(f32)light->rot_y * BH_FE_MENU_TWO_PI_D) / BH_FE_MENU_DEG_FULL_D);
    f32 pitch_rad = (f32)(((f64)(f32)light->rot_x * BH_FE_MENU_TWO_PI_D) / BH_FE_MENU_DEG_FULL_D);
    f32 cos_yaw = cosf(yaw_rad);
    f32 sin_yaw = sinf(yaw_rad);
    f32 cos_pitch = cosf(pitch_rad);
    f32 sin_pitch = sinf(pitch_rad);
    f32 horiz_proj = (0.0f * cos_pitch) + (1.0f * sin_pitch);

    dir_light->dir[0] = (s8)(s32)(-((horiz_proj * cos_yaw) + (0.0f * sin_yaw)) * BH_FE_MENU_LIGHT_DIR_SCALE);
    dir_light->dir[1] = (s8)(s32)(-((0.0f * sin_pitch) - (1.0f * cos_pitch)) * BH_FE_MENU_LIGHT_DIR_SCALE);
    dir_light->dir[2] = (s8)(s32)(-((horiz_proj * sin_yaw) - (0.0f * cos_yaw)) * BH_FE_MENU_LIGHT_DIR_SCALE);
}

/* Updates active menu lights and emits F3DEX directional, ambient, and NUMLIGHT commands. */
void Fe_Task_088(s32 update_anims) {
    void *amb_color_raw = &gFeData_0225;
    BhFeMenuRgb *amb_color = amb_color_raw;
    void *lights_buf_raw = &gFeData_0227;
    BhFeLightsBuffer *lights_buf = lights_buf_raw;
    void *amb_light_raw = &gFeData_0236;
    BhFeMenuLight *amb_light = amb_light_raw;
    void *num_lut_raw = &gFeData_0054;
    const u32 *num_lights_lut = num_lut_raw;
    s32 active_count = 0;
    s32 light_cmd_count;
    s32 idx = 0;

    if ((s32)gFeData_0226 > 0) {
        do {
            void *src_lights_raw = Fe_ResolveGuestAddr(gFeData_0211);
            BhFeMenuLight *src_lights = src_lights_raw;
            BhFeMenuLight *src = &src_lights[idx];

            if (src->enabled != 0) {
                BhFeDirLight *dst;

                if (update_anims != 0) {
                    Fe_Task_089(src);
                    src_lights_raw = Fe_ResolveGuestAddr(gFeData_0211);
                    src_lights = src_lights_raw;
                }
                dst = &lights_buf->lights[active_count];
                Fe_Task_087(&src_lights[idx], dst);
                src_lights_raw = Fe_ResolveGuestAddr(gFeData_0211);
                src_lights = src_lights_raw;
                src = &src_lights[idx];

                active_count = (active_count + 1) & 0xFF;
                dst->col[0] = src->r;
                dst->colc[0] = src->r;
                dst->col[1] = src->g;
                dst->colc[1] = src->g;
                dst->col[2] = src->b;
                dst->colc[2] = src->b;
            }
            idx = (idx + 1) & 0xFF;
        } while (idx < (s32)gFeData_0226);
        idx = 0;
    }

    if (update_anims != 0) {
        Fe_Task_089(amb_light);
        amb_color->r = amb_light->r;
        amb_color->g = amb_light->g;
        amb_color->b = amb_light->b;
    }

    light_cmd_count = active_count;
    lights_buf->ambient.col[0] = amb_color->r;
    lights_buf->ambient.colc[0] = amb_color->r;
    lights_buf->ambient.col[1] = amb_color->g;
    lights_buf->ambient.colc[1] = amb_color->g;
    lights_buf->ambient.col[2] = amb_color->b;
    lights_buf->ambient.colc[2] = amb_color->b;

    /* F3DEX requires at least one directional light slot before the ambient entry. */
    if (active_count == 0) {
        BhFeDirLight *fallback = &lights_buf->lights[0];

        light_cmd_count = 1;
        fallback->col[0] = 0U;
        fallback->colc[0] = 0U;
        fallback->col[1] = 0U;
        fallback->colc[1] = 0U;
        fallback->col[2] = 0U;
        fallback->colc[2] = 0U;
        fallback->dir[0] = 0;
        fallback->dir[1] = 0;
        fallback->dir[2] = 0;
        active_count = light_cmd_count;
    }

    if (light_cmd_count > 0) {
        s32 cmd_idx = 0;

        do {
            u32 slot_offset = ((((u32)cmd_idx * 2U) + BH_FE_MENU_GFX_SP_LIGHT_SLOT_BASE) & 0xFFU) << 16;

            Fe_EmitGfxCmd(
                slot_offset | BH_FE_MENU_GFX_SP_MOVEMEM_LIGHT_CMD,
                Fe_ToGuestAddr(&lights_buf->lights[idx])
            );
            cmd_idx = (idx + 1) & 0xFF;
            idx = cmd_idx;
        } while (cmd_idx < light_cmd_count);
    }

    Fe_EmitGfxCmd(
        (((((u32)light_cmd_count * 2U) + BH_FE_MENU_GFX_SP_LIGHT_SLOT_BASE) & 0xFFU) << 16) |
        BH_FE_MENU_GFX_SP_MOVEMEM_LIGHT_CMD,
        Fe_ToGuestAddr(&lights_buf->ambient)
    );
    Fe_EmitGfxCmd(
        BH_FE_MENU_GFX_MOVEWORD_NUMLIGHT,
        (num_lights_lut[active_count] << 5) + BH_FE_MENU_GFX_NUMLIGHT_ADDR_BASE
    );
}

/* Advances keyframe interpolation for a frontend directional or ambient light slot. */
void Fe_Task_089(void *light_ptr) {
    BhFeMenuLight *light = light_ptr;
    void *track_raw;
    const BhFeLightTrack *track;
    void *kf_raw;
    const BhFeLightKeyframe *kf;

    if (light->track_addr == 0U) {
        return;
    }

    track_raw = Fe_ResolveGuestAddr(light->track_addr);
    track = track_raw;
    kf_raw = Fe_ResolveGuestAddr(light->keyframe_addr);
    kf = kf_raw;

    if (light->ticks_remaining <= 0) {
        s32 next_index = light->keyframe_index + 1;

        light->rot_y = kf->rot_y;
        light->keyframe_index = next_index;
        light->rot_x = kf->rot_x;

        if (next_index == track->keyframe_count) {
            light->track_addr = 0U;
        } else {
            void *kfs_raw = Fe_ResolveGuestAddr(track->keyframes_addr);
            BhFeLightKeyframe *kfs = kfs_raw;
            BhFeLightKeyframe *next_kf = &kfs[next_index];

            light->keyframe_addr = Fe_ToGuestAddr(next_kf);
            light->ticks_remaining = next_kf->duration;
        }
    } else {
        f32 step = 1.0f / (f32)(kf->duration - (kf->duration - light->ticks_remaining));

        light->rot_y = (s16)(s32)((f32)light->rot_y + ((f32)(kf->rot_y - light->rot_y) * step));
        light->rot_x = (s16)(s32)((f32)light->rot_x + ((f32)(kf->rot_x - light->rot_x) * step));
        light->r = (u8)(u32)((f32)light->r + ((f32)((s32)kf->r - (s32)light->r) * step));
        light->g = (u8)(u32)((f32)light->g + ((f32)((s32)kf->g - (s32)light->g) * step));
        light->b = (u8)(u32)((f32)light->b + ((f32)((s32)kf->b - (s32)light->b) * step));
    }

    light->ticks_remaining -= 1;
}

/* Binds a lighting keyframe track to a frontend light slot and initializes playback. */
void Fe_Task_090(void *light_ptr, void *track_ptr) {
    BhFeMenuLight *light = light_ptr;
    BhFeLightTrack *track = track_ptr;

    light->keyframe_index = 0;
    if (track->keyframes_addr != 0U) {
        void *kf_raw = Fe_ResolveGuestAddr(track->keyframes_addr);
        const BhFeLightKeyframe *kf = kf_raw;

        light->track_addr = Fe_ToGuestAddr(track);
        light->keyframe_addr = track->keyframes_addr;
        light->ticks_remaining = kf->duration;
        return;
    }
    light->track_addr = 0U;
}

/* Initializes the fullscreen fade alpha for fade-in (0xFF) or fade-out (0x00). */
void Fe_Task_091(s32 fade_mode) {
    if ((fade_mode & 0xFF) == BH_FE_MENU_FADE_IN) {
        gFeData_0202 = BH_FE_MENU_FADE_ALPHA_MAX;
        return;
    }
    gFeData_0202 = 0U;
}

/* Advances the fullscreen fade alpha and target RGB tint, then emits a fullscreen fillrect. */
void Fe_Task_092(void) {
    void *cur_rgb_raw = &gFeData_0228;
    BhFeMenuRgb *cur_rgb = cur_rgb_raw;
    void *target_rgb_raw = &gFeData_0229;
    const BhFeMenuRgb *target_rgb = target_rgb_raw;
    s32 alpha_step = (s32)gFeData_0052;
    s32 color_step = (s32)gFeData_0053;

    if (gFeData_0201 == (u8)BH_FE_MENU_FADE_IN) {
        s32 next_alpha = (s32)gFeData_0202 - alpha_step;

        if (next_alpha < 0) {
            gFeData_0202 = 0U;
            gFeData_0201 = (u8)BH_FE_MENU_FADE_IDLE;
        } else {
            gFeData_0202 = (u8)next_alpha;
        }
    } else {
        s32 next_alpha = (s32)gFeData_0202 + alpha_step;

        if (next_alpha >= 0x100) {
            gFeData_0202 = BH_FE_MENU_FADE_ALPHA_MAX;
        } else {
            gFeData_0202 = (u8)next_alpha;
        }
    }

    cur_rgb->r = Fe_StepFadeChannel(cur_rgb->r, target_rgb->r, color_step);
    cur_rgb->g = Fe_StepFadeChannel(cur_rgb->g, target_rgb->g, color_step);
    cur_rgb->b = Fe_StepFadeChannel(cur_rgb->b, target_rgb->b, color_step);

    Fe_EmitGfxCmd(BH_FE_MENU_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_MENU_GFX_SETOTHERMODE_L_MODE, BH_FE_MENU_GFX_OML_FADE_BLEND);
    Fe_EmitGfxCmd(BH_FE_MENU_GFX_SETCOMBINE_FADE_HI, BH_FE_MENU_GFX_SETCOMBINE_FADE_LO);
    Fe_EmitGfxCmd(
        BH_FE_MENU_GFX_SETPRIMCOLOR,
        ((u32)cur_rgb->r << 24) | ((u32)cur_rgb->g << 16) | ((u32)cur_rgb->b << 8) | (u32)gFeData_0202
    );
    Fe_EmitGfxCmd(BH_FE_MENU_GFX_FILLRECT_FULLSCREEN, 0U);
}

/* Builds transforms, segment overrides, and display-list commands for a 3D menu model. */
void Fe_Task_093(void *model_ptr) {
    const BhFeMenuModel *model = model_ptr;
    void *base_scale_raw = &gFeData_0065;
    const Vec3s *base_scale = base_scale_raw;
    Vec3s model_scale = *base_scale;
    void *anim_pool_raw = &gFeData_0230;
    BhFeMenuAnimPart *anim_pool = anim_pool_raw;
    BhFeMenuAnimPart *root_part = &anim_pool[model->anim_part_base_idx];
    Vec3s model_pos;
    BhFeMenuRotVec3s rot;
    s32 part_pos[3];
    void *mtx_raw;
    s32 *mtx;

    model_pos.x = model->pos_x;
    model_pos.y = model->pos_y;
    model_pos.z = model->pos_z;
    rot.s[0] = model->rot_y;
    rot.s[1] = model->rot_z;
    rot.s[2] = model->rot_x;

    mtx_raw = Fe_ResolveGuestAddr((u32)gBhState_0024);
    mtx = mtx_raw;
    Render_Routine_003(&model_pos.x, rot.s, &model_scale.x, mtx);

    Fe_EmitGfxCmd(BH_FE_MENU_GFX_SP_MTX_MODEL_PUSH, (u32)gBhState_0024 & BH_FE_MENU_PHYS_ADDR_MASK);
    gBhState_0024 += BH_FE_MENU_MTX_SIZE_BYTES;

    rot.s[0] = (s16)(root_part->rot_y * BH_FE_MENU_PART_ROT_SCALE);
    rot.s[1] = (s16)(root_part->rot_z * BH_FE_MENU_PART_ROT_SCALE);
    rot.s[2] = (s16)(root_part->rot_x * BH_FE_MENU_PART_ROT_SCALE);
    part_pos[0] = (s32)(root_part->pos_x * BH_FE_MENU_FIXED_ONE_F);
    part_pos[1] = (s32)(root_part->pos_y * BH_FE_MENU_FIXED_ONE_F);
    part_pos[2] = (s32)(root_part->pos_z * BH_FE_MENU_FIXED_ONE_F);

    mtx_raw = Fe_ResolveGuestAddr((u32)gBhState_0024);
    mtx = mtx_raw;
    if (gFeData_0058 == 1U) {
        Render_Routine_067(part_pos, rot.u, NULL, mtx);
    } else {
        Fe_Task_103(part_pos, rot.s, NULL, mtx);
    }

    Fe_EmitGfxCmd(BH_FE_MENU_GFX_SP_MTX_MODEL_LOAD, (u32)gBhState_0024 & BH_FE_MENU_PHYS_ADDR_MASK);
    gBhState_0024 += BH_FE_MENU_MTX_SIZE_BYTES;
    Fe_EmitGfxCmd(BH_FE_MENU_GFX_MOVEWORD_SEGMENT_7, (u32)gBhState_0024 & BH_FE_MENU_PHYS_ADDR_MASK);

    if (gFeData_0232 != 0) {
        Fe_EmitGfxCmd(
            ((((u32)gFeData_0233 * 4U) & 0xFFFFU) << 8) | BH_FE_MENU_GFX_MOVEWORD_SEGMENT_CMD,
            ((u32)gFeData_0232 & BH_FE_MENU_SEG_OFFSET_MASK) + gBhState_0329
        );
    }
    if (gFeData_0234 != 0) {
        Fe_EmitGfxCmd(
            ((((u32)gFeData_0235 * 4U) & 0xFFFFU) << 8) | BH_FE_MENU_GFX_MOVEWORD_SEGMENT_CMD,
            ((u32)gFeData_0234 & BH_FE_MENU_SEG_OFFSET_MASK) + gBhState_0329
        );
    }

    Fe_Task_094(root_part, model->anim_part_count);
    if ((model->flags & BH_FE_MENU_MODEL_FLAG_MORPH_BANNER) != 0U) {
        Fe_Task_106(0.0f, 0.0f);
    } else {
        Fe_EmitGfxCmd(BH_FE_MENU_GFX_SP_DL, model->display_list_addr);
    }

    Fe_EmitGfxCmd(BH_FE_MENU_GFX_POPMTX, 0U);
}
