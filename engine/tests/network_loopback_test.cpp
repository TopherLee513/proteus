#include <proteus/net.h>
#if PROTEUS_TEST_DEBUG_PROTOCOL
#include <proteus/debug_protocol.h>
#endif

#include <array>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>

int main() {
    if (proteus_net_init() != 0) {
        std::fprintf(stderr, "network init failed: %s\n", proteus_net_error());
        return 1;
    }
    ProteusNetSocket *listener = nullptr;
    int port = 0;
    for (int candidate = 49100; candidate < 49200 && !listener; ++candidate) {
        // SDL_net's listener binds all local interfaces. The client still
        // connects over loopback, which keeps the test local without asking
        // SDL_net to bind a specific interface it cannot select.
        listener = proteus_net_listen_on("0.0.0.0", candidate);
        if (listener) port = candidate;
    }
    if (!listener) {
        const std::string error = proteus_net_error();
        std::fprintf(stderr, "could not bind a loopback test port: %s\n", error.c_str());
        proteus_net_quit();
        // Sandboxed runners may prohibit even loopback sockets. CTest marks
        // this as skipped; other bind errors remain test failures.
        if (error.find("Operation not permitted") != std::string::npos ||
            error.find("Permission denied") != std::string::npos ||
            error.find("Couldn't create socket") != std::string::npos)
            return 77;
        return 2;
    }
    ProteusNetSocket *client = proteus_net_open_client("127.0.0.1", port);
    if (!client) {
        std::fprintf(stderr, "client connect failed: %s\n", proteus_net_error());
        proteus_net_close(listener); proteus_net_quit(); return 3;
    }
    ProteusNetSocket *server = nullptr;
    for (int attempt = 0; attempt < 100000 && !server; ++attempt) {
        server = proteus_net_accept(listener);
    }
    if (!server) {
        std::fprintf(stderr, "accept failed: %s\n", proteus_net_error());
        proteus_net_close(client); proteus_net_close(listener); proteus_net_quit(); return 4;
    }
    constexpr char payload[] = "proteus-frame";
    if (proteus_net_send_frame(client, 7, 42, payload, sizeof(payload)) != 0) {
        std::fprintf(stderr, "frame send failed: %s\n", proteus_net_error());
        return 5;
    }
    std::array<char, 32> received{};
    uint16_t type = 0;
    uint32_t sequence = 0, size = 0;
    const int first = proteus_net_receive_frame(server, &type, &sequence, received.data(), 2, &size);
    if (first != 2 || size != sizeof(payload)) {
        std::fprintf(stderr, "small-buffer result was %d (size %u): %s\n", first, size, proteus_net_error());
        return 6;
    }
    if (proteus_net_send_frame(client, 9, 43, payload, sizeof(payload)) != 0) return 7;
    received.fill(0); type = 0; sequence = 0; size = 0;
    if (proteus_net_receive_frame(server, &type, &sequence, received.data(), received.size(), &size) != 0 ||
        type != 9 || sequence != 43 || size != sizeof(payload) || std::memcmp(received.data(), payload, size) != 0) {
        std::fprintf(stderr, "frame roundtrip failed: %s\n", proteus_net_error());
        return 8;
    }
    constexpr char reply[] = "ack";
    if (proteus_net_send_frame(server, 10, 44, reply, sizeof(reply)) != 0) return 9;
    received.fill(0); type = 0; sequence = 0; size = 0;
    if (proteus_net_receive_frame(client, &type, &sequence, received.data(), received.size(), &size) != 0 ||
        type != 10 || sequence != 44 || size != sizeof(reply) || std::memcmp(received.data(), reply, size) != 0) {
        std::fprintf(stderr, "server response failed: %s\n", proteus_net_error());
        return 10;
    }
#if PROTEUS_TEST_DEBUG_PROTOCOL
    proteus_net_close(server);
    server = nullptr;
    proteus_net_close(client);
    client = nullptr;
    ProteusDebugHello hello{};
    hello.minimum_version = PROTEUS_DEBUG_PROTOCOL_VERSION;
    hello.maximum_version = PROTEUS_DEBUG_PROTOCOL_VERSION;
    std::strcpy(hello.platform, "linux");
    std::strcpy(hello.build_id, "loopback-test");
    std::strcpy(hello.sdk_id, "host");
    std::strcpy(hello.pairing_token, "loopback-pairing-token-012345");
    ProteusDebugClient *debug_client = nullptr;
    if (proteus_debug_client_start("127.0.0.1", port, &hello, &debug_client) !=
            PROTEUS_DEBUG_PROTOCOL_OK || !debug_client) return 11;
    server = proteus_net_accept(listener);
    if (!server) return 12;
    ProteusDebugWelcome welcome{};
    ProteusDebugWelcome server_welcome{};
    ProteusDebugSession *debug_session = nullptr;
    ProteusDebugProtocolResult accept_result = PROTEUS_DEBUG_PROTOCOL_IO_ERROR;
    std::thread accept_thread([&] {
        accept_result = proteus_debug_session_accept(server, hello.pairing_token,
            PROTEUS_DEBUG_PROTOCOL_VERSION, 1234, &server_welcome, &debug_session);
    });
    const auto client_result = proteus_debug_client_await_welcome(debug_client, &welcome);
    accept_thread.join();
    server = nullptr;
    if (accept_result != PROTEUS_DEBUG_PROTOCOL_OK || !debug_session) return 13;
    if (client_result != PROTEUS_DEBUG_PROTOCOL_OK || !welcome.accepted ||
        welcome.session_id != 1234 || !server_welcome.accepted ||
        server_welcome.session_id != 1234) return 14;
    ProteusDebugLogRecord log{};
    log.timestamp_ms = 100;
    log.severity = PROTEUS_DEBUG_LOG_INFO;
    std::strcpy(log.category, "sample");
    std::strcpy(log.message, "debug channel ready");
    if (proteus_debug_client_send_log(debug_client, &log) != PROTEUS_DEBUG_PROTOCOL_OK) return 15;
    ProteusDebugTelemetryMessage telemetry{};
    if (proteus_debug_session_receive(debug_session, &telemetry) != PROTEUS_DEBUG_PROTOCOL_OK ||
        telemetry.type != PROTEUS_DEBUG_MESSAGE_LOG ||
        telemetry.data.log.timestamp_ms != log.timestamp_ms ||
        std::strcmp(telemetry.data.log.message, log.message) != 0) return 16;
    const ProteusDebugPerformanceSample performance{2, 16667, 4, 4096, 65536};
    if (proteus_debug_client_send_performance(debug_client, &performance) !=
            PROTEUS_DEBUG_PROTOCOL_OK) return 17;
    if (proteus_debug_session_receive(debug_session, &telemetry) != PROTEUS_DEBUG_PROTOCOL_OK ||
        telemetry.type != PROTEUS_DEBUG_MESSAGE_PERFORMANCE ||
        telemetry.data.performance.frame_index != performance.frame_index) return 18;
    ProteusDebugLogRecord burst_log{};
    burst_log.severity = PROTEUS_DEBUG_LOG_TRACE;
    std::strcpy(burst_log.category, "rate-test");
    std::strcpy(burst_log.message, "bounded protocol-rate probe");
    for (uint32_t index = 0; index <
         PROTEUS_DEBUG_MAX_TELEMETRY_MESSAGES_PER_SECOND - 2; ++index) {
        burst_log.timestamp_ms = index + 1;
        if (proteus_debug_client_send_log(debug_client, &burst_log) !=
                PROTEUS_DEBUG_PROTOCOL_OK ||
            proteus_debug_session_receive(debug_session, &telemetry) !=
                PROTEUS_DEBUG_PROTOCOL_OK || telemetry.type != PROTEUS_DEBUG_MESSAGE_LOG)
            return 31;
    }
    if (proteus_debug_client_send_log(debug_client, &burst_log) !=
        PROTEUS_DEBUG_PROTOCOL_OK ||
        proteus_debug_session_receive(debug_session, &telemetry) !=
            PROTEUS_DEBUG_PROTOCOL_RATE_LIMITED) return 32;
    proteus_debug_client_close(debug_client);
    proteus_debug_session_close(debug_session);
    ProteusDebugClient *rejected_client = nullptr;
    if (proteus_debug_client_start("127.0.0.1", port, &hello, &rejected_client) !=
            PROTEUS_DEBUG_PROTOCOL_OK || !rejected_client) return 19;
    server = proteus_net_accept(listener);
    if (!server) return 20;
    ProteusDebugSession *rejected_session = nullptr;
    ProteusDebugWelcome rejected_server_welcome{};
    ProteusDebugProtocolResult rejected = PROTEUS_DEBUG_PROTOCOL_IO_ERROR;
    std::thread reject_thread([&] {
        rejected = proteus_debug_session_accept(server,
            "different-pairing-token-0123456789", PROTEUS_DEBUG_PROTOCOL_VERSION, 1235,
            &rejected_server_welcome, &rejected_session);
    });
    const auto rejected_client_result =
        proteus_debug_client_await_welcome(rejected_client, &welcome);
    reject_thread.join();
    server = nullptr;
    if (rejected != PROTEUS_DEBUG_PROTOCOL_SESSION_REJECTED ||
        rejected_server_welcome.accepted || rejected_session != nullptr ||
        rejected_client_result != PROTEUS_DEBUG_PROTOCOL_SESSION_REJECTED) return 21;
    proteus_debug_client_close(rejected_client);

    // A client that completed authentication cannot bypass telemetry MACs by
    // sending a syntactically valid plain JSON frame on the established stream.
    ProteusNetSocket *raw_client = proteus_net_open_client("127.0.0.1", port);
    if (!raw_client) return 22;
    server = proteus_net_accept(listener);
    if (!server) { proteus_net_close(raw_client); return 23; }
    std::array<std::uint8_t, PROTEUS_DEBUG_MAX_MESSAGE_SIZE> hello_payload{};
    uint32_t hello_size = 0;
    if (proteus_debug_encode_hello(&hello, hello_payload.data(), hello_payload.size(),
                                   &hello_size) != PROTEUS_DEBUG_PROTOCOL_OK ||
        proteus_net_send_frame(raw_client, PROTEUS_DEBUG_MESSAGE_HELLO, 1,
                               hello_payload.data(), hello_size) != 0) {
        proteus_net_close(raw_client); proteus_net_close(server); return 24;
    }
    ProteusDebugSession *raw_session = nullptr;
    ProteusDebugWelcome raw_server_welcome{};
    ProteusDebugProtocolResult raw_accept = PROTEUS_DEBUG_PROTOCOL_IO_ERROR;
    std::thread raw_accept_thread([&] {
        raw_accept = proteus_debug_session_accept(server, hello.pairing_token,
            PROTEUS_DEBUG_PROTOCOL_VERSION, 1236, &raw_server_welcome, &raw_session);
    });
    std::array<std::uint8_t, PROTEUS_DEBUG_MAX_MESSAGE_SIZE> auth_payload{};
    uint16_t raw_type = 0;
    uint32_t raw_sequence = 0, raw_size = 0;
    if (proteus_net_receive_frame(raw_client, &raw_type, &raw_sequence,
            auth_payload.data(), auth_payload.size(), &raw_size) != 0 ||
        raw_type != PROTEUS_DEBUG_MESSAGE_CHALLENGE || raw_sequence != 1 ||
        raw_size != PROTEUS_DEBUG_CHALLENGE_SIZE) {
        proteus_net_close(raw_client);
        raw_accept_thread.join();
        return 25;
    }
    std::array<std::uint8_t, PROTEUS_DEBUG_AUTH_PROOF_SIZE> raw_proof{};
    if (proteus_debug_make_auth_proof(&hello, hello.pairing_token, auth_payload.data(),
                                      raw_proof.data()) != PROTEUS_DEBUG_PROTOCOL_OK ||
        proteus_net_send_frame(raw_client, PROTEUS_DEBUG_MESSAGE_AUTH, 2,
                               raw_proof.data(), raw_proof.size()) != 0) {
        proteus_net_close(raw_client);
        raw_accept_thread.join();
        return 26;
    }
    raw_accept_thread.join();
    server = nullptr;
    if (raw_accept != PROTEUS_DEBUG_PROTOCOL_OK || !raw_session ||
        !raw_server_welcome.accepted) {
        proteus_net_close(raw_client);
        proteus_debug_session_close(raw_session);
        return 27;
    }
    std::array<std::uint8_t, PROTEUS_DEBUG_MAX_MESSAGE_SIZE +
                                  PROTEUS_DEBUG_AUTH_PROOF_SIZE> welcome_payload{};
    if (proteus_net_receive_frame(raw_client, &raw_type, &raw_sequence,
            welcome_payload.data(), welcome_payload.size(), &raw_size) != 0 ||
        raw_type != PROTEUS_DEBUG_MESSAGE_WELCOME || raw_sequence != 2) {
        proteus_net_close(raw_client);
        proteus_debug_session_close(raw_session);
        return 28;
    }
    ProteusDebugLogRecord unauthenticated_log{};
    unauthenticated_log.severity = PROTEUS_DEBUG_LOG_INFO;
    std::strcpy(unauthenticated_log.category, "test");
    std::strcpy(unauthenticated_log.message, "missing telemetry MAC");
    std::array<std::uint8_t, PROTEUS_DEBUG_MAX_MESSAGE_SIZE> plain_payload{};
    uint32_t plain_size = 0;
    if (proteus_debug_encode_log(&unauthenticated_log, plain_payload.data(),
            plain_payload.size(), &plain_size) != PROTEUS_DEBUG_PROTOCOL_OK ||
        proteus_net_send_frame(raw_client, PROTEUS_DEBUG_MESSAGE_LOG, 3,
            plain_payload.data(), plain_size) != 0) {
        proteus_net_close(raw_client);
        proteus_debug_session_close(raw_session);
        return 29;
    }
    ProteusDebugTelemetryMessage rejected_telemetry{};
    const auto unauthenticated_result = proteus_debug_session_receive(raw_session,
                                                                       &rejected_telemetry);
    proteus_net_close(raw_client);
    proteus_debug_session_close(raw_session);
    if (unauthenticated_result != PROTEUS_DEBUG_PROTOCOL_SESSION_REJECTED) return 30;
#endif
    proteus_net_close(server); proteus_net_close(client); proteus_net_close(listener); proteus_net_quit();
    return 0;
}
