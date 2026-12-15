#include <proteus/input.h>

#include <cmath>
#include <cstdio>
#include <stdexcept>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
}

int main() {
    try {
        uint32_t action = 0;
        float value = 0;
        ProteusInputEvent event{};
        ProteusInputBinding key{};
        key.event_type = PROTEUS_INPUT_KEY_DOWN;
        key.device_id = PROTEUS_INPUT_ANY_DEVICE;
        key.control = 44;
        key.modifiers = 3;
        key.action_id = 1001;
        key.scale = 1.0f;
        require(proteus_input_action_map_evaluate(&key, 1, nullptr, &action, &value) ==
                PROTEUS_INPUT_MAP_ERROR,
            "Null event was accepted");

        event.type = PROTEUS_INPUT_KEY_DOWN;
        event.control = 44;
        event.modifiers = 3;
        require(proteus_input_action_map_evaluate(&key, 1, &event, &action, &value) ==
                PROTEUS_INPUT_MAP_MATCH && action == 1001 && value == 1.0f,
            "Keyboard binding did not match its control and modifier chord");
        event.modifiers = 1;
        require(proteus_input_action_map_evaluate(&key, 1, &event, &action, &value) ==
                PROTEUS_INPUT_MAP_NO_MATCH,
            "Keyboard binding ignored its exact modifier chord");
        event.modifiers = 3;
        event.control = 45;
        require(proteus_input_action_map_evaluate(&key, 1, &event, &action, &value) ==
                PROTEUS_INPUT_MAP_NO_MATCH,
            "Keyboard binding matched a different key");

        ProteusInputBinding axis{};
        axis.event_type = PROTEUS_INPUT_CONTROLLER_AXIS;
        axis.device_id = 9;
        axis.control = 1;
        axis.action_id = 2002;
        axis.dead_zone = 0.2f;
        axis.scale = 2.0f;
        axis.flags = PROTEUS_INPUT_BINDING_INVERT;
        event = {};
        event.type = PROTEUS_INPUT_CONTROLLER_AXIS;
        event.device_id = 9;
        event.control = 1;
        event.value = 0.5f;
        require(proteus_input_action_map_evaluate(&axis, 1, &event, &action, &value) ==
                PROTEUS_INPUT_MAP_MATCH && action == 2002 && std::fabs(value + 0.75f) < 0.0001f,
            "Axis dead-zone, scale, or invert transform was incorrect");
        event.value = 0.1f;
        require(proteus_input_action_map_evaluate(&axis, 1, &event, &action, &value) ==
                PROTEUS_INPUT_MAP_NO_MATCH && action == 0 && value == 0.0f,
            "Axis dead-zone emitted an action");
        event.device_id = 10;
        event.value = 0.5f;
        require(proteus_input_action_map_evaluate(&axis, 1, &event, &action, &value) ==
                PROTEUS_INPUT_MAP_NO_MATCH,
            "Device-specific axis binding matched another device");

        ProteusInputBinding release = key;
        release.event_type = PROTEUS_INPUT_KEY_UP;
        event = {};
        event.type = PROTEUS_INPUT_KEY_UP;
        event.control = 44;
        event.modifiers = 3;
        require(proteus_input_action_map_evaluate(&release, 1, &event, &action, &value) ==
                PROTEUS_INPUT_MAP_MATCH && action == 1001 && value == 0.0f,
            "Key release did not resolve to a zero-valued action");

        ProteusInputBinding invalid = axis;
        invalid.dead_zone = 1.0f;
        require(proteus_input_action_map_evaluate(&invalid, 1, &event, &action, &value) ==
                PROTEUS_INPUT_MAP_ERROR,
            "Invalid binding configuration was accepted");
        event.type = PROTEUS_INPUT_CONTROLLER_AXIS;
        event.device_id = 9;
        event.control = 1;
        event.modifiers = 0;
        event.device_id = 10;
        event.value = 1.5f;
        require(proteus_input_action_map_evaluate(&axis, 1, &event, &action, &value) ==
                PROTEUS_INPUT_MAP_ERROR,
            "Out-of-range normalized axis value was accepted");
        require(proteus_input_action_map_evaluate(nullptr, PROTEUS_INPUT_MAX_BINDINGS + 1u,
                    &event, &action, &value) == PROTEUS_INPUT_MAP_ERROR,
            "Oversized binding array was accepted");
        std::puts("Proteus input action map checks passed");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
