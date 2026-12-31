#include <proteus/input_profile_sdl2.h>
#include <proteus/file.h>

#include <cstdlib>

namespace {
constexpr uint64_t kMaximumProfileBytes = 1024u * 1024u;
}

extern "C" ProteusInputProfileResult proteus_sdl2_input_profile_load_file(
    const char* path, ProteusInputBinding* bindings, size_t binding_capacity,
    size_t* binding_count_out) {
    if (binding_count_out) *binding_count_out = 0;
    if (!path || !*path || !binding_count_out || (binding_capacity && !bindings))
        return PROTEUS_INPUT_PROFILE_ERROR;

    uint64_t file_size = 0;
    if (proteus_file_size(path, &file_size) != PROTEUS_FILE_OK)
        return PROTEUS_INPUT_PROFILE_ERROR;
    if (file_size == 0 || file_size > kMaximumProfileBytes)
        return PROTEUS_INPUT_PROFILE_INVALID;

    uint8_t* bytes = nullptr;
    size_t size = 0;
    if (proteus_file_read_all(path, &bytes, &size) != PROTEUS_FILE_OK)
        return PROTEUS_INPUT_PROFILE_ERROR;
    if (size > kMaximumProfileBytes) {
        proteus_file_free(bytes);
        return PROTEUS_INPUT_PROFILE_INVALID;
    }

    size_t required_count = 0;
    const auto inspect = proteus_input_profile_decode(
        reinterpret_cast<const char*>(bytes), size, nullptr, 0, &required_count);
    if (inspect != PROTEUS_INPUT_PROFILE_OK &&
        inspect != PROTEUS_INPUT_PROFILE_BUFFER_TOO_SMALL) {
        proteus_file_free(bytes);
        return inspect;
    }
    *binding_count_out = required_count;
    if (required_count > binding_capacity) {
        proteus_file_free(bytes);
        return PROTEUS_INPUT_PROFILE_BUFFER_TOO_SMALL;
    }
    const auto result = proteus_input_profile_decode(
        reinterpret_cast<const char*>(bytes), size, bindings, binding_capacity,
        binding_count_out);
    proteus_file_free(bytes);
    return result;
}

extern "C" ProteusInputProfileResult proteus_sdl2_input_profile_save_file(
    const char* path, const ProteusInputBinding* bindings, size_t binding_count) {
    if (!path || !*path) return PROTEUS_INPUT_PROFILE_ERROR;
    size_t required_size = 0;
    auto result = proteus_input_profile_encode(
        bindings, binding_count, nullptr, 0, &required_size);
    if (result != PROTEUS_INPUT_PROFILE_BUFFER_TOO_SMALL || required_size == 0 ||
        required_size - 1 > kMaximumProfileBytes)
        return result == PROTEUS_INPUT_PROFILE_INVALID ? result : PROTEUS_INPUT_PROFILE_ERROR;

    auto* text = static_cast<char*>(std::malloc(required_size));
    if (!text) return PROTEUS_INPUT_PROFILE_ERROR;
    result = proteus_input_profile_encode(bindings, binding_count, text, required_size,
        &required_size);
    if (result == PROTEUS_INPUT_PROFILE_OK &&
        proteus_file_write_all(path, text, required_size - 1) != PROTEUS_FILE_OK)
        result = PROTEUS_INPUT_PROFILE_ERROR;
    std::free(text);
    return result;
}
