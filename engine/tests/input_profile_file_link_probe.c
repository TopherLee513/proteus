#include <proteus/input_profile_sdl2.h>

int main(void) {
    size_t count = 0;
    const ProteusInputProfileResult load =
        proteus_sdl2_input_profile_load_file(0, 0, 0, &count);
    const ProteusInputProfileResult save =
        proteus_sdl2_input_profile_save_file(0, 0, 0);
    return load == PROTEUS_INPUT_PROFILE_ERROR &&
        save == PROTEUS_INPUT_PROFILE_ERROR ? 0 : 1;
}
