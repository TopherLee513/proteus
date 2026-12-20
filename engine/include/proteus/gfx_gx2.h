#ifndef PROTEUS_GFX_GX2_H
#define PROTEUS_GFX_GX2_H

#include <proteus/gfx_geometry.h>
#include <proteus/gfx_memory.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ProteusGfxGx2Result {
    PROTEUS_GFX_GX2_OK = 0,
    PROTEUS_GFX_GX2_INVALID_ARGUMENT = 1,
    PROTEUS_GFX_GX2_INVALID_SHADER_GROUP = 2,
    PROTEUS_GFX_GX2_OUT_OF_MEMORY = 3,
    PROTEUS_GFX_GX2_RESOURCE_ERROR = 4,
    PROTEUS_GFX_GX2_UNSUPPORTED = 5,
    PROTEUS_GFX_GX2_INVALID_STATE = 6
} ProteusGfxGx2Result;

typedef struct ProteusGfxGx2Mesh ProteusGfxGx2Mesh;
typedef struct ProteusGfxGx2Texture ProteusGfxGx2Texture;
typedef struct ProteusGfxGx2RenderTarget ProteusGfxGx2RenderTarget;

/** Set the live-resource budget for GX2R meshes, owned RGBA8 textures, and
 * offscreen color/depth targets. Zero disables the limit. A value below the
 * current allocation total returns INVALID_STATE. Shader code, display
 * buffers, allocator overhead, and SDK/runtime allocations are excluded.
 * GX2 target sizes are checked before allocation. Mesh creation checks the
 * vertex/index payload first; allocator alignment overhead is checked after
 * the SDK reports the final GX2R sizes.
 */
ProteusGfxGx2Result proteus_gfx_gx2_set_memory_budget(uint32_t budget_bytes);
/** Read current and peak accounted bytes and the configured budget. */
ProteusGfxGx2Result proteus_gfx_gx2_get_memory_stats(ProteusGfxMemoryStats *stats);

typedef enum ProteusGfxGx2WiiUDisplay {
    PROTEUS_GFX_GX2_WIIU_TV = 0,
    PROTEUS_GFX_GX2_WIIU_GAMEPAD = 1
} ProteusGfxGx2WiiUDisplay;

/** Query the dimensions of a WHBGfx-owned Wii U TV or GamePad display buffer.
 * WHBGfxInit must have succeeded before calling this function.
 */
ProteusGfxGx2Result proteus_gfx_gx2_wiiu_display_size(
    ProteusGfxGx2WiiUDisplay display, uint32_t *width_out, uint32_t *height_out);

/** Begin a WHBGfx frame. The application owns WHBGfxInit/Shutdown and ProcUI
 * lifecycle handling. Call begin_display/end_display for each output rendered
 * this frame, then end_frame once after all display passes. A WHBGfx frame
 * cannot overlap an offscreen render-target pass because this API does not
 * save and restore GX2 color/depth bindings.
 */
ProteusGfxGx2Result proteus_gfx_gx2_wiiu_begin_frame(void);
/** Bind and clear the selected WHBGfx TV or GamePad color/depth buffers. The
 * call uses the SDK-reported surface size, clamps finite clear channels to
 * [0,1], and clobbers GX2 render state.
 */
ProteusGfxGx2Result proteus_gfx_gx2_wiiu_begin_display(
    ProteusGfxGx2WiiUDisplay display, const float clear_rgba[4]);
/** Copy the current output to its TV or GamePad scan buffer. */
ProteusGfxGx2Result proteus_gfx_gx2_wiiu_end_display(void);
/** Finish/swap the WHBGfx frame after all requested display passes end. */
ProteusGfxGx2Result proteus_gfx_gx2_wiiu_end_frame(void);

/** Caller-selected GX2 draw state for color target 0. Scissor is always set.
 * A depth buffer must already be bound and cleared when depth_test is set.
 * Fields use GX2 screen coordinates and a [0,1] viewport depth interval. The
 * call selects full OpenGL-style [-w,w] clip-space Z rather than half-Z.
 */
typedef struct ProteusGfxGx2RenderState {
    float viewport_x;
    float viewport_y;
    float viewport_width;
    float viewport_height;
    float viewport_near_z;
    float viewport_far_z;
    uint32_t scissor_x;
    uint32_t scissor_y;
    uint32_t scissor_width;
    uint32_t scissor_height;
    uint8_t depth_test;
    uint8_t depth_write;
    uint8_t alpha_blend;
} ProteusGfxGx2RenderState;

/** Set viewport, scissor, full-Z clipping, depth test/write, and standard
 * source-alpha blend state for color target 0. This changes global GX2 state
 * and does not restore previous values. Values are validated before any GX2
 * state is changed.
 */
ProteusGfxGx2Result proteus_gfx_gx2_set_render_state(
    const ProteusGfxGx2RenderState *state);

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

/** Configure the GX2 MVP color shader pair at GFD index 2. It has the same
 * attributes as the color pair and requires a std140 `ProteusTransforms`
 * vertex uniform block containing one mat4 `uMvp`.
 */
