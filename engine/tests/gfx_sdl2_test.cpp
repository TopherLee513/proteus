#include <proteus/gfx_sdl2.h>
#include <SDL.h>

#include <cstdint>
#include <cstdlib>
#include <iostream>

static int check_pixel(SDL_Surface *surface, int x, int y, uint8_t r, uint8_t g, uint8_t b) {
    if (SDL_LockSurface(surface) < 0) return 1;
    const auto *row = static_cast<const uint8_t *>(surface->pixels) + y * surface->pitch;
    const auto pixel = *reinterpret_cast<const uint32_t *>(row + x * surface->format->BytesPerPixel);
    uint8_t actual_r = 0, actual_g = 0, actual_b = 0, actual_a = 0;
    SDL_GetRGBA(pixel, surface->format, &actual_r, &actual_g, &actual_b, &actual_a);
    SDL_UnlockSurface(surface);
    return actual_r != r || actual_g != g || actual_b != b;
}

static int check_pixel_near(SDL_Surface *surface, int x, int y,
                            uint8_t r, uint8_t g, uint8_t b, uint8_t tolerance) {
    if (SDL_LockSurface(surface) < 0) return 1;
    const auto *row = static_cast<const uint8_t *>(surface->pixels) + y * surface->pitch;
    const auto pixel = *reinterpret_cast<const uint32_t *>(row + x * surface->format->BytesPerPixel);
    uint8_t actual_r = 0, actual_g = 0, actual_b = 0, actual_a = 0;
    SDL_GetRGBA(pixel, surface->format, &actual_r, &actual_g, &actual_b, &actual_a);
    SDL_UnlockSurface(surface);
    const auto within = [tolerance](uint8_t actual, uint8_t expected) {
        return actual >= expected ? actual - expected <= tolerance : expected - actual <= tolerance;
    };
    return !within(actual_r, r) || !within(actual_g, g) || !within(actual_b, b);
}

