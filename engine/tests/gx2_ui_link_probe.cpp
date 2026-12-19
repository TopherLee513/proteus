#include <proteus/ui_gx2.hpp>

int main() {
    proteus::Gx2UiRenderer renderer(nullptr, nullptr);
    std::string error;
    proteus::Control root("Probe");
    if (renderer.set_font("", 0, error)) return 1;
    if (renderer.draw(root, proteus::SceneDisplayTarget::Primary, error)) return 1;
    renderer.clear();
    return 0;
}