ProteusGfxGx2Result proteus_gfx_gx2_prepare_mvp_color_shader(void *whb_shader_group);

/** Configure the textured MVP shader pair at GFD index 3. It requires the
 * position/color/UV attributes, `uTexture` sampler, and the same `uMvp` block.
 */
ProteusGfxGx2Result proteus_gfx_gx2_prepare_mvp_textured_shader(void *whb_shader_group);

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

/** Release GX2R allocations owned by a mesh. Safe to call with NULL; waits
 * synchronously for queued draws. Destroy meshes before shutting down the
 * caller-owned GX2 allocator/runtime.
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

/** Replace all pixels of an owned texture with RGBA8 data of matching size.
 * Waits for prior GPU work before copying and invalidates the CPU texture
 * cache afterward. This synchronous operation may stall the GPU. Render target
 * texture views cannot be updated this way.
 */
ProteusGfxGx2Result proteus_gfx_gx2_texture_update_rgba8(
    ProteusGfxGx2Texture *texture, const uint8_t *pixels, uint32_t width,
    uint32_t height, uint32_t pitch_bytes);

/** Release the GX2 texture allocation after synchronously waiting for queued
 * draws. Borrowed render-target texture views are not destroyed independently.
 */
void proteus_gfx_gx2_texture_destroy(ProteusGfxGx2Texture *texture);

/** Return the image allocation size used by a GX2 texture. */
ProteusGfxGx2Result proteus_gfx_gx2_texture_memory_bytes(
    const ProteusGfxGx2Texture *texture, uint32_t *bytes_out);

/** Allocate an RGBA8 GX2 color buffer and a D24S8 depth buffer. The color
 * image is also exposed as a borrowed texture view for later sampling. This
 * resource owns its GX2 allocations; destroy it only after the GPU has
 * finished using it. The API does not take ownership of WHB display buffers.
 */
ProteusGfxGx2Result proteus_gfx_gx2_render_target_create(
    uint32_t width, uint32_t height, ProteusGfxGx2RenderTarget **target_out);
/** Release target allocations after synchronously waiting for queued draws.
 * Destroying the currently active target is ignored.
 */
void proteus_gfx_gx2_render_target_destroy(ProteusGfxGx2RenderTarget *target);
/** Bind the target color/depth surfaces, set matching viewport/scissor, and
 * clear color plus depth. Finite clear channels are clamped to [0,1]. This
 * changes global GX2 state. Offscreen passes
 * cannot overlap a WHBGfx frame or another offscreen pass. Call end before
 * sampling; then begin a WHBGfx frame or explicitly bind the desired display
 * color/depth buffers.
 */
ProteusGfxGx2Result proteus_gfx_gx2_render_target_begin(
    ProteusGfxGx2RenderTarget *target, const float clear_rgba[4]);
/** Wait for queued draws and invalidate color/texture caches before sampling. */
ProteusGfxGx2Result proteus_gfx_gx2_render_target_end(
    ProteusGfxGx2RenderTarget *target);
/** Borrow the target's texture view. Do not pass it to texture_destroy. */
ProteusGfxGx2Texture *proteus_gfx_gx2_render_target_texture(
    ProteusGfxGx2RenderTarget *target);
uint64_t proteus_gfx_gx2_render_target_memory_bytes(
    const ProteusGfxGx2RenderTarget *target);

/** Draw a mesh with the prepared textured shader group and RGBA8 texture.
 * Sampling the texture view of the currently bound render target is rejected
 * with INVALID_STATE to avoid a GX2 read/write feedback loop.
 */
ProteusGfxGx2Result proteus_gfx_gx2_draw_mesh_textured_clip(
    void *whb_shader_group, const ProteusGfxGx2Mesh *mesh,
    const ProteusGfxGx2Texture *texture);
/** Draw an indexed triangle range from a prepared textured mesh. Offsets and
 * counts are measured in uint32 indices, and must describe complete triangles.
 */
ProteusGfxGx2Result proteus_gfx_gx2_draw_mesh_textured_clip_range(
    void *whb_shader_group, const ProteusGfxGx2Mesh *mesh,
    const ProteusGfxGx2Texture *texture, uint32_t first_index,
    uint32_t index_count);

/** Draw a mesh after multiplying its object-space positions by a column-major
 * 4x4 model-view-projection matrix through the group's `uMvp` uniform block.
 */
ProteusGfxGx2Result proteus_gfx_gx2_draw_mesh_mvp(
    void *whb_shader_group, const ProteusGfxGx2Mesh *mesh,
    const float mvp_column_major[16]);

/** Textured object-space draw using the `uMvp` block and `uTexture` sampler.
 * Sampling the texture view of the currently bound render target is rejected
 * with INVALID_STATE to avoid a GX2 read/write feedback loop.
 */
ProteusGfxGx2Result proteus_gfx_gx2_draw_mesh_textured_mvp(
    void *whb_shader_group, const ProteusGfxGx2Mesh *mesh,
    const ProteusGfxGx2Texture *texture, const float mvp_column_major[16]);

#ifdef __cplusplus
}
#endif

#endif
