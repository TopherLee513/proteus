#ifndef PROTEUS_GFX_OPENGL_H
#define PROTEUS_GFX_OPENGL_H

#include <proteus/gfx_geometry.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ProteusGfxOpenGL ProteusGfxOpenGL;

typedef enum ProteusGfxOpenGLResult {
    PROTEUS_GFX_OPENGL_OK = 0,
    PROTEUS_GFX_OPENGL_INVALID_ARGUMENT = 1,
    PROTEUS_GFX_OPENGL_UNSUPPORTED = 2,
    PROTEUS_GFX_OPENGL_RENDER_ERROR = 3
} ProteusGfxOpenGLResult;

#define PROTEUS_GFX_OPENGL_BLEND UINT32_C(1)

/** Create a GL 3.3 core renderer for an SDL_Window created with
 * SDL_WINDOW_OPENGL. Set SDL_GL context and framebuffer attributes before
 * creating the window. The renderer owns its SDL_GLContext but borrows the
 * window. Calls make that context current on the calling thread.
 */
ProteusGfxOpenGLResult proteus_gfx_opengl_create(void *sdl_window,
                                                 ProteusGfxOpenGL **renderer_out);
void proteus_gfx_opengl_destroy(ProteusGfxOpenGL *renderer);
/** Return nonzero only when the SDL window's actual GL framebuffer has depth bits. */
int proteus_gfx_opengl_has_depth_buffer(const ProteusGfxOpenGL *renderer);
/** Create an RGBA8 texture plus framebuffer and depth renderbuffer. Both
 * returned handles are owned by the target and valid until target destroy.
 */
ProteusGfxOpenGLResult proteus_gfx_opengl_create_render_target_rgba8(
    ProteusGfxOpenGL *renderer, uint32_t width, uint32_t height,
    void **target_out, void **texture_out);
void proteus_gfx_opengl_destroy_render_target(ProteusGfxOpenGL *renderer,
                                              void *target_handle);
/** Bind/unbind a single target; nested render targets are unsupported. */
ProteusGfxOpenGLResult proteus_gfx_opengl_begin_render_target(
    ProteusGfxOpenGL *renderer, void *target_handle);
ProteusGfxOpenGLResult proteus_gfx_opengl_end_render_target(
    ProteusGfxOpenGL *renderer);

/** Clear the current color buffer and optional depth buffer. */
ProteusGfxOpenGLResult proteus_gfx_opengl_clear(ProteusGfxOpenGL *renderer,
                                                float r, float g, float b, float a,
                                                int clear_depth);
/** Swap the renderer's SDL window buffers. */
ProteusGfxOpenGLResult proteus_gfx_opengl_present(ProteusGfxOpenGL *renderer);

/** Create a caller-owned RGBA8 texture. Release it with destroy_texture. */
ProteusGfxOpenGLResult proteus_gfx_opengl_create_texture_rgba8(
    ProteusGfxOpenGL *renderer, const uint8_t *pixels, uint32_t width,
    uint32_t height, uint32_t pitch_bytes, void **texture_out);
void proteus_gfx_opengl_destroy_texture(ProteusGfxOpenGL *renderer,
                                        void *texture_handle);

/** Draw indexed 2D triangles in framebuffer pixel coordinates with origin at
 * the upper-left. Optional textures multiply the vertex color. The renderer
 * applies alpha blending only when PROTEUS_GFX_OPENGL_BLEND is set. This
 * changes viewport, shader, vertex array, texture, blend, and depth state in
 * its owned GL context.
 */
ProteusGfxOpenGLResult proteus_gfx_opengl_draw_triangles_2d(
    ProteusGfxOpenGL *renderer, uint32_t framebuffer_width,
    uint32_t framebuffer_height, void *texture_handle,
    const ProteusGfxVertex2D *vertices, uint32_t vertex_count,
    const uint32_t *indices, uint32_t index_count, uint32_t flags);

/** Draw indexed 3D triangles using a column-major MVP matrix and OpenGL clip
 * space (right-handed, z in [-1,1]). The backend enables depth testing and
 * supports optional texture and alpha blending. Like the 2D draw call, it
 * changes renderer-owned GL state.
 */
ProteusGfxOpenGLResult proteus_gfx_opengl_draw_triangles_3d(
    ProteusGfxOpenGL *renderer, void *texture_handle,
    const ProteusGfxVertex3D *vertices, uint32_t vertex_count,
    const uint32_t *indices, uint32_t index_count,
    const float mvp_column_major[16], uint32_t flags);

#ifdef __cplusplus
}
#endif

#endif
