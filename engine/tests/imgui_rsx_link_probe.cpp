#include <proteus/imgui_rsx.h>

int main() {
    auto *ui = proteus_imgui_rsx_create(nullptr, nullptr, nullptr, 1280, 720);
    proteus_imgui_rsx_destroy(ui);
    return proteus_imgui_rsx_event(nullptr, nullptr) ||
           proteus_imgui_rsx_begin(nullptr) ||
           proteus_imgui_rsx_render(nullptr) ||
           proteus_imgui_rsx_resize(nullptr, 1280, 720) ||
           proteus_imgui_rsx_texture_create(nullptr, nullptr, 0, 0, 0) ||
           proteus_imgui_rsx_texture_destroy(nullptr, 0) ||
           proteus_imgui_rsx_error(nullptr) == nullptr;
}
