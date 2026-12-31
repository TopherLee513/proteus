#include <proteus/file.h>
#include <proteus/input_profile_sdl2.h>

#include <cstdio>
#include <stdexcept>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
}

int main() {
    const char* path = PROTEUS_INPUT_PROFILE_TEST_PATH;
    std::remove(path);
    ProteusInputBinding original{};
    original.event_type = PROTEUS_INPUT_KEY_DOWN;
    original.device_id = PROTEUS_INPUT_ANY_DEVICE;
    original.control = 44;
    original.modifiers = 2;
    original.action_id = 17;
    original.scale = 1.0f;
    require(proteus_sdl2_input_profile_save_file(path, &original, 1) ==
            PROTEUS_INPUT_PROFILE_OK,
        "SDL input profile save failed");

    ProteusInputBinding loaded{};
    size_t count = 0;
    require(proteus_sdl2_input_profile_load_file(path, &loaded, 1, &count) ==
            PROTEUS_INPUT_PROFILE_OK && count == 1 &&
            loaded.event_type == original.event_type && loaded.control == original.control &&
            loaded.action_id == original.action_id && loaded.modifiers == original.modifiers,
        "SDL input profile round trip failed");
    count = 0;
    require(proteus_sdl2_input_profile_load_file(path, nullptr, 0, &count) ==
            PROTEUS_INPUT_PROFILE_BUFFER_TOO_SMALL && count == 1,
        "SDL input profile did not report required capacity");

    constexpr char malformed[] = "PROTEUS_INPUT_PROFILE 2\n";
    require(proteus_file_write_all(path, malformed, sizeof(malformed) - 1) == PROTEUS_FILE_OK,
        "could not write malformed profile fixture");
    count = 99;
    require(proteus_sdl2_input_profile_load_file(path, &loaded, 1, &count) ==
            PROTEUS_INPUT_PROFILE_INVALID && count == 0,
        "SDL input profile accepted malformed content");
    std::remove(path);
    return 0;
}
