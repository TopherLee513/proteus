#include <proteus/gfx_rsx.h>
#include "rsx_matrix.hpp"
#include "rsx_color.hpp"
#include "rsx_state.hpp"
#include "memory_budget.hpp"
#include "texture_upload.hpp"

#include <rsx/rsx.h>

#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <new>

extern "C" {
extern const unsigned char proteus_rsx_color_vpo[];
extern const unsigned char proteus_rsx_color_fpo[];
extern const unsigned char proteus_rsx_textured_vpo[];
extern const unsigned char proteus_rsx_textured_fpo[];
extern const unsigned char proteus_rsx_mvp_color_vpo[];
extern const unsigned char proteus_rsx_mvp_textured_vpo[];
}

struct ProteusGfxRsxPipeline {
    rsxVertexProgram *vertex = nullptr;
    rsxFragmentProgram *fragment = nullptr;
    rsxVertexProgram *textured_vertex = nullptr;
    rsxFragmentProgram *textured_fragment = nullptr;
    rsxVertexProgram *mvp_vertex = nullptr;
    rsxVertexProgram *mvp_textured_vertex = nullptr;
    rsxProgramConst *mvp_transform = nullptr;
    rsxProgramConst *mvp_textured_transform = nullptr;
    void *vertex_ucode = nullptr;
    void *fragment_ucode = nullptr;
    void *textured_vertex_ucode = nullptr;
    void *mvp_vertex_ucode = nullptr;
    void *mvp_textured_vertex_ucode = nullptr;
    void *textured_fragment_ucode = nullptr;
    uint32_t fragment_offset = 0;
    uint32_t textured_fragment_offset = 0;
    gcmContextData *context = nullptr;
};

struct ProteusGfxRsxMesh {
    ProteusGfxVertex3D *vertices = nullptr;
    uint32_t *indices = nullptr;
    uint32_t vertex_offset = 0;
    uint32_t index_offset = 0;
    uint32_t vertex_count = 0;
    uint32_t index_count = 0;
    uint64_t allocation_bytes = 0;
    uint32_t budget_bytes = 0;
    mutable gcmContextData *last_context = nullptr;
};

struct ProteusGfxRsxTexture {
    gcmTexture native{};
    void *pixels = nullptr;
    uint64_t allocation_bytes = 0;
    uint32_t budget_bytes = 0;
    bool owns_pixels = false;
    bool borrowed_view = false;
    mutable gcmContextData *last_context = nullptr;
};

struct ProteusGfxRsxRenderTarget {
    gcmSurface surface{};
    ProteusGfxRsxTexture texture{};
    void *color_pixels = nullptr;
    void *depth_pixels = nullptr;
    uint64_t allocation_bytes = 0;
    uint32_t budget_bytes = 0;
    bool active = false;
    gcmContextData *context = nullptr;
};

namespace {
ProteusGfxRsxRenderTarget *active_render_target = nullptr;
gcmContextData *active_render_target_context = nullptr;
std::atomic<uint32_t> next_rsx_finish_reference{1};
proteus::gfx::MemoryBudget rsx_memory_budget;

void wait_for_rsx_use(gcmContextData *context) {
    if (!context) return;
    // rsxFinish enqueues a reference command, flushes the context and waits
    // until the RSX has completed all preceding work in that command stream.
    uint32_t reference = next_rsx_finish_reference.fetch_add(1, std::memory_order_relaxed);
    if (reference == 0)
        reference = next_rsx_finish_reference.fetch_add(1, std::memory_order_relaxed);
    rsxFinish(context, reference);
}
}

extern "C" ProteusGfxRsxResult proteus_gfx_rsx_set_memory_budget(uint32_t budget_bytes) {
    return rsx_memory_budget.set_limit(budget_bytes)
        ? PROTEUS_GFX_RSX_OK : PROTEUS_GFX_RSX_INVALID_STATE;
}

extern "C" ProteusGfxRsxResult proteus_gfx_rsx_get_memory_stats(
    ProteusGfxMemoryStats *stats) {
    if (!stats) return PROTEUS_GFX_RSX_INVALID_ARGUMENT;
    rsx_memory_budget.get_stats(stats);
    return PROTEUS_GFX_RSX_OK;
}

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
            !std::isfinite(vertices[i].z) || !std::isfinite(vertices[i].u) ||
            !std::isfinite(vertices[i].v)) return false;
    }
    for (uint32_t i = 0; i < index_count; ++i) {
        if (indices[i] >= vertex_count) return false;
    }
    return true;
}

