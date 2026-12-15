#include <proteus/gfx.h>
#include <proteus/gfx_sdl2.h>

#include <SDL.h>

#include <new>

struct ProteusGfxDevice {
    SDL_Renderer *renderer = nullptr; // borrowed
    uint32_t width = 0;
    uint32_t height = 0;
};

struct ProteusGfxTexture {
    ProteusGfxDevice *owner = nullptr;
    void *native = nullptr;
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

void *native_texture(ProteusGfxDevice *device, ProteusGfxTexture *texture) {
    return texture && texture->owner == device ? texture->native : nullptr;
}

} // namespace

extern "C" ProteusGfxResult proteus_gfx_create_sdl2(
    void *renderer_handle, ProteusGfxDevice **device_out) try {
    if (device_out) *device_out = nullptr;
    if (!renderer_handle || !device_out) return PROTEUS_GFX_INVALID_ARGUMENT;
    int width = 0, height = 0;
    auto *renderer = static_cast<SDL_Renderer *>(renderer_handle);
    if (SDL_GetRendererOutputSize(renderer, &width, &height) < 0 || width <= 0 || height <= 0)
        return PROTEUS_GFX_RESOURCE_ERROR;
    auto *device = new (std::nothrow) ProteusGfxDevice;
    if (!device) return PROTEUS_GFX_RESOURCE_ERROR;
    device->renderer = renderer;
    device->width = static_cast<uint32_t>(width);
    device->height = static_cast<uint32_t>(height);
    *device_out = device;
    return PROTEUS_GFX_OK;
} catch (...) { return PROTEUS_GFX_RESOURCE_ERROR; }

extern "C" void proteus_gfx_destroy(ProteusGfxDevice *device) { delete device; }

extern "C" ProteusGfxResult proteus_gfx_get_capabilities_v1(
    const ProteusGfxDevice *device, ProteusGfxCapabilitiesV1 *capabilities) {
    if (!device || !capabilities || capabilities->struct_size < sizeof(*capabilities))
        return PROTEUS_GFX_INVALID_ARGUMENT;
    uint64_t supported = PROTEUS_GFX_CAP_RGBA8_TEXTURES | PROTEUS_GFX_CAP_PRESENT;
#if SDL_VERSION_ATLEAST(2, 0, 18)
    supported |= PROTEUS_GFX_CAP_COLORED_TRIANGLES_2D |
        PROTEUS_GFX_CAP_TEXTURED_TRIANGLES_2D | PROTEUS_GFX_CAP_MVP_TRIANGLES_3D;
#endif
    uint64_t unsupported = PROTEUS_GFX_CAP_DEPTH_TEST |
        PROTEUS_GFX_CAP_PROGRAMMABLE_PIPELINES | PROTEUS_GFX_CAP_GPU_IDLE_WAIT;
#if !SDL_VERSION_ATLEAST(2, 0, 18)
    unsupported |= PROTEUS_GFX_CAP_COLORED_TRIANGLES_2D |
        PROTEUS_GFX_CAP_TEXTURED_TRIANGLES_2D | PROTEUS_GFX_CAP_MVP_TRIANGLES_3D;
#endif
    *capabilities = ProteusGfxCapabilitiesV1{
        sizeof(ProteusGfxCapabilitiesV1), 1, PROTEUS_GFX_BACKEND_ID_SDL2,
        device->width, device->height,
        supported, unsupported};
    return PROTEUS_GFX_OK;
}

extern "C" ProteusGfxResult proteus_gfx_texture_create_rgba8(
    ProteusGfxDevice *device, const uint8_t *pixels, uint32_t width,
    uint32_t height, uint32_t pitch_bytes, void **texture_out) try {
    if (texture_out) *texture_out = nullptr;
    if (!device || !texture_out) return PROTEUS_GFX_INVALID_ARGUMENT;
    auto *texture = new (std::nothrow) ProteusGfxTexture;
    if (!texture) return PROTEUS_GFX_RESOURCE_ERROR;
    const auto result = proteus_gfx_sdl2_create_texture_rgba8(device->renderer, pixels,
        width, height, pitch_bytes, &texture->native);
    if (result != PROTEUS_GFX_SDL2_OK) {
        delete texture;
        return map_result(result);
    }
    texture->owner = device;
    *texture_out = texture;
    return PROTEUS_GFX_OK;
} catch (...) { return PROTEUS_GFX_RESOURCE_ERROR; }

extern "C" ProteusGfxResult proteus_gfx_texture_update_rgba8(
    ProteusGfxDevice *device, void *texture_handle, const uint8_t *pixels,
    uint32_t width, uint32_t height, uint32_t pitch_bytes) {
    if (!device || !texture_handle) return PROTEUS_GFX_INVALID_ARGUMENT;
    auto *texture = static_cast<ProteusGfxTexture *>(texture_handle);
    auto *native = native_texture(device, texture);
    if (!native) return PROTEUS_GFX_INVALID_ARGUMENT;
    return map_result(proteus_gfx_sdl2_update_texture_rgba8(native, pixels,
        width, height, pitch_bytes));
}

extern "C" void proteus_gfx_texture_destroy(
    ProteusGfxDevice *device, void *texture_handle) {
    if (!device || !texture_handle) return;
    auto *texture = static_cast<ProteusGfxTexture *>(texture_handle);
    if (texture->owner != device) return;
    proteus_gfx_sdl2_destroy_texture(texture->native);
    delete texture;
}

extern "C" ProteusGfxResult proteus_gfx_clear_rgba8(
    ProteusGfxDevice *device, const uint8_t rgba[4]) {
    if (!device || !rgba) return PROTEUS_GFX_INVALID_ARGUMENT;
    if (SDL_SetRenderDrawColor(device->renderer, rgba[0], rgba[1], rgba[2], rgba[3]) < 0 ||
        SDL_RenderClear(device->renderer) < 0) return PROTEUS_GFX_COMMAND_ERROR;
    return PROTEUS_GFX_OK;
}

extern "C" ProteusGfxResult proteus_gfx_draw_triangles_2d(
    ProteusGfxDevice *device, void *texture_handle, const ProteusGfxVertex2D *vertices,
    uint32_t vertex_count, const uint32_t *indices, uint32_t index_count) {
    if (!device) return PROTEUS_GFX_INVALID_ARGUMENT;
    void *texture = nullptr;
    if (texture_handle) {
        texture = native_texture(device, static_cast<ProteusGfxTexture *>(texture_handle));
        if (!texture) return PROTEUS_GFX_INVALID_ARGUMENT;
    }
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
        texture = native_texture(device, static_cast<ProteusGfxTexture *>(texture_handle));
        if (!texture) return PROTEUS_GFX_INVALID_ARGUMENT;
    }
    return map_result(proteus_gfx_sdl2_draw_triangles_3d(device->renderer, texture,
        vertices, vertex_count, indices, index_count, mvp_column_major));
}

extern "C" ProteusGfxResult proteus_gfx_present(ProteusGfxDevice *device) {
    if (!device) return PROTEUS_GFX_INVALID_ARGUMENT;
    SDL_RenderPresent(device->renderer);
    return PROTEUS_GFX_OK;
}

extern "C" ProteusGfxResult proteus_gfx_wait_idle(ProteusGfxDevice *device) {
    return device ? PROTEUS_GFX_UNSUPPORTED : PROTEUS_GFX_INVALID_ARGUMENT;
}
