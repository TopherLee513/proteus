#include <proteus/net.h>

int main(void) {
    const int result = proteus_net_init();
    proteus_net_quit();
    return result;
}