bool load_fragment_program(rsxFragmentProgram *program, void **storage_out,
                           uint32_t *offset_out) {
    void *ucode = nullptr;
    uint32_t size = 0;
    rsxFragmentProgramGetUCode(program, &ucode, &size);
    if (!ucode || !size) return false;
    void *storage = rsxMemalign(64, size);
    if (!storage) return false;
    std::memcpy(storage, ucode, size);
    if (rsxAddressToOffset(storage, offset_out) != 0) {
        rsxFree(storage);
        return false;
    }
    *storage_out = storage;
    return true;
}

void load_pipeline(gcmContextData *context, const ProteusGfxRsxPipeline *pipeline,
                   bool textured, bool mvp = false) {
    rsxVertexProgram *vertex = mvp
        ? (textured ? pipeline->mvp_textured_vertex : pipeline->mvp_vertex)
        : (textured ? pipeline->textured_vertex : pipeline->vertex);
    rsxFragmentProgram *fragment = textured ? pipeline->textured_fragment : pipeline->fragment;
    void *vertex_ucode = mvp
        ? (textured ? pipeline->mvp_textured_vertex_ucode : pipeline->mvp_vertex_ucode)
        : (textured ? pipeline->textured_vertex_ucode : pipeline->vertex_ucode);
    const uint32_t fragment_offset = textured
        ? pipeline->textured_fragment_offset : pipeline->fragment_offset;
    rsxLoadVertexProgram(context, vertex, vertex_ucode);
    rsxLoadFragmentProgramLocation(context, fragment, fragment_offset, GCM_LOCATION_RSX);
}

