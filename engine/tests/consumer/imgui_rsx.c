#include <proteus/imgui_rsx.h>

int main(void) {
    ProteusImGuiRsx *ui = proteus_imgui_rsx_create(0, 0, 0, 1280, 720);
    proteus_imgui_rsx_destroy(ui);
    return proteus_imgui_rsx_event(0, 0) ||
           proteus_imgui_rsx_begin(0) ||
           proteus_imgui_rsx_render(0) ||
           proteus_imgui_rsx_resize(0, 1280, 720) ||
           proteus_imgui_rsx_texture_create(0, 0, 0, 0, 0) ||
           proteus_imgui_rsx_texture_destroy(0, 0) ||
           proteus_imgui_rsx_error(0) == 0;
}
