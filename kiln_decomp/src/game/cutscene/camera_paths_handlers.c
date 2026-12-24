/* Special-effect particle/trail display-list rendering handlers for billboard quads and sprite chains. */
#include "game_api.h"
#include "cutscene/camera_paths_handlers.h"

STATIC_ASSERT(sizeof(CameraPathsHandlersBhCsGfxCmd) == 8, "BhCsGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(CameraPathsHandlersBhCsVtx) == 0x10, "BhCsVtx must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhCsBillboardAxes) == 0x18, "BhCsBillboardAxes must be 0x18 bytes");
STATIC_ASSERT(sizeof(CameraPathsHandlersBhCsEffectSlot) == 0x0C, "BhCsEffectSlot must be 0x0C bytes");
STATIC_ASSERT(offsetof(CameraPathsHandlersBhCsEffectSlot, head_unit) == 0x06, "BhCsEffectSlot.head_unit must be at 0x06");
STATIC_ASSERT(sizeof(CameraPathsHandlersBhCsEffectUnit) == 0x16, "BhCsEffectUnit must be 0x16 bytes");
STATIC_ASSERT(offsetof(CameraPathsHandlersBhCsEffectUnit, a) == 0x11, "BhCsEffectUnit.a must be at 0x11");
STATIC_ASSERT(offsetof(CameraPathsHandlersBhCsEffectUnit, width_a) == 0x12, "BhCsEffectUnit.width_a must be at 0x12");
STATIC_ASSERT(sizeof(BhCsEffectHeadUnit) == 0x16, "BhCsEffectHeadUnit must be 0x16 bytes");
STATIC_ASSERT(offsetof(BhCsEffectHeadUnit, bottom_b) == 0x13, "BhCsEffectHeadUnit.bottom_b must be at 0x13");
STATIC_ASSERT(sizeof(BhCsEffectMetaUnit) == 0x16, "BhCsEffectMetaUnit must be 0x16 bytes");
STATIC_ASSERT(offsetof(BhCsEffectMetaUnit, tex_index) == 0x0C, "BhCsEffectMetaUnit.tex_index must be at 0x0C");
STATIC_ASSERT(offsetof(BhCsEffectMetaUnit, offset_y1) == 0x10, "BhCsEffectMetaUnit.offset_y1 must be at 0x10");

