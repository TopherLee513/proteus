#include <proteus/net.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <new>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

struct ProteusNetSocket {
    int socket = -1;
    bool listener = false;
};

namespace {
constexpr std::size_t header_size = 16;
std::string last_error;

void set_error(const char* message) { last_error = message ? message : "network error"; }
void set_errno_error(const char* operation) {
    char message[192]{};
    std::snprintf(message, sizeof(message), "%s: %s", operation, std::strerror(errno));
    set_error(message);
}
void put_u16(uint8_t* out, uint16_t value) {
    out[0] = static_cast<uint8_t>(value >> 8);
    out[1] = static_cast<uint8_t>(value);
}
void put_u32(uint8_t* out, uint32_t value) {
    out[0] = static_cast<uint8_t>(value >> 24);
    out[1] = static_cast<uint8_t>(value >> 16);
    out[2] = static_cast<uint8_t>(value >> 8);
    out[3] = static_cast<uint8_t>(value);
}
uint16_t get_u16(const uint8_t* in) {
    return static_cast<uint16_t>((static_cast<uint16_t>(in[0]) << 8) | in[1]);
}
uint32_t get_u32(const uint8_t* in) {
    return (static_cast<uint32_t>(in[0]) << 24) |
           (static_cast<uint32_t>(in[1]) << 16) |
           (static_cast<uint32_t>(in[2]) << 8) | static_cast<uint32_t>(in[3]);
}
bool valid_stream(const ProteusNetSocket* socket) {
    if (!socket || socket->socket < 0 || socket->listener) {
        set_error("a connected TCP endpoint is required");
        return false;
    }
    return true;
}
ProteusNetSocket* wrap_socket(int fd, bool listener) {
    if (fd < 0) return nullptr;
    auto* result = new (std::nothrow) ProteusNetSocket;
    if (!result) {
        ::close(fd);
        set_error("could not allocate Proteus network endpoint");
        return nullptr;
    }
    result->socket = fd;
    result->listener = listener;
    return result;
}
bool resolve(const char* host, int port, bool passive, sockaddr_in& address) {
    if (port < 1 || port > 65535 || (!passive && (!host || !host[0]))) {
        set_error("invalid TCP host or port");
        return false;
    }
    char service[8]{};
    std::snprintf(service, sizeof(service), "%d", port);
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    if (passive) hints.ai_flags = AI_PASSIVE;
    addrinfo* results = nullptr;
    const int status = getaddrinfo(host, service, &hints, &results);
    if (status != 0 || !results) {
        set_error(status ? gai_strerror(status) : "address resolution returned no result");
        if (results) freeaddrinfo(results);
        return false;
    }
    std::memcpy(&address, results->ai_addr, sizeof(address));
    freeaddrinfo(results);
    return true;
}
int create_listener(const sockaddr_in& address) {
    const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { set_errno_error("socket"); return -1; }
    const int reuse = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0 ||
        ::bind(fd, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) < 0 ||
        ::listen(fd, 8) < 0) {
        set_errno_error("bind/listen");
        ::close(fd);
        return -1;
    }
    const int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) {
        set_errno_error("fcntl listener");
        ::close(fd);
        return -1;
    }
    return fd;
}
bool send_all(int fd, const uint8_t* data, std::size_t size) {
    std::size_t sent = 0;
    while (sent < size) {
        const auto count = ::send(fd, data + sent, size - sent, MSG_NOSIGNAL);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) { set_errno_error("send"); return false; }
        sent += static_cast<std::size_t>(count);
    }
    return true;
}
bool receive_exact(int fd, uint8_t* data, std::size_t size) {
    std::size_t received = 0;
    while (received < size) {
        const auto count = ::recv(fd, data + received, size - received, 0);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) {
            if (count == 0) set_error("remote endpoint closed the TCP connection");
            else set_errno_error("recv");
            return false;
        }
        received += static_cast<std::size_t>(count);
    }
    return true;
}
} // namespace

extern "C" {
int proteus_net_init(void) { last_error.clear(); return 0; }
void proteus_net_quit(void) {}

int proteus_net_resolve(const char* host, int port, char* out, int out_len) {
    last_error.clear();
    if (!out || out_len < INET_ADDRSTRLEN) {
        set_error("IPv4 address output buffer is too small");
        return 1;
    }
    sockaddr_in address{};
    if (!resolve(host, port, false, address) ||
        !inet_ntop(AF_INET, &address.sin_addr, out, static_cast<socklen_t>(out_len))) {
        if (last_error.empty()) set_errno_error("inet_ntop");
        return 1;
    }
    return 0;
}

ProteusNetSocket* proteus_net_open_client(const char* host, int port) {
    last_error.clear();
    sockaddr_in address{};
    if (!resolve(host, port, false, address)) return nullptr;
    const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { set_errno_error("socket"); return nullptr; }
    if (::connect(fd, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) < 0) {
        set_errno_error("connect");
        ::close(fd);
        return nullptr;
    }
    return wrap_socket(fd, false);
}

ProteusNetSocket* proteus_net_listen(int port) {
    last_error.clear();
    sockaddr_in address{};
    if (!resolve(nullptr, port, true, address)) return nullptr;
    return wrap_socket(create_listener(address), true);
}

ProteusNetSocket* proteus_net_listen_on(const char* bind_host, int port) {
    last_error.clear();
    sockaddr_in address{};
    if (!resolve(bind_host, port, false, address)) return nullptr;
    return wrap_socket(create_listener(address), true);
}

ProteusNetSocket* proteus_net_accept(ProteusNetSocket* listener) {
    last_error.clear();
    if (!listener || listener->socket < 0 || !listener->listener) {
        set_error("a TCP listener endpoint is required");
        return nullptr;
    }
    const int fd = ::accept(listener->socket, nullptr, nullptr);
    if (fd < 0) {
        if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)
            set_errno_error("accept");
        return nullptr;
    }
    return wrap_socket(fd, false);
}

