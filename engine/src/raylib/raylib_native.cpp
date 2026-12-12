#include <proteus/raylib_native.h>

ProteusGfxClearResult proteus_raylib_native_clear(void *native_target, Color color) {
    ProteusGfxClear state;
    ProteusGfxClearResult result = proteus_gfx_clear_init(&state, native_target);
    if (result != PROTEUS_GFX_CLEAR_OK) return result;
    result = proteus_gfx_clear_color(&state, color.r / 255.0f, color.g / 255.0f,
                                    color.b / 255.0f, color.a / 255.0f);
    if (result != PROTEUS_GFX_CLEAR_OK) return result;
    return proteus_gfx_clear(&state, PROTEUS_GFX_CLEAR_COLOR_BIT);
}
