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
    PROTEUS_GFX_GX2_INVALID_SHADER_GROUP = 2,
    PROTEUS_GFX_GX2_OUT_OF_MEMORY = 3,
    PROTEUS_GFX_GX2_RESOURCE_ERROR = 4
} ProteusGfxGx2Result;

typedef struct ProteusGfxGx2Mesh ProteusGfxGx2Mesh;
typedef struct ProteusGfxGx2Texture ProteusGfxGx2Texture;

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

/** Configure a zero-initialized WUT shader group for the textured shader pair
 * at GFD index 1. It requires `aPosition` (vec3), `aColor` (vec4), `aUv`
 * (vec2), and a pixel sampler named `uTexture`.
 */
ProteusGfxGx2Result proteus_gfx_gx2_prepare_textured_shader(void *whb_shader_group);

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

/** Allocate a GX2R-managed indexed color mesh and copy the supplied CPU data
 * into GPU-readable vertex/index buffers. `aPosition` consumes x/y/z and
 * `aColor` consumes rgba; u/v are retained in the shared vertex layout but
 * unused by this shader. Destroy the returned handle with
 * proteus_gfx_gx2_mesh_destroy.
 */
ProteusGfxGx2Result proteus_gfx_gx2_mesh_create(
    const ProteusGfxVertex3D *vertices, uint32_t vertex_count,
    const uint32_t *indices, uint32_t index_count,
    ProteusGfxGx2Mesh **mesh_out);

/** Release GX2R allocations owned by a mesh. Safe to call with NULL; destroy
 * meshes before shutting down the caller-owned GX2 allocator/runtime.
 */
void proteus_gfx_gx2_mesh_destroy(ProteusGfxGx2Mesh *mesh);

/** Return the total GX2R allocation size for vertex and index storage. */
ProteusGfxGx2Result proteus_gfx_gx2_mesh_memory_bytes(
    const ProteusGfxGx2Mesh *mesh, uint64_t *bytes_out);

/** Draw a prepared mesh with the caller's prepared color shader group. */
ProteusGfxGx2Result proteus_gfx_gx2_draw_mesh_clip(
    void *whb_shader_group, const ProteusGfxGx2Mesh *mesh);

/** Create an RGBA8 GX2 texture from CPU pixels. Row pitch is in bytes and may
 * exceed width * 4. The texture uses linear-aligned storage and linear
 * filtering. Release it with proteus_gfx_gx2_texture_destroy.
 */
ProteusGfxGx2Result proteus_gfx_gx2_texture_create_rgba8(
    const uint8_t *pixels, uint32_t width, uint32_t height,
    uint32_t pitch_bytes, ProteusGfxGx2Texture **texture_out);

/** Release the GX2 texture allocation. Complete GPU use before destroying it. */
void proteus_gfx_gx2_texture_destroy(ProteusGfxGx2Texture *texture);

/** Return the image allocation size used by a GX2 texture. */
ProteusGfxGx2Result proteus_gfx_gx2_texture_memory_bytes(
    const ProteusGfxGx2Texture *texture, uint32_t *bytes_out);

/** Draw a mesh with the prepared textured shader group and RGBA8 texture. */
ProteusGfxGx2Result proteus_gfx_gx2_draw_mesh_textured_clip(
    void *whb_shader_group, const ProteusGfxGx2Mesh *mesh,
    const ProteusGfxGx2Texture *texture);

#ifdef __cplusplus
}
#endif

#endif
