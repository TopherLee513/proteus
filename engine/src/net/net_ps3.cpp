#include <proteus/net.h>

#include <net/net.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <new>
#include <string>

struct ProteusNetSocket { int socket = -1; bool listener = false; };

namespace {
constexpr std::size_t header_size = 16;
std::string last_error;
bool network_initialized = false;
void set_error(const char *message) { last_error = message ? message : "PS3 network error"; }
void set_net_error(const char *operation) {
    const int *error = netErrnoLoc();
    char message[96]{};
    ::snprintf(message, sizeof(message), "%s failed (PSL1GHT net error %d)", operation, error ? *error : -1);
    set_error(message);
}
void put_u16(std::uint8_t *out, std::uint16_t n) { out[0] = static_cast<std::uint8_t>(n >> 8); out[1] = static_cast<std::uint8_t>(n); }
void put_u32(std::uint8_t *out, std::uint32_t n) {
    out[0] = static_cast<std::uint8_t>(n >> 24); out[1] = static_cast<std::uint8_t>(n >> 16);
    out[2] = static_cast<std::uint8_t>(n >> 8); out[3] = static_cast<std::uint8_t>(n);
}
std::uint16_t get_u16(const std::uint8_t *in) {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(in[0]) << 8) | in[1]);
}
std::uint32_t get_u32(const std::uint8_t *in) {
    return (static_cast<std::uint32_t>(in[0]) << 24) | (static_cast<std::uint32_t>(in[1]) << 16) |
           (static_cast<std::uint32_t>(in[2]) << 8) | static_cast<std::uint32_t>(in[3]);
}
bool send_all(int socket, const std::uint8_t *data, std::size_t size) {
    std::size_t sent = 0;
    while (sent < size) {
        const auto count = netSend(socket, data + sent, std::min<std::size_t>(size - sent, 0x7fffffff), 0);
        if (count <= 0) { set_net_error("netSend"); return false; }
        sent += static_cast<std::size_t>(count);
    }
    return true;
}
bool receive_exact(int socket, std::uint8_t *data, std::size_t size) {
    std::size_t received = 0;
    while (received < size) {
        const auto count = netRecv(socket, data + received, std::min<std::size_t>(size - received, 0x7fffffff), 0);
        if (count <= 0) { set_net_error("netRecv"); return false; }
        received += static_cast<std::size_t>(count);
    }
    return true;
}
ProteusNetSocket *wrap_socket(int fd, bool listener) {
    if (fd < 0) { set_net_error("socket operation"); return nullptr; }
    auto *result = new (std::nothrow) ProteusNetSocket;
    if (!result) { netClose(fd); set_error("could not allocate Proteus network endpoint"); return nullptr; }
    result->socket = fd; result->listener = listener; return result;
}
bool valid_stream(const ProteusNetSocket *socket) {
    if (!socket || socket->socket < 0 || socket->listener) { set_error("a connected TCP endpoint is required"); return false; }
    return true;
}
bool parse_ipv4(const char *host, in_addr_t &address) {
    struct in_addr parsed{};
    if (!host || !inet_aton(host, &parsed)) { set_error("PS3 networking currently accepts numeric IPv4 addresses only"); return false; }
    address = parsed.s_addr;
    return true;
}
} // namespace

