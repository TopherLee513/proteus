#ifndef PROTEUS_NET_H
#define PROTEUS_NET_H
#ifdef __cplusplus
extern "C" {
#endif
int proteus_net_init(void);
void proteus_net_quit(void);
/* Resolve host:port into the numeric address written to out. Returns 0 on success. */
int proteus_net_resolve(const char *host, int port, char *out, int out_len);
/** Open and immediately close a TCP connection; may block during connect.
 * @param host Hostname or numeric address.
 * @param port TCP port in the range 1-65535.
 * @return 0 when connected, nonzero on validation, resolution, or connect failure.
 */
int proteus_net_connect(const char *host, int port);
const char *proteus_net_error(void);
#ifdef __cplusplus
}
#endif
#endif
