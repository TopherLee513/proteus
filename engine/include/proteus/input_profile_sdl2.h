#ifndef PROTEUS_INPUT_PROFILE_SDL2_H
#define PROTEUS_INPUT_PROFILE_SDL2_H

#include <proteus/input.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Load a bounded profile file through the SDL2 filesystem service. On a small
 * destination buffer, `binding_count_out` receives the required number and
 * the destination is left untouched. Files larger than 1 MiB are rejected.
 */
ProteusInputProfileResult proteus_sdl2_input_profile_load_file(
    const char* path, ProteusInputBinding* bindings, size_t binding_capacity,
    size_t* binding_count_out);

/** Save the canonical profile text to a caller-selected writable path. */
ProteusInputProfileResult proteus_sdl2_input_profile_save_file(
    const char* path, const ProteusInputBinding* bindings, size_t binding_count);

#ifdef __cplusplus
}
#endif

#endif
