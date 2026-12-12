#include <proteus/core.h>
#include <cstdint>
const char *proteus_version(void) { return PROTEUS_ENGINE_VERSION; }
int proteus_is_little_endian(void) {
    const std::uint16_t value = 1;
    return *reinterpret_cast<const unsigned char *>(&value) == 1;
}
