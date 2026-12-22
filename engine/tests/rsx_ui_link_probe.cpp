#include <proteus/ui_rsx.hpp>

#include <memory>

int main() {
    proteus::RsxUiRenderer renderer(nullptr, nullptr, 1280, 720);
    std::string error;
    proteus::Control root("Probe");
    auto line_edit = std::make_unique<proteus::LineEdit>("PlayerName");
    line_edit->text = "A longer name for horizontal scrolling";
    line_edit->cursor_position = line_edit->text.size();
    line_edit->focused = true;
    root.add_child(std::move(line_edit));
    if (renderer.set_font("", 0, error)) return 1;
    if (renderer.draw(root, error)) return 1;
    renderer.clear();
    return 0;
}
