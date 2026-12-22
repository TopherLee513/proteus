#include "project_editor_screen.hpp"
#include "host.hpp"
#include "project.hpp"

#include <proteus/scene_json.hpp>

#include <SDL.h>

#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace {
using namespace proteus;

Label* add_label(Node& parent, const char* name, std::string text,
                 Vector2 position, Vector2 size) {
    auto label = std::make_unique<Label>(name);
    label->text = std::move(text);
    label->position = position;
    label->size = size;
    return static_cast<Label*>(parent.add_child(std::move(label)));
}

Panel* add_panel(Node& parent, const char* name, Vector2 position, Vector2 size) {
    auto panel = std::make_unique<Panel>(name);
    panel->position = position;
    panel->size = size;
    return static_cast<Panel*>(parent.add_child(std::move(panel)));
}

Button* add_button(Node& parent, const char* name, std::string text,
                   Vector2 position, Vector2 size) {
    auto button = std::make_unique<Button>(name);
    button->text = std::move(text);
    button->position = position;
    button->size = size;
    return static_cast<Button*>(parent.add_child(std::move(button)));
}

std::unique_ptr<Node> load_project_scene(const std::filesystem::path& project_root) {
    const auto metadata = proteus::host::load_project_metadata(project_root);
    std::string error;
    auto root = proteus::load_scene_json_file(
        (project_root / metadata.main_scene).string(), error, project_root.string());
    if (!root) throw std::runtime_error("Cannot load project scene: " + error);
    return root;
}

void connect_scene_feedback(Node& node, Label& status) {
    if (auto* button = node_cast<Button>(&node)) {
        const auto name = button->name;
        button->pressed.connect([&status, name] { status.text = "Pressed: " + name; });
    }
    if (auto* line_edit = node_cast<LineEdit>(&node)) {
        const auto name = line_edit->name;
        line_edit->text_submitted.connect([&status, name](const std::string& value) {
            status.text = name + " submitted: " + value;
        });
    }
    for (const auto& child : node.children()) connect_scene_feedback(*child, status);
}

} // namespace

ProjectEditorScreen::ProjectEditorScreen(void* sdl_renderer,
                                         std::filesystem::path project_root)
    : project_root_(std::filesystem::absolute(std::move(project_root)).lexically_normal()),
      native_renderer_(sdl_renderer),
      renderer_(sdl_renderer) {
    std::string font_error;
    std::filesystem::path font = std::filesystem::path(PROTEUS_PROJECT_MANAGER_SOURCE_DIR) /
        "assets/DejaVuSansMono.ttf";
    if (!std::filesystem::is_regular_file(font))
        font = proteus::host::proteus_data_dir() / "project-manager" / "DejaVuSansMono.ttf";
    if (!renderer_.set_font(font.string(), 16, font_error))
        throw std::runtime_error("Cannot initialize Engine Editor font: " + font_error);
    build_scene();
    resize(width_, height_);
}

