#ifndef PROTEUS_GFX_SDL2_H
#define PROTEUS_GFX_SDL2_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Return values for SDL2 geometry submission. */
typedef enum ProteusGfxSdl2Result {
    PROTEUS_GFX_SDL2_OK = 0,
    PROTEUS_GFX_SDL2_INVALID_ARGUMENT = 1,
    PROTEUS_GFX_SDL2_UNSUPPORTED = 2,
    PROTEUS_GFX_SDL2_RENDER_ERROR = 3
} ProteusGfxSdl2Result;

/** 2D vertex. UV coordinates are normalized to [0, 1] over the texture. */
typedef struct ProteusGfxVertex2D {
    float x, y;
    float u, v;
    uint8_t rgba[4];
} ProteusGfxVertex2D;

/** 3D vertex in right-handed coordinates with OpenGL clip-space conventions. */
typedef struct ProteusGfxVertex3D {
    float x, y, z;
    float u, v;
    uint8_t rgba[4];
} ProteusGfxVertex3D;

/** Create an RGBA8 texture owned by the caller. pitch_bytes must be at least
 * width * 4. Release it with proteus_gfx_sdl2_destroy_texture.
 */
ProteusGfxSdl2Result proteus_gfx_sdl2_create_texture_rgba8(
    void *renderer, const uint8_t *pixels, uint32_t width, uint32_t height,
    uint32_t pitch_bytes, void **texture_out);
/** Replace all pixels in a caller-owned RGBA8 texture. */
ProteusGfxSdl2Result proteus_gfx_sdl2_update_texture_rgba8(
    void *texture, const uint8_t *pixels, uint32_t width, uint32_t height,
    uint32_t pitch_bytes);
/** Destroy a texture created by this bridge. */
void proteus_gfx_sdl2_destroy_texture(void *texture);

/** Submit indexed 2D triangles through a borrowed SDL_Renderer and SDL_Texture.
 * Pass null for texture to use vertex colors only. The renderer and texture
 * remain owned by the caller. SDL_RenderGeometry requires SDL 2.0.18 or newer.
 */
ProteusGfxSdl2Result proteus_gfx_sdl2_draw_triangles_2d(
    void *renderer, void *texture, const ProteusGfxVertex2D *vertices,
    uint32_t vertex_count, const uint32_t *indices, uint32_t index_count);

/** Transform and submit indexed 3D triangles using a column-major 4x4 MVP.
 * Uses an SDL2 painter-order fallback: triangles are sorted back-to-front.
 * This supports simple non-intersecting opaque meshes, not depth-buffered
 * rendering. Triangles crossing the camera plane or near/far planes are
 * discarded rather than clipped. Renderer, texture, and input arrays are
 * borrowed. SDL_RenderGeometry requires SDL 2.0.18 or newer.
 */
ProteusGfxSdl2Result proteus_gfx_sdl2_draw_triangles_3d(
    void *renderer, void *texture, const ProteusGfxVertex3D *vertices,
    uint32_t vertex_count, const uint32_t *indices, uint32_t index_count,
    const float mvp_column_major[16]);

#ifdef __cplusplus
}
#endif
#endif
