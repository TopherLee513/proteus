#ifndef PROTEUS_GFX_RSX_STATE_HPP
#define PROTEUS_GFX_RSX_STATE_HPP

namespace proteus::gfx::rsx {

constexpr bool is_render_target_feedback(const void *active_target_view,
                                         const void *sampled_view) noexcept {
    return active_target_view && active_target_view == sampled_view;
}

} // namespace proteus::gfx::rsx

#endif
