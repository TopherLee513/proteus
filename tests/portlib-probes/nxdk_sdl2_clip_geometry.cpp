#include <SDL.h>

#include <cstdio>
#include <memory>

namespace {
constexpr int kWidth = 32;
constexpr int kHeight = 32;

using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_FreeSurface)>;
using Renderer = std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>;
using Texture = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;

bool pixelIs(const SDL_Surface& surface, int x, int y,
             Uint8 expectedR, Uint8 expectedG, Uint8 expectedB)
{
    const auto* row = static_cast<const Uint8*>(surface.pixels) + y * surface.pitch;
    Uint32 pixel = 0;
    SDL_memcpy(&pixel, row + x * surface.format->BytesPerPixel, sizeof(pixel));
    Uint8 r = 0, g = 0, b = 0, a = 0;
    SDL_GetRGBA(pixel, surface.format, &r, &g, &b, &a);
    return r == expectedR && g == expectedG && b == expectedB;
}

bool checkGeometry(SDL_Renderer& renderer, SDL_Surface& target,
                   SDL_Texture* texture, SDL_Color vertexColor,
                   Uint8 expectedR, Uint8 expectedG, Uint8 expectedB)
{
    SDL_Vertex vertices[3] = {
        {{0.0f, 0.0f}, vertexColor, {0.0f, 0.0f}},
        {{20.0f, 0.0f}, vertexColor, {1.0f, 0.0f}},
        {{0.0f, 20.0f}, vertexColor, {0.0f, 1.0f}}
    };
    const SDL_Rect viewport{4, 4, 24, 24};
    const SDL_Rect clip{4, 4, 6, 6};

    if (SDL_FillRect(&target, nullptr, SDL_MapRGBA(target.format, 0, 0, 0, 255)) < 0 ||
        SDL_RenderSetViewport(&renderer, &viewport) < 0 ||
        SDL_RenderSetClipRect(&renderer, &clip) < 0 ||
        SDL_RenderGeometry(&renderer, texture, vertices, 3, nullptr, 0) < 0) {
        std::fprintf(stderr, "clipped geometry setup failed: %s\n", SDL_GetError());
        return false;
    }
    SDL_RenderPresent(&renderer);

    if (!pixelIs(target, 9, 9, expectedR, expectedG, expectedB)) {
        std::fprintf(stderr, "clipped geometry did not draw its interior pixel\n");
        return false;
    }
    for (int y = 0; y < kHeight; ++y) {
        for (int x = 0; x < kWidth; ++x) {
            if (x >= 8 && x < 14 && y >= 8 && y < 14) continue;
            if (!pixelIs(target, x, y, 0, 0, 0)) {
                std::fprintf(stderr, "geometry escaped the clip rectangle at (%d,%d)\n", x, y);
                return false;
            }
        }
    }

    if (SDL_RenderSetClipRect(&renderer, nullptr) < 0 ||
        SDL_RenderGeometry(&renderer, texture, vertices, 3, nullptr, 0) < 0) {
        std::fprintf(stderr, "clip reset or following geometry failed: %s\n", SDL_GetError());
        return false;
    }
    SDL_RenderPresent(&renderer);
    if (!pixelIs(target, 15, 8, expectedR, expectedG, expectedB)) {
        std::fprintf(stderr, "geometry remained clipped after clip reset\n");
        return false;
    }
    return true;
}
} // namespace

int main()
{
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    const bool passed = [&]() {
        Surface target(SDL_CreateRGBSurfaceWithFormat(0, kWidth, kHeight, 32,
                                                       SDL_PIXELFORMAT_RGBA32), SDL_FreeSurface);
        Surface source(SDL_CreateRGBSurfaceWithFormat(0, 2, 2, 32,
                                                       SDL_PIXELFORMAT_RGBA32), SDL_FreeSurface);
        if (!target || !source) {
            std::fprintf(stderr, "surface creation failed: %s\n", SDL_GetError());
            return false;
        }
        SDL_FillRect(source.get(), nullptr, SDL_MapRGBA(source->format, 0, 255, 0, 255));

        Renderer renderer(SDL_CreateSoftwareRenderer(target.get()), SDL_DestroyRenderer);
        if (!renderer) {
            std::fprintf(stderr, "software renderer creation failed: %s\n", SDL_GetError());
            return false;
        }
        Texture texture(SDL_CreateTextureFromSurface(renderer.get(), source.get()), SDL_DestroyTexture);
        if (!texture) {
            std::fprintf(stderr, "texture creation failed: %s\n", SDL_GetError());
            return false;
        }

        const SDL_Color red{255, 0, 0, 255};
        const SDL_Color white{255, 255, 255, 255};
        const bool flat = checkGeometry(*renderer, *target, nullptr, red, 255, 0, 0);
        return flat && checkGeometry(*renderer, *target, texture.get(), white, 0, 255, 0);
    }();
    SDL_Quit();
    if (!passed) return 1;

    std::puts("SDL software renderer geometry clip and reset passed (flat + textured)");
    return 0;
}
