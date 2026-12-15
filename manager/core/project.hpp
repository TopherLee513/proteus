#pragma once

#include "host.hpp"

#include <map>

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

/** A Proteus-owned scene node. Node types are serialized by name, not C++ ABI. */
struct SceneNode {
    std::string type = "Node";
    std::string name = "Node";
    std::vector<SceneNode> children;
    std::map<std::string, std::string> properties;
};

/** Versioned editor scene document. This is a host-side document model only. */
struct SceneDocument {
    int schema_version = 1;
    SceneNode root;
};

/** Create default metadata using the directory name as the initial title. */
ProjectMetadata default_project_metadata(const fs::path& project_root);

/** Read and validate `<project_root>/proteus.project`; throw with a useful diagnostic on failure. */
ProjectMetadata load_project_metadata(const fs::path& project_root);

/** Atomically save validated project metadata to `<project_root>/proteus.project`. */
void save_project_metadata(const fs::path& project_root, const ProjectMetadata& metadata);

/** Initialize an empty directory with a CMake starter, source, scene and `proteus.project`. */
void initialize_project(const fs::path& project_root, const ProjectMetadata& metadata);

/** Load and validate a project-relative Proteus scene document. */
SceneDocument load_scene_document(const fs::path& project_root, const std::string& relative_path);

/** Atomically save a validated project-relative Proteus scene document. */
void save_scene_document(const fs::path& project_root, const std::string& relative_path,
                         const SceneDocument& scene);

/** Remove scene subtrees whose required platform does not match the export target.
 * WiiUGamePadViewport implicitly requires `wiiu`; other nodes may set the
 * string property `requires_platform`. Returns the number of removed nodes.
 */
std::size_t filter_scene_for_platform(SceneDocument& scene, const std::string& platform);

}
