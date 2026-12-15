#include <proteus/ui_sdl2.hpp>

#include <SDL.h>

#include <cstdio>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

SDL_Color pixel_at(SDL_Renderer* renderer, int x, int y) {
    std::vector<uint8_t> pixels(64u * 64u * 4u);
    if (SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_RGBA32,
                             pixels.data(), 64 * 4) != 0)
        throw std::runtime_error(SDL_GetError());
    const size_t offset = static_cast<size_t>(y * 64 + x) * 4u;
    return SDL_Color{pixels[offset], pixels[offset + 1], pixels[offset + 2], pixels[offset + 3]};
}
}

int main() {
    SDL_Surface* surface = nullptr;
    SDL_Renderer* native = nullptr;
    try {
        if (SDL_Init(SDL_INIT_VIDEO) != 0) throw std::runtime_error(SDL_GetError());
        surface = SDL_CreateRGBSurfaceWithFormat(0, 64, 64, 32, SDL_PIXELFORMAT_RGBA32);
        if (!surface) throw std::runtime_error(SDL_GetError());
        native = SDL_CreateSoftwareRenderer(surface);
        if (!native) throw std::runtime_error(SDL_GetError());

        auto root = std::make_unique<proteus::Control>("Root");
        auto primary = std::make_unique<proteus::Button>("Primary");
        primary->position = {4, 4};
        primary->size = {24, 24};
        primary->normal_color = {1, 0, 0, 1};
        auto gamepad = std::make_unique<proteus::WiiUGamePadViewport>("GamePad");
        auto secondary = std::make_unique<proteus::Button>("Secondary");
        secondary->position = {36, 36};
        secondary->size = {24, 24};
        secondary->normal_color = {0, 0, 1, 1};
        gamepad->add_child(std::move(secondary));
        root->add_child(std::move(primary));
        root->add_child(std::move(gamepad));

        proteus::Sdl2UiRenderer ui(native);
        std::string error;
        SDL_SetRenderDrawColor(native, 0, 0, 0, 255);
        SDL_RenderClear(native);
        require(ui.draw(*root, error), error.c_str());
        auto main_pixel = pixel_at(native, 12, 12);
        auto hidden_gamepad_pixel = pixel_at(native, 44, 44);
        require(main_pixel.r > 240 && main_pixel.b < 16,
                "Primary display did not draw its own button");
        require(hidden_gamepad_pixel.r < 16 && hidden_gamepad_pixel.b < 16,
                "Primary display drew a GamePad-only button");

        SDL_SetRenderDrawColor(native, 0, 0, 0, 255);
        SDL_RenderClear(native);
        require(ui.draw_display(*root, proteus::SceneDisplayTarget::WiiUGamePad, error), error.c_str());
        auto hidden_primary_pixel = pixel_at(native, 12, 12);
        auto gamepad_pixel = pixel_at(native, 44, 44);
        require(hidden_primary_pixel.r < 16 && hidden_primary_pixel.b < 16,
                "GamePad display drew a primary-only button");
        require(gamepad_pixel.b > 240 && gamepad_pixel.r < 16,
                "GamePad display did not draw its own button");

        SDL_DestroyRenderer(native);
        SDL_FreeSurface(surface);
        SDL_Quit();
        return 0;
    } catch (const std::exception& exception) {
        std::fprintf(stderr, "%s\n", exception.what());
        if (native) SDL_DestroyRenderer(native);
        if (surface) SDL_FreeSurface(surface);
        SDL_Quit();
        return 1;
    }
}
