#include <proteus/gfx.h>
#include <proteus/gfx_sdl2.h>
#if defined(PROTEUS_GFX_FACADE_OPENGL)
#include <proteus/gfx_opengl.h>
#endif

#include <SDL.h>

#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <vector>

struct ProteusGfxTexture;
struct ProteusGfxMesh;

struct ProteusGfxDevice {
    ProteusGfxBackendId backend = PROTEUS_GFX_BACKEND_ID_SDL2;
    SDL_Renderer *renderer = nullptr; // borrowed
#if defined(PROTEUS_GFX_FACADE_OPENGL)
    ProteusGfxOpenGL *opengl = nullptr;
#endif
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t draw_width = 0;
    uint32_t draw_height = 0;
    ProteusGfxTexture *active_render_target = nullptr;
    SDL_Texture *previous_sdl_target = nullptr;
    ProteusGfxBlendMode blend_mode = PROTEUS_GFX_BLEND_DISABLED;
    ProteusGfxTexture *textures = nullptr;
    ProteusGfxMesh *meshes = nullptr;
    bool alpha_blend_supported = false;
    bool depth_test_supported = false;
    bool render_targets_supported = false;
};

struct ProteusGfxTexture {
    ProteusGfxDevice *owner = nullptr;
    void *native = nullptr;
    uint32_t width = 0;
    uint32_t height = 0;
    void *target_native = nullptr;
    bool is_render_target = false;
    ProteusGfxTexture *next = nullptr;
};

struct ProteusGfxMesh {
    ProteusGfxDevice *owner = nullptr;
    bool is_3d = false;
    std::vector<ProteusGfxVertex2D> vertices_2d;
    std::vector<ProteusGfxVertex3D> vertices_3d;
    std::vector<uint32_t> indices;
    ProteusGfxMesh *next = nullptr;
};

namespace {

ProteusGfxResult map_result(ProteusGfxSdl2Result result) {
    switch (result) {
    case PROTEUS_GFX_SDL2_OK: return PROTEUS_GFX_OK;
    case PROTEUS_GFX_SDL2_INVALID_ARGUMENT: return PROTEUS_GFX_INVALID_ARGUMENT;
    case PROTEUS_GFX_SDL2_UNSUPPORTED: return PROTEUS_GFX_UNSUPPORTED;
    default: return PROTEUS_GFX_COMMAND_ERROR;
    }
}

#if defined(PROTEUS_GFX_FACADE_OPENGL)
ProteusGfxResult map_opengl_result(ProteusGfxOpenGLResult result) {
    switch (result) {
    case PROTEUS_GFX_OPENGL_OK: return PROTEUS_GFX_OK;
    case PROTEUS_GFX_OPENGL_INVALID_ARGUMENT: return PROTEUS_GFX_INVALID_ARGUMENT;
    case PROTEUS_GFX_OPENGL_UNSUPPORTED: return PROTEUS_GFX_UNSUPPORTED;
    default: return PROTEUS_GFX_COMMAND_ERROR;
    }
}
#endif

SDL_BlendMode sdl_blend_mode(ProteusGfxBlendMode mode) {
    return mode == PROTEUS_GFX_BLEND_ALPHA ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE;
}

void *native_texture(ProteusGfxDevice *device, ProteusGfxTexture *texture) {
    return texture && texture->owner == device ? texture->native : nullptr;
}

template <typename Vertex>
bool valid_mesh_data(const Vertex *vertices, uint32_t vertex_count,
                     const uint32_t *indices, uint32_t index_count) {
    if (!vertices || !indices || vertex_count == 0 || index_count == 0 || index_count % 3u ||
        vertex_count > static_cast<uint32_t>(INT32_MAX) || index_count > static_cast<uint32_t>(INT32_MAX))
        return false;
    for (uint32_t i = 0; i < index_count; ++i)
        if (indices[i] >= vertex_count) return false;
    return true;
}

bool valid_mesh_vertices(const ProteusGfxVertex2D *vertices, uint32_t count) {
    for (uint32_t i = 0; i < count; ++i)
        if (!std::isfinite(vertices[i].x) || !std::isfinite(vertices[i].y) ||
            !std::isfinite(vertices[i].u) || !std::isfinite(vertices[i].v)) return false;
    return true;
}

bool valid_mesh_vertices(const ProteusGfxVertex3D *vertices, uint32_t count) {
    for (uint32_t i = 0; i < count; ++i)
        if (!std::isfinite(vertices[i].x) || !std::isfinite(vertices[i].y) ||
            !std::isfinite(vertices[i].z) || !std::isfinite(vertices[i].u) ||
            !std::isfinite(vertices[i].v)) return false;
    return true;
}

void *native_texture_for_device(ProteusGfxDevice *device, void *texture_handle) {
    if (!texture_handle) return nullptr;
    return native_texture(device, static_cast<ProteusGfxTexture *>(texture_handle));
}

} // namespace

