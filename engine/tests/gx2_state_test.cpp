#include "../src/gfx/gx2_state.hpp"

#include <cstdlib>

int main() {
    using namespace proteus::gfx::gx2;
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
