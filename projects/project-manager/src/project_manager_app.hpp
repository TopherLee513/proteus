#pragma once

#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "host.hpp"

#include "project_actions.hpp"
#include "project_library_screen.hpp"

struct SDL_Window;
struct SDL_Renderer;

class ProjectManagerApp {
public:
    ProjectManagerApp() = default;
    ~ProjectManagerApp();
    ProjectManagerApp(const ProjectManagerApp&) = delete;
    ProjectManagerApp& operator=(const ProjectManagerApp&) = delete;
    int run(int frame_limit = 0);

private:
    void post_status(std::string message);
    void drain_status();
    bool launch_editor(const std::filesystem::path& project_root);
    proteus::host::Workspace workspace_;
    std::unique_ptr<ProjectActions> actions_;
    std::unique_ptr<ProjectLibraryScreen> screen_;
    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    bool editor_started_ = false;
    std::mutex status_mutex_;
    std::vector<std::string> pending_status_;
};
