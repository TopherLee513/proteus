#pragma once

#include <proteus/scene.hpp>
#include <proteus/ui_sdl2.hpp>

#include <filesystem>
#include <functional>
#include <memory>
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

private:
    void build_scene();
    void relayout();
    void select_node(proteus::Node* node);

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
    proteus::Panel* output_panel_ = nullptr;
    proteus::ItemList* scene_tree_list_ = nullptr;
    proteus::Control* project_scene_root_ = nullptr;
    proteus::Node* selected_node_ = nullptr;
    proteus::Button* build_button_ = nullptr;
    proteus::Label* status_label_ = nullptr;
    proteus::Label* selected_node_label_ = nullptr;
    proteus::Label* node_type_label_ = nullptr;
    proteus::Label* node_position_label_ = nullptr;
    proteus::Label* node_size_label_ = nullptr;
    proteus::Label* node_resource_label_ = nullptr;
    std::vector<proteus::Node*> scene_tree_nodes_;
    std::function<void()> build_callback_;
    int width_ = 1280;
    int height_ = 820;
};
