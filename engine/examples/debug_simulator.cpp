#include <proteus/debug_protocol.h>
#include <proteus/net.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
bool parse_port(const char* text, int& port) {
    if (!text || !text[0]) return false;
    char* end = nullptr;
    const long value = std::strtol(text, &end, 10);
    if (!end || *end != '\0' || value < 1 || value > 65535) return false;
    port = static_cast<int>(value);
    return true;
}

void usage(const char* executable) {
    std::fprintf(stderr, "Usage: %s HOST [PORT]\n"
                         "Pairing secret is read from PROTEUS_DEBUG_TOKEN.\n",
                 executable);
}
} // namespace

int main(int argc, char** argv) {
    if (argc < 2 || argc > 3) {
        usage(argv[0]);
        return 2;
    }
    int port = 44772;
    if (argc == 3 && !parse_port(argv[2], port)) {
        usage(argv[0]);
        return 2;
    }
    const char* token = std::getenv("PROTEUS_DEBUG_TOKEN");
    if (!token || std::strlen(token) < PROTEUS_DEBUG_PAIRING_TOKEN_MIN ||
        std::strlen(token) > 128) {
        std::fprintf(stderr, "PROTEUS_DEBUG_TOKEN must contain 16 to 128 bytes.\n");
        return 2;
    }
    if (proteus_net_init() != 0) {
        std::fprintf(stderr, "Network initialization failed: %s\n", proteus_net_error());
        return 1;
    }

    ProteusDebugHello hello{};
    hello.minimum_version = PROTEUS_DEBUG_PROTOCOL_VERSION;
    hello.maximum_version = PROTEUS_DEBUG_PROTOCOL_VERSION;
    std::strcpy(hello.platform, "linux-simulator");
    std::strcpy(hello.build_id, "proteus-debug-simulator");
    std::strcpy(hello.sdk_id, "native-host");
    std::strcpy(hello.pairing_token, token);

    ProteusDebugClient* client = nullptr;
    auto result = proteus_debug_client_start(argv[1], port, &hello, &client);
    if (result != PROTEUS_DEBUG_PROTOCOL_OK || !client) {
        std::fprintf(stderr, "Could not connect to the debug host (result=%u): %s\n",
                     static_cast<unsigned>(result), proteus_net_error());
        proteus_net_quit();
        return 1;
    }
    ProteusDebugWelcome welcome{};
    result = proteus_debug_client_await_welcome(client, &welcome);
    if (result != PROTEUS_DEBUG_PROTOCOL_OK) {
        std::fprintf(stderr, "Debug authentication failed (result=%u).\n",
                     static_cast<unsigned>(result));
        proteus_debug_client_close(client);
        proteus_net_quit();
        return 1;
    }

    ProteusDebugLogRecord log{};
    log.timestamp_ms = 1;
    log.severity = PROTEUS_DEBUG_LOG_INFO;
    std::strcpy(log.category, "simulator");
    std::strcpy(log.message, "authenticated debug session is ready");
    result = proteus_debug_client_send_log(client, &log);
    if (result == PROTEUS_DEBUG_PROTOCOL_OK) {
        const ProteusDebugPerformanceSample sample{1, 16667, 12, 16u * 1024u * 1024u,
                                                    128u * 1024u * 1024u};
        result = proteus_debug_client_send_performance(client, &sample);
    }
    if (result == PROTEUS_DEBUG_PROTOCOL_OK)
        std::printf("Sent simulator log and performance sample (session %u).\n",
                    welcome.session_id);
    else
        std::fprintf(stderr, "Could not send simulator telemetry (result=%u).\n",
                     static_cast<unsigned>(result));

    proteus_debug_client_close(client);
    proteus_net_quit();
    return result == PROTEUS_DEBUG_PROTOCOL_OK ? 0 : 1;
}
