#include "project_manager_app.hpp"

#include <proteus/sdl2.h>

#include <SDL.h>

#include <algorithm>
#include <stdexcept>
#include <utility>

ProjectManagerApp::~ProjectManagerApp() {
    actions_.reset();
    editor_screen_.reset();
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
    for (auto& message : messages) {
        if (editor_screen_) editor_screen_->set_status(std::move(message));
        else if (screen_) screen_->set_status(std::move(message));
    }
}

int ProjectManagerApp::run(int frame_limit, std::filesystem::path editor_project,
                           std::filesystem::path project_to_open) {
    if (proteus_sdl2_init() != 0) throw std::runtime_error(proteus_sdl2_error());
    const bool start_in_editor = !editor_project.empty();
    window_ = SDL_CreateWindow(start_in_editor ? "Proteus Project Editor" : "Proteus Project Manager",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        start_in_editor ? 1280 : 1120, start_in_editor ? 820 : 680,
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!window_) throw std::runtime_error(SDL_GetError());
    if (start_in_editor) SDL_SetWindowMinimumSize(window_, 1280, 700);
    renderer_ = static_cast<SDL_Renderer*>(proteus_sdl2_create_renderer(window_));
    if (!renderer_) throw std::runtime_error(SDL_GetError());

    actions_ = std::make_unique<ProjectActions>(workspace_);
    auto configure_library = [this] {
        screen_ = std::make_unique<ProjectLibraryScreen>(workspace_, renderer_);
        screen_->set_open_callback([this](const std::filesystem::path& project_root) {
            return launch_editor(project_root);
        });
        screen_->set_build_callback([this] {
            const auto project = screen_->selected_project();
            const auto platform = screen_->selected_platform();
            if (!actions_->start_build(project, platform,
                    [this](const std::string& message) { post_status(message); }))
                post_status("A build is already running.");
        });
    };
    auto configure_editor = [this](const std::filesystem::path& project_root) {
        // Both screens use the Engine's process-wide TTF service. Destroy the
        // Manager renderer before the Editor opens its font, otherwise the
        // Manager destructor closes the Editor's newly opened font.
        screen_.reset();
        editor_screen_ = std::make_unique<ProjectEditorScreen>(renderer_, project_root);
        editor_screen_->set_build_callback([this] {
            if (!actions_->start_build(editor_screen_->project_root(), "linux",
                    [this](const std::string& message) { post_status(message); }))
                post_status("A build is already running.");
        });
        SDL_SetWindowTitle(window_, "Proteus Project Editor");
        SDL_SetWindowMinimumSize(window_, 1280, 700);
        SDL_SetWindowSize(window_, 1280, 820);
    };
    if (start_in_editor) configure_editor(editor_project);
    else {
        configure_library();
        if (!project_to_open.empty() && !screen_->open_project(project_to_open))
            throw std::runtime_error("Could not open the requested project");
    }

    bool open = true;
    int frames = 0;
    while (open) {
        SDL_Event event{};
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) open = false;
            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED && screen_)
                screen_->resize(event.window.data1, event.window.data2);
            else if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED && editor_screen_)
                editor_screen_->resize(event.window.data1, event.window.data2);
            if (editor_screen_) editor_screen_->handle_event(&event);
            else if (screen_) screen_->handle_event(&event);
        }
        if (!pending_editor_project_.empty()) {
            const auto project_root = std::move(pending_editor_project_);
            try { configure_editor(project_root); }
            catch (const std::exception& error) {
                if (!screen_) configure_library();
                if (screen_) screen_->set_status("Cannot open Engine Editor: " + std::string(error.what()));
            }
        }
        drain_status();
        if (editor_screen_) {
            std::string render_error;
            if (!editor_screen_->render(render_error))
                throw std::runtime_error("Engine Editor viewport render failed: " + render_error);
        } else if (screen_) {
            screen_->render();
        }
        SDL_Delay(1);
        if (frame_limit > 0 && ++frames >= frame_limit) open = false;
    }
    return 0;
}

bool ProjectManagerApp::launch_editor(const std::filesystem::path& project_root) {
    if (!std::filesystem::is_regular_file(project_root / "proteus.project")) {
        if (screen_) screen_->set_status("Selected directory has no proteus.project file.");
        return false;
    }
    pending_editor_project_ = std::filesystem::absolute(project_root).lexically_normal();
    return true;
}
