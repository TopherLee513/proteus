#include <proteus/image.h>
#include <proteus/sdl2_compat.h>
#include <SDL_image.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
static const char *image_error;
const char *proteus_image_error(void) { return image_error ? image_error : ""; }
static int copy_loaded(SDL_Surface *loaded, ProteusImage *out) {
    SDL_Surface *rgba;
    int y;
    if (!loaded) { image_error = IMG_GetError(); return 1; }
    rgba = proteus_sdl_convert_rgba(loaded);
    SDL_FreeSurface(loaded);
    if (!rgba) { image_error = SDL_GetError(); return 1; }
    if (rgba->w <= 0 || rgba->h <= 0 ||
        (size_t)rgba->w > (SIZE_MAX / 4u) / (size_t)rgba->h) {
        SDL_FreeSurface(rgba);
        image_error = "decoded image dimensions are invalid";
        return 1;
    }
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
int proteus_image_load(const char *path, ProteusImage *out) {
    SDL_Surface *loaded;
    image_error = NULL;
    if (!out || !path) { image_error = "missing image argument"; return 1; }
    out->width = 0; out->height = 0; out->rgba = NULL;
    loaded = IMG_Load(path);
    return copy_loaded(loaded, out);
}
int proteus_image_load_memory(const void *bytes, size_t size, ProteusImage *out) {
    SDL_RWops *stream;
    SDL_Surface *loaded;
    image_error = NULL;
    if (!out || !bytes || !size || size > INT_MAX) {
        image_error = "in-memory image requires bytes and a size no greater than INT_MAX";
        return 1;
    }
    out->width = 0; out->height = 0; out->rgba = NULL;
    stream = SDL_RWFromConstMem(bytes, (int)size);
    if (!stream) { image_error = SDL_GetError(); return 1; }
    loaded = IMG_Load_RW(stream, 1);
    return copy_loaded(loaded, out);
}
void proteus_image_free(ProteusImage *image) {
    if (!image) return;
    free(image->rgba);
    image->rgba = NULL;
    image->width = image->height = 0;
}
