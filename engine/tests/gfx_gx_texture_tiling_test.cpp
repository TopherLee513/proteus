#include "../src/gfx/gx_rgba8_tiler.hpp"

#include <array>
#include <cstdint>

int main() {
    using proteus::gfx::gx::rgba8_tiled_size;
    using proteus::gfx::gx::tile_rgba8;

    size_t required = 0;
    if (!rgba8_tiled_size(1, 1, required) || required != 64) return 1;
    const uint8_t one_pixel[] = {10, 20, 30, 40};
    std::array<uint8_t, 64> tile{};
    size_t written = 0;
    if (!tile_rgba8(one_pixel, 1, 1, 0, tile.data(), tile.size(), written) || written != 64)
        return 2;
    for (uint32_t y = 0; y < 4; ++y) {
        for (uint32_t x = 0; x < 4; ++x) {
            const size_t ar = y * 8 + x * 2;
            const size_t gb = 32 + y * 8 + x * 2;
            if (tile[ar] != 40 || tile[ar + 1] != 10 || tile[gb] != 20 || tile[gb + 1] != 30)
                return 3;
        }
    }

    constexpr uint32_t width = 5, height = 2, pitch = width * 4 + 4;
    std::array<uint8_t, pitch * height> rows{};
    for (uint32_t y = 0; y < height; ++y)
        for (uint32_t x = 0; x < width; ++x) {
            const size_t offset = y * pitch + x * 4;
            rows[offset] = static_cast<uint8_t>(x + 1);
            rows[offset + 1] = static_cast<uint8_t>(y + 11);
            rows[offset + 2] = 22;
            rows[offset + 3] = 33;
        }
    std::array<uint8_t, 128> two_tiles{};
    if (!tile_rgba8(rows.data(), width, height, pitch, two_tiles.data(), two_tiles.size(), written) ||
        written != two_tiles.size())
        return 4;
    // The second horizontal tile is padded by repeating the rightmost source texel.
    for (uint32_t y = 0; y < 4; ++y) {
        for (uint32_t x = 0; x < 4; ++x) {
            const size_t ar = 64 + y * 8 + x * 2;
            const size_t gb = 64 + 32 + y * 8 + x * 2;
            const uint8_t expected_r = 5;
            const uint8_t expected_g = y < height ? static_cast<uint8_t>(y + 11) : 12;
            if (two_tiles[ar] != 33 || two_tiles[ar + 1] != expected_r ||
                two_tiles[gb] != expected_g || two_tiles[gb + 1] != 22)
                return 5;
        }
    }
    // Also verify the first tile retains distinct source coordinates and pitch padding is skipped.
    for (uint32_t y = 0; y < 4; ++y) {
        for (uint32_t x = 0; x < 4; ++x) {
            const size_t ar = y * 8 + x * 2;
            const size_t gb = 32 + y * 8 + x * 2;
            const uint32_t sx = x;
            const uint32_t sy = y < height ? y : height - 1;
            if (two_tiles[ar] != 33 || two_tiles[ar + 1] != sx + 1 ||
                two_tiles[gb] != sy + 11 || two_tiles[gb + 1] != 22)
                return 6;
        }
    }
    if (tile_rgba8(rows.data(), width, height, width * 4 - 1,
                   two_tiles.data(), two_tiles.size(), written))
        return 7;
    if (rgba8_tiled_size(1025, 1, required)) return 8;

    auto updated_rows = rows;
    for (uint32_t y = 0; y < height; ++y)
        for (uint32_t x = 0; x < width; ++x) {
            const size_t offset = y * pitch + x * 4;
            updated_rows[offset] = 90;
            updated_rows[offset + 1] = 80;
            updated_rows[offset + 2] = 70;
            updated_rows[offset + 3] = 60;
        }
    if (!tile_rgba8(updated_rows.data(), width, height, pitch,
                    two_tiles.data(), two_tiles.size(), written) ||
        written != two_tiles.size())
        return 9;
    for (size_t i = 0; i < two_tiles.size(); ++i) {
        const uint8_t expected = i % 2 == 0 ? ((i % 64) < 32 ? 60 : 80)
                                            : ((i % 64) < 32 ? 90 : 70);
        if (two_tiles[i] != expected) return 10;
    }
    const auto saved_tiles = two_tiles;
    if (tile_rgba8(rows.data(), width, height, width * 4 - 1,
                   two_tiles.data(), two_tiles.size(), written) ||
        two_tiles != saved_tiles)
        return 11;
    return 0;
}
