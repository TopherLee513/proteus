#include "../src/debug/hmac_sha256.hpp"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>

int main() {
    std::array<std::uint8_t, 20> key{};
    key.fill(0x0b);
    constexpr char message[] = "Hi There";
    constexpr std::uint8_t expected[32] = {
        0xb0,0x34,0x4c,0x61,0xd8,0xdb,0x38,0x53,
        0x5c,0xa8,0xaf,0xce,0xaf,0x0b,0xf1,0x2b,
        0x88,0x1d,0xc2,0x00,0xc9,0x83,0x3d,0xa7,
        0x26,0xe9,0x37,0x6c,0x2e,0x32,0xcf,0xf7};
    std::uint8_t actual[32]{};
    proteus::debug::crypto::hmac_sha256(key.data(), key.size(),
        reinterpret_cast<const std::uint8_t*>(message), std::strlen(message), actual);
    if (std::memcmp(actual, expected, sizeof(expected)) != 0) {
        std::fprintf(stderr, "HMAC-SHA256 RFC 4231 test vector mismatch\n");
        return 1;
    }
    return 0;
}
