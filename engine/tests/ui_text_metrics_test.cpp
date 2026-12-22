#include "../src/ui/text_metrics.hpp"

#include <cstdio>
#include <cstring>
#include <string>

int main() {
    const std::string sample = u8"Aé雪🙂";
    if (proteus::ui_detail::utf8_byte_offset(sample, 0) != 0 ||
        proteus::ui_detail::utf8_byte_offset(sample, 1) != 1 ||
        proteus::ui_detail::utf8_byte_offset(sample, 2) != 3 ||
        proteus::ui_detail::utf8_byte_offset(sample, 3) != 6 ||
        proteus::ui_detail::utf8_byte_offset(sample, 4) != sample.size()) {
        std::fprintf(stderr, "UTF-8 character to byte offsets are incorrect\n");
        return 1;
    }
    constexpr const char* font = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
    std::FILE* font_file = std::fopen(font, "rb");
    if (!font_file) {
        std::fprintf(stderr, "TTF test font is unavailable: %s\n", font);
        return 77;
    }
    std::fclose(font_file);
    if (proteus_ttf_open(font, 16) != 0) {
        std::fprintf(stderr, "Cannot open TTF test font: %s\n", proteus_ttf_error());
        return 1;
    }
    int width = 0, height = 0;
    std::string error;
    const bool measured = proteus::ui_detail::measure_text(sample, width, height, error);
    proteus_ttf_close();
    if (!measured || width <= 0 || height <= 0) {
        std::fprintf(stderr, "UTF-8 TTF measurement failed: %s\n", error.c_str());
        return 1;
    }
    return 0;
}
