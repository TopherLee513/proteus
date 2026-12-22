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
    enum class InspectorPropertyKind { Vector2, Vector4, Color, Scalar, Text, Boolean, UnsignedInteger, ResourcePath };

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
        proteus::Label* error = nullptr;
        std::string validation_error;
    };

    void build_scene();
    void relayout();
    void select_node(proteus::Node* node);
    void ensure_inspector_fields(std::size_t count);
    void reflow_inspector_fields();
    void apply_inspector_fields();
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
    proteus::ItemList* scene_tree_list_ = nullptr;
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
    float inspector_row_step_ = 33.0f;
    std::vector<proteus::Node*> scene_tree_nodes_;
    std::vector<std::vector<std::size_t>> scene_tree_paths_;
    std::vector<std::size_t> selected_scene_path_;
    std::function<void()> build_callback_;
    int width_ = 1280;
    int height_ = 820;
};
