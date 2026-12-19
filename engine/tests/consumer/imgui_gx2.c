#include <proteus/imgui_gx2.h>

int main(void) {
    ProteusImGuiGx2 *ui = proteus_imgui_gx2_create(0, 0, 0, 0);
    proteus_imgui_gx2_destroy(ui);
    return proteus_imgui_gx2_event(0, 0) + proteus_imgui_gx2_begin(0) +
        proteus_imgui_gx2_render(0) + proteus_imgui_gx2_resize(0, 0, 0) +
        (int)proteus_imgui_gx2_texture_create(0, 0, 0, 0, 0) +
        proteus_imgui_gx2_texture_destroy(0, 0) +
        (proteus_imgui_gx2_error(0) != 0);
}
