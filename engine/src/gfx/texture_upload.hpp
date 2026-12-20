#ifndef PROTEUS_GFX_TEXTURE_UPLOAD_HPP
#define PROTEUS_GFX_TEXTURE_UPLOAD_HPP

#include <cstddef>
#include <cstdint>
#include <limits>

namespace proteus::gfx {

inline bool valid_rgba8_source(const uint8_t *pixels, uint32_t width,
                               uint32_t height, uint32_t pitch_bytes) noexcept {
    const uint64_t row_bytes = static_cast<uint64_t>(width) * 4u;
    return pixels && width && height && row_bytes <= UINT32_MAX &&
        pitch_bytes >= row_bytes && pitch_bytes % 4u == 0 &&
        static_cast<uint64_t>(pitch_bytes) * height <=
            std::numeric_limits<std::size_t>::max();
}

inline void copy_rgba8_rows(uint8_t *destination, uint32_t destination_pitch,
                            const uint8_t *source, uint32_t source_pitch,
                            uint32_t width, uint32_t height) noexcept {
    const std::size_t row_bytes = static_cast<std::size_t>(width) * 4u;
    for (uint32_t y = 0; y < height; ++y) {
        uint8_t *destination_row = destination + static_cast<std::size_t>(y) * destination_pitch;
        const uint8_t *source_row = source + static_cast<std::size_t>(y) * source_pitch;
        for (std::size_t byte = 0; byte < row_bytes; ++byte)
            destination_row[byte] = source_row[byte];
    }
}

inline void copy_rgba8_to_argb8888_rows(uint8_t *destination, uint32_t destination_pitch,
                                       const uint8_t *source, uint32_t source_pitch,
                                       uint32_t width, uint32_t height) noexcept {
    for (uint32_t y = 0; y < height; ++y) {
        uint32_t *destination_row = reinterpret_cast<uint32_t *>(
            destination + static_cast<std::size_t>(y) * destination_pitch);
        const uint8_t *source_row = source + static_cast<std::size_t>(y) * source_pitch;
        for (uint32_t x = 0; x < width; ++x) {
            const uint8_t *rgba = source_row + static_cast<std::size_t>(x) * 4u;
            destination_row[x] = (static_cast<uint32_t>(rgba[3]) << 24u) |
                (static_cast<uint32_t>(rgba[0]) << 16u) |
                (static_cast<uint32_t>(rgba[1]) << 8u) | rgba[2];
        }
    }
}

} // namespace proteus::gfx

#endif
