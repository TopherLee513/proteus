#include <proteus/net.h>
#include <SDL_net.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <new>
#include <string>

struct ProteusNetSocket { TCPsocket socket = nullptr; bool listener = false; };

namespace {
constexpr std::size_t header_size = 16;
// SDL_net and this error slot are managed per process. Callers should keep a
// socket on one thread and read this value before issuing another operation.
std::string last_error;

void set_error(const char *message) { last_error = message ? message : "network error"; }
void set_sdl_error() { set_error(SDLNet_GetError()); }
void put_u16(Uint8 *out, std::uint16_t n) { out[0] = static_cast<Uint8>(n >> 8); out[1] = static_cast<Uint8>(n); }
void put_u32(Uint8 *out, std::uint32_t n) {
    out[0] = static_cast<Uint8>(n >> 24); out[1] = static_cast<Uint8>(n >> 16);
    out[2] = static_cast<Uint8>(n >> 8); out[3] = static_cast<Uint8>(n);
}
std::uint16_t get_u16(const Uint8 *in) {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(in[0]) << 8) | in[1]);
}
std::uint32_t get_u32(const Uint8 *in) {
    return (static_cast<std::uint32_t>(in[0]) << 24) |
           (static_cast<std::uint32_t>(in[1]) << 16) |
           (static_cast<std::uint32_t>(in[2]) << 8) | static_cast<std::uint32_t>(in[3]);
}
bool send_all(TCPsocket socket, const Uint8 *data, std::size_t size) {
    std::size_t sent = 0;
    while (sent < size) {
        const int count = SDLNet_TCP_Send(socket, data + sent,
            static_cast<int>(std::min<std::size_t>(size - sent, 0x7fffffff)));
        if (count <= 0) { set_sdl_error(); return false; }
        sent += static_cast<std::size_t>(count);
    }
    return true;
}
bool receive_exact(TCPsocket socket, Uint8 *data, std::size_t size) {
    std::size_t received = 0;
    while (received < size) {
        const int count = SDLNet_TCP_Recv(socket, data + received,
            static_cast<int>(std::min<std::size_t>(size - received, 0x7fffffff)));
        if (count <= 0) { set_sdl_error(); return false; }
        received += static_cast<std::size_t>(count);
    }
    return true;
}
ProteusNetSocket *wrap_socket(TCPsocket socket, bool listener) {
    if (!socket) { set_sdl_error(); return nullptr; }
    auto *result = new (std::nothrow) ProteusNetSocket;
    if (!result) { SDLNet_TCP_Close(socket); set_error("could not allocate Proteus network endpoint"); return nullptr; }
    result->socket = socket; result->listener = listener; return result;
}
bool valid_stream(const ProteusNetSocket *socket) {
    if (!socket || !socket->socket || socket->listener) { set_error("a connected TCP endpoint is required"); return false; }
    return true;
}
} // namespace

