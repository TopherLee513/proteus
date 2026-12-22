#include "project_editor_screen.hpp"
#include "host.hpp"
#include "project.hpp"

#include <proteus/scene_json.hpp>

#include <SDL.h>

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iterator>
#include <limits>
#include <sstream>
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

LineEdit* add_line_edit(Node& parent, const char* name, std::string text,
                        Vector2 position, Vector2 size) {
    auto line_edit = std::make_unique<LineEdit>(name);
    line_edit->text = std::move(text);
    line_edit->position = position;
    line_edit->size = size;
    return static_cast<LineEdit*>(parent.add_child(std::move(line_edit)));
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

void collect_scene_nodes(Node& node, std::size_t depth,
                         std::vector<Node*>& nodes, std::vector<std::string>& items,
                         std::vector<std::vector<std::size_t>>& paths,
                         std::vector<std::size_t>& path) {
    nodes.push_back(&node);
    paths.push_back(path);
    items.push_back(std::string(depth * 2, ' ') + node.name + "  ·  " + node.class_name());
    for (std::size_t index = 0; index < node.children().size(); ++index) {
        path.push_back(index);
        collect_scene_nodes(*node.children()[index], depth + 1, nodes, items, paths, path);
        path.pop_back();
    }
}

proteus::host::SceneNode* document_node_at_path(proteus::host::SceneDocument& document,
                                                 const std::vector<std::size_t>& path) {
    auto* node = &document.root;
    for (const auto index : path) {
        if (index >= node->children.size()) return nullptr;
        node = &node->children[index];
    }
    return node;
}

std::string format_vector(const Vector2& value) {
    std::ostringstream output;
    output << std::setprecision(std::numeric_limits<real_t>::max_digits10)
           << value.x << ", " << value.y;
    return output.str();
}

std::string serialize_vector(const Vector2& value) {
    std::ostringstream output;
    output << std::setprecision(std::numeric_limits<real_t>::max_digits10)
           << value.x << ", " << value.y;
    return output.str();
}

bool parse_vector(const std::string& text, Vector2& value) {
    std::istringstream input(text);
    char comma = 0;
    if (!(input >> value.x >> comma >> value.y) || comma != ',') return false;
    input >> std::ws;
    return input.eof() && std::isfinite(value.x) && std::isfinite(value.y);
}

std::string node_resource(const Node& node) {
    if (const auto* texture = node_cast<TextureRect>(&node)) return texture->texture_path;
    if (const auto* mesh = node_cast<MeshInstance3D>(&node)) return mesh->mesh_path;
    if (const auto* audio = node_cast<AudioStreamPlayer>(&node)) return audio->stream.path;
    if (const auto* video = node_cast<VideoStreamPlayer>(&node)) return video->stream.path;
    return {};
}

} // namespace

ProjectEditorScreen::ProjectEditorScreen(void* sdl_renderer,
                                         std::filesystem::path project_root)
    : project_root_(std::filesystem::absolute(std::move(project_root)).lexically_normal()),
      native_renderer_(sdl_renderer),
      renderer_(sdl_renderer) {
    const auto metadata = proteus::host::load_project_metadata(project_root_);
    main_scene_path_ = metadata.main_scene;
    project_document_ = proteus::host::load_scene_document(project_root_, main_scene_path_);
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

    files_panel_ = add_panel(*root, "ProjectFiles", {16, 72}, {216, 210});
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

    scene_tree_panel_ = add_panel(*root, "SceneTree", {16, 294}, {216, 510});
    add_label(*scene_tree_panel_, "SceneTreeTitle", "SCENE TREE", {14, 12}, {180, 22});

    viewport_panel_ = add_panel(*root, "Viewport", {244, 72}, {640, 486});
    add_label(*viewport_panel_, "ViewportTitle", "2D VIEWPORT  ·  ENGINE RUNTIME", {14, 8}, {420, 22});
    auto project_scene = load_project_scene(project_root_);
    std::vector<std::string> scene_tree_items;
    std::vector<std::size_t> path;
    collect_scene_nodes(*project_scene, 0, scene_tree_nodes_, scene_tree_items,
                        scene_tree_paths_, path);
    auto scene_tree_list = std::make_unique<proteus::ItemList>("SceneNodeList");
    scene_tree_list->items = std::move(scene_tree_items);
    scene_tree_list->position = {8, 42};
    scene_tree_list->size = {200, 450};
    scene_tree_list->row_height = 28;
    scene_tree_list_ = static_cast<proteus::ItemList*>(
        scene_tree_panel_->add_child(std::move(scene_tree_list)));
    scene_tree_list_->item_selected.connect([this](std::size_t index) {
        if (index >= scene_tree_nodes_.size() || index >= scene_tree_paths_.size()) return;
        selected_scene_path_ = scene_tree_paths_[index];
        select_node(scene_tree_nodes_[index]);
    });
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
    selected_node_label_ = add_label(*inspector_panel_, "SelectedNode", "MainMenu", {14, 48}, {330, 24});
    node_type_label_ = add_label(*inspector_panel_, "NodeType", "Type  Control", {14, 80}, {330, 22});
    add_label(*inspector_panel_, "PositionLabel", "Position", {14, 120}, {78, 32});
    node_position_edit_ = add_line_edit(*inspector_panel_, "NodePosition", "0, 0", {96, 120}, {232, 32});
    add_label(*inspector_panel_, "SizeLabel", "Size", {14, 160}, {78, 32});
    node_size_edit_ = add_line_edit(*inspector_panel_, "NodeSize", "640, 410", {96, 160}, {232, 32});
    apply_button_ = add_button(*inspector_panel_, "ApplyNodeGeometry", "Apply & Save",
        {14, 208}, {314, 40});
    apply_button_->pressed.connect([this] { apply_inspector_fields(); });
    node_resource_label_ = add_label(*inspector_panel_, "NodeResource", "Resource  —", {14, 262}, {330, 48});
    node_resource_label_->autowrap = true;
    add_label(*inspector_panel_, "InspectorHint",
        "Apply & Save writes UI position and size while preserving other scene data.",
        {14, 326}, {330, 64});
    if (!scene_tree_nodes_.empty()) {
        scene_tree_list_->select(0);
        select_node(scene_tree_nodes_.front());
    }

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
    files_panel_->size = {216, 210};
    scene_tree_panel_->position = {16, 294};
    scene_tree_panel_->size = {216, static_cast<float>(height_ - 310)};
    if (scene_tree_list_)
        scene_tree_list_->size = {200, std::max(180.0f, static_cast<float>(height_ - 370))};
    viewport_panel_->size = {center_width, std::max(400.0f, output_y - 88.0f)};
    inspector_panel_->position = {inspector_x, 72};
    inspector_panel_->size = {std::max(300.0f, static_cast<float>(width_) - inspector_x - 16.0f),
                              static_cast<float>(height_ - 88)};
    output_panel_->position = {244, output_y};
    output_panel_->size = {static_cast<float>(width_) - 260.0f, 146};
    if (project_scene_root_)
        project_scene_root_->position = {(center_width - 640.0f) * 0.5f, 32};
}

