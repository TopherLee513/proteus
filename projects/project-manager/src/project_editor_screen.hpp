#pragma once

#include <proteus/scene.hpp>
#include <proteus/ui_sdl2.hpp>

#include "project.hpp"

#include <filesystem>
#include <functional>
#include <memory>
#include <map>
#include <string>
#include <vector>

/** Engine-rendered first Project Editor screen with a live NodeUI scene view. */
class ProjectEditorScreen {
public:
    ProjectEditorScreen(void* sdl_renderer, std::filesystem::path project_root);

    void resize(int width, int height);
    void handle_event(const void* event);
    bool render(std::string& error);
    void set_status(std::string status);
    void set_build_callback(std::function<void()> callback);
    const std::filesystem::path& project_root() const noexcept { return project_root_; }
    const std::string& selected_node_name() const noexcept {
        static const std::string empty;
        return selected_node_ ? selected_node_->name : empty;
    }
    /** Return whether the currently selected node has an invalid Inspector value. */
    bool has_inspector_validation_error() const noexcept;

private:
    enum class InspectorPropertyKind { Vector2, Vector4, Color, ColorPicker, Scalar, Text, Boolean, UnsignedInteger, ResourcePath };

    struct InspectorPropertyDescriptor {
        std::string key;
        std::string serialized_key;
        std::string label;
        InspectorPropertyKind kind;
    };

    struct InspectorField {
        proteus::Label* label = nullptr;
        proteus::LineEdit* text = nullptr;
        proteus::CheckBox* boolean = nullptr;
        proteus::Button* color = nullptr;
        std::shared_ptr<proteus::Theme> color_theme;
        proteus::Button* browse = nullptr;
        proteus::Label* error = nullptr;
        std::string validation_error;
    };

    /** Editor-owned controller declaration for one runtime component's fields. */
    struct InspectorComponentController {
        std::string component_name;
        std::function<bool(const proteus::Node&)> matches;
        std::vector<InspectorPropertyDescriptor> properties;
    };

    void build_scene();
    void relayout();
    void initialize_inspector_controllers();
    void select_node(proteus::Node* node);
    void ensure_inspector_fields(std::size_t count);
    void reflow_inspector_fields();
    void apply_inspector_fields();
    void add_node(const std::string& type);
    void remove_selected_node();
    void refresh_scene_tree();
    void refresh_project_files();
    void refresh_resource_picker();
    void open_resource_picker(std::size_t inspector_field);
    void open_color_picker(std::size_t inspector_field);
    void choose_resource_picker_entry();
    void set_color_picker_value(const std::string& value);
    void begin_canvas_drag(float x, float y);
    void update_canvas_drag(float x, float y);
    void finish_canvas_drag();
    bool selected_canvas_rect(proteus::Rect2& rectangle) const;
    std::string runtime_property_value(const InspectorPropertyDescriptor& descriptor) const;
    void set_runtime_property(const InspectorPropertyDescriptor& descriptor,
                              const std::string& value);
    bool validate_property_value(const InspectorPropertyDescriptor& descriptor,
                                 std::string& value, std::string& error) const;
    void sync_runtime_node(proteus::Node& runtime, const proteus::host::SceneNode& document);
    void undo_scene_change();
    void redo_scene_change();
    void update_history_controls();
    bool restore_document(const proteus::host::SceneDocument& document, std::string& error);

