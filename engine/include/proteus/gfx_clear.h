#ifndef PROTEUS_GFX_CLEAR_H
#define PROTEUS_GFX_CLEAR_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Color is the only clear attachment in this API. */
#define PROTEUS_GFX_CLEAR_COLOR_BIT UINT32_C(1)

/** Status returned by the native clear adapter. */
typedef enum ProteusGfxClearResult {
    PROTEUS_GFX_CLEAR_OK = 0,
    PROTEUS_GFX_CLEAR_INVALID_ARGUMENT = 1,
    PROTEUS_GFX_CLEAR_UNSUPPORTED_MASK = 2
} ProteusGfxClearResult;

/** Native backend compiled into this Engine package. */
typedef uint32_t ProteusGfxBackend;
#define PROTEUS_GFX_BACKEND_GX UINT32_C(1)
#define PROTEUS_GFX_BACKEND_GX2 UINT32_C(2)
#define PROTEUS_GFX_BACKEND_RSX UINT32_C(3)

/** Features reported by the current native adapter. */
#define PROTEUS_GFX_FEATURE_COLOR_CLEAR UINT32_C(1)
#define PROTEUS_GFX_FEATURE_COLORED_2D_TRIANGLES UINT32_C(2)

/** Capabilities reported by the selected native clear adapter. */
typedef struct ProteusGfxCapabilities {
    ProteusGfxBackend backend;
    uint32_t features;
} ProteusGfxCapabilities;

/** Write the backend and implemented features of this Engine package.
 * All native adapters report color clear. GX also reports colored 2D
 * triangles when the optional GX renderer is compiled into the package.
 */
ProteusGfxClearResult proteus_gfx_get_capabilities(ProteusGfxCapabilities *capabilities);

/** Clear commands use the caller's already initialized native target.
 * GX accepts an initialized XFB as native_target and copies the EFB to it,
 * applying the requested clear color. GX2 accepts a GX2ColorBuffer*. RSX
 * accepts a gcmContextData* with an A8R8G8B8 surface bound by the caller.
 */
typedef struct ProteusGfxClear {
    /** Borrowed platform target: GX XFB, GX2ColorBuffer*, or RSX context. */
    void *native_target;
    /** Clear color in normalized RGBA order. Use proteus_gfx_clear_color to set it. */
    float rgba[4];
} ProteusGfxClear;

/** Initialize clear state with transparent black and a borrowed target. */
ProteusGfxClearResult proteus_gfx_clear_init(ProteusGfxClear *state, void *native_target);
/** Set the clear color. Finite values are clamped to [0, 1]. */
ProteusGfxClearResult proteus_gfx_clear_color(ProteusGfxClear *state, float r, float g, float b, float a);
/** Record a clear on the graphics thread. A zero mask is a no-op.
 * The caller owns GX/GX2/RSX initialization, target setup, synchronization,
 * and presentation. GX copies the current EFB to the supplied XFB while
 * applying the clear color and resetting EFB depth to GX_MAX_Z24; the GX path
 * leaves depth writes enabled afterward so the next 3D pass starts with a
 * clean depth buffer. On RSX bind an A8R8G8B8 surface first.
 */
ProteusGfxClearResult proteus_gfx_clear(ProteusGfxClear *state, uint32_t mask);

#ifdef __cplusplus
}
#endif
#endif
