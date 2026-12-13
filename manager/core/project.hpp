#pragma once

#include "host.hpp"

namespace proteus::host {

/** Portable metadata stored in a Proteus project root. */
struct ProjectMetadata {
    int schema_version = 1;
    std::string title;
    std::string description;
    std::string version = "0.1.0";
    std::string author;
    std::string license = "MIT";
    std::string project_type = "game";
    std::string engine = "ProteusEngine";
    std::string engine_version;
    std::string application_id;
    std::string language = "C++17";
    std::string entry_point = "src/main.cpp";
    std::string main_scene = "scenes/main.scene.json";
    std::vector<std::string> asset_roots = {"assets"};
};

/** Create default metadata using the directory name as the initial title. */
ProjectMetadata default_project_metadata(const fs::path& project_root);

/** Read and validate `<project_root>/proteus.project`; throw with a useful diagnostic on failure. */
ProjectMetadata load_project_metadata(const fs::path& project_root);

/** Atomically save validated project metadata to `<project_root>/proteus.project`. */
void save_project_metadata(const fs::path& project_root, const ProjectMetadata& metadata);

/** Initialize an empty directory with a CMake starter, source, scene and `proteus.project`. */
void initialize_project(const fs::path& project_root, const ProjectMetadata& metadata);

}
