#include <proteus/input.h>

#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
constexpr size_t kMaxTextBytes = 1024u * 1024u;
constexpr size_t kMaxLineBytes = 255u;

bool whitespace(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' || c == '\f';
}

bool valid_binding(const ProteusInputBinding& binding) {
    ProteusInputEvent event{};
    event.type = PROTEUS_INPUT_KEY_DOWN;
    uint32_t action = 0;
    float value = 0.0f;
    return proteus_input_action_map_evaluate(&binding, 1, &event, &action, &value) !=
        PROTEUS_INPUT_MAP_ERROR;
}

bool parse_unsigned(const char* token, uint64_t maximum, uint64_t& value) {
    if (!token || !*token || *token == '-') return false;
    errno = 0;
    char* end = nullptr;
    const unsigned long long parsed = ::strtoull(token, &end, 10);
    if (errno || end == token || *end || parsed > maximum) return false;
    value = static_cast<uint64_t>(parsed);
    return true;
}

bool parse_signed(const char* token, int64_t minimum, int64_t maximum, int64_t& value) {
    if (!token || !*token) return false;
    errno = 0;
    char* end = nullptr;
    const long long parsed = ::strtoll(token, &end, 10);
    if (errno || end == token || *end || parsed < minimum || parsed > maximum) return false;
    value = static_cast<int64_t>(parsed);
    return true;
}

bool parse_row(char* line, ProteusInputBinding& binding) {
    char* tokens[8]{};
    size_t count = 0;
    char* cursor = line;
    while (*cursor) {
        while (whitespace(*cursor)) ++cursor;
        if (!*cursor || *cursor == '#') break;
        if (count == 8) return false;
        tokens[count++] = cursor;
        while (*cursor && !whitespace(*cursor) && *cursor != '#') ++cursor;
        if (*cursor == '#') {
            *cursor = '\0';
            break;
        }
        if (*cursor) *cursor++ = '\0';
    }
    if (count != 8) return false;

    uint64_t event_type, modifiers, action_id, flags;
    int64_t device_id, control, dead_zone_ppm, scale_ppm;
    if (!parse_unsigned(tokens[0], UINT32_MAX, event_type) ||
        !parse_signed(tokens[1], PROTEUS_INPUT_ANY_DEVICE, INT64_MAX, device_id) ||
        !parse_signed(tokens[2], PROTEUS_INPUT_ANY_CONTROL, INT32_MAX, control) ||
        !parse_unsigned(tokens[3], UINT32_MAX, modifiers) ||
        !parse_unsigned(tokens[4], UINT32_MAX, action_id) ||
        !parse_signed(tokens[5], 0, 999999, dead_zone_ppm) ||
        !parse_signed(tokens[6], -16000000, 16000000, scale_ppm) ||
        !parse_unsigned(tokens[7], UINT32_MAX, flags)) return false;

    binding.event_type = static_cast<uint32_t>(event_type);
    binding.device_id = device_id;
    binding.control = static_cast<int32_t>(control);
    binding.modifiers = static_cast<uint32_t>(modifiers);
    binding.action_id = static_cast<uint32_t>(action_id);
    binding.dead_zone = static_cast<float>(dead_zone_ppm) / 1000000.0f;
    binding.scale = static_cast<float>(scale_ppm) / 1000000.0f;
    binding.flags = static_cast<uint32_t>(flags);
    return valid_binding(binding);
}

bool each_line(const char* text, size_t text_size, size_t& position,
               char (&line)[kMaxLineBytes + 1]) {
    if (position >= text_size) return false;
    size_t length = 0;
    while (position < text_size && text[position] != '\n') {
        if (length == kMaxLineBytes) return false;
        line[length++] = text[position++];
    }
    if (position < text_size && text[position] == '\n') ++position;
    line[length] = '\0';
    return true;
}

bool parse_header(char* line) {
    char* cursor = line;
    while (whitespace(*cursor)) ++cursor;
    constexpr char header[] = "PROTEUS_INPUT_PROFILE 1";
    const size_t header_size = sizeof(header) - 1;
    if (std::strncmp(cursor, header, header_size) != 0) return false;
    cursor += header_size;
    while (whitespace(*cursor)) ++cursor;
    return *cursor == '\0' || *cursor == '#';
}

