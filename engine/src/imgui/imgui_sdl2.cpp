#include <proteus/imgui_sdl2.h>
#include <SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl2.h>
#include <imgui_impl_sdlrenderer2.h>
#include <new>

struct ProteusImGuiSdl2 {
    ImGuiContext *context;
    SDL_Renderer *renderer;
    ImGuiContext *previous = nullptr;
    bool active = false;
};

ProteusImGuiSdl2 *proteus_imgui_sdl2_create(void *window, void *renderer) {
    if (!window || !renderer) return nullptr;
    auto *ui = new (std::nothrow) ProteusImGuiSdl2{nullptr, static_cast<SDL_Renderer *>(renderer)};
    if (!ui) return nullptr;
    auto *previous = ImGui::GetCurrentContext();
    ui->context = ImGui::CreateContext();
    ImGui::SetCurrentContext(ui->context);
    ImGui::GetIO().IniFilename = nullptr;
    ImGui::GetIO().LogFilename = nullptr;
    const bool platform = ImGui_ImplSDL2_InitForSDLRenderer(static_cast<SDL_Window *>(window), ui->renderer);
    const bool ready = platform && ImGui_ImplSDLRenderer2_Init(ui->renderer);
    if (!ready) {
        if (platform) ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext(ui->context);
        delete ui;
        ui = nullptr;
    }
    ImGui::SetCurrentContext(previous);
    return ui;
}

void proteus_imgui_sdl2_destroy(ProteusImGuiSdl2 *ui) {
    if (!ui) return;
    auto *previous = ui->active ? ui->previous : ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(ui->context);
    if (ui->active) ImGui::EndFrame();
    ImGui_ImplSDLRenderer2_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext(ui->context);
    ImGui::SetCurrentContext(previous == ui->context ? nullptr : previous);
    delete ui;
}

int proteus_imgui_sdl2_event(ProteusImGuiSdl2 *ui, const void *event) {
    if (!ui || !event) return 0;
    auto *previous = ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(ui->context);
    const bool handled = ImGui_ImplSDL2_ProcessEvent(static_cast<const SDL_Event *>(event));
    ImGui::SetCurrentContext(previous);
    return handled;
}

int proteus_imgui_sdl2_begin(ProteusImGuiSdl2 *ui) {
    if (!ui || ui->active) return 0;
    ui->previous = ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(ui->context);
    ImGui_ImplSDLRenderer2_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
    ui->active = true;
    return 1;
}

int proteus_imgui_sdl2_render(ProteusImGuiSdl2 *ui) {
    if (!ui || !ui->active || ImGui::GetCurrentContext() != ui->context) return 0;
    ImGui::Render();
    ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), ui->renderer);
    ImGui::SetCurrentContext(ui->previous);
    ui->active = false;
    return 1;
}
