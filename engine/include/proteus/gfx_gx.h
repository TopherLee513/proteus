#ifndef PROTEUS_GFX_GX_H
#define PROTEUS_GFX_GX_H

#include <proteus/gfx_geometry.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Return values from the GX fixed-function geometry adapter. */
typedef enum ProteusGfxGxResult {
    PROTEUS_GFX_GX_OK = 0,
    PROTEUS_GFX_GX_INVALID_ARGUMENT = 1,
    PROTEUS_GFX_GX_RESOURCE_ERROR = 2
} ProteusGfxGxResult;

typedef struct ProteusGfxGxTexture ProteusGfxGxTexture;

typedef enum ProteusGfxGxFilter {
    PROTEUS_GFX_GX_FILTER_NEAREST = 0,
    PROTEUS_GFX_GX_FILTER_LINEAR = 1
} ProteusGfxGxFilter;

/** Clip a pixel-space rectangle to the current GX framebuffer and install it
 * as the GX scissor rectangle. Negative origins and rectangles extending past
 * the framebuffer are clipped. An empty result installs a zero-area scissor.
 * GX supports scissor coordinates up to 2047.
 * This changes caller-owned GX state and does not save or restore it.
 */
ProteusGfxGxResult proteus_gfx_gx_set_scissor(
    uint32_t framebuffer_width,
    uint32_t framebuffer_height,
    int32_t x,
    int32_t y,
    uint32_t width,
    uint32_t height);

/** Create an owned GX RGBA8 texture from tightly packed or row-pitched RGBA8
 * pixels. GX's 4x4 tiled texture layout is generated and data cache is flushed.
 * Set pitch_bytes to zero for tightly packed rows. Texture storage is 32-byte
 * aligned; supported dimensions are 1..1024.
 */
ProteusGfxGxResult proteus_gfx_gx_texture_create_rgba8(
    const uint8_t *pixels, uint32_t width, uint32_t height,
    uint32_t pitch_bytes, ProteusGfxGxFilter filter,
    ProteusGfxGxTexture **texture_out);
/** Synchronously replace every texel in an owned texture on the GX owning
 * thread. The call drains queued GX work, uploads through the RGBA8 tile layout,
 * and flushes CPU cache lines before the next GPU read. Texture dimensions do
 * not change. This is a full-texture operation and can stall until prior GX
 * draws finish; it does not provide subrectangle or mip updates.
 */
ProteusGfxGxResult proteus_gfx_gx_texture_update_rgba8(
    ProteusGfxGxTexture *texture,
    const uint8_t *pixels,
    uint32_t pitch_bytes);
/** Wait for GX to finish queued draws before releasing texture storage. */
void proteus_gfx_gx_texture_destroy(ProteusGfxGxTexture *texture);
ProteusGfxGxResult proteus_gfx_gx_texture_memory_bytes(
    const ProteusGfxGxTexture *texture, uint64_t *bytes_out);

/** Submit indexed, vertex-colored 2D triangles to the caller's current GX
 * frame. This adapter requires initialized libogc GX state and an open EFB
 * frame. It sets an orthographic pixel projection and clobbers GX projection,
 * position matrix, vertex descriptors, channel/TEV, depth, blend, cull and viewport
 * state. Callers must restore any state they need afterwards. The current GX
 * scissor is respected; set it with `proteus_gfx_gx_set_scissor`. No texture,
 * depth buffering, blending, or presentation is provided.
 *
 * `vertices` and `indices` are borrowed for this call. Each vertex must have
 * finite x/y and RGBA8 color; index_count must be a multiple of three and fit
 * GX_Begin's 16-bit vertex count.
 */
ProteusGfxGxResult proteus_gfx_gx_draw_triangles_2d(
    uint32_t framebuffer_width,
    uint32_t framebuffer_height,
    const ProteusGfxVertex2D *vertices,
    uint32_t vertex_count,
    const uint32_t *indices,
    uint32_t index_count);

/** Textured 2D variant. UVs must be finite and use normalized 0..1 coordinates.
 * The texture is modulated by vertex RGBA and source-alpha blended over the
 * existing EFB color. GX state clobber matches the colored 2D draw call; the
 * current GX scissor is respected.
 */
ProteusGfxGxResult proteus_gfx_gx_draw_triangles_2d_textured(
    uint32_t framebuffer_width,
    uint32_t framebuffer_height,
    const ProteusGfxVertex2D *vertices,
    uint32_t vertex_count,
    const uint32_t *indices,
    uint32_t index_count,
    const ProteusGfxGxTexture *texture);

/**
 * Submit indexed vertex-colored 3D triangles through the GX fixed-function
 * transform and depth pipeline. The caller supplies matrices as flat arrays
 * matching libogc `Mtx` row-major 3x4 and `Mtx44` row-major 4x4 storage. The
 * GX EFB must have a depth buffer configured by the caller. This function
 * clobbers projection/position matrices, viewport, vertex descriptors, color
 * channel, TEV, depth, blend, and cull state; callers must restore state.
 * Vertices and indices are borrowed for the call; UVs are ignored.
 */
ProteusGfxGxResult proteus_gfx_gx_draw_triangles_3d(
    uint32_t framebuffer_width,
    uint32_t framebuffer_height,
    const ProteusGfxVertex3D *vertices,
    uint32_t vertex_count,
    const uint32_t *indices,
    uint32_t index_count,
    const float position_matrix_row_major[12],
    const float projection_matrix_row_major[16]);

/** Textured variant of the GX fixed-function 3D draw. A Proteus-owned RGBA8 GX
 * texture is sampled and multiplied by vertex RGBA8 color. UVs must be finite.
 * The GX state clobber and caller-owned EFB depth requirement match the colored
 * 3D draw function above. No material lighting or mipmaps are provided.
 */
ProteusGfxGxResult proteus_gfx_gx_draw_triangles_3d_textured(
    uint32_t framebuffer_width,
    uint32_t framebuffer_height,
    const ProteusGfxVertex3D *vertices,
    uint32_t vertex_count,
    const uint32_t *indices,
    uint32_t index_count,
    const float position_matrix_row_major[12],
    const float projection_matrix_row_major[16],
    const ProteusGfxGxTexture *texture);

#ifdef __cplusplus
}
#endif

#endif
