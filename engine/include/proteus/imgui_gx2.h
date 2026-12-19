#ifndef PROTEUS_IMGUI_GX2_H
#define PROTEUS_IMGUI_GX2_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ProteusImGuiGx2 ProteusImGuiGx2;

/** Create an ImGui context using SDL2 for input/time and a caller-prepared WUT
 * textured shader group plus an active GX2 display/render target. The caller
 * owns WHBGfx/GX2 initialization, surface binding, frame presentation, and the
 * shader group. The group must use Proteus' textured vertex layout and `uTexture`.
 */
ProteusImGuiGx2 *proteus_imgui_gx2_create(void *sdl_window,
                                           void *whb_textured_shader_group,
                                           uint32_t width, uint32_t height);
/** Destroy the context and its GPU resources before the GX2 allocator/window. */
void proteus_imgui_gx2_destroy(ProteusImGuiGx2 *ui);
/** Forward an SDL event to ImGui's SDL2 platform backend. */
int proteus_imgui_gx2_event(ProteusImGuiGx2 *ui, const void *sdl_event);
/** Begin a frame; submit ImGui widgets before calling render(). */
int proteus_imgui_gx2_begin(ProteusImGuiGx2 *ui);
/** Submit draw lists to the currently bound GX2 surface. */
int proteus_imgui_gx2_render(ProteusImGuiGx2 *ui);
/** Update framebuffer-pixel dimensions after a display/surface change. */
int proteus_imgui_gx2_resize(ProteusImGuiGx2 *ui, uint32_t width, uint32_t height);
/** Copy RGBA8 pixels into an owned GX2 texture and return its ImTextureID. */
uint64_t proteus_imgui_gx2_texture_create(ProteusImGuiGx2 *ui,
    const uint8_t *rgba, uint32_t width, uint32_t height, uint32_t pitch_bytes);
/** Destroy a registered texture; the font atlas is owned by the context. */
int proteus_imgui_gx2_texture_destroy(ProteusImGuiGx2 *ui, uint64_t texture_id);
/** Borrow the most recent error message, or an invalid-context diagnostic. */
const char *proteus_imgui_gx2_error(const ProteusImGuiGx2 *ui);

#ifdef __cplusplus
}
#endif
#endif
