#include <proteus/image.h>
#include <proteus/sdl2_compat.h>
#include <SDL_image.h>
#include <stdlib.h>
#include <string.h>
static const char *image_error;
const char *proteus_image_error(void) { return image_error ? image_error : ""; }
int proteus_image_load(const char *path, ProteusImage *out) {
    SDL_Surface *loaded, *rgba;
    int y;
    image_error = NULL;
    if (!out || !path) { image_error = "missing image argument"; return 1; }
    out->width = 0; out->height = 0; out->rgba = NULL;
    loaded = IMG_Load(path);
    if (!loaded) { image_error = IMG_GetError(); return 1; }
    rgba = proteus_sdl_convert_rgba(loaded);
    SDL_FreeSurface(loaded);
    if (!rgba) { image_error = SDL_GetError(); return 1; }
    out->rgba = (unsigned char *)malloc((size_t)rgba->w * (size_t)rgba->h * 4u);
    if (!out->rgba) { SDL_FreeSurface(rgba); image_error = "out of memory"; return 1; }
    if (SDL_MUSTLOCK(rgba)) SDL_LockSurface(rgba);
    for (y = 0; y < rgba->h; ++y)
        memcpy(out->rgba + (size_t)y * (size_t)rgba->w * 4u, (unsigned char *)rgba->pixels + (size_t)y * (size_t)rgba->pitch, (size_t)rgba->w * 4u);
    if (SDL_MUSTLOCK(rgba)) SDL_UnlockSurface(rgba);
    out->width = rgba->w;
    out->height = rgba->h;
    SDL_FreeSurface(rgba);
    return 0;
}
void proteus_image_free(ProteusImage *image) {
    if (!image) return;
    free(image->rgba);
    image->rgba = NULL;
    image->width = image->height = 0;
}
