#ifndef PROTEUS_GFX_RSX_H
#define PROTEUS_GFX_RSX_H

#include <proteus/gfx_geometry.h>
#include <proteus/gfx_memory.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ProteusGfxRsxResult {
    PROTEUS_GFX_RSX_OK = 0,
    PROTEUS_GFX_RSX_INVALID_ARGUMENT = 1,
    PROTEUS_GFX_RSX_OUT_OF_MEMORY = 2,
    PROTEUS_GFX_RSX_RESOURCE_ERROR = 3,
    PROTEUS_GFX_RSX_UNSUPPORTED = 4,
    PROTEUS_GFX_RSX_INVALID_STATE = 5
} ProteusGfxRsxResult;

typedef struct ProteusGfxRsxPipeline ProteusGfxRsxPipeline;
typedef struct ProteusGfxRsxMesh ProteusGfxRsxMesh;
typedef struct ProteusGfxRsxTexture ProteusGfxRsxTexture;
typedef struct ProteusGfxRsxRenderTarget ProteusGfxRsxRenderTarget;

/** Set the live-resource budget for RSX meshes, owned RGBA8 textures, and
 * offscreen color/depth targets. Zero disables the limit. A value below the
 * current allocation total returns INVALID_STATE. Shader code, display
 * buffers, allocator overhead, and SDK/runtime allocations are excluded.
 */
ProteusGfxRsxResult proteus_gfx_rsx_set_memory_budget(uint32_t budget_bytes);
/** Read current and peak accounted bytes and the configured budget. */
ProteusGfxRsxResult proteus_gfx_rsx_get_memory_stats(ProteusGfxMemoryStats *stats);

/** Load Proteus' embedded clip-space and MVP color/textured vertex shaders
 * plus shared fragment shaders into a caller-owned PSL1GHT RSX context. The
 * context and its display/render surface remain owned by the application and
 * must outlive this pipeline. A pipeline is bound to the context used here.
 */
ProteusGfxRsxResult proteus_gfx_rsx_pipeline_create(
    void *rsx_context, ProteusGfxRsxPipeline **pipeline_out);
/** Synchronously waits for this pipeline's context before releasing shader
 * storage. The context must still be alive. Serialize command submission on a
 * given PSL1GHT context, as required by the underlying command-buffer API.
 */
void proteus_gfx_rsx_pipeline_destroy(ProteusGfxRsxPipeline *pipeline);

/** Copy indexed clip-space triangles into RSX-addressable memory. Positions
 * are clip-space x/y/z; RGBA8 color is consumed by the embedded shader.
 */
ProteusGfxRsxResult proteus_gfx_rsx_mesh_create(
    const ProteusGfxVertex3D *vertices, uint32_t vertex_count,
    const uint32_t *indices, uint32_t index_count, ProteusGfxRsxMesh **mesh_out);
/** Synchronously waits for the mesh's last-used context before freeing it.
 * Command submission on a context must be serialized by the caller.
 */
void proteus_gfx_rsx_mesh_destroy(ProteusGfxRsxMesh *mesh);
uint64_t proteus_gfx_rsx_mesh_memory_bytes(const ProteusGfxRsxMesh *mesh);

/** Upload tightly packed or row-pitched RGBA8 pixels into RSX memory. The
 * adapter converts channels to the PS3 A8R8G8B8 texture word layout and pads
 * rows for linear RSX textures. Query the padded allocation size with
 * proteus_gfx_rsx_texture_memory_bytes(). Destroy waits for its last-used
 * context before releasing the image. Command submission on a context must be
 * serialized by the caller.
 */
ProteusGfxRsxResult proteus_gfx_rsx_texture_create_rgba8(
    const uint8_t *pixels, uint32_t width, uint32_t height,
    uint32_t pitch_bytes, ProteusGfxRsxTexture **texture_out);
/** Replace all pixels of an owned texture with same-sized RGBA8 data. Waits
 * for preceding RSX use of this texture in the supplied context before the
 * CPU writes. Command submission on that context must be serialized.
 */
ProteusGfxRsxResult proteus_gfx_rsx_texture_update_rgba8(
    void *rsx_context, ProteusGfxRsxTexture *texture, const uint8_t *pixels,
    uint32_t width, uint32_t height, uint32_t pitch_bytes);
void proteus_gfx_rsx_texture_destroy(ProteusGfxRsxTexture *texture);
uint64_t proteus_gfx_rsx_texture_memory_bytes(const ProteusGfxRsxTexture *texture);

/** Allocate an RSX-local A8R8G8B8 color surface and Z24S8 depth surface. The
 * render target owns these allocations and exposes the color buffer as a
 * borrowed sampleable texture. The application still owns display buffers and
 * must rebind its chosen display surface after rendering to this target.
 */
ProteusGfxRsxResult proteus_gfx_rsx_render_target_create(
    uint32_t width, uint32_t height, ProteusGfxRsxRenderTarget **target_out);
/** Waits for the target's owning context before freeing storage. Destroying an
 * active target is ignored; end the target first. The context must outlive it.
 */
