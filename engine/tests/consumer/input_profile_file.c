#include <proteus/input_profile_sdl2.h>

int main(void) {
    size_t count = 0;
    return proteus_sdl2_input_profile_load_file(0, 0, 0, &count) ==
        PROTEUS_INPUT_PROFILE_ERROR ? 0 : 1;
}
