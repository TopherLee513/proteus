#include <proteus/debug_protocol.h>

#include <json/json.h>

#include <algorithm>
#include <cstring>
#include <memory>
#include <string>

namespace {

template<std::size_t Capacity>
bool bounded_string(const char (&value)[Capacity], std::size_t& size) {
    const void* end = std::memchr(value, '\0', Capacity);
    if (!end) return false;
    size = static_cast<const char*>(end) - value;
    return true;
}

template<std::size_t Capacity>
bool copy_string(const Json::Value& value, char (&output)[Capacity]) {
    if (!value.isString()) return false;
    const auto text = value.asString();
    if (text.size() >= Capacity || text.find('\0') != std::string::npos) return false;
    std::memcpy(output, text.data(), text.size());
    output[text.size()] = '\0';
    return true;
}

ProteusDebugProtocolResult parse_json(const uint8_t* payload, uint32_t size,
                                      Json::Value& root) {
    if (!payload || size == 0 || size > PROTEUS_DEBUG_MAX_MESSAGE_SIZE)
        return PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT;
    if (std::memchr(payload, '\0', size)) return PROTEUS_DEBUG_PROTOCOL_INVALID_JSON;
    Json::CharReaderBuilder builder;
    builder["allowComments"] = false;
    builder["collectComments"] = false;
    builder["failIfExtra"] = true;
    builder["rejectDupKeys"] = true;
    std::string error;
    const char* begin = reinterpret_cast<const char*>(payload);
    std::unique_ptr<Json::CharReader> reader(builder.newCharReader());
    if (!reader || !reader->parse(begin, begin + size, &root, &error))
        return PROTEUS_DEBUG_PROTOCOL_INVALID_JSON;
    return PROTEUS_DEBUG_PROTOCOL_OK;
}

bool has_exact_members(const Json::Value& root,
                       std::initializer_list<const char*> expected) {
    if (!root.isObject() || root.size() != expected.size()) return false;
    for (const char* member : expected)
        if (!root.isMember(member)) return false;
    return true;
}

ProteusDebugProtocolResult write_json(const Json::Value& root, uint8_t* output,
                                      uint32_t capacity, uint32_t* written) {
    if (!output || !written) return PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT;
    Json::StreamWriterBuilder builder;
    builder["indentation"] = "";
    builder["commentStyle"] = "None";
    const std::string json = Json::writeString(builder, root);
    if (json.empty() || json.size() > PROTEUS_DEBUG_MAX_MESSAGE_SIZE)
        return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    if (json.size() > capacity) {
        *written = static_cast<uint32_t>(json.size());
        return PROTEUS_DEBUG_PROTOCOL_BUFFER_TOO_SMALL;
    }
    std::memcpy(output, json.data(), json.size());
    *written = static_cast<uint32_t>(json.size());
    return PROTEUS_DEBUG_PROTOCOL_OK;
}

bool same_token(const char* actual, const char* expected) {
    if (!actual || !expected) return false;
    const std::size_t actual_size = std::strlen(actual);
    const std::size_t expected_size = std::strlen(expected);
    if (actual_size < PROTEUS_DEBUG_PAIRING_TOKEN_MIN || actual_size > 128 ||
        expected_size < PROTEUS_DEBUG_PAIRING_TOKEN_MIN || expected_size > 128) return false;
    unsigned difference = static_cast<unsigned>(actual_size ^ expected_size);
    for (std::size_t index = 0; index < 128; ++index) {
        const unsigned char lhs = index < actual_size
            ? static_cast<unsigned char>(actual[index]) : 0;
        const unsigned char rhs = index < expected_size
            ? static_cast<unsigned char>(expected[index]) : 0;
        difference |= static_cast<unsigned>(lhs ^ rhs);
    }
    return difference == 0;
}

} // namespace

