#include <proteus/endian.h>

int main(void) {
    uint8_t bytes[9];
    proteus_write_be64(bytes + 1, UINT64_C(0x1122334455667788));
    return proteus_read_be64(bytes + 1) == UINT64_C(0x1122334455667788) ? 0 : 1;
}