ProteusGfxRsxResult draw_mesh(gcmContextData *context,
                              const ProteusGfxRsxPipeline *pipeline,
                              const ProteusGfxRsxMesh *mesh,
                              const ProteusGfxRsxTexture *texture,
                              const float *mvp, bool use_mvp,
                              uint32_t first_index, uint32_t index_count) {
    const bool textured = texture != nullptr;
    if (!context || !pipeline || !mesh || !mesh->vertices || !mesh->indices ||
        !index_count || index_count % 3u != 0 || first_index > mesh->index_count ||
        index_count > mesh->index_count - first_index ||
        (textured && (!texture->pixels || !pipeline->textured_vertex ||
                      !pipeline->textured_fragment)) ||
        (!textured && (!pipeline->vertex || !pipeline->fragment)))
        return PROTEUS_GFX_RSX_INVALID_ARGUMENT;
    if (textured && proteus::gfx::rsx::is_render_target_feedback(
                        active_render_target ? &active_render_target->texture : nullptr,
                        texture))
        return PROTEUS_GFX_RSX_INVALID_STATE;
    if (pipeline->context != context ||
        (mesh->last_context && mesh->last_context != context) ||
        (textured && texture->last_context && texture->last_context != context))
        return PROTEUS_GFX_RSX_UNSUPPORTED;
    if (use_mvp && !proteus::gfx::rsx::valid_column_major_mvp(mvp))
        return PROTEUS_GFX_RSX_INVALID_ARGUMENT;
    rsxVertexProgram *vertex = use_mvp
        ? (textured ? pipeline->mvp_textured_vertex : pipeline->mvp_vertex)
        : (textured ? pipeline->textured_vertex : pipeline->vertex);
    rsxProgramConst *transform = textured
        ? pipeline->mvp_textured_transform : pipeline->mvp_transform;
    if (use_mvp && (!vertex || !transform)) return PROTEUS_GFX_RSX_RESOURCE_ERROR;

    mesh->last_context = context;
    if (textured) texture->last_context = context;

    const uint8_t stride = static_cast<uint8_t>(sizeof(ProteusGfxVertex3D));
    rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_POS, 0,
        mesh->vertex_offset + offsetof(ProteusGfxVertex3D, x), stride, 3,
        GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
    rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_COLOR0, 0,
        mesh->vertex_offset + offsetof(ProteusGfxVertex3D, rgba), stride, 4,
        GCM_VERTEX_DATA_TYPE_U8, GCM_LOCATION_RSX);
    if (textured) {
        rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_TEX0, 0,
            mesh->vertex_offset + offsetof(ProteusGfxVertex3D, u), stride, 2,
            GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
    }
    load_pipeline(context, pipeline, textured, use_mvp);
    if (use_mvp) rsxSetVertexProgramParameter(context, vertex, transform, mvp);
    if (textured) {
        rsxInvalidateTextureCache(context, GCM_INVALIDATE_TEXTURE);
        rsxLoadTexture(context, 0, &texture->native);
        rsxTextureControl(context, 0, GCM_TRUE, 0, 0, GCM_TEXTURE_MAX_ANISO_1);
        rsxTextureFilter(context, 0, 0, GCM_TEXTURE_LINEAR, GCM_TEXTURE_LINEAR,
                         GCM_TEXTURE_CONVOLUTION_QUINCUNX);
        rsxTextureWrapMode(context, 0, GCM_TEXTURE_CLAMP_TO_EDGE,
                           GCM_TEXTURE_CLAMP_TO_EDGE, GCM_TEXTURE_CLAMP_TO_EDGE,
                           GCM_TEXTURE_UNSIGNED_REMAP_NORMAL, GCM_TEXTURE_ZFUNC_ALWAYS, 0);
    }
    rsxDrawIndexArray(context, GCM_TYPE_TRIANGLES,
                      mesh->index_offset + first_index * sizeof(uint32_t),
                      index_count, GCM_INDEX_TYPE_32B, GCM_LOCATION_RSX);
    return PROTEUS_GFX_RSX_OK;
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
    pipeline->textured_vertex = reinterpret_cast<rsxVertexProgram *>(
        const_cast<unsigned char *>(proteus_rsx_textured_vpo));
    pipeline->textured_fragment = reinterpret_cast<rsxFragmentProgram *>(
        const_cast<unsigned char *>(proteus_rsx_textured_fpo));
    pipeline->mvp_vertex = reinterpret_cast<rsxVertexProgram *>(
        const_cast<unsigned char *>(proteus_rsx_mvp_color_vpo));
    pipeline->mvp_textured_vertex = reinterpret_cast<rsxVertexProgram *>(
        const_cast<unsigned char *>(proteus_rsx_mvp_textured_vpo));
    pipeline->mvp_transform = rsxVertexProgramGetConst(pipeline->mvp_vertex, "uMvp");
    pipeline->mvp_textured_transform = rsxVertexProgramGetConst(
        pipeline->mvp_textured_vertex, "uMvp");

    uint32_t vertex_size = 0;
    rsxVertexProgramGetUCode(pipeline->vertex, &pipeline->vertex_ucode, &vertex_size);
    uint32_t textured_vertex_size = 0;
    rsxVertexProgramGetUCode(pipeline->textured_vertex, &pipeline->textured_vertex_ucode,
                             &textured_vertex_size);
    uint32_t mvp_vertex_size = 0;
    rsxVertexProgramGetUCode(pipeline->mvp_vertex, &pipeline->mvp_vertex_ucode,
                             &mvp_vertex_size);
    uint32_t mvp_textured_vertex_size = 0;
    rsxVertexProgramGetUCode(pipeline->mvp_textured_vertex,
                             &pipeline->mvp_textured_vertex_ucode,
                             &mvp_textured_vertex_size);
    if (!pipeline->vertex_ucode || !vertex_size || !pipeline->textured_vertex_ucode ||
        !textured_vertex_size || !pipeline->mvp_vertex_ucode || !mvp_vertex_size ||
        !pipeline->mvp_textured_vertex_ucode || !mvp_textured_vertex_size ||
        !pipeline->mvp_transform || !pipeline->mvp_textured_transform ||
        !load_fragment_program(pipeline->fragment, &pipeline->fragment_ucode,
                               &pipeline->fragment_offset) ||
        !load_fragment_program(pipeline->textured_fragment, &pipeline->textured_fragment_ucode,
                               &pipeline->textured_fragment_offset)) {
        if (pipeline->fragment_ucode) rsxFree(pipeline->fragment_ucode);
        if (pipeline->textured_fragment_ucode) rsxFree(pipeline->textured_fragment_ucode);
        delete pipeline;
        return PROTEUS_GFX_RSX_RESOURCE_ERROR;
    }
    auto *context = static_cast<gcmContextData *>(opaque_context);
    load_pipeline(context, pipeline, false);
    pipeline->context = context;
    *pipeline_out = pipeline;
    return PROTEUS_GFX_RSX_OK;
}

extern "C" void proteus_gfx_rsx_pipeline_destroy(ProteusGfxRsxPipeline *pipeline) {
    if (!pipeline) return;
    wait_for_rsx_use(pipeline->context);
    if (pipeline->fragment_ucode) rsxFree(pipeline->fragment_ucode);
    if (pipeline->textured_fragment_ucode) rsxFree(pipeline->textured_fragment_ucode);
    delete pipeline;
}