    std::filesystem::path project_root_;
    void* native_renderer_ = nullptr;
    proteus::Sdl2UiRenderer renderer_;
    std::unique_ptr<proteus::SceneTree> scene_;
    proteus::NodeUI* editor_root_ = nullptr;
    proteus::Panel* header_panel_ = nullptr;
    proteus::Panel* files_panel_ = nullptr;
    proteus::Panel* scene_tree_panel_ = nullptr;
    proteus::Panel* viewport_panel_ = nullptr;
    proteus::Panel* inspector_panel_ = nullptr;
    proteus::ScrollBox* inspector_scroll_ = nullptr;
    proteus::Panel* output_panel_ = nullptr;
    proteus::Panel* resource_picker_panel_ = nullptr;
    proteus::Panel* color_picker_panel_ = nullptr;
    proteus::ItemList* scene_tree_list_ = nullptr;
    proteus::ItemList* project_file_list_ = nullptr;
    proteus::ItemList* resource_picker_list_ = nullptr;
    proteus::Label* scene_feedback_label_ = nullptr;
    proteus::Label* project_file_location_ = nullptr;
    proteus::Label* resource_picker_location_ = nullptr;
    proteus::Label* resource_picker_title_ = nullptr;
    proteus::Button* add_label_button_ = nullptr;
    proteus::Button* add_button_button_ = nullptr;
    proteus::Button* add_texture_button_ = nullptr;
    proteus::Button* add_panel_button_ = nullptr;
    proteus::Button* add_checkbox_button_ = nullptr;
    proteus::Button* add_line_edit_button_ = nullptr;
    proteus::Button* add_color_rect_button_ = nullptr;
    proteus::Button* remove_node_button_ = nullptr;
    proteus::Button* project_file_up_button_ = nullptr;
    proteus::Button* resource_picker_up_button_ = nullptr;
    proteus::Button* resource_picker_open_button_ = nullptr;
    proteus::Button* resource_picker_choose_button_ = nullptr;
    proteus::Button* resource_picker_cancel_button_ = nullptr;
    proteus::Button* resource_picker_quick_button_ = nullptr;
    proteus::LineEdit* project_file_search_ = nullptr;
    proteus::LineEdit* color_picker_rgba_ = nullptr;
    proteus::Button* color_picker_apply_button_ = nullptr;
    proteus::Button* color_picker_cancel_button_ = nullptr;
    std::vector<proteus::Button*> color_picker_swatches_;
    std::vector<proteus::host::ProjectResourceEntry> project_file_entries_;
    std::vector<proteus::host::ProjectResourceEntry> resource_picker_entries_;
    std::filesystem::path project_file_directory_;
    std::filesystem::path resource_picker_directory_;
    proteus::host::ProjectResourceFilter resource_picker_filter_ = proteus::host::ProjectResourceFilter::Image;
    std::size_t resource_picker_inspector_field_ = 0;
    std::size_t resource_picker_selected_entry_ = static_cast<std::size_t>(-1);
    bool resource_picker_quick_mode_ = false;
    proteus::Control* project_scene_root_ = nullptr;
    proteus::Node* selected_node_ = nullptr;
    proteus::host::SceneDocument project_document_;
    proteus::host::SceneHistory scene_history_;
    proteus::host::SceneNode* selected_document_node_ = nullptr;
    std::string main_scene_path_;
    proteus::Button* build_button_ = nullptr;
    proteus::Button* apply_button_ = nullptr;
    proteus::Button* undo_button_ = nullptr;
    proteus::Button* redo_button_ = nullptr;
    proteus::Label* status_label_ = nullptr;
    proteus::Label* selected_node_label_ = nullptr;
    proteus::Label* node_type_label_ = nullptr;
    proteus::Label* node_resource_label_ = nullptr;
    proteus::Label* inspector_hint_label_ = nullptr;
    std::vector<InspectorField> inspector_fields_;
    std::vector<InspectorPropertyDescriptor> inspector_descriptors_;
    std::vector<InspectorComponentController> inspector_controllers_;
    float inspector_row_step_ = 33.0f;
    std::vector<proteus::Node*> scene_tree_nodes_;
    std::vector<std::vector<std::size_t>> scene_tree_paths_;
    std::vector<std::size_t> selected_scene_path_;
    proteus::NodeUI* canvas_drag_node_ = nullptr;
    proteus::Vector2 canvas_drag_start_{};
    proteus::Vector2 canvas_drag_position_{};
    proteus::Vector2 canvas_drag_size_{};
    proteus::Vector4 canvas_drag_offsets_{};
    bool canvas_drag_resize_ = false;
    std::function<void()> build_callback_;
    int width_ = 1280;
    int height_ = 820;
};
