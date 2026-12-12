#include <proteus/ttf.h>
#include <proteus/sdl2_compat.h>
#include <SDL_ttf.h>
#include <stdlib.h>
#include <string.h>
static TTF_Font *font;
static const char *ttf_error;
const char *proteus_ttf_error(void) { return ttf_error ? ttf_error : ""; }
int proteus_ttf_open(const char *path, int point_size) {
    ttf_error = NULL;
    if (!TTF_WasInit() && TTF_Init() != 0) { ttf_error = TTF_GetError(); return 1; }
    if (font) TTF_CloseFont(font);
    font = TTF_OpenFont(path, point_size);
    if (!font) { ttf_error = TTF_GetError(); return 1; }
    return 0;
}
int proteus_ttf_render(const char *text, ProteusImage *out) {
    SDL_Surface *drawn, *rgba;
    SDL_Color white = {255, 255, 255, 255};
    int y;
    ttf_error = NULL;
    if (!out || !text || !font) { ttf_error = "font is not open"; return 1; }
    out->width = 0; out->height = 0; out->rgba = NULL;
    drawn = TTF_RenderUTF8_Blended(font, text, white);
    if (!drawn) { ttf_error = TTF_GetError(); return 1; }
    rgba = proteus_sdl_convert_rgba(drawn);
    SDL_FreeSurface(drawn);
    if (!rgba) { ttf_error = SDL_GetError(); return 1; }
    out->rgba = (unsigned char *)malloc((size_t)rgba->w * (size_t)rgba->h * 4u);
    if (!out->rgba) { SDL_FreeSurface(rgba); ttf_error = "out of memory"; return 1; }
    if (SDL_MUSTLOCK(rgba)) SDL_LockSurface(rgba);
    for (y = 0; y < rgba->h; ++y)
        memcpy(out->rgba + (size_t)y * (size_t)rgba->w * 4u, (unsigned char *)rgba->pixels + (size_t)y * (size_t)rgba->pitch, (size_t)rgba->w * 4u);
    if (SDL_MUSTLOCK(rgba)) SDL_UnlockSurface(rgba);
    out->width = rgba->w;
    out->height = rgba->h;
    SDL_FreeSurface(rgba);
    return 0;
}
void proteus_ttf_close(void) {
    if (font) TTF_CloseFont(font);
    font = NULL;
    if (TTF_WasInit()) TTF_Quit();
}