extern "C" ProteusGfxRsxResult proteus_gfx_rsx_mesh_create(
    const ProteusGfxVertex3D *vertices, uint32_t vertex_count,
    const uint32_t *indices, uint32_t index_count, ProteusGfxRsxMesh **mesh_out) {
    if (mesh_out) *mesh_out = nullptr;
    if (!mesh_out || !valid_geometry(vertices, vertex_count, indices, index_count)) {
        return PROTEUS_GFX_RSX_INVALID_ARGUMENT;
    }
    const uint32_t vertex_bytes = vertex_count * static_cast<uint32_t>(sizeof(*vertices));
    const uint32_t index_bytes = index_count * static_cast<uint32_t>(sizeof(*indices));
    const uint64_t allocation_bytes = static_cast<uint64_t>(vertex_bytes) + index_bytes;
    if (!rsx_memory_budget.reserve(allocation_bytes)) return PROTEUS_GFX_RSX_OUT_OF_MEMORY;
    auto *mesh = new (std::nothrow) ProteusGfxRsxMesh;
    if (!mesh) {
        rsx_memory_budget.release(allocation_bytes);
        return PROTEUS_GFX_RSX_OUT_OF_MEMORY;
    }
    mesh->vertices = static_cast<ProteusGfxVertex3D *>(rsxMemalign(64, vertex_bytes));
    mesh->indices = static_cast<uint32_t *>(rsxMemalign(64, index_bytes));
    if (!mesh->vertices || !mesh->indices ||
        rsxAddressToOffset(mesh->vertices, &mesh->vertex_offset) != 0 ||
        rsxAddressToOffset(mesh->indices, &mesh->index_offset) != 0) {
        if (mesh->vertices) rsxFree(mesh->vertices);
        if (mesh->indices) rsxFree(mesh->indices);
        delete mesh;
        rsx_memory_budget.release(allocation_bytes);
        return PROTEUS_GFX_RSX_OUT_OF_MEMORY;
    }
    std::memcpy(mesh->vertices, vertices, vertex_bytes);
    std::memcpy(mesh->indices, indices, index_bytes);
    mesh->vertex_count = vertex_count;
    mesh->index_count = index_count;
    mesh->allocation_bytes = allocation_bytes;
    mesh->budget_bytes = static_cast<uint32_t>(allocation_bytes);
    return PROTEUS_GFX_RSX_OK;
}

extern "C" void proteus_gfx_rsx_mesh_destroy(ProteusGfxRsxMesh *mesh) {
    if (!mesh) return;
    wait_for_rsx_use(mesh->last_context);
    if (mesh->vertices) rsxFree(mesh->vertices);
    if (mesh->indices) rsxFree(mesh->indices);
    rsx_memory_budget.release(mesh->budget_bytes);
    delete mesh;
}

extern "C" uint64_t proteus_gfx_rsx_mesh_memory_bytes(const ProteusGfxRsxMesh *mesh) {
    return mesh ? mesh->allocation_bytes : 0;
}

