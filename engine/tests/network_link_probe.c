#include <proteus/net.h>

int main(void) {
    const int result = proteus_net_init();
    (void)proteus_net_listen_on(0, 0);
    proteus_net_quit();
    return result;
}
