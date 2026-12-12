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
#ifdef __cplusplus
}
#endif