extern "C" ProteusGfxRsxResult proteus_gfx_rsx_texture_create_rgba8(
    const uint8_t *pixels, uint32_t width, uint32_t height, uint32_t pitch_bytes,
    ProteusGfxRsxTexture **texture_out) {
    if (texture_out) *texture_out = nullptr;
    const uint64_t row_bytes = static_cast<uint64_t>(width) * 4u;
    if (!pixels || !texture_out || !width || !height || width > 4096u || height > 4096u ||
        pitch_bytes < row_bytes || pitch_bytes % 4u ||
        static_cast<uint64_t>(pitch_bytes) * height > std::numeric_limits<std::size_t>::max()) {
        return PROTEUS_GFX_RSX_INVALID_ARGUMENT;
    }
    const uint64_t aligned_pitch_64 = (row_bytes + 63u) & ~uint64_t(63u);
    const uint64_t allocation_bytes = aligned_pitch_64 * height;
    if (aligned_pitch_64 > UINT32_MAX || allocation_bytes > UINT32_MAX) {
        return PROTEUS_GFX_RSX_INVALID_ARGUMENT;
    }
    if (!rsx_memory_budget.reserve(allocation_bytes)) return PROTEUS_GFX_RSX_OUT_OF_MEMORY;
    auto *texture = new (std::nothrow) ProteusGfxRsxTexture;
    if (!texture) {
        rsx_memory_budget.release(allocation_bytes);
        return PROTEUS_GFX_RSX_OUT_OF_MEMORY;
    }
    texture->pixels = rsxMemalign(128, static_cast<std::size_t>(allocation_bytes));
    if (!texture->pixels) {
        delete texture;
        rsx_memory_budget.release(allocation_bytes);
        return PROTEUS_GFX_RSX_OUT_OF_MEMORY;
    }
    auto *destination = static_cast<uint32_t *>(texture->pixels);
    const uint32_t destination_pitch = static_cast<uint32_t>(aligned_pitch_64 / 4u);
    for (uint32_t y = 0; y < height; ++y) {
        const uint8_t *source_row = pixels + static_cast<std::size_t>(y) * pitch_bytes;
        uint32_t *destination_row = destination + static_cast<std::size_t>(y) * destination_pitch;
        for (uint32_t x = 0; x < width; ++x) {
            const uint8_t *rgba = source_row + static_cast<std::size_t>(x) * 4u;
            destination_row[x] = (static_cast<uint32_t>(rgba[3]) << 24u) |
                                 (static_cast<uint32_t>(rgba[0]) << 16u) |
                                 (static_cast<uint32_t>(rgba[1]) << 8u) |
                                  static_cast<uint32_t>(rgba[2]);
        }
    }
    texture->native.format = GCM_TEXTURE_FORMAT_LIN | GCM_TEXTURE_FORMAT_A8R8G8B8;
    texture->native.mipmap = GCM_FALSE;
    texture->native.dimension = GCM_TEXTURE_DIMS_2D;
    texture->native.cubemap = GCM_FALSE;
    texture->native.remap =
        (GCM_TEXTURE_REMAP_TYPE_REMAP << GCM_TEXTURE_REMAP_TYPE_A_SHIFT) |
        (GCM_TEXTURE_REMAP_TYPE_REMAP << GCM_TEXTURE_REMAP_TYPE_R_SHIFT) |
        (GCM_TEXTURE_REMAP_TYPE_REMAP << GCM_TEXTURE_REMAP_TYPE_G_SHIFT) |
        (GCM_TEXTURE_REMAP_TYPE_REMAP << GCM_TEXTURE_REMAP_TYPE_B_SHIFT) |
        (GCM_TEXTURE_REMAP_COLOR_A << GCM_TEXTURE_REMAP_COLOR_A_SHIFT) |
        (GCM_TEXTURE_REMAP_COLOR_R << GCM_TEXTURE_REMAP_COLOR_R_SHIFT) |
        (GCM_TEXTURE_REMAP_COLOR_G << GCM_TEXTURE_REMAP_COLOR_G_SHIFT) |
        (GCM_TEXTURE_REMAP_COLOR_B << GCM_TEXTURE_REMAP_COLOR_B_SHIFT);
    texture->native.width = static_cast<uint16_t>(width);
    texture->native.height = static_cast<uint16_t>(height);
    texture->native.depth = 1;
    texture->native.location = GCM_LOCATION_RSX;
    texture->native.pitch = static_cast<uint32_t>(aligned_pitch_64);
    if (rsxAddressToOffset(texture->pixels, &texture->native.offset) != 0) {
        rsxFree(texture->pixels);
        delete texture;
        rsx_memory_budget.release(allocation_bytes);
        return PROTEUS_GFX_RSX_RESOURCE_ERROR;
    }
    texture->allocation_bytes = allocation_bytes;
    texture->budget_bytes = static_cast<uint32_t>(allocation_bytes);
    texture->owns_pixels = true;
    *texture_out = texture;
    return PROTEUS_GFX_RSX_OK;
}

extern "C" void proteus_gfx_rsx_texture_destroy(ProteusGfxRsxTexture *texture) {
    if (!texture || texture->borrowed_view) return;
    wait_for_rsx_use(texture->last_context);
    if (texture->owns_pixels && texture->pixels) rsxFree(texture->pixels);
    rsx_memory_budget.release(texture->budget_bytes);
    delete texture;
}

extern "C" ProteusGfxRsxResult proteus_gfx_rsx_texture_update_rgba8(
    void *opaque_context, ProteusGfxRsxTexture *texture, const uint8_t *pixels,
    uint32_t width, uint32_t height, uint32_t pitch_bytes) {
    auto *context = static_cast<gcmContextData *>(opaque_context);
    if (!context || !texture || !texture->owns_pixels || texture->borrowed_view ||
        !texture->pixels || !proteus::gfx::valid_rgba8_source(
            pixels, width, height, pitch_bytes) ||
        width != texture->native.width || height != texture->native.height)
        return PROTEUS_GFX_RSX_INVALID_ARGUMENT;
    if (texture->last_context && texture->last_context != context)
        return PROTEUS_GFX_RSX_UNSUPPORTED;
    wait_for_rsx_use(texture->last_context);
    proteus::gfx::copy_rgba8_to_argb8888_rows(
        static_cast<uint8_t *>(texture->pixels), texture->native.pitch,
        pixels, pitch_bytes, width, height);
    texture->last_context = context;
    return PROTEUS_GFX_RSX_OK;
}

extern "C" uint64_t proteus_gfx_rsx_texture_memory_bytes(
    const ProteusGfxRsxTexture *texture) {
    return texture ? texture->allocation_bytes : 0;
}

