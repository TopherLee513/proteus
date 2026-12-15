#include <proteus/input_wiiu_scene.hpp>

#include <cmath>

namespace proteus {
namespace {

struct ButtonAction {
    uint32_t button;
    uint32_t action;
};

constexpr ButtonAction kDefaultActions[] = {
    {PROTEUS_WIIU_BUTTON_UP, PROTEUS_ACTION_UP},
    {PROTEUS_WIIU_BUTTON_DOWN, PROTEUS_ACTION_DOWN},
    {PROTEUS_WIIU_BUTTON_LEFT, PROTEUS_ACTION_LEFT},
    {PROTEUS_WIIU_BUTTON_RIGHT, PROTEUS_ACTION_RIGHT},
    {PROTEUS_WIIU_BUTTON_A, PROTEUS_ACTION_ACCEPT},
    {PROTEUS_WIIU_BUTTON_B, PROTEUS_ACTION_CANCEL},
};

bool valid_display(SceneDisplayTarget display) {
    return display == SceneDisplayTarget::Primary || display == SceneDisplayTarget::WiiUGamePad;
}

uint32_t default_action(uint32_t button) {
    for (const auto& mapping : kDefaultActions)
        if (mapping.button == button) return mapping.action;
    return PROTEUS_ACTION_NONE;
}

} // namespace

bool WiiUSceneInputRouter::dispatch(const ProteusWiiUInputState& sample, SceneTree& scene,
                                    Vector2 button_viewport_size, Vector2 touch_viewport_size,
                                    const ProteusInputBinding* bindings,
                                    std::size_t binding_count,
                                    SceneDisplayTarget button_display,
                                    SceneDisplayTarget touch_display) {
    if (!valid_display(button_display) || !valid_display(touch_display) ||
        (binding_count != 0 && !bindings) ||
        !std::isfinite(button_viewport_size.x) || !std::isfinite(button_viewport_size.y) ||
        !std::isfinite(touch_viewport_size.x) || !std::isfinite(touch_viewport_size.y) ||
        button_viewport_size.x <= 0 || button_viewport_size.y <= 0 ||
        touch_viewport_size.x <= 0 || touch_viewport_size.y <= 0)
        return false;

    bool handled = false;
    constexpr uint32_t buttons[] = {
        PROTEUS_WIIU_BUTTON_UP, PROTEUS_WIIU_BUTTON_DOWN,
        PROTEUS_WIIU_BUTTON_LEFT, PROTEUS_WIIU_BUTTON_RIGHT,
        PROTEUS_WIIU_BUTTON_A, PROTEUS_WIIU_BUTTON_B,
        PROTEUS_WIIU_BUTTON_X, PROTEUS_WIIU_BUTTON_Y,
        PROTEUS_WIIU_BUTTON_ZL, PROTEUS_WIIU_BUTTON_ZR,
        PROTEUS_WIIU_BUTTON_L, PROTEUS_WIIU_BUTTON_R,
        PROTEUS_WIIU_BUTTON_PLUS, PROTEUS_WIIU_BUTTON_MINUS,
        PROTEUS_WIIU_BUTTON_HOME, PROTEUS_WIIU_BUTTON_STICK_LEFT,
        PROTEUS_WIIU_BUTTON_STICK_RIGHT,
    };
    for (const uint32_t button : buttons) {
        if (!(sample.buttons_pressed & button)) continue;
        ProteusInputEvent event{};
        event.type = PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN;
        event.device_id = 0;
        event.control = static_cast<int32_t>(button);
        event.value = 1.0f;
        event.action = default_action(button);
        if (binding_count) {
            uint32_t mapped_action = PROTEUS_ACTION_NONE;
            float mapped_value = 0.0f;
            const auto result = proteus_input_action_map_evaluate(
                bindings, binding_count, &event, &mapped_action, &mapped_value);
            if (result == PROTEUS_INPUT_MAP_ERROR) return false;
            if (result == PROTEUS_INPUT_MAP_MATCH) {
                event.action = mapped_action;
                event.value = mapped_value;
            }
        }
        handled = scene.dispatch_input_for_display(event, button_viewport_size,
                                                  button_display) || handled;
    }

    const bool valid_touch = sample.touch_active &&
        !(sample.touch_validity & 0x3u) && sample.touch_x < 854u && sample.touch_y < 480u;
    if (valid_touch && !touch_was_active_) {
        ProteusInputEvent event{};
        event.type = PROTEUS_INPUT_TOUCH_DOWN;
        event.device_id = 0;
        event.contact_id = 0;
        event.x = static_cast<float>(sample.touch_x) / 854.0f;
        event.y = static_cast<float>(sample.touch_y) / 480.0f;
        handled = scene.dispatch_input_for_display(event, touch_viewport_size,
                                                  touch_display) || handled;
    }
    if (!sample.touch_active) touch_was_active_ = false;
    else if (valid_touch) touch_was_active_ = true;
    return handled;
}

} // namespace proteus
