#include <proteus/gfx_gx2.h>

#include <gx2/draw.h>
#include <gx2/enum.h>
#include <gx2/mem.h>
#include <gx2/shaders.h>
#include <whb/gfx.h>

#include <cstddef>
#include <cstdint>
#include <limits>

namespace {

bool validate_geometry(const ProteusGfxVertex3D *vertices, uint32_t vertex_count,
                       const uint32_t *indices, uint32_t index_count) {
    if (!vertices || !indices || vertex_count == 0 || index_count == 0 || index_count % 3u != 0 ||
        vertex_count > std::numeric_limits<uint32_t>::max() / sizeof(ProteusGfxVertex3D) ||
        index_count > std::numeric_limits<uint32_t>::max() / sizeof(uint32_t)) {
        return false;
    }
    for (uint32_t i = 0; i < index_count; ++i) {
        if (indices[i] >= vertex_count) return false;
    }
    return true;
}

} // namespace

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_prepare_color_shader(void *opaque_group) {
    if (!opaque_group) return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    auto *group = static_cast<WHBGfxShaderGroup *>(opaque_group);
    if (!group->vertexShader || !group->pixelShader || group->fetchShaderProgram ||
        group->fetchShader.program) {
        return PROTEUS_GFX_GX2_INVALID_SHADER_GROUP;
    }
    if (!WHBGfxInitShaderAttribute(group, "aPosition", 0,
                                   static_cast<uint32_t>(offsetof(ProteusGfxVertex3D, x)),
                                   GX2_ATTRIB_FORMAT_FLOAT_32_32_32) ||
        !WHBGfxInitShaderAttribute(group, "aColor", 0,
                                   static_cast<uint32_t>(offsetof(ProteusGfxVertex3D, rgba)),
                                   GX2_ATTRIB_FORMAT_UNORM_8_8_8_8) ||
        !WHBGfxInitFetchShader(group)) {
        return PROTEUS_GFX_GX2_INVALID_SHADER_GROUP;
    }
    return PROTEUS_GFX_GX2_OK;
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_draw_triangles_clip(
    void *opaque_group, const ProteusGfxVertex3D *vertices, uint32_t vertex_count,
    const uint32_t *indices, uint32_t index_count) {
    if (!opaque_group || !validate_geometry(vertices, vertex_count, indices, index_count)) {
        return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    }
    auto *group = static_cast<WHBGfxShaderGroup *>(opaque_group);
    if (!group->vertexShader || !group->pixelShader || !group->fetchShader.program) {
        return PROTEUS_GFX_GX2_INVALID_SHADER_GROUP;
    }

    const uint32_t vertex_bytes = vertex_count * static_cast<uint32_t>(sizeof(*vertices));
    const uint32_t index_bytes = index_count * static_cast<uint32_t>(sizeof(*indices));
    GX2Invalidate(GX2_INVALIDATE_MODE_CPU_ATTRIBUTE_BUFFER,
                  const_cast<ProteusGfxVertex3D *>(vertices), vertex_bytes);
    GX2Invalidate(GX2_INVALIDATE_MODE_CPU_ATTRIBUTE_BUFFER,
                  const_cast<uint32_t *>(indices), index_bytes);

    GX2SetShaderMode(group->vertexShader->mode);
    GX2SetVertexShader(group->vertexShader);
    GX2SetPixelShader(group->pixelShader);
    GX2SetFetchShader(&group->fetchShader);
    GX2SetAttribBuffer(0, vertex_bytes, sizeof(*vertices), vertices);
    GX2DrawIndexedEx(GX2_PRIMITIVE_MODE_TRIANGLES, index_count,
                     GX2_INDEX_TYPE_U32, indices, 0, 1);
    return PROTEUS_GFX_GX2_OK;
}
