#include <proteus/debug_protocol.h>

#include <array>
#include <cstdio>
#include <cstring>
#include <stdexcept>

namespace {

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

ProteusDebugHello sample_hello() {
    ProteusDebugHello hello{};
    hello.minimum_version = 1;
    hello.maximum_version = 3;
    std::strcpy(hello.platform, "linux");
    std::strcpy(hello.build_id, "proteus-0.0.23-test");
    std::strcpy(hello.sdk_id, "gcc-12.2");
    std::strcpy(hello.pairing_token, "local-pairing-token-0123456789");
    return hello;
}

} // namespace

int main() {
    try {
        std::array<uint8_t, PROTEUS_DEBUG_MAX_MESSAGE_SIZE> payload{};
        uint32_t payload_size = 0;
        const auto source = sample_hello();
        require(proteus_debug_encode_hello(&source, payload.data(), payload.size(), &payload_size) ==
                    PROTEUS_DEBUG_PROTOCOL_OK && payload_size > 0,
                "Could not encode debug hello JSON");
        require(std::strstr(reinterpret_cast<const char*>(payload.data()),
                            source.pairing_token) == nullptr,
                "Pairing secret was serialized in the HELLO payload");
        uint32_t required_size = 0;
        require(proteus_debug_encode_hello(&source, payload.data(), 4, &required_size) ==
                    PROTEUS_DEBUG_PROTOCOL_BUFFER_TOO_SMALL && required_size == payload_size,
                "Debug hello did not report the required output size");

        ProteusDebugHello decoded{};
        require(proteus_debug_decode_hello(payload.data(), payload_size, &decoded) ==
                    PROTEUS_DEBUG_PROTOCOL_OK && decoded.minimum_version == 1 &&
                    decoded.maximum_version == 3 && std::strcmp(decoded.platform, "linux") == 0 &&
                    std::strcmp(decoded.build_id, source.build_id) == 0 &&
                    std::strcmp(decoded.sdk_id, source.sdk_id) == 0 &&
                    decoded.pairing_token[0] == '\0',
                "Debug hello did not round-trip its validated identity");

        std::array<uint8_t, PROTEUS_DEBUG_CHALLENGE_SIZE> nonce{};
        nonce.fill(0xa5);
        std::array<uint8_t, PROTEUS_DEBUG_AUTH_PROOF_SIZE> proof{};
        require(proteus_debug_make_auth_proof(&source, source.pairing_token, nonce.data(),
                    proof.data()) == PROTEUS_DEBUG_PROTOCOL_OK,
                "Could not create an HMAC challenge proof");
        ProteusDebugWelcome welcome{};
        require(proteus_debug_negotiate(&decoded, source.pairing_token, nonce.data(),
                    proof.data(), 2, 77, &welcome) ==
                    PROTEUS_DEBUG_PROTOCOL_OK && welcome.accepted &&
                    welcome.protocol_version == 2 && welcome.session_id == 77,
                "Compatible protocol and valid challenge proof were not accepted");
        std::array<uint8_t, PROTEUS_DEBUG_MAX_MESSAGE_SIZE> response{};
        uint32_t response_size = 0;
        require(proteus_debug_encode_welcome(&welcome, response.data(), response.size(),
                                              &response_size) == PROTEUS_DEBUG_PROTOCOL_OK,
                "Could not encode debug welcome JSON");
        ProteusDebugWelcome decoded_welcome{};
        require(proteus_debug_decode_welcome(response.data(), response_size, &decoded_welcome) ==
                    PROTEUS_DEBUG_PROTOCOL_OK && decoded_welcome.accepted &&
                    decoded_welcome.protocol_version == 2 && decoded_welcome.session_id == 77,
                "Debug welcome did not round-trip session negotiation");

        require(proteus_debug_negotiate(&decoded, "different-pairing-token-0123456789",
                    nonce.data(), proof.data(), 2, 78, &welcome) ==
                    PROTEUS_DEBUG_PROTOCOL_OK && !welcome.accepted,
                "Mismatched pairing secret did not produce an authentication refusal");
        proof[0] ^= 1;
        require(proteus_debug_negotiate(&decoded, source.pairing_token, nonce.data(),
                    proof.data(), 2, 78, &welcome) == PROTEUS_DEBUG_PROTOCOL_OK &&
                    !welcome.accepted,
                "Tampered challenge proof was accepted");
        proof[0] ^= 1;
        require(proteus_debug_negotiate(&decoded, source.pairing_token, nonce.data(),
                    proof.data(), 4, 78, &welcome) ==
                    PROTEUS_DEBUG_PROTOCOL_OK && !welcome.accepted &&
                    std::strstr(welcome.reason, "version") != nullptr,
                "Incompatible protocol range did not produce a refusal response");

        constexpr char unknown_member[] =
            "{\"kind\":\"hello\",\"minimum_version\":1,\"maximum_version\":1,"
            "\"platform\":\"linux\",\"build_id\":\"x\",\"sdk_id\":\"y\","
            "\"admin\":true}";
        require(proteus_debug_decode_hello(reinterpret_cast<const uint8_t*>(unknown_member),
                sizeof(unknown_member) - 1, &decoded) == PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE,
                "Unknown debug control fields were accepted");
        constexpr char malformed[] = "{\"kind\":\"hello\"";
        require(proteus_debug_decode_hello(reinterpret_cast<const uint8_t*>(malformed),
                sizeof(malformed) - 1, &decoded) == PROTEUS_DEBUG_PROTOCOL_INVALID_JSON,
                "Malformed debug JSON was accepted");

        ProteusDebugLogRecord log{};
        log.timestamp_ms = 813;
        log.severity = PROTEUS_DEBUG_LOG_WARNING;
        std::strcpy(log.category, "renderer.gx2");
        std::strcpy(log.message, "texture upload took longer than expected");
        require(proteus_debug_encode_log(&log, payload.data(), payload.size(), &payload_size) ==
                    PROTEUS_DEBUG_PROTOCOL_OK,
                "Could not encode a debug log record");
        ProteusDebugLogRecord decoded_log{};
        require(proteus_debug_decode_log(payload.data(), payload_size, &decoded_log) ==
                    PROTEUS_DEBUG_PROTOCOL_OK && decoded_log.timestamp_ms == log.timestamp_ms &&
                    decoded_log.severity == log.severity &&
                    std::strcmp(decoded_log.category, log.category) == 0 &&
                    std::strcmp(decoded_log.message, log.message) == 0,
                "Debug log record did not round-trip");
        log.severity = 99;
        require(proteus_debug_encode_log(&log, payload.data(), payload.size(), &payload_size) ==
                    PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE,
                "Invalid debug log severity was accepted");

        ProteusDebugPerformanceSample performance{900, 16667, 47, 32u * 1024u * 1024u,
                                                  128u * 1024u * 1024u};
        require(proteus_debug_encode_performance(&performance, payload.data(), payload.size(),
                                                  &payload_size) == PROTEUS_DEBUG_PROTOCOL_OK,
                "Could not encode a performance sample");
        ProteusDebugPerformanceSample decoded_performance{};
        require(proteus_debug_decode_performance(payload.data(), payload_size,
                                                  &decoded_performance) ==
                    PROTEUS_DEBUG_PROTOCOL_OK &&
                    decoded_performance.frame_index == performance.frame_index &&
                    decoded_performance.frame_time_us == performance.frame_time_us &&
                    decoded_performance.draw_calls == performance.draw_calls &&
                    decoded_performance.memory_used_bytes == performance.memory_used_bytes &&
                    decoded_performance.memory_budget_bytes == performance.memory_budget_bytes,
                "Performance sample did not round-trip");
        performance.memory_budget_bytes = 1024;
        require(proteus_debug_encode_performance(&performance, payload.data(), payload.size(),
                                                  &payload_size) ==
                    PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE,
                "Memory usage above the declared budget was accepted");
        ProteusDebugClient* invalid_client = reinterpret_cast<ProteusDebugClient*>(1);
        ProteusDebugSession* invalid_session = reinterpret_cast<ProteusDebugSession*>(1);
        require(proteus_debug_client_start(nullptr, 1, &source, &invalid_client) ==
                    PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT && invalid_client == nullptr &&
                    proteus_debug_client_await_welcome(nullptr, &decoded_welcome) ==
                    PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT &&
                    proteus_debug_client_send_log(nullptr, &log) ==
                    PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT &&
                    proteus_debug_session_accept(nullptr, source.pairing_token,
                        PROTEUS_DEBUG_PROTOCOL_VERSION, 1, &decoded_welcome,
                        &invalid_session) == PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT &&
                    invalid_session == nullptr,
                "Debug client did not reject invalid handles and arguments");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
