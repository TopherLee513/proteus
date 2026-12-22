#pragma once

#include "host.hpp"

#include <map>
#include <optional>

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

/** A direct child project discovered in a user-selected Proteus project library. */
struct ProjectLibraryEntry {
    fs::path root;
    ProjectMetadata metadata;
    std::string error;
    bool valid() const noexcept { return error.empty(); }
};

/** Filter accepted files in a project asset picker. Directories remain visible
 * for every filter so users can navigate to matching resources.
 */
enum class ProjectResourceFilter { Any, Image, Model, Audio, Video };

/** One visible entry in the project-rooted resource browser. Paths are always
 * project-relative and symlinks/hidden entries are omitted.
 */
struct ProjectResourceEntry {
    std::string name;
    std::string relative_path;
    bool directory = false;
};

/** A Proteus-owned scene node. Node types are serialized by name, not C++ ABI. */
struct SceneNode {
    std::string type = "Node";
    std::string name = "Node";
    std::vector<SceneNode> children;
    std::map<std::string, std::string> properties;
    /** Stable editor identity serialized as an optional schema-v1 `id` field. */
    std::string id;
};

/** Create a scene node with the editor's type-specific starting properties. */
SceneNode make_default_scene_node(std::string type, std::string name = {});

/** Serializable NodePath-to-method edge for the supported UI signal subset. */
struct SceneSignalConnection {
    std::string source_path;
    std::string signal;
    std::string target_path;
    std::string method;
};

/** Versioned editor scene document. This is a host-side document model only. */
struct SceneDocument {
    int schema_version = 1;
    SceneNode root;
    std::vector<SceneSignalConnection> connections;
    /** True when a legacy loaded document received generated node IDs. */
    bool requires_save = false;
};

/** Build evidence for one feature inferred from a project's scene and CMake. */
struct ProjectFeatureStatus {
    std::string id;
    std::string label;
    /** Platform-specific CMake target, empty when no backend is defined. */
    std::string target;
    bool required = false;
    /** True when the root project CMake text names the target. */
    bool linked = false;
    /** True only when a successful project build is current for this profile. */
    bool verified = false;
};

/** Inspect scene requirements and root CMake declarations for the project
 * feature table. `build_verified` must represent a successful build of this
 * exact project and selected SDK profile; it does not prove runtime behavior.
 */
std::vector<ProjectFeatureStatus> inspect_project_features(
    const SceneDocument& scene, const std::string& platform,
    const std::string& root_cmake_text, bool build_verified);

/** Bounded snapshot history for reversible scene editing. */
class SceneHistory {
public:
    explicit SceneHistory(std::size_t limit = 100);
    void reset(const SceneDocument& scene);
    bool record(const SceneDocument& scene);
    bool undo(SceneDocument& scene);
    bool redo(SceneDocument& scene);
    bool can_undo() const noexcept;
    bool can_redo() const noexcept;

private:
    std::size_t limit_;
    std::size_t cursor_ = 0;
    std::vector<SceneDocument> snapshots_;
};

enum class SceneNodeMove { Up, Down, IntoPreviousSibling, OutToGrandparent };

/** Move a non-root scene node and update its index path to follow the node. */
bool move_scene_node(SceneDocument& scene, std::vector<std::size_t>& node_path,
                     SceneNodeMove operation);

/** Rewrite serialized connection NodePaths below a renamed or reparented scene subtree. */
void rewrite_scene_node_path_prefix(SceneDocument& scene, const std::string& old_prefix,
                                    const std::string& new_prefix);

/** Assign UUIDs to nodes lacking IDs, preserving existing IDs and rejecting duplicates. */
bool ensure_scene_node_ids(SceneDocument& scene);

/** Structural equality used by scene dirty-state and undo tracking. */
bool scene_documents_equal(const SceneDocument& left, const SceneDocument& right);

/** Create default metadata using the directory name as the initial title. */
ProjectMetadata default_project_metadata(const fs::path& project_root);

/** Return valid or invalid direct-child projects, sorted by folder name; hidden folders are ignored. */
std::vector<ProjectLibraryEntry> scan_project_library(const fs::path& library_root);

/** List non-hidden files and directories beneath a project root. The current
 * directory must be a relative path within the project. Symlinks are skipped
 * to prevent browsing or selecting resources outside the project tree.
 */
std::vector<ProjectResourceEntry> list_project_resources(
    const fs::path& project_root, const fs::path& relative_directory,
    ProjectResourceFilter filter = ProjectResourceFilter::Any);

/** Load a workspace's configured project library, defaulting to ~/dev/ProteusProjects. */
fs::path load_project_library_root(const fs::path& workspace_root);

/** Persist the selected project library path in the Proteus workspace. */
void save_project_library_root(const fs::path& workspace_root, const fs::path& library_root);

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

/** Stable workspace-local recovery file for a scene, outside the project tree. */
fs::path scene_recovery_file(const fs::path& state_root, const fs::path& project_root,
                             const std::string& relative_scene_path);
/** Atomically persist a validated unsaved scene snapshot to its recovery file. */
void save_scene_recovery(const fs::path& recovery_file, const SceneDocument& scene);
/** Load a recovery snapshot when one exists; malformed snapshots throw. */
std::optional<SceneDocument> load_scene_recovery(const fs::path& recovery_file);
/** Remove a recovery snapshot after the user saves or discards it. */
void clear_scene_recovery(const fs::path& recovery_file);

/** Remove scene subtrees whose required platform does not match the export target.
 * WiiUGamePadViewport implicitly requires `wiiu`; other nodes may set the
 * string property `requires_platform`. Returns the number of removed nodes.
 */
std::size_t filter_scene_for_platform(SceneDocument& scene, const std::string& platform);

}