extern "C" ProteusGfxResult proteus_gfx_create_sdl2(
    void *renderer_handle, ProteusGfxDevice **device_out)
#if defined(__cpp_exceptions)
    try
#endif
{
    if (device_out) *device_out = nullptr;
    if (!renderer_handle || !device_out) return PROTEUS_GFX_INVALID_ARGUMENT;
    int width = 0, height = 0;
    SDL_BlendMode blend_mode = SDL_BLENDMODE_NONE;
    auto *renderer = static_cast<SDL_Renderer *>(renderer_handle);
    if (SDL_GetRendererOutputSize(renderer, &width, &height) < 0 || width <= 0 || height <= 0 ||
        SDL_GetRenderDrawBlendMode(renderer, &blend_mode) < 0)
        return PROTEUS_GFX_RESOURCE_ERROR;
    const bool alpha_blend_supported = SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND) == 0;
    if (SDL_SetRenderDrawBlendMode(renderer, blend_mode == SDL_BLENDMODE_BLEND ?
            SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE) < 0)
        return PROTEUS_GFX_RESOURCE_ERROR;
    auto *device = new (std::nothrow) ProteusGfxDevice;
    if (!device) return PROTEUS_GFX_RESOURCE_ERROR;
    device->renderer = renderer;
    device->width = static_cast<uint32_t>(width);
    device->height = static_cast<uint32_t>(height);
    device->draw_width = device->width;
    device->draw_height = device->height;
    device->blend_mode = blend_mode == SDL_BLENDMODE_BLEND ?
        PROTEUS_GFX_BLEND_ALPHA : PROTEUS_GFX_BLEND_DISABLED;
    device->alpha_blend_supported = alpha_blend_supported;
    device->render_targets_supported = SDL_RenderTargetSupported(renderer) == SDL_TRUE;
    *device_out = device;
    return PROTEUS_GFX_OK;
#if defined(__cpp_exceptions)
} catch (...) { return PROTEUS_GFX_RESOURCE_ERROR; }
#else
}
#endif

#if defined(PROTEUS_GFX_FACADE_OPENGL)
extern "C" ProteusGfxResult proteus_gfx_create_opengl(
    void *window_handle, ProteusGfxDevice **device_out)
#if defined(__cpp_exceptions)
    try
#endif
{
    if (device_out) *device_out = nullptr;
    if (!window_handle || !device_out) return PROTEUS_GFX_INVALID_ARGUMENT;
    ProteusGfxOpenGL *renderer = nullptr;
    const auto create_result = proteus_gfx_opengl_create(window_handle, &renderer);
    if (create_result != PROTEUS_GFX_OPENGL_OK) return map_opengl_result(create_result);
    int width = 0, height = 0;
    SDL_GL_GetDrawableSize(static_cast<SDL_Window *>(window_handle), &width, &height);
    if (width <= 0 || height <= 0) {
        proteus_gfx_opengl_destroy(renderer);
        return PROTEUS_GFX_RESOURCE_ERROR;
    }
    auto *device = new (std::nothrow) ProteusGfxDevice;
    if (!device) {
        proteus_gfx_opengl_destroy(renderer);
        return PROTEUS_GFX_RESOURCE_ERROR;
    }
    device->backend = PROTEUS_GFX_BACKEND_ID_OPENGL33;
    device->opengl = renderer;
    device->width = static_cast<uint32_t>(width);
    device->height = static_cast<uint32_t>(height);
    device->draw_width = device->width;
    device->draw_height = device->height;
    device->alpha_blend_supported = true;
    device->depth_test_supported = proteus_gfx_opengl_has_depth_buffer(renderer) != 0;
    device->render_targets_supported = true;
    *device_out = device;
    return PROTEUS_GFX_OK;
#if defined(__cpp_exceptions)
} catch (...) { return PROTEUS_GFX_RESOURCE_ERROR; }
#else
}
#endif
#else
extern "C" ProteusGfxResult proteus_gfx_create_opengl(
    void *window_handle, ProteusGfxDevice **device_out) {
    (void)window_handle;
    if (device_out) *device_out = nullptr;
    return device_out ? PROTEUS_GFX_UNSUPPORTED : PROTEUS_GFX_INVALID_ARGUMENT;
}
#endif