extern "C" {

ProteusDebugProtocolResult proteus_debug_encode_hello(
    const ProteusDebugHello* hello, uint8_t* output, uint32_t capacity,
    uint32_t* written) {
    if (!hello || !output || !written) return PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT;
    std::size_t platform_size = 0, build_size = 0, sdk_size = 0, token_size = 0;
    if (!bounded_string(hello->platform, platform_size) ||
        !bounded_string(hello->build_id, build_size) ||
        !bounded_string(hello->sdk_id, sdk_size) ||
        !bounded_string(hello->pairing_token, token_size) ||
        hello->minimum_version == 0 || hello->minimum_version > hello->maximum_version ||
        platform_size == 0 || build_size == 0 || sdk_size == 0 ||
        token_size < PROTEUS_DEBUG_PAIRING_TOKEN_MIN || token_size > 128)
        return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;

    Json::Value root(Json::objectValue);
    root["kind"] = "hello";
    root["minimum_version"] = hello->minimum_version;
    root["maximum_version"] = hello->maximum_version;
    root["platform"] = hello->platform;
    root["build_id"] = hello->build_id;
    root["sdk_id"] = hello->sdk_id;
    root["pairing_token"] = hello->pairing_token;
    return write_json(root, output, capacity, written);
}

ProteusDebugProtocolResult proteus_debug_decode_hello(
    const uint8_t* payload, uint32_t payload_size, ProteusDebugHello* hello) {
    if (!hello) return PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT;
    Json::Value root;
    const auto parsed = parse_json(payload, payload_size, root);
    if (parsed != PROTEUS_DEBUG_PROTOCOL_OK) return parsed;
    if (!has_exact_members(root, {"kind", "minimum_version", "maximum_version",
                                  "platform", "build_id", "sdk_id", "pairing_token"}) ||
        !root["kind"].isString() || root["kind"].asString() != "hello" ||
        !root["minimum_version"].isUInt() || !root["maximum_version"].isUInt())
        return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    const auto minimum = root["minimum_version"].asUInt();
    const auto maximum = root["maximum_version"].asUInt();
    if (minimum == 0 || minimum > UINT16_MAX || maximum > UINT16_MAX || minimum > maximum)
        return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    ProteusDebugHello decoded{};
    decoded.minimum_version = static_cast<uint16_t>(minimum);
    decoded.maximum_version = static_cast<uint16_t>(maximum);
    if (!copy_string(root["platform"], decoded.platform) ||
        !copy_string(root["build_id"], decoded.build_id) ||
        !copy_string(root["sdk_id"], decoded.sdk_id) ||
        !copy_string(root["pairing_token"], decoded.pairing_token))
        return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    std::size_t platform_size = 0, build_size = 0, sdk_size = 0, token_size = 0;
    if (!bounded_string(decoded.platform, platform_size) || platform_size == 0 ||
        !bounded_string(decoded.build_id, build_size) || build_size == 0 ||
        !bounded_string(decoded.sdk_id, sdk_size) || sdk_size == 0 ||
        !bounded_string(decoded.pairing_token, token_size) ||
        token_size < PROTEUS_DEBUG_PAIRING_TOKEN_MIN)
        return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    *hello = decoded;
    return PROTEUS_DEBUG_PROTOCOL_OK;
}

ProteusDebugProtocolResult proteus_debug_negotiate(
    const ProteusDebugHello* hello, const char* expected_pairing_token,
    uint16_t host_version, uint32_t session_id, ProteusDebugWelcome* welcome) {
    if (!hello || !expected_pairing_token || !welcome || host_version == 0)
        return PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT;
    std::size_t platform_size = 0, build_size = 0, sdk_size = 0, token_size = 0;
    if (!bounded_string(hello->platform, platform_size) || platform_size == 0 ||
        !bounded_string(hello->build_id, build_size) || build_size == 0 ||
        !bounded_string(hello->sdk_id, sdk_size) || sdk_size == 0 ||
        !bounded_string(hello->pairing_token, token_size) ||
        token_size < PROTEUS_DEBUG_PAIRING_TOKEN_MIN || token_size > 128 ||
        hello->minimum_version == 0 || hello->minimum_version > hello->maximum_version)
        return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    ProteusDebugWelcome response{};
    if (host_version < hello->minimum_version || host_version > hello->maximum_version) {
        std::strncpy(response.reason, "no common debug protocol version", sizeof(response.reason) - 1);
    } else if (!same_token(hello->pairing_token, expected_pairing_token)) {
        std::strncpy(response.reason, "pairing token mismatch", sizeof(response.reason) - 1);
    } else if (session_id == 0) {
        return PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT;
    } else {
        response.accepted = 1;
        response.protocol_version = host_version;
        response.session_id = session_id;
    }
    *welcome = response;
    return PROTEUS_DEBUG_PROTOCOL_OK;
}

ProteusDebugProtocolResult proteus_debug_encode_welcome(
    const ProteusDebugWelcome* welcome, uint8_t* output, uint32_t capacity,
    uint32_t* written) {
    if (!welcome || !output || !written || welcome->accepted > 1 ||
        (welcome->accepted && (!welcome->protocol_version || !welcome->session_id)))
        return PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT;
    std::size_t reason_size = 0;
    if (!bounded_string(welcome->reason, reason_size))
        return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    if (!welcome->accepted && reason_size == 0)
        return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    Json::Value root(Json::objectValue);
    root["kind"] = "welcome";
    root["accepted"] = welcome->accepted != 0;
    root["protocol_version"] = welcome->protocol_version;
    root["session_id"] = welcome->session_id;
    root["reason"] = welcome->reason;
    return write_json(root, output, capacity, written);
}

ProteusDebugProtocolResult proteus_debug_decode_welcome(
    const uint8_t* payload, uint32_t payload_size, ProteusDebugWelcome* welcome) {
    if (!welcome) return PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT;
    Json::Value root;
    const auto parsed = parse_json(payload, payload_size, root);
    if (parsed != PROTEUS_DEBUG_PROTOCOL_OK) return parsed;
    if (!has_exact_members(root, {"kind", "accepted", "protocol_version", "session_id", "reason"}) ||
        !root["kind"].isString() || root["kind"].asString() != "welcome" ||
        !root["accepted"].isBool() || !root["protocol_version"].isUInt() ||
        !root["session_id"].isUInt()) return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    const auto version = root["protocol_version"].asUInt();
    if (version > UINT16_MAX) return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    ProteusDebugWelcome decoded{};
    decoded.accepted = root["accepted"].asBool() ? 1 : 0;
    decoded.protocol_version = static_cast<uint16_t>(version);
    decoded.session_id = root["session_id"].asUInt();
    if (!copy_string(root["reason"], decoded.reason) ||
        (decoded.accepted && (!decoded.protocol_version || !decoded.session_id)) ||
        (!decoded.accepted && decoded.reason[0] == '\0'))
        return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    *welcome = decoded;
    return PROTEUS_DEBUG_PROTOCOL_OK;
}

} // extern "C"
