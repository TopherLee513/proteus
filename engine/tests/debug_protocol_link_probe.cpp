#include <proteus/debug_protocol.h>

#include <cstring>

int main() {
    ProteusDebugHello hello{};
    hello.minimum_version = PROTEUS_DEBUG_PROTOCOL_VERSION;
    hello.maximum_version = PROTEUS_DEBUG_PROTOCOL_VERSION;
    std::strcpy(hello.platform, "target");
    std::strcpy(hello.build_id, "link-probe");
    std::strcpy(hello.sdk_id, "selected-sdk");
    std::strcpy(hello.pairing_token, "0123456789abcdef");
    ProteusDebugWelcome welcome{};
    return proteus_debug_negotiate(&hello, hello.pairing_token,
        PROTEUS_DEBUG_PROTOCOL_VERSION, 1, &welcome) != PROTEUS_DEBUG_PROTOCOL_OK ||
        !welcome.accepted;
}
