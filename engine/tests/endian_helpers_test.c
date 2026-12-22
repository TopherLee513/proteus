#include <proteus/endian.h>

#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    uint8_t storage[32];
    memset(storage, 0xcc, sizeof(storage));
    uint8_t* unaligned = storage + 1;

    proteus_write_be16(unaligned, UINT16_C(0x1234));
    proteus_write_be32(unaligned + 2, UINT32_C(0x89abcdef));
    proteus_write_be64(unaligned + 6, UINT64_C(0x0123456789abcdef));
    proteus_write_le16(unaligned + 14, UINT16_C(0x1234));
    proteus_write_le32(unaligned + 16, UINT32_C(0x89abcdef));
    proteus_write_le64(unaligned + 20, UINT64_C(0x0123456789abcdef));

    const uint8_t expected_be[] = {0x12, 0x34, 0x89, 0xab, 0xcd, 0xef,
                                   0x01, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef};
    const uint8_t expected_le[] = {0x34, 0x12, 0xef, 0xcd, 0xab, 0x89,
                                   0xef, 0xcd, 0xab, 0x89, 0x67, 0x45, 0x23, 0x01};
    if (memcmp(unaligned, expected_be, sizeof(expected_be)) != 0 ||
        memcmp(unaligned + 14, expected_le, sizeof(expected_le)) != 0 ||
        proteus_read_be16(unaligned) != UINT16_C(0x1234) ||
        proteus_read_be32(unaligned + 2) != UINT32_C(0x89abcdef) ||
        proteus_read_be64(unaligned + 6) != UINT64_C(0x0123456789abcdef) ||
        proteus_read_le16(unaligned + 14) != UINT16_C(0x1234) ||
        proteus_read_le32(unaligned + 16) != UINT32_C(0x89abcdef) ||
        proteus_read_le64(unaligned + 20) != UINT64_C(0x0123456789abcdef)) {
        fputs("unaligned endian helper mismatch\n", stderr);
        return 1;
    }
    return 0;
}
