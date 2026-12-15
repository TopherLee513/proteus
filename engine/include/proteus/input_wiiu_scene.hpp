#pragma once

#include <proteus/input_wiiu.h>
#include <proteus/scene.hpp>

namespace proteus {

/** Translate portable VPAD samples into SceneTree input.
 *
 * GamePad buttons default to the primary display so they can control the
 * running game; calibrated touch defaults to the Wii U GamePad viewport.
 * Callers may select another target for either source. Custom action bindings
 * use PROTEUS_WIIU_BUTTON_* values as `control` IDs and override the built-in
 * A/B/D-pad actions when they match a button event.
 */
class WiiUSceneInputRouter {
public:
    bool dispatch(const ProteusWiiUInputState& sample, SceneTree& scene,
                  Vector2 button_viewport_size, Vector2 touch_viewport_size,
                  const ProteusInputBinding* bindings = nullptr,
                  std::size_t binding_count = 0,
                  SceneDisplayTarget button_display = SceneDisplayTarget::Primary,
                  SceneDisplayTarget touch_display = SceneDisplayTarget::WiiUGamePad);
    void reset() { touch_was_active_ = false; }

private:
    bool touch_was_active_ = false;
};

} // namespace proteus