extern "C" {
int proteus_net_init(void) {
    last_error.clear();
    if (network_initialized) return 0;
    if (netInitialize() < 0) { set_net_error("netInitialize"); return 1; }
    network_initialized = true;
    return 0;
}
void proteus_net_quit(void) {
    if (!network_initialized) return;
    netDeinitialize(); network_initialized = false;
}
int proteus_net_resolve(const char *host, int port, char *out, int out_len) {
    last_error.clear(); in_addr_t ip = 0;
    if (!parse_ipv4(host, ip) || port < 1 || port > 65535 || !out || out_len < INET_ADDRSTRLEN) {
        if (last_error.empty()) set_error("invalid port or IPv4 output buffer"); return 1;
    }
    if (!inet_ntop(AF_INET, &ip, out, static_cast<socklen_t>(out_len))) { set_error("could not format IPv4 address"); return 1; }
    return 0;
}
ProteusNetSocket *proteus_net_open_client(const char *host, int port) {
    last_error.clear(); in_addr_t ip = 0;
    if (!parse_ipv4(host, ip) || port < 1 || port > 65535) {
        if (last_error.empty()) set_error("invalid TCP port"); return nullptr;
    }
    const int fd = netSocket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { set_net_error("netSocket"); return nullptr; }
    sockaddr_in address{}; address.sin_len = sizeof(address); address.sin_family = AF_INET;
    address.sin_port = static_cast<in_port_t>(port); address.sin_addr.s_addr = ip;
    if (netConnect(fd, reinterpret_cast<const sockaddr *>(&address), sizeof(address)) < 0) {
        set_net_error("netConnect"); netClose(fd); return nullptr;
    }
    return wrap_socket(fd, false);
}
ProteusNetSocket *proteus_net_listen(int port) {
    last_error.clear();
    if (port < 1 || port > 65535) { set_error("listener port must be in the range 1-65535"); return nullptr; }
    const int fd = netSocket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { set_net_error("netSocket"); return nullptr; }
    sockaddr_in address{}; address.sin_len = sizeof(address); address.sin_family = AF_INET;
    address.sin_port = static_cast<in_port_t>(port); address.sin_addr.s_addr = INADDR_ANY;
    if (netBind(fd, reinterpret_cast<const sockaddr *>(&address), sizeof(address)) < 0 || netListen(fd, 8) < 0) {
        set_net_error("netBind/netListen"); netClose(fd); return nullptr;
    }
    return wrap_socket(fd, true);
}
ProteusNetSocket *proteus_net_listen_on(const char *bind_host, int port) {
    last_error.clear();
    in_addr_t ip = 0;
    if (!parse_ipv4(bind_host, ip) || port < 1 || port > 65535) {
        if (last_error.empty()) set_error("invalid listener port");
        return nullptr;
    }
    const int fd = netSocket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { set_net_error("netSocket"); return nullptr; }
    sockaddr_in address{}; address.sin_len = sizeof(address); address.sin_family = AF_INET;
    address.sin_port = static_cast<in_port_t>(port); address.sin_addr.s_addr = ip;
    if (netBind(fd, reinterpret_cast<const sockaddr *>(&address), sizeof(address)) < 0 ||
        netListen(fd, 8) < 0) {
        set_net_error("netBind/netListen"); netClose(fd); return nullptr;
    }
    return wrap_socket(fd, true);
}
ProteusNetSocket *proteus_net_accept(ProteusNetSocket *listener) {
    last_error.clear();
    if (!listener || listener->socket < 0 || !listener->listener) { set_error("a TCP listener endpoint is required"); return nullptr; }
    pollfd ready{}; ready.fd = listener->socket; ready.events = POLLIN;
    const int polled = netPoll(&ready, 1, 0);
    if (polled < 0) { set_net_error("netPoll"); return nullptr; }
    if (polled == 0 || !(ready.revents & POLLIN)) return nullptr;
    const int accepted = netAccept(listener->socket, nullptr, nullptr);
    if (accepted < 0) { set_net_error("netAccept"); return nullptr; }
    return wrap_socket(accepted, false);
}
int proteus_net_send(ProteusNetSocket *socket, const void *data, int size) {
    last_error.clear();
    if (!valid_stream(socket) || (!data && size) || size < 0) { if (last_error.empty()) set_error("invalid send buffer or size"); return -1; }
    if (!size) return 0;
    const auto count = netSend(socket->socket, data, static_cast<std::size_t>(size), 0);
    if (count <= 0) set_net_error("netSend"); return static_cast<int>(count);
}
int proteus_net_receive(ProteusNetSocket *socket, void *data, int capacity) {
    last_error.clear();
    if (!valid_stream(socket) || !data || capacity <= 0) { if (last_error.empty()) set_error("invalid receive buffer or capacity"); return -1; }
    const auto count = netRecv(socket->socket, data, static_cast<std::size_t>(capacity), 0);
    if (count <= 0) set_net_error("netRecv"); return static_cast<int>(count);
}
int proteus_net_send_frame(ProteusNetSocket *socket, uint16_t type, uint32_t sequence, const void *payload, uint32_t size) {
    last_error.clear();
    if (!valid_stream(socket) || (!payload && size) || size > PROTEUS_NET_MAX_FRAME_SIZE) { if (last_error.empty()) set_error("invalid frame payload or size exceeds 1 MiB"); return 1; }
    std::array<std::uint8_t, header_size> header{}; std::memcpy(header.data(), "PRNT", 4);
    put_u16(header.data() + 4, PROTEUS_NET_PROTOCOL_VERSION); put_u16(header.data() + 6, type);
    put_u32(header.data() + 8, sequence); put_u32(header.data() + 12, size);
    if (!send_all(socket->socket, header.data(), header.size())) return 1;
    return size && !send_all(socket->socket, static_cast<const std::uint8_t *>(payload), size) ? 1 : 0;
}
int proteus_net_receive_frame(ProteusNetSocket *socket, uint16_t *type, uint32_t *sequence, void *payload,
                              uint32_t capacity, uint32_t *payload_size) {
    last_error.clear();
    if (!valid_stream(socket) || !type || !sequence || !payload_size) { if (last_error.empty()) set_error("frame output pointers are required"); return 1; }
    std::array<std::uint8_t, header_size> header{};
    if (!receive_exact(socket->socket, header.data(), header.size())) return 1;
    if (std::memcmp(header.data(), "PRNT", 4) != 0) { set_error("invalid Proteus network frame magic"); return 1; }
    if (get_u16(header.data() + 4) != PROTEUS_NET_PROTOCOL_VERSION) { set_error("unsupported Proteus network protocol version"); return 1; }
    const std::uint32_t size = get_u32(header.data() + 12);
    if (size > PROTEUS_NET_MAX_FRAME_SIZE) { set_error("network frame exceeds the 1 MiB payload limit"); return 1; }
    *type = get_u16(header.data() + 6); *sequence = get_u32(header.data() + 8); *payload_size = size;
    if (size > capacity || (!payload && size)) {
        std::array<std::uint8_t, 1024> discard{};
        std::size_t remaining = size;
        while (remaining) {
            const auto chunk = std::min<std::size_t>(remaining, discard.size());
            if (!receive_exact(socket->socket, discard.data(), chunk)) return 1;
            remaining -= chunk;
        }
        set_error("frame payload output buffer is too small; required size returned"); return 2;
    }
    if (size && !receive_exact(socket->socket, static_cast<std::uint8_t *>(payload), size)) return 1;
    return 0;
}
void proteus_net_close(ProteusNetSocket *socket) { if (socket) { if (socket->socket >= 0) netClose(socket->socket); delete socket; } }
int proteus_net_connect(const char *host, int port) {
    auto *socket = proteus_net_open_client(host, port); if (!socket) return 1; proteus_net_close(socket); return 0;
}
const char *proteus_net_error(void) { return last_error.c_str(); }
} // extern "C"
