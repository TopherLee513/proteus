#include <proteus/gfx.h>
#include <proteus/gfx_sdl2.h>

#include <SDL.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <vector>

struct ProteusGfxTexture;
struct ProteusGfxMesh;

struct ProteusGfxDevice {
    SDL_Renderer *renderer = nullptr; // borrowed
    uint32_t width = 0;
    uint32_t height = 0;
    SDL_BlendMode blend_mode = SDL_BLENDMODE_NONE;
    ProteusGfxTexture *textures = nullptr;
    ProteusGfxMesh *meshes = nullptr;
    bool alpha_blend_supported = false;
};

struct ProteusGfxTexture {
    ProteusGfxDevice *owner = nullptr;
    void *native = nullptr;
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
    void *renderer_handle, ProteusGfxDevice **device_out) try {
    if (device_out) *device_out = nullptr;
    if (!renderer_handle || !device_out) return PROTEUS_GFX_INVALID_ARGUMENT;
    int width = 0, height = 0;
    SDL_BlendMode blend_mode = SDL_BLENDMODE_NONE;
    auto *renderer = static_cast<SDL_Renderer *>(renderer_handle);
    if (SDL_GetRendererOutputSize(renderer, &width, &height) < 0 || width <= 0 || height <= 0 ||
        SDL_GetRenderDrawBlendMode(renderer, &blend_mode) < 0)
        return PROTEUS_GFX_RESOURCE_ERROR;
    const bool alpha_blend_supported = SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND) == 0;
    if (SDL_SetRenderDrawBlendMode(renderer, blend_mode) < 0)
        return PROTEUS_GFX_RESOURCE_ERROR;
    auto *device = new (std::nothrow) ProteusGfxDevice;
    if (!device) return PROTEUS_GFX_RESOURCE_ERROR;
    device->renderer = renderer;
    device->width = static_cast<uint32_t>(width);
    device->height = static_cast<uint32_t>(height);
    device->blend_mode = blend_mode;
    device->alpha_blend_supported = alpha_blend_supported;
    *device_out = device;
    return PROTEUS_GFX_OK;
} catch (...) { return PROTEUS_GFX_RESOURCE_ERROR; }

extern "C" void proteus_gfx_destroy(ProteusGfxDevice *device) {
    if (!device) return;
    auto *mesh = device->meshes;
    while (mesh) {
        auto *next = mesh->next;
        delete mesh;
        mesh = next;
    }
    auto *texture = device->textures;
    while (texture) {
        auto *next = texture->next;
        proteus_gfx_sdl2_destroy_texture(texture->native);
        delete texture;
        texture = next;
    }
    delete device;
}

