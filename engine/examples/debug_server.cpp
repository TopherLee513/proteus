#include <proteus/debug_protocol.h>
#include <proteus/net.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>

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
    std::fprintf(stderr,
        "Usage: %s [--bind IPv4] [--port PORT]\n"
        "Pairing token is read from PROTEUS_DEBUG_TOKEN (16-128 bytes).\n"
        "Default bind address is 127.0.0.1. Use an explicit LAN address to allow remote peers.\n",
        executable);
}

} // namespace

int main(int argc, char** argv) {
    const char* bind_address = "127.0.0.1";
    int port = 44772;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--bind") == 0 && i + 1 < argc) {
            bind_address = argv[++i];
        } else if (std::strcmp(argv[i], "--port") == 0 && i + 1 < argc) {
            if (!parse_port(argv[++i], port)) {
                usage(argv[0]);
                return 2;
            }
        } else {
            usage(argv[0]);
            return 2;
        }
    }

    const char* pairing_token = std::getenv("PROTEUS_DEBUG_TOKEN");
    if (!pairing_token || std::strlen(pairing_token) < PROTEUS_DEBUG_PAIRING_TOKEN_MIN ||
        std::strlen(pairing_token) > 128) {
        std::fprintf(stderr, "PROTEUS_DEBUG_TOKEN must contain 16 to 128 bytes.\n");
        return 2;
    }
    if (proteus_net_init() != 0) {
        std::fprintf(stderr, "Network initialization failed: %s\n", proteus_net_error());
        return 1;
    }
    ProteusNetSocket* listener = proteus_net_listen_on(bind_address, port);
    if (!listener) {
        std::fprintf(stderr, "Could not listen on %s:%d: %s\n", bind_address, port,
                     proteus_net_error());
        proteus_net_quit();
        return 1;
    }
    if (std::strcmp(bind_address, "127.0.0.1") != 0 &&
        std::strcmp(bind_address, "::1") != 0) {
        std::fprintf(stderr,
            "Warning: listener is bound to %s; traffic is unencrypted. HMAC authenticates the session, but log/metric contents remain readable on the network.\n",
            bind_address);
    }
    std::printf("Proteus debug server listening on %s:%d\n", bind_address, port);

    uint32_t next_session_id = 1;
    for (;;) {
        ProteusNetSocket* accepted = proteus_net_accept(listener);
        if (!accepted) {
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            continue;
        }
        ProteusDebugWelcome welcome{};
        ProteusDebugSession* session = nullptr;
        const auto result = proteus_debug_session_accept(accepted, pairing_token,
            PROTEUS_DEBUG_PROTOCOL_VERSION, next_session_id, &welcome, &session);
        if (result != PROTEUS_DEBUG_PROTOCOL_OK || !session) {
            std::fprintf(stderr, "Debug peer rejected or disconnected: result=%u\n",
                         static_cast<unsigned>(result));
            continue;
        }
        ++next_session_id;
        ProteusDebugIdentity identity{};
        if (proteus_debug_session_get_identity(session, &identity) !=
                PROTEUS_DEBUG_PROTOCOL_OK) {
            proteus_debug_session_close(session);
            continue;
        }
        std::printf("Connected: platform=%s build=%s sdk=%s session=%u\n",
                    identity.platform, identity.build_id, identity.sdk_id,
                    welcome.session_id);
        for (;;) {
            ProteusDebugTelemetryMessage message{};
            const auto received = proteus_debug_session_receive(session, &message);
            if (received != PROTEUS_DEBUG_PROTOCOL_OK) {
                std::printf("Session %u closed (result=%u).\n", welcome.session_id,
                            static_cast<unsigned>(received));
                break;
            }
            if (message.type == PROTEUS_DEBUG_MESSAGE_LOG) {
                const auto& log = message.data.log;
                std::printf("[%u ms] [%u] [%s] %s\n", log.timestamp_ms,
                            static_cast<unsigned>(log.severity), log.category, log.message);
            } else if (message.type == PROTEUS_DEBUG_MESSAGE_PERFORMANCE) {
                const auto& sample = message.data.performance;
                std::printf("frame=%u time=%u us draw_calls=%u memory=%u/%u bytes\n",
                    sample.frame_index, sample.frame_time_us, sample.draw_calls,
                    sample.memory_used_bytes, sample.memory_budget_bytes);
            }
        }
        proteus_debug_session_close(session);
    }

    proteus_net_close(listener);
    proteus_net_quit();
    return 0;
}
