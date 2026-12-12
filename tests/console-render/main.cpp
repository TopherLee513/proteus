#include <proteus/sdl2.h>
#include <proteus/raylib_sdl2.h>
#include <SDL.h>
#ifdef TEST_IMGUI
#include <imgui.h>
#include <imgui_impl_sdl2.h>
#include <imgui_impl_sdlrenderer2.h>
#endif

int main(int, char **) {
    if (proteus_sdl2_init()) return 1;
    ProteusRaylibSdl2 platform{};
    if (proteus_raylib_sdl2_open(&platform, 320, 240, "Proteus rendering probe")) {
        proteus_sdl2_shutdown();
        return 1;
    }
    SDL_Renderer *renderer = static_cast<SDL_Renderer *>(platform.renderer);
    SDL_SetRenderDrawColor(renderer, 32, 64, 96, 255);
    SDL_RenderClear(renderer);
#ifdef TEST_IMGUI
    ImGui::CreateContext();
    if (!ImGui_ImplSDL2_InitForSDLRenderer(static_cast<SDL_Window *>(platform.window), renderer)) return 1;
    if (!ImGui_ImplSDLRenderer2_Init(renderer)) return 1;
    ImGui_ImplSDLRenderer2_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
    ImGui::TextUnformatted("Proteus console probe");
    ImGui::Render();
    ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), renderer);
    ImGui_ImplSDLRenderer2_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
#endif
    proteus_raylib_sdl2_poll(&platform);
    proteus_raylib_sdl2_present(&platform);
    proteus_raylib_sdl2_close(&platform);
    proteus_sdl2_shutdown();
    return 0;
}