extern "C" ProteusGfxResult proteus_gfx_get_capabilities_v1(
    const ProteusGfxDevice *device, ProteusGfxCapabilitiesV1 *capabilities) {
    if (!device || !capabilities || capabilities->struct_size < sizeof(*capabilities))
        return PROTEUS_GFX_INVALID_ARGUMENT;
    uint64_t supported = PROTEUS_GFX_CAP_RGBA8_TEXTURES | PROTEUS_GFX_CAP_PRESENT;
    supported |= PROTEUS_GFX_CAP_STATIC_MESHES;
    if (device->alpha_blend_supported) supported |= PROTEUS_GFX_CAP_ALPHA_BLEND;
#if SDL_VERSION_ATLEAST(2, 0, 18)
    supported |= PROTEUS_GFX_CAP_COLORED_TRIANGLES_2D |
        PROTEUS_GFX_CAP_TEXTURED_TRIANGLES_2D | PROTEUS_GFX_CAP_MVP_TRIANGLES_3D;
#endif
    uint64_t unsupported = PROTEUS_GFX_CAP_DEPTH_TEST |
        PROTEUS_GFX_CAP_PROGRAMMABLE_PIPELINES | PROTEUS_GFX_CAP_GPU_IDLE_WAIT;
    if (!device->alpha_blend_supported) unsupported |= PROTEUS_GFX_CAP_ALPHA_BLEND;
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
    if (SDL_SetTextureBlendMode(static_cast<SDL_Texture *>(texture->native), device->blend_mode) < 0) {
        proteus_gfx_sdl2_destroy_texture(texture->native);
        delete texture;
        return PROTEUS_GFX_RESOURCE_ERROR;
    }
    texture->next = device->textures;
    device->textures = texture;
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
    auto **cursor = &device->textures;
    while (*cursor && *cursor != texture) cursor = &(*cursor)->next;
    if (!*cursor) return;
    *cursor = texture->next;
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

extern "C" ProteusGfxResult proteus_gfx_set_blend_mode(
    ProteusGfxDevice *device, ProteusGfxBlendMode mode) {
    if (!device || (mode != PROTEUS_GFX_BLEND_DISABLED && mode != PROTEUS_GFX_BLEND_ALPHA))
        return PROTEUS_GFX_INVALID_ARGUMENT;
    if (mode == PROTEUS_GFX_BLEND_ALPHA && !device->alpha_blend_supported)
        return PROTEUS_GFX_UNSUPPORTED;
    const SDL_BlendMode target = mode == PROTEUS_GFX_BLEND_ALPHA ?
        SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE;
    const SDL_BlendMode previous = device->blend_mode;
    if (SDL_SetRenderDrawBlendMode(device->renderer, target) < 0)
        return PROTEUS_GFX_UNSUPPORTED;
    for (auto *texture = device->textures; texture; texture = texture->next) {
        if (SDL_SetTextureBlendMode(static_cast<SDL_Texture *>(texture->native), target) < 0) {
            SDL_SetRenderDrawBlendMode(device->renderer, previous);
            for (auto *restore = device->textures; restore != texture; restore = restore->next)
                SDL_SetTextureBlendMode(static_cast<SDL_Texture *>(restore->native), previous);
            return PROTEUS_GFX_UNSUPPORTED;
        }
    }
    device->blend_mode = target;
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

extern "C" ProteusGfxResult proteus_gfx_mesh_create_2d(
    ProteusGfxDevice *device, const ProteusGfxVertex2D *vertices,
    uint32_t vertex_count, const uint32_t *indices, uint32_t index_count,
    ProteusGfxMesh **mesh_out) try {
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
} catch (...) { return PROTEUS_GFX_RESOURCE_ERROR; }

extern "C" ProteusGfxResult proteus_gfx_mesh_create_3d(
    ProteusGfxDevice *device, const ProteusGfxVertex3D *vertices,
    uint32_t vertex_count, const uint32_t *indices, uint32_t index_count,
    ProteusGfxMesh **mesh_out) try {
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
} catch (...) { return PROTEUS_GFX_RESOURCE_ERROR; }

extern "C" ProteusGfxResult proteus_gfx_mesh_update_2d(
    ProteusGfxDevice *device, ProteusGfxMesh *mesh,
    const ProteusGfxVertex2D *vertices, uint32_t vertex_count,
    const uint32_t *indices, uint32_t index_count) try {
    if (!device || !mesh || mesh->owner != device || mesh->is_3d ||
        !valid_mesh_data(vertices, vertex_count, indices, index_count) ||
        !valid_mesh_vertices(vertices, vertex_count)) return PROTEUS_GFX_INVALID_ARGUMENT;
    std::vector<ProteusGfxVertex2D> new_vertices(vertices, vertices + vertex_count);
    std::vector<uint32_t> new_indices(indices, indices + index_count);
    mesh->vertices_2d.swap(new_vertices);
    mesh->indices.swap(new_indices);
    return PROTEUS_GFX_OK;
} catch (...) { return PROTEUS_GFX_RESOURCE_ERROR; }

extern "C" ProteusGfxResult proteus_gfx_mesh_update_3d(
    ProteusGfxDevice *device, ProteusGfxMesh *mesh,
    const ProteusGfxVertex3D *vertices, uint32_t vertex_count,
    const uint32_t *indices, uint32_t index_count) try {
    if (!device || !mesh || mesh->owner != device || !mesh->is_3d ||
        !valid_mesh_data(vertices, vertex_count, indices, index_count) ||
        !valid_mesh_vertices(vertices, vertex_count)) return PROTEUS_GFX_INVALID_ARGUMENT;
    std::vector<ProteusGfxVertex3D> new_vertices(vertices, vertices + vertex_count);
    std::vector<uint32_t> new_indices(indices, indices + index_count);
    mesh->vertices_3d.swap(new_vertices);
    mesh->indices.swap(new_indices);
    return PROTEUS_GFX_OK;
} catch (...) { return PROTEUS_GFX_RESOURCE_ERROR; }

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
    return map_result(proteus_gfx_sdl2_draw_triangles_2d(device->renderer,
        texture, mesh->vertices_2d.data(),
        static_cast<uint32_t>(mesh->vertices_2d.size()), mesh->indices.data(),
        static_cast<uint32_t>(mesh->indices.size())));
}

extern "C" ProteusGfxResult proteus_gfx_draw_mesh_3d(
    ProteusGfxDevice *device, const ProteusGfxMesh *mesh, void *texture_handle,
    const float mvp_column_major[16]) {
    if (!device || !mesh || mesh->owner != device || !mesh->is_3d || !mvp_column_major)
        return PROTEUS_GFX_INVALID_ARGUMENT;
    void *texture = native_texture_for_device(device, texture_handle);
    if (texture_handle && !texture) return PROTEUS_GFX_INVALID_ARGUMENT;
    return map_result(proteus_gfx_sdl2_draw_triangles_3d(device->renderer,
        texture, mesh->vertices_3d.data(),
        static_cast<uint32_t>(mesh->vertices_3d.size()), mesh->indices.data(),
        static_cast<uint32_t>(mesh->indices.size()), mvp_column_major));
}

extern "C" ProteusGfxResult proteus_gfx_present(ProteusGfxDevice *device) {
    if (!device) return PROTEUS_GFX_INVALID_ARGUMENT;
    SDL_RenderPresent(device->renderer);
    return PROTEUS_GFX_OK;
}

extern "C" ProteusGfxResult proteus_gfx_wait_idle(ProteusGfxDevice *device) {
    return device ? PROTEUS_GFX_UNSUPPORTED : PROTEUS_GFX_INVALID_ARGUMENT;
}
