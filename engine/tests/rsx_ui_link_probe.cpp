#include <proteus/ui_rsx.hpp>

int main() {
    proteus::RsxUiRenderer renderer(nullptr, nullptr, 1280, 720);
    std::string error;
    proteus::Control root("Probe");
    if (renderer.set_font("", 0, error)) return 1;
    if (renderer.draw(root, error)) return 1;
    renderer.clear();
    return 0;
}
