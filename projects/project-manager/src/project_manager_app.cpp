#include "project_manager_app.hpp"

#include <proteus/sdl2.h>

#include <SDL.h>

#include <algorithm>
#include <cstdlib>
#include <spawn.h>
#include <stdexcept>
#include <utility>

extern char** environ;

ProjectManagerApp::~ProjectManagerApp() {
    actions_.reset();
    screen_.reset();
    if (renderer_) SDL_DestroyRenderer(renderer_);
    if (window_) SDL_DestroyWindow(window_);
    proteus_sdl2_shutdown();
}

void ProjectManagerApp::post_status(std::string message) {
    std::lock_guard<std::mutex> lock(status_mutex_);
    pending_status_.push_back(std::move(message));
    if (pending_status_.size() > 64) pending_status_.erase(pending_status_.begin());
}

void ProjectManagerApp::drain_status() {
    std::vector<std::string> messages;
    {
        std::lock_guard<std::mutex> lock(status_mutex_);
        messages.swap(pending_status_);
    }
    for (auto& message : messages) screen_->set_status(std::move(message));
}

int ProjectManagerApp::run(int frame_limit) {
    if (proteus_sdl2_init() != 0) throw std::runtime_error(proteus_sdl2_error());
    window_ = SDL_CreateWindow("Proteus Project Manager", SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED, 1120, 680,
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!window_) throw std::runtime_error(SDL_GetError());
    renderer_ = static_cast<SDL_Renderer*>(proteus_sdl2_create_renderer(window_));
    if (!renderer_) throw std::runtime_error(SDL_GetError());

    screen_ = std::make_unique<ProjectLibraryScreen>(workspace_, renderer_);
    actions_ = std::make_unique<ProjectActions>(workspace_);
    screen_->set_open_callback([this](const std::filesystem::path& project_root) {
        return launch_editor(project_root);
    });
    screen_->set_build_callback([this] {
        const auto project = screen_->selected_project();
        const auto platform = screen_->selected_platform();
        if (!actions_->start_build(project, platform,
                [this](const std::string& message) { post_status(message); })) {
            post_status("A build is already running.");
        }
    });

    bool open = true;
    int frames = 0;
    while (open) {
        SDL_Event event{};
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) open = false;
            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
                screen_->resize(event.window.data1, event.window.data2);
            screen_->handle_event(&event);
        }
        if (editor_started_) {
            open = false;
            continue;
        }
        drain_status();
        screen_->render();
        SDL_Delay(1);
        if (frame_limit > 0 && ++frames >= frame_limit) open = false;
    }
    return 0;
}

bool ProjectManagerApp::launch_editor(const std::filesystem::path& project_root) {
    std::filesystem::path executable;
    if (const char* override_path = std::getenv("PROTEUS_EDITOR_EXECUTABLE");
        override_path && *override_path) {
        executable = override_path;
    } else {
        char* base_path = SDL_GetBasePath();
        if (!base_path) {
            screen_->set_status(std::string("Cannot locate Proteus Editor: ") + SDL_GetError());
            return false;
        }
        executable = std::filesystem::path(base_path) / "proteus-gui";
        SDL_free(base_path);
    }
    if (!std::filesystem::is_regular_file(executable)) {
        screen_->set_status("Proteus Editor executable not found: " + executable.string());
        return false;
    }

    const std::string executable_arg = executable.string();
    const std::string project_arg = std::filesystem::absolute(project_root).lexically_normal().string();
    char* const arguments[] = {const_cast<char*>(executable_arg.c_str()),
        const_cast<char*>("--project"), const_cast<char*>(project_arg.c_str()), nullptr};
    pid_t child = 0;
    const int result = posix_spawn(&child, executable_arg.c_str(), nullptr, nullptr,
        arguments, environ);
    if (result != 0) {
        screen_->set_status("Could not start Proteus Editor (error " + std::to_string(result) + ").");
        return false;
    }
    editor_started_ = true;
    return true;
}
