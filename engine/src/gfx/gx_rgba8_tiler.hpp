#ifndef PROTEUS_GX_RGBA8_TILER_HPP
#define PROTEUS_GX_RGBA8_TILER_HPP

#include <cstddef>
#include <cstdint>
#include <limits>

namespace proteus::gfx::gx {

inline bool rgba8_tiled_size(uint32_t width, uint32_t height, size_t& bytes_out) {
    if (!width || !height || width > 1024 || height > 1024) return false;
    const size_t blocks_x = (static_cast<size_t>(width) + 3u) / 4u;
    const size_t blocks_y = (static_cast<size_t>(height) + 3u) / 4u;
    if (blocks_x > std::numeric_limits<size_t>::max() / blocks_y / 64u) return false;
    bytes_out = blocks_x * blocks_y * 64u;
    return true;
}

/** Convert row-major RGBA8 into GX's two-plane, 4x4 tiled RGBA8 layout. */
inline bool tile_rgba8(const uint8_t* source, uint32_t width, uint32_t height,
                       uint32_t pitch_bytes, uint8_t* destination,
                       size_t destination_capacity, size_t& bytes_out) {
    size_t required = 0;
    if (!source || !destination || !rgba8_tiled_size(width, height, required)) return false;
    const uint64_t row_bytes = static_cast<uint64_t>(width) * 4u;
    const uint32_t pitch = pitch_bytes ? pitch_bytes : static_cast<uint32_t>(row_bytes);
    if (pitch < row_bytes || destination_capacity < required) return false;
    bytes_out = required;

    const uint32_t blocks_x = (width + 3u) / 4u;
    const uint32_t blocks_y = (height + 3u) / 4u;
    for (uint32_t by = 0; by < blocks_y; ++by) {
        for (uint32_t bx = 0; bx < blocks_x; ++bx) {
            const size_t tile = (static_cast<size_t>(by) * blocks_x + bx) * 64u;
            for (uint32_t y = 0; y < 4; ++y) {
                const uint32_t sy = by * 4u + y < height ? by * 4u + y : height - 1u;
                for (uint32_t x = 0; x < 4; ++x) {
                    const uint32_t sx = bx * 4u + x < width ? bx * 4u + x : width - 1u;
                    const uint8_t* pixel = source + static_cast<size_t>(sy) * pitch + sx * 4u;
                    uint8_t* ar = destination + tile + y * 8u + x * 2u;
                    uint8_t* gb = destination + tile + 32u + y * 8u + x * 2u;
                    ar[0] = pixel[3];
                    ar[1] = pixel[0];
                    gb[0] = pixel[1];
                    gb[1] = pixel[2];
                }
            }
        }
    }
    return true;
}

} // namespace proteus::gfx::gx

#endif
