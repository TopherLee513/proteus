#ifndef PROTEUS_IMGUI_RSX_H
#define PROTEUS_IMGUI_RSX_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Target-side Dear ImGui platform and RSX renderer integration. The target
 * must provide the reviewed ImGui source selected by the Engine build.
 */
typedef struct ProteusImGuiRsx ProteusImGuiRsx;

/** Borrow an SDL window, RSX context, and Proteus RSX pipeline for the
 * renderer's lifetime. Width/height are framebuffer pixels, limited to 4096.
 * SDL must be initialized before creation; the RSX surface must be bound
 * before render(). The pipeline must belong to the same RSX context.
 */
ProteusImGuiRsx *proteus_imgui_rsx_create(
    void *sdl_window, void *rsx_context, void *rsx_pipeline,
    uint32_t width, uint32_t height);
/** Destroy before the borrowed window, context, or pipeline. Any queued RSX
 * work using renderer-owned meshes or textures is fenced before release.
 */
void proteus_imgui_rsx_destroy(ProteusImGuiRsx *ui);
/** Forward an SDL_Event to Dear ImGui's SDL2 input/time platform backend. */
int proteus_imgui_rsx_event(ProteusImGuiRsx *ui, const void *sdl_event);
/** Begin an ImGui frame. Submit widgets between begin() and render(). */
int proteus_imgui_rsx_begin(ProteusImGuiRsx *ui);
/** Render draw lists through RSX. The app binds/presents its RSX surface. */
int proteus_imgui_rsx_render(ProteusImGuiRsx *ui);
/** Update framebuffer-pixel dimensions after resize/rotation. */
int proteus_imgui_rsx_resize(ProteusImGuiRsx *ui, uint32_t width, uint32_t height);
/** Copy an RGBA8 texture into RSX memory and return its ImTextureID value.
 * Include the matching installed Dear ImGui `imgui.h` and cast this value to
 * ImTextureID when using Image()/ImageButton(). The renderer owns the copy.
 */
uint64_t proteus_imgui_rsx_texture_create(
    ProteusImGuiRsx *ui, const uint8_t *rgba, uint32_t width,
    uint32_t height, uint32_t pitch_bytes);
/** Release a texture ID created above. The font atlas ID is renderer-owned. */
int proteus_imgui_rsx_texture_destroy(ProteusImGuiRsx *ui, uint64_t texture_id);
/** Borrow the most recent diagnostic string; empty when no error is recorded. */
const char *proteus_imgui_rsx_error(const ProteusImGuiRsx *ui);

#ifdef __cplusplus
}
#endif
#endif
