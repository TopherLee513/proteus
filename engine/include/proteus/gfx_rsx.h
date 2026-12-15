#ifndef PROTEUS_GFX_RSX_H
#define PROTEUS_GFX_RSX_H

#include <proteus/gfx_geometry.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ProteusGfxRsxResult {
    PROTEUS_GFX_RSX_OK = 0,
    PROTEUS_GFX_RSX_INVALID_ARGUMENT = 1,
    PROTEUS_GFX_RSX_OUT_OF_MEMORY = 2,
    PROTEUS_GFX_RSX_RESOURCE_ERROR = 3
} ProteusGfxRsxResult;

typedef struct ProteusGfxRsxPipeline ProteusGfxRsxPipeline;
typedef struct ProteusGfxRsxMesh ProteusGfxRsxMesh;

/** Load Proteus' embedded clip-space vertex-color shaders into a caller-owned
 * PSL1GHT RSX context. The context and its display/render surface remain owned
 * by the application and must outlive this pipeline.
 */
ProteusGfxRsxResult proteus_gfx_rsx_pipeline_create(
    void *rsx_context, ProteusGfxRsxPipeline **pipeline_out);
void proteus_gfx_rsx_pipeline_destroy(ProteusGfxRsxPipeline *pipeline);

/** Copy indexed clip-space triangles into RSX-addressable memory. Positions
 * are clip-space x/y/z; RGBA8 color is consumed by the embedded shader.
 */
ProteusGfxRsxResult proteus_gfx_rsx_mesh_create(
    const ProteusGfxVertex3D *vertices, uint32_t vertex_count,
    const uint32_t *indices, uint32_t index_count, ProteusGfxRsxMesh **mesh_out);
void proteus_gfx_rsx_mesh_destroy(ProteusGfxRsxMesh *mesh);
uint64_t proteus_gfx_rsx_mesh_memory_bytes(const ProteusGfxRsxMesh *mesh);

/** Set viewport/scissor and simple depth/alpha state on the borrowed context.
 * A depth surface must already be bound if depth testing is enabled. This
 * changes global RSX state and does not restore the previous state.
 */
ProteusGfxRsxResult proteus_gfx_rsx_set_render_state(
    void *rsx_context, uint16_t x, uint16_t y, uint16_t width, uint16_t height,
    uint8_t depth_test, uint8_t alpha_blend);

/** Draw an RSX-owned indexed mesh using the pipeline loaded in this call's
 * context. The caller must bind a valid render surface before drawing.
 */
ProteusGfxRsxResult proteus_gfx_rsx_draw_mesh(
    void *rsx_context, const ProteusGfxRsxPipeline *pipeline,
    const ProteusGfxRsxMesh *mesh);

#ifdef __cplusplus
}
#endif

#endif
