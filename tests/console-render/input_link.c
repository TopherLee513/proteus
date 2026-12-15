#include <proteus/input.h>

int main(void) {
    ProteusInputBinding binding = {0};
    binding.event_type = PROTEUS_INPUT_KEY_DOWN;
    binding.device_id = PROTEUS_INPUT_ANY_DEVICE;
    binding.control = 17;
    binding.action_id = PROTEUS_ACTION_ACCEPT;
    binding.scale = 1.0f;
    ProteusInputEvent event = {0};
    event.type = PROTEUS_INPUT_KEY_DOWN;
    event.control = 17;
    uint32_t action = 0;
    float value = 0.0f;
    return proteus_input_action_map_evaluate(&binding, 1, &event, &action, &value) ==
            PROTEUS_INPUT_MAP_MATCH && action == PROTEUS_ACTION_ACCEPT && value == 1.0f
        ? 0 : 1;
}
