#pragma once

#include <proteus/scene.hpp>

#include <atomic>
#include <filesystem>
#include <functional>
#include <string>
#include <thread>
#include <vector>

#include "host.hpp"
#include "project.hpp"

class ProjectActions {
public:
    using Status = std::function<void(const std::string&)>;
    explicit ProjectActions(proteus::host::Workspace& workspace);
    ~ProjectActions();
    ProjectActions(const ProjectActions&) = delete;
    ProjectActions& operator=(const ProjectActions&) = delete;

    bool start_build(const std::filesystem::path& project_root,
                     const std::string& platform, Status status);
    bool running() const noexcept;

private:
    void join_finished();
    proteus::host::Workspace& workspace_;
    std::thread worker_;
    std::atomic<bool> running_{false};
};