void ProjectEditorScreen::select_node(proteus::Node* node) {
    if (!node) return;
    selected_node_ = node;
    selected_document_node_ = document_node_at_path(project_document_, selected_scene_path_);
    selected_node_label_->text = node->name;
    node_type_label_->text = "Type  " + std::string(node->class_name());
    if (const auto* ui = proteus::node_cast<proteus::NodeUI>(node)) {
        node_position_edit_->text = format_vector(ui->position);
        node_size_edit_->text = format_vector(ui->size);
        node_position_edit_->editable = true;
        node_size_edit_->editable = true;
        node_position_edit_->enabled = true;
        node_size_edit_->enabled = true;
        apply_button_->enabled = selected_document_node_ != nullptr;
    } else {
        node_position_edit_->text.clear();
        node_size_edit_->text.clear();
        node_position_edit_->editable = false;
        node_size_edit_->editable = false;
        node_position_edit_->enabled = false;
        node_size_edit_->enabled = false;
        apply_button_->enabled = false;
    }
    const auto resource = node_resource(*node);
    node_resource_label_->text = resource.empty() ? "Resource  —" : "Resource  " + resource;
    set_status("Selected " + node->name + " (" + node->class_name() + ")");
}

bool ProjectEditorScreen::apply_selected_ui_geometry(proteus::Vector2 position,
                                                       proteus::Vector2 size,
                                                       std::string& error) {
    auto* node = proteus::node_cast<proteus::NodeUI>(selected_node_);
    if (!node || !selected_document_node_) {
        error = "Select a scene UI node before editing its geometry";
        return false;
    }
    constexpr proteus::real_t max_extent = 100000.0f;
    const auto valid_coordinate = [](proteus::real_t value) {
        return std::isfinite(value) && std::abs(value) <= max_extent;
    };
    if (!valid_coordinate(position.x) || !valid_coordinate(position.y) ||
        !std::isfinite(size.x) || !std::isfinite(size.y) ||
        size.x < 0 || size.y < 0 || size.x > max_extent || size.y > max_extent) {
        error = "Position and size must be finite; size must be non-negative and no greater than 100000";
        return false;
    }

    auto updated_document = project_document_;
    auto* updated_node = document_node_at_path(updated_document, selected_scene_path_);
    if (!updated_node) {
        error = "The selected node no longer exists in the scene document";
        return false;
    }
    updated_node->properties["position"] = serialize_vector(position);
    updated_node->properties["size"] = serialize_vector(size);
    try {
        proteus::host::save_scene_document(project_root_, main_scene_path_, updated_document);
    } catch (const std::exception& exception) {
        error = exception.what();
        return false;
    }

    project_document_ = std::move(updated_document);
    selected_document_node_ = document_node_at_path(project_document_, selected_scene_path_);
    node->position = position;
    node->size = size;
    node_position_edit_->text = format_vector(position);
    node_size_edit_->text = format_vector(size);
    error.clear();
    set_status("Saved geometry for " + node->name);
    return true;
}

void ProjectEditorScreen::apply_inspector_fields() {
    proteus::Vector2 position{};
    proteus::Vector2 size{};
    if (!parse_vector(node_position_edit_->text, position) ||
        !parse_vector(node_size_edit_->text, size)) {
        set_status("Use numeric x, y values for position and size.");
        return;
    }
    std::string error;
    if (!apply_selected_ui_geometry(position, size, error))
        set_status("Cannot save Inspector values: " + error);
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
