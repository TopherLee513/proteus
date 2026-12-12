#include <proteus/sdl2.h>
#include <proteus/raylib_sdl2.h>
#include <SDL.h>
#ifdef TEST_ENGINE_IMGUI
#include <proteus/imgui_sdl2.h>
#include <imgui.h>
#endif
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
    int result = proteus_raylib_sdl2_show(&platform);
    result |= proteus_raylib_sdl2_clear(&platform, 32, 64, 96, 255);
    result |= proteus_raylib_sdl2_fill_rect(&platform, 20, 20, 80, 48, 255, 32, 64, 255);
#ifdef TEST_ENGINE_IMGUI
    auto *ui = proteus_imgui_sdl2_create(platform.window, platform.renderer);
    SDL_Event event;
    while (SDL_PollEvent(&event)) proteus_imgui_sdl2_event(ui, &event);
    if (proteus_imgui_sdl2_begin(ui)) {
        ImGui::Begin("Proteus");
        ImGui::TextUnformatted("Engine ImGui target probe");
        ImGui::End();
        if (!proteus_imgui_sdl2_render(ui)) result = 1;
    } else {
        result = 1;
    }
    proteus_imgui_sdl2_destroy(ui);
#endif
#ifdef TEST_IMGUI
    auto *renderer = static_cast<SDL_Renderer *>(platform.renderer);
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
    return result ? 1 : 0;
}