extern "C" void proteus_gfx_destroy(ProteusGfxDevice *device) {
    if (!device) return;
    if (device->backend == PROTEUS_GFX_BACKEND_ID_SDL2 && device->active_render_target)
        SDL_SetRenderTarget(device->renderer, device->previous_sdl_target);
    auto *mesh = device->meshes;
    while (mesh) {
        auto *next = mesh->next;
        delete mesh;
        mesh = next;
    }
    auto *texture = device->textures;
    while (texture) {
        auto *next = texture->next;
#if defined(PROTEUS_GFX_FACADE_OPENGL)
        if (device->backend == PROTEUS_GFX_BACKEND_ID_OPENGL33 && texture->is_render_target)
            proteus_gfx_opengl_destroy_render_target(device->opengl, texture->target_native);
        else if (device->backend == PROTEUS_GFX_BACKEND_ID_OPENGL33)
            proteus_gfx_opengl_destroy_texture(device->opengl, texture->native);
        else
#endif
        proteus_gfx_sdl2_destroy_texture(texture->native);
        delete texture;
        texture = next;
    }
#if defined(PROTEUS_GFX_FACADE_OPENGL)
    if (device->opengl) proteus_gfx_opengl_destroy(device->opengl);
#endif
    delete device;
}

extern "C" ProteusGfxResult proteus_gfx_get_capabilities_v1(
    const ProteusGfxDevice *device, ProteusGfxCapabilitiesV1 *capabilities) {
    if (!device || !capabilities || capabilities->struct_size < sizeof(*capabilities))
        return PROTEUS_GFX_INVALID_ARGUMENT;
    uint64_t supported = PROTEUS_GFX_CAP_RGBA8_TEXTURES | PROTEUS_GFX_CAP_PRESENT;
    supported |= PROTEUS_GFX_CAP_STATIC_MESHES;
    if (device->alpha_blend_supported) supported |= PROTEUS_GFX_CAP_ALPHA_BLEND;
#if defined(PROTEUS_GFX_FACADE_OPENGL)
    if (device->backend == PROTEUS_GFX_BACKEND_ID_OPENGL33) {
        supported |= PROTEUS_GFX_CAP_RENDER_TARGETS;
        supported |= PROTEUS_GFX_CAP_COLORED_TRIANGLES_2D |
            PROTEUS_GFX_CAP_TEXTURED_TRIANGLES_2D | PROTEUS_GFX_CAP_MVP_TRIANGLES_3D;
        if (device->depth_test_supported) supported |= PROTEUS_GFX_CAP_DEPTH_TEST;
    } else
#endif
    {
#if SDL_VERSION_ATLEAST(2, 0, 18)
        supported |= PROTEUS_GFX_CAP_COLORED_TRIANGLES_2D |
            PROTEUS_GFX_CAP_TEXTURED_TRIANGLES_2D | PROTEUS_GFX_CAP_MVP_TRIANGLES_3D;
#endif
    }
    uint64_t unsupported = PROTEUS_GFX_CAP_DEPTH_TEST |
        PROTEUS_GFX_CAP_PROGRAMMABLE_PIPELINES | PROTEUS_GFX_CAP_GPU_IDLE_WAIT;
    if (!device->render_targets_supported)
        unsupported |= PROTEUS_GFX_CAP_RENDER_TARGETS;
    else
        supported |= PROTEUS_GFX_CAP_RENDER_TARGETS;
    if (!device->alpha_blend_supported) unsupported |= PROTEUS_GFX_CAP_ALPHA_BLEND;
#if !SDL_VERSION_ATLEAST(2, 0, 18)
    if (device->backend == PROTEUS_GFX_BACKEND_ID_SDL2)
        unsupported |= PROTEUS_GFX_CAP_COLORED_TRIANGLES_2D |
            PROTEUS_GFX_CAP_TEXTURED_TRIANGLES_2D | PROTEUS_GFX_CAP_MVP_TRIANGLES_3D;
#endif
#if defined(PROTEUS_GFX_FACADE_OPENGL)
    if (device->backend == PROTEUS_GFX_BACKEND_ID_OPENGL33 && device->depth_test_supported)
        unsupported &= ~static_cast<uint64_t>(PROTEUS_GFX_CAP_DEPTH_TEST);
#endif
    *capabilities = ProteusGfxCapabilitiesV1{
        sizeof(ProteusGfxCapabilitiesV1), 1, static_cast<uint32_t>(device->backend),
        device->width, device->height,
        supported, unsupported};
    return PROTEUS_GFX_OK;
}

extern "C" ProteusGfxResult proteus_gfx_texture_create_rgba8(
    ProteusGfxDevice *device, const uint8_t *pixels, uint32_t width,
    uint32_t height, uint32_t pitch_bytes, void **texture_out)
#if defined(__cpp_exceptions)
    try
