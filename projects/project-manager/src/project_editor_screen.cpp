#include "project_editor_screen.hpp"
#include "host.hpp"
#include "project.hpp"

#include <proteus/scene_json.hpp>

#include <SDL.h>

#include <algorithm>
#include <array>
#include <charconv>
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

CheckBox* add_check_box(Node& parent, const char* name, Vector2 position, Vector2 size) {
    auto checkbox = std::make_unique<CheckBox>(name);
    checkbox->position = position;
    checkbox->size = size;
    return static_cast<CheckBox*>(parent.add_child(std::move(checkbox)));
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

std::string format_vector(const Vector4& value) {
    std::ostringstream output;
    output << std::setprecision(std::numeric_limits<real_t>::max_digits10)
           << value.x << ", " << value.y << ", " << value.z << ", " << value.w;
    return output.str();
}

bool parse_vector(const std::string& text, Vector4& value) {
    std::istringstream input(text);
    char first_comma = 0;
    char second_comma = 0;
    char third_comma = 0;
    if (!(input >> value.x >> first_comma >> value.y >> second_comma >> value.z >> third_comma >> value.w) ||
        first_comma != ',' || second_comma != ',' || third_comma != ',') return false;
    input >> std::ws;
    return input.eof() && std::isfinite(value.x) && std::isfinite(value.y) &&
        std::isfinite(value.z) && std::isfinite(value.w);
}

std::string format_scalar(proteus::real_t value) {
    std::ostringstream output;
    output << std::setprecision(std::numeric_limits<proteus::real_t>::max_digits10) << value;
    return output.str();
}

bool parse_scalar(const std::string& text, proteus::real_t& value) {
    std::istringstream input(text);
    if (!(input >> value)) return false;
    input >> std::ws;
    return input.eof() && std::isfinite(value);
}

std::string theme_property_value(const proteus::Theme& theme, const std::string& key) {
    const struct { const char* key; const proteus::Color* color; } colors[] = {
        {"theme_panel_background", &theme.panel_background},
        {"theme_panel_border", &theme.panel_border},
        {"theme_button_normal", &theme.button_normal},
        {"theme_button_hover", &theme.button_hover},
        {"theme_text", &theme.text},
        {"theme_focus", &theme.focus}
    };
    for (const auto& field : colors) {
        if (key == field.key)
            return format_vector({field.color->r, field.color->g, field.color->b, field.color->a});
    }
    if (key == "theme_border_width") return format_scalar(theme.border_width);
    if (key == "theme_padding") return format_scalar(theme.padding);
    if (key == "theme_button_padding") return format_scalar(theme.button_padding);
    return {};
}

bool set_theme_property(proteus::Theme& theme, const std::string& key,
                        const std::string& value) {
    const struct { const char* key; proteus::Color* color; } colors[] = {
        {"theme_panel_background", &theme.panel_background},
        {"theme_panel_border", &theme.panel_border},
        {"theme_button_normal", &theme.button_normal},
        {"theme_button_hover", &theme.button_hover},
        {"theme_text", &theme.text},
        {"theme_focus", &theme.focus}
    };
    for (const auto& field : colors) {
        if (key == field.key) {
            proteus::Vector4 parsed{};
            if (!parse_vector(value, parsed)) return false;
            *field.color = {parsed.x, parsed.y, parsed.z, parsed.w};
            return true;
        }
    }
    proteus::real_t parsed = 0;
    if (!parse_scalar(value, parsed)) return false;
    if (key == "theme_border_width") theme.border_width = parsed;
    else if (key == "theme_padding") theme.padding = parsed;
    else if (key == "theme_button_padding") theme.button_padding = parsed;
    else return false;
    return true;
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
    scene_history_.reset(project_document_);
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
    auto inspector_scroll = std::make_unique<proteus::ScrollBox>("InspectorProperties");
    inspector_scroll->position = {8, 104};
    inspector_scroll->size = {340, 424};
    inspector_scroll->vertical_scrolling = true;
    inspector_scroll->horizontal_scrolling = false;
    inspector_scroll->show_scrollbar = true;
    inspector_scroll_ = static_cast<proteus::ScrollBox*>(
        inspector_panel_->add_child(std::move(inspector_scroll)));
    apply_button_ = add_button(*inspector_panel_, "ApplyNodeGeometry", "Apply & Save",
        {14, 540}, {150, 40});
    apply_button_->pressed.connect([this] { apply_inspector_fields(); });
    undo_button_ = add_button(*inspector_panel_, "UndoSceneEdit", "Undo", {174, 540}, {72, 40});
    redo_button_ = add_button(*inspector_panel_, "RedoSceneEdit", "Redo", {256, 540}, {72, 40});
    undo_button_->pressed.connect([this] { undo_scene_change(); });
    redo_button_->pressed.connect([this] { redo_scene_change(); });
    node_resource_label_ = add_label(*inspector_panel_, "NodeResource", "Resource  —", {14, 594}, {330, 40});
    node_resource_label_->autowrap = true;
    inspector_hint_label_ = add_label(*inspector_panel_, "InspectorHint",
        "Anchors use normalized L,T,R,B. Offsets use pixels. Apply & Save keeps other scene data.",
        {14, 648}, {330, 54});
    inspector_hint_label_->autowrap = true;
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
    const float inspector_height = std::max(480.0f, static_cast<float>(height_ - 88));
    inspector_panel_->size = {std::max(300.0f, static_cast<float>(width_) - inspector_x - 16.0f),
                              inspector_height};
    const float property_step = std::min(33.0f, std::max(28.0f, (inspector_height - 276.0f) / 12.0f));
    inspector_row_step_ = property_step;
    const float action_y = 104.0f + property_step * 12.0f + 40.0f;
    inspector_scroll_->position = {8, 104};
    inspector_scroll_->size = {340, std::max(240.0f, action_y - 116.0f)};
    reflow_inspector_fields();
    apply_button_->position.y = action_y;
    undo_button_->position.y = action_y;
    redo_button_->position.y = action_y;
    node_resource_label_->position.y = action_y + 54.0f;
    inspector_hint_label_->position.y = action_y + 108.0f;
    const float hint_height = inspector_height - inspector_hint_label_->position.y - 12.0f;
    inspector_hint_label_->visible = hint_height >= 32.0f;
    inspector_hint_label_->size.y = std::max(0.0f, std::min(54.0f, hint_height));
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
    inspector_descriptors_.clear();
    const auto add_property = [this](const char* key, const char* serialized_key,
                                     const char* label, InspectorPropertyKind kind) {
        inspector_descriptors_.push_back({key, serialized_key, label, kind});
    };
    if (proteus::node_cast<proteus::NodeUI>(node)) {
        add_property("position", "position", "Position", InspectorPropertyKind::Vector2);
        add_property("size", "size", "Size", InspectorPropertyKind::Vector2);
        add_property("anchors", "anchors", "Anchors", InspectorPropertyKind::Vector4);
        add_property("offsets", "offsets", "Offsets", InspectorPropertyKind::Vector4);
        add_property("custom_minimum_size", "custom_minimum_size", "Min size", InspectorPropertyKind::Vector2);
        add_property("enabled", "enabled", "Enabled", InspectorPropertyKind::Boolean);
        add_property("expand_horizontal", "expand_horizontal", "Expand H", InspectorPropertyKind::Boolean);
        add_property("expand_vertical", "expand_vertical", "Expand V", InspectorPropertyKind::Boolean);
    }
    add_property("visible", "visible", "Visible", InspectorPropertyKind::Boolean);
    if (const auto* ui = proteus::node_cast<proteus::NodeUI>(node)) {
        add_property("theme_override", "theme_override", "Theme override", InspectorPropertyKind::Boolean);
        if (ui->theme) {
            add_property("theme_panel_background", "theme_panel_background", "Panel background", InspectorPropertyKind::Color);
            add_property("theme_panel_border", "theme_panel_border", "Panel border", InspectorPropertyKind::Color);
            add_property("theme_button_normal", "theme_button_normal", "Button normal", InspectorPropertyKind::Color);
            add_property("theme_button_hover", "theme_button_hover", "Button hover", InspectorPropertyKind::Color);
            add_property("theme_text", "theme_text", "Text color", InspectorPropertyKind::Color);
            add_property("theme_focus", "theme_focus", "Focus color", InspectorPropertyKind::Color);
            add_property("theme_border_width", "theme_border_width", "Border width", InspectorPropertyKind::Scalar);
            add_property("theme_padding", "theme_padding", "Padding", InspectorPropertyKind::Scalar);
            add_property("theme_button_padding", "theme_button_padding", "Button padding", InspectorPropertyKind::Scalar);
        }
    }
    if (proteus::node_cast<proteus::Button>(node) && !proteus::node_cast<proteus::CheckBox>(node))
        add_property("text", "text", "Text", InspectorPropertyKind::Text);
    if (proteus::node_cast<proteus::CheckBox>(node)) {
        add_property("checked", "checked", "Checked", InspectorPropertyKind::Boolean);
        add_property("text", "text", "Caption", InspectorPropertyKind::Text);
    }
    if (proteus::node_cast<proteus::Label>(node)) {
        add_property("text", "text", "Text", InspectorPropertyKind::Text);
        add_property("autowrap", "autowrap", "Wrap text", InspectorPropertyKind::Boolean);
    }
    if (proteus::node_cast<proteus::LineEdit>(node)) {
        add_property("text", "text", "Text", InspectorPropertyKind::Text);
        add_property("placeholder", "placeholder", "Placeholder", InspectorPropertyKind::Text);
        add_property("max_length", "max_length", "Max length", InspectorPropertyKind::UnsignedInteger);
        add_property("editable", "editable", "Editable", InspectorPropertyKind::Boolean);
    }
    if (proteus::node_cast<proteus::TextureRect>(node))
        add_property("texture_path", "texture", "Texture", InspectorPropertyKind::ResourcePath);
    else if (proteus::node_cast<proteus::MeshInstance3D>(node))
        add_property("mesh_path", "mesh", "Mesh", InspectorPropertyKind::ResourcePath);
    else if (proteus::node_cast<proteus::AudioStreamPlayer>(node) ||
             proteus::node_cast<proteus::VideoStreamPlayer>(node))
        add_property("stream_path", "stream", "Stream", InspectorPropertyKind::ResourcePath);

    ensure_inspector_fields(inspector_descriptors_.size());
    for (auto& field : inspector_fields_) {
        field.label->visible = false;
        field.text->visible = false;
        field.boolean->visible = false;
        field.validation_error.clear();
        field.error->text.clear();
        field.error->visible = false;
    }
    for (std::size_t index = 0; index < inspector_descriptors_.size(); ++index) {
        auto& field = inspector_fields_[index];
        const auto& descriptor = inspector_descriptors_[index];
        field.label->text = descriptor.label;
        field.label->visible = true;
        const auto value = runtime_property_value(descriptor);
        if (descriptor.kind == InspectorPropertyKind::Boolean) {
            field.boolean->checked = value == "true";
            field.boolean->visible = true;
        } else {
            field.text->text = value;
            field.text->editable = true;
            field.text->enabled = true;
            field.text->visible = true;
        }
    }
    apply_button_->enabled = selected_document_node_ != nullptr && !inspector_descriptors_.empty();
    const auto resource = node_resource(*node);
    node_resource_label_->text = resource.empty() ? "Resource  —" : "Resource  " + resource;
    inspector_scroll_->set_scroll_offset({0, 0});
    reflow_inspector_fields();
    update_history_controls();
    set_status("Selected " + node->name + " (" + node->class_name() + ")");
}

void ProjectEditorScreen::ensure_inspector_fields(std::size_t count) {
    if (inspector_fields_.size() >= count) return;
    inspector_fields_.reserve(count);
    while (inspector_fields_.size() < count) {
        const auto index = inspector_fields_.size();
        InspectorField field;
        const auto suffix = std::to_string(index);
        field.label = add_label(*inspector_scroll_, ("InspectorLabel" + suffix).c_str(),
            "", {6, 0}, {84, 28});
        field.text = add_line_edit(*inspector_scroll_, ("InspectorText" + suffix).c_str(),
            "", {94, 0}, {230, 28});
        field.boolean = add_check_box(*inspector_scroll_, ("InspectorBool" + suffix).c_str(),
            {94, 0}, {230, 28});
        field.error = add_label(*inspector_scroll_, ("InspectorError" + suffix).c_str(),
            "", {6, 0}, {318, 36});
        field.error->autowrap = true;
        auto error_theme = std::make_shared<proteus::Theme>();
        error_theme->text = {0.96f, 0.38f, 0.40f, 1.0f};
        field.error->theme = std::move(error_theme);
        field.label->visible = false;
        field.text->visible = false;
        field.boolean->visible = false;
        field.error->visible = false;
        inspector_fields_.push_back(field);
        field.text->text_changed.connect([this, index](const std::string&) {
            if (index >= inspector_fields_.size()) return;
            inspector_fields_[index].validation_error.clear();
            inspector_fields_[index].error->text.clear();
            inspector_fields_[index].error->visible = false;
            reflow_inspector_fields();
        });
        field.boolean->toggled.connect([this, index](bool) {
            if (index >= inspector_fields_.size()) return;
            inspector_fields_[index].validation_error.clear();
            inspector_fields_[index].error->text.clear();
            inspector_fields_[index].error->visible = false;
            reflow_inspector_fields();
        });
    }
    reflow_inspector_fields();
}

void ProjectEditorScreen::reflow_inspector_fields() {
    float property_y = 0;
    for (auto& field : inspector_fields_) {
        field.label->position = {6, property_y};
        field.text->position = {94, property_y};
        field.boolean->position = {94, property_y};
        field.error->position = {6, property_y + 29.0f};
        field.error->visible = !field.validation_error.empty();
        if (field.error->visible) field.error->text = "Error: " + field.validation_error;
        property_y += inspector_row_step_ + (field.error->visible ? 38.0f : 0.0f);
    }
}

std::string ProjectEditorScreen::runtime_property_value(
    const InspectorPropertyDescriptor& descriptor) const {
    if (!selected_node_) return {};
    if (descriptor.kind == InspectorPropertyKind::Vector2) {
        const auto* ui = proteus::node_cast<proteus::NodeUI>(selected_node_);
        if (!ui) return {};
        if (descriptor.key == "position") return format_vector(ui->position);
        if (descriptor.key == "size") return format_vector(ui->size);
        if (descriptor.key == "custom_minimum_size") return format_vector(ui->custom_minimum_size);
    } else if (descriptor.kind == InspectorPropertyKind::Vector4) {
        const auto* ui = proteus::node_cast<proteus::NodeUI>(selected_node_);
        if (!ui) return {};
        if (descriptor.key == "anchors") return format_vector(ui->anchors);
        if (descriptor.key == "offsets") return format_vector(ui->offsets);
    } else if (descriptor.kind == InspectorPropertyKind::ResourcePath) {
        if (!selected_document_node_) return {};
        const auto found = selected_document_node_->properties.find(descriptor.serialized_key);
        return found == selected_document_node_->properties.end() ? std::string{} : found->second;
    } else if (descriptor.kind == InspectorPropertyKind::Boolean) {
        if (descriptor.key == "visible") return selected_node_->visible ? "true" : "false";
        if (descriptor.key == "theme_override") {
            const auto* ui = proteus::node_cast<proteus::NodeUI>(selected_node_);
            return ui && ui->theme ? "true" : "false";
        }
        if (descriptor.key == "enabled") {
            const auto* ui = proteus::node_cast<proteus::NodeUI>(selected_node_);
            return ui && ui->enabled ? "true" : "false";
        }
        if (descriptor.key == "expand_horizontal") {
            const auto* ui = proteus::node_cast<proteus::NodeUI>(selected_node_);
            return ui && ui->expand_horizontal ? "true" : "false";
        }
        if (descriptor.key == "expand_vertical") {
            const auto* ui = proteus::node_cast<proteus::NodeUI>(selected_node_);
            return ui && ui->expand_vertical ? "true" : "false";
        }
        if (descriptor.key == "checked") {
            const auto* checkbox = proteus::node_cast<proteus::CheckBox>(selected_node_);
            return checkbox && checkbox->checked ? "true" : "false";
        }
        if (descriptor.key == "autowrap") {
            const auto* label = proteus::node_cast<proteus::Label>(selected_node_);
            return label && label->autowrap ? "true" : "false";
        }
        if (descriptor.key == "editable") {
            const auto* line_edit = proteus::node_cast<proteus::LineEdit>(selected_node_);
            return !line_edit || line_edit->editable ? "true" : "false";
        }
    } else if (descriptor.kind == InspectorPropertyKind::Text) {
        if (descriptor.key == "text") {
            if (const auto* button = proteus::node_cast<proteus::Button>(selected_node_)) return button->text;
            if (const auto* label = proteus::node_cast<proteus::Label>(selected_node_)) return label->text;
            if (const auto* line_edit = proteus::node_cast<proteus::LineEdit>(selected_node_)) return line_edit->text;
        }
        if (descriptor.key == "placeholder") {
            if (const auto* line_edit = proteus::node_cast<proteus::LineEdit>(selected_node_))
                return line_edit->placeholder;
        }
    } else if (descriptor.kind == InspectorPropertyKind::UnsignedInteger) {
        if (descriptor.key == "max_length") {
            if (const auto* line_edit = proteus::node_cast<proteus::LineEdit>(selected_node_))
                return std::to_string(line_edit->max_length);
        }
    } else if (descriptor.kind == InspectorPropertyKind::Color ||
               descriptor.kind == InspectorPropertyKind::Scalar) {
        if (const auto* ui = proteus::node_cast<proteus::NodeUI>(selected_node_); ui && ui->theme)
            return theme_property_value(*ui->theme, descriptor.key);
    }
    return {};
}

bool ProjectEditorScreen::validate_property_value(const InspectorPropertyDescriptor& descriptor,
                                                  std::string& value,
                                                  std::string& error) const {
    if (descriptor.kind == InspectorPropertyKind::Vector2) {
        proteus::Vector2 parsed{};
        if (!parse_vector(value, parsed)) {
            error = descriptor.label + " must use numeric x, y values";
            return false;
        }
        constexpr proteus::real_t max_extent = 100000.0f;
        if (std::abs(parsed.x) > max_extent || std::abs(parsed.y) > max_extent ||
            ((descriptor.key == "size" || descriptor.key == "custom_minimum_size") &&
             (parsed.x < 0 || parsed.y < 0))) {
            error = descriptor.label + " is outside the supported range";
            return false;
        }
        value = serialize_vector(parsed);
    } else if (descriptor.kind == InspectorPropertyKind::Vector4) {
        proteus::Vector4 parsed{};
        if (!parse_vector(value, parsed)) {
            error = descriptor.label + " must use numeric left, top, right, bottom values";
            return false;
        }
        constexpr proteus::real_t max_offset = 100000.0f;
        if (descriptor.key == "anchors") {
            if (parsed.x < 0 || parsed.x > 1 || parsed.y < 0 || parsed.y > 1 ||
                parsed.z < 0 || parsed.z > 1 || parsed.w < 0 || parsed.w > 1) {
                error = "Anchors must be normalized values from 0 to 1";
                return false;
            }
        } else if (std::abs(parsed.x) > max_offset || std::abs(parsed.y) > max_offset ||
                   std::abs(parsed.z) > max_offset || std::abs(parsed.w) > max_offset) {
            error = "Offsets must be within -100000 and 100000 pixels";
            return false;
        }
        value = format_vector(parsed);
    } else if (descriptor.kind == InspectorPropertyKind::Color) {
        proteus::Vector4 parsed{};
        if (!parse_vector(value, parsed) || parsed.x < 0 || parsed.x > 1 ||
            parsed.y < 0 || parsed.y > 1 || parsed.z < 0 || parsed.z > 1 ||
            parsed.w < 0 || parsed.w > 1) {
            error = descriptor.label + " must contain four normalized channels from 0 to 1";
            return false;
        }
        value = format_vector(parsed);
    } else if (descriptor.kind == InspectorPropertyKind::Scalar) {
        proteus::real_t parsed = 0;
        if (!parse_scalar(value, parsed) || parsed < 0 || parsed > 256) {
            error = descriptor.label + " must be between 0 and 256";
            return false;
        }
        value = format_scalar(parsed);
    } else if (descriptor.kind == InspectorPropertyKind::Text) {
        if (value.size() > 4096 || value.find('\0') != std::string::npos) {
            error = descriptor.label + " is too long or contains a null byte";
            return false;
        }
    } else if (descriptor.kind == InspectorPropertyKind::UnsignedInteger) {
        std::size_t parsed = 0;
        const auto result = std::from_chars(value.data(), value.data() + value.size(), parsed);
        if (result.ec != std::errc{} || result.ptr != value.data() + value.size() || parsed > 1000000) {
            error = descriptor.label + " must be a whole number from 0 to 1000000";
            return false;
        }
        value = std::to_string(parsed);
    } else if (descriptor.kind == InspectorPropertyKind::ResourcePath) {
        if (value.empty()) return true;
        const std::filesystem::path relative(value);
        if (relative.is_absolute() || relative.has_root_name()) {
            error = descriptor.label + " must be a project-relative file path";
            return false;
        }
        for (const auto& component : relative) {
            if (component == "..") {
                error = descriptor.label + " cannot escape the project root";
                return false;
            }
        }
        std::error_code fs_error;
        const auto root = std::filesystem::canonical(project_root_, fs_error);
        const auto target = fs_error ? std::filesystem::path{} :
            std::filesystem::canonical(root / relative, fs_error);
        if (fs_error || !std::filesystem::is_regular_file(target, fs_error) || fs_error) {
            error = descriptor.label + " does not resolve to a regular project file";
            return false;
        }
        auto root_part = root.begin();
        auto target_part = target.begin();
        for (; root_part != root.end() && target_part != target.end(); ++root_part, ++target_part)
            if (*root_part != *target_part) break;
        if (root_part != root.end()) {
            error = descriptor.label + " resolves outside the project root";
            return false;
        }
        value = std::filesystem::relative(target, root, fs_error).generic_string();
        if (fs_error) {
            error = descriptor.label + " could not be normalized inside the project";
            return false;
        }
    }
    error.clear();
    return true;
}

void ProjectEditorScreen::set_runtime_property(const InspectorPropertyDescriptor& descriptor,
                                               const std::string& value) {
    if (!selected_node_) return;
    if (descriptor.kind == InspectorPropertyKind::Vector2) {
        auto* ui = proteus::node_cast<proteus::NodeUI>(selected_node_);
        proteus::Vector2 parsed{};
        if (ui && parse_vector(value, parsed)) {
            if (descriptor.key == "position") ui->position = parsed;
            else if (descriptor.key == "size") ui->size = parsed;
            else if (descriptor.key == "custom_minimum_size") ui->custom_minimum_size = parsed;
        }
    } else if (descriptor.kind == InspectorPropertyKind::Vector4) {
        auto* ui = proteus::node_cast<proteus::NodeUI>(selected_node_);
        proteus::Vector4 parsed{};
        if (ui && parse_vector(value, parsed)) {
            if (descriptor.key == "anchors") ui->anchors = parsed;
            else if (descriptor.key == "offsets") ui->offsets = parsed;
        }
    } else if (descriptor.kind == InspectorPropertyKind::Text) {
        if (descriptor.key == "text") {
            if (auto* button = proteus::node_cast<proteus::Button>(selected_node_)) button->text = value;
            else if (auto* label = proteus::node_cast<proteus::Label>(selected_node_)) label->text = value;
            else if (auto* line_edit = proteus::node_cast<proteus::LineEdit>(selected_node_)) line_edit->text = value;
        } else if (descriptor.key == "placeholder") {
            if (auto* line_edit = proteus::node_cast<proteus::LineEdit>(selected_node_))
                line_edit->placeholder = value;
        }
    } else if (descriptor.kind == InspectorPropertyKind::Boolean) {
        const bool checked = value == "true";
        if (descriptor.key == "visible") {
            selected_node_->visible = checked;
        } else if (descriptor.key == "theme_override") {
            if (auto* ui = proteus::node_cast<proteus::NodeUI>(selected_node_)) {
                if (!checked) {
                    ui->theme.reset();
                } else {
                    auto theme = std::make_shared<proteus::Theme>();
                    if (selected_document_node_) {
                        for (const char* key : {"theme_panel_background", "theme_panel_border",
                                "theme_button_normal", "theme_button_hover", "theme_text", "theme_focus",
                                "theme_border_width", "theme_padding", "theme_button_padding"}) {
                            const auto found = selected_document_node_->properties.find(key);
                            if (found != selected_document_node_->properties.end())
                                (void)set_theme_property(*theme, key, found->second);
                        }
                    }
                    ui->theme = std::move(theme);
                }
            }
        } else if (descriptor.key == "enabled") {
            if (auto* ui = proteus::node_cast<proteus::NodeUI>(selected_node_)) ui->enabled = checked;
        } else if (descriptor.key == "expand_horizontal") {
            if (auto* ui = proteus::node_cast<proteus::NodeUI>(selected_node_)) ui->expand_horizontal = checked;
        } else if (descriptor.key == "expand_vertical") {
            if (auto* ui = proteus::node_cast<proteus::NodeUI>(selected_node_)) ui->expand_vertical = checked;
        } else if (descriptor.key == "checked") {
            if (auto* checkbox = proteus::node_cast<proteus::CheckBox>(selected_node_)) checkbox->set_checked(checked);
        } else if (descriptor.key == "autowrap") {
            if (auto* label = proteus::node_cast<proteus::Label>(selected_node_)) label->autowrap = checked;
        } else if (descriptor.key == "editable") {
            if (auto* line_edit = proteus::node_cast<proteus::LineEdit>(selected_node_)) line_edit->editable = checked;
        }
    } else if (descriptor.kind == InspectorPropertyKind::UnsignedInteger) {
        if (descriptor.key == "max_length") {
            if (auto* line_edit = proteus::node_cast<proteus::LineEdit>(selected_node_)) {
                std::size_t parsed = 0;
                const auto result = std::from_chars(value.data(), value.data() + value.size(), parsed);
                if (result.ec == std::errc{} && result.ptr == value.data() + value.size())
                    line_edit->max_length = parsed;
            }
        }
    } else if (descriptor.kind == InspectorPropertyKind::Color ||
               descriptor.kind == InspectorPropertyKind::Scalar) {
        if (auto* ui = proteus::node_cast<proteus::NodeUI>(selected_node_)) {
            auto theme = ui->theme ? std::make_shared<proteus::Theme>(*ui->theme) :
                std::make_shared<proteus::Theme>();
            if (set_theme_property(*theme, descriptor.key, value)) ui->theme = std::move(theme);
        }
    } else if (descriptor.kind == InspectorPropertyKind::ResourcePath) {
        std::string resolved;
        if (!value.empty()) {
            std::error_code error;
            const auto path = std::filesystem::canonical(project_root_ / value, error);
            if (!error) resolved = path.string();
        }
        if (auto* texture = proteus::node_cast<proteus::TextureRect>(selected_node_)) texture->texture_path = resolved;
        else if (auto* mesh = proteus::node_cast<proteus::MeshInstance3D>(selected_node_)) mesh->mesh_path = resolved;
        else if (auto* audio = proteus::node_cast<proteus::AudioStreamPlayer>(selected_node_)) audio->stream.path = resolved;
        else if (auto* video = proteus::node_cast<proteus::VideoStreamPlayer>(selected_node_)) video->stream.path = resolved;
    }
}

void ProjectEditorScreen::apply_inspector_fields() {
    if (!selected_node_ || !selected_document_node_) {
        set_status("Select a scene node before editing Inspector properties.");
        return;
    }
    auto updated_document = project_document_;
    auto* updated_node = document_node_at_path(updated_document, selected_scene_path_);
    if (!updated_node) {
        set_status("Cannot save Inspector values: selected node is missing from the document.");
        return;
    }
    std::vector<std::string> values;
    values.reserve(inspector_descriptors_.size());
    for (std::size_t index = 0; index < inspector_descriptors_.size(); ++index) {
        const auto& descriptor = inspector_descriptors_[index];
        auto& field = inspector_fields_[index];
        std::string value;
        if (descriptor.kind == InspectorPropertyKind::Boolean)
            value = field.boolean->checked ? "true" : "false";
        else
            value = field.text->text;
        std::string error;
        if (!validate_property_value(descriptor, value, error)) {
            field.validation_error = error;
            reflow_inspector_fields();
            const auto reveal_y = field.label->position.y + 68.0f - inspector_scroll_->size.y;
            inspector_scroll_->set_scroll_offset({0, std::max<proteus::real_t>(0, reveal_y)});
            set_status("Cannot save Inspector values: " + error);
            return;
        }
        if (!field.validation_error.empty()) {
            field.validation_error.clear();
            field.error->text.clear();
            field.error->visible = false;
            reflow_inspector_fields();
        }

        const auto current = runtime_property_value(descriptor);
        bool changed = current != value;
        if (descriptor.kind == InspectorPropertyKind::Vector2) {
            proteus::Vector2 old_value{}, new_value{};
            changed = !parse_vector(current, old_value) || !parse_vector(value, new_value) ||
                old_value.x != new_value.x || old_value.y != new_value.y;
        }
        if (changed) updated_node->properties[descriptor.serialized_key] = value;
        values.push_back(std::move(value));
    }

    auto updated_history = scene_history_;
    updated_history.record(updated_document);
    try {
        proteus::host::save_scene_document(project_root_, main_scene_path_, updated_document);
    } catch (const std::exception& exception) {
        set_status("Cannot save Inspector values: " + std::string(exception.what()));
        return;
    }

    project_document_ = std::move(updated_document);
    scene_history_ = std::move(updated_history);
    selected_document_node_ = document_node_at_path(project_document_, selected_scene_path_);
    for (std::size_t index = 0; index < inspector_descriptors_.size(); ++index)
        set_runtime_property(inspector_descriptors_[index], values[index]);
    select_node(selected_node_);
    update_history_controls();
    set_status("Saved Inspector properties for " + selected_node_->name);
}

void ProjectEditorScreen::update_history_controls() {
    if (undo_button_) undo_button_->enabled = scene_history_.can_undo();
    if (redo_button_) redo_button_->enabled = scene_history_.can_redo();
}

void ProjectEditorScreen::sync_runtime_node(proteus::Node& runtime,
                                            const proteus::host::SceneNode& document) {
    const auto value = [&document](const char* key, const char* fallback = "") -> std::string {
        const auto found = document.properties.find(key);
        return found == document.properties.end() ? fallback : found->second;
    };
    const auto boolean = [&value](const char* key, bool fallback) {
        const auto found = value(key, fallback ? "true" : "false");
        return found == "true" || found == "1";
    };
    if (auto* ui = proteus::node_cast<proteus::NodeUI>(&runtime)) {
        proteus::Vector2 parsed{};
        if (parse_vector(value("position", "0,0"), parsed)) ui->position = parsed;
        if (parse_vector(value("size", "0,0"), parsed)) ui->size = parsed;
        if (parse_vector(value("custom_minimum_size", "0,0"), parsed)) ui->custom_minimum_size = parsed;
        proteus::Vector4 parsed_four{};
        if (parse_vector(value("anchors", "0,0,0,0"), parsed_four)) ui->anchors = parsed_four;
        if (parse_vector(value("offsets", "0,0,0,0"), parsed_four)) ui->offsets = parsed_four;
        ui->enabled = boolean("enabled", true);
        ui->expand_horizontal = boolean("expand_horizontal", false);
        ui->expand_vertical = boolean("expand_vertical", false);
        if (boolean("theme_override", false)) {
            auto theme = std::make_shared<proteus::Theme>();
            for (const char* key : {"theme_panel_background", "theme_panel_border",
                    "theme_button_normal", "theme_button_hover", "theme_text", "theme_focus",
                    "theme_border_width", "theme_padding", "theme_button_padding"}) {
                const auto serialized = value(key);
                if (!serialized.empty()) (void)set_theme_property(*theme, key, serialized);
            }
            ui->theme = std::move(theme);
        } else {
            ui->theme.reset();
        }
    }
    runtime.visible = boolean("visible", true);
    if (auto* button = proteus::node_cast<proteus::Button>(&runtime))
        button->text = value("text");
    if (auto* checkbox = proteus::node_cast<proteus::CheckBox>(&runtime))
        checkbox->checked = boolean("checked", false);
    if (auto* label = proteus::node_cast<proteus::Label>(&runtime)) {
        label->text = value("text");
        label->autowrap = boolean("autowrap", false);
    }
    if (auto* line_edit = proteus::node_cast<proteus::LineEdit>(&runtime)) {
        line_edit->text = value("text");
        line_edit->placeholder = value("placeholder");
        std::size_t max_length = 0;
        const auto serialized_max = value("max_length", "0");
        const auto parsed_max = std::from_chars(serialized_max.data(),
            serialized_max.data() + serialized_max.size(), max_length);
        if (parsed_max.ec == std::errc{} && parsed_max.ptr == serialized_max.data() + serialized_max.size())
            line_edit->max_length = max_length;
        line_edit->editable = boolean("editable", true);
    }
    const auto resolved_path = [this, &value](const char* key) {
        const auto relative = value(key);
        if (relative.empty()) return std::string{};
        std::error_code error;
        const auto resolved = std::filesystem::canonical(project_root_ / relative, error);
        return error ? std::string{} : resolved.string();
    };
    if (auto* texture = proteus::node_cast<proteus::TextureRect>(&runtime))
        texture->texture_path = resolved_path("texture");
    if (auto* mesh = proteus::node_cast<proteus::MeshInstance3D>(&runtime))
        mesh->mesh_path = resolved_path("mesh");
    if (auto* audio = proteus::node_cast<proteus::AudioStreamPlayer>(&runtime))
        audio->stream.path = resolved_path("stream");
    if (auto* video = proteus::node_cast<proteus::VideoStreamPlayer>(&runtime))
        video->stream.path = resolved_path("stream");

    const auto child_count = std::min(runtime.children().size(), document.children.size());
    for (std::size_t index = 0; index < child_count; ++index)
        sync_runtime_node(*runtime.children()[index], document.children[index]);
}

bool ProjectEditorScreen::restore_document(const proteus::host::SceneDocument& document,
                                           std::string& error) {
    auto restored_document = document;
    try {
        proteus::host::save_scene_document(project_root_, main_scene_path_, restored_document);
    } catch (const std::exception& exception) {
        error = exception.what();
        return false;
    }

    project_document_ = std::move(restored_document);
    if (!scene_tree_nodes_.empty()) sync_runtime_node(*scene_tree_nodes_.front(), project_document_.root);
    selected_document_node_ = document_node_at_path(project_document_, selected_scene_path_);
    if (selected_node_) select_node(selected_node_);
    error.clear();
    return true;
}

void ProjectEditorScreen::undo_scene_change() {
    auto updated_history = scene_history_;
    auto updated_document = project_document_;
    if (!updated_history.undo(updated_document)) return;
    std::string error;
    if (!restore_document(updated_document, error)) {
        set_status("Undo could not save the scene: " + error);
        return;
    }
    scene_history_ = std::move(updated_history);
    update_history_controls();
    set_status("Undid the last Inspector change.");
}

void ProjectEditorScreen::redo_scene_change() {
    auto updated_history = scene_history_;
    auto updated_document = project_document_;
    if (!updated_history.redo(updated_document)) return;
    std::string error;
    if (!restore_document(updated_document, error)) {
        set_status("Redo could not save the scene: " + error);
        return;
    }
    scene_history_ = std::move(updated_history);
    update_history_controls();
    set_status("Redid the last Inspector change.");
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

bool ProjectEditorScreen::has_inspector_validation_error() const noexcept {
    return std::any_of(inspector_fields_.begin(), inspector_fields_.end(),
        [](const InspectorField& field) { return !field.validation_error.empty(); });
}

void ProjectEditorScreen::set_build_callback(std::function<void()> callback) {
    build_callback_ = std::move(callback);
}
