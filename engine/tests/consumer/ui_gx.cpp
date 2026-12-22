#include <proteus/ui_gx.hpp>

#include <memory>
#include <string>
#include <utility>

int main() {
    auto root = std::make_unique<proteus::Control>("Root");
    auto button = std::make_unique<proteus::Button>("Build");
    button->text = "Build";
    button->focused = true;
    root->add_child(std::move(button));
    auto check = std::make_unique<proteus::CheckBox>("Feature");
    check->text = "Feature enabled";
    check->checked = true;
    root->add_child(std::move(check));
    auto label = std::make_unique<proteus::Label>("Status");
    label->text = "Ready";
    root->add_child(std::move(label));
    auto texture = std::make_unique<proteus::TextureRect>("Icon");
    texture->texture_path = "icon.png";
    root->add_child(std::move(texture));
    proteus::GxUiRenderer renderer(640, 480);
    std::string error;
    return renderer.draw(*root, error) ? 0 : 1;
}