#endif
{
    if (texture_out) *texture_out = nullptr;
    if (!device || !texture_out) return PROTEUS_GFX_INVALID_ARGUMENT;
    auto *texture = new (std::nothrow) ProteusGfxTexture;
    if (!texture) return PROTEUS_GFX_RESOURCE_ERROR;
    ProteusGfxResult result = PROTEUS_GFX_OK;
#if defined(PROTEUS_GFX_FACADE_OPENGL)
    if (device->backend == PROTEUS_GFX_BACKEND_ID_OPENGL33) {
        result = map_opengl_result(proteus_gfx_opengl_create_texture_rgba8(device->opengl,
            pixels, width, height, pitch_bytes, &texture->native));
    } else
#endif
    {
    const auto sdl_result = proteus_gfx_sdl2_create_texture_rgba8(device->renderer, pixels,
        width, height, pitch_bytes, &texture->native);
    if (sdl_result != PROTEUS_GFX_SDL2_OK) {
        delete texture;
        return map_result(sdl_result);
    }
    }
    if (!texture->native) {
        delete texture;
        return result == PROTEUS_GFX_OK ? PROTEUS_GFX_RESOURCE_ERROR : result;
    }
    texture->owner = device;
#if defined(PROTEUS_GFX_FACADE_OPENGL)
    if (device->backend == PROTEUS_GFX_BACKEND_ID_SDL2)
#endif
    if (SDL_SetTextureBlendMode(static_cast<SDL_Texture *>(texture->native),
            sdl_blend_mode(device->blend_mode)) < 0) {
#if defined(PROTEUS_GFX_FACADE_OPENGL)
        if (device->backend == PROTEUS_GFX_BACKEND_ID_OPENGL33)
            proteus_gfx_opengl_destroy_texture(device->opengl, texture->native);
        else
#endif
        proteus_gfx_sdl2_destroy_texture(texture->native);
        delete texture;
        return PROTEUS_GFX_RESOURCE_ERROR;
    }
    texture->width = width;
    texture->height = height;
    texture->next = device->textures;
    device->textures = texture;
    *texture_out = texture;
    return PROTEUS_GFX_OK;
#if defined(__cpp_exceptions)
} catch (...) { return PROTEUS_GFX_RESOURCE_ERROR; }
#else
}
#endif

extern "C" ProteusGfxResult proteus_gfx_texture_update_rgba8(
    ProteusGfxDevice *device, void *texture_handle, const uint8_t *pixels,
    uint32_t width, uint32_t height, uint32_t pitch_bytes) {
    if (!device || !texture_handle) return PROTEUS_GFX_INVALID_ARGUMENT;
    auto *texture = static_cast<ProteusGfxTexture *>(texture_handle);
    auto *native = native_texture(device, texture);
    if (!native || texture->is_render_target) return PROTEUS_GFX_INVALID_ARGUMENT;
    if (width != texture->width || height != texture->height) return PROTEUS_GFX_INVALID_ARGUMENT;
#if defined(PROTEUS_GFX_FACADE_OPENGL)
    if (device->backend == PROTEUS_GFX_BACKEND_ID_OPENGL33) {
        void *replacement = nullptr;
        const auto result = map_opengl_result(proteus_gfx_opengl_create_texture_rgba8(
            device->opengl, pixels, width, height, pitch_bytes, &replacement));
        if (result != PROTEUS_GFX_OK) return result;
        proteus_gfx_opengl_destroy_texture(device->opengl, texture->native);
        texture->native = replacement;
        return PROTEUS_GFX_OK;
    }
#endif
    return map_result(proteus_gfx_sdl2_update_texture_rgba8(native, pixels, width, height, pitch_bytes));
}

extern "C" void proteus_gfx_texture_destroy(
    ProteusGfxDevice *device, void *texture_handle) {
    if (!device || !texture_handle) return;
    auto *texture = static_cast<ProteusGfxTexture *>(texture_handle);
    if (texture->owner != device) return;
    if (device->active_render_target == texture) return;
    auto **cursor = &device->textures;
    while (*cursor && *cursor != texture) cursor = &(*cursor)->next;
    if (!*cursor) return;
    *cursor = texture->next;
#if defined(PROTEUS_GFX_FACADE_OPENGL)
    if (device->backend == PROTEUS_GFX_BACKEND_ID_OPENGL33 && texture->is_render_target)
        proteus_gfx_opengl_destroy_render_target(device->opengl, texture->target_native);
    else if (device->backend == PROTEUS_GFX_BACKEND_ID_OPENGL33)
        proteus_gfx_opengl_destroy_texture(device->opengl, texture->native);
    else
#endif
    proteus_gfx_sdl2_destroy_texture(texture->native);
    delete texture;
}

extern "C" ProteusGfxResult proteus_gfx_render_target_create_rgba8(
    ProteusGfxDevice *device, uint32_t width, uint32_t height, void **target_out)
#if defined(__cpp_exceptions)
    try
