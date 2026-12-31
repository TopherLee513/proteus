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
/** Translate a borrowed SDL_Event into the stable v1 input ABI. Returns 1 when
 * recognized, 0 when unsupported, or -1 for null arguments. The SDL event
 * type remains opaque in this header so C consumers need not include SDL.h.
 */
int proteus_sdl2_translate_event(const void* sdl_event, ProteusInputEvent* event);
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
/**
 * Apply one SDL joystick/controller hot-plug event to a portable registry.
 * Device-added events open/query the SDL joystick and register its session ID,
 * type, and queryable capabilities. Removed events delete the session ID.
 * Other events are ignored and return PROTEUS_INPUT_DEVICE_OK. Repeated add
 * notifications are idempotent. Returns PROTEUS_INPUT_DEVICE_ERROR for invalid
 * arguments or an SDL open/query failure.
 */
ProteusInputDeviceResult proteus_sdl2_update_device_registry(
    ProteusInputDeviceRegistry* registry, const void* sdl_event);
/**
 * Poll and translate one event while applying joystick/controller hot-plug
 * changes to `registry`. Returns 1 for a translated event, 0 when the queue is
 * empty, or -1 for invalid arguments. `registry_result` receives the first
 * registry update error observed while draining skipped SDL events; event
 * delivery is preserved when a registry update fails.
 */
int proteus_sdl2_poll_event_with_registry(
    ProteusInputDeviceRegistry* registry, ProteusInputEvent* event,
    ProteusInputDeviceResult* registry_result);
/** Open a mapped SDL GameController by the session-local ID in a CONTROLLER_ADDED event. */
void* proteus_sdl2_controller_open(int64_t device_id);
/** Close a handle returned by proteus_sdl2_controller_open. */
void proteus_sdl2_controller_close(void* controller);
/** Return the session-local instance ID, or -1 for an invalid handle. */
int32_t proteus_sdl2_controller_instance_id(void* controller);
/** Return 1 when the controller has this sensor, 0 when absent, or -1 for invalid input. */
int proteus_sdl2_controller_has_sensor(void* controller, uint32_t sensor);
/** Enable/disable a present sensor: 0 success, 1 unsupported, -1 invalid/error. */
int proteus_sdl2_controller_set_sensor_enabled(void* controller, uint32_t sensor, int enabled);
/** Return 1 when basic rumble is available, 0 when absent, or -1 for an invalid handle. */
int proteus_sdl2_controller_has_rumble(void* controller);
/** Send low/high frequency rumble for duration_ms: 0 success, 1 unsupported, -1 error. */
int proteus_sdl2_controller_rumble(void* controller, uint16_t low_frequency,
    uint16_t high_frequency, uint32_t duration_ms);
const char* proteus_sdl2_error(void);
/** Create an accelerated SDL_Renderer for a borrowed SDL_Window, with software fallback.
 * The caller owns the returned renderer and destroys it before the window.
 */
void *proteus_sdl2_create_renderer(void *window);
#ifdef __cplusplus
}
#endif
