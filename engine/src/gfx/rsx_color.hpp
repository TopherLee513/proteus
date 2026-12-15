#pragma once

#include <algorithm>
#include <cstdint>

namespace proteus::gfx::rsx {

inline uint8_t channel_to_byte(float channel) {
    return static_cast<uint8_t>(std::clamp(channel, 0.0f, 1.0f) * 255.0f + 0.5f);
}

inline uint32_t pack_argb(float red, float green, float blue, float alpha) {
    return (static_cast<uint32_t>(channel_to_byte(alpha)) << 24) |
        (static_cast<uint32_t>(channel_to_byte(red)) << 16) |
        (static_cast<uint32_t>(channel_to_byte(green)) << 8) |
        static_cast<uint32_t>(channel_to_byte(blue));
}

} // namespace proteus::gfx::rsx
