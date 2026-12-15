#ifndef PROTEUS_GFX_H
#define PROTEUS_GFX_H

#include <proteus/gfx_geometry.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ProteusGfxDevice ProteusGfxDevice;
typedef struct ProteusGfxMesh ProteusGfxMesh;

typedef enum ProteusGfxResult {
    PROTEUS_GFX_OK = 0,
    PROTEUS_GFX_INVALID_ARGUMENT = 1,
    PROTEUS_GFX_UNSUPPORTED = 2,
    PROTEUS_GFX_RESOURCE_ERROR = 3,
    PROTEUS_GFX_COMMAND_ERROR = 4
} ProteusGfxResult;

typedef enum ProteusGfxBackendId {
    PROTEUS_GFX_BACKEND_ID_SDL2 = 1,
    PROTEUS_GFX_BACKEND_ID_OPENGL33 = 2
} ProteusGfxBackendId;

#define PROTEUS_GFX_CAP_RGBA8_TEXTURES UINT64_C(1)
#define PROTEUS_GFX_CAP_COLORED_TRIANGLES_2D UINT64_C(2)
#define PROTEUS_GFX_CAP_TEXTURED_TRIANGLES_2D UINT64_C(4)
#define PROTEUS_GFX_CAP_MVP_TRIANGLES_3D UINT64_C(8)
#define PROTEUS_GFX_CAP_ALPHA_BLEND UINT64_C(16)
#define PROTEUS_GFX_CAP_PRESENT UINT64_C(32)
#define PROTEUS_GFX_CAP_DEPTH_TEST UINT64_C(64)
#define PROTEUS_GFX_CAP_PROGRAMMABLE_PIPELINES UINT64_C(128)
#define PROTEUS_GFX_CAP_GPU_IDLE_WAIT UINT64_C(256)
#define PROTEUS_GFX_CAP_STATIC_MESHES UINT64_C(512)
#define PROTEUS_GFX_CAP_RENDER_TARGETS UINT64_C(1024)

typedef struct ProteusGfxCapabilitiesV1 {
    uint32_t struct_size;
    uint32_t api_version;
    uint32_t backend;
    uint32_t width;
    uint32_t height;
    uint64_t supported;
    uint64_t unsupported;
} ProteusGfxCapabilitiesV1;

typedef enum ProteusGfxBlendMode {
    PROTEUS_GFX_BLEND_DISABLED = 0,
    PROTEUS_GFX_BLEND_ALPHA = 1
} ProteusGfxBlendMode;

/** Borrow an initialized SDL_Renderer. The device never destroys it.
 * SDL renderer operations are immediate; SDL owns backend synchronization and
 * the caller retains responsibility for renderer/window lifetime.
 */
ProteusGfxResult proteus_gfx_create_sdl2(void *sdl_renderer, ProteusGfxDevice **device_out);
/** Create an OpenGL 3.3 device for an SDL_WINDOW_OPENGL window. The facade
 * owns the GL context and borrows the window; creation may fail if GL 3.3 core
 * is unavailable. This constructor exists when the Engine package includes
 * its optional native OpenGL renderer.
 */
ProteusGfxResult proteus_gfx_create_opengl(void *sdl_window, ProteusGfxDevice **device_out);
void proteus_gfx_destroy(ProteusGfxDevice *device);

/** Fill the versioned capability record for this device. Set struct_size to
 * sizeof(ProteusGfxCapabilitiesV1) before calling.
 */
ProteusGfxResult proteus_gfx_get_capabilities_v1(
    const ProteusGfxDevice *device, ProteusGfxCapabilitiesV1 *capabilities);

/** Create/update/destroy device-associated RGBA8 textures. Destroy the device
 * or its textures before destroying the borrowed SDL_Renderer. Device teardown
 * releases any outstanding textures.
 */
ProteusGfxResult proteus_gfx_texture_create_rgba8(
    ProteusGfxDevice *device, const uint8_t *pixels, uint32_t width,
    uint32_t height, uint32_t pitch_bytes, void **texture_out);
ProteusGfxResult proteus_gfx_texture_update_rgba8(
    ProteusGfxDevice *device, void *texture, const uint8_t *pixels,
    uint32_t width, uint32_t height, uint32_t pitch_bytes);
void proteus_gfx_texture_destroy(ProteusGfxDevice *device, void *texture);

