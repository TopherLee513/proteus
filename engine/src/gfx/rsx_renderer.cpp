#include <proteus/gfx_rsx.h>

#include <rsx/rsx.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <new>

extern "C" {
extern const unsigned char proteus_rsx_color_vpo[];
extern const unsigned char proteus_rsx_color_fpo[];
}

struct ProteusGfxRsxPipeline {
    rsxVertexProgram *vertex = nullptr;
    rsxFragmentProgram *fragment = nullptr;
    void *vertex_ucode = nullptr;
    void *fragment_ucode = nullptr;
    uint32_t fragment_offset = 0;
};

struct ProteusGfxRsxMesh {
    ProteusGfxVertex3D *vertices = nullptr;
    uint32_t *indices = nullptr;
    uint32_t vertex_offset = 0;
    uint32_t index_offset = 0;
    uint32_t vertex_count = 0;
    uint32_t index_count = 0;
    uint64_t allocation_bytes = 0;
};

namespace {

bool valid_geometry(const ProteusGfxVertex3D *vertices, uint32_t vertex_count,
                    const uint32_t *indices, uint32_t index_count) {
    if (!vertices || !indices || !vertex_count || !index_count || index_count % 3u ||
        static_cast<uint64_t>(vertex_count) * sizeof(*vertices) > UINT32_MAX ||
        static_cast<uint64_t>(index_count) * sizeof(*indices) > UINT32_MAX) {
        return false;
    }
    for (uint32_t i = 0; i < vertex_count; ++i) {
        if (!std::isfinite(vertices[i].x) || !std::isfinite(vertices[i].y) ||
            !std::isfinite(vertices[i].z)) return false;
    }
    for (uint32_t i = 0; i < index_count; ++i) {
        if (indices[i] >= vertex_count) return false;
    }
    return true;
}

} // namespace

extern "C" ProteusGfxRsxResult proteus_gfx_rsx_pipeline_create(
    void *opaque_context, ProteusGfxRsxPipeline **pipeline_out) {
    if (pipeline_out) *pipeline_out = nullptr;
    if (!opaque_context || !pipeline_out) return PROTEUS_GFX_RSX_INVALID_ARGUMENT;
    auto *pipeline = new (std::nothrow) ProteusGfxRsxPipeline;
    if (!pipeline) return PROTEUS_GFX_RSX_OUT_OF_MEMORY;
    pipeline->vertex = reinterpret_cast<rsxVertexProgram *>(
        const_cast<unsigned char *>(proteus_rsx_color_vpo));
    pipeline->fragment = reinterpret_cast<rsxFragmentProgram *>(
        const_cast<unsigned char *>(proteus_rsx_color_fpo));

    uint32_t vertex_size = 0;
    uint32_t fragment_size = 0;
    rsxVertexProgramGetUCode(pipeline->vertex, &pipeline->vertex_ucode, &vertex_size);
    void *fragment_ucode = nullptr;
    rsxFragmentProgramGetUCode(pipeline->fragment, &fragment_ucode, &fragment_size);
    if (!pipeline->vertex_ucode || !vertex_size || !fragment_ucode || !fragment_size) {
        delete pipeline;
        return PROTEUS_GFX_RSX_RESOURCE_ERROR;
    }
    pipeline->fragment_ucode = rsxMemalign(64, fragment_size);
    if (!pipeline->fragment_ucode) {
        delete pipeline;
        return PROTEUS_GFX_RSX_OUT_OF_MEMORY;
    }
    std::memcpy(pipeline->fragment_ucode, fragment_ucode, fragment_size);
    if (rsxAddressToOffset(pipeline->fragment_ucode, &pipeline->fragment_offset) != 0) {
        rsxFree(pipeline->fragment_ucode);
        delete pipeline;
        return PROTEUS_GFX_RSX_RESOURCE_ERROR;
    }
    auto *context = static_cast<gcmContextData *>(opaque_context);
    rsxLoadVertexProgram(context, pipeline->vertex, pipeline->vertex_ucode);
    rsxLoadFragmentProgramLocation(context, pipeline->fragment, pipeline->fragment_offset,
                                   GCM_LOCATION_RSX);
    *pipeline_out = pipeline;
    return PROTEUS_GFX_RSX_OK;
}

extern "C" void proteus_gfx_rsx_pipeline_destroy(ProteusGfxRsxPipeline *pipeline) {
    if (!pipeline) return;
    if (pipeline->fragment_ucode) rsxFree(pipeline->fragment_ucode);
    delete pipeline;
}

