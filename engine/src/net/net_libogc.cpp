#include <proteus/net.h>
#include <proteus/endian.h>

#include <network.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <new>
#include <string>

struct ProteusNetSocket { s32 socket = -1; bool listener = false; };

namespace {
constexpr std::size_t header_size = 16;
std::string last_error;
bool network_initialized = false;

void set_error(const char *message) { last_error = message ? message : "libogc network error"; }
void set_net_error(const char *operation, s32 code) {
    char message[128]{};
    std::snprintf(message, sizeof(message), "%s failed (libogc error %d)", operation,
                  static_cast<int>(code));
    set_error(message);
}
bool resolve(const char *host, int port, bool passive, sockaddr_in &address) {
    if (port < 1 || port > 65535 || (!passive && (!host || !host[0]))) {
        set_error("invalid TCP host or port");
        return false;
    }
    address = {};
    address.sin_family = AF_INET;
    address.sin_port = htons(static_cast<u16>(port));
    if (passive) {
        address.sin_addr.s_addr = INADDR_ANY;
        return true;
    }
    in_addr parsed{};
    if (inet_aton(host, &parsed) != 0) {
        address.sin_addr = parsed;
        return true;
    }
    hostent *entry = net_gethostbyname(host);
    if (!entry || !entry->h_addr_list || !entry->h_addr_list[0]) {
        set_error("libogc could not resolve the host name");
        return false;
    }
    std::memcpy(&address.sin_addr, entry->h_addr_list[0], sizeof(address.sin_addr));
    return true;
}
ProteusNetSocket *wrap_socket(s32 fd, bool listener) {
    if (fd < 0) { set_net_error("socket operation", fd); return nullptr; }
    auto *result = new (std::nothrow) ProteusNetSocket;
    if (!result) {
        net_close(fd);
        set_error("could not allocate Proteus network endpoint");
        return nullptr;
    }
    result->socket = fd;
    result->listener = listener;
    return result;
}
bool valid_stream(const ProteusNetSocket *socket) {
    if (!socket || socket->socket < 0 || socket->listener) {
        set_error("a connected TCP endpoint is required");
        return false;
    }
    return true;
}
bool send_all(s32 fd, const u8 *data, std::size_t size) {
    std::size_t sent = 0;
    while (sent < size) {
        const s32 count = net_send(fd, data + sent,
            static_cast<s32>(std::min<std::size_t>(size - sent, 0x7fffffff)), 0);
        if (count <= 0) { set_net_error("net_send", count); return false; }
        sent += static_cast<std::size_t>(count);
    }
    return true;
}
bool receive_exact(s32 fd, u8 *data, std::size_t size) {
    std::size_t received = 0;
    while (received < size) {
        const s32 count = net_recv(fd, data + received,
            static_cast<s32>(std::min<std::size_t>(size - received, 0x7fffffff)), 0);
        if (count <= 0) { set_net_error("net_recv", count); return false; }
        received += static_cast<std::size_t>(count);
    }
    return true;
}
s32 create_listener(const sockaddr_in &address) {
    const s32 fd = net_socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { set_net_error("net_socket", fd); return -1; }
    const s32 reuse = 1;
    if (net_setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0 ||
        net_bind(fd, reinterpret_cast<sockaddr *>(const_cast<sockaddr_in *>(&address)),
                 sizeof(address)) < 0 || net_listen(fd, 4) < 0) {
        set_error("libogc bind/listen failed");
        net_close(fd);
        return -1;
    }
    return fd;
}
} // namespace