#endif
{
    if (target_out) *target_out = nullptr;
    if (!device || !target_out || !width || !height) return PROTEUS_GFX_INVALID_ARGUMENT;
#if defined(PROTEUS_GFX_FACADE_OPENGL)
    if (device->backend == PROTEUS_GFX_BACKEND_ID_OPENGL33) {
        auto *target = new (std::nothrow) ProteusGfxTexture;
        if (!target) return PROTEUS_GFX_RESOURCE_ERROR;
        const auto result = map_opengl_result(proteus_gfx_opengl_create_render_target_rgba8(
            device->opengl, width, height, &target->target_native, &target->native));
        if (result != PROTEUS_GFX_OK) { delete target; return result; }
        target->owner = device;
        target->width = width;
        target->height = height;
        target->is_render_target = true;
        target->next = device->textures;
        device->textures = target;
        *target_out = target;
        return PROTEUS_GFX_OK;
    }
#endif
    if (device->backend == PROTEUS_GFX_BACKEND_ID_SDL2 && device->render_targets_supported) {
        if (width > static_cast<uint32_t>(INT_MAX) || height > static_cast<uint32_t>(INT_MAX))
            return PROTEUS_GFX_INVALID_ARGUMENT;
        auto *native = SDL_CreateTexture(device->renderer, SDL_PIXELFORMAT_RGBA32,
            SDL_TEXTUREACCESS_TARGET, static_cast<int>(width), static_cast<int>(height));
        if (!native) return PROTEUS_GFX_RESOURCE_ERROR;
        if (SDL_SetTextureBlendMode(native, sdl_blend_mode(device->blend_mode)) < 0) {
            SDL_DestroyTexture(native);
            return PROTEUS_GFX_RESOURCE_ERROR;
        }
        auto *target = new (std::nothrow) ProteusGfxTexture;
        if (!target) { SDL_DestroyTexture(native); return PROTEUS_GFX_RESOURCE_ERROR; }
        target->owner = device;
        target->native = native;
        target->target_native = native;
        target->width = width;
        target->height = height;
        target->is_render_target = true;
        target->next = device->textures;
        device->textures = target;
        *target_out = target;
        return PROTEUS_GFX_OK;
    }
    return PROTEUS_GFX_UNSUPPORTED;
#if defined(__cpp_exceptions)
} catch (...) { return PROTEUS_GFX_RESOURCE_ERROR; }
#else
}
#endif

extern "C" ProteusGfxResult proteus_gfx_render_target_begin(
    ProteusGfxDevice *device, void *target_handle) {
    if (!device || !target_handle) return PROTEUS_GFX_INVALID_ARGUMENT;
    auto *target = static_cast<ProteusGfxTexture *>(target_handle);
    if (target->owner != device || !target->is_render_target) return PROTEUS_GFX_INVALID_ARGUMENT;
    if (device->active_render_target) return PROTEUS_GFX_UNSUPPORTED;
#if defined(PROTEUS_GFX_FACADE_OPENGL)
    if (device->backend == PROTEUS_GFX_BACKEND_ID_OPENGL33) {
        const auto result = map_opengl_result(proteus_gfx_opengl_begin_render_target(
            device->opengl, target->target_native));
        if (result != PROTEUS_GFX_OK) return result;
        device->active_render_target = target;
        device->draw_width = target->width;
        device->draw_height = target->height;
        return PROTEUS_GFX_OK;
    }
#endif
    if (device->backend == PROTEUS_GFX_BACKEND_ID_SDL2 && device->render_targets_supported) {
        device->previous_sdl_target = SDL_GetRenderTarget(device->renderer);
        if (SDL_SetRenderTarget(device->renderer, static_cast<SDL_Texture *>(target->target_native)) < 0) {
            device->previous_sdl_target = nullptr;
            return PROTEUS_GFX_COMMAND_ERROR;
        }
        device->active_render_target = target;
        device->draw_width = target->width;
        device->draw_height = target->height;
        return PROTEUS_GFX_OK;
    }
    return PROTEUS_GFX_UNSUPPORTED;
}

extern "C" ProteusGfxResult proteus_gfx_render_target_end(ProteusGfxDevice *device) {
    if (!device || !device->active_render_target) return PROTEUS_GFX_INVALID_ARGUMENT;
#if defined(PROTEUS_GFX_FACADE_OPENGL)
    if (device->backend == PROTEUS_GFX_BACKEND_ID_OPENGL33) {
        const auto result = map_opengl_result(proteus_gfx_opengl_end_render_target(device->opengl));
        if (result != PROTEUS_GFX_OK) return result;
        device->active_render_target = nullptr;
        device->draw_width = device->width;
        device->draw_height = device->height;
        return PROTEUS_GFX_OK;
    }
#endif
    if (device->backend == PROTEUS_GFX_BACKEND_ID_SDL2 && device->render_targets_supported) {
        if (SDL_SetRenderTarget(device->renderer, device->previous_sdl_target) < 0)
            return PROTEUS_GFX_COMMAND_ERROR;
        device->previous_sdl_target = nullptr;
        device->active_render_target = nullptr;
        device->draw_width = device->width;
        device->draw_height = device->height;
        return PROTEUS_GFX_OK;
    }
    return PROTEUS_GFX_UNSUPPORTED;
}

