#include <proteus/raylib_sdl2.h>
#include <proteus/sdl2.h>
#include <proteus/sdl2_compat.h>
static const char *layer_error;
const char *proteus_raylib_sdl2_error(void) { return layer_error ? layer_error : ""; }
int proteus_raylib_sdl2_open(ProteusRaylibSdl2 *platform, int width, int height, const char *title) {
    SDL_Window *window;
    SDL_Renderer *renderer;
    layer_error = nullptr;
    if (!platform || width < 1 || height < 1) { layer_error = "missing platform"; return 1; }
    platform->width = width;
    platform->height = height;
    platform->should_close = 0;
    platform->window = nullptr;
    platform->renderer = nullptr;
    window = SDL_CreateWindow(title ? title : "proteus", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, width, height, SDL_WINDOW_HIDDEN);
    if (!window) { layer_error = SDL_GetError(); return 1; }
    renderer = static_cast<SDL_Renderer *>(proteus_sdl2_create_renderer(window));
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
int proteus_raylib_sdl2_show(ProteusRaylibSdl2 *platform) {
    if (!platform || !platform->window) {
        layer_error = "window is not open";
        return 1;
    }
    layer_error = nullptr;
    SDL_ShowWindow(static_cast<SDL_Window *>(platform->window));
    return 0;
}

static SDL_Renderer *set_draw_color(ProteusRaylibSdl2 *platform, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    if (!platform || !platform->renderer) {
        layer_error = "renderer is not open";
        return nullptr;
    }
    SDL_Renderer *renderer = static_cast<SDL_Renderer *>(platform->renderer);
    if (SDL_SetRenderDrawColor(renderer, r, g, b, a) < 0) {
        layer_error = SDL_GetError();
        return nullptr;
    }
    layer_error = nullptr;
    return renderer;
}

int proteus_raylib_sdl2_clear(ProteusRaylibSdl2 *platform, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    SDL_Renderer *renderer = set_draw_color(platform, r, g, b, a);
    if (!renderer) return 1;
    if (SDL_RenderClear(renderer) == 0) return 0;
    layer_error = SDL_GetError();
    return 1;
}

int proteus_raylib_sdl2_fill_rect(ProteusRaylibSdl2 *platform, int x, int y, int width, int height,
                                uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    if (width <= 0 || height <= 0) {
        layer_error = "rectangle dimensions must be positive";
        return 1;
    }
    SDL_Renderer *renderer = set_draw_color(platform, r, g, b, a);
    if (!renderer) return 1;
    const SDL_Rect area = {x, y, width, height};
    if (SDL_RenderFillRect(renderer, &area) == 0) return 0;
    layer_error = SDL_GetError();
    return 1;
}

void proteus_raylib_sdl2_present(ProteusRaylibSdl2 *platform) {
    if (platform && platform->renderer) SDL_RenderPresent(static_cast<SDL_Renderer *>(platform->renderer));
}
void proteus_raylib_sdl2_close(ProteusRaylibSdl2 *platform) {
    if (!platform) return;
    if (platform->renderer) SDL_DestroyRenderer(static_cast<SDL_Renderer *>(platform->renderer));
    if (platform->window) SDL_DestroyWindow(static_cast<SDL_Window *>(platform->window));
    platform->renderer = nullptr;
    platform->window = nullptr;
}
