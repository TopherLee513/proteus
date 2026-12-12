#include <proteus/raylib_sdl2.h>
#include <proteus/sdl2_compat.h>
static const char *layer_error;
const char *proteus_raylib_sdl2_error(void) { return layer_error ? layer_error : ""; }
int proteus_raylib_sdl2_open(ProteusRaylibSdl2 *platform, int width, int height, const char *title) {
    SDL_Window *window;
    SDL_Renderer *renderer;
    layer_error = NULL;
    if (!platform || width < 1 || height < 1) { layer_error = "missing platform"; return 1; }
    platform->width = width;
    platform->height = height;
    platform->should_close = 0;
    platform->window = NULL;
    platform->renderer = NULL;
    window = SDL_CreateWindow(title ? title : "proteus", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, width, height, SDL_WINDOW_HIDDEN);
    if (!window) { layer_error = SDL_GetError(); return 1; }
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    if (!renderer) { layer_error = SDL_GetError(); SDL_DestroyWindow(window); return 1; }
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    platform->window = window;
    platform->renderer = renderer;
    return 0;
}
void proteus_raylib_sdl2_poll(ProteusRaylibSdl2 *platform) {
    SDL_Event event;
    if (!platform) return;
    while (SDL_PollEvent(&event)) if (event.type == SDL_QUIT) platform->should_close = 1;
}
void proteus_raylib_sdl2_present(ProteusRaylibSdl2 *platform) {
    if (platform && platform->renderer) SDL_RenderPresent((SDL_Renderer *)platform->renderer);
}
void proteus_raylib_sdl2_close(ProteusRaylibSdl2 *platform) {
    if (!platform) return;
    if (platform->renderer) SDL_DestroyRenderer((SDL_Renderer *)platform->renderer);
    if (platform->window) SDL_DestroyWindow((SDL_Window *)platform->window);
    platform->renderer = NULL;
    platform->window = NULL;
}
