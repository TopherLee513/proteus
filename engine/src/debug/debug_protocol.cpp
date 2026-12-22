#include <proteus/debug_protocol.h>
#include <proteus/net.h>

#include <json/json.h>

#include <algorithm>
#include <array>
#include <cstring>
#include <memory>
#include <new>
#include <string>

struct ProteusDebugClient {
    ProteusNetSocket* socket = nullptr;
    uint32_t next_sequence = 2;
    bool accepted = false;
};

struct ProteusDebugSession {
    ProteusNetSocket* socket = nullptr;
    uint32_t next_sequence = 2;
    bool active = false;
    ProteusDebugIdentity identity{};
};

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

bool read_u32(const Json::Value& value, uint32_t& output) {
    if (!value.isUInt()) return false;
    output = value.asUInt();
    return true;
}

bool bounded_text(const char* text, std::size_t capacity, std::size_t limit,
                  std::size_t& size) {
    if (!text || capacity == 0) return false;
    const void* end = std::memchr(text, '\0', capacity);
    if (!end) return false;
    size = static_cast<const char*>(end) - text;
    return size <= limit;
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

ProteusDebugProtocolResult proteus_debug_encode_log(
    const ProteusDebugLogRecord* record, uint8_t* output, uint32_t capacity,
    uint32_t* written) {
    if (!record || !output || !written) return PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT;
    std::size_t category_size = 0, message_size = 0;
    if (record->severity > PROTEUS_DEBUG_LOG_ERROR ||
        !bounded_text(record->category, sizeof(record->category), sizeof(record->category) - 1,
                      category_size) || category_size == 0 ||
        !bounded_text(record->message, sizeof(record->message), PROTEUS_DEBUG_LOG_TEXT_MAX,
                      message_size))
        return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    Json::Value root(Json::objectValue);
    root["kind"] = "log";
    root["timestamp_ms"] = record->timestamp_ms;
    root["severity"] = record->severity;
    root["category"] = record->category;
    root["message"] = record->message;
    return write_json(root, output, capacity, written);
}

ProteusDebugProtocolResult proteus_debug_decode_log(
    const uint8_t* payload, uint32_t payload_size, ProteusDebugLogRecord* record) {
    if (!record) return PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT;
    Json::Value root;
    const auto parsed = parse_json(payload, payload_size, root);
    if (parsed != PROTEUS_DEBUG_PROTOCOL_OK) return parsed;
    if (!has_exact_members(root, {"kind", "timestamp_ms", "severity", "category", "message"}) ||
        !root["kind"].isString() || root["kind"].asString() != "log")
        return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    uint32_t timestamp = 0, severity = 0;
    if (!read_u32(root["timestamp_ms"], timestamp) ||
        !read_u32(root["severity"], severity) || severity > PROTEUS_DEBUG_LOG_ERROR)
        return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    ProteusDebugLogRecord decoded{};
    decoded.timestamp_ms = timestamp;
    decoded.severity = static_cast<uint8_t>(severity);
    if (!copy_string(root["category"], decoded.category) || decoded.category[0] == '\0' ||
        !copy_string(root["message"], decoded.message))
        return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    *record = decoded;
    return PROTEUS_DEBUG_PROTOCOL_OK;
}

ProteusDebugProtocolResult proteus_debug_encode_performance(
    const ProteusDebugPerformanceSample* sample, uint8_t* output,
    uint32_t capacity, uint32_t* written) {
    if (!sample || !output || !written) return PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT;
    if (sample->memory_budget_bytes != 0 &&
        sample->memory_used_bytes > sample->memory_budget_bytes)
        return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    Json::Value root(Json::objectValue);
    root["kind"] = "performance";
    root["frame_index"] = sample->frame_index;
    root["frame_time_us"] = sample->frame_time_us;
    root["draw_calls"] = sample->draw_calls;
    root["memory_used_bytes"] = sample->memory_used_bytes;
    root["memory_budget_bytes"] = sample->memory_budget_bytes;
    return write_json(root, output, capacity, written);
}

ProteusDebugProtocolResult proteus_debug_decode_performance(
    const uint8_t* payload, uint32_t payload_size,
    ProteusDebugPerformanceSample* sample) {
    if (!sample) return PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT;
    Json::Value root;
    const auto parsed = parse_json(payload, payload_size, root);
    if (parsed != PROTEUS_DEBUG_PROTOCOL_OK) return parsed;
    if (!has_exact_members(root, {"kind", "frame_index", "frame_time_us", "draw_calls",
                                  "memory_used_bytes", "memory_budget_bytes"}) ||
        !root["kind"].isString() || root["kind"].asString() != "performance")
        return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    ProteusDebugPerformanceSample decoded{};
    if (!read_u32(root["frame_index"], decoded.frame_index) ||
        !read_u32(root["frame_time_us"], decoded.frame_time_us) ||
        !read_u32(root["draw_calls"], decoded.draw_calls) ||
        !read_u32(root["memory_used_bytes"], decoded.memory_used_bytes) ||
        !read_u32(root["memory_budget_bytes"], decoded.memory_budget_bytes) ||
        (decoded.memory_budget_bytes != 0 &&
         decoded.memory_used_bytes > decoded.memory_budget_bytes))
        return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    *sample = decoded;
    return PROTEUS_DEBUG_PROTOCOL_OK;
}

ProteusDebugProtocolResult proteus_debug_client_start(
    const char* host, int port, const ProteusDebugHello* hello,
    ProteusDebugClient** client) {
    if (client) *client = nullptr;
    if (!host || !hello || !client || port <= 0 || port > 65535)
        return PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT;
    std::array<uint8_t, PROTEUS_DEBUG_MAX_MESSAGE_SIZE> payload{};
    uint32_t payload_size = 0;
    const auto encoded = proteus_debug_encode_hello(hello, payload.data(), payload.size(),
                                                     &payload_size);
    if (encoded != PROTEUS_DEBUG_PROTOCOL_OK) return encoded;
    ProteusNetSocket* socket = proteus_net_open_client(host, port);
    if (!socket) return PROTEUS_DEBUG_PROTOCOL_IO_ERROR;
    if (proteus_net_send_frame(socket, PROTEUS_DEBUG_MESSAGE_HELLO, 1,
                               payload.data(), payload_size) != 0) {
        proteus_net_close(socket);
        return PROTEUS_DEBUG_PROTOCOL_IO_ERROR;
    }
    ProteusDebugClient* result = new (std::nothrow) ProteusDebugClient;
    if (!result) {
        proteus_net_close(socket);
        return PROTEUS_DEBUG_PROTOCOL_INVALID_STATE;
    }
    result->socket = socket;
    *client = result;
    return PROTEUS_DEBUG_PROTOCOL_OK;
}

ProteusDebugProtocolResult proteus_debug_client_await_welcome(
    ProteusDebugClient* client, ProteusDebugWelcome* welcome) {
    if (!client || !welcome) return PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT;
    if (!client->socket || client->accepted) return PROTEUS_DEBUG_PROTOCOL_INVALID_STATE;
    std::array<uint8_t, PROTEUS_DEBUG_MAX_MESSAGE_SIZE> payload{};
    uint16_t type = 0;
    uint32_t sequence = 0, payload_size = 0;
    if (proteus_net_receive_frame(client->socket, &type, &sequence, payload.data(),
            payload.size(), &payload_size) != 0)
        return PROTEUS_DEBUG_PROTOCOL_IO_ERROR;
    if (type != PROTEUS_DEBUG_MESSAGE_WELCOME || sequence != 1)
        return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    const auto decoded = proteus_debug_decode_welcome(payload.data(), payload_size, welcome);
    if (decoded != PROTEUS_DEBUG_PROTOCOL_OK) return decoded;
    if (!welcome->accepted) {
        proteus_net_close(client->socket);
        client->socket = nullptr;
        return PROTEUS_DEBUG_PROTOCOL_SESSION_REJECTED;
    }
    if (welcome->protocol_version != PROTEUS_DEBUG_PROTOCOL_VERSION) {
        proteus_net_close(client->socket);
        client->socket = nullptr;
        return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    }
    client->accepted = true;
    return PROTEUS_DEBUG_PROTOCOL_OK;
}

ProteusDebugProtocolResult proteus_debug_client_send_log(
    ProteusDebugClient* client, const ProteusDebugLogRecord* record) {
    if (!client || !record) return PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT;
    if (!client->socket || !client->accepted || client->next_sequence == UINT32_MAX)
        return PROTEUS_DEBUG_PROTOCOL_INVALID_STATE;
    std::array<uint8_t, PROTEUS_DEBUG_MAX_MESSAGE_SIZE> payload{};
    uint32_t payload_size = 0;
    const auto encoded = proteus_debug_encode_log(record, payload.data(), payload.size(),
                                                   &payload_size);
    if (encoded != PROTEUS_DEBUG_PROTOCOL_OK) return encoded;
    if (proteus_net_send_frame(client->socket, PROTEUS_DEBUG_MESSAGE_LOG,
            client->next_sequence, payload.data(), payload_size) != 0)
        return PROTEUS_DEBUG_PROTOCOL_IO_ERROR;
    ++client->next_sequence;
    return PROTEUS_DEBUG_PROTOCOL_OK;
}

ProteusDebugProtocolResult proteus_debug_client_send_performance(
    ProteusDebugClient* client, const ProteusDebugPerformanceSample* sample) {
    if (!client || !sample) return PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT;
    if (!client->socket || !client->accepted || client->next_sequence == UINT32_MAX)
        return PROTEUS_DEBUG_PROTOCOL_INVALID_STATE;
    std::array<uint8_t, PROTEUS_DEBUG_MAX_MESSAGE_SIZE> payload{};
    uint32_t payload_size = 0;
    const auto encoded = proteus_debug_encode_performance(sample, payload.data(), payload.size(),
                                                           &payload_size);
    if (encoded != PROTEUS_DEBUG_PROTOCOL_OK) return encoded;
    if (proteus_net_send_frame(client->socket, PROTEUS_DEBUG_MESSAGE_PERFORMANCE,
            client->next_sequence, payload.data(), payload_size) != 0)
        return PROTEUS_DEBUG_PROTOCOL_IO_ERROR;
    ++client->next_sequence;
    return PROTEUS_DEBUG_PROTOCOL_OK;
}

void proteus_debug_client_close(ProteusDebugClient* client) {
    if (!client) return;
    if (client->socket) proteus_net_close(client->socket);
    delete client;
}

ProteusDebugProtocolResult proteus_debug_session_accept(
    ProteusNetSocket* socket, const char* expected_pairing_token,
    uint16_t host_version, uint32_t session_id,
    ProteusDebugWelcome* welcome, ProteusDebugSession** session) {
    if (session) *session = nullptr;
    if (!socket) return PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT;
    if (!expected_pairing_token || !welcome || !session ||
        host_version != PROTEUS_DEBUG_PROTOCOL_VERSION || session_id == 0) {
        proteus_net_close(socket);
        return PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT;
    }
    std::array<uint8_t, PROTEUS_DEBUG_MAX_MESSAGE_SIZE> payload{};
    uint16_t type = 0;
    uint32_t sequence = 0, payload_size = 0;
    if (proteus_net_receive_frame(socket, &type, &sequence, payload.data(),
            payload.size(), &payload_size) != 0 || type != PROTEUS_DEBUG_MESSAGE_HELLO ||
        sequence != 1) {
        proteus_net_close(socket);
        return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    }
    ProteusDebugHello hello{};
    const auto decoded = proteus_debug_decode_hello(payload.data(), payload_size, &hello);
    if (decoded != PROTEUS_DEBUG_PROTOCOL_OK) {
        proteus_net_close(socket);
        return decoded;
    }
    ProteusDebugWelcome response{};
    const auto negotiated = proteus_debug_negotiate(&hello, expected_pairing_token,
        host_version, session_id, &response);
    if (negotiated != PROTEUS_DEBUG_PROTOCOL_OK) {
        proteus_net_close(socket);
        return negotiated;
    }
    ProteusDebugSession* result = nullptr;
    if (response.accepted) {
        result = new (std::nothrow) ProteusDebugSession;
        if (!result) {
            proteus_net_close(socket);
            return PROTEUS_DEBUG_PROTOCOL_INVALID_STATE;
        }
    }
    std::array<uint8_t, PROTEUS_DEBUG_MAX_MESSAGE_SIZE> response_payload{};
    uint32_t response_size = 0;
    const auto encoded = proteus_debug_encode_welcome(&response, response_payload.data(),
        response_payload.size(), &response_size);
    if (encoded != PROTEUS_DEBUG_PROTOCOL_OK ||
        proteus_net_send_frame(socket, PROTEUS_DEBUG_MESSAGE_WELCOME, 1,
            response_payload.data(), response_size) != 0) {
        delete result;
        proteus_net_close(socket);
        return encoded == PROTEUS_DEBUG_PROTOCOL_OK ? PROTEUS_DEBUG_PROTOCOL_IO_ERROR : encoded;
    }
    *welcome = response;
    if (!response.accepted) {
        proteus_net_close(socket);
        return PROTEUS_DEBUG_PROTOCOL_SESSION_REJECTED;
    }
    result->socket = socket;
    result->active = true;
    std::memcpy(result->identity.platform, hello.platform, sizeof(result->identity.platform));
    std::memcpy(result->identity.build_id, hello.build_id, sizeof(result->identity.build_id));
    std::memcpy(result->identity.sdk_id, hello.sdk_id, sizeof(result->identity.sdk_id));
    *session = result;
    return PROTEUS_DEBUG_PROTOCOL_OK;
}

ProteusDebugProtocolResult proteus_debug_session_receive(
    ProteusDebugSession* session, ProteusDebugTelemetryMessage* message) {
    if (!session || !message) return PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT;
    if (!session->active || !session->socket || session->next_sequence == UINT32_MAX)
        return PROTEUS_DEBUG_PROTOCOL_INVALID_STATE;
    std::array<uint8_t, PROTEUS_DEBUG_MAX_MESSAGE_SIZE> payload{};
    uint16_t type = 0;
    uint32_t sequence = 0, payload_size = 0;
    const int received = proteus_net_receive_frame(session->socket, &type, &sequence,
        payload.data(), payload.size(), &payload_size);
    if (received != 0) {
        proteus_net_close(session->socket);
        session->socket = nullptr;
        session->active = false;
        return received == 1 ? PROTEUS_DEBUG_PROTOCOL_IO_ERROR :
                               PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    }
    if (sequence != session->next_sequence) {
        proteus_net_close(session->socket);
        session->socket = nullptr;
        session->active = false;
        return PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    }
    ProteusDebugTelemetryMessage decoded{};
    decoded.type = type;
    ProteusDebugProtocolResult result = PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE;
    if (type == PROTEUS_DEBUG_MESSAGE_LOG) {
        result = proteus_debug_decode_log(payload.data(), payload_size, &decoded.data.log);
    } else if (type == PROTEUS_DEBUG_MESSAGE_PERFORMANCE) {
        result = proteus_debug_decode_performance(payload.data(), payload_size,
                                                   &decoded.data.performance);
    }
    if (result != PROTEUS_DEBUG_PROTOCOL_OK) {
        proteus_net_close(session->socket);
        session->socket = nullptr;
        session->active = false;
        return result;
    }
    ++session->next_sequence;
    *message = decoded;
    return PROTEUS_DEBUG_PROTOCOL_OK;
}

ProteusDebugProtocolResult proteus_debug_session_get_identity(
    const ProteusDebugSession* session, ProteusDebugIdentity* identity) {
    if (!session || !identity) return PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT;
    if (!session->active) return PROTEUS_DEBUG_PROTOCOL_INVALID_STATE;
    *identity = session->identity;
    return PROTEUS_DEBUG_PROTOCOL_OK;
}

void proteus_debug_session_close(ProteusDebugSession* session) {
    if (!session) return;
    if (session->socket) proteus_net_close(session->socket);
    delete session;
}

} // extern "C"