/* Converts a 32-bit guest address into a generic pointer without pointer casts. */
static void *Cs_AddrToPtr(u32 addr) {
    BhCsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a pointer into a 32-bit guest address without pointer casts. */
static u32 Cs_PtrToAddr(void *ptr) {
    BhCsAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Converts a pointer into a masked 32-bit physical address for RSP display-list words. */
static u32 Cs_PtrToPhysAddr(void *ptr) {
    return Cs_PtrToAddr(ptr) & BH_CS_K0_PHYS_MASK;
}

/* Returns true if a linked effect unit index refers to a valid pool entry. */
static s32 Cs_HasMoreUnits(s16 unit_idx) {
    return (unit_idx != BH_CS_UNIT_END_A) && (unit_idx != BH_CS_UNIT_END_B);
}

/* Appends one 64-bit RSP/RDP command word pair to the active display list. */
static void Cs_EmitGfx(u32 w0, u32 w1) {
    void *cmd_raw = Cs_AddrToPtr(gBhState_0023);
    CameraPathsHandlersBhCsGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(CameraPathsHandlersBhCsGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Allocates four contiguous RSP vertices from the frame vertex buffer. */
static CameraPathsHandlersBhCsVtx *Cs_AllocQuadVertices(void) {
    void *vtx_raw = Cs_AddrToPtr(gBhState_0040);

    gBhState_0040 += BH_CS_EFFECT_VTX_PER_QUAD * (u32)sizeof(CameraPathsHandlersBhCsVtx);
    return vtx_raw;
}

/* Populates a single 16-byte RSP textured vertex entry. */
static void Cs_WriteVtx(CameraPathsHandlersBhCsVtx *vtx, s16 x, s16 y, s16 z, s16 s, s16 t, u8 r, u8 g, u8 b, u8 a) {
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

/* Emits the 7-command I4 texture load and tile setup sequence. */
static void Cs_EmitI4TextureLoad(u32 tex_phys_addr, u32 loadblock_w1, u32 settile_draw_w0, u32 tilesize_w1) {
    Cs_EmitGfx(BH_CS_GFX_SETTIMG_I4, tex_phys_addr);
    Cs_EmitGfx(BH_CS_GFX_SETTILE_LOAD_I4, BH_CS_GFX_SETTILE_LOAD_W1);
    Cs_EmitGfx(BH_CS_GFX_LOAD_SYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_LOADBLOCK, loadblock_w1);
    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
    Cs_EmitGfx(settile_draw_w0, BH_CS_GFX_SETTILE_DRAW_W1);
    Cs_EmitGfx(BH_CS_GFX_SETTILESIZE, tilesize_w1);
}

void Cs_Task_191(s32 p0) {
    void *effects_raw = &gCsData_0259;
    const CameraPathsHandlersBhCsEffectSlot *effects = effects_raw;
    void *units_raw = &gCsData_0270;
    const CameraPathsHandlersBhCsEffectUnit *units = units_raw;
    const BhCsEffectHeadUnit *head_units = units_raw;
    const BhCsEffectMetaUnit *meta_units = units_raw;
    void *axes_raw = &gCsData_0250;
    const BhCsBillboardAxes *axes = axes_raw;
    s16 head_idx = effects[p0 & BH_CS_EFFECT_INDEX_MASK].head_unit;
    const BhCsEffectHeadUnit *head = &head_units[head_idx];
    const BhCsEffectMetaUnit *meta = &meta_units[head->next_unit];
    u32 head_tex_addr = (Cs_PtrToAddr(gRspSegment_0022) +
                         ((u32)meta->tex_index << BH_CS_TEX_STRIDE_SHIFT_32)) & BH_CS_K0_PHYS_MASK;
    f32 scale = (f32)head->size;
    f32 ax = scale * axes->right.x;
    f32 ay = scale * axes->right.y;
    f32 az = scale * axes->right.z;
    f32 bx = scale * axes->up.x;
    f32 by = scale * axes->up.y;
    f32 bz = scale * axes->up.z;
    CameraPathsHandlersBhCsVtx *head_vtx;
    s16 unit_idx;

    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_SET_COMBINE_MOD_HI, BH_CS_GFX_SET_COMBINE_MOD_LO);
    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
    Cs_EmitI4TextureLoad(head_tex_addr, BH_CS_GFX_LOADBLOCK_32X32_W1,
                         BH_CS_GFX_SETTILE_DRAW_32X32, BH_CS_GFX_SETTILESIZE_32X32_W1);

    head_vtx = Cs_AllocQuadVertices();
    Cs_WriteVtx(&head_vtx[0],
                (s16)(s32)((f32)(head->pos_x + meta->offset_x0) + ax),
                (s16)(s32)((f32)(head->pos_y + meta->offset_y0) + ay),
                (s16)(s32)((f32)head->pos_z + az),
                0, 0,
                head->top_r, head->top_g, head->top_b, BH_CS_ALPHA_OPAQUE);
    Cs_WriteVtx(&head_vtx[1],
                (s16)(s32)((f32)(head->pos_x + meta->offset_x1) + bx),
                (s16)(s32)((f32)(head->pos_y + meta->offset_y1) + by),
                (s16)(s32)((f32)head->pos_z + bz),
                BH_CS_VTX_TEX_FULL, 0,
                head->top_r, head->top_g, head->top_b, BH_CS_ALPHA_OPAQUE);
    Cs_WriteVtx(&head_vtx[2],
                (s16)(s32)((f32)head->pos_x - ax),
                (s16)(s32)((f32)head->pos_y - ay),
                (s16)(s32)((f32)head->pos_z - az),
                BH_CS_VTX_TEX_FULL, BH_CS_VTX_TEX_FULL,
                head->bottom_r, head->bottom_g, head->bottom_b, BH_CS_ALPHA_OPAQUE);
    Cs_WriteVtx(&head_vtx[3],
                (s16)(s32)((f32)head->pos_x - bx),
                (s16)(s32)((f32)head->pos_y - by),
                (s16)(s32)((f32)head->pos_z - bz),
                0, BH_CS_VTX_TEX_FULL,
                head->bottom_r, head->bottom_g, head->bottom_b, BH_CS_ALPHA_OPAQUE);

    Cs_EmitGfx(BH_CS_GFX_VTX_QUAD, Cs_PtrToPhysAddr(head_vtx));
    Cs_EmitGfx(BH_CS_GFX_TRI2_HEAD_QUAD, BH_CS_GFX_TRI2_INDICES);

    Cs_EmitI4TextureLoad(Cs_PtrToPhysAddr(gRspSegment_0028), BH_CS_GFX_LOADBLOCK_16X16_W1,
                         BH_CS_GFX_SETTILE_DRAW_16X16, BH_CS_GFX_SETTILESIZE_16X16_W1);
    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);

    unit_idx = meta->next_unit;
    while (Cs_HasMoreUnits(unit_idx)) {
        const CameraPathsHandlersBhCsEffectUnit *unit = &units[unit_idx];
        f32 width_a = (f32)unit->width_a;
        f32 height_a = (f32)unit->height_a;
        f32 width_b = (f32)unit->width_b;
        f32 height_b = (f32)unit->height_b;
        CameraPathsHandlersBhCsVtx *quad_vtx = Cs_AllocQuadVertices();

        Cs_WriteVtx(&quad_vtx[0],
                    unit->pos_x, unit->pos_y, unit->pos_z,
                    BH_CS_VTX_TEX_HALF, 0,
                    unit->r, unit->g, unit->b, unit->a);
        Cs_WriteVtx(&quad_vtx[1],
                    unit->pos_x, (s16)(unit->size + unit->pos_y), unit->pos_z,
                    0, BH_CS_VTX_TEX_HALF,
                    unit->r, unit->g, unit->b, unit->a);
        Cs_WriteVtx(&quad_vtx[2],
                    (s16)(s32)((f32)unit->pos_x + (width_a * axes->right.x)),
                    (s16)(s32)((f32)unit->pos_y + height_a),
                    (s16)(s32)((f32)unit->pos_z + (width_a * axes->right.z)),
                    0, 0,
                    unit->r, unit->g, unit->b, unit->a);
        Cs_WriteVtx(&quad_vtx[3],
                    (s16)(s32)((f32)unit->pos_x + (width_b * axes->up.x)),
                    (s16)(s32)((f32)unit->pos_y + height_b),
                    (s16)(s32)((f32)unit->pos_z + (width_b * axes->up.z)),
                    BH_CS_VTX_TEX_HALF, BH_CS_VTX_TEX_HALF,
                    unit->r, unit->g, unit->b, unit->a);

        Cs_EmitGfx(BH_CS_GFX_VTX_QUAD, Cs_PtrToPhysAddr(quad_vtx));
        Cs_EmitGfx(BH_CS_GFX_TRI2_TRAIL_QUAD, BH_CS_GFX_TRI2_INDICES);
        unit_idx = unit->next_unit;
    }
}

void Cs_Task_192(s32 p0) {
    void *effects_raw = &gCsData_0259;
    const CameraPathsHandlersBhCsEffectSlot *effects = effects_raw;
    void *units_raw = &gCsData_0270;
    CameraPathsHandlersBhCsEffectUnit *units = units_raw;
    s16 unit_idx = effects[p0 & BH_CS_EFFECT_INDEX_MASK].head_unit;

    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_SET_COMBINE_MOD_HI, BH_CS_GFX_SET_COMBINE_MOD_LO);
    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
    Cs_EmitI4TextureLoad(Cs_PtrToPhysAddr(gRspSegment_0029), BH_CS_GFX_LOADBLOCK_32X32_W1,
                         BH_CS_GFX_SETTILE_DRAW_32X32, BH_CS_GFX_SETTILESIZE_32X32_W1);

    gCsData_0255 = BH_CS_TEX_SIZE_32;
    gCsData_0256 = BH_CS_TEX_SIZE_32;

    while (Cs_HasMoreUnits(unit_idx)) {
        CameraPathsHandlersBhCsEffectUnit *unit = &units[unit_idx];

        gCsFlt_0028 = (f32)unit->pos_x;
        gCsFlt_0029 = (f32)unit->pos_y;
        gCsFlt_0030 = (f32)unit->pos_z;
        gCsData_0253 = Cs_PtrToAddr(&unit->r);
        gCsData_0254 = unit->a;
        gCsFlt_0031 = (f32)unit->size;
        Cs_Task_207();
        unit_idx = unit->next_unit;
    }
}

void Cs_Task_193(s32 p0) {
    void *effects_raw = &gCsData_0259;
    const CameraPathsHandlersBhCsEffectSlot *effects = effects_raw;
    void *units_raw = &gCsData_0270;
    CameraPathsHandlersBhCsEffectUnit *units = units_raw;
    const CameraPathsHandlersBhCsEffectSlot *effect = &effects[p0 & BH_CS_EFFECT_INDEX_MASK];
    CameraPathsHandlersBhCsEffectUnit *head = &units[effect->head_unit];
    s16 unit_idx = head->next_unit;

    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_SET_COMBINE_SOLID_HI, BH_CS_GFX_SET_COMBINE_SOLID_LO);
    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);

    while (Cs_HasMoreUnits(unit_idx)) {
        const CameraPathsHandlersBhCsEffectUnit *unit = &units[unit_idx];
        Vec3f pos;

        pos.x = (f32)unit->pos_x;
        pos.y = (f32)unit->pos_y;
        pos.z = (f32)unit->pos_z;
        Cs_Task_199(&pos.x, &head->r, (u16)head->size, unit->a);
        unit_idx = unit->next_unit;
    }
}

