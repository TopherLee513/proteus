#include <proteus/gfx_gx2.h>
#include "gx2_state.hpp"
#include "memory_budget.hpp"
#include "texture_upload.hpp"

#include <gx2/draw.h>
#include <gx2/enum.h>
#include <gx2/event.h>
#include <gx2/mem.h>
#include <gx2/registers.h>
#include <gx2/sampler.h>
#include <gx2/shaders.h>
#include <gx2/surface.h>
#include <gx2/texture.h>
#include <gx2/clear.h>
#include <gx2r/buffer.h>
#include <gx2r/draw.h>
#include <coreinit/memdefaultheap.h>
#include <whb/gfx.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <limits>
#include <new>

struct ProteusGfxGx2Mesh {
    GX2RBuffer vertices{};
    GX2RBuffer indices{};
    uint32_t index_count = 0;
    uint32_t budget_bytes = 0;
};

struct ProteusGfxGx2Texture {
    GX2Texture native{};
    GX2Sampler sampler{};
    bool owns_image = false;
    bool borrowed_view = false;
    uint32_t budget_bytes = 0;
};

struct ProteusGfxGx2RenderTarget {
    GX2ColorBuffer color{};
    GX2DepthBuffer depth{};
    ProteusGfxGx2Texture texture{};
    uint64_t allocation_bytes = 0;
    uint32_t budget_bytes = 0;
    bool active = false;
};

