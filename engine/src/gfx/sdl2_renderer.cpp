#include <proteus/gfx_sdl2.h>
#include <proteus/sdl2_compat.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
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

#if SDL_VERSION_ATLEAST(2, 0, 18)
SDL_Vertex to_sdl_vertex(float x, float y, float u, float v, const uint8_t rgba[4]) {
    SDL_Vertex result{};
    result.position.x = x;
    result.position.y = y;
    result.color = SDL_Color{rgba[0], rgba[1], rgba[2], rgba[3]};
    result.tex_coord.x = u;
    result.tex_coord.y = v;
    return result;
}
#endif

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
    uint32_t vertex_count, const uint32_t *indices, uint32_t index_count)
#if defined(__cpp_exceptions)
    try
#endif
{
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
#if defined(__cpp_exceptions)
} catch (...) {
    SDL_SetError("2D geometry allocation failed");
    return PROTEUS_GFX_SDL2_RENDER_ERROR;
}
#else
}
#endif

ProteusGfxSdl2Result proteus_gfx_sdl2_draw_triangles_3d(
    void *renderer_handle, void *texture_handle, const ProteusGfxVertex3D *vertices,
    uint32_t vertex_count, const uint32_t *indices, uint32_t index_count,
    const float mvp[16])
#if defined(__cpp_exceptions)
    try
#endif
{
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

    struct ClipVertex { float p[4], uv[2], rgba[4]; };
    const auto interpolate = [](const ClipVertex& a, const ClipVertex& b, float t) {
        ClipVertex result{};
        for (int i = 0; i < 4; ++i) result.p[i] = a.p[i] + (b.p[i] - a.p[i]) * t;
        for (int i = 0; i < 2; ++i) result.uv[i] = a.uv[i] + (b.uv[i] - a.uv[i]) * t;
        for (int i = 0; i < 4; ++i) result.rgba[i] = a.rgba[i] + (b.rgba[i] - a.rgba[i]) * t;
        return result;
    };
    const auto plane_distance = [](const ClipVertex& v, int plane) {
        switch (plane) {
        case 0: return v.p[0] + v.p[3];
        case 1: return v.p[3] - v.p[0];
        case 2: return v.p[1] + v.p[3];
        case 3: return v.p[3] - v.p[1];
        case 4: return v.p[2] + v.p[3];
        case 5: return v.p[3] - v.p[2];
        default: return v.p[3] - 1e-6f;
        }
    };
    const auto transform_vertex = [&](const ProteusGfxVertex3D& v, ClipVertex& out) {
        if (!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z) ||
            !std::isfinite(v.u) || !std::isfinite(v.v)) return false;
        out.p[0] = mvp[0] * v.x + mvp[4] * v.y + mvp[8] * v.z + mvp[12];
        out.p[1] = mvp[1] * v.x + mvp[5] * v.y + mvp[9] * v.z + mvp[13];
        out.p[2] = mvp[2] * v.x + mvp[6] * v.y + mvp[10] * v.z + mvp[14];
        out.p[3] = mvp[3] * v.x + mvp[7] * v.y + mvp[11] * v.z + mvp[15];
        out.uv[0] = v.u;
        out.uv[1] = v.v;
        for (int i = 0; i < 4; ++i) out.rgba[i] = v.rgba[i];
        for (float component : out.p) if (!std::isfinite(component)) return false;
        return true;
    };
    const auto project = [&](const ClipVertex& v) {
        const float reciprocal_w = 1.0f / v.p[3];
        const float nx = v.p[0] * reciprocal_w;
        const float ny = v.p[1] * reciprocal_w;
        const uint8_t color[4]{
            static_cast<uint8_t>(std::max(0.f, std::min(255.f, v.rgba[0])) + 0.5f),
            static_cast<uint8_t>(std::max(0.f, std::min(255.f, v.rgba[1])) + 0.5f),
            static_cast<uint8_t>(std::max(0.f, std::min(255.f, v.rgba[2])) + 0.5f),
            static_cast<uint8_t>(std::max(0.f, std::min(255.f, v.rgba[3])) + 0.5f)};
        return std::pair<SDL_Vertex, float>{to_sdl_vertex(
            (nx * 0.5f + 0.5f) * width, (0.5f - ny * 0.5f) * height,
            v.uv[0], v.uv[1], color), v.p[2] * reciprocal_w};
    };
    struct ProjectedTriangle { SDL_Vertex vertices[3]; float depth; };
    std::vector<ProjectedTriangle> triangles;
    triangles.reserve(index_count / 3);
    for (uint32_t i = 0; i < index_count; i += 3) {
        std::vector<ClipVertex> polygon(3);
        if (!transform_vertex(vertices[indices[i]], polygon[0]) ||
            !transform_vertex(vertices[indices[i + 1]], polygon[1]) ||
            !transform_vertex(vertices[indices[i + 2]], polygon[2])) {
            SDL_SetError("3D geometry contains a non-finite transformed vertex");
            return PROTEUS_GFX_SDL2_INVALID_ARGUMENT;
        }
        for (int plane = 0; plane < 7 && !polygon.empty(); ++plane) {
            std::vector<ClipVertex> clipped;
            clipped.reserve(polygon.size() + 1);
            ClipVertex previous = polygon.back();
            float previous_distance = plane_distance(previous, plane);
            bool previous_inside = previous_distance >= 0.0f;
            for (const auto& current : polygon) {
                const float current_distance = plane_distance(current, plane);
                const bool current_inside = current_distance >= 0.0f;
                if (current_inside != previous_inside) {
                    const float denominator = previous_distance - current_distance;
                    if (std::abs(denominator) > 1e-20f)
                        clipped.push_back(interpolate(previous, current,
                            previous_distance / denominator));
                }
                if (current_inside) clipped.push_back(current);
                previous = current;
                previous_distance = current_distance;
                previous_inside = current_inside;
            }
            polygon.swap(clipped);
        }
        if (polygon.size() < 3) continue;
        for (std::size_t vertex = 1; vertex + 1 < polygon.size(); ++vertex) {
            const auto a = project(polygon[0]);
            const auto b = project(polygon[vertex]);
            const auto c = project(polygon[vertex + 1]);
            triangles.push_back({{a.first, b.first, c.first},
                (a.second + b.second + c.second) / 3.0f});
        }
    }
    std::stable_sort(triangles.begin(), triangles.end(), [](const ProjectedTriangle& a,
                                                             const ProjectedTriangle& b) {
        return a.depth > b.depth;
    });
    if (triangles.size() > static_cast<std::size_t>(INT32_MAX) / 3u) {
        SDL_SetError("clipped 3D geometry exceeds SDL vertex limits");
        return PROTEUS_GFX_SDL2_INVALID_ARGUMENT;
    }
    std::vector<SDL_Vertex> ordered;
    ordered.reserve(triangles.size() * 3u);
    for (const auto& triangle : triangles) {
        ordered.push_back(triangle.vertices[0]);
        ordered.push_back(triangle.vertices[1]);
        ordered.push_back(triangle.vertices[2]);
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
#if defined(__cpp_exceptions)
} catch (...) {
    SDL_SetError("3D geometry allocation failed");
    return PROTEUS_GFX_SDL2_RENDER_ERROR;
}
#else
}
#endif
