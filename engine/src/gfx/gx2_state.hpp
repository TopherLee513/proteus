#ifndef PROTEUS_GFX_GX2_STATE_HPP
#define PROTEUS_GFX_GX2_STATE_HPP

#include <algorithm>
#include <cmath>

namespace proteus::gfx::gx2 {

inline bool normalize_clear_rgba(const float *input, float output[4]) noexcept {
    if (!input || !output) return false;
    for (unsigned i = 0; i < 4; ++i) {
        if (!std::isfinite(input[i])) return false;
        output[i] = std::clamp(input[i], 0.0f, 1.0f);
    }
    return true;
}

constexpr bool is_render_target_feedback(const void *active_target_view,
                                         const void *sampled_view) noexcept {
    return active_target_view && active_target_view == sampled_view;
}

constexpr bool can_begin_wiiu_frame(bool frame_open, bool display_open,
                                   bool render_target_active) noexcept {
    return !frame_open && !display_open && !render_target_active;
}

constexpr bool can_begin_wiiu_display(bool frame_open, bool display_open,
                                     bool render_target_active) noexcept {
    return frame_open && !display_open && !render_target_active;
}

constexpr bool can_begin_render_target(bool frame_open, bool display_open,
                                       bool render_target_active) noexcept {
    return !frame_open && !display_open && !render_target_active;
}

} // namespace proteus::gfx::gx2

#endif
