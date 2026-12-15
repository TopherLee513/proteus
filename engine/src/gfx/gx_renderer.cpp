#include <proteus/gfx_gx.h>

#include <ogc/gu.h>
#include <ogc/gx.h>

#include <cmath>
#include <cstdint>

extern "C" ProteusGfxGxResult proteus_gfx_gx_draw_triangles_2d(
    uint32_t framebuffer_width,
    uint32_t framebuffer_height,
    const ProteusGfxVertex2D *vertices,
    uint32_t vertex_count,
    const uint32_t *indices,
    uint32_t index_count) {
    if (!framebuffer_width || framebuffer_width > UINT16_MAX || !framebuffer_height ||
        framebuffer_height > UINT16_MAX || !vertices || !vertex_count || !indices ||
        !index_count || index_count % 3u || index_count > UINT16_MAX)
        return PROTEUS_GFX_GX_INVALID_ARGUMENT;

    for (uint32_t i = 0; i < index_count; ++i) {
        const uint32_t index = indices[i];
        if (index >= vertex_count || !std::isfinite(vertices[index].x) || !std::isfinite(vertices[index].y))
            return PROTEUS_GFX_GX_INVALID_ARGUMENT;
    }

    Mtx44 projection;
    Mtx position;
    guOrtho(projection, 0.0f, static_cast<f32>(framebuffer_height), 0.0f,
            static_cast<f32>(framebuffer_width), 0.0f, 1.0f);
    guMtxIdentity(position);
    GX_LoadProjectionMtx(projection, GX_ORTHOGRAPHIC);
    GX_LoadPosMtxImm(position, GX_PNMTX0);
    GX_SetCurrentMtx(GX_PNMTX0);
    GX_SetViewport(0.0f, 0.0f, static_cast<f32>(framebuffer_width),
                   static_cast<f32>(framebuffer_height), 0.0f, 1.0f);
    GX_SetScissor(0, 0, framebuffer_width, framebuffer_height);
    GX_SetCullMode(GX_CULL_NONE);
    GX_SetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GX_SetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
    GX_SetColorUpdate(GX_TRUE);
    GX_SetAlphaUpdate(GX_TRUE);

    GX_SetVtxDesc(GX_VA_POS, GX_DIRECT);
    GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GX_SetNumTexGens(0);
    GX_SetNumChans(1);
    GX_SetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_REG,
                   GX_LIGHTNULL, GX_DF_NONE, GX_AF_NONE);
    GX_SetNumTevStages(1);
    GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GX_SetTevOp(GX_TEVSTAGE0, GX_PASSCLR);

    GX_Begin(GX_TRIANGLES, GX_VTXFMT0, static_cast<u16>(index_count));
    for (uint32_t i = 0; i < index_count; ++i) {
        const ProteusGfxVertex2D &vertex = vertices[indices[i]];
        GX_Position3f32(vertex.x, vertex.y, 0.0f);
        GX_Color4u8(vertex.rgba[0], vertex.rgba[1], vertex.rgba[2], vertex.rgba[3]);
    }
    GX_End();
    return PROTEUS_GFX_GX_OK;
}

extern "C" ProteusGfxGxResult proteus_gfx_gx_draw_triangles_3d(
    uint32_t framebuffer_width,
    uint32_t framebuffer_height,
    const ProteusGfxVertex3D *vertices,
    uint32_t vertex_count,
    const uint32_t *indices,
    uint32_t index_count,
    const float position_matrix_row_major[12],
    const float projection_matrix_row_major[16]) {
    if (!framebuffer_width || framebuffer_width > UINT16_MAX || !framebuffer_height ||
        framebuffer_height > UINT16_MAX || !vertices || !vertex_count || !indices ||
        !index_count || index_count % 3u || index_count > UINT16_MAX ||
        !position_matrix_row_major || !projection_matrix_row_major)
        return PROTEUS_GFX_GX_INVALID_ARGUMENT;

    for (uint32_t i = 0; i < 12; ++i)
        if (!std::isfinite(position_matrix_row_major[i])) return PROTEUS_GFX_GX_INVALID_ARGUMENT;
    for (uint32_t i = 0; i < 16; ++i)
        if (!std::isfinite(projection_matrix_row_major[i])) return PROTEUS_GFX_GX_INVALID_ARGUMENT;
    for (uint32_t i = 0; i < index_count; ++i) {
        if (indices[i] >= vertex_count) return PROTEUS_GFX_GX_INVALID_ARGUMENT;
        const ProteusGfxVertex3D& vertex = vertices[indices[i]];
        if (!std::isfinite(vertex.x) ||
            !std::isfinite(vertex.y) || !std::isfinite(vertex.z))
            return PROTEUS_GFX_GX_INVALID_ARGUMENT;
    }

    Mtx position;
    Mtx44 projection;
    for (uint32_t row = 0; row < 3; ++row)
        for (uint32_t column = 0; column < 4; ++column)
            position[row][column] = position_matrix_row_major[row * 4 + column];
    for (uint32_t row = 0; row < 4; ++row)
        for (uint32_t column = 0; column < 4; ++column)
            projection[row][column] = projection_matrix_row_major[row * 4 + column];

    GX_LoadProjectionMtx(projection, GX_PERSPECTIVE);
    GX_LoadPosMtxImm(position, GX_PNMTX0);
    GX_SetCurrentMtx(GX_PNMTX0);
    GX_SetViewport(0.0f, 0.0f, static_cast<f32>(framebuffer_width),
                   static_cast<f32>(framebuffer_height), 0.0f, 1.0f);
    GX_SetScissor(0, 0, framebuffer_width, framebuffer_height);
    GX_SetCullMode(GX_CULL_NONE);
    GX_SetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GX_SetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
    GX_SetColorUpdate(GX_TRUE);
    GX_SetAlphaUpdate(GX_TRUE);

    GX_SetVtxDesc(GX_VA_POS, GX_DIRECT);
    GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GX_SetNumTexGens(0);
    GX_SetNumChans(1);
    GX_SetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_REG,
                   GX_LIGHTNULL, GX_DF_NONE, GX_AF_NONE);
    GX_SetNumTevStages(1);
    GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GX_SetTevOp(GX_TEVSTAGE0, GX_PASSCLR);

    GX_Begin(GX_TRIANGLES, GX_VTXFMT0, static_cast<u16>(index_count));
    for (uint32_t i = 0; i < index_count; ++i) {
        const ProteusGfxVertex3D& vertex = vertices[indices[i]];
        GX_Position3f32(vertex.x, vertex.y, vertex.z);
        GX_Color4u8(vertex.rgba[0], vertex.rgba[1], vertex.rgba[2], vertex.rgba[3]);
    }
    GX_End();
    return PROTEUS_GFX_GX_OK;
}
