#include <proteus/net.h>
#if PROTEUS_TEST_DEBUG_PROTOCOL
#include <proteus/debug_protocol.h>
#endif

#include <array>
#include <cstdio>
#include <cstring>

int main() {
    if (proteus_net_init() != 0) {
        std::fprintf(stderr, "network init failed: %s\n", proteus_net_error());
        return 1;
    }
    ProteusNetSocket *listener = nullptr;
    int port = 0;
    for (int candidate = 49100; candidate < 49200 && !listener; ++candidate) {
        listener = proteus_net_listen(candidate);
        if (listener) port = candidate;
    }
    if (!listener) {
        std::fprintf(stderr, "could not bind a loopback test port: %s\n", proteus_net_error());
        proteus_net_quit();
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
    std::array<uint8_t, PROTEUS_DEBUG_MAX_MESSAGE_SIZE> received_control{};
    type = 0; sequence = 0; size = 0;
    if (proteus_net_receive_frame(server, &type, &sequence, received_control.data(),
            received_control.size(), &size) != 0 || type != PROTEUS_DEBUG_MESSAGE_HELLO || sequence != 1) {
        std::fprintf(stderr, "debug hello frame receive failed: %s\n", proteus_net_error());
        return 13;
    }
    ProteusDebugHello decoded_hello{};
    ProteusDebugWelcome welcome{};
    if (proteus_debug_decode_hello(received_control.data(), size, &decoded_hello) !=
            PROTEUS_DEBUG_PROTOCOL_OK ||
        proteus_debug_negotiate(&decoded_hello, hello.pairing_token,
            PROTEUS_DEBUG_PROTOCOL_VERSION, 1234, &welcome) != PROTEUS_DEBUG_PROTOCOL_OK ||
        !welcome.accepted ||
        proteus_debug_encode_welcome(&welcome, received_control.data(), received_control.size(), &size) !=
            PROTEUS_DEBUG_PROTOCOL_OK ||
        proteus_net_send_frame(server, PROTEUS_DEBUG_MESSAGE_WELCOME, 1,
                               received_control.data(), size) != 0) {
        std::fprintf(stderr, "debug session negotiation failed: %s\n", proteus_net_error());
        return 14;
    }
    if (proteus_debug_client_await_welcome(debug_client, &welcome) !=
            PROTEUS_DEBUG_PROTOCOL_OK || !welcome.accepted || welcome.session_id != 1234) return 15;
    ProteusDebugLogRecord log{};
    log.timestamp_ms = 100;
    log.severity = PROTEUS_DEBUG_LOG_INFO;
    std::strcpy(log.category, "sample");
    std::strcpy(log.message, "debug channel ready");
    if (proteus_debug_client_send_log(debug_client, &log) != PROTEUS_DEBUG_PROTOCOL_OK) return 16;
    type = 0; sequence = 0; size = 0;
    if (proteus_net_receive_frame(server, &type, &sequence, received_control.data(),
            received_control.size(), &size) != 0 || type != PROTEUS_DEBUG_MESSAGE_LOG || sequence != 2) {
        std::fprintf(stderr, "debug log frame receive failed: %s\n", proteus_net_error());
        return 17;
    }
    ProteusDebugLogRecord received_log{};
    if (proteus_debug_decode_log(received_control.data(), size, &received_log) !=
            PROTEUS_DEBUG_PROTOCOL_OK || received_log.timestamp_ms != log.timestamp_ms ||
        std::strcmp(received_log.message, log.message) != 0) return 18;
    const ProteusDebugPerformanceSample performance{2, 16667, 4, 4096, 65536};
    if (proteus_debug_client_send_performance(debug_client, &performance) !=
            PROTEUS_DEBUG_PROTOCOL_OK) return 19;
    type = 0; sequence = 0; size = 0;
    if (proteus_net_receive_frame(server, &type, &sequence, received_control.data(),
            received_control.size(), &size) != 0 ||
        type != PROTEUS_DEBUG_MESSAGE_PERFORMANCE || sequence != 3) return 20;
    ProteusDebugPerformanceSample received_performance{};
    if (proteus_debug_decode_performance(received_control.data(), size, &received_performance) !=
            PROTEUS_DEBUG_PROTOCOL_OK || received_performance.frame_index != 2) return 21;
    proteus_debug_client_close(debug_client);
#endif
    proteus_net_close(server); proteus_net_close(client); proteus_net_close(listener); proteus_net_quit();
    return 0;
}
