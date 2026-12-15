#include <proteus/input.h>

#include <stdio.h>

int main(void) {
    ProteusInputBinding binding = {0};
    binding.event_type = PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN;
    binding.device_id = PROTEUS_INPUT_ANY_DEVICE;
    binding.control = 0;
    binding.modifiers = 0;
    binding.action_id = 7;
    binding.scale = 1.0f;

    ProteusInputEvent event = {0};
    event.type = PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN;
    event.device_id = 17;
    event.control = 0;

    uint32_t action = 0;
    float value = 0.0f;
    const ProteusInputMapResult result = proteus_input_action_map_evaluate(
        &binding, 1, &event, &action, &value);
    if (result != PROTEUS_INPUT_MAP_MATCH || action != 7 || value != 1.0f) {
        fputs("C input action-map ABI check failed\n", stderr);
        return 1;
    }
    return 0;
}