void proteus_gfx_rsx_render_target_destroy(ProteusGfxRsxRenderTarget *target);
/** Bind the color/depth surface and configure viewport/scissor/depth testing.
 * Command ordering is preserved in the caller's RSX context; caller must keep
 * target storage alive until queued GPU reads complete. A target is bound to
 * the first context used to begin it; later use with another context reports
 * UNSUPPORTED. Destroy waits for that context before freeing its storage.
 * Command submission on a context must be serialized by the caller.
 */
ProteusGfxRsxResult proteus_gfx_rsx_render_target_begin(
    void *rsx_context, ProteusGfxRsxRenderTarget *target);
/** Bind the target and clear its RGBA color and 24-bit depth/stencil surface.
 * `clear_rgba` must contain finite values and is clamped to [0,1]. Depth is
 * cleared to the far value used by the backend's LESS depth test.
 */
ProteusGfxRsxResult proteus_gfx_rsx_render_target_begin_clear(
    void *rsx_context, ProteusGfxRsxRenderTarget *target,
    const float clear_rgba[4]);
ProteusGfxRsxResult proteus_gfx_rsx_render_target_end(
    void *rsx_context, ProteusGfxRsxRenderTarget *target);
ProteusGfxRsxTexture *proteus_gfx_rsx_render_target_texture(
    ProteusGfxRsxRenderTarget *target);
uint64_t proteus_gfx_rsx_render_target_memory_bytes(
    const ProteusGfxRsxRenderTarget *target);

/** Set viewport/scissor (each extent is limited to 4096 pixels) and simple
 * depth/alpha state on the borrowed context. A depth surface must already be
 * bound if depth testing is enabled. This changes global RSX state and does
 * not restore the previous state.
 */
ProteusGfxRsxResult proteus_gfx_rsx_set_render_state(
    void *rsx_context, uint16_t x, uint16_t y, uint16_t width, uint16_t height,
    uint8_t depth_test, uint8_t alpha_blend);
/** Set viewport and scissor independently. Viewport coordinates determine the
 * NDC transform; scissor coordinates only clip fragments. Extents are in
 * pixels and each rectangle must fit within the RSX 4096-pixel limit. This
 * changes global RSX state and does not restore it.
 */
ProteusGfxRsxResult proteus_gfx_rsx_set_viewport_scissor(
    void *rsx_context,
    uint16_t viewport_x, uint16_t viewport_y,
    uint16_t viewport_width, uint16_t viewport_height,
    uint16_t scissor_x, uint16_t scissor_y,
    uint16_t scissor_width, uint16_t scissor_height,
    uint8_t depth_test, uint8_t alpha_blend);

/** Draw an RSX-owned indexed mesh using the pipeline loaded in this call's
 * context. The caller must bind a valid render surface before drawing. A
 * pipeline, mesh, and texture may each be used with only one RSX context.
 * Destroying them waits for queued commands on that context.
 */
ProteusGfxRsxResult proteus_gfx_rsx_draw_mesh(
    void *rsx_context, const ProteusGfxRsxPipeline *pipeline,
    const ProteusGfxRsxMesh *mesh);

/** Draw a mesh with the pipeline's embedded texture shader and texture unit 0.
 * Mesh UVs are normalized texture coordinates; the sampler clamps to edge
 * with linear filtering. Sampling the currently active render target returns
 * INVALID_STATE to reject a GPU read/write feedback loop. The caller retains
 * ownership of the mesh, texture, pipeline, and RSX context until queued GPU
 * work completes.
 */
ProteusGfxRsxResult proteus_gfx_rsx_draw_mesh_textured(
    void *rsx_context, const ProteusGfxRsxPipeline *pipeline,
    const ProteusGfxRsxMesh *mesh, const ProteusGfxRsxTexture *texture);
/** Draw a selected triangle-index range from a mesh. `first_index` and
 * `index_count` address the original mesh index array and count must be a
 * nonzero multiple of three. This enables a single uploaded mesh to serve
 * multiple clipped/textured draw commands.
 */
ProteusGfxRsxResult proteus_gfx_rsx_draw_mesh_range(
    void *rsx_context, const ProteusGfxRsxPipeline *pipeline,
    const ProteusGfxRsxMesh *mesh, uint32_t first_index, uint32_t index_count);
ProteusGfxRsxResult proteus_gfx_rsx_draw_mesh_textured_range(
    void *rsx_context, const ProteusGfxRsxPipeline *pipeline,
    const ProteusGfxRsxMesh *mesh, const ProteusGfxRsxTexture *texture,
    uint32_t first_index, uint32_t index_count);

/** Transform object-space positions with a column-major 4x4 MVP matrix before
 * rasterization. The matrix must contain 16 finite floats. The caller owns
 * its projection/view/model composition and the bound RSX render surface.
 */
ProteusGfxRsxResult proteus_gfx_rsx_draw_mesh_mvp(
    void *rsx_context, const ProteusGfxRsxPipeline *pipeline,
    const ProteusGfxRsxMesh *mesh, const float mvp_column_major[16]);

/** Textured object-space draw using the same column-major MVP contract. */
ProteusGfxRsxResult proteus_gfx_rsx_draw_mesh_textured_mvp(
    void *rsx_context, const ProteusGfxRsxPipeline *pipeline,
    const ProteusGfxRsxMesh *mesh, const ProteusGfxRsxTexture *texture,
    const float mvp_column_major[16]);

#ifdef __cplusplus
}
#endif

#endif