/** Create a device-owned RGBA8 render target. Backends may attach depth storage
 * when supported. The returned handle can also be sampled as a texture after
 * ending the target. Only one target may be active
 * at a time; nested targets are unsupported. Destroy the target after ending
 * it. Backends without render-target support return PROTEUS_GFX_UNSUPPORTED.
 */
ProteusGfxResult proteus_gfx_render_target_create_rgba8(
    ProteusGfxDevice *device, uint32_t width, uint32_t height, void **target_out);
ProteusGfxResult proteus_gfx_render_target_begin(ProteusGfxDevice *device, void *target);
ProteusGfxResult proteus_gfx_render_target_end(ProteusGfxDevice *device);
void proteus_gfx_render_target_destroy(ProteusGfxDevice *device, void *target);

/** Clear the currently selected draw target to an RGBA8 color. */
ProteusGfxResult proteus_gfx_clear_rgba8(
    ProteusGfxDevice *device, const uint8_t rgba[4]);

/** Select disabled or standard source-alpha blending for untextured draws and
 * facade-owned textures. The setting updates the selected backend state.
 */
ProteusGfxResult proteus_gfx_set_blend_mode(
    ProteusGfxDevice *device, ProteusGfxBlendMode mode);

/** Submit indexed triangles. A null texture selects vertex colors. Depth
 * behavior depends on the selected device: SDL uses painter ordering, while
 * the OpenGL profile depth-tests 3D draws when its framebuffer has depth bits.
 * Neither profile currently exposes general geometric clipping controls.
 */
ProteusGfxResult proteus_gfx_draw_triangles_2d(
    ProteusGfxDevice *device, void *texture, const ProteusGfxVertex2D *vertices,
    uint32_t vertex_count, const uint32_t *indices, uint32_t index_count);
ProteusGfxResult proteus_gfx_draw_triangles_3d(
    ProteusGfxDevice *device, void *texture, const ProteusGfxVertex3D *vertices,
    uint32_t vertex_count, const uint32_t *indices, uint32_t index_count,
    const float mvp_column_major[16]);

/** Create device-owned 2D/3D mesh resources by copying validated vertices and
 * indices. Update calls replace mesh data; the device destroys outstanding
 * meshes on teardown.
 */
ProteusGfxResult proteus_gfx_mesh_create_2d(
    ProteusGfxDevice *device, const ProteusGfxVertex2D *vertices,
    uint32_t vertex_count, const uint32_t *indices, uint32_t index_count,
    ProteusGfxMesh **mesh_out);
ProteusGfxResult proteus_gfx_mesh_create_3d(
    ProteusGfxDevice *device, const ProteusGfxVertex3D *vertices,
    uint32_t vertex_count, const uint32_t *indices, uint32_t index_count,
    ProteusGfxMesh **mesh_out);
ProteusGfxResult proteus_gfx_mesh_update_2d(
    ProteusGfxDevice *device, ProteusGfxMesh *mesh,
    const ProteusGfxVertex2D *vertices, uint32_t vertex_count,
    const uint32_t *indices, uint32_t index_count);
ProteusGfxResult proteus_gfx_mesh_update_3d(
    ProteusGfxDevice *device, ProteusGfxMesh *mesh,
    const ProteusGfxVertex3D *vertices, uint32_t vertex_count,
    const uint32_t *indices, uint32_t index_count);
void proteus_gfx_mesh_destroy(ProteusGfxDevice *device, ProteusGfxMesh *mesh);
ProteusGfxResult proteus_gfx_mesh_memory_bytes(
    const ProteusGfxMesh *mesh, uint64_t *bytes_out);
ProteusGfxResult proteus_gfx_draw_mesh_2d(
    ProteusGfxDevice *device, const ProteusGfxMesh *mesh, void *texture);
ProteusGfxResult proteus_gfx_draw_mesh_3d(
    ProteusGfxDevice *device, const ProteusGfxMesh *mesh, void *texture,
    const float mvp_column_major[16]);

/** Present/swap the selected backend's default output. SDL2 does not expose a
 * portable GPU-idle wait through SDL_Renderer; applications needing one must
 * use backend APIs.
 */
ProteusGfxResult proteus_gfx_present(ProteusGfxDevice *device);
ProteusGfxResult proteus_gfx_wait_idle(ProteusGfxDevice *device);

#ifdef __cplusplus
}
#endif

#endif
