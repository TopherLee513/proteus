#include <proteus/gfx_sdl2.h>
#include <proteus/sdl2_compat.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace {

bool valid_geometry(const void *renderer, const void *vertices, uint32_t vertex_count,
                    const uint32_t *indices, uint32_t index_count) {
    if (!renderer || !vertices || !indices || !vertex_count || !index_count || index_count % 3 != 0 ||
        vertex_count > static_cast<uint32_t>(INT32_MAX) || index_count > static_cast<uint32_t>(INT32_MAX)) {
        SDL_SetError("geometry requires a renderer, vertices, and triangle indices");
        return false;
    }
    for (uint32_t i = 0; i < index_count; ++i) {
        if (indices[i] >= vertex_count) {
            SDL_SetError("geometry index is outside the vertex array");
            return false;
        }
    }
    return true;
}

SDL_Vertex to_sdl_vertex(float x, float y, float u, float v, const uint8_t rgba[4]) {
    SDL_Vertex result{};
    result.position.x = x;
    result.position.y = y;
    result.color = SDL_Color{rgba[0], rgba[1], rgba[2], rgba[3]};
    result.tex_coord.x = u;
    result.tex_coord.y = v;
    return result;
}

bool valid_rgba_texture_input(const void *pixels, uint32_t width, uint32_t height, uint32_t pitch_bytes) {
    if (!pixels || !width || !height || width > static_cast<uint32_t>(INT32_MAX) ||
        height > static_cast<uint32_t>(INT32_MAX) || pitch_bytes > static_cast<uint32_t>(INT32_MAX) ||
        static_cast<uint64_t>(pitch_bytes) < static_cast<uint64_t>(width) * 4u) {
        SDL_SetError("RGBA8 texture requires pixels, positive dimensions, and a valid pitch");
        return false;
    }
    return true;
}

} // namespace

ProteusGfxSdl2Result proteus_gfx_sdl2_create_texture_rgba8(
    void *renderer_handle, const uint8_t *pixels, uint32_t width, uint32_t height,
    uint32_t pitch_bytes, void **texture_out) {
    if (texture_out) *texture_out = nullptr;
    if (!renderer_handle || !texture_out || !valid_rgba_texture_input(pixels, width, height, pitch_bytes))
        return PROTEUS_GFX_SDL2_INVALID_ARGUMENT;
    SDL_Texture *texture = SDL_CreateTexture(static_cast<SDL_Renderer *>(renderer_handle),
        SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, static_cast<int>(width), static_cast<int>(height));
    if (!texture) return PROTEUS_GFX_SDL2_RENDER_ERROR;
    if (SDL_UpdateTexture(texture, nullptr, pixels, static_cast<int>(pitch_bytes)) < 0) {
        SDL_DestroyTexture(texture);
        return PROTEUS_GFX_SDL2_RENDER_ERROR;
    }
    *texture_out = texture;
    return PROTEUS_GFX_SDL2_OK;
}

ProteusGfxSdl2Result proteus_gfx_sdl2_update_texture_rgba8(
    void *texture_handle, const uint8_t *pixels, uint32_t width, uint32_t height,
    uint32_t pitch_bytes) {
    if (!texture_handle || !valid_rgba_texture_input(pixels, width, height, pitch_bytes))
        return PROTEUS_GFX_SDL2_INVALID_ARGUMENT;
    int texture_width = 0, texture_height = 0;
    if (SDL_QueryTexture(static_cast<SDL_Texture *>(texture_handle), nullptr, nullptr,
            &texture_width, &texture_height) < 0)
        return PROTEUS_GFX_SDL2_RENDER_ERROR;
    if (texture_width != static_cast<int>(width) || texture_height != static_cast<int>(height)) {
        SDL_SetError("RGBA8 update dimensions must match the texture");
        return PROTEUS_GFX_SDL2_INVALID_ARGUMENT;
    }
    if (SDL_UpdateTexture(static_cast<SDL_Texture *>(texture_handle), nullptr, pixels,
            static_cast<int>(pitch_bytes)) < 0)
        return PROTEUS_GFX_SDL2_RENDER_ERROR;
    return PROTEUS_GFX_SDL2_OK;
}

void proteus_gfx_sdl2_destroy_texture(void *texture_handle) {
    if (texture_handle) SDL_DestroyTexture(static_cast<SDL_Texture *>(texture_handle));
}

ProteusGfxSdl2Result proteus_gfx_sdl2_draw_triangles_2d(
    void *renderer_handle, void *texture_handle, const ProteusGfxVertex2D *vertices,
    uint32_t vertex_count, const uint32_t *indices, uint32_t index_count) try {
    if (!valid_geometry(renderer_handle, vertices, vertex_count, indices, index_count))
        return PROTEUS_GFX_SDL2_INVALID_ARGUMENT;
#if SDL_VERSION_ATLEAST(2, 0, 18)
    std::vector<SDL_Vertex> converted;
    converted.reserve(vertex_count);
    for (uint32_t i = 0; i < vertex_count; ++i) {
        const auto &v = vertices[i];
        if (!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.u) || !std::isfinite(v.v)) {
            SDL_SetError("2D geometry contains a non-finite vertex");
            return PROTEUS_GFX_SDL2_INVALID_ARGUMENT;
        }
        converted.push_back(to_sdl_vertex(v.x, v.y, v.u, v.v, v.rgba));
    }
    std::vector<int> converted_indices;
    converted_indices.reserve(index_count);
    for (uint32_t i = 0; i < index_count; ++i) converted_indices.push_back(static_cast<int>(indices[i]));
    if (SDL_RenderGeometry(static_cast<SDL_Renderer *>(renderer_handle),
            static_cast<SDL_Texture *>(texture_handle), converted.data(), static_cast<int>(converted.size()),
            converted_indices.data(), static_cast<int>(converted_indices.size())) == 0)
        return PROTEUS_GFX_SDL2_OK;
    return PROTEUS_GFX_SDL2_RENDER_ERROR;