int main() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << SDL_GetError() << '\n';
        return EXIT_FAILURE;
    }
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(0, 64, 64, 32, SDL_PIXELFORMAT_RGBA32);
    SDL_Renderer *renderer = surface ? SDL_CreateSoftwareRenderer(surface) : nullptr;
    if (!renderer) {
        std::cerr << SDL_GetError() << '\n';
        if (surface) SDL_FreeSurface(surface);
        SDL_Quit();
        return EXIT_FAILURE;
    }
    void *texture = nullptr;
    const uint8_t blue_pixel[] = {0, 0, 255, 255};
    if (proteus_gfx_sdl2_create_texture_rgba8(renderer, blue_pixel, 1, 1, 4, &texture) != PROTEUS_GFX_SDL2_OK ||
        proteus_gfx_sdl2_update_texture_rgba8(texture, blue_pixel, 1, 1, 4) != PROTEUS_GFX_SDL2_OK ||
        proteus_gfx_sdl2_update_texture_rgba8(texture, blue_pixel, 2, 1, 8) != PROTEUS_GFX_SDL2_INVALID_ARGUMENT) {
        std::cerr << SDL_GetError() << '\n';
        proteus_gfx_sdl2_destroy_texture(texture);
        SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    void *invalid_texture = nullptr;
    if (proteus_gfx_sdl2_create_texture_rgba8(renderer, blue_pixel, 1, 1, 3,
            &invalid_texture) != PROTEUS_GFX_SDL2_INVALID_ARGUMENT || invalid_texture) {
        proteus_gfx_sdl2_destroy_texture(texture);
        SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    const ProteusGfxVertex2D rectangle[] = {
        {8, 8, 0, 0, {255, 0, 0, 255}}, {56, 8, 0, 0, {255, 0, 0, 255}},
        {56, 56, 0, 0, {255, 0, 0, 255}}, {8, 56, 0, 0, {255, 0, 0, 255}}
    };
    const uint32_t rectangle_indices[] = {0, 1, 2, 0, 2, 3};
    if (proteus_gfx_sdl2_draw_triangles_2d(renderer, nullptr, rectangle, 4,
            rectangle_indices, 6) != PROTEUS_GFX_SDL2_OK) {
        std::cerr << SDL_GetError() << '\n';
        SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    SDL_RenderPresent(renderer);
    if (check_pixel(surface, 20, 20, 255, 0, 0)) {
        std::cerr << "2D indexed triangle color mismatch\n";
        SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }

    ProteusGfxVertex2D textured_rectangle[] = {
        {8, 8, 0, 0, {255, 255, 255, 255}}, {56, 8, 1, 0, {255, 255, 255, 255}},
        {56, 56, 1, 1, {255, 255, 255, 255}}, {8, 56, 0, 1, {255, 255, 255, 255}}
    };
    if (proteus_gfx_sdl2_draw_triangles_2d(renderer, texture, textured_rectangle, 4,
            rectangle_indices, 6) != PROTEUS_GFX_SDL2_OK) {
        std::cerr << SDL_GetError() << '\n';
        proteus_gfx_sdl2_destroy_texture(texture); SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    SDL_RenderPresent(renderer);
    if (check_pixel(surface, 20, 20, 0, 0, 255)) {
        std::cerr << "textured 2D triangle color mismatch\n";
        proteus_gfx_sdl2_destroy_texture(texture); SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }

    const uint8_t white_pixel[] = {255, 255, 255, 255};
    if (proteus_gfx_sdl2_update_texture_rgba8(texture, white_pixel, 1, 1, 4) != PROTEUS_GFX_SDL2_OK) {
        std::cerr << "white texture update failed: " << SDL_GetError() << '\n';
        proteus_gfx_sdl2_destroy_texture(texture); SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    ProteusGfxVertex2D tinted_rectangle[] = {
        {8, 8, 0, 0, {128, 64, 255, 255}}, {56, 8, 1, 0, {128, 64, 255, 255}},
        {56, 56, 1, 1, {128, 64, 255, 255}}, {8, 56, 0, 1, {128, 64, 255, 255}}
    };
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    if (proteus_gfx_sdl2_draw_triangles_2d(renderer, texture, tinted_rectangle, 4,
            rectangle_indices, 6) != PROTEUS_GFX_SDL2_OK) {
        std::cerr << "vertex color modulation draw failed: " << SDL_GetError() << '\n';
        proteus_gfx_sdl2_destroy_texture(texture); SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    SDL_RenderPresent(renderer);
    if (check_pixel(surface, 20, 20, 128, 64, 255)) {
        std::cerr << "vertex color did not modulate the sampled texture\n";
        proteus_gfx_sdl2_destroy_texture(texture); SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }

    if (SDL_SetTextureBlendMode(static_cast<SDL_Texture *>(texture), SDL_BLENDMODE_BLEND) < 0) {
        std::cerr << "texture alpha blending unavailable: " << SDL_GetError() << '\n';
        proteus_gfx_sdl2_destroy_texture(texture); SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    ProteusGfxVertex2D translucent_rectangle[] = {
        {8, 8, 0, 0, {255, 0, 0, 128}}, {56, 8, 1, 0, {255, 0, 0, 128}},
        {56, 56, 1, 1, {255, 0, 0, 128}}, {8, 56, 0, 1, {255, 0, 0, 128}}
    };
    SDL_SetRenderDrawColor(renderer, 0, 0, 255, 255);
    SDL_RenderClear(renderer);
    if (proteus_gfx_sdl2_draw_triangles_2d(renderer, texture, translucent_rectangle, 4,
            rectangle_indices, 6) != PROTEUS_GFX_SDL2_OK) {
        std::cerr << "alpha blended geometry draw failed: " << SDL_GetError() << '\n';
        proteus_gfx_sdl2_destroy_texture(texture); SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    SDL_RenderPresent(renderer);
    if (check_pixel_near(surface, 20, 20, 128, 0, 127, 1)) {
        std::cerr << "texture/vertex alpha did not blend over the destination\n";
        proteus_gfx_sdl2_destroy_texture(texture); SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }

    SDL_Rect clip{24, 24, 16, 16};
    SDL_RenderSetClipRect(renderer, &clip);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    const ProteusGfxVertex2D clipped_rectangle[] = {
        {8, 8, 0, 0, {0, 255, 0, 255}}, {56, 8, 0, 0, {0, 255, 0, 255}},
        {56, 56, 0, 0, {0, 255, 0, 255}}, {8, 56, 0, 0, {0, 255, 0, 255}}
    };
    if (proteus_gfx_sdl2_draw_triangles_2d(renderer, nullptr, clipped_rectangle, 4,
            rectangle_indices, 6) != PROTEUS_GFX_SDL2_OK) {
        std::cerr << "clipped geometry draw failed: " << SDL_GetError() << '\n';
        proteus_gfx_sdl2_destroy_texture(texture); SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    SDL_RenderPresent(renderer);
    if (check_pixel(surface, 28, 28, 0, 255, 0) || check_pixel(surface, 20, 20, 0, 0, 0) ||
        check_pixel(surface, 44, 28, 0, 0, 0)) {
        std::cerr << "SDL renderer clip rectangle was not respected by indexed geometry\n";
        SDL_RenderSetClipRect(renderer, nullptr);
        proteus_gfx_sdl2_destroy_texture(texture); SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    SDL_RenderSetClipRect(renderer, nullptr);

    const ProteusGfxVertex3D triangle[] = {
        {-0.5f, -0.5f, 0, 0, 0, {0, 255, 0, 255}},
        {0.5f, -0.5f, 0, 0, 0, {0, 255, 0, 255}},
        {0, 0.5f, 0, 0, 0, {0, 255, 0, 255}}
    };
    const uint32_t triangle_indices[] = {0, 1, 2};
    const float identity[] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    if (proteus_gfx_sdl2_draw_triangles_3d(renderer, nullptr, triangle, 3,
            triangle_indices, 3, identity) != PROTEUS_GFX_SDL2_OK) {
        std::cerr << SDL_GetError() << '\n';
        SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    SDL_RenderPresent(renderer);
    if (check_pixel(surface, 32, 32, 0, 255, 0)) {
        std::cerr << "3D projected triangle color mismatch\n";
        SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    const ProteusGfxVertex3D near_crossing[] = {
        {-0.8f, -0.8f, -2.0f, 0, 0, {255, 255, 0, 255}},
        {0.8f, -0.8f, 0.0f, 0, 0, {255, 255, 0, 255}},
        {0.0f, 0.8f, 0.0f, 0, 0, {255, 255, 0, 255}}
    };
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    if (proteus_gfx_sdl2_draw_triangles_3d(renderer, nullptr, near_crossing, 3,
            triangle_indices, 3, identity) != PROTEUS_GFX_SDL2_OK) {
        std::cerr << "near-plane crossing triangle failed to clip: " << SDL_GetError() << '\n';
        SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    SDL_RenderPresent(renderer);
    if (check_pixel(surface, 32, 32, 255, 255, 0)) {
        std::cerr << "near-plane crossing triangle did not preserve its visible portion\n";
        SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    const ProteusGfxVertex3D outside_near[] = {
        {-0.5f, -0.5f, -2.0f, 0, 0, {255, 255, 0, 255}},
        {0.5f, -0.5f, -2.0f, 0, 0, {255, 255, 0, 255}},
        {0.0f, 0.5f, -2.0f, 0, 0, {255, 255, 0, 255}}
    };
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    if (proteus_gfx_sdl2_draw_triangles_3d(renderer, nullptr, outside_near, 3,
            triangle_indices, 3, identity) != PROTEUS_GFX_SDL2_OK) {
        std::cerr << "fully clipped triangle returned a draw error: " << SDL_GetError() << '\n';
        SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    SDL_RenderPresent(renderer);
    if (check_pixel(surface, 32, 32, 0, 0, 0)) {
        std::cerr << "triangle outside the near plane was rendered\n";
        SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    const ProteusGfxVertex3D overlapping[] = {
        {-0.5f, -0.5f, -0.5f, 0, 0, {255, 0, 0, 255}},
        {0.5f, -0.5f, -0.5f, 0, 0, {255, 0, 0, 255}},
        {0, 0.5f, -0.5f, 0, 0, {255, 0, 0, 255}},
        {-0.5f, -0.5f, 0.5f, 0, 0, {0, 0, 255, 255}},
        {0.5f, -0.5f, 0.5f, 0, 0, {0, 0, 255, 255}},
        {0, 0.5f, 0.5f, 0, 0, {0, 0, 255, 255}}
    };
    const uint32_t overlapping_indices[] = {0, 1, 2, 3, 4, 5};
    if (proteus_gfx_sdl2_draw_triangles_3d(renderer, nullptr, overlapping, 6,
            overlapping_indices, 6, identity) != PROTEUS_GFX_SDL2_OK) {
        std::cerr << SDL_GetError() << '\n';
        proteus_gfx_sdl2_destroy_texture(texture); SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    SDL_RenderPresent(renderer);
    if (check_pixel(surface, 32, 32, 255, 0, 0)) {
        std::cerr << "3D back-to-front triangle ordering mismatch\n";
        proteus_gfx_sdl2_destroy_texture(texture); SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }
    const uint32_t invalid_indices[] = {0, 1, 4};
    if (proteus_gfx_sdl2_draw_triangles_2d(renderer, nullptr, rectangle, 4,
            rectangle_indices, 3) != PROTEUS_GFX_SDL2_OK ||
        proteus_gfx_sdl2_draw_triangles_2d(renderer, nullptr, rectangle, 4,
            invalid_indices, 3) != PROTEUS_GFX_SDL2_INVALID_ARGUMENT ||
        proteus_gfx_sdl2_draw_triangles_2d(renderer, nullptr, rectangle, 4,
            rectangle_indices, 5) != PROTEUS_GFX_SDL2_INVALID_ARGUMENT) {
        std::cerr << "geometry validation mismatch\n";
        SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); SDL_Quit();
        return EXIT_FAILURE;
    }

    proteus_gfx_sdl2_destroy_texture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_FreeSurface(surface);
    SDL_Quit();
    return EXIT_SUCCESS;
}
