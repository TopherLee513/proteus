#include <proteus/gfx_clear.h>
#ifdef TEST_RAYLIB_NATIVE
#include <proteus/raylib_native.h>
#endif

/* Keep the backend's driver calls in the linked ELF without fabricating a target. */
static ProteusGfxClearResult (*volatile clear_target)(ProteusGfxClear *, uint32_t) = proteus_gfx_clear;

int main(void) {
    ProteusGfxClear state = {0};
#ifdef TEST_RAYLIB_NATIVE
    const Color color = {32, 64, 96, 255};
    if (proteus_raylib_native_clear(0, color) != PROTEUS_GFX_CLEAR_INVALID_ARGUMENT) return 1;
#endif
    return clear_target(&state, PROTEUS_GFX_CLEAR_COLOR_BIT) != PROTEUS_GFX_CLEAR_INVALID_ARGUMENT;
}