void Cs_Task_194(void) {
    void *effects_raw = &gCsData_0259;
    const CameraPathsHandlersBhCsEffectSlot *effects = effects_raw;
    void *units_raw = &gCsData_0270;
    CameraPathsHandlersBhCsEffectUnit *units = units_raw;
    s16 unit_idx = effects[BH_CS_EFFECT_SLOT_TRAIL].head_unit;

    gCsData_0255 = BH_CS_TEX_SIZE_16;
    gCsData_0256 = BH_CS_TEX_SIZE_16;

    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_SET_COMBINE_MOD_HI, BH_CS_GFX_SET_COMBINE_MOD_LO);

    while (Cs_HasMoreUnits(unit_idx)) {
        CameraPathsHandlersBhCsEffectUnit *unit = &units[unit_idx];
        u32 frame_tex_addr = (Cs_PtrToAddr(gRspSegment_0030) +
                              ((u32)unit->width_a << BH_CS_TEX_STRIDE_SHIFT_16)) & BH_CS_K0_PHYS_MASK;
        f32 radial_offset;
        Vec3f dir;

        Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
        Cs_EmitI4TextureLoad(frame_tex_addr, BH_CS_GFX_LOADBLOCK_16X16_W1,
                             BH_CS_GFX_SETTILE_DRAW_16X16, BH_CS_GFX_SETTILESIZE_16X16_W1);
        Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);

        dir.x = (BH_CS_TRAIL_ORIGIN_X * BH_CS_TRAIL_SCALE_FOUR) - (f32)unit->pos_x;
        dir.y = (BH_CS_TRAIL_ORIGIN_Y * BH_CS_TRAIL_SCALE_FOUR) - (f32)unit->pos_y;
        dir.z = (BH_CS_TRAIL_ORIGIN_Z * BH_CS_TRAIL_SCALE_FOUR) - (f32)unit->pos_z;
        Cs_Task_150(&dir.x, &dir.x);

        radial_offset = (f32)unit->a;
        gCsFlt_0028 = (f32)unit->pos_x + (dir.x * radial_offset);
        gCsFlt_0029 = (f32)unit->pos_y + (dir.y * radial_offset);
        gCsFlt_0030 = (f32)unit->pos_z + (dir.z * radial_offset);
        gCsData_0254 = BH_CS_ALPHA_OPAQUE;
        gCsFlt_0031 = (f32)unit->size;
        gCsData_0253 = Cs_PtrToAddr(&unit->r);
        Cs_Task_207();
        unit_idx = unit->next_unit;
    }
}
