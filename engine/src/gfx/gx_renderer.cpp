#include <proteus/gfx_gx.h>
#include "gx_rgba8_tiler.hpp"
#include "gx_scissor.hpp"

#include <ogc/gu.h>
#include <ogc/gx.h>
#include <ogc/cache.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <malloc.h>
#include <new>

struct ProteusGfxGxTexture {
    GXTexObj object{};
    uint8_t *storage = nullptr;
    uint64_t storage_bytes = 0;
    uint32_t width = 0;
    uint32_t height = 0;
};

extern "C" ProteusGfxGxResult proteus_gfx_gx_set_scissor(
    uint32_t framebuffer_width, uint32_t framebuffer_height,
    int32_t x, int32_t y, uint32_t width, uint32_t height) {
    proteus::gfx::gx::ScissorBox box{};
    if (!proteus::gfx::gx::clip_scissor(framebuffer_width, framebuffer_height,
                                        x, y, width, height, box))
        return PROTEUS_GFX_GX_INVALID_ARGUMENT;
    GX_SetScissor(box.x, box.y, box.width, box.height);
    return PROTEUS_GFX_GX_OK;
}

extern "C" ProteusGfxGxResult proteus_gfx_gx_texture_create_rgba8(
    const uint8_t *pixels, uint32_t width, uint32_t height,
    uint32_t pitch_bytes, ProteusGfxGxFilter filter,
    ProteusGfxGxTexture **texture_out) {
    if (!pixels || !texture_out || !width || !height || width > 1024 || height > 1024 ||
        (filter != PROTEUS_GFX_GX_FILTER_NEAREST && filter != PROTEUS_GFX_GX_FILTER_LINEAR))
        return PROTEUS_GFX_GX_INVALID_ARGUMENT;
    *texture_out = nullptr;
    const uint32_t row_pitch = pitch_bytes ? pitch_bytes : width * 4u;
    if (static_cast<uint64_t>(row_pitch) < static_cast<uint64_t>(width) * 4u)
        return PROTEUS_GFX_GX_INVALID_ARGUMENT;

    size_t tiled_bytes = 0;
    if (!proteus::gfx::gx::rgba8_tiled_size(width, height, tiled_bytes) ||
        tiled_bytes > UINT32_MAX)
        return PROTEUS_GFX_GX_INVALID_ARGUMENT;
    const uint64_t bytes = tiled_bytes;
    auto *texture = new (std::nothrow) ProteusGfxGxTexture;
    if (!texture) return PROTEUS_GFX_GX_RESOURCE_ERROR;
    texture->storage = static_cast<uint8_t *>(memalign(32, static_cast<size_t>(bytes)));
    if (!texture->storage) {
        delete texture;
        return PROTEUS_GFX_GX_RESOURCE_ERROR;
    }
    texture->storage_bytes = bytes;
    texture->width = width;
    texture->height = height;

    size_t written = 0;
    if (!proteus::gfx::gx::tile_rgba8(pixels, width, height, row_pitch,
                                      texture->storage, tiled_bytes, written) || written != tiled_bytes) {
        free(texture->storage);
        delete texture;
        return PROTEUS_GFX_GX_INVALID_ARGUMENT;
    }

    DCFlushRange(texture->storage, static_cast<u32>(bytes));
    GX_InvalidateTexAll();
    GX_InitTexObj(&texture->object, texture->storage, static_cast<u16>(width),
                  static_cast<u16>(height), GX_TF_RGBA8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    const u8 gx_filter = filter == PROTEUS_GFX_GX_FILTER_LINEAR ? GX_LINEAR : GX_NEAR;
    GX_InitTexObjFilterMode(&texture->object, gx_filter, gx_filter);
    *texture_out = texture;
    return PROTEUS_GFX_GX_OK;
}

extern "C" ProteusGfxGxResult proteus_gfx_gx_texture_update_rgba8(
    ProteusGfxGxTexture *texture, const uint8_t *pixels, uint32_t pitch_bytes) {
    if (!texture || !pixels) return PROTEUS_GFX_GX_INVALID_ARGUMENT;
    const uint32_t row_bytes = texture->width * 4u;
    const uint32_t row_pitch = pitch_bytes ? pitch_bytes : row_bytes;
    if (row_pitch < row_bytes) return PROTEUS_GFX_GX_INVALID_ARGUMENT;

    GX_DrawDone();
    size_t written = 0;
    if (!proteus::gfx::gx::tile_rgba8(
            pixels, texture->width, texture->height, row_pitch,
            texture->storage, static_cast<size_t>(texture->storage_bytes), written) ||
        written != texture->storage_bytes)
        return PROTEUS_GFX_GX_INVALID_ARGUMENT;
    DCFlushRange(texture->storage, static_cast<u32>(texture->storage_bytes));
    GX_InvalidateTexAll();
    return PROTEUS_GFX_GX_OK;
}

extern "C" void proteus_gfx_gx_texture_destroy(ProteusGfxGxTexture *texture) {
    if (!texture) return;
    GX_DrawDone();
    free(texture->storage);
    delete texture;
}

extern "C" ProteusGfxGxResult proteus_gfx_gx_texture_memory_bytes(
    const ProteusGfxGxTexture *texture, uint64_t *bytes_out) {
    if (!texture || !bytes_out) return PROTEUS_GFX_GX_INVALID_ARGUMENT;
    *bytes_out = texture->storage_bytes;
    return PROTEUS_GFX_GX_OK;
}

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

extern "C" ProteusGfxGxResult proteus_gfx_gx_draw_triangles_2d_textured(
    uint32_t framebuffer_width,
    uint32_t framebuffer_height,
    const ProteusGfxVertex2D *vertices,
    uint32_t vertex_count,
    const uint32_t *indices,
    uint32_t index_count,
    const ProteusGfxGxTexture *texture) {
    if (!framebuffer_width || framebuffer_width > UINT16_MAX || !framebuffer_height ||
        framebuffer_height > UINT16_MAX || !vertices || !vertex_count || !indices ||
        !index_count || index_count % 3u || index_count > UINT16_MAX || !texture)
        return PROTEUS_GFX_GX_INVALID_ARGUMENT;

    for (uint32_t i = 0; i < index_count; ++i) {
        if (indices[i] >= vertex_count) return PROTEUS_GFX_GX_INVALID_ARGUMENT;
        const ProteusGfxVertex2D& vertex = vertices[indices[i]];
        if (!std::isfinite(vertex.x) || !std::isfinite(vertex.y) ||
            !std::isfinite(vertex.u) || !std::isfinite(vertex.v))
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
    GX_SetCullMode(GX_CULL_NONE);
    GX_SetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GX_SetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GX_SetColorUpdate(GX_TRUE);
    GX_SetAlphaUpdate(GX_TRUE);

    GX_SetVtxDesc(GX_VA_POS, GX_DIRECT);
    GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GX_SetNumTexGens(1);
    GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GX_LoadTexObj(const_cast<GXTexObj *>(&texture->object), GX_TEXMAP0);
    GX_SetNumChans(1);
    GX_SetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_REG,
                   GX_LIGHTNULL, GX_DF_NONE, GX_AF_NONE);
    GX_SetNumTevStages(1);
    GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GX_SetTevOp(GX_TEVSTAGE0, GX_MODULATE);

    GX_Begin(GX_TRIANGLES, GX_VTXFMT0, static_cast<u16>(index_count));
    for (uint32_t i = 0; i < index_count; ++i) {
        const ProteusGfxVertex2D& vertex = vertices[indices[i]];
        GX_Position3f32(vertex.x, vertex.y, 0.0f);
        GX_Color4u8(vertex.rgba[0], vertex.rgba[1], vertex.rgba[2], vertex.rgba[3]);
        GX_TexCoord2f32(vertex.u, vertex.v);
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

extern "C" ProteusGfxGxResult proteus_gfx_gx_draw_triangles_3d_textured(
    uint32_t framebuffer_width,
    uint32_t framebuffer_height,
    const ProteusGfxVertex3D *vertices,
    uint32_t vertex_count,
    const uint32_t *indices,
    uint32_t index_count,
    const float position_matrix_row_major[12],
    const float projection_matrix_row_major[16],
    const ProteusGfxGxTexture *texture) {
    if (!framebuffer_width || framebuffer_width > UINT16_MAX || !framebuffer_height ||
        framebuffer_height > UINT16_MAX || !vertices || !vertex_count || !indices ||
        !index_count || index_count % 3u || index_count > UINT16_MAX ||
        !position_matrix_row_major || !projection_matrix_row_major || !texture)
        return PROTEUS_GFX_GX_INVALID_ARGUMENT;

    for (uint32_t i = 0; i < 12; ++i)
        if (!std::isfinite(position_matrix_row_major[i])) return PROTEUS_GFX_GX_INVALID_ARGUMENT;
    for (uint32_t i = 0; i < 16; ++i)
        if (!std::isfinite(projection_matrix_row_major[i])) return PROTEUS_GFX_GX_INVALID_ARGUMENT;
    for (uint32_t i = 0; i < index_count; ++i) {
        if (indices[i] >= vertex_count) return PROTEUS_GFX_GX_INVALID_ARGUMENT;
        const ProteusGfxVertex3D& vertex = vertices[indices[i]];
        if (!std::isfinite(vertex.x) || !std::isfinite(vertex.y) || !std::isfinite(vertex.z) ||
            !std::isfinite(vertex.u) || !std::isfinite(vertex.v))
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
    GX_SetCullMode(GX_CULL_NONE);
    GX_SetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GX_SetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
    GX_SetColorUpdate(GX_TRUE);
    GX_SetAlphaUpdate(GX_TRUE);

    GX_SetVtxDesc(GX_VA_POS, GX_DIRECT);
    GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GX_SetNumTexGens(1);
    GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GX_LoadTexObj(const_cast<GXTexObj *>(&texture->object), GX_TEXMAP0);
    GX_SetNumChans(1);
    GX_SetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_REG,
                   GX_LIGHTNULL, GX_DF_NONE, GX_AF_NONE);
    GX_SetNumTevStages(1);
    GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GX_SetTevOp(GX_TEVSTAGE0, GX_MODULATE);

    GX_Begin(GX_TRIANGLES, GX_VTXFMT0, static_cast<u16>(index_count));
    for (uint32_t i = 0; i < index_count; ++i) {
        const ProteusGfxVertex3D& vertex = vertices[indices[i]];
        GX_Position3f32(vertex.x, vertex.y, vertex.z);
        GX_Color4u8(vertex.rgba[0], vertex.rgba[1], vertex.rgba[2], vertex.rgba[3]);
        GX_TexCoord2f32(vertex.u, vertex.v);
    }
    GX_End();
    return PROTEUS_GFX_GX_OK;
}
