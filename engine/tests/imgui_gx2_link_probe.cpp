#include <proteus/imgui_gx2.h>

#include <type_traits>

static_assert(std::is_same_v<decltype(&proteus_imgui_gx2_create),
    ProteusImGuiGx2 *(*)(void *, void *, uint32_t, uint32_t)>);
static_assert(std::is_same_v<decltype(&proteus_imgui_gx2_texture_create),
    uint64_t (*)(ProteusImGuiGx2 *, const uint8_t *, uint32_t, uint32_t, uint32_t)>);

int main() {
    auto *ui = proteus_imgui_gx2_create(nullptr, nullptr, 0, 0);
    proteus_imgui_gx2_destroy(ui);
    return proteus_imgui_gx2_event(nullptr, nullptr) +
        proteus_imgui_gx2_begin(nullptr) + proteus_imgui_gx2_render(nullptr) +
        proteus_imgui_gx2_resize(nullptr, 0, 0) +
        static_cast<int>(proteus_imgui_gx2_texture_create(nullptr, nullptr, 0, 0, 0)) +
        proteus_imgui_gx2_texture_destroy(nullptr, 0) +
        (proteus_imgui_gx2_error(nullptr) ? 1 : 0);
}
