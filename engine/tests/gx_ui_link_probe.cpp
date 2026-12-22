#include <proteus/ui_gx.hpp>

#include <memory>
#include <string>
#include <utility>

int main() {
    auto root = std::make_unique<proteus::Control>("root");
    auto panel = std::make_unique<proteus::Panel>("panel");
    panel->size = {320, 200};
    panel->theme = std::make_shared<proteus::Theme>();
    root->add_child(std::move(panel));
    proteus::GxUiRenderer renderer(640, 480);
    std::string error;
    return renderer.draw(*root, error) ? 0 : 1;
}
