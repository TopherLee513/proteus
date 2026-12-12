#ifndef PROTEUS_SDL2_COMPAT_H
#define PROTEUS_SDL2_COMPAT_H
/* Compile-time bridge across SDL2 2.0.x and the pinned host SDL 2.32.
   Console ports link their own older fork. This header is the only SDL entry
   the engine support libraries use for behavior that changed between releases. */
#include <SDL.h>

#ifndef SDL_VERSION_ATLEAST
#define SDL_VERSION_ATLEAST(x, y, z) 0
#endif

#ifndef SDL_PIXELFORMAT_RGBA32
#if SDL_BYTEORDER == SDL_BIG_ENDIAN
#define SDL_PIXELFORMAT_RGBA32 SDL_PIXELFORMAT_RGBA8888
#else
#define SDL_PIXELFORMAT_RGBA32 SDL_PIXELFORMAT_ABGR8888
#endif
#endif

#ifndef SDL_WINDOW_HIDDEN
#define SDL_WINDOW_HIDDEN 0x00000008u
#endif

#ifdef __cplusplus
extern "C" {
#endif
/* New surface in RGBA32. Caller frees it. Falls back when SDL_ConvertSurfaceFormat is absent. */
SDL_Surface *proteus_sdl_convert_rgba(SDL_Surface *source);
#ifdef __cplusplus
}
#endif
#endif
