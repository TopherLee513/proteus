#include <proteus/gfx_clear.h>
#include <cmath>
#include <cstdint>
#if defined(PROTEUS_GFX_RSX)
#include "rsx_color.hpp"
#endif

#if defined(PROTEUS_GFX_GX)
#include <ogc/gx.h>
#elif defined(PROTEUS_GFX_GX2)
#include <gx2/clear.h>
#elif defined(PROTEUS_GFX_RSX)
#include <rsx/rsx.h>
#else
#error Native graphics backend is required
#endif

ProteusGfxClearResult proteus_gfx_get_capabilities(ProteusGfxCapabilities *capabilities) {
    if (!capabilities) return PROTEUS_GFX_CLEAR_INVALID_ARGUMENT;
#if defined(PROTEUS_GFX_GX)
    uint32_t features = PROTEUS_GFX_FEATURE_COLOR_CLEAR;
#if defined(PROTEUS_GFX_GX_2D)
    features |= PROTEUS_GFX_FEATURE_COLORED_2D_TRIANGLES;
#endif
    *capabilities = {PROTEUS_GFX_BACKEND_GX, features};
#elif defined(PROTEUS_GFX_GX2)
    *capabilities = {PROTEUS_GFX_BACKEND_GX2, PROTEUS_GFX_FEATURE_COLOR_CLEAR};
#else
    *capabilities = {PROTEUS_GFX_BACKEND_RSX, PROTEUS_GFX_FEATURE_COLOR_CLEAR};
#endif
    return PROTEUS_GFX_CLEAR_OK;
}

ProteusGfxClearResult proteus_gfx_clear_init(ProteusGfxClear *state, void *native_target) {
    if (!state || !native_target) return PROTEUS_GFX_CLEAR_INVALID_ARGUMENT;
    *state = ProteusGfxClear{native_target, {0.0f, 0.0f, 0.0f, 0.0f}};
    return PROTEUS_GFX_CLEAR_OK;
}

static float clamp_color(float channel) {
    if (channel < 0.0f) return 0.0f;
    if (channel > 1.0f) return 1.0f;
    return channel;
}

ProteusGfxClearResult proteus_gfx_clear_color(ProteusGfxClear *state, float r, float g, float b, float a) {
    if (!state || !state->native_target || !std::isfinite(r) || !std::isfinite(g) || !std::isfinite(b) || !std::isfinite(a))
        return PROTEUS_GFX_CLEAR_INVALID_ARGUMENT;
    state->rgba[0] = clamp_color(r);
    state->rgba[1] = clamp_color(g);
    state->rgba[2] = clamp_color(b);
    state->rgba[3] = clamp_color(a);
    return PROTEUS_GFX_CLEAR_OK;
}

#if defined(PROTEUS_GFX_GX)
static uint32_t color_byte(float channel) {
    return (uint32_t)(clamp_color(channel) * 255.0f + 0.5f);
}
#endif

ProteusGfxClearResult proteus_gfx_clear(ProteusGfxClear *state, uint32_t mask) {
    if (!state || !state->native_target) return PROTEUS_GFX_CLEAR_INVALID_ARGUMENT;
    if (mask & ~PROTEUS_GFX_CLEAR_COLOR_BIT) return PROTEUS_GFX_CLEAR_UNSUPPORTED_MASK;
    if (!mask) return PROTEUS_GFX_CLEAR_OK;
    const float *rgba = state->rgba;
    if (!std::isfinite(rgba[0]) || !std::isfinite(rgba[1]) || !std::isfinite(rgba[2]) || !std::isfinite(rgba[3]))
        return PROTEUS_GFX_CLEAR_INVALID_ARGUMENT;
#if defined(PROTEUS_GFX_GX)
    const GXColor color = {static_cast<u8>(color_byte(rgba[0])), static_cast<u8>(color_byte(rgba[1])),
                           static_cast<u8>(color_byte(rgba[2])), static_cast<u8>(color_byte(rgba[3]))};
    // GX_CopyDisp clears the EFB Z buffer only while Z writes are enabled.
    // Reset it on every frame clear so a preceding 2D draw cannot leave stale
    // depth values for the next 3D frame.
    GX_SetZMode(GX_TRUE, GX_ALWAYS, GX_TRUE);
    GX_SetColorUpdate(GX_TRUE);
    GX_SetAlphaUpdate(GX_TRUE);
    GX_SetCopyClear(color, GX_MAX_Z24);
    GX_CopyDisp(state->native_target, GX_TRUE);
#elif defined(PROTEUS_GFX_GX2)
    GX2ClearColor(static_cast<GX2ColorBuffer *>(state->native_target), clamp_color(rgba[0]), clamp_color(rgba[1]),
                  clamp_color(rgba[2]), clamp_color(rgba[3]));
#elif defined(PROTEUS_GFX_RSX)
    const uint32_t argb = proteus::gfx::rsx::pack_argb(rgba[0], rgba[1], rgba[2], rgba[3]);
    rsxSetClearColor(static_cast<gcmContextData *>(state->native_target), argb);
    rsxClearSurface(static_cast<gcmContextData *>(state->native_target), GCM_CLEAR_R | GCM_CLEAR_G | GCM_CLEAR_B | GCM_CLEAR_A);
#endif
    return PROTEUS_GFX_CLEAR_OK;
}
