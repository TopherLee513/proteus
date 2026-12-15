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
    PROTEUS_GFX_GX_INVALID_ARGUMENT = 1
} ProteusGfxGxResult;

/** Submit indexed, vertex-colored 2D triangles to the caller's current GX
 * frame. This adapter requires initialized libogc GX state and an open EFB
 * frame. It sets an orthographic pixel projection and clobbers GX projection,
 * position matrix, vertex descriptors, channel/TEV, depth, blend, cull and viewport
 * state. Callers must restore any state they need afterwards. No texture,
 * depth buffering, blending, clipping, or presentation is provided.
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

/**
 * Submit indexed vertex-colored 3D triangles through the GX fixed-function
 * transform and depth pipeline. The caller supplies matrices as flat arrays
 * matching libogc `Mtx` row-major 3x4 and `Mtx44` row-major 4x4 storage. The
 * GX EFB must have a depth buffer configured by the caller. This function
 * clobbers projection/position matrices, viewport, vertex descriptors, color
 * channel, TEV, depth, blend, and cull state; callers must restore state.
 * Vertices and indices are borrowed for the call; UVs are ignored. There is no
 * texture/material support in this adapter yet.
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

#ifdef __cplusplus
}
#endif

#endif
