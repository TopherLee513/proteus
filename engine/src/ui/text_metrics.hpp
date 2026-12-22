#ifndef PROTEUS_UI_TEXT_METRICS_HPP
#define PROTEUS_UI_TEXT_METRICS_HPP

#include <proteus/ttf.h>

#include <algorithm>
#include <cstddef>
#include <string>

namespace proteus::ui_detail {

inline std::size_t utf8_byte_offset(const std::string& text, std::size_t character_offset) {
    std::size_t characters = 0;
    for (std::size_t byte_offset = 0; byte_offset < text.size(); ++byte_offset) {
        if ((static_cast<unsigned char>(text[byte_offset]) & 0xc0u) == 0x80u) continue;
        if (characters == character_offset) return byte_offset;
        ++characters;
    }
    return text.size();
}

inline bool measure_text(const std::string& text, int& width, int& height,
                         std::string& error, int fallback_font_size = 16) {
#if (defined(PROTEUS_GX_UI_HAS_TTF) && PROTEUS_GX_UI_HAS_TTF) || \
    (defined(PROTEUS_GX2_UI_HAS_TTF) && PROTEUS_GX2_UI_HAS_TTF) || \
    (defined(PROTEUS_RSX_UI_HAS_TTF) && PROTEUS_RSX_UI_HAS_TTF)
    if (proteus_ttf_measure(text.c_str(), &width, &height) == 0) return true;
    error = proteus_ttf_error();
    return false;
#else
    std::size_t characters = 0;
    for (unsigned char byte : text) {
        if ((byte & 0xc0u) != 0x80u) ++characters;
    }
    width = static_cast<int>(characters * static_cast<std::size_t>(
        std::max(1, fallback_font_size) * 3 / 5));
    height = std::max(1, fallback_font_size);
    error.clear();
    return true;
#endif
}

} // namespace proteus::ui_detail

#endif
