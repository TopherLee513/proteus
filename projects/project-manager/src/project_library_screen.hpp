#pragma once

#include <proteus/scene.hpp>
#include <proteus/ui_sdl2.hpp>

#include <filesystem>
#include <array>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "project.hpp"

class ProjectLibraryScreen {
public:
    ProjectLibraryScreen(proteus::host::Workspace& workspace, void* sdl_renderer);
    proteus::SceneTree& scene() noexcept { return scene_; }
    const std::filesystem::path& selected_project() const noexcept { return selected_project_; }
    const std::string& selected_platform() const noexcept { return selected_platform_; }
    void set_build_callback(std::function<void()> callback);

    void resize(int width, int height);
    void refresh();
    void select_platform(std::string platform);
    void set_status(std::string status);
    void set_open_callback(std::function<bool(const std::filesystem::path&)> callback);
    void handle_event(const void* event);
    void render();
    bool open_project(const std::filesystem::path& project_root);
    bool open_selected();

private:
    void build_scene();
    void relayout(int width, int height);
    void load_projects();
    void show_selected_project();
    void update_target_status();
    void update_feature_status();

    proteus::host::Workspace& workspace_;
    void* native_renderer_ = nullptr;
    std::filesystem::path library_root_;
    std::filesystem::path selected_project_;
    std::string selected_platform_ = "linux";
    std::vector<proteus::host::ProjectLibraryEntry> projects_;
    proteus::Sdl2UiRenderer renderer_;
    proteus::SceneTree scene_;
    proteus::Label* title_label_ = nullptr;
    proteus::Label* details_label_ = nullptr;
    proteus::Label* description_label_ = nullptr;
    std::array<proteus::Label*, 3> feature_headers_{};
    proteus::Label* target_label_ = nullptr;
    proteus::Label* feature_label_ = nullptr;
    proteus::Label* status_label_ = nullptr;
    proteus::Button* open_button_ = nullptr;
    proteus::Button* build_button_ = nullptr;
    proteus::Button* refresh_button_ = nullptr;
    proteus::ScrollBox* project_scroll_box_ = nullptr;
    proteus::LineEdit* search_ = nullptr;
    proteus::TextureRect* selected_icon_ = nullptr;
    std::vector<proteus::Button*> project_buttons_;
    std::vector<proteus::TextureRect*> project_icons_;
    std::vector<proteus::Label*> project_names_;
    std::vector<proteus::Label*> project_paths_;
    std::vector<proteus::Label*> feature_labels_;
    std::array<std::array<proteus::TextureRect*, 3>, 6> feature_status_icons_{};
    std::vector<std::size_t> project_button_indices_;
    std::vector<std::size_t> filtered_project_indices_;
    std::vector<proteus::Button*> platform_buttons_;
    std::function<void()> build_callback_;
    std::function<bool(const std::filesystem::path&)> open_callback_;
    int width_ = 1120;
    int height_ = 680;
};
