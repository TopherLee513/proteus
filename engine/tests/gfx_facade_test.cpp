#include <proteus/gfx.h>
#include <SDL.h>

#include <cstdint>
#include <cstdlib>
#include <iostream>

static bool pixel_is(SDL_Surface *surface, int x, int y, uint8_t r, uint8_t g, uint8_t b) {
    if (SDL_LockSurface(surface) < 0) return false;
    const auto *row = static_cast<const uint8_t *>(surface->pixels) + y * surface->pitch;
    const auto pixel = *reinterpret_cast<const uint32_t *>(row + x * surface->format->BytesPerPixel);
    uint8_t actual_r = 0, actual_g = 0, actual_b = 0, actual_a = 0;
    SDL_GetRGBA(pixel, surface->format, &actual_r, &actual_g, &actual_b, &actual_a);
    SDL_UnlockSurface(surface);
    if (actual_r != r || actual_g != g || actual_b != b) {
        std::cerr << "pixel mismatch at " << x << ',' << y << ": got "
                  << static_cast<int>(actual_r) << ',' << static_cast<int>(actual_g) << ','
                  << static_cast<int>(actual_b) << " expected " << static_cast<int>(r) << ','
                  << static_cast<int>(g) << ',' << static_cast<int>(b) << "\n";
        return false;
    }
    return true;
}

