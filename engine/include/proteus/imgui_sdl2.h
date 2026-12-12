#ifndef PROTEUS_IMGUI_SDL2_H
#define PROTEUS_IMGUI_SDL2_H

#ifdef __cplusplus
extern "C" {
#endif

/** Target-side Dear ImGui SDL2 and SDLRenderer2 integration. */
typedef struct ProteusImGuiSdl2 ProteusImGuiSdl2;

/** Borrow SDL_Window* and SDL_Renderer* for this context's lifetime.
 * Use these functions on the rendering thread. Returns NULL on failure.
 */
ProteusImGuiSdl2 *proteus_imgui_sdl2_create(void *window, void *renderer);
/** Release the context and its backend resources before closing SDL. */
void proteus_imgui_sdl2_destroy(ProteusImGuiSdl2 *ui);
/** Forward a borrowed const SDL_Event*. Returns 1 when the backend handles it. */
int proteus_imgui_sdl2_event(ProteusImGuiSdl2 *ui, const void *event);
/** Begin a frame and select this ImGui context. Returns 1 on success.
 * Submit Dear ImGui widgets between begin and render on the same thread.
 */
int proteus_imgui_sdl2_begin(ProteusImGuiSdl2 *ui);
/** Submit the active frame to the renderer and restore the previous context.
 * Present the renderer separately after this call.
 */
int proteus_imgui_sdl2_render(ProteusImGuiSdl2 *ui);

#ifdef __cplusplus
}
#endif
#endif
