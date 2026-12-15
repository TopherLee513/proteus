#include <proteus/input.h>

#include <cmath>

namespace {

bool valid_binding(const ProteusInputBinding& binding) {
    return binding.event_type != PROTEUS_INPUT_NONE &&
        binding.event_type <= PROTEUS_INPUT_CONTROLLER_GYROSCOPE &&
        binding.device_id >= PROTEUS_INPUT_ANY_DEVICE &&
        binding.control >= PROTEUS_INPUT_ANY_CONTROL && binding.action_id != 0 &&
        std::isfinite(binding.dead_zone) && binding.dead_zone >= 0.0f && binding.dead_zone < 1.0f &&
        std::isfinite(binding.scale) && std::fabs(binding.scale) <= 16.0f &&
        (binding.flags & ~PROTEUS_INPUT_BINDING_INVERT) == 0 &&
        (binding.event_type == PROTEUS_INPUT_CONTROLLER_AXIS || binding.dead_zone == 0.0f) &&
        (binding.event_type == PROTEUS_INPUT_CONTROLLER_AXIS ||
            (binding.flags & PROTEUS_INPUT_BINDING_INVERT) == 0);
}

bool is_down_event(uint32_t type) {
    return type == PROTEUS_INPUT_KEY_DOWN || type == PROTEUS_INPUT_MOUSE_BUTTON_DOWN ||
        type == PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN || type == PROTEUS_INPUT_TOUCH_DOWN;
}

bool is_up_event(uint32_t type) {
    return type == PROTEUS_INPUT_KEY_UP || type == PROTEUS_INPUT_MOUSE_BUTTON_UP ||
        type == PROTEUS_INPUT_CONTROLLER_BUTTON_UP || type == PROTEUS_INPUT_TOUCH_UP;
}

} // namespace

extern "C" ProteusInputMapResult proteus_input_action_map_evaluate(
    const ProteusInputBinding* bindings, size_t binding_count,
    const ProteusInputEvent* event, uint32_t* action_id_out, float* value_out) {
    if (!event || !action_id_out || !value_out || (binding_count && !bindings) ||
        binding_count > PROTEUS_INPUT_MAX_BINDINGS ||
        event->type > PROTEUS_INPUT_CONTROLLER_GYROSCOPE) {
        return PROTEUS_INPUT_MAP_ERROR;
    }
    *action_id_out = 0;
    *value_out = 0.0f;
    if (event->type == PROTEUS_INPUT_NONE) return PROTEUS_INPUT_MAP_NO_MATCH;
    if (event->type == PROTEUS_INPUT_CONTROLLER_AXIS &&
        (!std::isfinite(event->value) || event->value < -1.0f || event->value > 1.0f)) {
        return PROTEUS_INPUT_MAP_ERROR;
    }

    for (size_t i = 0; i < binding_count; ++i)
        if (!valid_binding(bindings[i])) return PROTEUS_INPUT_MAP_ERROR;

    for (size_t i = 0; i < binding_count; ++i) {
        const auto& binding = bindings[i];
        if (binding.event_type != event->type ||
            (binding.device_id != PROTEUS_INPUT_ANY_DEVICE && binding.device_id != event->device_id) ||
            (binding.control != PROTEUS_INPUT_ANY_CONTROL && binding.control != event->control) ||
            binding.modifiers != event->modifiers) {
            continue;
        }

        float value = is_down_event(event->type) ? 1.0f
            : is_up_event(event->type) ? 0.0f : event->value;
        if (!std::isfinite(value)) return PROTEUS_INPUT_MAP_ERROR;
        if (event->type == PROTEUS_INPUT_CONTROLLER_AXIS) {
            const float magnitude = std::fabs(value);
            if (magnitude <= binding.dead_zone) continue;
            const float sign = value < 0.0f ? -1.0f : 1.0f;
            value = sign * (magnitude - binding.dead_zone) / (1.0f - binding.dead_zone);
            if (binding.flags & PROTEUS_INPUT_BINDING_INVERT) value = -value;
        }
        value *= binding.scale;
        *action_id_out = binding.action_id;
        *value_out = value;
        return PROTEUS_INPUT_MAP_MATCH;
    }
    return PROTEUS_INPUT_MAP_NO_MATCH;
}
