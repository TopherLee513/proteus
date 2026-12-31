#include <proteus/input.h>

int main(void) {
    const ProteusInputBinding binding = {0};
    size_t required = 0;
    const ProteusInputProfileResult result = proteus_input_profile_encode(
        &binding, 1, 0, 0, &required);
    return result == PROTEUS_INPUT_PROFILE_INVALID ||
        result == PROTEUS_INPUT_PROFILE_BUFFER_TOO_SMALL ? 0 : 1;
}