extern "C" ProteusGfxRsxResult proteus_gfx_rsx_render_target_create(
    uint32_t width, uint32_t height, ProteusGfxRsxRenderTarget **target_out) try {
    if (target_out) *target_out = nullptr;
    if (!target_out || !width || !height || width > 4096 || height > 4096)
        return PROTEUS_GFX_RSX_INVALID_ARGUMENT;
    const uint64_t pitch64 = (static_cast<uint64_t>(width) * 4u + 63u) & ~uint64_t(63u);
    const uint64_t allocation64 = pitch64 * height;
    if (pitch64 > UINT32_MAX || allocation64 > UINT32_MAX / 2u)
        return PROTEUS_GFX_RSX_INVALID_ARGUMENT;
    const uint64_t total_bytes = allocation64 * 2u;
    if (!rsx_memory_budget.reserve(total_bytes)) return PROTEUS_GFX_RSX_OUT_OF_MEMORY;
    auto *target = new (std::nothrow) ProteusGfxRsxRenderTarget;
    if (!target) {
        rsx_memory_budget.release(total_bytes);
        return PROTEUS_GFX_RSX_OUT_OF_MEMORY;
    }
    target->color_pixels = rsxMemalign(64, static_cast<std::size_t>(allocation64));
    target->depth_pixels = rsxMemalign(64, static_cast<std::size_t>(allocation64));
    if (!target->color_pixels || !target->depth_pixels) {
        if (target->color_pixels) rsxFree(target->color_pixels);
        if (target->depth_pixels) rsxFree(target->depth_pixels);
        delete target;
        rsx_memory_budget.release(total_bytes);
        return PROTEUS_GFX_RSX_OUT_OF_MEMORY;
    }
    std::memset(target->color_pixels, 0, static_cast<std::size_t>(allocation64));
    std::memset(target->depth_pixels, 0xff, static_cast<std::size_t>(allocation64));
    auto &surface = target->surface;
    surface.type = GCM_SURFACE_TYPE_LINEAR;
    surface.antiAlias = GCM_SURFACE_CENTER_1;
    surface.colorFormat = GCM_SURFACE_A8R8G8B8;
    surface.colorTarget = GCM_SURFACE_TARGET_0;
    surface.colorLocation[0] = GCM_LOCATION_RSX;
    surface.depthFormat = GCM_SURFACE_ZETA_Z24S8;
    surface.depthLocation = GCM_LOCATION_RSX;
    surface.colorPitch[0] = static_cast<uint32_t>(pitch64);
    surface.depthPitch = static_cast<uint32_t>(pitch64);
    surface.width = static_cast<uint16_t>(width);
    surface.height = static_cast<uint16_t>(height);
    if (rsxAddressToOffset(target->color_pixels, &surface.colorOffset[0]) != 0 ||
        rsxAddressToOffset(target->depth_pixels, &surface.depthOffset) != 0) {
        rsxFree(target->depth_pixels);
        rsxFree(target->color_pixels);
        delete target;
        rsx_memory_budget.release(total_bytes);
        return PROTEUS_GFX_RSX_RESOURCE_ERROR;
    }
    auto &texture = target->texture;
    texture.pixels = target->color_pixels;
    texture.allocation_bytes = allocation64;
    texture.native.format = GCM_TEXTURE_FORMAT_LIN | GCM_TEXTURE_FORMAT_A8R8G8B8;
    texture.native.mipmap = GCM_FALSE;
    texture.native.dimension = GCM_TEXTURE_DIMS_2D;
    texture.native.cubemap = GCM_FALSE;
    texture.native.remap =
        (GCM_TEXTURE_REMAP_TYPE_REMAP << GCM_TEXTURE_REMAP_TYPE_A_SHIFT) |
        (GCM_TEXTURE_REMAP_TYPE_REMAP << GCM_TEXTURE_REMAP_TYPE_R_SHIFT) |
        (GCM_TEXTURE_REMAP_TYPE_REMAP << GCM_TEXTURE_REMAP_TYPE_G_SHIFT) |
        (GCM_TEXTURE_REMAP_TYPE_REMAP << GCM_TEXTURE_REMAP_TYPE_B_SHIFT) |
        (GCM_TEXTURE_REMAP_COLOR_A << GCM_TEXTURE_REMAP_COLOR_A_SHIFT) |
        (GCM_TEXTURE_REMAP_COLOR_R << GCM_TEXTURE_REMAP_COLOR_R_SHIFT) |
        (GCM_TEXTURE_REMAP_COLOR_G << GCM_TEXTURE_REMAP_COLOR_G_SHIFT) |
        (GCM_TEXTURE_REMAP_COLOR_B << GCM_TEXTURE_REMAP_COLOR_B_SHIFT);
    texture.native.width = static_cast<uint16_t>(width);
    texture.native.height = static_cast<uint16_t>(height);
    texture.native.depth = 1;
    texture.native.location = GCM_LOCATION_RSX;
    texture.native.pitch = static_cast<uint32_t>(pitch64);
    texture.native.offset = surface.colorOffset[0];
    texture.borrowed_view = true;
    target->allocation_bytes = total_bytes;
    target->budget_bytes = static_cast<uint32_t>(total_bytes);
    *target_out = target;
    return PROTEUS_GFX_RSX_OK;
} catch (...) { return PROTEUS_GFX_RSX_OUT_OF_MEMORY; }

