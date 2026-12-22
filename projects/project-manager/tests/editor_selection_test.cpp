#include "project_editor_screen.hpp"

#include <proteus/sdl2.h>

#include <SDL.h>

#include <cstdio>
#include <string>

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    if (proteus_sdl2_init() != 0) {
        std::fprintf(stderr, "SDL init failed: %s\n", proteus_sdl2_error());
        return 3;
    }
    SDL_Window* window = SDL_CreateWindow("Proteus Editor selection test",
        SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 1280, 820, 0);
    if (!window) {
        std::fprintf(stderr, "window creation failed: %s\n", SDL_GetError());
        proteus_sdl2_shutdown();
        return 4;
    }
    auto* renderer = static_cast<SDL_Renderer*>(proteus_sdl2_create_renderer(window));
    if (!renderer) {
        std::fprintf(stderr, "renderer creation failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        proteus_sdl2_shutdown();
        return 5;
    }

    int result = 0;
    {
        ProjectEditorScreen screen(renderer, argv[1]);
        // Scene Tree starts at (24, 336) in the 1280x820 Editor. PlayerName
        // is row six in the sample scene's depth-first order.
        SDL_Event click{};
        click.type = SDL_MOUSEBUTTONDOWN;
        click.button.button = SDL_BUTTON_LEFT;
        click.button.x = 32;
        click.button.y = 336 + 6 * 28 + 14;
        screen.handle_event(&click);
        if (screen.selected_node_name() != "PlayerName") {
            std::fprintf(stderr, "scene tree selected '%s', expected PlayerName\n",
                screen.selected_node_name().c_str());
            result = 6;
        }
        std::string error;
        if (result == 0 && !screen.render(error)) {
            std::fprintf(stderr, "Engine Editor render failed: %s\n", error.c_str());
            result = 7;
        }
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    proteus_sdl2_shutdown();
    return result;
}