void ProjectEditorScreen::build_scene() {
    auto root = std::make_unique<proteus::Control>("ProjectEditor");
    root->size = {static_cast<proteus::real_t>(width_), static_cast<proteus::real_t>(height_)};
    root->theme = std::make_shared<proteus::Theme>();
    editor_root_ = root.get();

    header_panel_ = add_panel(*root, "Header", {0, 0}, {static_cast<float>(width_), 60});
    add_label(*header_panel_, "ProductName", "PROTEUS  /  PROJECT EDITOR", {20, 15}, {400, 28});
    const auto project_metadata = proteus::host::load_project_metadata(project_root_);
    add_label(*header_panel_, "ProjectName", project_metadata.title, {440, 16}, {480, 28});
    build_button_ = add_button(*header_panel_, "BuildProject", "Build Linux", {1114, 11}, {150, 40});
    build_button_->pressed.connect([this] { if (build_callback_) build_callback_(); });

    files_panel_ = add_panel(*root, "ProjectFiles", {16, 72}, {216, 648});
    add_label(*files_panel_, "ProjectFilesTitle", "PROJECT FILES", {14, 12}, {180, 22});
    const auto project_entries = proteus::host::list_project_resources(
        project_root_, {}, proteus::host::ProjectResourceFilter::Any);
    constexpr std::size_t visible_project_entries = 22;
    const auto visible_count = std::min(project_entries.size(), visible_project_entries);
    for (std::size_t index = 0; index < visible_count; ++index) {
        const auto& entry = project_entries[index];
        const auto text = entry.directory ? "▸ " + entry.name : entry.name;
        add_label(*files_panel_, ("ProjectFile" + std::to_string(index)).c_str(), text,
            {14, 48.0f + static_cast<float>(index) * 26.0f}, {186, 22});
    }
    if (project_entries.size() > visible_count) {
        add_label(*files_panel_, "ProjectFilesMore",
            "+ " + std::to_string(project_entries.size() - visible_count) + " more entries",
            {14, 48.0f + static_cast<float>(visible_count) * 26.0f}, {186, 22});
    }

    viewport_panel_ = add_panel(*root, "Viewport", {244, 72}, {640, 486});
    add_label(*viewport_panel_, "ViewportTitle", "2D VIEWPORT  ·  ENGINE RUNTIME", {14, 8}, {420, 22});
    auto project_scene = load_project_scene(project_root_);
    project_scene_root_ = node_cast<Control>(project_scene.get());
    if (project_scene_root_) {
        project_scene_root_->position = {0, 32};
        project_scene_root_->size = {640, 410};
    }
    connect_scene_feedback(*project_scene, *add_label(*viewport_panel_, "SceneFeedback",
        "Click scene controls to test their signals.", {14, 454}, {610, 22}));
    viewport_panel_->add_child(std::move(project_scene));

    inspector_panel_ = add_panel(*root, "Inspector", {896, 72}, {368, 732});
    add_label(*inspector_panel_, "InspectorTitle", "NODE INSPECTOR", {14, 12}, {240, 22});
    add_label(*inspector_panel_, "SelectedNode", "MainMenu  ·  Control", {14, 48}, {330, 24});
    add_label(*inspector_panel_, "NodePath", "Path: .", {14, 80}, {330, 22});
    add_label(*inspector_panel_, "NodePosition", "Position  0, 0", {14, 126}, {330, 22});
    add_label(*inspector_panel_, "NodeSize", "Size  640, 410", {14, 154}, {330, 22});
    add_label(*inspector_panel_, "InspectorHint",
        "The live scene is rendered by Proteus Engine. Inspector editing and node selection are being added next.",
        {14, 200}, {330, 104});

    output_panel_ = add_panel(*root, "Output", {244, 658}, {1020, 146});
    add_label(*output_panel_, "OutputTitle", "OUTPUT", {14, 10}, {120, 22});
    status_label_ = add_label(*output_panel_, "OutputStatus", "Engine scene loaded.",
        {14, 42}, {980, 84});

    auto tree_root = std::make_unique<proteus::Control>("EditorRoot");
    tree_root->size = {static_cast<float>(width_), static_cast<float>(height_)};
    tree_root->add_child(std::move(root));
    scene_ = std::make_unique<proteus::SceneTree>(std::move(tree_root));
}

void ProjectEditorScreen::relayout() {
    if (!editor_root_) return;
    editor_root_->size = {static_cast<float>(width_), static_cast<float>(height_)};
    const float center_width = std::max(640.0f, static_cast<float>(width_ - 640));
    const float inspector_x = 244.0f + center_width + 12.0f;
    const float output_y = static_cast<float>(height_ - 162);
    header_panel_->size = {static_cast<float>(width_), 60};
    build_button_->position = {static_cast<float>(width_ - 166), 11};
    files_panel_->size = {216, static_cast<float>(height_ - 88)};
    viewport_panel_->size = {center_width, std::max(400.0f, output_y - 88.0f)};
    inspector_panel_->position = {inspector_x, 72};
    inspector_panel_->size = {std::max(300.0f, static_cast<float>(width_) - inspector_x - 16.0f),
                              static_cast<float>(height_ - 88)};
    output_panel_->position = {244, output_y};
    output_panel_->size = {static_cast<float>(width_) - 260.0f, 146};
    if (project_scene_root_)
        project_scene_root_->position = {(center_width - 640.0f) * 0.5f, 32};
}

void ProjectEditorScreen::resize(int width, int height) {
    width_ = std::max(1280, width);
    height_ = std::max(700, height);
    if (scene_) relayout();
}

void ProjectEditorScreen::handle_event(const void* event) {
    if (!scene_) return;
    renderer_.handle_event(event, *scene_, {static_cast<float>(width_), static_cast<float>(height_)});
}

bool ProjectEditorScreen::render(std::string& error) {
    if (!scene_) {
        error = "project scene is not loaded";
        return false;
    }
    auto* native = static_cast<SDL_Renderer*>(native_renderer_);
    if (!native) {
        error = "SDL renderer is unavailable";
        return false;
    }
    SDL_SetRenderDrawColor(native, 19, 20, 22, 255);
    SDL_RenderClear(native);
    const bool rendered = renderer_.draw(*scene_->root(), error);
    if (!rendered)
        set_status("Engine viewport error: " + error);
    SDL_RenderPresent(native);
    return rendered;
}

void ProjectEditorScreen::set_status(std::string status) {
    if (status_label_) status_label_->text = std::move(status);
}

void ProjectEditorScreen::set_build_callback(std::function<void()> callback) {
    build_callback_ = std::move(callback);
}
