#include <proteus/sdl2_compat.h>

SDL_Surface *proteus_sdl_convert_rgba(SDL_Surface *source) {
    if (!source) return NULL;
#if SDL_VERSION_ATLEAST(2, 0, 9) && !defined(PROTEUS_SDL_FORCE_COMPAT)
    return SDL_ConvertSurfaceFormat(source, SDL_PIXELFORMAT_RGBA32, 0);
#else
    Uint32 rmask, gmask, bmask, amask;
    SDL_Surface *converted;
#if SDL_BYTEORDER == SDL_BIG_ENDIAN
    rmask = 0xff000000u; gmask = 0x00ff0000u; bmask = 0x0000ff00u; amask = 0x000000ffu;
#else
    rmask = 0x000000ffu; gmask = 0x0000ff00u; bmask = 0x00ff0000u; amask = 0xff000000u;
#endif
    converted = SDL_CreateRGBSurface(0, source->w, source->h, 32, rmask, gmask, bmask, amask);
    if (!converted) return NULL;
    if (SDL_BlitSurface(source, NULL, converted, NULL) != 0) {
        SDL_FreeSurface(converted);
        return NULL;
    }
    return converted;
#endif
}
