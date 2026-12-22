#include <proteus/ui_gx.hpp>

#include <memory>
#include <string>
#include <utility>

int main() {
    auto root = std::make_unique<proteus::Control>("root");
    auto item_list = std::make_unique<proteus::ItemList>("items");
    item_list->items.emplace_back();
    if (!item_list->select(0)) return 1;
    root->add_child(std::move(item_list));
    auto panel = std::make_unique<proteus::Panel>("panel");
    panel->size = {320, 200};
    panel->theme = std::make_shared<proteus::Theme>();
    auto* panel_node = root->add_child(std::move(panel));
    auto button = std::make_unique<proteus::Button>("launch");
    button->text = "Launch";
    button->size = {160, 48};
    auto* button_node = panel_node->add_child(std::move(button));
    auto check = std::make_unique<proteus::CheckBox>("music");
    check->text = "Music";
    check->position = {0, 60};
    check->size = {160, 32};
    panel_node->add_child(std::move(check));
    auto label = std::make_unique<proteus::Label>("status");
    label->text = "Ready";
    label->position = {0, 100};
    label->size = {160, 32};
    panel_node->add_child(std::move(label));
    auto line_edit = std::make_unique<proteus::LineEdit>("player_name");
    line_edit->placeholder = "Player name";
    line_edit->position = {0, 136};
    line_edit->size = {180, 32};
    line_edit->focused = true;
    line_edit->text = "A longer name for horizontal scrolling";
    line_edit->cursor_position = line_edit->text.size();
    panel_node->add_child(std::move(line_edit));
    auto texture = std::make_unique<proteus::TextureRect>("logo");
    texture->texture_path = "logo.png";
    texture->position = {180, 10};
    texture->size = {64, 64};
    panel_node->add_child(std::move(texture));
    auto scroll = std::make_unique<proteus::ScrollBox>("list");
    scroll->position = {0, 140};
    scroll->size = {220, 48};
    panel_node->add_child(std::move(scroll));
    proteus::GxUiRenderer renderer(640, 480);
    std::string error;
    if (!button_node || !renderer.set_font("probe.ttf", 16, error)) {
        // Text and decoder availability are optional; the link probe exercises
        // the API without opening a font or issuing GX commands.
        error.clear();
    }
    return renderer.draw(*root, error) ? 0 : 1;
}