int format_binding(char* output, size_t capacity, const ProteusInputBinding& binding) {
    const auto dead_zone_ppm = static_cast<long long>(binding.dead_zone * 1000000.0);
    const double scaled = static_cast<double>(binding.scale) * 1000000.0;
    const auto scale_ppm = static_cast<long long>(scaled + (scaled < 0.0 ? -0.5 : 0.5));
    return ::snprintf(output, capacity, "%u %lld %d %u %u %lld %lld %u\n",
        binding.event_type, static_cast<long long>(binding.device_id), binding.control,
        binding.modifiers, binding.action_id, dead_zone_ppm, scale_ppm, binding.flags);
}
}

extern "C" ProteusInputProfileResult proteus_input_profile_decode(
    const char* text, size_t text_size, ProteusInputBinding* bindings,
    size_t binding_capacity, size_t* binding_count_out) {
    if (!text || !binding_count_out || (binding_capacity && !bindings))
        return PROTEUS_INPUT_PROFILE_ERROR;
    *binding_count_out = 0;
    if (text_size == 0 || text_size > kMaxTextBytes) return PROTEUS_INPUT_PROFILE_INVALID;
    if (std::memchr(text, '\0', text_size)) return PROTEUS_INPUT_PROFILE_INVALID;

    size_t position = 0;
    char line[kMaxLineBytes + 1];
    bool found_header = false;
    size_t count = 0;
    while (each_line(text, text_size, position, line)) {
        char* cursor = line;
        while (whitespace(*cursor)) ++cursor;
        if (!*cursor || *cursor == '#') continue;
        if (!found_header) {
            if (!parse_header(cursor)) return PROTEUS_INPUT_PROFILE_INVALID;
            found_header = true;
            continue;
        }
        ProteusInputBinding binding{};
        if (!parse_row(cursor, binding) || count == PROTEUS_INPUT_MAX_BINDINGS)
            return PROTEUS_INPUT_PROFILE_INVALID;
        if (count < binding_capacity) bindings[count] = binding;
        ++count;
    }
    if (position < text_size || !found_header) return PROTEUS_INPUT_PROFILE_INVALID;
    *binding_count_out = count;
    if (count > binding_capacity) return PROTEUS_INPUT_PROFILE_BUFFER_TOO_SMALL;
    return PROTEUS_INPUT_PROFILE_OK;
}

extern "C" ProteusInputProfileResult proteus_input_profile_encode(
    const ProteusInputBinding* bindings, size_t binding_count, char* text,
    size_t text_capacity, size_t* text_size_out) {
    if (!text_size_out || (binding_count && !bindings) ||
        binding_count > PROTEUS_INPUT_MAX_BINDINGS || (text_capacity && !text))
        return PROTEUS_INPUT_PROFILE_ERROR;
    *text_size_out = 0;
    size_t required = sizeof("PROTEUS_INPUT_PROFILE 1\n");
    char row[kMaxLineBytes + 1];
    for (size_t i = 0; i < binding_count; ++i) {
        if (!valid_binding(bindings[i])) return PROTEUS_INPUT_PROFILE_INVALID;
        const int length = format_binding(row, sizeof(row), bindings[i]);
        if (length < 0 || static_cast<size_t>(length) >= sizeof(row) ||
            required > kMaxTextBytes - static_cast<size_t>(length))
            return PROTEUS_INPUT_PROFILE_INVALID;
        required += static_cast<size_t>(length);
    }
    *text_size_out = required;
    if (!text || text_capacity < required) return PROTEUS_INPUT_PROFILE_BUFFER_TOO_SMALL;

    size_t offset = 0;
    constexpr char header[] = "PROTEUS_INPUT_PROFILE 1\n";
    std::memcpy(text, header, sizeof(header) - 1);
    offset = sizeof(header) - 1;
    for (size_t i = 0; i < binding_count; ++i) {
        const int length = format_binding(row, sizeof(row), bindings[i]);
        std::memcpy(text + offset, row, static_cast<size_t>(length));
        offset += static_cast<size_t>(length);
    }
    text[offset] = '\0';
    return PROTEUS_INPUT_PROFILE_OK;
}
