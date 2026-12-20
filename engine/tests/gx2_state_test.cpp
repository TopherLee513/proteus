#include "../src/gfx/gx2_state.hpp"

#include <cstdlib>
#include <limits>

int main() {
    using namespace proteus::gfx::gx2;
    float clear_input[4] = {-0.25f, 0.25f, 1.5f, 1.0f};
    float clear_output[4] = {};
    if (!normalize_clear_rgba(clear_input, clear_output) ||
        clear_output[0] != 0.0f || clear_output[1] != 0.25f ||
        clear_output[2] != 1.0f || clear_output[3] != 1.0f) return EXIT_FAILURE;
    clear_input[2] = std::numeric_limits<float>::quiet_NaN();
    if (normalize_clear_rgba(clear_input, clear_output) ||
        normalize_clear_rgba(nullptr, clear_output) ||
        normalize_clear_rgba(clear_input, nullptr)) return EXIT_FAILURE;
    if (!can_begin_wiiu_frame(false, false, false) ||
        can_begin_wiiu_frame(true, false, false) ||
        can_begin_wiiu_frame(false, true, false) ||
        can_begin_wiiu_frame(false, false, true)) return EXIT_FAILURE;
    if (!can_begin_wiiu_display(true, false, false) ||
        can_begin_wiiu_display(false, false, false) ||
        can_begin_wiiu_display(true, true, false) ||
        can_begin_wiiu_display(true, false, true)) return EXIT_FAILURE;
    if (!can_begin_render_target(false, false, false) ||
        can_begin_render_target(true, false, false) ||
        can_begin_render_target(false, true, false) ||
        can_begin_render_target(false, false, true)) return EXIT_FAILURE;
    int active_view = 0;
    int separate_view = 0;
    if (!is_render_target_feedback(&active_view, &active_view) ||
        is_render_target_feedback(&active_view, &separate_view) ||
        is_render_target_feedback(nullptr, &active_view) ||
        is_render_target_feedback(&active_view, nullptr)) return EXIT_FAILURE;
    return EXIT_SUCCESS;
}
