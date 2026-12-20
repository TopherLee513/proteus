#include "../src/gfx/rsx_matrix.hpp"
#include "../src/gfx/rsx_state.hpp"

#include <cassert>
#include <limits>

int main() {
    float identity[16] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1
    };
    assert(proteus::gfx::rsx::valid_column_major_mvp(identity));
    assert(!proteus::gfx::rsx::valid_column_major_mvp(nullptr));
    identity[7] = std::numeric_limits<float>::quiet_NaN();
    assert(!proteus::gfx::rsx::valid_column_major_mvp(identity));
    identity[7] = std::numeric_limits<float>::infinity();
    assert(!proteus::gfx::rsx::valid_column_major_mvp(identity));
    int active_view = 0;
    int separate_view = 0;
    assert(proteus::gfx::rsx::is_render_target_feedback(&active_view, &active_view));
    assert(!proteus::gfx::rsx::is_render_target_feedback(&active_view, &separate_view));
    assert(!proteus::gfx::rsx::is_render_target_feedback(nullptr, &active_view));
    assert(!proteus::gfx::rsx::is_render_target_feedback(&active_view, nullptr));
}
