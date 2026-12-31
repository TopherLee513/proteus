#include <proteus/input.h>

#include <stdio.h>
#include <string.h>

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
    size_t encoded_size = 0;
    if (proteus_input_profile_encode(&binding, 1, NULL, 0, &encoded_size) !=
            PROTEUS_INPUT_PROFILE_BUFFER_TOO_SMALL || encoded_size == 0) {
        fputs("C input profile size query failed\n", stderr);
        return 2;
    }
    char profile[256];
    if (proteus_input_profile_encode(&binding, 1, profile, sizeof(profile), &encoded_size) !=
        PROTEUS_INPUT_PROFILE_OK) {
        fputs("C input profile encoding failed\n", stderr);
        return 3;
    }
    ProteusInputBinding decoded[1] = {{0}};
    size_t decoded_count = 0;
    if (proteus_input_profile_decode(profile, strlen(profile), decoded, 1, &decoded_count) !=
            PROTEUS_INPUT_PROFILE_OK || decoded_count != 1 ||
        decoded[0].event_type != binding.event_type || decoded[0].device_id != binding.device_id ||
        decoded[0].control != binding.control || decoded[0].action_id != binding.action_id ||
        decoded[0].scale != binding.scale) {
        fputs("C input profile round trip failed\n", stderr);
        return 4;
    }
    decoded_count = 0;
    if (proteus_input_profile_decode(profile, strlen(profile), NULL, 0, &decoded_count) !=
            PROTEUS_INPUT_PROFILE_BUFFER_TOO_SMALL || decoded_count != 1) {
        fputs("C input profile capacity reporting failed\n", stderr);
        return 5;
    }
    if (proteus_input_profile_decode("PROTEUS_INPUT_PROFILE 2\n", 24, decoded, 1,
            &decoded_count) != PROTEUS_INPUT_PROFILE_INVALID) {
        fputs("C input profile accepted an unknown version\n", stderr);
        return 6;
    }
    const char invalid_binding_profile[] =
        "PROTEUS_INPUT_PROFILE 1\n0 -1 0 0 7 0 1000000 0\n";
    if (proteus_input_profile_decode(invalid_binding_profile,
            sizeof(invalid_binding_profile) - 1, decoded, 1, &decoded_count) !=
            PROTEUS_INPUT_PROFILE_INVALID) {
        fputs("C input profile accepted an invalid binding\n", stderr);
        return 7;
    }
    return 0;
}
