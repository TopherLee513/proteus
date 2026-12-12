#include <proteus/sdl2.h>
#include <proteus/sdl2_compat.h>
int proteus_sdl2_init(void) { return SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER); }
void proteus_sdl2_shutdown(void) { SDL_Quit(); }
int proteus_sdl2_poll_quit(void) { SDL_Event event; int quit=0; while(SDL_PollEvent(&event)) if(event.type==SDL_QUIT) quit=1; return quit; }
const char* proteus_sdl2_error(void) { return SDL_GetError(); }