extern "C" void proteus_gfx_rsx_render_target_destroy(ProteusGfxRsxRenderTarget *target) {
    if (!target || target == active_render_target) return;
    wait_for_rsx_use(target->context);
    if (target->depth_pixels) rsxFree(target->depth_pixels);
    if (target->color_pixels) rsxFree(target->color_pixels);
    rsx_memory_budget.release(target->budget_bytes);
    delete target;
}

extern "C" ProteusGfxRsxResult proteus_gfx_rsx_render_target_begin(
    void *opaque_context, ProteusGfxRsxRenderTarget *target) {
    if (!opaque_context || !target) return PROTEUS_GFX_RSX_INVALID_ARGUMENT;
    if (target->context && target->context != opaque_context)
        return PROTEUS_GFX_RSX_UNSUPPORTED;
    if (active_render_target) return PROTEUS_GFX_RSX_UNSUPPORTED;
    auto *context = static_cast<gcmContextData *>(opaque_context);
    rsxSetSurface(context, &target->surface);
    const auto state = proteus_gfx_rsx_set_render_state(context, 0, 0,
        target->surface.width, target->surface.height, 1, 0);
    if (state != PROTEUS_GFX_RSX_OK) return state;
    target->active = true;
    target->context = context;
    target->texture.last_context = context;
    active_render_target = target;
    active_render_target_context = context;
    return PROTEUS_GFX_RSX_OK;
}

extern "C" ProteusGfxRsxResult proteus_gfx_rsx_render_target_begin_clear(
    void *opaque_context, ProteusGfxRsxRenderTarget *target,
    const float clear_rgba[4]) {
    if (!opaque_context || !target || !clear_rgba)
        return PROTEUS_GFX_RSX_INVALID_ARGUMENT;
    for (unsigned i = 0; i < 4; ++i)
        if (!std::isfinite(clear_rgba[i])) return PROTEUS_GFX_RSX_INVALID_ARGUMENT;
    if (target->context && target->context != opaque_context)
        return PROTEUS_GFX_RSX_UNSUPPORTED;
    if (active_render_target) return PROTEUS_GFX_RSX_UNSUPPORTED;
    auto *context = static_cast<gcmContextData *>(opaque_context);
    rsxSetSurface(context, &target->surface);
    const auto state = proteus_gfx_rsx_set_render_state(context, 0, 0,
        target->surface.width, target->surface.height, 1, 0);
    if (state != PROTEUS_GFX_RSX_OK) return state;
    const uint32_t color = proteus::gfx::rsx::pack_argb(
        clear_rgba[0], clear_rgba[1], clear_rgba[2], clear_rgba[3]);
    rsxSetClearColor(context, color);
    rsxSetClearDepthStencil(context, 0xffffff00u);
    rsxClearSurface(context, GCM_CLEAR_Z | GCM_CLEAR_S | GCM_CLEAR_R | GCM_CLEAR_G |
        GCM_CLEAR_B | GCM_CLEAR_A);
    target->active = true;
    target->context = context;
    target->texture.last_context = context;
    active_render_target = target;
    active_render_target_context = context;
    return PROTEUS_GFX_RSX_OK;
}

extern "C" ProteusGfxRsxResult proteus_gfx_rsx_render_target_end(
    void *opaque_context, ProteusGfxRsxRenderTarget *target) {
    if (!opaque_context || !target || target != active_render_target || !target->active ||
        opaque_context != active_render_target_context)
        return PROTEUS_GFX_RSX_INVALID_ARGUMENT;
    auto *context = static_cast<gcmContextData *>(opaque_context);
    rsxInvalidateTextureCache(context, GCM_INVALIDATE_TEXTURE);
    target->active = false;
    active_render_target = nullptr;
    active_render_target_context = nullptr;
    return PROTEUS_GFX_RSX_OK;
}

extern "C" ProteusGfxRsxTexture *proteus_gfx_rsx_render_target_texture(
    ProteusGfxRsxRenderTarget *target) {
    return target ? &target->texture : nullptr;
}

extern "C" uint64_t proteus_gfx_rsx_render_target_memory_bytes(
    const ProteusGfxRsxRenderTarget *target) {
    return target ? target->allocation_bytes : 0;
}

