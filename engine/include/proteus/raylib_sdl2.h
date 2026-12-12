#ifndef PROTEUS_RAYLIB_SDL2_H
#define PROTEUS_RAYLIB_SDL2_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* SDL2 platform layer for console raylib ports.
   Desktop raylib builds that use GLFW are a separate package and are not linked here. */
typedef struct ProteusRaylibSdl2 {
    int width;
    int height;
    int should_close;
    void *window;
    void *renderer;
} ProteusRaylibSdl2;
int proteus_raylib_sdl2_open(ProteusRaylibSdl2 *platform, int width, int height, const char *title);
void proteus_raylib_sdl2_poll(ProteusRaylibSdl2 *platform);
/** Show the window owned by an open platform. Returns 0 on success. */
int proteus_raylib_sdl2_show(ProteusRaylibSdl2 *platform);
/** Clear the SDL renderer to an RGBA color. Returns 0 on success. */
int proteus_raylib_sdl2_clear(ProteusRaylibSdl2 *platform, uint8_t r, uint8_t g, uint8_t b, uint8_t a);
/** Draw a solid rectangle in renderer coordinates. Returns 0 on success. */
int proteus_raylib_sdl2_fill_rect(ProteusRaylibSdl2 *platform, int x, int y, int width, int height,
                                uint8_t r, uint8_t g, uint8_t b, uint8_t a);
void proteus_raylib_sdl2_present(ProteusRaylibSdl2 *platform);
void proteus_raylib_sdl2_close(ProteusRaylibSdl2 *platform);
const char *proteus_raylib_sdl2_error(void);
#ifdef __cplusplus
}
#endif
#endif