extern "C" ProteusGfxRsxResult proteus_gfx_rsx_mesh_create(
    const ProteusGfxVertex3D *vertices, uint32_t vertex_count,
    const uint32_t *indices, uint32_t index_count, ProteusGfxRsxMesh **mesh_out) {
    if (mesh_out) *mesh_out = nullptr;
    if (!mesh_out || !valid_geometry(vertices, vertex_count, indices, index_count)) {
        return PROTEUS_GFX_RSX_INVALID_ARGUMENT;
    }
    auto *mesh = new (std::nothrow) ProteusGfxRsxMesh;
    if (!mesh) return PROTEUS_GFX_RSX_OUT_OF_MEMORY;
    const uint32_t vertex_bytes = vertex_count * static_cast<uint32_t>(sizeof(*vertices));
    const uint32_t index_bytes = index_count * static_cast<uint32_t>(sizeof(*indices));
    mesh->vertices = static_cast<ProteusGfxVertex3D *>(rsxMemalign(64, vertex_bytes));
    mesh->indices = static_cast<uint32_t *>(rsxMemalign(64, index_bytes));
    if (!mesh->vertices || !mesh->indices ||
        rsxAddressToOffset(mesh->vertices, &mesh->vertex_offset) != 0 ||
        rsxAddressToOffset(mesh->indices, &mesh->index_offset) != 0) {
        if (mesh->vertices) rsxFree(mesh->vertices);
        if (mesh->indices) rsxFree(mesh->indices);
        delete mesh;
        return PROTEUS_GFX_RSX_OUT_OF_MEMORY;
    }
    std::memcpy(mesh->vertices, vertices, vertex_bytes);
    std::memcpy(mesh->indices, indices, index_bytes);
    mesh->vertex_count = vertex_count;
    mesh->index_count = index_count;
    mesh->allocation_bytes = static_cast<uint64_t>(vertex_bytes) + index_bytes;
    return PROTEUS_GFX_RSX_OK;
}

extern "C" void proteus_gfx_rsx_mesh_destroy(ProteusGfxRsxMesh *mesh) {
    if (!mesh) return;
    if (mesh->vertices) rsxFree(mesh->vertices);
    if (mesh->indices) rsxFree(mesh->indices);
    delete mesh;
}

extern "C" uint64_t proteus_gfx_rsx_mesh_memory_bytes(const ProteusGfxRsxMesh *mesh) {
    return mesh ? mesh->allocation_bytes : 0;
}

extern "C" ProteusGfxRsxResult proteus_gfx_rsx_set_render_state(
    void *opaque_context, uint16_t x, uint16_t y, uint16_t width, uint16_t height,
    uint8_t depth_test, uint8_t alpha_blend) {
    if (!opaque_context || !width || !height || depth_test > 1 || alpha_blend > 1 ||
        static_cast<uint32_t>(x) + width > UINT16_MAX ||
        static_cast<uint32_t>(y) + height > UINT16_MAX) {
        return PROTEUS_GFX_RSX_INVALID_ARGUMENT;
    }
    auto *context = static_cast<gcmContextData *>(opaque_context);
    const float min_depth = 0.0f;
    const float max_depth = 1.0f;
    const float scale[4] = {width * 0.5f, height * -0.5f, 0.5f, 0.0f};
    const float offset[4] = {x + width * 0.5f, y + height * 0.5f, 0.5f, 0.0f};
    rsxSetViewport(context, x, y, width, height, min_depth, max_depth, scale, offset);
    rsxSetScissor(context, x, y, width, height);
    for (uint8_t slot = 0; slot < 8; ++slot) rsxSetViewportClip(context, slot, width, height);
    rsxSetDepthTestEnable(context, depth_test ? GCM_TRUE : GCM_FALSE);
    rsxSetDepthFunc(context, GCM_LESS);
    rsxSetDepthWriteEnable(context, depth_test ? GCM_TRUE : GCM_FALSE);
    rsxSetBlendEnable(context, alpha_blend ? GCM_TRUE : GCM_FALSE);
    rsxSetBlendFunc(context, GCM_SRC_ALPHA, GCM_ONE_MINUS_SRC_ALPHA,
                     GCM_ONE, GCM_ONE_MINUS_SRC_ALPHA);
    rsxSetBlendEquation(context, GCM_FUNC_ADD, GCM_FUNC_ADD);
    return PROTEUS_GFX_RSX_OK;
}

extern "C" ProteusGfxRsxResult proteus_gfx_rsx_draw_mesh(
    void *opaque_context, const ProteusGfxRsxPipeline *pipeline,
    const ProteusGfxRsxMesh *mesh) {
    if (!opaque_context || !pipeline || !pipeline->vertex || !pipeline->fragment || !mesh ||
        !mesh->vertices || !mesh->indices) return PROTEUS_GFX_RSX_INVALID_ARGUMENT;
    auto *context = static_cast<gcmContextData *>(opaque_context);
    const uint8_t stride = static_cast<uint8_t>(sizeof(ProteusGfxVertex3D));
    rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_POS, 0,
        mesh->vertex_offset + offsetof(ProteusGfxVertex3D, x), stride, 3,
        GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
    rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_COLOR0, 0,
        mesh->vertex_offset + offsetof(ProteusGfxVertex3D, rgba), stride, 4,
        GCM_VERTEX_DATA_TYPE_U8, GCM_LOCATION_RSX);
    rsxLoadVertexProgram(context, pipeline->vertex, pipeline->vertex_ucode);
    rsxLoadFragmentProgramLocation(context, pipeline->fragment,
                                   pipeline->fragment_offset, GCM_LOCATION_RSX);
    rsxDrawIndexArray(context, GCM_TYPE_TRIANGLES, mesh->index_offset,
                      mesh->index_count, GCM_INDEX_TYPE_32B, GCM_LOCATION_RSX);
    return PROTEUS_GFX_RSX_OK;
}
