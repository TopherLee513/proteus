#ifndef PROTEUS_GFX_GX2_H
#define PROTEUS_GFX_GX2_H

#include <proteus/gfx_geometry.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ProteusGfxGx2Result {
    PROTEUS_GFX_GX2_OK = 0,
    PROTEUS_GFX_GX2_INVALID_ARGUMENT = 1,
    PROTEUS_GFX_GX2_INVALID_SHADER_GROUP = 2
} ProteusGfxGx2Result;

/** Configure a zero-initialized, caller-loaded WHBGfxShaderGroup for the
 * Proteus GX2 color shader pair. Call once per group. It must contain
 * attributes named `aPosition` (vec3) and `aColor` (vec4), and must remain
 * alive until the caller finishes using it. This function initializes the
 * group's fetch shader; release the group with WHBGfxFreeShaderGroup when done.
 *
 * The matching reference shaders are built by the optional
 * `proteus-gx2-shader-assets` CMake target. The caller loads its generated
 * GFD file through `WHBGfxLoadGFDShaderGroup`.
 */
ProteusGfxGx2Result proteus_gfx_gx2_prepare_color_shader(void *whb_shader_group);

/** Draw indexed triangles whose positions are already in GX2 clip space and
 * whose colors are RGBA8. This call binds the group's shaders/fetch shader
 * and vertex buffer, and leaves GX2 state changed. The caller owns viewport,
 * render target, depth/blend state, synchronization, presentation, and the
 * shader group lifetime. Vertex and index memory must be GPU-addressable;
 * this function invalidates the CPU-written attribute range before drawing.
 */
ProteusGfxGx2Result proteus_gfx_gx2_draw_triangles_clip(
    void *whb_shader_group, const ProteusGfxVertex3D *vertices,
    uint32_t vertex_count, const uint32_t *indices, uint32_t index_count);

#ifdef __cplusplus
}
#endif

#endif