extern "C" {
int proteus_net_init(void) {
    last_error.clear();
    if (network_initialized) return 0;
    const s32 status = net_init();
    if (status < 0) { set_net_error("net_init", status); return 1; }
    network_initialized = true;
    return 0;
}
void proteus_net_quit(void) {
    if (!network_initialized) return;
    net_deinit();
    network_initialized = false;
}
int proteus_net_resolve(const char *host, int port, char *out, int out_len) {
    last_error.clear();
    sockaddr_in address{};
    if (!out || out_len < INET_ADDRSTRLEN || !resolve(host, port, false, address)) {
        if (last_error.empty()) set_error("IPv4 output buffer is too small");
        return 1;
    }
    if (!inet_ntop(AF_INET, &address.sin_addr, out, static_cast<socklen_t>(out_len))) {
        set_error("could not format IPv4 address");
        return 1;
    }
    return 0;
}
ProteusNetSocket *proteus_net_open_client(const char *host, int port) {
    last_error.clear();
    sockaddr_in address{};
    if (!resolve(host, port, false, address)) return nullptr;
    const s32 fd = net_socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { set_net_error("net_socket", fd); return nullptr; }
    if (net_connect(fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)) < 0) {
        set_error("libogc net_connect failed");
        net_close(fd);
        return nullptr;
    }
    return wrap_socket(fd, false);
}
ProteusNetSocket *proteus_net_listen(int port) {
    last_error.clear();
    sockaddr_in address{};
    if (!resolve(nullptr, port, true, address)) return nullptr;
    return wrap_socket(create_listener(address), true);
}
ProteusNetSocket *proteus_net_listen_on(const char *bind_host, int port) {
    last_error.clear();
    sockaddr_in address{};
    if (!resolve(bind_host, port, false, address)) return nullptr;
    return wrap_socket(create_listener(address), true);
}
ProteusNetSocket *proteus_net_accept(ProteusNetSocket *listener) {
    last_error.clear();
    if (!listener || listener->socket < 0 || !listener->listener) {
        set_error("a TCP listener endpoint is required");
        return nullptr;
    }
    fd_set read_set;
    FD_ZERO(&read_set);
    FD_SET(listener->socket, &read_set);
    timeval timeout{};
    const s32 ready = net_select(listener->socket + 1, &read_set, nullptr, nullptr, &timeout);
    if (ready <= 0 || !FD_ISSET(listener->socket, &read_set)) return nullptr;
    const s32 accepted = net_accept(listener->socket, nullptr, nullptr);
    return accepted < 0 ? nullptr : wrap_socket(accepted, false);
}
int proteus_net_send(ProteusNetSocket *socket, const void *data, int size) {
    last_error.clear();
    if (!valid_stream(socket) || (!data && size) || size < 0) {
        if (last_error.empty()) set_error("invalid send buffer or size");
        return -1;
    }
    if (!size) return 0;
    const s32 count = net_send(socket->socket, data, size, 0);
    if (count < 0) set_net_error("net_send", count);
    return count;
}
int proteus_net_receive(ProteusNetSocket *socket, void *data, int capacity) {
    last_error.clear();
    if (!valid_stream(socket) || !data || capacity <= 0) {
        if (last_error.empty()) set_error("invalid receive buffer or capacity");
        return -1;
    }
    const s32 count = net_recv(socket->socket, data, capacity, 0);
    if (count < 0) set_net_error("net_recv", count);
    return count;
}
int proteus_net_send_frame(ProteusNetSocket *socket, uint16_t type, uint32_t sequence,
                           const void *payload, uint32_t size) {
    last_error.clear();
    if (!valid_stream(socket) || (!payload && size) || size > PROTEUS_NET_MAX_FRAME_SIZE) {
        if (last_error.empty()) set_error("invalid frame payload or size exceeds 1 MiB");
        return 1;
    }
    std::array<u8, header_size> header{};
    std::memcpy(header.data(), "PRNT", 4);
    proteus_write_be16(header.data() + 4, PROTEUS_NET_PROTOCOL_VERSION);
    proteus_write_be16(header.data() + 6, type);
    proteus_write_be32(header.data() + 8, sequence);
    proteus_write_be32(header.data() + 12, size);
    if (!send_all(socket->socket, header.data(), header.size())) return 1;
    return size && !send_all(socket->socket, static_cast<const u8 *>(payload), size) ? 1 : 0;
}
int proteus_net_receive_frame(ProteusNetSocket *socket, uint16_t *type, uint32_t *sequence,
                              void *payload, uint32_t capacity, uint32_t *payload_size) {
    last_error.clear();
    if (!valid_stream(socket) || !type || !sequence || !payload_size) {
        if (last_error.empty()) set_error("frame output pointers are required");
        return 1;
    }
    std::array<u8, header_size> header{};
    if (!receive_exact(socket->socket, header.data(), header.size())) return 1;
    if (std::memcmp(header.data(), "PRNT", 4) != 0) { set_error("invalid Proteus frame magic"); return 1; }
    if (proteus_read_be16(header.data() + 4) != PROTEUS_NET_PROTOCOL_VERSION) {
        set_error("unsupported Proteus network protocol version"); return 1;
    }
    const u32 size = proteus_read_be32(header.data() + 12);
    if (size > PROTEUS_NET_MAX_FRAME_SIZE) { set_error("network frame exceeds 1 MiB"); return 1; }
    *type = proteus_read_be16(header.data() + 6);
    *sequence = proteus_read_be32(header.data() + 8);
    *payload_size = size;
    if (size > capacity || (!payload && size)) {
        std::array<u8, 1024> discard{};
        std::size_t remaining = size;
        while (remaining) {
            const auto chunk = std::min<std::size_t>(remaining, discard.size());
            if (!receive_exact(socket->socket, discard.data(), chunk)) return 1;
            remaining -= chunk;
        }
        set_error("frame payload buffer is too small; required size returned");
        return 2;
    }
    return size && !receive_exact(socket->socket, static_cast<u8 *>(payload), size) ? 1 : 0;
}
void proteus_net_close(ProteusNetSocket *socket) {
    if (!socket) return;
    if (socket->socket >= 0) net_close(socket->socket);
    delete socket;
}
int proteus_net_connect(const char *host, int port) {
    auto *socket = proteus_net_open_client(host, port);
    if (!socket) return 1;
    proteus_net_close(socket);
    return 0;
}
const char *proteus_net_error(void) { return last_error.c_str(); }
} // extern "C"
