#include <proteus/sdl2.h>
#include <SDL.h>

void *proteus_sdl2_create_renderer(void *window) {
    if (!window) {
        SDL_SetError("A window is required to create a renderer");
        return nullptr;
    }
    auto *renderer = SDL_CreateRenderer(static_cast<SDL_Window *>(window), -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) renderer = SDL_CreateRenderer(static_cast<SDL_Window *>(window), -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) renderer = SDL_CreateRenderer(static_cast<SDL_Window *>(window), -1, SDL_RENDERER_SOFTWARE);
    return renderer;
}
