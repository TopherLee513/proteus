#pragma once
#ifdef __cplusplus
extern "C" {
#endif
/* Call on the application main thread. Returns 0 on success. */
int proteus_sdl2_init(void);
void proteus_sdl2_shutdown(void);
/* Returns 1 if quit requested, 0 otherwise. */
int proteus_sdl2_poll_quit(void);
const char* proteus_sdl2_error(void);
/** Create an accelerated SDL_Renderer for a borrowed SDL_Window, with software fallback.
 * The caller owns the returned renderer and destroys it before the window.
 */
void *proteus_sdl2_create_renderer(void *window);
#ifdef __cplusplus
}
#endif
