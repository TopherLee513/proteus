#pragma once
#include <proteus/input.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Call on the application main thread. Returns 0 on success. */
int proteus_sdl2_init(void);
void proteus_sdl2_shutdown(void);
/* Returns 1 if quit requested, 0 otherwise. */
int proteus_sdl2_poll_quit(void);
/** Poll one translated input event. Returns 1 for an event, 0 when empty, -1 for invalid output. */
int proteus_sdl2_poll_event(ProteusInputEvent* event);
/** Poll one event with the version 2 payload, including sensor timestamps. */
int proteus_sdl2_poll_event_v2(ProteusInputEventV2* event);
/** Map SDL scancode values to portable navigation/accept/cancel actions. */
uint32_t proteus_sdl2_map_key_action(int32_t scancode);
/** Map SDL GameController button values to portable actions. */
uint32_t proteus_sdl2_map_controller_button_action(int32_t button);
/** Map a vertical SDL GameController axis value to up/down using a dead-zone threshold. */
uint32_t proteus_sdl2_map_controller_axis_action(int32_t axis, int16_t value);
/** Add an SDL GameController mapping string. Returns SDL's mapping result or -1 on error. */
int proteus_sdl2_add_controller_mapping(const char* mapping);
/** Load SDL-compatible mapping database lines from a file; returns mappings added or -1 on error. */
int proteus_sdl2_load_controller_mappings(const char* path);
const char* proteus_sdl2_error(void);
/** Create an accelerated SDL_Renderer for a borrowed SDL_Window, with software fallback.
 * The caller owns the returned renderer and destroys it before the window.
 */
void *proteus_sdl2_create_renderer(void *window);
#ifdef __cplusplus
}
#endif