extern "C" void proteus_gfx_render_target_destroy(
    ProteusGfxDevice *device, void *target_handle) {
    if (!device || !target_handle) return;
    auto *target = static_cast<ProteusGfxTexture *>(target_handle);
    if (target->owner != device || !target->is_render_target || device->active_render_target == target)
        return;
    proteus_gfx_texture_destroy(device, target);
}

extern "C" ProteusGfxResult proteus_gfx_clear_rgba8(
    ProteusGfxDevice *device, const uint8_t rgba[4]) {
    if (!device || !rgba) return PROTEUS_GFX_INVALID_ARGUMENT;
#if defined(PROTEUS_GFX_FACADE_OPENGL)
    if (device->backend == PROTEUS_GFX_BACKEND_ID_OPENGL33)
        return map_opengl_result(proteus_gfx_opengl_clear(device->opengl,
            rgba[0] / 255.0f, rgba[1] / 255.0f, rgba[2] / 255.0f, rgba[3] / 255.0f, 1));
#endif
    if (SDL_SetRenderDrawColor(device->renderer, rgba[0], rgba[1], rgba[2], rgba[3]) < 0 ||
        SDL_RenderClear(device->renderer) < 0) return PROTEUS_GFX_COMMAND_ERROR;
    return PROTEUS_GFX_OK;
}

extern "C" ProteusGfxResult proteus_gfx_set_blend_mode(
    ProteusGfxDevice *device, ProteusGfxBlendMode mode) {
    if (!device || (mode != PROTEUS_GFX_BLEND_DISABLED && mode != PROTEUS_GFX_BLEND_ALPHA))
        return PROTEUS_GFX_INVALID_ARGUMENT;
    if (mode == PROTEUS_GFX_BLEND_ALPHA && !device->alpha_blend_supported)
        return PROTEUS_GFX_UNSUPPORTED;
#if defined(PROTEUS_GFX_FACADE_OPENGL)
    if (device->backend == PROTEUS_GFX_BACKEND_ID_OPENGL33) {
        device->blend_mode = mode;
        return PROTEUS_GFX_OK;
    }
#endif
    const SDL_BlendMode target = sdl_blend_mode(mode);
    const SDL_BlendMode previous = sdl_blend_mode(device->blend_mode);
    if (SDL_SetRenderDrawBlendMode(device->renderer, target) < 0) return PROTEUS_GFX_UNSUPPORTED;
    for (auto *texture = device->textures; texture; texture = texture->next) {
        if (SDL_SetTextureBlendMode(static_cast<SDL_Texture *>(texture->native), target) < 0) {
            SDL_SetRenderDrawBlendMode(device->renderer, previous);
            for (auto *restore = device->textures; restore != texture; restore = restore->next)
                SDL_SetTextureBlendMode(static_cast<SDL_Texture *>(restore->native), previous);
            return PROTEUS_GFX_UNSUPPORTED;
        }
    }
    device->blend_mode = mode;
    return PROTEUS_GFX_OK;
}

extern "C" ProteusGfxResult proteus_gfx_draw_triangles_2d(
    ProteusGfxDevice *device, void *texture_handle, const ProteusGfxVertex2D *vertices,
    uint32_t vertex_count, const uint32_t *indices, uint32_t index_count) {
    if (!device) return PROTEUS_GFX_INVALID_ARGUMENT;
    void *texture = nullptr;
    if (texture_handle) {
        if (texture_handle == device->active_render_target) return PROTEUS_GFX_INVALID_ARGUMENT;
        texture = native_texture(device, static_cast<ProteusGfxTexture *>(texture_handle));
        if (!texture) return PROTEUS_GFX_INVALID_ARGUMENT;
    }
#if defined(PROTEUS_GFX_FACADE_OPENGL)
    if (device->backend == PROTEUS_GFX_BACKEND_ID_OPENGL33)
        return map_opengl_result(proteus_gfx_opengl_draw_triangles_2d(device->opengl,
            device->draw_width, device->draw_height, texture, vertices, vertex_count, indices,
            index_count, device->blend_mode == PROTEUS_GFX_BLEND_ALPHA ?
                PROTEUS_GFX_OPENGL_BLEND : 0));
#endif
    return map_result(proteus_gfx_sdl2_draw_triangles_2d(device->renderer, texture,
        vertices, vertex_count, indices, index_count));
}

