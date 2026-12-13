#pragma once

#include <SDL.h>

/* Compact, embedded pixel mark so the Workbench has an icon without loading
   external assets or adding a runtime image dependency. */
inline void proteus_set_window_icon(SDL_Window *window) {
    static const char *pixels[16] = {
        "000000NNNN000000", "0000NNTTTTNN0000", "000NTTTTTTTTN000", "00NTTTWWTTTTTN00",
        "00NTTWWTTTTTTN00", "00NTTTTTTTTTTN00", "000NTTTNNNTNN000", "0000NTTTTTN00000",
        "000NTTTTTTTTN000", "00NTTTNNNTTTTN00", "00NTTN00NTTTTN00", "00NTTN00NTTTTN00",
        "000NTNN00NTTTN00", "0000NTNNNTTN0000", "0000NNCCNNNN0000", "00000NCCCN000000"
    };
    if (!window) return;
    SDL_Surface *icon = SDL_CreateRGBSurfaceWithFormat(0, 16, 16, 32, SDL_PIXELFORMAT_RGBA32);
    if (!icon) return;
    const Uint32 transparent = SDL_MapRGBA(icon->format, 0, 0, 0, 0);
    const Uint32 navy = SDL_MapRGBA(icon->format, 12, 27, 55, 255);
    const Uint32 teal = SDL_MapRGBA(icon->format, 13, 190, 164, 255);
    const Uint32 cream = SDL_MapRGBA(icon->format, 255, 242, 205, 255);
    const Uint32 coral = SDL_MapRGBA(icon->format, 255, 91, 73, 255);
    for (int y = 0; y < 16; ++y) {
        auto *row = static_cast<Uint32 *>(static_cast<void *>(
            static_cast<Uint8 *>(icon->pixels) + y * icon->pitch));
        for (int x = 0; x < 16; ++x) {
            switch (pixels[y][x]) {
            case 'N': row[x] = navy; break;
            case 'T': row[x] = teal; break;
            case 'W': row[x] = cream; break;
            case 'C': row[x] = coral; break;
            default: row[x] = transparent; break;
            }
        }
    }
    SDL_SetWindowIcon(window, icon);
    SDL_FreeSurface(icon);
}