namespace {
ProteusGfxGx2RenderTarget *active_render_target = nullptr;
bool wiiu_frame_open = false;
bool wiiu_display_open = false;
ProteusGfxGx2WiiUDisplay wiiu_active_display = PROTEUS_GFX_GX2_WIIU_TV;
proteus::gfx::MemoryBudget gx2_memory_budget;

bool samples_active_render_target(const ProteusGfxGx2Texture *texture) {
    return active_render_target && texture &&
        proteus::gfx::gx2::is_render_target_feedback(
            &active_render_target->texture, texture);
}
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_set_memory_budget(uint32_t budget_bytes) {
    return gx2_memory_budget.set_limit(budget_bytes)
        ? PROTEUS_GFX_GX2_OK : PROTEUS_GFX_GX2_INVALID_STATE;
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_get_memory_stats(
    ProteusGfxMemoryStats *stats) {
    if (!stats) return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    gx2_memory_budget.get_stats(stats);
    return PROTEUS_GFX_GX2_OK;
}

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
    for (uint32_t i = 0; i < vertex_count; ++i) {
        if (!std::isfinite(vertices[i].x) || !std::isfinite(vertices[i].y) ||
            !std::isfinite(vertices[i].z) || !std::isfinite(vertices[i].u) ||
            !std::isfinite(vertices[i].v)) {
            return false;
        }
    }
    return true;
}

void bind_shader_group(WHBGfxShaderGroup *group) {
    GX2SetShaderMode(group->vertexShader->mode);
    GX2SetVertexShader(group->vertexShader);
    GX2SetPixelShader(group->pixelShader);
    GX2SetFetchShader(&group->fetchShader);
}

const GX2SamplerVar *find_pixel_sampler(const GX2PixelShader *shader, const char *name);
const GX2UniformBlock *find_vertex_uniform_block(const GX2VertexShader *shader, const char *name);

ProteusGfxGx2Result prepare_shader_group(void *opaque_group, bool textured, bool mvp = false) {
    if (!opaque_group) return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    auto *group = static_cast<WHBGfxShaderGroup *>(opaque_group);
    if (!group->vertexShader || !group->pixelShader || group->fetchShaderProgram ||
        group->fetchShader.program) {
        return PROTEUS_GFX_GX2_INVALID_SHADER_GROUP;
    }
    if (textured && !find_pixel_sampler(group->pixelShader, "uTexture")) {
        return PROTEUS_GFX_GX2_INVALID_SHADER_GROUP;
    }
    const GX2UniformBlock *mvp_block = mvp
        ? find_vertex_uniform_block(group->vertexShader, "ProteusTransforms") : nullptr;
    if (mvp && (!mvp_block || mvp_block->size != sizeof(float) * 16u)) {
        return PROTEUS_GFX_GX2_INVALID_SHADER_GROUP;
    }
    if (!WHBGfxInitShaderAttribute(group, "aPosition", 0,
                                   static_cast<uint32_t>(offsetof(ProteusGfxVertex3D, x)),
                                   GX2_ATTRIB_FORMAT_FLOAT_32_32_32) ||
        !WHBGfxInitShaderAttribute(group, "aColor", 0,
                                   static_cast<uint32_t>(offsetof(ProteusGfxVertex3D, rgba)),
                                   GX2_ATTRIB_FORMAT_UNORM_8_8_8_8) ||
        (textured && !WHBGfxInitShaderAttribute(
            group, "aUv", 0, static_cast<uint32_t>(offsetof(ProteusGfxVertex3D, u)),
            GX2_ATTRIB_FORMAT_FLOAT_32_32)) ||
        !WHBGfxInitFetchShader(group)) {
        return PROTEUS_GFX_GX2_INVALID_SHADER_GROUP;
    }
    return PROTEUS_GFX_GX2_OK;
}

const GX2SamplerVar *find_pixel_sampler(const GX2PixelShader *shader, const char *name) {
    if (!shader || !name || (shader->samplerVarCount && !shader->samplerVars)) return nullptr;
    for (uint32_t i = 0; i < shader->samplerVarCount; ++i) {
        if (shader->samplerVars[i].name && std::strcmp(shader->samplerVars[i].name, name) == 0) {
            return &shader->samplerVars[i];
        }
    }
    return nullptr;
}

const GX2UniformBlock *find_vertex_uniform_block(const GX2VertexShader *shader, const char *name) {
    if (!shader || !name || (shader->uniformBlockCount && !shader->uniformBlocks)) return nullptr;
    for (uint32_t i = 0; i < shader->uniformBlockCount; ++i) {
        const GX2UniformBlock &block = shader->uniformBlocks[i];
        if (block.name && std::strcmp(block.name, name) == 0) return &block;
    }
    return nullptr;
}

bool valid_shader_group(const WHBGfxShaderGroup *group) {
    return group && group->vertexShader && group->pixelShader && group->fetchShader.program;
}

void release_mesh_buffers(ProteusGfxGx2Mesh *mesh) {
    if (GX2RBufferExists(&mesh->indices)) GX2RDestroyBufferEx(&mesh->indices, GX2R_RESOURCE_BIND_NONE);
    if (GX2RBufferExists(&mesh->vertices)) GX2RDestroyBufferEx(&mesh->vertices, GX2R_RESOURCE_BIND_NONE);
}

bool create_buffer(GX2RBuffer *buffer, GX2RResourceFlags binding,
                   uint32_t element_size, uint32_t element_count, const void *source) {
    buffer->flags = static_cast<GX2RResourceFlags>(
        binding | GX2R_RESOURCE_USAGE_CPU_READ |
        GX2R_RESOURCE_USAGE_CPU_WRITE | GX2R_RESOURCE_USAGE_GPU_READ);
    buffer->elemSize = element_size;
    buffer->elemCount = element_count;
    if (!GX2RCreateBuffer(buffer)) {
        if (GX2RBufferExists(buffer)) GX2RDestroyBufferEx(buffer, GX2R_RESOURCE_BIND_NONE);
        return false;
    }
    void *destination = GX2RLockBufferEx(buffer, GX2R_RESOURCE_BIND_NONE);
    if (!destination) {
        GX2RDestroyBufferEx(buffer, GX2R_RESOURCE_BIND_NONE);
        return false;
    }
    std::memcpy(destination, source, static_cast<std::size_t>(element_size) * element_count);
    GX2RUnlockBufferEx(buffer, GX2R_RESOURCE_BIND_NONE);
    return true;
}

} // namespace

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_wiiu_display_size(
    ProteusGfxGx2WiiUDisplay display, uint32_t *width_out, uint32_t *height_out) {
    if (!width_out || !height_out ||
        (display != PROTEUS_GFX_GX2_WIIU_TV && display != PROTEUS_GFX_GX2_WIIU_GAMEPAD))
        return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    const GX2ColorBuffer *color = display == PROTEUS_GFX_GX2_WIIU_TV
        ? WHBGfxGetTVColourBuffer() : WHBGfxGetDRCColourBuffer();
    if (!color || !color->surface.width || !color->surface.height || !color->surface.image)
        return PROTEUS_GFX_GX2_INVALID_STATE;
    *width_out = color->surface.width;
    *height_out = color->surface.height;
    return PROTEUS_GFX_GX2_OK;
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_wiiu_begin_frame(void) {
    // A WHBGfx frame owns the display color/depth bindings. Starting one while
    // an offscreen pass is active would make the later end call invalidate the
    // wrong surface or leave the display pass with an unexpected target.
    if (!proteus::gfx::gx2::can_begin_wiiu_frame(
            wiiu_frame_open, wiiu_display_open, active_render_target != nullptr))
        return PROTEUS_GFX_GX2_INVALID_STATE;
    WHBGfxBeginRender();
    wiiu_frame_open = true;
    return PROTEUS_GFX_GX2_OK;
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_wiiu_begin_display(
    ProteusGfxGx2WiiUDisplay display, const float clear_rgba[4]) {
    if (!proteus::gfx::gx2::can_begin_wiiu_display(
            wiiu_frame_open, wiiu_display_open, active_render_target != nullptr))
        return PROTEUS_GFX_GX2_INVALID_STATE;
    if (display != PROTEUS_GFX_GX2_WIIU_TV &&
        display != PROTEUS_GFX_GX2_WIIU_GAMEPAD)
        return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    float normalized_clear[4];
    if (!proteus::gfx::gx2::normalize_clear_rgba(clear_rgba, normalized_clear))
        return PROTEUS_GFX_GX2_INVALID_ARGUMENT;

    GX2ColorBuffer *color = display == PROTEUS_GFX_GX2_WIIU_TV
        ? WHBGfxGetTVColourBuffer() : WHBGfxGetDRCColourBuffer();
    GX2DepthBuffer *depth = display == PROTEUS_GFX_GX2_WIIU_TV
        ? WHBGfxGetTVDepthBuffer() : WHBGfxGetDRCDepthBuffer();
    if (!color || !depth || !color->surface.image || !depth->surface.image ||
        !color->surface.width || !color->surface.height)
        return PROTEUS_GFX_GX2_INVALID_STATE;
    if (display == PROTEUS_GFX_GX2_WIIU_TV) WHBGfxBeginRenderTV();
    else WHBGfxBeginRenderDRC();
    GX2SetColorBuffer(color, GX2_RENDER_TARGET_0);
    GX2SetDepthBuffer(depth);
    GX2SetViewport(0.0f, 0.0f, static_cast<float>(color->surface.width),
                   static_cast<float>(color->surface.height), 0.0f, 1.0f);
    GX2SetScissor(0, 0, color->surface.width, color->surface.height);
    GX2ClearColor(color, normalized_clear[0], normalized_clear[1],
                  normalized_clear[2], normalized_clear[3]);
    GX2ClearDepthStencilEx(depth, depth->depthClear, depth->stencilClear,
                           GX2_CLEAR_FLAGS_DEPTH | GX2_CLEAR_FLAGS_STENCIL);
    wiiu_active_display = display;
    wiiu_display_open = true;
    return PROTEUS_GFX_GX2_OK;
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_wiiu_end_display(void) {
    if (!wiiu_frame_open || !wiiu_display_open) return PROTEUS_GFX_GX2_INVALID_STATE;
    if (wiiu_active_display == PROTEUS_GFX_GX2_WIIU_TV) WHBGfxFinishRenderTV();
    else WHBGfxFinishRenderDRC();
    wiiu_display_open = false;
    return PROTEUS_GFX_GX2_OK;
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_wiiu_end_frame(void) {
    if (!wiiu_frame_open || wiiu_display_open) return PROTEUS_GFX_GX2_INVALID_STATE;
    WHBGfxFinishRender();
    wiiu_frame_open = false;
    return PROTEUS_GFX_GX2_OK;
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_set_render_state(
    const ProteusGfxGx2RenderState *state) {
    if (!state || !std::isfinite(state->viewport_x) ||
        !std::isfinite(state->viewport_y) || !std::isfinite(state->viewport_width) ||
        !std::isfinite(state->viewport_height) || !std::isfinite(state->viewport_near_z) ||
        !std::isfinite(state->viewport_far_z) || state->viewport_width <= 0.0f ||
        state->viewport_height <= 0.0f || state->viewport_near_z < 0.0f ||
        state->viewport_far_z > 1.0f || state->viewport_near_z >= state->viewport_far_z ||
        !state->scissor_width || !state->scissor_height || state->depth_test > 1u ||
        state->depth_write > 1u || state->alpha_blend > 1u) {
        return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    }
    GX2SetViewport(state->viewport_x, state->viewport_y,
                   state->viewport_width, state->viewport_height,
                   state->viewport_near_z, state->viewport_far_z);
    GX2SetScissor(state->scissor_x, state->scissor_y,
                  state->scissor_width, state->scissor_height);
    GX2SetRasterizerClipControlEx(GX2_ENABLE, GX2_ENABLE, GX2_DISABLE);
    GX2SetDepthOnlyControl(state->depth_test ? GX2_ENABLE : GX2_DISABLE,
                           state->depth_write ? GX2_ENABLE : GX2_DISABLE,
                           GX2_COMPARE_FUNC_LESS);
    GX2SetColorControl(GX2_LOGIC_OP_COPY,
                       state->alpha_blend ? 1u : 0u,
                       GX2_DISABLE, GX2_ENABLE);
    GX2SetBlendControl(GX2_RENDER_TARGET_0,
                       GX2_BLEND_MODE_SRC_ALPHA, GX2_BLEND_MODE_INV_SRC_ALPHA,
                       GX2_BLEND_COMBINE_MODE_ADD, GX2_ENABLE,
                       GX2_BLEND_MODE_ONE, GX2_BLEND_MODE_INV_SRC_ALPHA,
                       GX2_BLEND_COMBINE_MODE_ADD);
    return PROTEUS_GFX_GX2_OK;
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_prepare_color_shader(void *opaque_group) {
    return prepare_shader_group(opaque_group, false);
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_prepare_textured_shader(void *opaque_group) {
    return prepare_shader_group(opaque_group, true);
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_prepare_mvp_color_shader(void *opaque_group) {
    return prepare_shader_group(opaque_group, false, true);
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_prepare_mvp_textured_shader(void *opaque_group) {
    return prepare_shader_group(opaque_group, true, true);
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_texture_create_rgba8(
    const uint8_t *pixels, uint32_t width, uint32_t height,
    uint32_t pitch_bytes, ProteusGfxGx2Texture **texture_out) {
    if (texture_out) *texture_out = nullptr;
    const uint64_t row_bytes = static_cast<uint64_t>(width) * 4u;
    if (!pixels || !texture_out || !width || !height || pitch_bytes < row_bytes ||
        pitch_bytes % 4u || static_cast<uint64_t>(pitch_bytes) * height >
            std::numeric_limits<std::size_t>::max() || row_bytes * height >
            std::numeric_limits<uint32_t>::max()) {
        return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    }
    auto *texture = new (std::nothrow) ProteusGfxGx2Texture;
    if (!texture) return PROTEUS_GFX_GX2_OUT_OF_MEMORY;

    auto &surface = texture->native.surface;
    surface.dim = GX2_SURFACE_DIM_TEXTURE_2D;
    surface.width = width;
    surface.height = height;
    surface.depth = 1;
    surface.mipLevels = 1;
    surface.format = GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8;
    surface.aa = GX2_AA_MODE1X;
    surface.use = GX2_SURFACE_USE_TEXTURE;
    surface.tileMode = GX2_TILE_MODE_LINEAR_ALIGNED;
    texture->native.viewNumMips = 1;
    texture->native.viewNumSlices = 1;
    texture->native.compMap = 0x00010203;
    GX2CalcSurfaceSizeAndAlignment(&surface);
    const uint64_t destination_bytes = static_cast<uint64_t>(surface.pitch) * 4u * height;
    if (!surface.imageSize || !surface.alignment || surface.pitch < width ||
        destination_bytes > surface.imageSize ||
        surface.alignment > static_cast<uint32_t>(std::numeric_limits<int32_t>::max())) {
        delete texture;
        return PROTEUS_GFX_GX2_RESOURCE_ERROR;
    }
    if (!gx2_memory_budget.reserve(surface.imageSize)) {
        delete texture;
        return PROTEUS_GFX_GX2_OUT_OF_MEMORY;
    }
    GX2InitTextureRegs(&texture->native);
    surface.image = MEMAllocFromDefaultHeapEx(surface.imageSize,
                                               static_cast<int32_t>(surface.alignment));
    if (!surface.image) {
        gx2_memory_budget.release(surface.imageSize);
        delete texture;
        return PROTEUS_GFX_GX2_OUT_OF_MEMORY;
    }
    std::memset(surface.image, 0, surface.imageSize);
    auto *destination = static_cast<uint8_t *>(surface.image);
    for (uint32_t y = 0; y < height; ++y) {
        std::memcpy(destination + static_cast<std::size_t>(y) *
                        static_cast<std::size_t>(surface.pitch) * 4u,
                    pixels + static_cast<std::size_t>(y) * pitch_bytes,
                    static_cast<std::size_t>(row_bytes));
    }
    GX2Invalidate(GX2_INVALIDATE_MODE_CPU_TEXTURE, surface.image, surface.imageSize);
    GX2InitSampler(&texture->sampler, GX2_TEX_CLAMP_MODE_CLAMP,
                   GX2_TEX_XY_FILTER_MODE_LINEAR);
    texture->owns_image = true;
    texture->budget_bytes = surface.imageSize;
    *texture_out = texture;
    return PROTEUS_GFX_GX2_OK;
}

extern "C" void proteus_gfx_gx2_texture_destroy(ProteusGfxGx2Texture *texture) {
    if (!texture || texture->borrowed_view) return;
    // GX2 commands consume resources asynchronously. The C ABI exposes
    // immediate destruction rather than deferred GPU handles, so drain the
    // command queue before releasing memory that submitted draws may reference.
    GX2DrawDone();
    if (texture->owns_image && texture->native.surface.image)
        MEMFreeToDefaultHeap(texture->native.surface.image);
    gx2_memory_budget.release(texture->budget_bytes);
    delete texture;
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_texture_update_rgba8(
    ProteusGfxGx2Texture *texture, const uint8_t *pixels, uint32_t width,
    uint32_t height, uint32_t pitch_bytes) {
    if (!texture || !texture->owns_image || texture->borrowed_view ||
        !texture->native.surface.image ||
        !proteus::gfx::valid_rgba8_source(pixels, width, height, pitch_bytes) ||
        width != texture->native.surface.width || height != texture->native.surface.height)
        return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    if (samples_active_render_target(texture)) return PROTEUS_GFX_GX2_INVALID_STATE;
    GX2DrawDone();
    const uint32_t destination_pitch = texture->native.surface.pitch * 4u;
    proteus::gfx::copy_rgba8_rows(
        static_cast<uint8_t *>(texture->native.surface.image), destination_pitch,
        pixels, pitch_bytes, width, height);
    GX2Invalidate(GX2_INVALIDATE_MODE_CPU_TEXTURE,
                  texture->native.surface.image, texture->native.surface.imageSize);
    return PROTEUS_GFX_GX2_OK;
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_texture_memory_bytes(
    const ProteusGfxGx2Texture *texture, uint32_t *bytes_out) {
    if (bytes_out) *bytes_out = 0;
    if (!texture || !bytes_out || !texture->native.surface.image) {
        return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    }
    *bytes_out = texture->native.surface.imageSize;
    return PROTEUS_GFX_GX2_OK;
}

namespace {
void destroy_render_target_allocations(ProteusGfxGx2RenderTarget *target) {
    if (target->color.aaBuffer) MEMFreeToDefaultHeap(target->color.aaBuffer);
    if (target->depth.hiZPtr) MEMFreeToDefaultHeap(target->depth.hiZPtr);
    if (target->depth.surface.image) MEMFreeToDefaultHeap(target->depth.surface.image);
    if (target->color.surface.image) MEMFreeToDefaultHeap(target->color.surface.image);
}

bool setup_target_surface(GX2Surface *surface, GX2SurfaceUse use,
                          GX2SurfaceFormat format, uint32_t width, uint32_t height) {
    surface->dim = GX2_SURFACE_DIM_TEXTURE_2D;
    surface->width = width;
    surface->height = height;
    surface->depth = 1;
    surface->mipLevels = 1;
    surface->format = format;
    surface->aa = GX2_AA_MODE1X;
    surface->use = use;
    surface->tileMode = GX2_TILE_MODE_TILED_2D_THIN1;
    GX2CalcSurfaceSizeAndAlignment(surface);
    if (!surface->imageSize || !surface->alignment ||
        surface->alignment > static_cast<uint32_t>(std::numeric_limits<int32_t>::max()))
        return false;
    return true;
}

bool allocate_target_surface(GX2Surface *surface) {
    surface->image = MEMAllocFromDefaultHeapEx(surface->imageSize,
        static_cast<int32_t>(surface->alignment));
    if (!surface->image) return false;
    std::memset(surface->image, 0, surface->imageSize);
    return true;
}

void discard_target(ProteusGfxGx2RenderTarget *target) {
    destroy_render_target_allocations(target);
    gx2_memory_budget.release(target->budget_bytes);
    delete target;
}
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_render_target_create(
    uint32_t width, uint32_t height, ProteusGfxGx2RenderTarget **target_out) try {
    if (target_out) *target_out = nullptr;
    if (!target_out || !width || !height || width > 4096 || height > 4096)
        return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    auto *target = new (std::nothrow) ProteusGfxGx2RenderTarget;
    if (!target) return PROTEUS_GFX_GX2_OUT_OF_MEMORY;
    if (!setup_target_surface(&target->color.surface,
            static_cast<GX2SurfaceUse>(GX2_SURFACE_USE_TEXTURE | GX2_SURFACE_USE_COLOR_BUFFER),
            GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8, width, height) ||
        !setup_target_surface(&target->depth.surface, GX2_SURFACE_USE_DEPTH_BUFFER,
            GX2_SURFACE_FORMAT_FLOAT_D24_S8, width, height)) {
        delete target;
        return PROTEUS_GFX_GX2_RESOURCE_ERROR;
    }
    uint32_t aux_alignment = 0;
    GX2CalcColorBufferAuxInfo(&target->color, &target->color.aaSize, &aux_alignment);
    uint32_t hiz_alignment = 0;
    GX2CalcDepthBufferHiZInfo(&target->depth, &target->depth.hiZSize, &hiz_alignment);
    if ((target->color.aaSize && (!aux_alignment ||
            aux_alignment > static_cast<uint32_t>(std::numeric_limits<int32_t>::max()))) ||
        (target->depth.hiZSize && (!hiz_alignment ||
            hiz_alignment > static_cast<uint32_t>(std::numeric_limits<int32_t>::max())))) {
        delete target;
        return PROTEUS_GFX_GX2_RESOURCE_ERROR;
    }
    target->allocation_bytes = static_cast<uint64_t>(target->color.surface.imageSize) +
        target->depth.surface.imageSize + target->color.aaSize + target->depth.hiZSize;
    if (target->allocation_bytes > std::numeric_limits<uint32_t>::max() ||
        !gx2_memory_budget.reserve(target->allocation_bytes)) {
        delete target;
        return PROTEUS_GFX_GX2_OUT_OF_MEMORY;
    }
    target->budget_bytes = static_cast<uint32_t>(target->allocation_bytes);

    if (!allocate_target_surface(&target->color.surface) ||
        !allocate_target_surface(&target->depth.surface)) {
        discard_target(target);
        return PROTEUS_GFX_GX2_OUT_OF_MEMORY;
    }
    if (target->color.aaSize) {
        target->color.aaBuffer = MEMAllocFromDefaultHeapEx(target->color.aaSize,
            static_cast<int32_t>(aux_alignment));
        if (!target->color.aaBuffer) {
            discard_target(target);
            return PROTEUS_GFX_GX2_OUT_OF_MEMORY;
        }
        std::memset(target->color.aaBuffer, 0, target->color.aaSize);
    }
    if (target->depth.hiZSize) {
        target->depth.hiZPtr = MEMAllocFromDefaultHeapEx(target->depth.hiZSize,
            static_cast<int32_t>(hiz_alignment));
        if (!target->depth.hiZPtr) {
            discard_target(target);
            return PROTEUS_GFX_GX2_OUT_OF_MEMORY;
        }
        std::memset(target->depth.hiZPtr, 0, target->depth.hiZSize);
    }
    target->color.viewMip = 0;
    target->color.viewFirstSlice = 0;
    target->color.viewNumSlices = 1;
    target->depth.viewMip = 0;
    target->depth.viewFirstSlice = 0;
    target->depth.viewNumSlices = 1;
    target->depth.depthClear = 1.0f;
    GX2InitColorBufferRegs(&target->color);
    GX2InitDepthBufferRegs(&target->depth);
    GX2InitDepthBufferHiZEnable(&target->depth, target->depth.hiZPtr ? GX2_TRUE : GX2_FALSE);
    target->texture.native.surface = target->color.surface;
    target->texture.native.viewFirstMip = 0;
    target->texture.native.viewNumMips = 1;
    target->texture.native.viewFirstSlice = 0;
    target->texture.native.viewNumSlices = 1;
    target->texture.native.compMap = 0x00010203;
    GX2InitTextureRegs(&target->texture.native);
    GX2InitSampler(&target->texture.sampler, GX2_TEX_CLAMP_MODE_CLAMP,
                   GX2_TEX_XY_FILTER_MODE_LINEAR);
    target->texture.borrowed_view = true;
    *target_out = target;
    return PROTEUS_GFX_GX2_OK;
} catch (...) { return PROTEUS_GFX_GX2_OUT_OF_MEMORY; }

extern "C" void proteus_gfx_gx2_render_target_destroy(ProteusGfxGx2RenderTarget *target) {
    if (!target || target == active_render_target) return;
    // Keep the target's image/depth allocations alive until prior GPU work is
    // finished, including draws submitted after the last explicit pass end.
    GX2DrawDone();
    destroy_render_target_allocations(target);
    gx2_memory_budget.release(target->budget_bytes);
    delete target;
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_render_target_begin(
    ProteusGfxGx2RenderTarget *target, const float clear_rgba[4]) {
    if (!target || !clear_rgba) return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    // Offscreen targets and WHBGfx display passes both mutate global GX2
    // color/depth bindings. The current API has no stack to restore nested
    // surfaces, so reject the transition before changing GPU state.
    if (!proteus::gfx::gx2::can_begin_render_target(
            wiiu_frame_open, wiiu_display_open, active_render_target != nullptr))
        return PROTEUS_GFX_GX2_INVALID_STATE;
    float normalized_clear[4];
    if (!proteus::gfx::gx2::normalize_clear_rgba(clear_rgba, normalized_clear))
        return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    GX2SetColorBuffer(&target->color, GX2_RENDER_TARGET_0);
    GX2SetDepthBuffer(&target->depth);
    GX2SetViewport(0.0f, 0.0f, static_cast<float>(target->color.surface.width),
        static_cast<float>(target->color.surface.height), 0.0f, 1.0f);
    GX2SetScissor(0, 0, target->color.surface.width, target->color.surface.height);
    GX2SetRasterizerClipControlEx(GX2_ENABLE, GX2_ENABLE, GX2_DISABLE);
    GX2SetDepthOnlyControl(GX2_ENABLE, GX2_ENABLE, GX2_COMPARE_FUNC_LESS);
    GX2ClearColor(&target->color, normalized_clear[0], normalized_clear[1],
                  normalized_clear[2], normalized_clear[3]);
    GX2ClearDepthStencilEx(&target->depth, 1.0f, 0, GX2_CLEAR_FLAGS_DEPTH);
    target->active = true;
    active_render_target = target;
    return PROTEUS_GFX_GX2_OK;
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_render_target_end(
    ProteusGfxGx2RenderTarget *target) {
    if (!target || target != active_render_target || !target->active)
        return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    GX2DrawDone();
    GX2Invalidate(static_cast<GX2InvalidateMode>(GX2_INVALIDATE_MODE_COLOR_BUFFER |
        GX2_INVALIDATE_MODE_TEXTURE), target->color.surface.image,
        target->color.surface.imageSize);
    target->active = false;
    active_render_target = nullptr;
    return PROTEUS_GFX_GX2_OK;
}

extern "C" ProteusGfxGx2Texture *proteus_gfx_gx2_render_target_texture(
    ProteusGfxGx2RenderTarget *target) {
    return target ? &target->texture : nullptr;
}

extern "C" uint64_t proteus_gfx_gx2_render_target_memory_bytes(
    const ProteusGfxGx2RenderTarget *target) {
    return target ? target->allocation_bytes : 0;
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_draw_triangles_clip(
    void *opaque_group, const ProteusGfxVertex3D *vertices, uint32_t vertex_count,
    const uint32_t *indices, uint32_t index_count) {
    if (!opaque_group || !validate_geometry(vertices, vertex_count, indices, index_count)) {
        return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    }
    auto *group = static_cast<WHBGfxShaderGroup *>(opaque_group);
    if (!valid_shader_group(group)) {
        return PROTEUS_GFX_GX2_INVALID_SHADER_GROUP;
    }

    const uint32_t vertex_bytes = vertex_count * static_cast<uint32_t>(sizeof(*vertices));
    const uint32_t index_bytes = index_count * static_cast<uint32_t>(sizeof(*indices));
    GX2Invalidate(GX2_INVALIDATE_MODE_CPU_ATTRIBUTE_BUFFER,
                  const_cast<ProteusGfxVertex3D *>(vertices), vertex_bytes);
    GX2Invalidate(GX2_INVALIDATE_MODE_CPU_ATTRIBUTE_BUFFER,
                  const_cast<uint32_t *>(indices), index_bytes);

    bind_shader_group(group);
    GX2SetAttribBuffer(0, vertex_bytes, sizeof(*vertices), vertices);
    GX2DrawIndexedEx(GX2_PRIMITIVE_MODE_TRIANGLES, index_count,
                     GX2_INDEX_TYPE_U32, indices, 0, 1);
    return PROTEUS_GFX_GX2_OK;
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_mesh_create(
    const ProteusGfxVertex3D *vertices, uint32_t vertex_count,
    const uint32_t *indices, uint32_t index_count,
    ProteusGfxGx2Mesh **mesh_out) {
    if (mesh_out) *mesh_out = nullptr;
    if (!mesh_out || !validate_geometry(vertices, vertex_count, indices, index_count)) {
        return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    }
    const uint64_t requested_bytes = static_cast<uint64_t>(vertex_count) * sizeof(*vertices) +
                                     static_cast<uint64_t>(index_count) * sizeof(*indices);
    if (!gx2_memory_budget.reserve(requested_bytes))
        return PROTEUS_GFX_GX2_OUT_OF_MEMORY;
    auto *mesh = new (std::nothrow) ProteusGfxGx2Mesh;
    if (!mesh) {
        gx2_memory_budget.release(requested_bytes);
        return PROTEUS_GFX_GX2_OUT_OF_MEMORY;
    }
    mesh->budget_bytes = static_cast<uint32_t>(requested_bytes);
    mesh->index_count = index_count;
    const bool vertex_ok = create_buffer(&mesh->vertices, GX2R_RESOURCE_BIND_VERTEX_BUFFER,
                                         sizeof(*vertices), vertex_count, vertices);
    const bool index_ok = vertex_ok && create_buffer(&mesh->indices, GX2R_RESOURCE_BIND_INDEX_BUFFER,
                                                     sizeof(*indices), index_count, indices);
    if (!vertex_ok || !index_ok) {
        release_mesh_buffers(mesh);
        gx2_memory_budget.release(mesh->budget_bytes);
        delete mesh;
        return PROTEUS_GFX_GX2_RESOURCE_ERROR;
    }
    const uint64_t allocation_bytes = static_cast<uint64_t>(GX2RGetBufferAllocationSize(
        &mesh->vertices)) + GX2RGetBufferAllocationSize(&mesh->indices);
    if (allocation_bytes > std::numeric_limits<uint32_t>::max() ||
        (allocation_bytes > mesh->budget_bytes &&
         !gx2_memory_budget.reserve(allocation_bytes - mesh->budget_bytes))) {
        release_mesh_buffers(mesh);
        gx2_memory_budget.release(mesh->budget_bytes);
        delete mesh;
        return PROTEUS_GFX_GX2_OUT_OF_MEMORY;
    }
    if (allocation_bytes < mesh->budget_bytes)
        gx2_memory_budget.release(mesh->budget_bytes - allocation_bytes);
    mesh->budget_bytes = static_cast<uint32_t>(allocation_bytes);
    *mesh_out = mesh;
    return PROTEUS_GFX_GX2_OK;
}

extern "C" void proteus_gfx_gx2_mesh_destroy(ProteusGfxGx2Mesh *mesh) {
    if (!mesh) return;
    // GX2R buffers may still be referenced by queued indexed draws.
    GX2DrawDone();
    release_mesh_buffers(mesh);
    gx2_memory_budget.release(mesh->budget_bytes);
    delete mesh;
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_mesh_memory_bytes(
    const ProteusGfxGx2Mesh *mesh, uint64_t *bytes_out) {
    if (bytes_out) *bytes_out = 0;
    if (!mesh || !bytes_out || !GX2RBufferExists(const_cast<GX2RBuffer *>(&mesh->vertices)) ||
        !GX2RBufferExists(const_cast<GX2RBuffer *>(&mesh->indices))) {
        return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    }
    *bytes_out = static_cast<uint64_t>(GX2RGetBufferAllocationSize(
                      const_cast<GX2RBuffer *>(&mesh->vertices))) +
                 GX2RGetBufferAllocationSize(const_cast<GX2RBuffer *>(&mesh->indices));
    return PROTEUS_GFX_GX2_OK;
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_draw_mesh_clip(
    void *opaque_group, const ProteusGfxGx2Mesh *mesh) {
    if (!opaque_group || !mesh) return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    auto *group = static_cast<WHBGfxShaderGroup *>(opaque_group);
    if (!valid_shader_group(group) ||
        !GX2RBufferExists(const_cast<GX2RBuffer *>(&mesh->vertices)) ||
        !GX2RBufferExists(const_cast<GX2RBuffer *>(&mesh->indices))) {
        return PROTEUS_GFX_GX2_INVALID_SHADER_GROUP;
    }
    bind_shader_group(group);
    GX2RSetAttributeBuffer(const_cast<GX2RBuffer *>(&mesh->vertices), 0,
                           sizeof(ProteusGfxVertex3D), 0);
    GX2RDrawIndexed(GX2_PRIMITIVE_MODE_TRIANGLES,
                    const_cast<GX2RBuffer *>(&mesh->indices), GX2_INDEX_TYPE_U32,
                    mesh->index_count, 0, 0, 1);
    return PROTEUS_GFX_GX2_OK;
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_draw_mesh_textured_clip(
    void *opaque_group, const ProteusGfxGx2Mesh *mesh,
    const ProteusGfxGx2Texture *texture) {
    return proteus_gfx_gx2_draw_mesh_textured_clip_range(
        opaque_group, mesh, texture, 0, mesh ? mesh->index_count : 0);
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_draw_mesh_textured_clip_range(
    void *opaque_group, const ProteusGfxGx2Mesh *mesh,
    const ProteusGfxGx2Texture *texture, uint32_t first_index,
    uint32_t index_count) {
    if (!opaque_group || !mesh || !texture || !texture->native.surface.image) {
        return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    }
    if (!index_count || index_count % 3 != 0 || first_index > mesh->index_count ||
        index_count > mesh->index_count - first_index ||
        first_index > std::numeric_limits<uint32_t>::max() / sizeof(uint32_t)) {
        return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    }
    if (samples_active_render_target(texture)) return PROTEUS_GFX_GX2_INVALID_STATE;
    auto *group = static_cast<WHBGfxShaderGroup *>(opaque_group);
    if (!valid_shader_group(group) ||
        !GX2RBufferExists(const_cast<GX2RBuffer *>(&mesh->vertices)) ||
        !GX2RBufferExists(const_cast<GX2RBuffer *>(&mesh->indices))) {
        return PROTEUS_GFX_GX2_INVALID_SHADER_GROUP;
    }
    const GX2SamplerVar *sampler = find_pixel_sampler(group->pixelShader, "uTexture");
    if (!sampler) return PROTEUS_GFX_GX2_INVALID_SHADER_GROUP;
    bind_shader_group(group);
    GX2RSetAttributeBuffer(const_cast<GX2RBuffer *>(&mesh->vertices), 0,
                           sizeof(ProteusGfxVertex3D), 0);
    GX2SetPixelTexture(&texture->native, sampler->location);
    GX2SetPixelSampler(&texture->sampler, sampler->location);
    GX2RDrawIndexed(GX2_PRIMITIVE_MODE_TRIANGLES,
                    const_cast<GX2RBuffer *>(&mesh->indices), GX2_INDEX_TYPE_U32,
                    index_count, first_index * sizeof(uint32_t), 0, 1);
    return PROTEUS_GFX_GX2_OK;
}

namespace {

ProteusGfxGx2Result draw_mesh_mvp(void *opaque_group, const ProteusGfxGx2Mesh *mesh,
                                  const ProteusGfxGx2Texture *texture,
                                  const float mvp_column_major[16]) {
    if (!opaque_group || !mesh || !mvp_column_major ||
        (texture && !texture->native.surface.image)) {
        return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    }
    if (samples_active_render_target(texture)) return PROTEUS_GFX_GX2_INVALID_STATE;
    for (uint32_t i = 0; i < 16; ++i) {
        if (!std::isfinite(mvp_column_major[i])) return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    }
    auto *group = static_cast<WHBGfxShaderGroup *>(opaque_group);
    if (!valid_shader_group(group) ||
        !GX2RBufferExists(const_cast<GX2RBuffer *>(&mesh->vertices)) ||
        !GX2RBufferExists(const_cast<GX2RBuffer *>(&mesh->indices))) {
        return PROTEUS_GFX_GX2_INVALID_SHADER_GROUP;
    }
    const GX2UniformBlock *block = find_vertex_uniform_block(
        group->vertexShader, "ProteusTransforms");
    if (!block || block->size != sizeof(float) * 16u) {
        return PROTEUS_GFX_GX2_INVALID_SHADER_GROUP;
    }
    const GX2SamplerVar *sampler = texture
        ? find_pixel_sampler(group->pixelShader, "uTexture") : nullptr;
    if (texture && !sampler) return PROTEUS_GFX_GX2_INVALID_SHADER_GROUP;

    alignas(16) float matrix[16];
    std::memcpy(matrix, mvp_column_major, sizeof(matrix));
    bind_shader_group(group);
    GX2SetVertexUniformBlock(block->offset, block->size, matrix);
    GX2RSetAttributeBuffer(const_cast<GX2RBuffer *>(&mesh->vertices), 0,
                           sizeof(ProteusGfxVertex3D), 0);
    if (texture) {
        GX2SetPixelTexture(&texture->native, sampler->location);
        GX2SetPixelSampler(&texture->sampler, sampler->location);
    }
    GX2RDrawIndexed(GX2_PRIMITIVE_MODE_TRIANGLES,
                    const_cast<GX2RBuffer *>(&mesh->indices), GX2_INDEX_TYPE_U32,
                    mesh->index_count, 0, 0, 1);
    return PROTEUS_GFX_GX2_OK;
}

} // namespace

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_draw_mesh_mvp(
    void *opaque_group, const ProteusGfxGx2Mesh *mesh,
    const float mvp_column_major[16]) {
    return draw_mesh_mvp(opaque_group, mesh, nullptr, mvp_column_major);
}

extern "C" ProteusGfxGx2Result proteus_gfx_gx2_draw_mesh_textured_mvp(
    void *opaque_group, const ProteusGfxGx2Mesh *mesh,
    const ProteusGfxGx2Texture *texture, const float mvp_column_major[16]) {
    if (!texture) return PROTEUS_GFX_GX2_INVALID_ARGUMENT;
    return draw_mesh_mvp(opaque_group, mesh, texture, mvp_column_major);
}
