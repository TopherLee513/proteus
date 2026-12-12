#include <proteus/net.h>
#include <SDL_net.h>
#include <stdio.h>
static const char *net_error;
const char *proteus_net_error(void) { return net_error ? net_error : ""; }
int proteus_net_init(void) {
    net_error = NULL;
    if (SDLNet_Init() != 0) { net_error = SDLNet_GetError(); return 1; }
    return 0;
}
void proteus_net_quit(void) { SDLNet_Quit(); }
int proteus_net_connect(const char *host, int port) {
    IPaddress address;
    TCPsocket socket;
    net_error = NULL;
    if (!host || !host[0] || port < 1 || port > 65535) {
        net_error = "invalid TCP host or port";
        return 1;
    }
    if (SDLNet_ResolveHost(&address, host, (Uint16)port) != 0) {
        net_error = SDLNet_GetError();
        return 1;
    }
    socket = SDLNet_TCP_Open(&address);
    if (!socket) {
        net_error = SDLNet_GetError();
        return 1;
    }
    SDLNet_TCP_Close(socket);
    return 0;
}
int proteus_net_resolve(const char *host, int port, char *out, int out_len) {
    IPaddress address;
    Uint32 ip;
    int n;
    net_error = NULL;
    if (!out || out_len < 8) { net_error = "address buffer is too small"; return 1; }
    if (SDLNet_ResolveHost(&address, host, (Uint16)port) != 0) { net_error = SDLNet_GetError(); return 1; }
    ip = SDL_SwapBE32(address.host);
    n = snprintf(out, (size_t)out_len, "%u.%u.%u.%u", (ip >> 24) & 255u, (ip >> 16) & 255u, (ip >> 8) & 255u, ip & 255u);
    if (n < 0 || n >= out_len) { net_error = "address buffer is too small"; return 1; }
    return 0;
}