#else
    (void)texture_handle;
    SDL_SetError("indexed geometry requires SDL 2.0.18 or newer");
    return PROTEUS_GFX_SDL2_UNSUPPORTED;
#endif
} catch (...) {
    SDL_SetError("2D geometry allocation failed");
    return PROTEUS_GFX_SDL2_RENDER_ERROR;
}

ProteusGfxSdl2Result proteus_gfx_sdl2_draw_triangles_3d(
    void *renderer_handle, void *texture_handle, const ProteusGfxVertex3D *vertices,
    uint32_t vertex_count, const uint32_t *indices, uint32_t index_count,
    const float mvp[16]) try {
    if (!mvp) {
        SDL_SetError("3D geometry requires an MVP transform");
        return PROTEUS_GFX_SDL2_INVALID_ARGUMENT;
    }
    if (!valid_geometry(renderer_handle, vertices, vertex_count, indices, index_count))
        return PROTEUS_GFX_SDL2_INVALID_ARGUMENT;
#if SDL_VERSION_ATLEAST(2, 0, 18)
    for (int i = 0; i < 16; ++i) {
        if (!std::isfinite(mvp[i])) {
            SDL_SetError("3D transform contains a non-finite value");
            return PROTEUS_GFX_SDL2_INVALID_ARGUMENT;
        }
    }
    int width = 0, height = 0;
    auto *renderer = static_cast<SDL_Renderer *>(renderer_handle);
    if (SDL_GetRendererOutputSize(renderer, &width, &height) < 0 || width <= 0 || height <= 0)
        return PROTEUS_GFX_SDL2_RENDER_ERROR;

    struct Projected { SDL_Vertex vertex; float depth; bool valid; };
    std::vector<Projected> projected(vertex_count);
    for (uint32_t i = 0; i < vertex_count; ++i) {
        const auto &v = vertices[i];
        if (!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z) ||
            !std::isfinite(v.u) || !std::isfinite(v.v)) {
            SDL_SetError("3D geometry contains a non-finite vertex");
            return PROTEUS_GFX_SDL2_INVALID_ARGUMENT;
        }
        const float x = mvp[0] * v.x + mvp[4] * v.y + mvp[8] * v.z + mvp[12];
        const float y = mvp[1] * v.x + mvp[5] * v.y + mvp[9] * v.z + mvp[13];
        const float z = mvp[2] * v.x + mvp[6] * v.y + mvp[10] * v.z + mvp[14];
        const float w = mvp[3] * v.x + mvp[7] * v.y + mvp[11] * v.z + mvp[15];
        if (!std::isfinite(w) || w <= 1e-6f) {
            projected[i].valid = false;
            continue;
        }
        const float nx = x / w, ny = y / w, nz = z / w;
        projected[i].valid = std::isfinite(nx) && std::isfinite(ny) && std::isfinite(nz) && nz >= -1.f && nz <= 1.f;
        projected[i].depth = nz;
        projected[i].vertex = to_sdl_vertex((nx * 0.5f + 0.5f) * width,
            (0.5f - ny * 0.5f) * height, v.u, v.v, v.rgba);
    }

    struct Triangle { uint32_t a, b, c; float depth; };
    std::vector<Triangle> triangles;
    triangles.reserve(index_count / 3);
    for (uint32_t i = 0; i < index_count; i += 3) {
        const uint32_t a = indices[i], b = indices[i + 1], c = indices[i + 2];
        if (!projected[a].valid || !projected[b].valid || !projected[c].valid) continue;
        triangles.push_back({a, b, c, (projected[a].depth + projected[b].depth + projected[c].depth) / 3.f});
    }
    std::stable_sort(triangles.begin(), triangles.end(), [](const Triangle &a, const Triangle &b) {
        return a.depth > b.depth;
    });
    std::vector<SDL_Vertex> ordered;
    ordered.reserve(triangles.size() * 3);
    for (const auto &triangle : triangles) {
        ordered.push_back(projected[triangle.a].vertex);
        ordered.push_back(projected[triangle.b].vertex);
        ordered.push_back(projected[triangle.c].vertex);
    }
    if (ordered.empty()) return PROTEUS_GFX_SDL2_OK;
    if (SDL_RenderGeometry(renderer, static_cast<SDL_Texture *>(texture_handle), ordered.data(),
            static_cast<int>(ordered.size()), nullptr, 0) == 0)
        return PROTEUS_GFX_SDL2_OK;
    return PROTEUS_GFX_SDL2_RENDER_ERROR;
#else
    (void)texture_handle;
    SDL_SetError("3D triangle submission requires SDL 2.0.18 or newer");
    return PROTEUS_GFX_SDL2_UNSUPPORTED;
#endif
} catch (...) {
    SDL_SetError("3D geometry allocation failed");
    return PROTEUS_GFX_SDL2_RENDER_ERROR;
}
