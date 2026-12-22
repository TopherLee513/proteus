#include <proteus/debug_protocol.h>

#include <cstring>

int main() {
    ProteusDebugHello hello{};
    hello.minimum_version = PROTEUS_DEBUG_PROTOCOL_VERSION;
    hello.maximum_version = PROTEUS_DEBUG_PROTOCOL_VERSION;
    std::strcpy(hello.platform, "target");
    std::strcpy(hello.build_id, "link-probe");
    std::strcpy(hello.sdk_id, "selected-sdk");
    std::strcpy(hello.pairing_token, "0123456789abcdef");
    ProteusDebugWelcome welcome{};
    if (proteus_debug_negotiate(&hello, hello.pairing_token,
        PROTEUS_DEBUG_PROTOCOL_VERSION, 1, &welcome) != PROTEUS_DEBUG_PROTOCOL_OK ||
        !welcome.accepted) return 1;
    ProteusDebugLogRecord log{};
    log.severity = PROTEUS_DEBUG_LOG_INFO;
    std::strcpy(log.category, "probe");
    std::strcpy(log.message, "linked");
    uint8_t bytes[PROTEUS_DEBUG_MAX_MESSAGE_SIZE]{};
    uint32_t written = 0;
    if (proteus_debug_encode_log(&log, bytes, sizeof(bytes), &written) !=
            PROTEUS_DEBUG_PROTOCOL_OK || written == 0) return 1;
    ProteusDebugSession *session = nullptr;
    ProteusDebugTelemetryMessage telemetry{};
    return proteus_debug_session_accept(nullptr, hello.pairing_token,
               PROTEUS_DEBUG_PROTOCOL_VERSION, 1, &welcome, &session) ==
               PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT && session == nullptr &&
           proteus_debug_session_receive(nullptr, &telemetry) ==
               PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT ? 0 : 1;
}