extern "C" {
int proteus_net_init(void) {
    last_error.clear();
    if (SDLNet_Init() != 0) { set_sdl_error(); return 1; }
    return 0;
}
void proteus_net_quit(void) { SDLNet_Quit(); }

int proteus_net_resolve(const char *host, int port, char *out, int out_len) {
    IPaddress address{}; last_error.clear();
    if (!host || !host[0] || port < 1 || port > 65535 || !out || out_len < 8) {
        set_error("invalid host, port, or address output buffer"); return 1;
    }
    if (SDLNet_ResolveHost(&address, host, static_cast<Uint16>(port)) != 0) { set_sdl_error(); return 1; }
    const Uint32 ip = SDL_SwapBE32(address.host);
    const int count = std::snprintf(out, static_cast<std::size_t>(out_len), "%u.%u.%u.%u",
        static_cast<unsigned>((ip >> 24) & 255u), static_cast<unsigned>((ip >> 16) & 255u),
        static_cast<unsigned>((ip >> 8) & 255u), static_cast<unsigned>(ip & 255u));
    if (count < 0 || count >= out_len) { set_error("address output buffer is too small"); return 1; }
    return 0;
}
ProteusNetSocket *proteus_net_open_client(const char *host, int port) {
    IPaddress address{}; last_error.clear();
    if (!host || !host[0] || port < 1 || port > 65535) { set_error("invalid TCP host or port"); return nullptr; }
    if (SDLNet_ResolveHost(&address, host, static_cast<Uint16>(port)) != 0) { set_sdl_error(); return nullptr; }
    return wrap_socket(SDLNet_TCP_Open(&address), false);
}
ProteusNetSocket *proteus_net_listen(int port) {
    IPaddress address{}; last_error.clear();
    if (port < 1 || port > 65535) { set_error("listener port must be in the range 1-65535"); return nullptr; }
    if (SDLNet_ResolveHost(&address, nullptr, static_cast<Uint16>(port)) != 0) { set_sdl_error(); return nullptr; }
    return wrap_socket(SDLNet_TCP_Open(&address), true);
}
ProteusNetSocket *proteus_net_listen_on(const char *bind_host, int port) {
    last_error.clear();
    if (!bind_host || !bind_host[0] || port < 1 || port > 65535) {
        set_error("listener bind address and port are required"); return nullptr;
    }
    if (std::strcmp(bind_host, "0.0.0.0") == 0) {
        return proteus_net_listen(port);
    }
    set_error("SDL_net cannot bind a server to a specific local address");
    return nullptr;
}
ProteusNetSocket *proteus_net_accept(ProteusNetSocket *listener) {
    last_error.clear();
    if (!listener || !listener->socket || !listener->listener) { set_error("a TCP listener endpoint is required"); return nullptr; }
    TCPsocket accepted = SDLNet_TCP_Accept(listener->socket);
    if (!accepted) return nullptr; // No pending client is the normal polling result.
    return wrap_socket(accepted, false);
}
int proteus_net_send(ProteusNetSocket *socket, const void *data, int size) {
    last_error.clear();
    if (!valid_stream(socket) || (!data && size != 0) || size < 0) {
        if (last_error.empty()) set_error("invalid send buffer or size");
        return -1;
    }
    if (!size) return 0;
    const int count = SDLNet_TCP_Send(socket->socket, data, size);
    if (count <= 0) set_sdl_error();
    return count;
}
int proteus_net_receive(ProteusNetSocket *socket, void *data, int capacity) {
    last_error.clear();
    if (!valid_stream(socket) || !data || capacity <= 0) {
        if (last_error.empty()) set_error("invalid receive buffer or capacity");
        return -1;
    }
    const int count = SDLNet_TCP_Recv(socket->socket, data, capacity);
    if (count <= 0) set_sdl_error();
    return count;
}
int proteus_net_send_frame(ProteusNetSocket *socket, uint16_t type, uint32_t sequence,
                           const void *payload, uint32_t payload_size) {
    last_error.clear();
    if (!valid_stream(socket) || (!payload && payload_size) || payload_size > PROTEUS_NET_MAX_FRAME_SIZE) {
        if (last_error.empty()) set_error("invalid frame payload or size exceeds 1 MiB");
        return 1;
    }
    std::array<Uint8, header_size> header{};
    header[0] = 'P'; header[1] = 'R'; header[2] = 'N'; header[3] = 'T';
    put_u16(header.data() + 4, PROTEUS_NET_PROTOCOL_VERSION); put_u16(header.data() + 6, type);
    put_u32(header.data() + 8, sequence); put_u32(header.data() + 12, payload_size);
    if (!send_all(socket->socket, header.data(), header.size())) return 1;
    return payload_size && !send_all(socket->socket, static_cast<const Uint8 *>(payload), payload_size) ? 1 : 0;
}
int proteus_net_receive_frame(ProteusNetSocket *socket, uint16_t *type, uint32_t *sequence,
                              void *payload, uint32_t payload_capacity, uint32_t *payload_size) {
    last_error.clear();
    if (!valid_stream(socket) || !type || !sequence || !payload_size) {
        if (last_error.empty()) set_error("frame output pointers are required");
        return 1;
    }
    std::array<Uint8, header_size> header{};
    if (!receive_exact(socket->socket, header.data(), header.size())) return 1;
    if (std::memcmp(header.data(), "PRNT", 4) != 0) { set_error("invalid Proteus network frame magic"); return 1; }
    if (get_u16(header.data() + 4) != PROTEUS_NET_PROTOCOL_VERSION) { set_error("unsupported Proteus network protocol version"); return 1; }
    const std::uint32_t size = get_u32(header.data() + 12);
    if (size > PROTEUS_NET_MAX_FRAME_SIZE) { set_error("network frame exceeds the 1 MiB payload limit"); return 1; }
    *type = get_u16(header.data() + 6); *sequence = get_u32(header.data() + 8); *payload_size = size;
    if (size > payload_capacity || (!payload && size)) {
        std::array<Uint8, 1024> discard{};
        std::size_t remaining = size;
        while (remaining) {
            const auto chunk = std::min<std::size_t>(remaining, discard.size());
            if (!receive_exact(socket->socket, discard.data(), chunk)) return 1;
            remaining -= chunk;
        }
        set_error("frame payload output buffer is too small; required size returned");
        return 2;
    }
    if (size && !receive_exact(socket->socket, static_cast<Uint8 *>(payload), size)) return 1;
    return 0;
}
void proteus_net_close(ProteusNetSocket *socket) {
    if (!socket) return;
    if (socket->socket) SDLNet_TCP_Close(socket->socket);
    delete socket;
}
int proteus_net_connect(const char *host, int port) {
    auto *socket = proteus_net_open_client(host, port);
    if (!socket) return 1;
    proteus_net_close(socket); return 0;
}
const char *proteus_net_error(void) { return last_error.c_str(); }
} // extern "C"