extern "C" ProteusGfxResult proteus_gfx_draw_triangles_3d(
    ProteusGfxDevice *device, void *texture_handle, const ProteusGfxVertex3D *vertices,
    uint32_t vertex_count, const uint32_t *indices, uint32_t index_count,
    const float mvp_column_major[16]) {
    if (!device) return PROTEUS_GFX_INVALID_ARGUMENT;
    void *texture = nullptr;
    if (texture_handle) {
        if (texture_handle == device->active_render_target) return PROTEUS_GFX_INVALID_ARGUMENT;
        texture = native_texture(device, static_cast<ProteusGfxTexture *>(texture_handle));
        if (!texture) return PROTEUS_GFX_INVALID_ARGUMENT;
    }
#if defined(PROTEUS_GFX_FACADE_OPENGL)
    if (device->backend == PROTEUS_GFX_BACKEND_ID_OPENGL33)
        return map_opengl_result(proteus_gfx_opengl_draw_triangles_3d(device->opengl,
            texture, vertices, vertex_count, indices, index_count, mvp_column_major,
            device->blend_mode == PROTEUS_GFX_BLEND_ALPHA ? PROTEUS_GFX_OPENGL_BLEND : 0));
#endif
    return map_result(proteus_gfx_sdl2_draw_triangles_3d(device->renderer, texture,
        vertices, vertex_count, indices, index_count, mvp_column_major));
}

extern "C" ProteusGfxResult proteus_gfx_mesh_create_2d(
    ProteusGfxDevice *device, const ProteusGfxVertex2D *vertices,
    uint32_t vertex_count, const uint32_t *indices, uint32_t index_count,
    ProteusGfxMesh **mesh_out)
#if defined(__cpp_exceptions)
    try
#endif
{
    if (mesh_out) *mesh_out = nullptr;
    if (!device || !mesh_out || !valid_mesh_data(vertices, vertex_count, indices, index_count) ||
        !valid_mesh_vertices(vertices, vertex_count)) return PROTEUS_GFX_INVALID_ARGUMENT;
    std::unique_ptr<ProteusGfxMesh> mesh(new (std::nothrow) ProteusGfxMesh);
    if (!mesh) return PROTEUS_GFX_RESOURCE_ERROR;
    mesh->vertices_2d.assign(vertices, vertices + vertex_count);
    mesh->indices.assign(indices, indices + index_count);
    mesh->owner = device;
    mesh->next = device->meshes;
    device->meshes = mesh.get();
    *mesh_out = mesh.release();
    return PROTEUS_GFX_OK;
#if defined(__cpp_exceptions)
} catch (...) { return PROTEUS_GFX_RESOURCE_ERROR; }
#else
}
#endif

extern "C" ProteusGfxResult proteus_gfx_mesh_create_3d(
    ProteusGfxDevice *device, const ProteusGfxVertex3D *vertices,
    uint32_t vertex_count, const uint32_t *indices, uint32_t index_count,
    ProteusGfxMesh **mesh_out)
#if defined(__cpp_exceptions)
    try
#endif
{
    if (mesh_out) *mesh_out = nullptr;
    if (!device || !mesh_out || !valid_mesh_data(vertices, vertex_count, indices, index_count) ||
        !valid_mesh_vertices(vertices, vertex_count)) return PROTEUS_GFX_INVALID_ARGUMENT;
    std::unique_ptr<ProteusGfxMesh> mesh(new (std::nothrow) ProteusGfxMesh);
    if (!mesh) return PROTEUS_GFX_RESOURCE_ERROR;
    mesh->is_3d = true;
    mesh->vertices_3d.assign(vertices, vertices + vertex_count);
    mesh->indices.assign(indices, indices + index_count);
    mesh->owner = device;
    mesh->next = device->meshes;
    device->meshes = mesh.get();
    *mesh_out = mesh.release();
    return PROTEUS_GFX_OK;
#if defined(__cpp_exceptions)
} catch (...) { return PROTEUS_GFX_RESOURCE_ERROR; }
#else
}
#endif

extern "C" ProteusGfxResult proteus_gfx_mesh_update_2d(
    ProteusGfxDevice *device, ProteusGfxMesh *mesh,
    const ProteusGfxVertex2D *vertices, uint32_t vertex_count,
    const uint32_t *indices, uint32_t index_count)
#if defined(__cpp_exceptions)
    try
#endif
{
    if (!device || !mesh || mesh->owner != device || mesh->is_3d ||
        !valid_mesh_data(vertices, vertex_count, indices, index_count) ||
        !valid_mesh_vertices(vertices, vertex_count)) return PROTEUS_GFX_INVALID_ARGUMENT;
    std::vector<ProteusGfxVertex2D> new_vertices(vertices, vertices + vertex_count);
    std::vector<uint32_t> new_indices(indices, indices + index_count);
    mesh->vertices_2d.swap(new_vertices);
    mesh->indices.swap(new_indices);
    return PROTEUS_GFX_OK;
#if defined(__cpp_exceptions)
} catch (...) { return PROTEUS_GFX_RESOURCE_ERROR; }
#else
}
#endif

