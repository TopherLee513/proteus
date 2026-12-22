#include "../src/ui/text_metrics.hpp"

#include <string>

int main() {
    int width = 0;
    int height = 0;
    std::string error;
    if (!proteus::ui_detail::measure_text(u8"Aé雪🙂", width, height, error, 10)) return 1;
    return width == 24 && height == 10 && error.empty() ? 0 : 1;
}
