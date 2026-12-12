#include <SDL.h>
#include <stdio.h>

int main(void) {
    SDL_version compiled;
    SDL_version linked;
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_VERSION(&compiled);
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GetVersion(&linked);
    printf("SDL compiled %u.%u.%u linked %u.%u.%u\n",
        compiled.major, compiled.minor, compiled.patch,
        linked.major, linked.minor, linked.patch);
    if (linked.major != 2 || linked.minor != 32 || linked.patch != 0) {
        fprintf(stderr, "native tests must link fetched SDL 2.32.0\n");
        SDL_Quit();
        return 1;
    }
    window = SDL_CreateWindow("proteus-sdl2-probe",
        SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 32, 32, SDL_WINDOW_HIDDEN);
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    if (!renderer) {
        fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_SetRenderDrawColor(renderer, 16, 32, 64, 255);
    SDL_RenderClear(renderer);
    SDL_RenderPresent(renderer);
    printf("SDL2 probe ok video=%s audio=%s\n",
        SDL_GetCurrentVideoDriver() ? SDL_GetCurrentVideoDriver() : "none",
        SDL_GetCurrentAudioDriver() ? SDL_GetCurrentAudioDriver() : "none");
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
