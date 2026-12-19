#include <proteus/net.h>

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
    proteus_net_close(server); proteus_net_close(client); proteus_net_close(listener); proteus_net_quit();
    return 0;
}