extern "C" ProteusGfxResult proteus_gfx_mesh_update_3d(
    ProteusGfxDevice *device, ProteusGfxMesh *mesh,
    const ProteusGfxVertex3D *vertices, uint32_t vertex_count,
    const uint32_t *indices, uint32_t index_count)
#if defined(__cpp_exceptions)
    try
#endif
{
    if (!device || !mesh || mesh->owner != device || !mesh->is_3d ||
        !valid_mesh_data(vertices, vertex_count, indices, index_count) ||
        !valid_mesh_vertices(vertices, vertex_count)) return PROTEUS_GFX_INVALID_ARGUMENT;
    std::vector<ProteusGfxVertex3D> new_vertices(vertices, vertices + vertex_count);
    std::vector<uint32_t> new_indices(indices, indices + index_count);
    mesh->vertices_3d.swap(new_vertices);
    mesh->indices.swap(new_indices);
    return PROTEUS_GFX_OK;
#if defined(__cpp_exceptions)
} catch (...) { return PROTEUS_GFX_RESOURCE_ERROR; }
#else
}
#endif

extern "C" void proteus_gfx_mesh_destroy(
    ProteusGfxDevice *device, ProteusGfxMesh *mesh) {
    if (!device || !mesh || mesh->owner != device) return;
    auto **cursor = &device->meshes;
    while (*cursor && *cursor != mesh) cursor = &(*cursor)->next;
    if (!*cursor) return;
    *cursor = mesh->next;
    delete mesh;
}

extern "C" ProteusGfxResult proteus_gfx_mesh_memory_bytes(
    const ProteusGfxMesh *mesh, uint64_t *bytes_out) {
    if (!mesh || !bytes_out) return PROTEUS_GFX_INVALID_ARGUMENT;
    const uint64_t vertex_size = mesh->is_3d ? sizeof(ProteusGfxVertex3D) : sizeof(ProteusGfxVertex2D);
    const uint64_t vertex_count = mesh->is_3d ? mesh->vertices_3d.size() : mesh->vertices_2d.size();
    *bytes_out = vertex_count * vertex_size + mesh->indices.size() * sizeof(uint32_t);
    return PROTEUS_GFX_OK;
}

extern "C" ProteusGfxResult proteus_gfx_draw_mesh_2d(
    ProteusGfxDevice *device, const ProteusGfxMesh *mesh, void *texture_handle) {
    if (!device || !mesh || mesh->owner != device || mesh->is_3d)
        return PROTEUS_GFX_INVALID_ARGUMENT;
    void *texture = native_texture_for_device(device, texture_handle);
    if (texture_handle && !texture) return PROTEUS_GFX_INVALID_ARGUMENT;
    return proteus_gfx_draw_triangles_2d(device, texture_handle, mesh->vertices_2d.data(),
        static_cast<uint32_t>(mesh->vertices_2d.size()), mesh->indices.data(),
        static_cast<uint32_t>(mesh->indices.size()));
}

extern "C" ProteusGfxResult proteus_gfx_draw_mesh_3d(
    ProteusGfxDevice *device, const ProteusGfxMesh *mesh, void *texture_handle,
    const float mvp_column_major[16]) {
    if (!device || !mesh || mesh->owner != device || !mesh->is_3d || !mvp_column_major)
        return PROTEUS_GFX_INVALID_ARGUMENT;
    void *texture = native_texture_for_device(device, texture_handle);
    if (texture_handle && !texture) return PROTEUS_GFX_INVALID_ARGUMENT;
    return proteus_gfx_draw_triangles_3d(device, texture_handle, mesh->vertices_3d.data(),
        static_cast<uint32_t>(mesh->vertices_3d.size()), mesh->indices.data(),
        static_cast<uint32_t>(mesh->indices.size()), mvp_column_major);
}

extern "C" ProteusGfxResult proteus_gfx_present(ProteusGfxDevice *device) {
    if (!device) return PROTEUS_GFX_INVALID_ARGUMENT;
    if (device->active_render_target) return PROTEUS_GFX_INVALID_ARGUMENT;
#if defined(PROTEUS_GFX_FACADE_OPENGL)
    if (device->backend == PROTEUS_GFX_BACKEND_ID_OPENGL33)
        return map_opengl_result(proteus_gfx_opengl_present(device->opengl));
#endif
    SDL_RenderPresent(device->renderer);
    return PROTEUS_GFX_OK;
}

extern "C" ProteusGfxResult proteus_gfx_wait_idle(ProteusGfxDevice *device) {
    return device ? PROTEUS_GFX_UNSUPPORTED : PROTEUS_GFX_INVALID_ARGUMENT;
}
