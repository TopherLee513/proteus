#pragma once

#include <SDL.h>

/* Compact, embedded pixel mark so the Workbench has an icon without loading
   external assets or adding a runtime image dependency. */
inline void proteus_set_window_icon(SDL_Window *window) {
    static const char *pixels[16] = {
        "000000NNNN000000", "0000NNRRRRNN0000", "000NRRRRRRRRN000", "00NRRRRNNRRRRN00",
        "00NRRCCNNCCRRN00", "00NRRCCNNCCRRN00", "000NRRNNNNRRN000", "0000NRRCCRRN0000",
        "000NRRCCCCRRN000", "00NRRCCCCCCRRN00", "00NRRNNCCNNRRN00", "00NRRN0CC0NRRN00",
        "000NRN0CC0NRN000", "0000NRRCCRRN0000", "0000NNRRRRNN0000", "00000NNNNN000000"
    };
    if (!window) return;
    SDL_Surface *icon = SDL_CreateRGBSurfaceWithFormat(0, 16, 16, 32, SDL_PIXELFORMAT_RGBA32);
    if (!icon) return;
    const Uint32 transparent = SDL_MapRGBA(icon->format, 0, 0, 0, 0);
    const Uint32 charcoal = SDL_MapRGBA(icon->format, 20, 22, 27, 255);
    const Uint32 red = SDL_MapRGBA(icon->format, 226, 29, 53, 255);
    const Uint32 ivory = SDL_MapRGBA(icon->format, 233, 229, 221, 255);
    for (int y = 0; y < 16; ++y) {
        auto *row = static_cast<Uint32 *>(static_cast<void *>(
            static_cast<Uint8 *>(icon->pixels) + y * icon->pitch));
        for (int x = 0; x < 16; ++x) {
            switch (pixels[y][x]) {
            case 'N': row[x] = charcoal; break;
            case 'R': row[x] = red; break;
            case 'C': row[x] = ivory; break;
            default: row[x] = transparent; break;
            }
        }
    }
    SDL_SetWindowIcon(window, icon);
    SDL_FreeSurface(icon);
}
