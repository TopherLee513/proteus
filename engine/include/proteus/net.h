#ifndef PROTEUS_NET_H
#define PROTEUS_NET_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/** Opaque TCP endpoint. Close every endpoint before calling proteus_net_quit. */
typedef struct ProteusNetSocket ProteusNetSocket;
#define PROTEUS_NET_PROTOCOL_VERSION 1
#define PROTEUS_NET_MAX_FRAME_SIZE (1024u * 1024u)
int proteus_net_init(void);
void proteus_net_quit(void);
/* Resolve host:port into the numeric address written to out. Returns 0 on success. */
int proteus_net_resolve(const char *host, int port, char *out, int out_len);
/** Open a persistent TCP client connection. Connect may block. */
ProteusNetSocket *proteus_net_open_client(const char *host, int port);
/** Bind a TCP listener. Accept is nonblocking and returns NULL when no client waits. */
ProteusNetSocket *proteus_net_listen(int port);
/** Bind to a specific local address where the backend supports it. Use
 * 127.0.0.1 for a local-only service; use an explicit LAN address to permit
 * external connections. SDL_net can only bind wildcard (0.0.0.0); it returns
 * an error for specific addresses. Accept remains nonblocking.
 */
ProteusNetSocket *proteus_net_listen_on(const char *bind_host, int port);
ProteusNetSocket *proteus_net_accept(ProteusNetSocket *listener);
/** Send or receive raw bytes. Calls may block and can transfer fewer bytes than requested. */
int proteus_net_send(ProteusNetSocket *socket, const void *data, int size);
int proteus_net_receive(ProteusNetSocket *socket, void *data, int capacity);
/** Send a version 1 frame: PRNT magic, version, type, sequence, payload length (big endian), payload. */
int proteus_net_send_frame(ProteusNetSocket *socket, uint16_t type, uint32_t sequence,
                           const void *payload, uint32_t payload_size);
/**
 * Receive one complete frame. This call blocks until the header and declared payload arrive or
 * the connection closes. On a too-small output buffer, payload_size receives the required size;
 * the frame has been consumed and the stream remains synchronized.
 */
int proteus_net_receive_frame(ProteusNetSocket *socket, uint16_t *type, uint32_t *sequence,
                              void *payload, uint32_t payload_capacity, uint32_t *payload_size);
void proteus_net_close(ProteusNetSocket *socket);
/** Deprecated compatibility probe: opens and immediately closes one connection. */
int proteus_net_connect(const char *host, int port);
/** Process-global most recent network error text; read before the next network call. */
const char *proteus_net_error(void);
#ifdef __cplusplus
}
#endif
#endif
