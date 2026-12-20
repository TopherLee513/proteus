#pragma once

#include <cstdint>

namespace proteus::gfx::gx {

struct ScissorBox {
    std::uint32_t x = 0;
    std::uint32_t y = 0;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
};

inline bool clip_scissor(std::uint32_t framebuffer_width,
                         std::uint32_t framebuffer_height,
                         std::int32_t x, std::int32_t y,
                         std::uint32_t width, std::uint32_t height,
                         ScissorBox &out) noexcept {
    if (!framebuffer_width || framebuffer_width > 2047 ||
        !framebuffer_height || framebuffer_height > 2047)
        return false;

    const std::int64_t left = x;
    const std::int64_t top = y;
    const std::int64_t right = left + static_cast<std::int64_t>(width);
    const std::int64_t bottom = top + static_cast<std::int64_t>(height);
    const std::int64_t clipped_left = left < 0 ? 0 : left;
    const std::int64_t clipped_top = top < 0 ? 0 : top;
    const std::int64_t clipped_right =
        right > framebuffer_width ? framebuffer_width : right;
    const std::int64_t clipped_bottom =
        bottom > framebuffer_height ? framebuffer_height : bottom;

    if (clipped_right <= clipped_left || clipped_bottom <= clipped_top) {
        out = {};
        return true;
    }

    out.x = static_cast<std::uint32_t>(clipped_left);
    out.y = static_cast<std::uint32_t>(clipped_top);
    out.width = static_cast<std::uint32_t>(clipped_right - clipped_left);
    out.height = static_cast<std::uint32_t>(clipped_bottom - clipped_top);
    return true;
}

} // namespace proteus::gfx::gx