int proteus_net_send(ProteusNetSocket* socket, const void* data, int size) {
    last_error.clear();
    if (!valid_stream(socket) || (!data && size != 0) || size < 0) {
        if (last_error.empty()) set_error("invalid send buffer or size");
        return -1;
    }
    if (size == 0) return 0;
    const auto count = ::send(socket->socket, data, static_cast<std::size_t>(size), MSG_NOSIGNAL);
    if (count < 0) set_errno_error("send");
    return static_cast<int>(count);
}

int proteus_net_receive(ProteusNetSocket* socket, void* data, int capacity) {
    last_error.clear();
    if (!valid_stream(socket) || !data || capacity <= 0) {
        if (last_error.empty()) set_error("invalid receive buffer or capacity");
        return -1;
    }
    const auto count = ::recv(socket->socket, data, static_cast<std::size_t>(capacity), 0);
    if (count < 0) set_errno_error("recv");
    return static_cast<int>(count);
}

int proteus_net_send_frame(ProteusNetSocket* socket, uint16_t type, uint32_t sequence,
                           const void* payload, uint32_t payload_size) {
    last_error.clear();
    if (!valid_stream(socket) || (!payload && payload_size) ||
        payload_size > PROTEUS_NET_MAX_FRAME_SIZE) {
        if (last_error.empty()) set_error("invalid frame payload or size exceeds 1 MiB");
        return 1;
    }
    std::array<uint8_t, header_size> header{};
    std::memcpy(header.data(), "PRNT", 4);
    put_u16(header.data() + 4, PROTEUS_NET_PROTOCOL_VERSION);
    put_u16(header.data() + 6, type);
    put_u32(header.data() + 8, sequence);
    put_u32(header.data() + 12, payload_size);
    if (!send_all(socket->socket, header.data(), header.size())) return 1;
    return payload_size && !send_all(socket->socket, static_cast<const uint8_t*>(payload),
                                     payload_size) ? 1 : 0;
}

int proteus_net_receive_frame(ProteusNetSocket* socket, uint16_t* type, uint32_t* sequence,
                              void* payload, uint32_t payload_capacity, uint32_t* payload_size) {
    last_error.clear();
    if (!valid_stream(socket) || !type || !sequence || !payload_size) {
        if (last_error.empty()) set_error("frame output pointers are required");
        return 1;
    }
    std::array<uint8_t, header_size> header{};
    if (!receive_exact(socket->socket, header.data(), header.size())) return 1;
    if (std::memcmp(header.data(), "PRNT", 4) != 0) {
        set_error("invalid Proteus network frame magic"); return 1;
    }
    if (get_u16(header.data() + 4) != PROTEUS_NET_PROTOCOL_VERSION) {
        set_error("unsupported Proteus network protocol version"); return 1;
    }
    const uint32_t size = get_u32(header.data() + 12);
    if (size > PROTEUS_NET_MAX_FRAME_SIZE) {
        set_error("network frame exceeds the 1 MiB payload limit"); return 1;
    }
    *type = get_u16(header.data() + 6);
    *sequence = get_u32(header.data() + 8);
    *payload_size = size;
    if (size > payload_capacity || (!payload && size)) {
        std::array<uint8_t, 1024> discard{};
        std::size_t remaining = size;
        while (remaining) {
            const auto chunk = std::min<std::size_t>(remaining, discard.size());
            if (!receive_exact(socket->socket, discard.data(), chunk)) return 1;
            remaining -= chunk;
        }
        set_error("frame payload output buffer is too small; required size returned");
        return 2;
    }
    return size && !receive_exact(socket->socket, static_cast<uint8_t*>(payload), size) ? 1 : 0;
}

void proteus_net_close(ProteusNetSocket* socket) {
    if (!socket) return;
    if (socket->socket >= 0) ::close(socket->socket);
    delete socket;
}

int proteus_net_connect(const char* host, int port) {
    auto* socket = proteus_net_open_client(host, port);
    if (!socket) return 1;
    proteus_net_close(socket);
    return 0;
}

const char* proteus_net_error(void) { return last_error.c_str(); }
} // extern "C"
