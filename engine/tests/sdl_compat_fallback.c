#include <proteus/sdl2_compat.h>
#include <stdio.h>

int main(void) {
    SDL_Surface *source;
    SDL_Surface *rgba;
    if (SDL_Init(0) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    source = SDL_CreateRGBSurface(0, 2, 2, 32, 0x000000ffu, 0x0000ff00u, 0x00ff0000u, 0xff000000u);
    if (!source) {
        fprintf(stderr, "surface: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    rgba = proteus_sdl_convert_rgba(source);
    SDL_FreeSurface(source);
    if (!rgba || rgba->w != 2 || rgba->h != 2) {
        fprintf(stderr, "compat convert failed\n");
        SDL_Quit();
        return 1;
    }
    SDL_FreeSurface(rgba);
    SDL_Quit();
    printf("sdl compat fallback ok\n");
    return 0;
}