extern "C" ProteusGfxRsxResult proteus_gfx_rsx_set_render_state(
    void *opaque_context, uint16_t x, uint16_t y, uint16_t width, uint16_t height,
    uint8_t depth_test, uint8_t alpha_blend) {
    return proteus_gfx_rsx_set_viewport_scissor(
        opaque_context, x, y, width, height, x, y, width, height,
        depth_test, alpha_blend);
}

extern "C" ProteusGfxRsxResult proteus_gfx_rsx_set_viewport_scissor(
    void *opaque_context,
    uint16_t viewport_x, uint16_t viewport_y,
    uint16_t viewport_width, uint16_t viewport_height,
    uint16_t scissor_x, uint16_t scissor_y,
    uint16_t scissor_width, uint16_t scissor_height,
    uint8_t depth_test, uint8_t alpha_blend) {
    if (!opaque_context || !viewport_width || !viewport_height ||
        !scissor_width || !scissor_height || depth_test > 1 || alpha_blend > 1 ||
        static_cast<uint32_t>(viewport_x) + viewport_width > 4096u ||
        static_cast<uint32_t>(viewport_y) + viewport_height > 4096u ||
        static_cast<uint32_t>(scissor_x) + scissor_width > 4096u ||
        static_cast<uint32_t>(scissor_y) + scissor_height > 4096u) {
        return PROTEUS_GFX_RSX_INVALID_ARGUMENT;
    }
    auto *context = static_cast<gcmContextData *>(opaque_context);
    const float min_depth = 0.0f;
    const float max_depth = 1.0f;
    const float scale[4] = {viewport_width * 0.5f, viewport_height * -0.5f, 0.5f, 0.0f};
    const float offset[4] = {viewport_x + viewport_width * 0.5f,
                             viewport_y + viewport_height * 0.5f, 0.5f, 0.0f};
    rsxSetViewport(context, viewport_x, viewport_y, viewport_width, viewport_height,
                   min_depth, max_depth, scale, offset);
    rsxSetScissor(context, scissor_x, scissor_y, scissor_width, scissor_height);
    for (uint8_t slot = 0; slot < 8; ++slot)
        rsxSetViewportClip(context, slot, viewport_width, viewport_height);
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
    return draw_mesh(static_cast<gcmContextData *>(opaque_context), pipeline,
                     mesh, nullptr, nullptr, false, 0, mesh ? mesh->index_count : 0);
}

extern "C" ProteusGfxRsxResult proteus_gfx_rsx_draw_mesh_textured(
    void *opaque_context, const ProteusGfxRsxPipeline *pipeline,
    const ProteusGfxRsxMesh *mesh, const ProteusGfxRsxTexture *texture) {
    return draw_mesh(static_cast<gcmContextData *>(opaque_context), pipeline,
                     mesh, texture, nullptr, false, 0, mesh ? mesh->index_count : 0);
}

extern "C" ProteusGfxRsxResult proteus_gfx_rsx_draw_mesh_range(
    void *opaque_context, const ProteusGfxRsxPipeline *pipeline,
    const ProteusGfxRsxMesh *mesh, uint32_t first_index, uint32_t index_count) {
    return draw_mesh(static_cast<gcmContextData *>(opaque_context), pipeline,
                     mesh, nullptr, nullptr, false, first_index, index_count);
}

extern "C" ProteusGfxRsxResult proteus_gfx_rsx_draw_mesh_textured_range(
    void *opaque_context, const ProteusGfxRsxPipeline *pipeline,
    const ProteusGfxRsxMesh *mesh, const ProteusGfxRsxTexture *texture,
    uint32_t first_index, uint32_t index_count) {
    return draw_mesh(static_cast<gcmContextData *>(opaque_context), pipeline,
                     mesh, texture, nullptr, false, first_index, index_count);
}

extern "C" ProteusGfxRsxResult proteus_gfx_rsx_draw_mesh_mvp(
    void *opaque_context, const ProteusGfxRsxPipeline *pipeline,
    const ProteusGfxRsxMesh *mesh, const float mvp_column_major[16]) {
    return draw_mesh(static_cast<gcmContextData *>(opaque_context), pipeline,
                     mesh, nullptr, mvp_column_major, true, 0, mesh ? mesh->index_count : 0);
}

extern "C" ProteusGfxRsxResult proteus_gfx_rsx_draw_mesh_textured_mvp(
    void *opaque_context, const ProteusGfxRsxPipeline *pipeline,
    const ProteusGfxRsxMesh *mesh, const ProteusGfxRsxTexture *texture,
    const float mvp_column_major[16]) {
    return draw_mesh(static_cast<gcmContextData *>(opaque_context), pipeline,
                     mesh, texture, mvp_column_major, true, 0, mesh ? mesh->index_count : 0);
}
