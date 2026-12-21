#include "project_actions.hpp"

#include <exception>

ProjectActions::ProjectActions(proteus::host::Workspace& workspace) : workspace_(workspace) {}

ProjectActions::~ProjectActions() {
    if (worker_.joinable()) worker_.join();
}

bool ProjectActions::running() const noexcept {
    return running_.load(std::memory_order_acquire);
}

void ProjectActions::join_finished() {
    if (!running() && worker_.joinable()) worker_.join();
}

bool ProjectActions::start_build(const std::filesystem::path& project_root,
                                 const std::string& platform, Status status) {
    join_finished();
    bool expected = false;
    if (!running_.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) return false;

    worker_ = std::thread([this, root = project_root, platform, status = std::move(status)]() mutable {
        const auto report = [&status](const std::string& text) { if (status) status(text); };
        try {
            auto profile = workspace_.discover(workspace_.load(platform));
            proteus::host::Project project;
            project.name = root.filename().string();
            project.source = root.string();
            project.jobs = 2;
            report("Building Engine and project for " + platform + "…");
            const int result = workspace_.execute("engine-project-build", profile, project,
                [&report](const std::string& line) { report(line); });
            report(result == 0 ? "Build finished successfully." :
                "Build failed with exit code " + std::to_string(result) + ".");
        } catch (const std::exception& error) {
            report(std::string("Build failed: ") + error.what());
        }
        running_.store(false, std::memory_order_release);
    });
    return true;
}