int main() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) return EXIT_FAILURE;
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(0, 32, 32, 32, SDL_PIXELFORMAT_RGBA32);
    SDL_Renderer *renderer = surface ? SDL_CreateSoftwareRenderer(surface) : nullptr;
    ProteusGfxDevice *device = nullptr;
    if (!renderer || proteus_gfx_create_sdl2(renderer, &device) != PROTEUS_GFX_OK) {
        std::cerr << SDL_GetError() << '\n';
        if (renderer) SDL_DestroyRenderer(renderer);
        if (surface) SDL_FreeSurface(surface);
        SDL_Quit();
        return EXIT_FAILURE;
    }

    ProteusGfxCapabilitiesV1 caps{};
    caps.struct_size = sizeof(caps);
    const uint64_t expected = PROTEUS_GFX_CAP_RGBA8_TEXTURES |
        PROTEUS_GFX_CAP_COLORED_TRIANGLES_2D | PROTEUS_GFX_CAP_TEXTURED_TRIANGLES_2D |
        PROTEUS_GFX_CAP_MVP_TRIANGLES_3D | PROTEUS_GFX_CAP_ALPHA_BLEND |
        PROTEUS_GFX_CAP_PRESENT | PROTEUS_GFX_CAP_STATIC_MESHES;
    if (proteus_gfx_get_capabilities_v1(device, &caps) != PROTEUS_GFX_OK ||
        caps.api_version != 1 || caps.backend != PROTEUS_GFX_BACKEND_ID_SDL2 ||
        caps.width != 32 || caps.height != 32 ||
        (caps.supported & ~PROTEUS_GFX_CAP_RENDER_TARGETS) != expected ||
        (static_cast<bool>(caps.supported & PROTEUS_GFX_CAP_RENDER_TARGETS) ==
         static_cast<bool>(caps.unsupported & PROTEUS_GFX_CAP_RENDER_TARGETS)) ||
        !(caps.unsupported & PROTEUS_GFX_CAP_DEPTH_TEST) ||
        proteus_gfx_wait_idle(device) != PROTEUS_GFX_UNSUPPORTED) {
        proteus_gfx_destroy(device); SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }

    const uint8_t clear[] = {12, 24, 36, 255};
    const uint8_t blue[] = {0, 0, 255, 255};
    void *texture = nullptr;
    if (proteus_gfx_texture_create_rgba8(device, blue, 1, 1, 4, &texture) != PROTEUS_GFX_OK ||
        !texture || proteus_gfx_texture_update_rgba8(device, texture, blue, 1, 1, 4) != PROTEUS_GFX_OK) {
        if (texture) proteus_gfx_texture_destroy(device, texture);
        proteus_gfx_destroy(device); SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    ProteusGfxDevice *other_device = nullptr;
    if (proteus_gfx_create_sdl2(renderer, &other_device) != PROTEUS_GFX_OK ||
        proteus_gfx_texture_update_rgba8(other_device, texture, blue, 1, 1, 4) != PROTEUS_GFX_INVALID_ARGUMENT) {
        if (other_device) proteus_gfx_destroy(other_device);
        proteus_gfx_texture_destroy(device, texture);
        proteus_gfx_destroy(device); SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    proteus_gfx_destroy(other_device);
    const ProteusGfxVertex2D triangle[] = {
        {4, 4, 0, 0, {255, 0, 0, 255}},
        {28, 4, 0, 0, {255, 0, 0, 255}},
        {16, 28, 0, 0, {255, 0, 0, 255}}
    };
    ProteusGfxVertex2D mesh_source[] = {
        {4, 4, 0, 0, {255, 0, 0, 255}},
        {28, 4, 0, 0, {255, 0, 0, 255}},
        {16, 28, 0, 0, {255, 0, 0, 255}}
    };
    const ProteusGfxVertex2D textured_triangle[] = {
        {4, 4, 0, 0, {255, 255, 255, 255}},
        {28, 4, 0, 0, {255, 255, 255, 255}},
        {16, 28, 0, 0, {255, 255, 255, 255}}
    };
    const ProteusGfxVertex2D translucent_triangle[] = {
        {4, 4, 0, 0, {255, 0, 0, 128}},
        {28, 4, 0, 0, {255, 0, 0, 128}},
        {16, 28, 0, 0, {255, 0, 0, 128}}
    };
    const uint32_t indices[] = {0, 1, 2};
    ProteusGfxMesh *mesh = nullptr;
    const ProteusGfxVertex3D vertices_3d[] = {
        {-0.5f, -0.5f, 0, 0, 0, {0, 255, 0, 255}},
        {0.5f, -0.5f, 0, 0, 0, {0, 255, 0, 255}},
        {0, 0.5f, 0, 0, 0, {0, 255, 0, 255}}
    };
    ProteusGfxMesh *mesh_3d = nullptr;
    uint64_t mesh_bytes = 0;
    if (proteus_gfx_mesh_create_2d(device, mesh_source, 3, indices, 3, &mesh) != PROTEUS_GFX_OK ||
        !mesh || proteus_gfx_mesh_memory_bytes(mesh, &mesh_bytes) != PROTEUS_GFX_OK ||
        mesh_bytes != sizeof(mesh_source) + sizeof(indices) ||
        proteus_gfx_mesh_create_3d(device, vertices_3d, 3, indices, 3, &mesh_3d) != PROTEUS_GFX_OK ||
        !mesh_3d || proteus_gfx_mesh_memory_bytes(mesh_3d, &mesh_bytes) != PROTEUS_GFX_OK ||
        mesh_bytes != sizeof(vertices_3d) + sizeof(indices)) {
        if (mesh) proteus_gfx_mesh_destroy(device, mesh);
        if (mesh_3d) proteus_gfx_mesh_destroy(device, mesh_3d);
        proteus_gfx_texture_destroy(device, texture);
        proteus_gfx_destroy(device); SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    for (auto &vertex : mesh_source) vertex.rgba[0] = 0;
    for (auto &vertex : mesh_source) vertex.rgba[1] = 255;
    for (auto &vertex : mesh_source) vertex.rgba[2] = 0;
    for (auto &vertex : mesh_source) vertex.rgba[3] = 255;
    ProteusGfxDevice *foreign_device = nullptr;
    ProteusGfxMesh *invalid_mesh = nullptr;
    const uint32_t bad_indices[] = {0, 1, 3};
    const bool wrong_owner_rejected = proteus_gfx_create_sdl2(renderer, &foreign_device) == PROTEUS_GFX_OK &&
        proteus_gfx_draw_mesh_2d(foreign_device, mesh, nullptr) == PROTEUS_GFX_INVALID_ARGUMENT &&
        proteus_gfx_mesh_create_2d(device, triangle, 3, bad_indices, 3, &invalid_mesh) ==
            PROTEUS_GFX_INVALID_ARGUMENT && !invalid_mesh;
    proteus_gfx_destroy(foreign_device);
    if (!wrong_owner_rejected) {
        proteus_gfx_mesh_destroy(device, mesh);
        proteus_gfx_mesh_destroy(device, mesh_3d);
        proteus_gfx_texture_destroy(device, texture);
        proteus_gfx_destroy(device); SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    const float identity[] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    const bool rendered = proteus_gfx_draw_mesh_2d(device, mesh_3d, nullptr) == PROTEUS_GFX_INVALID_ARGUMENT &&
        proteus_gfx_mesh_update_2d(device, mesh, mesh_source, 3, bad_indices, 3) ==
            PROTEUS_GFX_INVALID_ARGUMENT &&
        proteus_gfx_clear_rgba8(device, clear) == PROTEUS_GFX_OK &&
        proteus_gfx_draw_triangles_2d(device, nullptr, triangle, 3, indices, 3) == PROTEUS_GFX_OK &&
        proteus_gfx_present(device) == PROTEUS_GFX_OK &&
        pixel_is(surface, 16, 12, 255, 0, 0) && pixel_is(surface, 1, 1, 12, 24, 36) &&
        proteus_gfx_clear_rgba8(device, clear) == PROTEUS_GFX_OK &&
        proteus_gfx_draw_mesh_2d(device, mesh, nullptr) == PROTEUS_GFX_OK &&
        proteus_gfx_present(device) == PROTEUS_GFX_OK && pixel_is(surface, 16, 12, 255, 0, 0) &&
        proteus_gfx_mesh_update_2d(device, mesh, mesh_source, 3, indices, 3) == PROTEUS_GFX_OK &&
        proteus_gfx_clear_rgba8(device, clear) == PROTEUS_GFX_OK &&
        proteus_gfx_draw_mesh_2d(device, mesh, nullptr) == PROTEUS_GFX_OK &&
        proteus_gfx_present(device) == PROTEUS_GFX_OK && pixel_is(surface, 16, 12, 0, 255, 0) &&
        proteus_gfx_clear_rgba8(device, clear) == PROTEUS_GFX_OK &&
        proteus_gfx_draw_mesh_3d(device, mesh_3d, nullptr, identity) == PROTEUS_GFX_OK &&
        proteus_gfx_present(device) == PROTEUS_GFX_OK && pixel_is(surface, 16, 12, 0, 255, 0) &&
        proteus_gfx_clear_rgba8(device, clear) == PROTEUS_GFX_OK &&
        proteus_gfx_draw_triangles_2d(device, texture, textured_triangle, 3, indices, 3) == PROTEUS_GFX_OK &&
        proteus_gfx_present(device) == PROTEUS_GFX_OK && pixel_is(surface, 16, 12, 0, 0, 255) &&
        proteus_gfx_set_blend_mode(device, PROTEUS_GFX_BLEND_ALPHA) == PROTEUS_GFX_OK &&
        proteus_gfx_clear_rgba8(device, clear) == PROTEUS_GFX_OK &&
        proteus_gfx_draw_triangles_2d(device, nullptr, translucent_triangle, 3, indices, 3) == PROTEUS_GFX_OK &&
        proteus_gfx_present(device) == PROTEUS_GFX_OK && pixel_is(surface, 16, 12, 132, 11, 17);

    bool target_rendered = true;
    if (caps.supported & PROTEUS_GFX_CAP_RENDER_TARGETS) {
        void *target = nullptr;
        const ProteusGfxVertex2D target_quad[] = {
            {4, 4, 0, 0, {255, 255, 255, 255}}, {28, 4, 1, 0, {255, 255, 255, 255}},
            {28, 28, 1, 1, {255, 255, 255, 255}}, {4, 28, 0, 1, {255, 255, 255, 255}}
        };
        const uint32_t quad_indices[] = {0, 1, 2, 0, 2, 3};
        ProteusGfxMesh *target_mesh = nullptr;
        const uint8_t target_color[] = {0, 255, 0, 255};
        target_rendered = proteus_gfx_render_target_create_rgba8(device, 32, 32, &target) == PROTEUS_GFX_OK &&
            proteus_gfx_render_target_begin(device, target) == PROTEUS_GFX_OK &&
            proteus_gfx_render_target_begin(device, target) == PROTEUS_GFX_UNSUPPORTED &&
            proteus_gfx_draw_triangles_2d(device, target, target_quad, 4, quad_indices, 6) ==
                PROTEUS_GFX_INVALID_ARGUMENT &&
            proteus_gfx_clear_rgba8(device, target_color) == PROTEUS_GFX_OK &&
            proteus_gfx_render_target_end(device) == PROTEUS_GFX_OK &&
            proteus_gfx_mesh_create_2d(device, target_quad, 4, quad_indices, 6,
                &target_mesh) == PROTEUS_GFX_OK &&
            proteus_gfx_clear_rgba8(device, clear) == PROTEUS_GFX_OK &&
            proteus_gfx_draw_mesh_2d(device, target_mesh, target) == PROTEUS_GFX_OK &&
            proteus_gfx_present(device) == PROTEUS_GFX_OK && pixel_is(surface, 16, 16, 0, 255, 0);
        proteus_gfx_mesh_destroy(device, target_mesh);
        proteus_gfx_render_target_destroy(device, target);
    } else {
        void *target = nullptr;
        target_rendered = proteus_gfx_render_target_create_rgba8(device, 4, 4, &target) ==
            PROTEUS_GFX_UNSUPPORTED && target == nullptr;
    }
    std::cout << "SDL render targets: "
              << ((caps.supported & PROTEUS_GFX_CAP_RENDER_TARGETS) ?
                    "supported and pixel-tested" : "reported unsupported") << '\n';

    proteus_gfx_mesh_destroy(device, mesh);
    proteus_gfx_mesh_destroy(device, mesh_3d);
    proteus_gfx_texture_destroy(device, texture);
    proteus_gfx_destroy(device);
    SDL_DestroyRenderer(renderer);
    SDL_FreeSurface(surface);
    SDL_Quit();
    if (!rendered || !target_rendered) {
        std::cerr << "portable graphics facade output mismatch: " << SDL_GetError() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
