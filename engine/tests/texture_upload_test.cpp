#include "../src/gfx/texture_upload.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>

int main() {
    const uint8_t source[] = {1,2,3,4,5,6,7,8,99,99,99,99,
                              9,10,11,12,13,14,15,16,88,88,88,88};
    uint8_t copied[16]{};
    uint8_t argb[16]{};
    if (!proteus::gfx::valid_rgba8_source(source, 2, 2, 12) ||
        proteus::gfx::valid_rgba8_source(nullptr, 2, 2, 8) ||
        proteus::gfx::valid_rgba8_source(source, 2, 2, 7) ||
        proteus::gfx::valid_rgba8_source(source, 0, 2, 8)) return 1;
    proteus::gfx::copy_rgba8_rows(copied, 8, source, 12, 2, 2);
    proteus::gfx::copy_rgba8_to_argb8888_rows(argb, 8, source, 12, 2, 2);
    const uint8_t expected_copy[] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
    const uint32_t expected_argb[] = {0x04010203u, 0x08050607u,
                                      0x0c090a0bu, 0x100d0e0fu};
    if (std::memcmp(copied, expected_copy, sizeof(copied)) != 0 ||
        std::memcmp(argb, expected_argb, sizeof(argb)) != 0) {
        std::fprintf(stderr, "RGBA8 row copy or ARGB conversion failed\n");
        return 1;
    }
    return 0;
}
