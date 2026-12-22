#include <proteus/ui_gx2.hpp>

#include <memory>

int main() {
    proteus::Gx2UiRenderer renderer(nullptr, nullptr);
    std::string error;
    proteus::Control root("Probe");
    auto line_edit = std::make_unique<proteus::LineEdit>("PlayerName");
    line_edit->text = "A longer name for horizontal scrolling";
    line_edit->cursor_position = line_edit->text.size();
    line_edit->focused = true;
    root.add_child(std::move(line_edit));
    proteus::ItemList list("Items");
    list.items.emplace_back();
    if (!list.select(0)) return 1;
    if (renderer.set_font("", 0, error)) return 1;
    if (renderer.draw(root, proteus::SceneDisplayTarget::Primary, error)) return 1;
    renderer.clear();
    return 0;
}
